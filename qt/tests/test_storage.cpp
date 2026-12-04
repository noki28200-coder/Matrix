#include "../src/storage.h"
#include <QtTest>
#include <QUuid>

class StorageTest : public QObject {
    Q_OBJECT
private slots:
    void mysqlRoundTrip()
    {
        const QString database = qEnvironmentVariable("MATRIX_TEST_DB");
        if (database.isEmpty()) QSKIP("Set MATRIX_TEST_DB to a dedicated test database");
        QVERIFY(database.startsWith("matrix_game_test"));
        const QString user = qEnvironmentVariable("MATRIX_TEST_USER");
        const QString password = qEnvironmentVariable("MATRIX_TEST_PASSWORD");
        QString error;
        Storage storage;
        QVERIFY(!storage.connectToDatabase("127.0.0.1", 3306, database, user,
                                           QUuid::createUuid().toString(), error));
        QVERIFY(!error.isEmpty());
        error.clear();
        QVERIFY2(storage.connectToDatabase("127.0.0.1", 3306, database, user, password, error),
                 qPrintable(error));
        QString marker = QUuid::createUuid().toString();
        QJsonObject sample{{"rows", 2}, {"columns", 2}, {"method", marker}, {"value", -2.5},
                           {"alpha", -3}, {"beta", -2}, {"explanation", "Проверка истории"}};
        QVERIFY2(storage.save(sample, error), qPrintable(error));
        storage.disconnect();
        QVERIFY2(storage.connectToDatabase("127.0.0.1", 3306, database, user, password, error),
                 qPrintable(error));
        qint64 id = 0;
        for (const auto &entry : storage.list(error)) {
            auto record = entry.toList();
            if (record.at(4).toString() == marker) id = record.at(0).toLongLong();
        }
        QVERIFY2(id > 0, qPrintable(error));
        QCOMPARE(storage.load(id, error), sample);
        QVERIFY2(storage.remove(id, error), qPrintable(error));
        QVERIFY(storage.load(id, error).isEmpty());
    }
    void offline()
    {
        Storage storage;
        QString error;
        QVERIFY(!storage.isConnected());
        QVERIFY(!storage.save(QJsonObject{}, error));
        QVERIFY(!error.isEmpty());
        error.clear();
        QVERIFY(storage.list(error).isEmpty());
        QVERIFY(!error.isEmpty());
        error.clear();
        QVERIFY(storage.load(1, error).isEmpty());
        QVERIFY(!error.isEmpty());
        error.clear();
        QVERIFY(!storage.remove(1, error));
        QVERIFY(!error.isEmpty());
    }
};
QTEST_GUILESS_MAIN(StorageTest)
#include "test_storage.moc"
