#pragma once
#include <QString>
#include <vector>
#include <utility>
struct Result {
 bool valid = false;
 QString error;
 std::vector<double> rowMin, colMax;
 double alpha = 0, beta = 0;
 std::vector<std::pair<int,int>> saddles;
 bool approximate = false;
};
Result solvePure(const std::vector<std::vector<double>>& matrix);
bool parseNumber(const QString& text, double& value);

struct DominanceStep {
    bool isRow = false;
    int removed = 0;
    int dominating = 0;
};

struct MixedResult {
    bool valid = false;
    QString error;
    QString method;
    QString calculation;
    QString tables;
    std::vector<double> p, q;
    double value = 0;
    double gap = 0;
    std::vector<DominanceStep> dominance;
};
MixedResult solveMixed(const std::vector<std::vector<double>> &matrix);

struct GraphLine {
    int strategy = 0;
    double start = 0;
    double end = 0;
};
struct GraphResult {
    bool valid = false;
    bool rowsAreMixed = false;
    bool reduced = false;
    int firstStrategy = 0;
    QString error;
    double scale = 1;
    double probability = 0;
    double value = 0;
    std::vector<GraphLine> lines;
    std::vector<double> points;
};
GraphResult solveGraph(const std::vector<std::vector<double>> &matrix);
