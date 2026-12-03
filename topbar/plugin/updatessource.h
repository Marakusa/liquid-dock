// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <QDateTime>
#include <QFileSystemWatcher>
#include <QObject>
#include <QStringList>
#include <QTimer>
#include <QtQmlIntegration>

// Pending system updates, as found by cachy-update / arch-update. Its timer checks for updates
// once a day and writes the result to ~/.local/state/arch-update/last_updates_check (one per
// line); this watches that file, and also runs a check itself when the last one is over an hour
// old.
class UpdatesSource : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QStringList packages READ packages NOTIFY changed)
    Q_PROPERTY(int count READ count NOTIFY changed)
    Q_PROPERTY(bool installed READ installed CONSTANT)
    // A check started from here is running.
    Q_PROPERTY(bool checking READ checking NOTIFY checkingChanged)
    // When updates were last checked for (invalid if never).
    Q_PROPERTY(QDateTime lastChecked READ lastChecked NOTIFY changed)

public:
    explicit UpdatesSource(QObject *parent = nullptr);

    QStringList packages() const
    {
        return m_packages;
    }
    int count() const
    {
        return m_packages.size();
    }
    bool installed() const;
    bool checking() const
    {
        return m_checking;
    }
    QDateTime lastChecked() const
    {
        return m_lastChecked;
    }

    // Installs the updates: opens Liquid Settings' Software Update page and starts them there,
    // or without Liquid Settings, opens a terminal running arch-update.
    Q_INVOKABLE void update();
    // Checks for new updates in the background (the file changes when it's done).
    Q_INVOKABLE void check();

Q_SIGNALS:
    void changed();
    void checkingChanged();

private:
    void reload();
    QString stateDir() const;

    void checkIfStale();

    QFileSystemWatcher m_watcher;
    QTimer m_checkTimer;
    QStringList m_packages;
    QDateTime m_lastChecked;
    bool m_checking = false;
};
