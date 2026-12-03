// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <QObject>
#include <QPointer>
#include <QQuickWindow>
#include <QtQmlIntegration>

// Keeps the bar's input region the size of the bar.
//
// Plasma's panel window (PanelView) sets its input region from its geometry when it asks for a
// new size, but on Wayland the new size only arrives later, when KWin configures the window, and
// PanelView doesn't update the region then. A panel with a background recovers when its
// background's mask changes; the bar has none (NoBackground), so after a screen grows (e.g. a
// game that switched the monitor to a lower resolution and back) the bar kept the old, smaller
// input region and its right end, where the status icons and the clock are, took no clicks.
//
// This asks the panel window to redo its mask each time its size or screen has really changed.
// Outside Plasma (a window without PanelView's updateMask slot) it does nothing.
class PanelInputRegion : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QQuickWindow *window READ window WRITE setWindow NOTIFY windowChanged)

public:
    explicit PanelInputRegion(QObject *parent = nullptr);

    QQuickWindow *window() const
    {
        return m_window;
    }
    void setWindow(QQuickWindow *window);

Q_SIGNALS:
    void windowChanged();

private:
    void scheduleUpdate();
    void update();

    QPointer<QQuickWindow> m_window;
    bool m_pending = false;
};
