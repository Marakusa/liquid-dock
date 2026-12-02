// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <QObject>
#include <QStringList>
#include <QVariantList>
#include <QtQmlIntegration>

class KServiceGroup;

// Installed applications by category, and the user's favourites, for the logo menu. Menu entries
// use AppMenu::openList's format; apps get "app:<id>" to launch them and a right-click entry to
// add or remove them from Favorites ("fav:add:<id>", "fav:remove:<id>"). Favourites are kept in
// ~/.config/liquidshellrc.
class Applications : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(QStringList favorites READ favorites NOTIFY favoritesChanged)

public:
    explicit Applications(QObject *parent = nullptr);

    QStringList favorites() const
    {
        return m_favorites;
    }

    Q_INVOKABLE QVariantList favoriteEntries() const;
    Q_INVOKABLE QVariantList categoryEntries() const;
    // Runs an "app:", "fav:add:" or "fav:remove:" entry id; returns false for other ids.
    Q_INVOKABLE bool run(const QString &id);

Q_SIGNALS:
    void favoritesChanged();

private:
    QVariantMap appEntry(const QString &storageId, const QString &name, const QString &icon) const;
    QVariantList groupEntries(const QString &path) const;
    void save();

    QStringList m_favorites; // desktop file ids, e.g. "org.kde.kate.desktop"
};
