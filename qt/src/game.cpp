#include "game.h"
#include <QRegularExpression>
#include <algorithm>
#include <cmath>
#include <limits>

bool parseNumber(const QString &text, double &value)
{
    static const QRegularExpression numberPattern(
        R"(^[+-]?(?:\d+(?:[.,]\d*)?|[.,]\d+)(?:[eE][+-]?\d+)?$)");
    QString numberText = text.trimmed();
    bool converted = false;

    if (!numberPattern.match(numberText).hasMatch()) return false;
    numberText.replace(',', '.');
    value = numberText.toDouble(&converted);
    return converted && std::isfinite(value);
}

Result solvePure(const std::vector<std::vector<double>> &matrix)
{
    Result result;
    double scale = 0; // Масштаб для сравнения чисел разных порядков
    const double tolerance = 1e-10;

    if (matrix.empty() || matrix.front().empty()) {
        result.error = QStringLiteral("Матрица пуста");
        return result;
    }
    size_t rowCount = matrix.size();
    size_t columnCount = matrix.front().size();
    for (const auto &row : matrix) {
        if (row.size() != columnCount) {
            result.error = QStringLiteral("Строки разной длины");
            return result;
        }
        for (double value : row) {
            if (!std::isfinite(value)) {
                result.error = QStringLiteral("Неконечное число");
                return result;
            }
            scale = std::max(scale, std::abs(value));
        }
    }
    if (scale == 0) scale = 1;

    std::vector<double> rowMinima(rowCount, std::numeric_limits<double>::infinity());
    std::vector<double> columnMaxima(columnCount, -std::numeric_limits<double>::infinity());
    for (size_t row = 0; row < rowCount; ++row) {
        for (size_t column = 0; column < columnCount; ++column) {
            double value = matrix[row][column] / scale;
            rowMinima[row] = std::min(rowMinima[row], value);
            columnMaxima[column] = std::max(columnMaxima[column], value);
        }
    }
    double alpha = *std::max_element(rowMinima.begin(), rowMinima.end());
    double beta = *std::min_element(columnMaxima.begin(), columnMaxima.end());
    for (double value : rowMinima) result.rowMin.push_back(value * scale);
    for (double value : columnMaxima) result.colMax.push_back(value * scale);
    result.alpha = alpha * scale;
    result.beta = beta * scale;

    if (beta - alpha <= tolerance) {
        for (size_t row = 0; row < rowCount; ++row) {
            for (size_t column = 0; column < columnCount; ++column) {
                double value = matrix[row][column] / scale;
                if (std::abs(value - rowMinima[row]) <= tolerance &&
                    std::abs(value - columnMaxima[column]) <= tolerance &&
                    std::abs(value - alpha) <= tolerance && std::abs(value - beta) <= tolerance) {
                    result.saddles.emplace_back(int(row), int(column));
                }
            }
        }
        result.approximate = alpha != beta;
    }
    result.valid = true;
    return result;
}
