#pragma once
#include <QString>
#include <QJsonObject>
#include <QSqlDatabase>
#include <QVariantList>

class Storage {
public:
    Storage();
    ~Storage();
    bool connectToDatabase(const QString &host, int port, const QString &database,
                           const QString &user, const QString &password, QString &error);
    void disconnect();
    bool isConnected() const;
    bool save(const QJsonObject &snapshot, QString &error);
    QVariantList list(QString &error);
    QJsonObject load(qint64 id, QString &error);
    bool remove(qint64 id, QString &error);
private:
    QString connectionName;
    QSqlDatabase connection;
};
