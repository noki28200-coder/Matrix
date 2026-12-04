#include "graphwidget.h"
#include <QPainter>
#include <algorithm>
#include <cmath>
#include <limits>

GraphWidget::GraphWidget(QWidget *parent) : QWidget(parent)
{
    setMinimumHeight(300);
    hide();
}

void GraphWidget::setGraph(const GraphResult &newGraph)
{
    graph = newGraph;
    setVisible(graph.valid);
    update();
}

void GraphWidget::clearGraph()
{
    graph = GraphResult{};
    hide();
}

void GraphWidget::paintEvent(QPaintEvent *)
{
    if (!graph.valid) return;
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(QPen(QColor("#31425a"), 1));
    painter.setBrush(QColor("#182334"));
    painter.drawRoundedRect(rect().adjusted(1, 1, -1, -1), 8, 8);
    QRectF plot(65, 30, std::max(10, width() - 105), std::max(10, height() - 95));
    double lowest = std::numeric_limits<double>::infinity();
    double highest = -std::numeric_limits<double>::infinity();
    for (const GraphLine &line : graph.lines) {
        lowest = std::min({lowest, line.start, line.end});
        highest = std::max({highest, line.start, line.end});
    }
    double margin = std::max((highest - lowest) * 0.1, 0.05);
    // Край шкалы тоже должен помещаться в double после возврата масштаба.
    double limit = graph.scale > 1 ? std::numeric_limits<double>::max() / graph.scale : 2;
    lowest = std::max(-limit, lowest - margin);
    highest = std::min(limit, highest + margin);
    auto position = [&](double x, double y) {
        return QPointF(plot.left() + x * plot.width(), plot.bottom() - (y - lowest) / (highest - lowest) * plot.height());
    };
    painter.setPen(QPen(QColor("#31425a"), 1));
    painter.setBrush(Qt::NoBrush);
    for (int i = 0; i <= 4; ++i) {
        double x = plot.left() + plot.width() * i / 4;
        double y = plot.top() + plot.height() * i / 4;
        painter.drawLine(QPointF(x, plot.top()), QPointF(x, plot.bottom()));
        painter.drawLine(QPointF(plot.left(), y), QPointF(plot.right(), y));
    }
    painter.setPen(QPen(QColor("#9aabc1"), 1));
    painter.drawRect(plot);
    painter.drawText(QRectF(plot.left() - 15, plot.bottom() + 5, 30, 20), Qt::AlignCenter, "0");
    painter.drawText(QRectF(plot.right() - 15, plot.bottom() + 5, 30, 20), Qt::AlignCenter, "1");
    painter.drawText(QRectF(0, plot.top() - 8, 60, 20), Qt::AlignRight, QString::number(highest * graph.scale, 'g', 4));
    painter.drawText(QRectF(0, plot.bottom() - 10, 60, 20), Qt::AlignRight, QString::number(lowest * graph.scale, 'g', 4));
    painter.drawText(QRectF(plot.left(), height() - 30, plot.width(), 20), Qt::AlignCenter,
                     QString(graph.rowsAreMixed ? "p — вероятность A%1" : "q — вероятность B%1").arg(graph.firstStrategy + 1));
    for (const GraphLine &line : graph.lines) {
        QColor color = QColor::fromHsv((line.strategy * 53 + 190) % 360, 155, 235);
        painter.setPen(QPen(color, 1.3));
        painter.drawLine(position(0, line.start), position(1, line.end));
        painter.drawText(position(1, line.end) + QPointF(4, 4),
                         QString(graph.rowsAreMixed ? "B%1" : "A%1").arg(line.strategy + 1));
    }
    auto envelope = [&](double x) {
        double value = graph.rowsAreMixed ? std::numeric_limits<double>::infinity() : -std::numeric_limits<double>::infinity();
        for (const GraphLine &line : graph.lines) {
            double y = std::lerp(line.start, line.end, x);
            value = graph.rowsAreMixed ? std::min(value, y) : std::max(value, y);
        }
        return value;
    };
    painter.setPen(QPen(QColor("#e9f2ff"), 3));
    for (size_t i = 1; i < graph.points.size(); ++i)
        painter.drawLine(position(graph.points[i - 1], envelope(graph.points[i - 1])),
                         position(graph.points[i], envelope(graph.points[i])));
    QPointF optimum = position(graph.probability, envelope(graph.probability));
    painter.setPen(QPen(QColor("#ff8b72"), 2));
    painter.setBrush(QColor("#ff8b72"));
    painter.drawEllipse(optimum, 5, 5);
    painter.setPen(QColor("#e8edf7"));
    painter.drawText(QRectF(plot.left(), 4, plot.width(), 22), Qt::AlignCenter,
                     QString("Оптимум: %1 = %2; V = %3")
                         .arg(graph.rowsAreMixed ? "p" : "q")
                         .arg(graph.probability, 0, 'g', 5).arg(graph.value, 0, 'g', 5));
}
