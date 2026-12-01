#ifndef BILI10_API_H
#define BILI10_API_H
#include <QMap>
#include <QString>
#include <QUrl>
#include <QVariantMap>
namespace BiliApi {
QString mixinKey(const QString &imageKey, const QString &subKey);
QByteArray signedQuery(QMap<QString, QString> parameters, const QString &key, qint64 timestamp);
QString extractBvid(const QString &text);
bool mediaUrlAllowed(const QUrl &url);
QUrl secureMediaUrl(const QString &text);
bool loginUrlAllowed(const QUrl &url);
bool byteRange(const QByteArray &header, qint64 total, qint64 *start, qint64 *end);
QVariantList uniquePage(const QVariantList &existing, const QVariantList &incoming);
QMap<QString, QString> recommendationParameters(int refreshIndex, const QString &lastShowlist);
bool recommendationMatchesAccount(const QVariantMap &data, const QString &mid);
QVariantList recommendationItems(const QVariantMap &data);
QString recommendationShowlist(const QVariantList &items);
QString plainText(const QString &text);
QByteArray preserveContentIds(const QByteArray &json);
QVariantMap videoItem(const QVariantMap &raw);
}
#endif
