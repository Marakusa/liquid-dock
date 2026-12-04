// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <QAbstractListModel>
#include <QColor>
#include <QDBusMessage>
#include <QIcon>
#include <QList>
#include <QQuickPaintedItem>
#include <QtQmlIntegration>

class QDBusServiceWatcher;

// Other apps' tray icons (StatusNotifierItem, the freedesktop/KDE system tray protocol). We are
// a StatusNotifierHost: kded's StatusNotifierWatcher keeps the list of items, and each item is
// read over D-Bus. The bar shows them as plain white symbols (TrayIcon), and their menus in our
// own popups (DBusMenuModel).
class TrayItems : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT

public:
    enum Roles {
        KeyRole = Qt::UserRole + 1,
        TitleRole,
        SubtitleRole,
        IconRole,
        StatusRole,
        ServiceRole,
        MenuPathRole,
        ItemIsMenuRole,
    };

    explicit TrayItems(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    // The item's own actions; x and y are where on screen (for apps that place a window there).
    Q_INVOKABLE void activate(int row, int x, int y);
    Q_INVOKABLE void secondaryActivate(int row, int x, int y);
    // delta in wheel steps of 120; vertical unless horizontal is set.
    Q_INVOKABLE void scroll(int row, int delta, bool horizontal);

private Q_SLOTS:
    void itemRegistered(const QString &address);
    void itemUnregistered(const QString &address);
    void itemChanged(const QDBusMessage &message);
    void itemStatusChanged(const QString &status, const QDBusMessage &message);

private:
    struct Item {
        QString key; // the watcher's "service/path"
        QString service;
        QString path;
        QString owner; // unique bus name, which signals come from
        QString title;
        QString subtitle;
        QString status;
        QIcon icon;
        QString menuPath;
        bool itemIsMenu = false;
    };

    void registerHost();
    void readItems();
    void readProperties(const QString &key);
    int indexOf(const QString &key) const;
    int indexOfSender(const QDBusMessage &message) const;
    void call(int row, const QString &method, const QVariantList &args);

    QList<Item> m_items;
    QString m_hostName;
    QDBusServiceWatcher *m_watcherWatcher = nullptr;
};

// An icon drawn as a solid silhouette in one colour (white in the bar), whatever its own colours.
// `source` is a QIcon or a theme icon name.
class TrayIcon : public QQuickPaintedItem
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QVariant source READ source WRITE setSource NOTIFY sourceChanged)
    Q_PROPERTY(QColor color READ color WRITE setColor NOTIFY colorChanged)

public:
    explicit TrayIcon(QQuickItem *parent = nullptr);

    QVariant source() const
    {
        return m_source;
    }
    void setSource(const QVariant &source);
    QColor color() const
    {
        return m_color;
    }
    void setColor(const QColor &color);

    void paint(QPainter *painter) override;

Q_SIGNALS:
    void sourceChanged();
    void colorChanged();

private:
    QVariant m_source;
    QIcon m_icon;
    QColor m_color = Qt::white;
};
