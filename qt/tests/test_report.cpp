#include "../src/report.h"
#include <QFile>
#include <QJsonArray>
#include <QTemporaryDir>
#include <QtTest>

class ReportTest : public QObject {
    Q_OBJECT
private slots:
    void exportAndValidation()
    {
        QJsonArray rows;
        rows.append(QJsonArray{4, 1});
        rows.append(QJsonArray{2, 3});
        QJsonObject snapshot{{"rows", 2}, {"columns", 2}, {"matrix", rows},
                             {"method", "2x2"}, {"value", 2.5}, {"alpha", 2}, {"beta", 3},
                             {"explanation", QString::fromUtf8("Цена игры V = 2,5")}, {"graph", QJsonObject{}}};
        std::vector<std::vector<double>> matrix;
        GraphResult graph;
        QString error;
        QVERIFY2(readSnapshot(snapshot, matrix, graph, error), qPrintable(error));
        QCOMPARE(matrix[1][0], 2.0);
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        QString path = directory.filePath("report.pdf");
        QVERIFY2(exportReport(path, snapshot, error), qPrintable(error));
        QFile pdf(path);
        QVERIFY(pdf.open(QIODevice::ReadOnly));
        QCOMPARE(pdf.read(5), QByteArray("%PDF-"));
        QVERIFY(pdf.size() > 1000);
        QJsonArray lines{QJsonObject{{"strategy", 0}, {"start", 0.5}, {"end", 1.0}},
                         QJsonObject{{"strategy", 1}, {"start", 0.75}, {"end", 0.25}}};
        QJsonArray points{0.0, 0.25, 1.0};
        snapshot["graph"] = QJsonObject{{"rowsAreMixed", true}, {"reduced", false},
                                        {"firstStrategy", 0}, {"scale", 4.0},
                                        {"probability", 0.25}, {"value", 2.5},
                                        {"lines", lines}, {"points", points}};
        error.clear();
        QVERIFY2(readSnapshot(snapshot, matrix, graph, error), qPrintable(error));
        QVERIFY(graph.valid);
        QVERIFY2(exportReport(directory.filePath("graph.pdf"), snapshot, error), qPrintable(error));
        snapshot["columns"] = 3;
        QVERIFY(!readSnapshot(snapshot, matrix, graph, error));
    }
};
QTEST_MAIN(ReportTest)
#include "test_report.moc"
