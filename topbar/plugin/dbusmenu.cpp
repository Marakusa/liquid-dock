// SPDX-License-Identifier: GPL-2.0-or-later
#include "dbusmenu.h"

#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusMetaType>
#include <QDBusPendingCall>
#include <QDBusVariant>
#include <QDateTime>
#include <QTimer>

const QString DBusMenu::interface = QStringLiteral("com.canonical.dbusmenu");

// D-Bus (de)marshalling of a layout node: (ia{sv}av), where each child is a variant holding
// another node.
QDBusArgument &operator<<(QDBusArgument &arg, const DBusMenuLayoutItem &item)
{
    arg.beginStructure();
    arg << item.id << item.properties;
    arg.beginArray(qMetaTypeId<QDBusVariant>());
    for (const DBusMenuLayoutItem &child : item.children) {
        arg << QDBusVariant(QVariant::fromValue(child));
    }
    arg.endArray();
    arg.endStructure();
    return arg;
}

const QDBusArgument &operator>>(const QDBusArgument &arg, DBusMenuLayoutItem &item)
{
    arg.beginStructure();
    arg >> item.id >> item.properties;
    arg.beginArray();
    item.children.clear();
    while (!arg.atEnd()) {
        QDBusVariant variant;
        arg >> variant;
        DBusMenuLayoutItem child;
        variant.variant().value<QDBusArgument>() >> child;
        item.children.append(child);
    }
    arg.endArray();
    arg.endStructure();
    return arg;
}

void DBusMenu::registerTypes()
{
    static bool registered = false;
    if (!registered) {
        qDBusRegisterMetaType<DBusMenuLayoutItem>();
        qDBusRegisterMetaType<QList<QStringList>>();
        registered = true;
    }
}

QString DBusMenu::toQtLabel(const QString &label)
{
    QString out;
    out.reserve(label.size() + 2);
    for (int i = 0; i < label.size(); ++i) {
        const QChar c = label.at(i);
        if (c == QLatin1Char('&')) {
            out += QStringLiteral("&&");
        } else if (c == QLatin1Char('_')) {
            if (i + 1 < label.size() && label.at(i + 1) == QLatin1Char('_')) {
                out += QLatin1Char('_');
                ++i;
            } else {
                out += QLatin1Char('&');
            }
        } else {
            out += c;
        }
    }
    return out;
}

QString DBusMenu::toPlainLabel(const QString &label)
{
    QString out = toQtLabel(label);
    out.replace(QStringLiteral("&&"), QStringLiteral("\x01"));
    out.remove(QLatin1Char('&'));
    out.replace(QStringLiteral("\x01"), QStringLiteral("&"));
    return out;
}

QKeySequence DBusMenu::toShortcut(const QVariant &value)
{
    if (!value.canConvert<QDBusArgument>()) {
        return {};
    }
    QList<QStringList> chords;
    const QDBusArgument arg = value.value<QDBusArgument>();
    arg >> chords;
    QStringList parts;
    for (QStringList chord : std::as_const(chords)) {
        for (QString &key : chord) {
            if (key == QLatin1String("Control")) {
                key = QStringLiteral("Ctrl");
            } else if (key == QLatin1String("Super")) {
                key = QStringLiteral("Meta");
            }
        }
        parts << chord.join(QLatin1Char('+'));
    }
    return QKeySequence::fromString(parts.join(QStringLiteral(", ")));
}

bool DBusMenu::fetchLayout(const QString &service, const QString &path, int parentId, DBusMenuLayoutItem *out)
{
    if (service.isEmpty() || path.isEmpty()) {
        return false;
    }
    QDBusMessage call = QDBusMessage::createMethodCall(service, path, interface, QStringLiteral("GetLayout"));
    call << parentId << -1 << QStringList();
    const QDBusMessage reply = QDBusConnection::sessionBus().call(call, QDBus::Block, 500);
    if (reply.type() != QDBusMessage::ReplyMessage || reply.arguments().size() < 2) {
        return false;
    }
    reply.arguments().at(1).value<QDBusArgument>() >> *out;
    return true;
}

void DBusMenu::aboutToShow(const QString &service, const QString &path, int id)
{
    if (service.isEmpty() || path.isEmpty()) {
        return;
    }
    QDBusMessage call = QDBusMessage::createMethodCall(service, path, interface, QStringLiteral("AboutToShow"));
    call << id;
    QDBusConnection::sessionBus().call(call, QDBus::Block, 300);
}

void DBusMenu::sendClicked(const QString &service, const QString &path, int id)
{
    if (service.isEmpty() || path.isEmpty()) {
        return;
    }
    QDBusMessage call = QDBusMessage::createMethodCall(service, path, interface, QStringLiteral("Event"));
    call << id << QStringLiteral("clicked") << QVariant::fromValue(QDBusVariant(QVariant(QString())))
         << uint(QDateTime::currentSecsSinceEpoch());
    QDBusConnection::sessionBus().asyncCall(call);
}

DBusMenuModel::DBusMenuModel(QObject *parent)
    : QObject(parent)
{
    DBusMenu::registerTypes();
}

DBusMenuModel::~DBusMenuModel() = default;

void DBusMenuModel::setServiceName(const QString &service)
{
    if (service == m_service) {
        return;
    }
    m_service = service;
    connectToMenu();
    Q_EMIT addressChanged();
}

void DBusMenuModel::setObjectPath(const QString &path)
{
    if (path == m_path) {
        return;
    }
    m_path = path;
    connectToMenu();
    Q_EMIT addressChanged();
}

void DBusMenuModel::connectToMenu()
{
    QDBusConnection bus = QDBusConnection::sessionBus();
    if (!m_connectedService.isEmpty()) {
        bus.disconnect(m_connectedService, m_connectedPath, DBusMenu::interface, QStringLiteral("LayoutUpdated"), this, SLOT(scheduleRefresh()));
        bus.disconnect(m_connectedService, m_connectedPath, DBusMenu::interface, QStringLiteral("ItemsPropertiesUpdated"), this,
                       SLOT(scheduleRefresh()));
        m_connectedService.clear();
        m_connectedPath.clear();
    }
    m_root = DBusMenuLayoutItem();
    m_expanded.clear();
    if (!m_service.isEmpty() && !m_path.isEmpty()) {
        bus.connect(m_service, m_path, DBusMenu::interface, QStringLiteral("LayoutUpdated"), this, SLOT(scheduleRefresh()));
        bus.connect(m_service, m_path, DBusMenu::interface, QStringLiteral("ItemsPropertiesUpdated"), this, SLOT(scheduleRefresh()));
        m_connectedService = m_service;
        m_connectedPath = m_path;
    }
    rebuild();
}

void DBusMenuModel::refresh()
{
    m_expanded.clear();
    DBusMenu::aboutToShow(m_service, m_path, 0);
    DBusMenuLayoutItem root;
    if (DBusMenu::fetchLayout(m_service, m_path, 0, &root)) {
        m_root = root;
    }
    rebuild();
}

void DBusMenuModel::scheduleRefresh()
{
    // Apps send bursts of updates; read the menu once. Open submenus stay open.
    if (m_refreshPending) {
        return;
    }
    m_refreshPending = true;
    QTimer::singleShot(100, this, [this]() {
        m_refreshPending = false;
        DBusMenuLayoutItem root;
        if (DBusMenu::fetchLayout(m_service, m_path, 0, &root)) {
            m_root = root;
            rebuild();
        }
    });
}

void DBusMenuModel::toggleExpanded(int id)
{
    if (m_expanded.remove(id)) {
        rebuild();
        return;
    }
    m_expanded.insert(id);
    // Some apps only fill a submenu once told it's about to open.
    DBusMenu::aboutToShow(m_service, m_path, id);
    DBusMenuLayoutItem root;
    if (DBusMenu::fetchLayout(m_service, m_path, 0, &root)) {
        m_root = root;
    }
    rebuild();
}

void DBusMenuModel::activate(int id)
{
    DBusMenu::sendClicked(m_service, m_path, id);
}

void DBusMenuModel::rebuild()
{
    QVariantList entries;
    flatten(m_root, 0, &entries);
    if (entries != m_entries) {
        m_entries = entries;
        Q_EMIT entriesChanged();
    }
}

void DBusMenuModel::flatten(const DBusMenuLayoutItem &item, int depth, QVariantList *out)
{
    // No separators at the start or end of a level, nor two in a row.
    bool pendingSeparator = false;
    bool any = false;
    for (const DBusMenuLayoutItem &child : item.children) {
        const QVariantMap &p = child.properties;
        if (!p.value(QStringLiteral("visible"), true).toBool()) {
            continue;
        }
        if (p.value(QStringLiteral("type")).toString() == QLatin1String("separator")) {
            pendingSeparator = any;
            continue;
        }
        if (pendingSeparator) {
            out->append(QVariantMap{{QStringLiteral("id"), -1}, {QStringLiteral("separator"), true}, {QStringLiteral("depth"), depth}});
            pendingSeparator = false;
        }
        any = true;

        const bool submenu = p.value(QStringLiteral("children-display")).toString() == QLatin1String("submenu") || !child.children.isEmpty();
        const bool expanded = submenu && m_expanded.contains(child.id);
        const QString toggleType = p.value(QStringLiteral("toggle-type")).toString();
        const QKeySequence shortcut = DBusMenu::toShortcut(p.value(QStringLiteral("shortcut")));

        out->append(QVariantMap{
            {QStringLiteral("id"), child.id},
            {QStringLiteral("label"), DBusMenu::toPlainLabel(p.value(QStringLiteral("label")).toString())},
            {QStringLiteral("enabled"), p.value(QStringLiteral("enabled"), true).toBool()},
            {QStringLiteral("separator"), false},
            {QStringLiteral("checkable"), !toggleType.isEmpty()},
            {QStringLiteral("checked"), !toggleType.isEmpty() && p.value(QStringLiteral("toggle-state")).toInt() == 1},
            {QStringLiteral("radio"), toggleType == QLatin1String("radio")},
            {QStringLiteral("iconName"), p.value(QStringLiteral("icon-name")).toString()},
            {QStringLiteral("submenu"), submenu},
            {QStringLiteral("expanded"), expanded},
            {QStringLiteral("depth"), depth},
            {QStringLiteral("shortcut"), shortcut.toString(QKeySequence::NativeText)},
        });
        if (expanded) {
            flatten(child, depth + 1, out);
        }
    }
}
