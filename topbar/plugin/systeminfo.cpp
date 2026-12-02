// SPDX-License-Identifier: GPL-2.0-or-later
#include "systeminfo.h"

#include <KIO/ApplicationLauncherJob>
#include <KIO/CommandLauncherJob>
#include <KService>
#include <Plasma/Containment>

#include <QFile>
#include <QIcon>
#include <QTextStream>

static QString osReleaseValue(const QString &key)
{
    for (const QString &path : {QStringLiteral("/etc/os-release"), QStringLiteral("/usr/lib/os-release")}) {
        QFile file(path);
        if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
            continue;
        }
        QTextStream in(&file);
        while (!in.atEnd()) {
            const QString line = in.readLine();
            if (line.startsWith(key + QLatin1Char('='))) {
                QString value = line.mid(key.size() + 1);
                if (value.size() >= 2 && (value.startsWith(QLatin1Char('"')) || value.startsWith(QLatin1Char('\'')))) {
                    value = value.mid(1, value.size() - 2);
                }
                return value;
            }
        }
        return {};
    }
    return {};
}

SystemInfo::SystemInfo(QObject *parent)
    : QObject(parent)
{
    m_distroName = osReleaseValue(QStringLiteral("NAME"));
    const QString logo = osReleaseValue(QStringLiteral("LOGO"));
    if (!logo.isEmpty() && QIcon::hasThemeIcon(logo)) {
        m_logo = logo;
        return;
    }
    // Some distributions install their logo outside the icon theme (e.g. /usr/share/icons/cachyos.svg).
    for (const QString &dir : {QStringLiteral("/usr/share/icons/"), QStringLiteral("/usr/share/pixmaps/")}) {
        for (const QString &ext : {QStringLiteral(".svg"), QStringLiteral(".png")}) {
            if (!logo.isEmpty() && QFile::exists(dir + logo + ext)) {
                m_logo = QUrl::fromLocalFile(dir + logo + ext).toString();
                return;
            }
        }
    }
    m_logo = QStringLiteral("start-here-kde");
}

void SystemInfo::openApplication(const QString &desktopName)
{
    const KService::Ptr service = KService::serviceByDesktopName(desktopName);
    if (!service) {
        qWarning() << "liquidshell: no application" << desktopName;
        return;
    }
    auto *job = new KIO::ApplicationLauncherJob(service);
    job->start();
}

void SystemInfo::openSettings(const QString &module)
{
    auto *job = new KIO::CommandLauncherJob(QStringLiteral("systemsettings"), {module});
    job->setDesktopName(QStringLiteral("systemsettings"));
    job->start();
}


QObject *SystemInfo::addApplet(QObject *containment, const QString &plugin)
{
    auto *c = qobject_cast<Plasma::Containment *>(containment);
    if (!c) {
        qWarning() << "liquidshell: not a containment" << containment;
        return nullptr;
    }
    return c->createApplet(plugin);
}
