// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <QObject>
#include <QPointer>
#include <QQuickWindow>
#include <QRectF>
#include <QtQmlIntegration>

// Asks KWin to blur what's behind a rounded rectangle of a window, for the frosted look of the
// bar's popups. The window draws its own translucent fill on top.
class WindowBlur : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QQuickWindow *window READ window WRITE setWindow NOTIFY changed)
    Q_PROPERTY(bool enabled READ enabled WRITE setEnabled NOTIFY changed)
    // The blurred area in window coordinates; empty means the whole window.
    Q_PROPERTY(QRectF rect READ rect WRITE setRect NOTIFY changed)
    Q_PROPERTY(qreal radius READ radius WRITE setRadius NOTIFY changed)
    // Corner superellipse exponent, as in the liquidglass effect: 2 = circular corners, higher =
    // squircle corners. Match the glass so the blur covers exactly its shape.
    Q_PROPERTY(qreal squircle READ squircle WRITE setSquircle NOTIFY changed)

public:
    explicit WindowBlur(QObject *parent = nullptr);

    QQuickWindow *window() const
    {
        return m_window;
    }
    void setWindow(QQuickWindow *window);
    bool enabled() const
    {
        return m_enabled;
    }
    void setEnabled(bool enabled);
    QRectF rect() const
    {
        return m_rect;
    }
    void setRect(const QRectF &rect);
    qreal radius() const
    {
        return m_radius;
    }
    void setRadius(qreal radius);
    qreal squircle() const
    {
        return m_squircle;
    }
    void setSquircle(qreal squircle);

Q_SIGNALS:
    void changed();

private:
    void scheduleUpdate();
    void update();

    QPointer<QQuickWindow> m_window;
    bool m_enabled = true;
    QRectF m_rect;
    qreal m_radius = 0;
    qreal m_squircle = 2;
    bool m_pending = false;
};
