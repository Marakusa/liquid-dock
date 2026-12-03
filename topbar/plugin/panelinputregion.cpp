// SPDX-License-Identifier: GPL-2.0-or-later
#include "panelinputregion.h"

#include <QMetaObject>
#include <QTimer>

PanelInputRegion::PanelInputRegion(QObject *parent)
    : QObject(parent)
{
}

void PanelInputRegion::setWindow(QQuickWindow *window)
{
    if (m_window == window) {
        return;
    }
    if (m_window) {
        disconnect(m_window, nullptr, this, nullptr);
    }
    m_window = window;
    if (m_window) {
        connect(m_window, &QWindow::widthChanged, this, &PanelInputRegion::scheduleUpdate);
        connect(m_window, &QWindow::heightChanged, this, &PanelInputRegion::scheduleUpdate);
        connect(m_window, &QWindow::screenChanged, this, &PanelInputRegion::scheduleUpdate);
        connect(m_window, &QWindow::visibleChanged, this, &PanelInputRegion::scheduleUpdate);
    }
    scheduleUpdate();
    Q_EMIT windowChanged();
}

void PanelInputRegion::scheduleUpdate()
{
    if (!m_pending) {
        m_pending = true;
        // After PanelView's own resize handling, once geometry() has the new size.
        QTimer::singleShot(0, this, &PanelInputRegion::update);
    }
}

void PanelInputRegion::update()
{
    m_pending = false;
    if (!m_window || !m_window->isVisible()) {
        return;
    }
    const QMetaObject *meta = m_window->metaObject();
    if (meta->indexOfMethod("updateMask()") < 0) {
        return; // not a Plasma panel
    }
    QMetaObject::invokeMethod(m_window, "updateMask");
}
