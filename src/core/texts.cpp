#include "texts.h"

#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>

bool Texts::load(const QString &language) {
    QFile file(m_directory + "/" + language + ".json");
    if (!file.open(QIODevice::ReadOnly))
        return false;
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll());
    if (!document.isObject())
        return false;
    m_texts = document.object().toVariantMap();
    return true;
}

QString Texts::get(const QString &key, const QStringList &args) const {
    QString text = m_texts.value(key, key).toString();
    for (const QString &arg : args)
        text = text.arg(arg);
    return text;
}
