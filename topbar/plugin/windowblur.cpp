// SPDX-License-Identifier: GPL-2.0-or-later
#include "windowblur.h"

#include <KWindowEffects>

#include <QRegion>
#include <QTimer>
#include <cmath>

// A rounded rectangle as a region, one row of pixels at a time through the corners. The corners
// are superellipse arcs (|x|^n + |y|^n = r^n) like the glass effect draws; n = 2 is a circle.
static QRegion roundedRegion(const QRect &rect, int radius, double n)
{
    radius = std::min({radius, rect.width() / 2, rect.height() / 2});
    if (radius <= 0) {
        return QRegion(rect);
    }
    QRegion region(rect.adjusted(0, radius, 0, -radius));
    for (int i = 0; i < radius; ++i) {
        const double dy = radius - i - 0.5;
        const double my = dy / radius;
        const int inset = int(std::lround(radius * (1.0 - std::pow(std::max(0.0, 1.0 - std::pow(my, n)), 1.0 / n))));
        const int width = rect.width() - 2 * inset;
        region += QRect(rect.left() + inset, rect.top() + i, width, 1);
        region += QRect(rect.left() + inset, rect.bottom() - i, width, 1);
    }
    return region;
}

WindowBlur::WindowBlur(QObject *parent)
    : QObject(parent)
{
}

void WindowBlur::setWindow(QQuickWindow *window)
{
    if (m_window == window) {
        return;
    }
    if (m_window) {
        disconnect(m_window, nullptr, this, nullptr);
    }
    m_window = window;
    if (m_window) {
        // The blur is a property of the platform window, which is recreated each time a popup
        // is shown again, so it has to be set again then.
        connect(m_window, &QWindow::visibleChanged, this, &WindowBlur::scheduleUpdate);
        connect(m_window, &QWindow::widthChanged, this, &WindowBlur::scheduleUpdate);
        connect(m_window, &QWindow::heightChanged, this, &WindowBlur::scheduleUpdate);
    }
    scheduleUpdate();
    Q_EMIT changed();
}

void WindowBlur::setEnabled(bool enabled)
{
    if (m_enabled != enabled) {
        m_enabled = enabled;
        scheduleUpdate();
        Q_EMIT changed();
    }
}

void WindowBlur::setRect(const QRectF &rect)
{
    if (m_rect != rect) {
        m_rect = rect;
        scheduleUpdate();
        Q_EMIT changed();
    }
}

void WindowBlur::setRadius(qreal radius)
{
    if (m_radius != radius) {
        m_radius = radius;
        scheduleUpdate();
        Q_EMIT changed();
    }
}

void WindowBlur::setSquircle(qreal squircle)
{
    if (m_squircle != squircle) {
        m_squircle = squircle;
        scheduleUpdate();
        Q_EMIT changed();
    }
}

void WindowBlur::scheduleUpdate()
{
    if (!m_pending) {
        m_pending = true;
        // After the window's own code (e.g. Plasma's Dialog) has set up its surface.
        QTimer::singleShot(0, this, &WindowBlur::update);
    }
}

void WindowBlur::update()
{
    m_pending = false;
    if (!m_window || !m_window->isVisible()) {
        return;
    }
    const QRect rect = m_rect.isEmpty() ? QRect(QPoint(0, 0), m_window->size()) : m_rect.toAlignedRect();
    KWindowEffects::enableBlurBehind(m_window, m_enabled, roundedRegion(rect, int(std::lround(m_radius)), std::max<qreal>(m_squircle, 1.0)));
}
