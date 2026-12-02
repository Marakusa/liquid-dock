// SPDX-License-Identifier: GPL-2.0-or-later
#include "appmenu.h"

#include <KConfigGroup>
#include <KSharedConfig>

#include <QActionGroup>
#include <QDBusArgument>
#include <QDBusConnectionInterface>
#include <QDBusMessage>
#include <QDBusMetaType>
#include <QDBusVariant>
#include <QDateTime>
#include <QIcon>
#include <QKeyEvent>
#include <QKeySequence>
#include <QMenu>
#include <QMouseEvent>
#include <QQuickWindow>
#include <QTimer>
#include <QWindow>

static const QString s_interface = QStringLiteral("com.canonical.dbusmenu");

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

// dbusmenu labels mark the mnemonic with '_' ("__" is a literal underscore); Qt uses '&'.
static QString toQtLabel(const QString &label)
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

// Plain label for the bar's buttons: no mnemonic markers.
static QString toPlainLabel(const QString &label)
{
    QString out = toQtLabel(label);
    out.replace(QStringLiteral("&&"), QStringLiteral("\x01"));
    out.remove(QLatin1Char('&'));
    out.replace(QStringLiteral("\x01"), QStringLiteral("&"));
    return out;
}

// "shortcut" is aas, e.g. [["Control", "Shift", "N"]].
static QKeySequence toShortcut(const QVariant &value)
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

AppMenu::AppMenu(QObject *parent)
    : QObject(parent)
{
    qDBusRegisterMetaType<DBusMenuLayoutItem>();
    qDBusRegisterMetaType<QList<QStringList>>();

    // Apps only publish their menus while KDE's app-menu service (a kded module) is running and
    // the menu style is "Widget" (a global menu in a panel), which is what Plasma's own Global
    // Menu widget sets too.
    KConfigGroup style(KSharedConfig::openConfig(QStringLiteral("kdeglobals")), QStringLiteral("Appmenu Style"));
    if (style.readEntry("Style") != QLatin1String("Widget")) {
        style.writeEntry("Style", QStringLiteral("Widget"));
        style.sync();
        QDBusConnection::sessionBus().send(QDBusMessage::createSignal(QStringLiteral("/kappmenu"),
                                                                      QStringLiteral("org.kde.kappmenu"),
                                                                      QStringLiteral("reconfigure")));
    }
    // KDE's app-menu service only accepts menus while a menu view exists, which a view announces
    // by owning this name (Plasma's Global Menu widget does the same). Queued, so we take over
    // when another view goes away.
    QDBusConnection::sessionBus().interface()->registerService(QStringLiteral("org.kde.kappmenuview"),
                                                               QDBusConnectionInterface::QueueService,
                                                               QDBusConnectionInterface::AllowReplacement);
    QDBusMessage load = QDBusMessage::createMethodCall(QStringLiteral("org.kde.kded6"),
                                                       QStringLiteral("/kded"),
                                                       QStringLiteral("org.kde.kded6"),
                                                       QStringLiteral("loadModule"));
    load << QStringLiteral("appmenu");
    QDBusConnection::sessionBus().asyncCall(load);
}

AppMenu::~AppMenu()
{
    if (m_menu) {
        m_menu->deleteLater();
    }
}

void AppMenu::setServiceName(const QString &service)
{
    if (service == m_service) {
        return;
    }
    m_service = service;
    connectToMenu();
    Q_EMIT addressChanged();
}

void AppMenu::setObjectPath(const QString &path)
{
    if (path == m_path) {
        return;
    }
    m_path = path;
    connectToMenu();
    Q_EMIT addressChanged();
}

void AppMenu::connectToMenu()
{
    QDBusConnection bus = QDBusConnection::sessionBus();
    if (!m_connectedService.isEmpty()) {
        bus.disconnect(m_connectedService, m_connectedPath, s_interface, QStringLiteral("LayoutUpdated"), this, SLOT(scheduleRefresh()));
        bus.disconnect(m_connectedService, m_connectedPath, s_interface, QStringLiteral("ItemsPropertiesUpdated"), this, SLOT(scheduleRefresh()));
        m_connectedService.clear();
        m_connectedPath.clear();
    }
    close();
    if (!m_service.isEmpty() && !m_path.isEmpty()) {
        bus.connect(m_service, m_path, s_interface, QStringLiteral("LayoutUpdated"), this, SLOT(scheduleRefresh()));
        bus.connect(m_service, m_path, s_interface, QStringLiteral("ItemsPropertiesUpdated"), this, SLOT(scheduleRefresh()));
        m_connectedService = m_service;
        m_connectedPath = m_path;
    }
    refreshTopLevel();
}

void AppMenu::scheduleRefresh()
{
    // Apps send bursts of updates (e.g. when a document changes); refresh once.
    if (m_refreshPending) {
        return;
    }
    m_refreshPending = true;
    QTimer::singleShot(100, this, [this]() {
        m_refreshPending = false;
        refreshTopLevel();
    });
}

bool AppMenu::fetchLayout(int parentId, DBusMenuLayoutItem *out)
{
    if (m_service.isEmpty() || m_path.isEmpty()) {
        return false;
    }
    QDBusMessage call = QDBusMessage::createMethodCall(m_service, m_path, s_interface, QStringLiteral("GetLayout"));
    call << parentId << -1 << QStringList();
    // Local and fast; a short timeout keeps a hung app from freezing the bar.
    const QDBusMessage reply = QDBusConnection::sessionBus().call(call, QDBus::Block, 500);
    if (reply.type() != QDBusMessage::ReplyMessage || reply.arguments().size() < 2) {
        return false;
    }
    reply.arguments().at(1).value<QDBusArgument>() >> *out;
    return true;
}

void AppMenu::aboutToShow(int id)
{
    // Lets the app update the menu's contents (e.g. Recent Files) before it's shown.
    QDBusMessage call = QDBusMessage::createMethodCall(m_service, m_path, s_interface, QStringLiteral("AboutToShow"));
    call << id;
    QDBusConnection::sessionBus().call(call, QDBus::Block, 300);
}

void AppMenu::refreshTopLevel()
{
    QVariantList menus;
    DBusMenuLayoutItem root;
    if (fetchLayout(0, &root)) {
        for (const DBusMenuLayoutItem &child : std::as_const(root.children)) {
            if (child.properties.value(QStringLiteral("visible"), true).toBool() == false) {
                continue;
            }
            const QString label = toPlainLabel(child.properties.value(QStringLiteral("label")).toString());
            if (label.isEmpty()) {
                continue;
            }
            menus.append(QVariantMap{{QStringLiteral("id"), child.id}, {QStringLiteral("label"), label}});
        }
    }
    if (menus != m_menus) {
        m_menus = menus;
        Q_EMIT menusChanged();
    }
}

void AppMenu::fill(QMenu *menu, const DBusMenuLayoutItem &item)
{
    QActionGroup *radioGroup = nullptr;
    for (const DBusMenuLayoutItem &child : item.children) {
        const QVariantMap &p = child.properties;
        if (!p.value(QStringLiteral("visible"), true).toBool()) {
            continue;
        }
        if (p.value(QStringLiteral("type")).toString() == QLatin1String("separator")) {
            menu->addSeparator();
            radioGroup = nullptr;
            continue;
        }
        const QString label = toQtLabel(p.value(QStringLiteral("label")).toString());
        QIcon icon;
        const QString iconName = p.value(QStringLiteral("icon-name")).toString();
        if (!iconName.isEmpty()) {
            icon = QIcon::fromTheme(iconName);
        } else if (const QByteArray data = p.value(QStringLiteral("icon-data")).toByteArray(); !data.isEmpty()) {
            QPixmap pixmap;
            pixmap.loadFromData(data);
            icon = QIcon(pixmap);
        }

        QAction *action = nullptr;
        if (p.value(QStringLiteral("children-display")).toString() == QLatin1String("submenu") || !child.children.isEmpty()) {
            QMenu *sub = menu->addMenu(icon, label);
            fill(sub, child);
            // Refresh the submenu from the app each time it opens (its contents can change).
            const int id = child.id;
            connect(sub, &QMenu::aboutToShow, this, [this, sub, id]() {
                aboutToShow(id);
                DBusMenuLayoutItem fresh;
                if (fetchLayout(id, &fresh)) {
                    sub->clear();
                    fill(sub, fresh);
                }
            });
            action = sub->menuAction();
        } else {
            action = menu->addAction(icon, label);
            const int id = child.id;
            connect(action, &QAction::triggered, this, [this, id]() {
                sendClicked(id);
            });
        }
        action->setEnabled(p.value(QStringLiteral("enabled"), true).toBool());

        const QString toggleType = p.value(QStringLiteral("toggle-type")).toString();
        if (!toggleType.isEmpty()) {
            action->setCheckable(true);
            action->setChecked(p.value(QStringLiteral("toggle-state")).toInt() == 1);
            if (toggleType == QLatin1String("radio")) {
                if (!radioGroup) {
                    radioGroup = new QActionGroup(menu);
                }
                radioGroup->addAction(action);
            }
        } else {
            radioGroup = nullptr;
        }

        const QKeySequence shortcut = toShortcut(p.value(QStringLiteral("shortcut")));
        if (!shortcut.isEmpty()) {
            // Shown in the menu only; the app itself handles the keys.
            action->setShortcut(shortcut);
            action->setShortcutContext(Qt::WidgetShortcut);
        }
    }
}

void AppMenu::sendClicked(int id)
{
    QDBusMessage call = QDBusMessage::createMethodCall(m_service, m_path, s_interface, QStringLiteral("Event"));
    call << id << QStringLiteral("clicked") << QVariant::fromValue(QDBusVariant(QVariant(QString())))
         << uint(QDateTime::currentSecsSinceEpoch());
    QDBusConnection::sessionBus().asyncCall(call);
}

void AppMenu::setOpenIndex(int index)
{
    if (index != m_openIndex) {
        m_openIndex = index;
        Q_EMIT openIndexChanged();
    }
}

void AppMenu::open(int index, QQuickItem *anchor)
{
    if (index < 0 || index >= m_menus.size() || !anchor || !anchor->window()) {
        return;
    }
    const int id = m_menus.at(index).toMap().value(QStringLiteral("id")).toInt();
    aboutToShow(id);
    DBusMenuLayoutItem layout;
    if (!fetchLayout(id, &layout)) {
        return;
    }

    auto *menu = new QMenu();
    fill(menu, layout);
    show(menu, anchor, index);
}

void AppMenu::fillList(QMenu *menu, const QVariantList &entries)
{
    for (const QVariant &entry : entries) {
        const QVariantMap e = entry.toMap();
        if (e.value(QStringLiteral("separator")).toBool()) {
            menu->addSeparator();
            continue;
        }
        const QIcon icon = QIcon::fromTheme(e.value(QStringLiteral("icon")).toString());
        const QString text = e.value(QStringLiteral("text")).toString();
        if (e.value(QStringLiteral("section")).toBool()) {
            menu->addSection(text);
            continue;
        }
        if (e.contains(QStringLiteral("children"))) {
            QMenu *submenu = menu->addMenu(icon, text);
            // Submenus get the right-click handling too.
            submenu->installEventFilter(this);
            fillList(submenu, e.value(QStringLiteral("children")).toList());
            continue;
        }
        QAction *action = menu->addAction(icon, text);
        action->setEnabled(!e.value(QStringLiteral("disabled")).toBool());
        if (e.contains(QStringLiteral("contextId"))) {
            action->setProperty("contextText", e.value(QStringLiteral("contextText")));
            action->setProperty("contextId", e.value(QStringLiteral("contextId")));
        }
        const QString id = e.value(QStringLiteral("id")).toString();
        connect(action, &QAction::triggered, this, [this, id]() {
            Q_EMIT listTriggered(id);
        });
    }
}

void AppMenu::openList(const QVariantList &entries, QQuickItem *anchor, int index)
{
    if (!anchor || !anchor->window()) {
        return;
    }
    auto *menu = new QMenu();
    fillList(menu, entries);
    show(menu, anchor, index);
}

// Right-click on a list entry that has a context action (e.g. "Add to Favorites"): a one-item
// menu at the pointer.
void AppMenu::showContext(QMenu *menu, QAction *action, const QPointF &globalPos)
{
    const QString id = action->property("contextId").toString();
    auto *context = new QMenu(menu);
    context->setAttribute(Qt::WA_DeleteOnClose);
    QAction *item = context->addAction(action->property("contextText").toString());
    connect(item, &QAction::triggered, this, [this, id]() {
        Q_EMIT listTriggered(id);
        close();
    });
    context->winId();
    if (QWindow *handle = context->windowHandle()) {
        handle->setTransientParent(menu->windowHandle());
    }
    context->popup(globalPos.toPoint());
}

void AppMenu::show(QMenu *menu, QQuickItem *anchor, int index)
{
    if (m_menu) {
        QMenu *old = m_menu;
        m_menu = nullptr; // so its aboutToHide doesn't reset openIndex
        old->close();
    }
    menu->setAttribute(Qt::WA_DeleteOnClose);
    menu->installEventFilter(this);
    connect(menu, &QMenu::aboutToHide, this, [this, menu]() {
        if (m_menu == menu) {
            setOpenIndex(-1);
        }
    });
    m_menu = menu;

    // On Wayland the menu must be a popup of the bar's window.
    menu->winId();
    if (QWindow *handle = menu->windowHandle()) {
        handle->setTransientParent(anchor->window());
    }
    const QPointF below = anchor->mapToGlobal(QPointF(0, anchor->height()));
    menu->popup(below.toPoint());
    setOpenIndex(index);
}

void AppMenu::close()
{
    if (m_menu) {
        m_menu->close();
    }
    setOpenIndex(-1);
}

bool AppMenu::eventFilter(QObject *watched, QEvent *event)
{
    auto *menu = qobject_cast<QMenu *>(watched);
    if (!menu) {
        return false;
    }
    // QMenu would trigger an item on a right-click too; ours open the item's context action.
    if (event->type() == QEvent::MouseButtonPress || event->type() == QEvent::MouseButtonRelease) {
        auto *mouse = static_cast<QMouseEvent *>(event);
        if (mouse->button() == Qt::RightButton) {
            QAction *action = menu->actionAt(mouse->position().toPoint());
            if (action && action->property("contextId").isValid()) {
                if (event->type() == QEvent::MouseButtonRelease) {
                    showContext(menu, action, mouse->globalPosition());
                }
                return true;
            }
        }
    }
    if (menu != m_menu) {
        return false;
    }
    if (event->type() == QEvent::MouseMove) {
        auto *mouse = static_cast<QMouseEvent *>(event);
        if (!menu->rect().contains(mouse->position().toPoint())) {
            Q_EMIT pointerMovedWhileOpen(mouse->globalPosition());
        }
    } else if (event->type() == QEvent::KeyPress) {
        auto *key = static_cast<QKeyEvent *>(event);
        QAction *active = menu->activeAction();
        const bool hasSubmenu = active && active->menu();
        if (key->key() == Qt::Key_Left) {
            Q_EMIT stepRequested(-1);
            return true;
        }
        if (key->key() == Qt::Key_Right && !hasSubmenu) {
            Q_EMIT stepRequested(1);
            return true;
        }
    }
    return false;
}
