// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include "effect/effect.h"
#include "effect/offscreeneffect.h"
#include "opengl/glutils.h"

#include <QColor>
#include <QStringList>
#include <QTimer>

#include <chrono>

#include <memory>
#include <unordered_map>

namespace KWin
{

class BackgroundEffectItem;
class Window;

// A CrossFadeEffect so the fill animation can fade the window's old contents into the new.
class LiquidGlassEffect : public CrossFadeEffect
{
    Q_OBJECT

public:
    LiquidGlassEffect();
    ~LiquidGlassEffect() override;

    static bool supported();

    void reconfigure(ReconfigureFlags flags) override;
    void prePaintScreen(ScreenPrePaintData &data) override;
    void postPaintScreen() override;
    void prePaintWindow(RenderView *view, EffectWindow *w, WindowPrePaintData &data) override;
    bool paintWindow(const RenderTarget &renderTarget, const RenderViewport &viewport, EffectWindow *w, int mask, const Region &deviceRegion, WindowPaintData &data) override;
    bool drawWindow(const RenderTarget &renderTarget, const RenderViewport &viewport, EffectWindow *w, int mask, const Region &deviceRegion, WindowPaintData &data) override;
    bool isActive() const override;

    // Run just before the built-in blur (20) so we own the backdrop of our windows.
    int requestedEffectChainPosition() const override
    {
        return 19;
    }

private:
    struct RenderData
    {
        std::unique_ptr<GLTexture> texture; // unmodified backdrop behind the window, device pixels
        std::unique_ptr<GLFramebuffer> framebuffer;
    };

    struct WindowData
    {
        std::unique_ptr<BackgroundEffectItem> item; // makes the scene repaint us when anything below changes
        std::unordered_map<RenderView *, RenderData> render;

        // Dodge ("hide when a window overlaps") state. 0 = fully shown, 1 = fully hidden.
        qreal hideProgress = 0;
        bool wantHidden = false;
        bool hiddenByUs = false; // we called Window::setHidden(true)
        bool revealed = false; // shown despite an overlapping window: the pointer hit the screen edge
        std::chrono::steady_clock::time_point lastTick;
    };

    bool matches(EffectWindow *w) const;
    void updateWindow(EffectWindow *w);
    void slotWindowAdded(EffectWindow *w);
    void slotWindowDeleted(EffectWindow *w);
    void slotViewRemoved(RenderView *view);
    void scheduleDodgeCheck();
    void updateDodge();
    bool overlapsDock(EffectWindow *dock) const;
    void setDockHidden(EffectWindow *dock, WindowData &data, bool hidden);
    bool isAnimating(const WindowData &data) const;
    void slotMouseChanged(const QPointF &pos);
    void endRevealIfPointerLeft();
    bool atRevealEdge(EffectWindow *dock, const QPointF &pos) const;
    bool keepsRevealed(EffectWindow *dock, const QPointF &pos) const;
    RectF glassRect(EffectWindow *w) const; // window-local
    void slotMaximizeAboutToChange(Window *window, MaximizeMode mode);
    void fillOrRestore(Window *window);
    RectF fillArea(Window *window) const;
    void startMorph(Window *window);
    void endMorph(EffectWindow *w);
    void paintGlass(const RenderTarget &renderTarget, const RenderViewport &viewport, EffectWindow *w, WindowData &info, int mask, const Region &deviceRegion, const WindowPaintData &data);

    std::unique_ptr<GLShader> m_shader;
    struct
    {
        int mvp = -1;
        int box = -1;
        int texSize = -1;
        int radius = -1;
        int squircle = -1;
        int bezel = -1;
        int refraction = -1;
        int aberration = -1;
        int blurRadius = -1;
        int saturation = -1;
        int tint = -1;
        int highlight = -1;
        int opacity = -1;
    } m_loc;

    // Config ([Effect-liquidglass] in kwinrc), logical pixels where applicable.
    QString m_matchCaption;
    QString m_matchClass;
    QString m_matchDockClass;
    qreal m_cornerRadius = 46; // <= 0: fully rounded ends (pill)
    qreal m_squircle = 3; // corner superellipse exponent; 2 = circular, ~4-5 = macOS-like continuous corners
    qreal m_bezelWidth = 18;
    qreal m_refraction = 12;
    qreal m_aberration = 0.12;
    qreal m_blurRadius = 1.0;
    qreal m_saturation = 1.08;
    QColor m_tint = QColor(255, 255, 255, 10);
    qreal m_highlight = 0.3;
    qreal m_shapeInsetTop = 0; // transparent strip at the top that isn't glass (e.g. room for magnified icons)
    qreal m_shapeInsetBottom = 0; // transparent strip at the bottom of the window that isn't glass (e.g. a gap above the screen edge)
    bool m_dodgeWindows = true;
    QStringList m_dodgeIgnore; // window captions that never hide the dock (e.g. a fake wallpaper)
    std::chrono::milliseconds m_hideDuration{280};
    bool m_dodgeCheckPending = false;
    bool m_revealOnEdge = true; // pointer at the bottom screen edge shows a dodged dock
    QTimer m_revealEndTimer; // hides a revealed dock again once the pointer has left it

    // Maximize above the dock: a plain maximize makes the window fill the area above the dock
    // instead (not maximized, so it keeps its corners and shadow); Ctrl held = a real maximize.
    bool m_fillOnMaximize = true;
    qreal m_fillGap = 0; // space between a filled window and the dock's glass
    bool m_adjustingMaximize = false;
    std::unordered_map<Window *, RectF> m_filled; // window filled by us -> geometry to go back to

    // Fill/un-fill animation, like KWin's Maximize effect: the window is drawn moving and scaling
    // from its old geometry to the new one while its old contents fade out.
    struct Morph
    {
        RectF from; // frame geometry before the fill
        bool started = false; // the window has its new size (the app has committed it)
        std::chrono::steady_clock::time_point start;
    };
    std::unordered_map<EffectWindow *, Morph> m_morphs;
    std::chrono::milliseconds m_fillDuration{150};

    RenderView *m_currentView = nullptr;
    std::unordered_map<EffectWindow *, WindowData> m_windows;
};

} // namespace KWin
