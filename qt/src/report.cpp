#include "report.h"
#include "graphwidget.h"
#include <QDateTime>
#include <QImage>
#include <QJsonArray>
#include <QPainter>
#include <QPageLayout>
#include <QPdfWriter>
#include <QSaveFile>
#include <QTextDocument>
#include <cmath>

bool readSnapshot(const QJsonObject &snapshot, std::vector<std::vector<double>> &matrix,
                  GraphResult &graph, QString &error)
{
    matrix.clear(); graph = GraphResult{};
    int rows = snapshot.value("rows").toInt();
    int columns = snapshot.value("columns").toInt();
    if (rows < 1 || rows > 50 || columns < 1 || columns > 50 ||
        !snapshot.value("matrix").isArray() || !snapshot.value("method").isString() ||
        !snapshot.value("explanation").isString() || !snapshot.value("value").isDouble() ||
        !snapshot.value("alpha").isDouble() || !snapshot.value("beta").isDouble()) {
        error = QStringLiteral("Неверный формат записи."); return false;
    }
    QJsonArray rowsJson = snapshot.value("matrix").toArray();
    if (rowsJson.size() != rows) { error = QStringLiteral("Неверная высота матрицы."); return false; }
    for (const QJsonValue &rowValue : rowsJson) {
        if (!rowValue.isArray() || rowValue.toArray().size() != columns) { error = QStringLiteral("Неверная ширина матрицы."); return false; }
        std::vector<double> row;
        for (const QJsonValue &value : rowValue.toArray()) {
            if (!value.isDouble() || !std::isfinite(value.toDouble())) { error = QStringLiteral("Матрица содержит неверные числа."); return false; }
            row.push_back(value.toDouble());
        }
        matrix.push_back(row);
    }
    if (!snapshot.value("graph").isObject()) { error = QStringLiteral("Данные графика повреждены."); return false; }
    QJsonObject savedGraph = snapshot.value("graph").toObject();
    if (savedGraph.isEmpty()) return true;
    if (!savedGraph.value("rowsAreMixed").isBool() || !savedGraph.value("reduced").isBool() ||
        !savedGraph.value("firstStrategy").isDouble() || !savedGraph.value("scale").isDouble() ||
        !savedGraph.value("probability").isDouble() || !savedGraph.value("value").isDouble() ||
        !savedGraph.value("lines").isArray() || !savedGraph.value("points").isArray()) {
        error = QStringLiteral("Неверный формат графика."); return false;
    }
    graph.rowsAreMixed = savedGraph.value("rowsAreMixed").toBool();
    graph.reduced = savedGraph.value("reduced").toBool();
    graph.firstStrategy = savedGraph.value("firstStrategy").toInt(-1);
    graph.scale = savedGraph.value("scale").toDouble();
    graph.probability = savedGraph.value("probability").toDouble();
    graph.value = savedGraph.value("value").toDouble();
    if (!std::isfinite(graph.scale) || graph.scale <= 0 || !std::isfinite(graph.value) ||
        graph.probability < 0 || graph.probability > 1 || graph.firstStrategy < 0 ||
        graph.firstStrategy >= (graph.rowsAreMixed ? rows : columns)) {
        error = QStringLiteral("Неверные параметры графика."); return false;
    }
    QJsonArray lines = savedGraph.value("lines").toArray();
    QJsonArray points = savedGraph.value("points").toArray();
    if (lines.isEmpty() || lines.size() > 50 || points.size() < 2 || points.size() > 1227) {
        error = QStringLiteral("Неверное количество элементов графика."); return false;
    }
    for (const QJsonValue &lineValue : lines) {
        QJsonObject line = lineValue.toObject();
        if (!lineValue.isObject() || !line.value("strategy").isDouble() || !line.value("start").isDouble() || !line.value("end").isDouble()) { error = QStringLiteral("Неверная прямая графика."); return false; }
        GraphLine item{line.value("strategy").toInt(-1), line.value("start").toDouble(), line.value("end").toDouble()};
        if (item.strategy < 0 || item.strategy >= (graph.rowsAreMixed ? columns : rows) ||
            !std::isfinite(item.start) || !std::isfinite(item.end) || std::abs(item.start) > 1.000001 || std::abs(item.end) > 1.000001) {
            error = QStringLiteral("Неверные координаты графика."); return false;
        }
        graph.lines.push_back(item);
    }
    double previous = -1;
    for (const QJsonValue &point : points) {
        if (!point.isDouble() || point.toDouble() < 0 || point.toDouble() > 1 || point.toDouble() < previous) { error = QStringLiteral("Неверные точки графика."); return false; }
        previous = point.toDouble(); graph.points.push_back(previous);
    }
    graph.valid = true;
    return true;
}

bool exportReport(const QString &path, const QJsonObject &snapshot, QString &error)
{
    std::vector<std::vector<double>> matrix;
    GraphResult graph;
    if (!readSnapshot(snapshot, matrix, graph, error)) return false;
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly)) { error = file.errorString(); return false; }
    {
        QPdfWriter pdf(&file);
        pdf.setPageSize(QPageSize(QPageSize::A4));
        pdf.setPageMargins(QMarginsF(15, 15, 15, 15), QPageLayout::Millimeter);
        QTextDocument document;
        document.setDefaultFont(QFont("Helvetica Neue", 10));
        QString html = "<h1>Matrix Game Solver</h1><p>Дата: " + QDateTime::currentDateTime().toString("dd.MM.yyyy HH:mm").toHtmlEscaped() + "</p>";
        html += QString("<h2>Платёжная матрица %1 × %2</h2>").arg(matrix.size()).arg(matrix.front().size());
        // Широкую матрицу делим на блоки, чтобы все значения попали в отчёт.
        qsizetype numberWidth = 1;
        for (const auto &row : matrix)
            for (double value : row)
                numberWidth = std::max(numberWidth, QString::number(value, 'g', 17).size());
        int columnsPerBlock = std::clamp(55 / (int(numberWidth) + 2), 1, 6);
        for (int first = 0; first < int(matrix.front().size()); first += columnsPerBlock) {
            int last = std::min(first + columnsPerBlock, int(matrix.front().size()));
            html += "<table border='1' cellspacing='0' cellpadding='4'><thead><tr><th></th>";
            for (int j = first; j < last; ++j) html += QString("<th>B%1</th>").arg(j + 1);
            html += "</tr></thead>";
            for (int i = 0; i < int(matrix.size()); ++i) {
                html += QString("<tr><th>A%1</th>").arg(i + 1);
                for (int j = first; j < last; ++j) html += "<td>" + QString::number(matrix[i][j], 'g', 17) + "</td>";
                html += "</tr>";
            }
            html += "</table><br/>";
        }
        html += "<h2>Ход решения</h2><p>" + snapshot.value("explanation").toString().toHtmlEscaped().replace("\n", "<br/>") + "</p>";
        if (graph.valid) {
            GraphWidget widget;
            widget.setAttribute(Qt::WA_DontShowOnScreen);
            widget.resize(500, 300);
            widget.setGraph(graph);
            QImage image(widget.size() * 2, QImage::Format_ARGB32_Premultiplied);
            image.setDevicePixelRatio(2);
            image.fill(Qt::transparent);
            QPainter painter(&image);
            widget.render(&painter);
            painter.end();
            document.addResource(QTextDocument::ImageResource, QUrl("graph-image"), image);
            html += "<h2>Графический метод</h2><p><img src='graph-image' width='500' height='300' /></p>";
        } else html += "<p>Графическое представление для этой матрицы недоступно.</p>";
        document.setHtml(html);
        document.print(&pdf);
    }
    if (!file.commit()) { error = file.errorString(); return false; }
    return true;
}
