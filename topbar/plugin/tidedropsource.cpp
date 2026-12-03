// SPDX-License-Identifier: GPL-2.0-or-later
#include "tidedropsource.h"

#include <KIO/CommandLauncherJob>
#include <KIO/OpenUrlJob>

#include <QClipboard>
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDBusServiceWatcher>
#include <QGuiApplication>
#include <QJsonDocument>
#include <QMimeData>
#include <QStandardPaths>
#include <QUrl>

using namespace Qt::Literals::StringLiterals;

namespace
{
const auto Service = u"org.kde.tidedrop"_s;
const auto Path = u"/TideDrop"_s;
const auto Interface = u"org.kde.tidedrop"_s;
const auto BarName = u"org.kde.liquidshell.TideDropBar"_s;

// Several bars (one per screen) share the one D-Bus name.
int s_barRefs = 0;
}

TideDropSource::TideDropSource(QObject *parent)
    : QObject(parent)
    , m_watcher(new QDBusServiceWatcher(Service, QDBusConnection::sessionBus(),
                                        QDBusServiceWatcher::WatchForRegistration | QDBusServiceWatcher::WatchForUnregistration, this))
{
    if (!installed())
        return;
    if (s_barRefs++ == 0)
        QDBusConnection::sessionBus().registerService(BarName);

    QDBusConnection::sessionBus().connect(Service, Path, Interface, u"Changed"_s, this, SLOT(onChanged(QString)));
    connect(m_watcher, &QDBusServiceWatcher::serviceRegistered, this, &TideDropSource::connectDaemon);
    connect(m_watcher, &QDBusServiceWatcher::serviceUnregistered, this, [this] {
        m_running = false;
        m_status.clear();
        m_devices.clear();
        m_recent.clear();
        m_transfers.clear();
        Q_EMIT statusChanged();
        Q_EMIT devicesChanged();
        Q_EMIT recentChanged();
        Q_EMIT transfersChanged();
    });

    if (QDBusConnection::sessionBus().interface()->isServiceRegistered(Service))
        connectDaemon();
    else
        QDBusConnection::sessionBus().interface()->startService(Service); // D-Bus activation
}

TideDropSource::~TideDropSource()
{
    if (installed() && --s_barRefs == 0)
        QDBusConnection::sessionBus().unregisterService(BarName);
}

bool TideDropSource::installed() const
{
    static const bool found = !QStandardPaths::findExecutable(u"tidedropd"_s).isEmpty();
    return found;
}

bool TideDropSource::receiving() const
{
    for (const auto &t : m_transfers)
        if (!t.toMap().value(u"upload"_s).toBool())
            return true;
    return false;
}

void TideDropSource::connectDaemon()
{
    m_running = true;
    for (const auto &what : {u"status"_s, u"devices"_s, u"recent"_s, u"transfers"_s})
        fetch(what);
}

void TideDropSource::onChanged(const QString &what)
{
    fetch(what);
}

void TideDropSource::fetch(const QString &what)
{
    static const QHash<QString, QString> methods{
        {u"status"_s, u"Status"_s}, {u"devices"_s, u"Devices"_s}, {u"recent"_s, u"RecentItems"_s}, {u"transfers"_s, u"Transfers"_s}};
    const QString method = methods.value(what);
    if (method.isEmpty())
        return;
    const auto msg = QDBusMessage::createMethodCall(Service, Path, Interface, method);
    auto *watcher = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(msg), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, what](QDBusPendingCallWatcher *w) {
        w->deleteLater();
        const QDBusPendingReply<QString> reply = *w;
        if (reply.isError())
            return;
        const QVariant v = QJsonDocument::fromJson(reply.value().toUtf8()).toVariant();
        if (what == u"status"_s) {
            m_running = true;
            m_status = v.toMap();
            Q_EMIT statusChanged();
        } else if (what == u"devices"_s) {
            m_devices = v.toList();
            Q_EMIT devicesChanged();
        } else if (what == u"recent"_s) {
            m_recent = v.toList();
            Q_EMIT recentChanged();
        } else {
            m_transfers = v.toList();
            Q_EMIT transfersChanged();
        }
    });
}

void TideDropSource::call(const QString &method, const QVariantList &args)
{
    auto msg = QDBusMessage::createMethodCall(Service, Path, Interface, method);
    msg.setArguments(args);
    QDBusConnection::sessionBus().asyncCall(msg);
}

void TideDropSource::copy(const QString &id)
{
    call(u"Copy"_s, {id});
}

void TideDropSource::setPaused(bool paused)
{
    call(u"SetPaused"_s, {paused});
}

void TideDropSource::sendFiles(const QVariantList &urls)
{
    QStringList paths;
    for (const auto &u : urls) {
        const QUrl url = u.toUrl();
        if (url.isLocalFile())
            paths << url.toLocalFile();
        else if (u.toString().startsWith(u'/'))
            paths << u.toString();
    }
    if (!paths.isEmpty())
        call(u"SendFiles"_s, {paths});
}

void TideDropSource::cancelTransfer(const QString &id)
{
    call(u"CancelTransfer"_s, {id});
}

void TideDropSource::clearRecent()
{
    call(u"ClearRecent"_s);
}

void TideDropSource::requestPairingLink()
{
    const auto msg = QDBusMessage::createMethodCall(Service, Path, Interface, u"PairingLink"_s);
    auto *watcher = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(msg), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this](QDBusPendingCallWatcher *w) {
        w->deleteLater();
        const QDBusPendingReply<QString> reply = *w;
        Q_EMIT pairingLinkReady(reply.isError() ? QString() : reply.value());
    });
}

void TideDropSource::copyPairingLink(const QString &link)
{
    auto *mime = new QMimeData;
    mime->setText(link);
    mime->setData(u"x-kde-passwordManagerHint"_s, "secret");
    QGuiApplication::clipboard()->setMimeData(mime);
}

void TideDropSource::removeDevice(const QString &id)
{
    auto msg = QDBusMessage::createMethodCall(Service, Path, Interface, u"RemoveDevice"_s);
    msg.setArguments({id});
    auto *watcher = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(msg, 60'000), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, id](QDBusPendingCallWatcher *w) {
        w->deleteLater();
        const QDBusPendingReply<QString> reply = *w;
        Q_EMIT removeFinished(id, reply.isError() ? reply.error().message() : reply.value());
    });
}

void TideDropSource::openSettings(const QString &subPage)
{
    auto *job = new KIO::CommandLauncherJob(u"liquid-settings"_s, {subPage.isEmpty() ? u"tidedrop"_s : u"tidedrop/"_s + subPage});
    job->setDesktopName(u"org.kde.liquidsettings"_s);
    job->start();
}

void TideDropSource::openFile(const QString &path)
{
    auto *job = new KIO::OpenUrlJob(QUrl::fromLocalFile(path));
    job->start();
}
