// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <QKeySequence>
#include <QList>
#include <QObject>
#include <QSet>
#include <QVariantMap>
#include <QtQmlIntegration>

class QDBusArgument;

// One node of a com.canonical.dbusmenu layout: (ia{sv}av).
struct DBusMenuLayoutItem {
    int id = 0;
    QVariantMap properties;
    QList<DBusMenuLayoutItem> children;
};
Q_DECLARE_METATYPE(DBusMenuLayoutItem)

QDBusArgument &operator<<(QDBusArgument &arg, const DBusMenuLayoutItem &item);
const QDBusArgument &operator>>(const QDBusArgument &arg, DBusMenuLayoutItem &item);

// Plain com.canonical.dbusmenu calls, shared by the global menu (AppMenu) and the tray menus
// (DBusMenuModel).
namespace DBusMenu
{
extern const QString interface;

// Registers the D-Bus types above; safe to call more than once.
void registerTypes();

// dbusmenu labels mark the mnemonic with '_' ("__" is a literal underscore); Qt uses '&'.
QString toQtLabel(const QString &label);
// No mnemonic markers at all.
QString toPlainLabel(const QString &label);
// "shortcut" is aas, e.g. [["Control", "Shift", "N"]].
QKeySequence toShortcut(const QVariant &value);

// GetLayout for `parentId` and everything below it. Blocks briefly (local and fast; a short
// timeout keeps a hung app from freezing the bar).
bool fetchLayout(const QString &service, const QString &path, int parentId, DBusMenuLayoutItem *out);
// Lets the app update a menu's contents (e.g. Recent Files) before it's shown.
void aboutToShow(const QString &service, const QString &path, int id);
void sendClicked(const QString &service, const QString &path, int id);
}

// A dbusmenu as a flat list for QML popups (the tray icons' menus). Submenus open inline below
// their row, indented, like macOS disclosure rows. `entries` holds maps of
// {id, label, enabled, separator, checkable, checked, radio, iconName, submenu, expanded, depth,
// shortcut}.
class DBusMenuModel : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QString serviceName READ serviceName WRITE setServiceName NOTIFY addressChanged)
    Q_PROPERTY(QString objectPath READ objectPath WRITE setObjectPath NOTIFY addressChanged)
    Q_PROPERTY(QVariantList entries READ entries NOTIFY entriesChanged)

public:
    explicit DBusMenuModel(QObject *parent = nullptr);
    ~DBusMenuModel() override;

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
    QVariantList entries() const
    {
        return m_entries;
    }

    // Reads the menu again from the app (call before showing it). Collapses open submenus.
    Q_INVOKABLE void refresh();
    Q_INVOKABLE void toggleExpanded(int id);
    Q_INVOKABLE void activate(int id);

Q_SIGNALS:
    void addressChanged();
    void entriesChanged();

private Q_SLOTS:
    void scheduleRefresh(); // the app changed its menu

private:
    void connectToMenu();
    void rebuild();
    void flatten(const DBusMenuLayoutItem &item, int depth, QVariantList *out);

    QString m_service;
    QString m_path;
    QString m_connectedService;
    QString m_connectedPath;
    DBusMenuLayoutItem m_root;
    QSet<int> m_expanded;
    QVariantList m_entries;
    bool m_refreshPending = false;
};
