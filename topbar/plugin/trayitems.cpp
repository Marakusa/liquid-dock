// SPDX-License-Identifier: GPL-2.0-or-later
#include "trayitems.h"

#include <QCoreApplication>
#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusObjectPath>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDBusServiceWatcher>
#include <QDBusVariant>
#include <QDirIterator>
#include <QFileInfo>
#include <QImage>
#include <QPainter>
#include <QQuickWindow>
#include <QTextDocumentFragment>
#include <QtEndian>

static const QString s_watcherService = QStringLiteral("org.kde.StatusNotifierWatcher");
static const QString s_watcherPath = QStringLiteral("/StatusNotifierWatcher");
static const QString s_watcherInterface = QStringLiteral("org.kde.StatusNotifierWatcher");
static const QString s_itemInterface = QStringLiteral("org.kde.StatusNotifierItem");
static const QString s_propertiesInterface = QStringLiteral("org.freedesktop.DBus.Properties");

// a(iiay): images as ARGB32 in network byte order. Takes the largest.
static QImage readPixmaps(const QDBusArgument &arg)
{
    QImage best;
    arg.beginArray();
    while (!arg.atEnd()) {
        int width = 0;
        int height = 0;
        QByteArray data;
        arg.beginStructure();
        arg >> width >> height >> data;
        arg.endStructure();
        if (width <= 0 || height <= 0 || data.size() < qsizetype(width) * height * 4 || width * height <= best.width() * best.height()) {
            continue;
        }
        QImage image(width, height, QImage::Format_ARGB32);
        const auto *source = reinterpret_cast<const quint32 *>(data.constData());
        for (int y = 0; y < height; ++y) {
            auto *line = reinterpret_cast<quint32 *>(image.scanLine(y));
            for (int x = 0; x < width; ++x) {
                line[x] = qFromBigEndian(source[y * width + x]);
            }
        }
        best = image;
    }
    arg.endArray();
    return best;
}

static QImage readPixmaps(const QVariant &value)
{
    if (!value.canConvert<QDBusArgument>()) {
        return {};
    }
    return readPixmaps(value.value<QDBusArgument>());
}

// IconName may be a theme name, a name inside the app's own IconThemePath, or a file.
static QIcon resolveIcon(const QString &name, const QString &themePath, const QVariant &pixmaps)
{
    if (!name.isEmpty()) {
        if (name.startsWith(QLatin1Char('/')) && QFileInfo::exists(name)) {
            return QIcon(name);
        }
        if (!themePath.isEmpty()) {
            QDirIterator it(themePath,
                            {name + QStringLiteral(".svg"), name + QStringLiteral(".svgz"), name + QStringLiteral(".png"), name + QStringLiteral(".xpm")},
                            QDir::Files, QDirIterator::Subdirectories);
            QString best;
            while (it.hasNext()) {
                const QString file = it.next();
                // Prefer scalable, then whatever comes first.
                if (best.isEmpty() || file.contains(QLatin1String(".svg"))) {
                    best = file;
                }
            }
            if (!best.isEmpty()) {
                return QIcon(best);
            }
        }
        const QIcon themed = QIcon::fromTheme(name);
        if (!themed.isNull()) {
            return themed;
        }
    }
    const QImage image = readPixmaps(pixmaps);
    if (!image.isNull()) {
        return QIcon(QPixmap::fromImage(image));
    }
    return {};
}

TrayItems::TrayItems(QObject *parent)
    : QAbstractListModel(parent)
{
    QDBusConnection bus = QDBusConnection::sessionBus();
    m_hostName = QStringLiteral("org.kde.StatusNotifierHost-%1-liquidshell").arg(QCoreApplication::applicationPid());
    bus.interface()->registerService(m_hostName, QDBusConnectionInterface::DontQueueService);

    bus.connect(s_watcherService, s_watcherPath, s_watcherInterface, QStringLiteral("StatusNotifierItemRegistered"), this,
                SLOT(itemRegistered(QString)));
    bus.connect(s_watcherService, s_watcherPath, s_watcherInterface, QStringLiteral("StatusNotifierItemUnregistered"), this,
                SLOT(itemUnregistered(QString)));

    // When the watcher (re)starts, register with it again and take its list.
    m_watcherWatcher = new QDBusServiceWatcher(s_watcherService, bus, QDBusServiceWatcher::WatchForRegistration, this);
    connect(m_watcherWatcher, &QDBusServiceWatcher::serviceRegistered, this, [this]() {
        registerHost();
        readItems();
    });

    // The watcher is a kded module (normally loaded at login already).
    QDBusMessage load = QDBusMessage::createMethodCall(QStringLiteral("org.kde.kded6"), QStringLiteral("/kded"), QStringLiteral("org.kde.kded6"),
                                                       QStringLiteral("loadModule"));
    load << QStringLiteral("statusnotifierwatcher");
    auto *watcher = new QDBusPendingCallWatcher(bus.asyncCall(load), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this](QDBusPendingCallWatcher *call) {
        call->deleteLater();
        registerHost();
        readItems();
    });
}

void TrayItems::registerHost()
{
    QDBusMessage call = QDBusMessage::createMethodCall(s_watcherService, s_watcherPath, s_watcherInterface, QStringLiteral("RegisterStatusNotifierHost"));
    call << m_hostName;
    QDBusConnection::sessionBus().asyncCall(call);
}

void TrayItems::readItems()
{
    QDBusMessage call = QDBusMessage::createMethodCall(s_watcherService, s_watcherPath, s_propertiesInterface, QStringLiteral("Get"));
    call << s_watcherInterface << QStringLiteral("RegisteredStatusNotifierItems");
    auto *watcher = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(call), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this](QDBusPendingCallWatcher *call) {
        call->deleteLater();
        const QDBusPendingReply<QDBusVariant> reply = *call;
        if (!reply.isValid()) {
            return;
        }
        const QStringList addresses = reply.value().variant().toStringList();
        // Drop the ones that went away while we weren't listening, add the new ones.
        for (int i = m_items.size() - 1; i >= 0; --i) {
            if (!addresses.contains(m_items.at(i).key)) {
                itemUnregistered(m_items.at(i).key);
            }
        }
        for (const QString &address : addresses) {
            itemRegistered(address);
        }
    });
}

void TrayItems::itemRegistered(const QString &address)
{
    if (address.isEmpty() || indexOf(address) >= 0) {
        return;
    }
    Item item;
    item.key = address;
    const int slash = address.indexOf(QLatin1Char('/'));
    item.service = slash > 0 ? address.left(slash) : address;
    item.path = slash > 0 ? address.mid(slash) : QStringLiteral("/StatusNotifierItem");

    QDBusConnection bus = QDBusConnection::sessionBus();
    item.owner = bus.interface()->serviceOwner(item.service).value();
    if (item.owner.isEmpty()) {
        item.owner = item.service;
    }
    for (const char *signal : {"NewIcon", "NewAttentionIcon", "NewOverlayIcon", "NewTitle", "NewToolTip", "NewMenu"}) {
        bus.connect(item.service, item.path, s_itemInterface, QString::fromLatin1(signal), this, SLOT(itemChanged(QDBusMessage)));
    }
    bus.connect(item.service, item.path, s_itemInterface, QStringLiteral("NewStatus"), this, SLOT(itemStatusChanged(QString, QDBusMessage)));

    beginInsertRows(QModelIndex(), m_items.size(), m_items.size());
    m_items.append(item);
    endInsertRows();
    readProperties(address);
}

void TrayItems::itemUnregistered(const QString &address)
{
    const int row = indexOf(address);
    if (row < 0) {
        return;
    }
    const Item &item = m_items.at(row);
    QDBusConnection bus = QDBusConnection::sessionBus();
    for (const char *signal : {"NewIcon", "NewAttentionIcon", "NewOverlayIcon", "NewTitle", "NewToolTip", "NewMenu"}) {
        bus.disconnect(item.service, item.path, s_itemInterface, QString::fromLatin1(signal), this, SLOT(itemChanged(QDBusMessage)));
    }
    bus.disconnect(item.service, item.path, s_itemInterface, QStringLiteral("NewStatus"), this, SLOT(itemStatusChanged(QString, QDBusMessage)));
    beginRemoveRows(QModelIndex(), row, row);
    m_items.removeAt(row);
    endRemoveRows();
}

void TrayItems::itemChanged(const QDBusMessage &message)
{
    const int row = indexOfSender(message);
    if (row >= 0) {
        readProperties(m_items.at(row).key);
    }
}

void TrayItems::itemStatusChanged(const QString &status, const QDBusMessage &message)
{
    Q_UNUSED(status)
    itemChanged(message);
}

void TrayItems::readProperties(const QString &key)
{
    const int row = indexOf(key);
    if (row < 0) {
        return;
    }
    const Item &item = m_items.at(row);
    QDBusMessage call = QDBusMessage::createMethodCall(item.service, item.path, s_propertiesInterface, QStringLiteral("GetAll"));
    call << s_itemInterface;
    auto *watcher = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(call), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, key](QDBusPendingCallWatcher *call) {
        call->deleteLater();
        const QDBusPendingReply<QVariantMap> reply = *call;
        const int row = indexOf(key);
        if (!reply.isValid() || row < 0) {
            return;
        }
        const QVariantMap p = reply.value();
        Item &item = m_items[row];

        item.status = p.value(QStringLiteral("Status")).toString();
        item.itemIsMenu = p.value(QStringLiteral("ItemIsMenu")).toBool();
        item.menuPath = p.value(QStringLiteral("Menu")).value<QDBusObjectPath>().path();
        if (item.menuPath == QLatin1String("/")) {
            item.menuPath.clear();
        }

        QString tipTitle;
        QString tipText;
        if (p.value(QStringLiteral("ToolTip")).canConvert<QDBusArgument>()) {
            // (sa(iiay)ss): icon name, icon pixmaps, title, text
            const QDBusArgument arg = p.value(QStringLiteral("ToolTip")).value<QDBusArgument>();
            QString tipIcon;
            arg.beginStructure();
            arg >> tipIcon;
            readPixmaps(arg);
            arg >> tipTitle >> tipText;
            arg.endStructure();
        }
        const QString title = p.value(QStringLiteral("Title")).toString();
        item.title = !title.isEmpty() ? title : !tipTitle.isEmpty() ? tipTitle : p.value(QStringLiteral("Id")).toString();
        item.subtitle = QTextDocumentFragment::fromHtml(tipText).toPlainText().simplified();
        if (item.subtitle == item.title) {
            item.subtitle.clear();
        }

        const QString themePath = p.value(QStringLiteral("IconThemePath")).toString();
        QIcon icon;
        if (item.status == QLatin1String("NeedsAttention")) {
            icon = resolveIcon(p.value(QStringLiteral("AttentionIconName")).toString(), themePath, p.value(QStringLiteral("AttentionIconPixmap")));
        }
        if (icon.isNull()) {
            icon = resolveIcon(p.value(QStringLiteral("IconName")).toString(), themePath, p.value(QStringLiteral("IconPixmap")));
        }
        if (icon.isNull()) {
            icon = QIcon::fromTheme(QStringLiteral("application-x-executable"));
        }
        item.icon = icon;

        const QModelIndex changed = index(row);
        Q_EMIT dataChanged(changed, changed);
    });
}

int TrayItems::indexOf(const QString &key) const
{
    for (int i = 0; i < m_items.size(); ++i) {
        if (m_items.at(i).key == key) {
            return i;
        }
    }
    return -1;
}

int TrayItems::indexOfSender(const QDBusMessage &message) const
{
    for (int i = 0; i < m_items.size(); ++i) {
        const Item &item = m_items.at(i);
        if ((item.owner == message.service() || item.service == message.service()) && item.path == message.path()) {
            return i;
        }
    }
    return -1;
}

int TrayItems::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_items.size();
}

QVariant TrayItems::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= m_items.size()) {
        return {};
    }
    const Item &item = m_items.at(index.row());
    switch (role) {
    case KeyRole:
        return item.key;
    case Qt::DisplayRole:
    case TitleRole:
        return item.title;
    case SubtitleRole:
        return item.subtitle;
    case IconRole:
        return item.icon;
    case StatusRole:
        return item.status;
    case ServiceRole:
        return item.service;
    case MenuPathRole:
        return item.menuPath;
    case ItemIsMenuRole:
        return item.itemIsMenu;
    }
    return {};
}

QHash<int, QByteArray> TrayItems::roleNames() const
{
    return {
        {KeyRole, "key"},
        {TitleRole, "title"},
        {SubtitleRole, "subtitle"},
        {IconRole, "icon"},
        {StatusRole, "status"},
        {ServiceRole, "service"},
        {MenuPathRole, "menuPath"},
        {ItemIsMenuRole, "itemIsMenu"},
    };
}

void TrayItems::call(int row, const QString &method, const QVariantList &args)
{
    if (row < 0 || row >= m_items.size()) {
        return;
    }
    const Item &item = m_items.at(row);
    QDBusMessage message = QDBusMessage::createMethodCall(item.service, item.path, s_itemInterface, method);
    message.setArguments(args);
    QDBusConnection::sessionBus().asyncCall(message);
}

void TrayItems::activate(int row, int x, int y)
{
    call(row, QStringLiteral("Activate"), {x, y});
}

void TrayItems::secondaryActivate(int row, int x, int y)
{
    call(row, QStringLiteral("SecondaryActivate"), {x, y});
}

void TrayItems::scroll(int row, int delta, bool horizontal)
{
    call(row, QStringLiteral("Scroll"), {delta, horizontal ? QStringLiteral("horizontal") : QStringLiteral("vertical")});
}

TrayIcon::TrayIcon(QQuickItem *parent)
    : QQuickPaintedItem(parent)
{
    setAntialiasing(true);
}

void TrayIcon::setSource(const QVariant &source)
{
    m_source = source;
    if (source.metaType() == QMetaType::fromType<QIcon>()) {
        m_icon = source.value<QIcon>();
    } else {
        m_icon = QIcon::fromTheme(source.toString());
    }
    Q_EMIT sourceChanged();
    update();
}

void TrayIcon::setColor(const QColor &color)
{
    if (color == m_color) {
        return;
    }
    m_color = color;
    Q_EMIT colorChanged();
    update();
}

void TrayIcon::paint(QPainter *painter)
{
    if (m_icon.isNull() || width() <= 0 || height() <= 0) {
        return;
    }
    const qreal dpr = window() ? window()->effectiveDevicePixelRatio() : 1.0;
    const QSize logical = QSizeF(width(), height()).toSize();
    QImage image = m_icon.pixmap(logical, dpr).toImage().convertToFormat(QImage::Format_ARGB32_Premultiplied);
    if (image.isNull()) {
        return;
    }
    // Keep only the shape: every pixel becomes the colour, at its own opacity.
    {
        QPainter tint(&image);
        tint.setCompositionMode(QPainter::CompositionMode_SourceIn);
        tint.fillRect(image.rect(), m_color);
    }
    const QSizeF drawn = QSizeF(image.size()) / image.devicePixelRatio();
    const QSizeF scaled = drawn.scaled(QSizeF(width(), height()), Qt::KeepAspectRatio);
    const QRectF target((width() - scaled.width()) / 2, (height() - scaled.height()) / 2, scaled.width(), scaled.height());
    painter->setRenderHint(QPainter::SmoothPixmapTransform);
    painter->drawImage(target, image);
}
