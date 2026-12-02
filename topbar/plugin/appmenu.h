// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <QDBusConnection>
#include <QList>
#include <QPointer>
#include <QQuickItem>
#include <QVariantMap>
#include <QtQmlIntegration>

class QAction;
class QMenu;

// One node of a com.canonical.dbusmenu layout: (ia{sv}av).
struct DBusMenuLayoutItem {
    int id = 0;
    QVariantMap properties;
    QList<DBusMenuLayoutItem> children;
};
Q_DECLARE_METATYPE(DBusMenuLayoutItem)

// The menus of the active window, read over D-Bus (com.canonical.dbusmenu), which is how KDE and
// Qt apps publish their menu bar for a global menu. KWin tells the task manager each window's
// menu service and path; QML passes them in here.
//
// The top-level menus (File, Edit, ...) are exposed as `menus` for the bar's buttons. Opening one
// builds a QMenu from the app's current layout, so it looks and behaves like the app's own menu.
class AppMenu : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QString serviceName READ serviceName WRITE setServiceName NOTIFY addressChanged)
    Q_PROPERTY(QString objectPath READ objectPath WRITE setObjectPath NOTIFY addressChanged)
    // [{id, label}] of the top-level menus, in order.
    Q_PROPERTY(QVariantList menus READ menus NOTIFY menusChanged)
    // Index into `menus` of the open menu, -1 if none.
    Q_PROPERTY(int openIndex READ openIndex NOTIFY openIndexChanged)

public:
    explicit AppMenu(QObject *parent = nullptr);
    ~AppMenu() override;

    QString serviceName() const
    {
        return m_service;
    }
    void setServiceName(const QString &service);
    QString objectPath() const
    {
        return m_path;
    }
    void setObjectPath(const QString &path);
    QVariantList menus() const
    {
        return m_menus;
    }
    int openIndex() const
    {
        return m_openIndex;
    }

    // Opens top-level menu `index` below `anchor` (its button). Replaces any open menu.
    Q_INVOKABLE void open(int index, QQuickItem *anchor);
    // Opens a menu of our own (the logo menu) the same way, so moving between it and the app's
    // menus works. Entries: [{id, text, icon}], {separator: true}, {section: true, text},
    // {text, icon, children: [...]} for a submenu, optional disabled, and optional
    // contextText/contextId for a right-click item. Picking one emits listTriggered(id).
    // `index` is what openIndex becomes while it's open (use a negative number).
    Q_INVOKABLE void openList(const QVariantList &entries, QQuickItem *anchor, int index);
    Q_INVOKABLE void close();

Q_SIGNALS:
    void addressChanged();
    void menusChanged();
    void openIndexChanged();
    // While a menu is open, the pointer moved outside it (global coordinates). The bar uses this
    // to switch menus when the pointer slides onto another top-level button, as on macOS.
    void pointerMovedWhileOpen(QPointF globalPos);
    // Left/right arrow in an open menu with nothing to open or close there: go to the next or
    // previous top-level menu.
    void stepRequested(int step);
    void listTriggered(const QString &id);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private Q_SLOTS:
    void scheduleRefresh(); // the app changed its menus

private:
    void connectToMenu();
    void refreshTopLevel();
    bool fetchLayout(int parentId, DBusMenuLayoutItem *out);
    void aboutToShow(int id);
    void fill(QMenu *menu, const DBusMenuLayoutItem &item);
    void sendClicked(int id);
    void setOpenIndex(int index);
    void show(QMenu *menu, QQuickItem *anchor, int index);
    void fillList(QMenu *menu, const QVariantList &entries);
    void showContext(QMenu *menu, QAction *action, const QPointF &globalPos);

    QString m_service;
    QString m_path;
    QVariantList m_menus;
    int m_openIndex = -1;
    QPointer<QMenu> m_menu;
    QString m_connectedService;
    QString m_connectedPath;
    bool m_refreshPending = false;
};
