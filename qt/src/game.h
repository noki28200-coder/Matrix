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
