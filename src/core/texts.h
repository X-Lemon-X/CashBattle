#pragma once

#include <QHash>
#include <QString>
#include <QStringList>
#include <QVariantMap>

// Interface texts for one language, read from i18n/<language>.json (flat "key": "text").
// JSON instead of Qt Linguist: the language can change while the app runs, and anyone can edit
// the texts without extra tools.
class Texts {
public:
    static QStringList languages() { return {"pl", "en"}; }
    explicit Texts(const QString &directory = ":/i18n") : m_directory(directory) {}

    bool load(const QString &language);
    // Replaces %1, %2... with args. A missing key returns the key itself, so it is easy to spot.
    QString get(const QString &key, const QStringList &args = {}) const;
    const QVariantMap &all() const { return m_texts; }

private:
    QString m_directory;
    QVariantMap m_texts;
};
