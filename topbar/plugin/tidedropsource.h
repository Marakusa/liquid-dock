// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <QObject>
#include <QVariantList>
#include <QtQmlIntegration>

class QDBusServiceWatcher;

// TideDrop (shared clipboard and file sending between your devices) as seen by the bar: the
// tidedropd daemon's state, devices, recent items and transfers, over D-Bus
// (org.kde.tidedrop /TideDrop). While the bar shows TideDrop it holds the D-Bus name
// org.kde.liquidshell.TideDropBar, which tells tidedropd to hide its own tray icon.
class TideDropSource : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    // tidedropd is installed (it's started on demand).
    Q_PROPERTY(bool installed READ installed CONSTANT)
    Q_PROPERTY(bool running READ running NOTIFY statusChanged)
    Q_PROPERTY(bool configured READ configured NOTIFY statusChanged)
    Q_PROPERTY(bool online READ online NOTIFY statusChanged)
    Q_PROPERTY(bool paused READ paused NOTIFY statusChanged)
    // loading, unconfigured, connecting, online, offline, error
    Q_PROPERTY(QString state READ state NOTIFY statusChanged)
    Q_PROPERTY(QString statusText READ statusText NOTIFY statusChanged)
    // [{id, name, online, self, lastSeen}]
    Q_PROPERTY(QVariantList devices READ devices NOTIFY devicesChanged)
    // [{id, type (text/image/file), text, thumbnail, path, from, incoming, time}]
    Q_PROPERTY(QVariantList recent READ recent NOTIFY recentChanged)
    // [{id, name, upload, size, done}]
    Q_PROPERTY(QVariantList transfers READ transfers NOTIFY transfersChanged)
    // Something is arriving.
    Q_PROPERTY(bool receiving READ receiving NOTIFY transfersChanged)

public:
    explicit TideDropSource(QObject *parent = nullptr);
    ~TideDropSource() override;

    bool installed() const;
    bool running() const
    {
        return m_running;
    }
    bool configured() const
    {
        return m_status.value(QStringLiteral("configured")).toBool();
    }
    bool online() const
    {
        return m_status.value(QStringLiteral("online")).toBool();
    }
    bool paused() const
    {
        return m_status.value(QStringLiteral("paused")).toBool();
    }
    QString state() const
    {
        return m_running ? m_status.value(QStringLiteral("state")).toString() : QStringLiteral("loading");
    }
    QString statusText() const
    {
        return m_status.value(QStringLiteral("statusText")).toString();
    }
    QVariantList devices() const
    {
        return m_devices;
    }
    QVariantList recent() const
    {
        return m_recent;
    }
    QVariantList transfers() const
    {
        return m_transfers;
    }
    bool receiving() const;

    Q_INVOKABLE void copy(const QString &id);
    Q_INVOKABLE void setPaused(bool paused);
    // Local files or file:// URLs.
    Q_INVOKABLE void sendFiles(const QVariantList &urls);
    Q_INVOKABLE void cancelTransfer(const QString &id);
    Q_INVOKABLE void clearRecent();
    // Fetches the pairing link (pairingLinkReady) for the Add Device QR code.
    Q_INVOKABLE void requestPairingLink();
    // Copies the pairing link, marked so clipboard managers (and TideDrop) don't keep it.
    Q_INVOKABLE void copyPairingLink(const QString &link);
    // Calls back with an error message, empty on success (removeFinished).
    Q_INVOKABLE void removeDevice(const QString &id);
    // Opens Liquid Settings at the TideDrop page (or a sub-page, e.g. "add").
    Q_INVOKABLE void openSettings(const QString &subPage = {});
    Q_INVOKABLE void openFile(const QString &path);

Q_SIGNALS:
    void statusChanged();
    void devicesChanged();
    void recentChanged();
    void transfersChanged();
    void pairingLinkReady(const QString &link);
    void removeFinished(const QString &id, const QString &error);

private Q_SLOTS:
    void onChanged(const QString &what);

private:
    void connectDaemon();
    void fetch(const QString &what);
    void call(const QString &method, const QVariantList &args = {});

    QDBusServiceWatcher *m_watcher;
    bool m_running = false;
    QVariantMap m_status;
    QVariantList m_devices;
    QVariantList m_recent;
    QVariantList m_transfers;
};
