#include "storage.h"
#include <QJsonDocument>
#include <QSqlError>
#include <QSqlQuery>
#include <QUuid>

Storage::Storage() : connectionName(QUuid::createUuid().toString(QUuid::WithoutBraces)) {}
Storage::~Storage() { disconnect(); }

void Storage::disconnect()
{
    if (!connection.isValid()) return;
    connection.close();
    connection = QSqlDatabase();
    QSqlDatabase::removeDatabase(connectionName);
}
bool Storage::isConnected() const { return connection.isValid() && connection.isOpen(); }
bool Storage::connectToDatabase(const QString &host, int port, const QString &database,
                                const QString &user, const QString &password, QString &error)
{
    disconnect();
    if (!QSqlDatabase::isDriverAvailable("QMYSQL")) { error = QStringLiteral("Драйвер QMYSQL не найден."); return false; }
    connection = QSqlDatabase::addDatabase("QMYSQL", connectionName);
    connection.setHostName(host);
    connection.setPort(port);
    connection.setDatabaseName(database);
    connection.setUserName(user);
    connection.setPassword(password);
    connection.setConnectOptions("MYSQL_OPT_CONNECT_TIMEOUT=5");
    if (!connection.open()) { error = connection.lastError().text(); disconnect(); return false; }
    return true;
}
bool Storage::save(const QJsonObject &snapshot, QString &error)
{
    if (!isConnected()) { error = QStringLiteral("Нет подключения к базе данных."); return false; }
    QSqlQuery query(connection);
    query.prepare("INSERT INTO game_solutions (rows_count, cols_count, method, game_value, alpha, beta, payload, schema_version) VALUES (?, ?, ?, ?, ?, ?, ?, 1)");
    query.addBindValue(snapshot.value("rows").toInt());
    query.addBindValue(snapshot.value("columns").toInt());
    query.addBindValue(snapshot.value("method").toString());
    query.addBindValue(snapshot.value("value").toDouble());
    query.addBindValue(snapshot.value("alpha").toDouble());
    query.addBindValue(snapshot.value("beta").toDouble());
    query.addBindValue(QString::fromUtf8(QJsonDocument(snapshot).toJson(QJsonDocument::Compact)));
    if (!query.exec()) { error = query.lastError().text(); return false; }
    return true;
}
QVariantList Storage::list(QString &error)
{
    QVariantList records;
    if (!isConnected()) { error = QStringLiteral("Нет подключения к базе данных."); return records; }
    QSqlQuery query(connection);
    if (!query.exec("SELECT id, created_at, rows_count, cols_count, method, game_value FROM game_solutions ORDER BY id DESC")) { error = query.lastError().text(); return records; }
    while (query.next()) {
        QVariantList record;
        for (int i = 0; i < 6; ++i) record << query.value(i);
        records << QVariant(record);
    }
    return records;
}
QJsonObject Storage::load(qint64 id, QString &error)
{
    if (!isConnected()) { error = QStringLiteral("Нет подключения к базе данных."); return {}; }
    QSqlQuery query(connection);
    query.prepare("SELECT payload, schema_version FROM game_solutions WHERE id = ?");
    query.addBindValue(id);
    if (!query.exec() || !query.next()) { error = query.lastError().text(); if (error.isEmpty()) error = QStringLiteral("Запись не найдена."); return {}; }
    if (query.value(1).toInt() != 1) { error = QStringLiteral("Неподдерживаемая версия записи."); return {}; }
    QJsonParseError parseError;
    QJsonDocument document = QJsonDocument::fromJson(query.value(0).toByteArray(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject()) { error = QStringLiteral("Данные записи повреждены."); return {}; }
    return document.object();
}
bool Storage::remove(qint64 id, QString &error)
{
    if (!isConnected()) { error = QStringLiteral("Нет подключения к базе данных."); return false; }
    QSqlQuery query(connection);
    query.prepare("DELETE FROM game_solutions WHERE id = ?");
    query.addBindValue(id);
    if (!query.exec()) { error = query.lastError().text(); return false; }
    if (query.numRowsAffected() != 1) { error = QStringLiteral("Запись не найдена."); return false; }
    return true;
}
