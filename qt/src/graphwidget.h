#pragma once
#include "game.h"
#include <QWidget>

class GraphWidget : public QWidget {
public:
    explicit GraphWidget(QWidget *parent = nullptr);
    void setGraph(const GraphResult &graph);
    void clearGraph();
protected:
    void paintEvent(QPaintEvent *event) override;
private:
    GraphResult graph;
};
