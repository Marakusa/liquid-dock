// SPDX-License-Identifier: GPL-2.0-or-later
#include "applications.h"

#include <KConfigGroup>
#include <KIO/ApplicationLauncherJob>
#include <KService>
#include <KServiceGroup>
#include <KSharedConfig>

static KConfigGroup favoritesGroup()
{
    return KSharedConfig::openConfig(QStringLiteral("liquidshellrc"))->group(QStringLiteral("Favorites"));
}

Applications::Applications(QObject *parent)
    : QObject(parent)
{
    m_favorites = favoritesGroup().readEntry("Applications", QStringList());
}

void Applications::save()
{
    KConfigGroup group = favoritesGroup();
    group.writeEntry("Applications", m_favorites);
    group.sync();
    Q_EMIT favoritesChanged();
}

QVariantMap Applications::appEntry(const QString &storageId, const QString &name, const QString &icon) const
{
    const bool favorite = m_favorites.contains(storageId);
    return {
        {QStringLiteral("id"), QString(QStringLiteral("app:") + storageId)},
        {QStringLiteral("text"), name},
        {QStringLiteral("icon"), icon},
        {QStringLiteral("contextText"), favorite ? QStringLiteral("Remove from Favorites") : QStringLiteral("Add to Favorites")},
        {QStringLiteral("contextId"), QString((favorite ? QStringLiteral("fav:remove:") : QStringLiteral("fav:add:")) + storageId)},
    };
}

QVariantList Applications::favoriteEntries() const
{
    QVariantList entries;
    for (const QString &id : m_favorites) {
        const KService::Ptr service = KService::serviceByStorageId(id);
        if (service && !service->noDisplay()) {
            entries.append(appEntry(id, service->name(), service->icon()));
        }
    }
    return entries;
}

QVariantList Applications::groupEntries(const QString &path) const
{
    QVariantList entries;
    const KServiceGroup::Ptr group = KServiceGroup::group(path);
    if (!group || !group->isValid()) {
        return entries;
    }
    const KServiceGroup::List list = group->entries(true /* sorted */, true /* no NoDisplay */, false, false);
    for (const KSycocaEntry::Ptr &entry : list) {
        if (entry->isType(KST_KServiceGroup)) {
            const KServiceGroup::Ptr sub(static_cast<KServiceGroup *>(entry.data()));
            if (sub->noDisplay() || sub->childCount() == 0) {
                continue;
            }
            const QVariantList children = groupEntries(sub->relPath());
            if (children.isEmpty()) {
                continue;
            }
            entries.append(QVariantMap{
                {QStringLiteral("text"), sub->caption()},
                {QStringLiteral("icon"), sub->icon()},
                {QStringLiteral("children"), children},
            });
        } else if (entry->isType(KST_KService)) {
            const KService::Ptr service(static_cast<KService *>(entry.data()));
            if (service->noDisplay() || !service->isApplication()) {
                continue;
            }
            entries.append(appEntry(service->storageId(), service->name(), service->icon()));
        }
    }
    return entries;
}

QVariantList Applications::categoryEntries() const
{
    return groupEntries(QStringLiteral("/"));
}

bool Applications::run(const QString &id)
{
    if (id.startsWith(QLatin1String("app:"))) {
        const KService::Ptr service = KService::serviceByStorageId(id.mid(4));
        if (!service) {
            qWarning() << "liquidshell: no application" << id;
            return true;
        }
        auto *job = new KIO::ApplicationLauncherJob(service);
        job->start();
        return true;
    }
    if (id.startsWith(QLatin1String("fav:add:"))) {
        const QString storageId = id.mid(8);
        if (!m_favorites.contains(storageId)) {
            m_favorites.append(storageId);
            save();
        }
        return true;
    }
    if (id.startsWith(QLatin1String("fav:remove:"))) {
        if (m_favorites.removeAll(id.mid(11)) > 0) {
            save();
        }
        return true;
    }
    return false;
}
