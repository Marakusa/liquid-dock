// SPDX-License-Identifier: GPL-2.0-or-later
#include "updatessource.h"

#include <KIO/CommandLauncherJob>
#include <KTerminalLauncherJob>

#include <QDir>
#include <QFile>
#include <QProcess>
#include <QStandardPaths>

UpdatesSource::UpdatesSource(QObject *parent)
    : QObject(parent)
{
    const QString dir = stateDir();
    QDir().mkpath(dir);
    m_watcher.addPath(dir);
    // The file is rewritten (often replaced), so watch the directory and re-add the file.
    connect(&m_watcher, &QFileSystemWatcher::directoryChanged, this, &UpdatesSource::reload);
    connect(&m_watcher, &QFileSystemWatcher::fileChanged, this, &UpdatesSource::reload);
    reload();

    // Check soon after login, then every hour, unless a check (ours or cachy-update's) ran
    // within the hour.
    connect(&m_checkTimer, &QTimer::timeout, this, &UpdatesSource::checkIfStale);
    m_checkTimer.start(std::chrono::hours(1));
    QTimer::singleShot(std::chrono::minutes(1), this, &UpdatesSource::checkIfStale);
}

void UpdatesSource::checkIfStale()
{
    if (installed() && (!m_lastChecked.isValid() || m_lastChecked.secsTo(QDateTime::currentDateTime()) >= 55 * 60)) {
        check();
    }
}

QString UpdatesSource::stateDir() const
{
    QString base = qEnvironmentVariable("XDG_STATE_HOME");
    if (base.isEmpty()) {
        base = QDir::homePath() + QStringLiteral("/.local/state");
    }
    return base + QStringLiteral("/arch-update");
}

bool UpdatesSource::installed() const
{
    return !QStandardPaths::findExecutable(QStringLiteral("arch-update")).isEmpty();
}

void UpdatesSource::reload()
{
    const QString path = stateDir() + QStringLiteral("/last_updates_check");
    if (QFile::exists(path) && !m_watcher.files().contains(path)) {
        m_watcher.addPath(path);
    }
    QStringList packages;
    QFile file(path);
    if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        const QString text = QString::fromUtf8(file.readAll());
        for (const QString &line : text.split(QLatin1Char('\n'))) {
            const QString trimmed = line.trimmed();
            if (!trimmed.isEmpty()) {
                packages << trimmed;
            }
        }
    }
    // last_updates_check_time: the check's time in seconds since the epoch, on the first line.
    QDateTime lastChecked;
    QFile timeFile(stateDir() + QStringLiteral("/last_updates_check_time"));
    if (timeFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
        bool ok = false;
        const qint64 seconds = QString::fromUtf8(timeFile.readLine()).trimmed().toLongLong(&ok);
        if (ok && seconds > 0) {
            lastChecked = QDateTime::fromSecsSinceEpoch(seconds);
        }
    }
    if (packages != m_packages || lastChecked != m_lastChecked) {
        m_packages = packages;
        m_lastChecked = lastChecked;
        Q_EMIT changed();
    }
}

void UpdatesSource::update()
{
    // Liquid Settings' Software Update page installs them in place, with per-package progress.
    if (!QStandardPaths::findExecutable(QStringLiteral("liquid-settings")).isEmpty()) {
        auto *job = new KIO::CommandLauncherJob(QStringLiteral("liquid-settings"),
                                                {QStringLiteral("general/software-update"), QStringLiteral("--action"), QStringLiteral("update")});
        job->setDesktopName(QStringLiteral("org.kde.liquidsettings"));
        job->start();
        return;
    }
    auto *job = new KTerminalLauncherJob(QStringLiteral("arch-update"));
    job->start();
}

void UpdatesSource::check()
{
    if (m_checking) {
        return;
    }
    auto *process = new QProcess(this);
    process->setProgram(QStringLiteral("arch-update"));
    process->setArguments({QStringLiteral("--check")});
    process->setStandardOutputFile(QProcess::nullDevice());
    process->setStandardErrorFile(QProcess::nullDevice());
    auto done = [this, process] {
        process->deleteLater();
        m_checking = false;
        Q_EMIT checkingChanged();
        reload();
    };
    connect(process, &QProcess::finished, this, done);
    connect(process, &QProcess::errorOccurred, this, [process, done](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart) {
            done();
        }
    });
    m_checking = true;
    Q_EMIT checkingChanged();
    process->start();
}
