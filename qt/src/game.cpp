#include "game.h"
#include <QRegularExpression>
#include <QStringList>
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
            double value = matrix[row][column];
            rowMinima[row] = std::min(rowMinima[row], value);
            columnMaxima[column] = std::max(columnMaxima[column], value);
        }
    }
    result.alpha = *std::max_element(rowMinima.begin(), rowMinima.end());
    result.beta = *std::min_element(columnMaxima.begin(), columnMaxima.end());
    result.rowMin = rowMinima;
    result.colMax = columnMaxima;

    if (result.beta / scale - result.alpha / scale <= tolerance) {
        result.approximate = result.alpha != result.beta;
        for (size_t row = 0; row < rowCount; ++row) {
            for (size_t column = 0; column < columnCount; ++column) {
                bool exact = rowMinima[row] == result.alpha && columnMaxima[column] == result.alpha;
                double gap = columnMaxima[column] / scale - rowMinima[row] / scale;
                if (exact || (result.approximate && gap <= tolerance))
                    result.saddles.emplace_back(int(row), int(column));
            }
        }
    }
    result.valid = true;
    return result;
}

static MixedResult solveMixedOriginal(const std::vector<std::vector<double>> &matrix)
{
    MixedResult result;
    Result pure = solvePure(matrix);
    if (!pure.valid) { result.error = pure.error; return result; }
    if (!pure.saddles.empty()) { result.error = QStringLiteral("Найдена седловая точка"); return result; }
    int rows = int(matrix.size());
    int columns = int(matrix.front().size());
    double scale = 0;
    for (const auto &row : matrix)
        for (double value : row) scale = std::max(scale, std::abs(value));
    if (scale == 0) scale = 1;
    std::vector<std::vector<double>> values(rows, std::vector<double>(columns));
    double minimum = 0;
    for (int i = 0; i < rows; ++i)
        for (int j = 0; j < columns; ++j) {
            values[i][j] = matrix[i][j] / scale;
            minimum = std::min(minimum, values[i][j]);
        }
    std::vector<double> p(rows, 0), q(columns, 0);
    if (rows == 2 && columns == 2) {
        double a = values[0][0], b = values[0][1], c = values[1][0], d = values[1][1];
        double denominator = a - b - c + d;
        if (std::abs(denominator) > 1e-10) {
            p[0] = (d - c) / denominator; p[1] = 1 - p[0];
            q[0] = (d - b) / denominator; q[1] = 1 - q[0];
            result.calculation = QString("Делим выигрыши на %1. Для полученной матрицы D = (%2) − (%3) − (%4) + (%5) = %6.\n"
                                         "Вероятность первой оставшейся строки равна (%5 − (%4)) / %6 = %7, "
                                         "первого оставшегося столбца — (%5 − (%3)) / %6 = %8.")
                .arg(scale).arg(a).arg(b).arg(c).arg(d).arg(denominator).arg(p[0]).arg(q[0]);
            result.method = QStringLiteral("Аналитический метод 2 × 2");
        }
    }
    if (result.method.isEmpty()) {
        // Положительный сдвиг позволяет решать двойственные задачи одной таблицей.
        double shift = 1 - minimum;
        int variables = columns + rows;
        std::vector<std::vector<double>> table(rows + 1, std::vector<double>(variables + 1, 0));
        std::vector<int> basis(rows);
        for (int i = 0; i < rows; ++i) {
            for (int j = 0; j < columns; ++j) table[i][j] = values[i][j] + shift;
            table[i][columns + i] = 1;
            table[i][variables] = 1;
            basis[i] = columns + i;
        }
        for (int j = 0; j < columns; ++j) table[rows][j] = -1;
        bool finished = false;
        for (int iteration = 0; iteration < 10000; ++iteration) {
            int entering = -1, leaving = -1;
            double ratio = 0;
            for (int j = 0; j < variables; ++j)
                if (table[rows][j] < -1e-12) { entering = j; break; }
            // Ограничиваем объём пояснений отдельно от числа итераций расчёта.
            constexpr int maxTraceLength = 100000;
            if (result.tables.size() < maxTraceLength) {
                result.tables += QString("Таблица %1\nБазис").arg(iteration);
                for (int j = 0; j < variables; ++j) result.tables += QString("\tx%1").arg(j + 1);
                result.tables += "\tПравая часть\n";
                for (int row = 0; row <= rows; ++row) {
                    result.tables += row == rows ? QString("Цель") : QString("x%1").arg(basis[row] + 1);
                    for (double coefficient : table[row])
                        result.tables += "\t" + QString::number(coefficient, 'g', 6);
                    result.tables += "\n";
                }
                result.tables += "\n";
                if (result.tables.size() >= maxTraceLength && entering >= 0)
                    result.tables += "Последующие таблицы пропущены из-за объёма.\n";
            }
            if (entering == -1) {
                result.calculation = QString("Делим матрицу на %1 и прибавляем %2. Симплекс-метод выполнил %3 поворотов. "
                                             "Делим веса каждой стратегии на сумму весов своего игрока.").arg(scale).arg(shift).arg(iteration);
                finished = true;
                break;
            }
            for (int i = 0; i < rows; ++i) {
                if (table[i][entering] <= 1e-12) continue;
                double candidate = table[i][variables] / table[i][entering];
                if (leaving < 0 || candidate < ratio - 1e-12 ||
                    (std::abs(candidate - ratio) <= 1e-12 && basis[i] < basis[leaving])) {
                    leaving = i; ratio = candidate;
                }
            }
            if (leaving < 0) { result.error = QStringLiteral("Численная ошибка симплекс-метода"); return result; }
            double pivot = table[leaving][entering];
            for (int j = 0; j <= variables; ++j) table[leaving][j] /= pivot;
            for (int i = 0; i <= rows; ++i) {
                if (i == leaving) continue;
                double factor = table[i][entering];
                for (int j = 0; j <= variables; ++j) table[i][j] -= factor * table[leaving][j];
            }
            basis[leaving] = entering;
        }
        if (!finished) { result.error = QStringLiteral("Превышено число итераций симплекс-метода"); return result; }
        for (int i = 0; i < rows; ++i) {
            if (basis[i] < columns) q[basis[i]] = table[i][variables];
            p[i] = table[rows][columns + i];
        }
        result.method = QStringLiteral("Симплекс-метод");
    }
    double sumP = 0, sumQ = 0;
    for (double &value : p) {
        if (!std::isfinite(value) || value < -1e-8) { result.error = QStringLiteral("Ошибка вероятностей игрока A"); return result; }
        value = std::max(0.0, value); sumP += value;
    }
    for (double &value : q) {
        if (!std::isfinite(value) || value < -1e-8) { result.error = QStringLiteral("Ошибка вероятностей игрока B"); return result; }
        value = std::max(0.0, value); sumQ += value;
    }
    if (sumP <= 0 || sumQ <= 0 || !std::isfinite(sumP) || !std::isfinite(sumQ)) {
        result.error = QStringLiteral("Ошибка нормировки вероятностей"); return result;
    }
    for (double &value : p) value /= sumP;
    for (double &value : q) value /= sumQ;
    double lower = std::numeric_limits<double>::infinity();
    double upper = -std::numeric_limits<double>::infinity();
    for (int j = 0; j < columns; ++j) {
        double payoff = 0;
        for (int i = 0; i < rows; ++i) payoff += p[i] * values[i][j];
        lower = std::min(lower, payoff);
    }
    for (int i = 0; i < rows; ++i) {
        double payoff = 0;
        for (int j = 0; j < columns; ++j) payoff += q[j] * values[i][j];
        upper = std::max(upper, payoff);
    }
    if (!std::isfinite(lower) || !std::isfinite(upper) || std::abs(upper - lower) > 1e-8) {
        result.error = QStringLiteral("Не удалось проверить точность решения"); return result;
    }
    result.value = (lower / 2 + upper / 2) * scale;
    result.gap = std::max(0.0, upper - lower) * scale;
    if (!std::isfinite(result.value) || !std::isfinite(result.gap)) {
        result.error = QStringLiteral("Результат выходит за допустимый диапазон чисел"); return result;
    }
    result.p = p; result.q = q; result.valid = true;
    return result;
}


MixedResult solveMixed(const std::vector<std::vector<double>> &matrix)
{
    MixedResult result;
    Result original = solvePure(matrix);
    if (!original.valid || !original.saddles.empty()) return solveMixedOriginal(matrix);

    std::vector<int> activeRows, activeColumns;
    for (int i = 0; i < int(matrix.size()); ++i) activeRows.push_back(i);
    for (int j = 0; j < int(matrix.front().size()); ++j) activeColumns.push_back(j);
    std::vector<DominanceStep> removed;
    bool changed = true;
    while (changed) {
        changed = false;
        for (int i = 0; i < int(activeRows.size()) && !changed; ++i) {
            for (int k = 0; k < int(activeRows.size()) && !changed; ++k) {
                if (i == k) continue;
                bool dominates = true, strictly = false;
                for (int column : activeColumns) {
                    double candidate = matrix[activeRows[k]][column];
                    double current = matrix[activeRows[i]][column];
                    if (candidate < current) dominates = false;
                    if (candidate > current) strictly = true;
                }
                if (dominates && strictly && activeRows.size() > 1) {
                    removed.push_back({true, activeRows[i], activeRows[k]});
                    activeRows.erase(activeRows.begin() + i);
                    changed = true;
                }
            }
        }
        if (changed) continue;
        for (int j = 0; j < int(activeColumns.size()) && !changed; ++j) {
            for (int k = 0; k < int(activeColumns.size()) && !changed; ++k) {
                if (j == k) continue;
                bool dominates = true, strictly = false;
                for (int row : activeRows) {
                    double candidate = matrix[row][activeColumns[k]];
                    double current = matrix[row][activeColumns[j]];
                    if (candidate > current) dominates = false;
                    if (candidate < current) strictly = true;
                }
                if (dominates && strictly && activeColumns.size() > 1) {
                    removed.push_back({false, activeColumns[j], activeColumns[k]});
                    activeColumns.erase(activeColumns.begin() + j);
                    changed = true;
                }
            }
        }
    }
    if (removed.empty()) return solveMixedOriginal(matrix);

    std::vector<std::vector<double>> reduced(activeRows.size(), std::vector<double>(activeColumns.size()));
    for (int i = 0; i < int(activeRows.size()); ++i)
        for (int j = 0; j < int(activeColumns.size()); ++j)
            reduced[i][j] = matrix[activeRows[i]][activeColumns[j]];
    Result reducedPure = solvePure(reduced);
    MixedResult reducedResult;
    if (!reducedPure.saddles.empty()) {
        reducedResult.valid = true;
        reducedResult.method = QStringLiteral("Чистая стратегия после сокращения");
        reducedResult.p.assign(activeRows.size(), 0);
        reducedResult.q.assign(activeColumns.size(), 0);
        reducedResult.p[reducedPure.saddles[0].first] = 1;
        reducedResult.q[reducedPure.saddles[0].second] = 1;
    } else {
        reducedResult = solveMixedOriginal(reduced);
    }
    if (!reducedResult.valid) return solveMixedOriginal(matrix);
    result.p.assign(matrix.size(), 0);
    result.q.assign(matrix.front().size(), 0);
    for (int i = 0; i < int(activeRows.size()); ++i) result.p[activeRows[i]] = reducedResult.p[i];
    for (int j = 0; j < int(activeColumns.size()); ++j) result.q[activeColumns[j]] = reducedResult.q[j];

    double scale = 0;
    for (const auto &row : matrix)
        for (double value : row) scale = std::max(scale, std::abs(value));
    if (scale == 0) scale = 1;
    double lower = std::numeric_limits<double>::infinity();
    double upper = -std::numeric_limits<double>::infinity();
    for (int j = 0; j < int(matrix.front().size()); ++j) {
        double payoff = 0;
        for (int i = 0; i < int(matrix.size()); ++i) payoff += result.p[i] * (matrix[i][j] / scale);
        lower = std::min(lower, payoff);
    }
    for (int i = 0; i < int(matrix.size()); ++i) {
        double payoff = 0;
        for (int j = 0; j < int(matrix.front().size()); ++j) payoff += result.q[j] * (matrix[i][j] / scale);
        upper = std::max(upper, payoff);
    }
    if (!std::isfinite(lower) || !std::isfinite(upper) || std::abs(upper - lower) > 1e-8)
        return solveMixedOriginal(matrix);
    result.value = (lower / 2 + upper / 2) * scale;
    result.gap = std::max(0.0, upper - lower) * scale;
    if (!std::isfinite(result.value) || !std::isfinite(result.gap)) return solveMixedOriginal(matrix);
    result.valid = true;
    result.tables = reducedResult.tables;
    result.calculation = reducedResult.calculation;
    result.method = reducedResult.method;
    result.dominance = removed;
    return result;
}

GraphResult solveGraph(const std::vector<std::vector<double>> &matrix)
{
    GraphResult graph;
    Result pure = solvePure(matrix);
    if (!pure.valid) { graph.error = pure.error; return graph; }
    int rows = int(matrix.size());
    int columns = int(matrix.front().size());
    if (rows != 2 && columns != 2) {
        if (!pure.saddles.empty()) {
            graph.error = QStringLiteral("График доступен для матриц 2 × n или m × 2.");
            return graph;
        }
        MixedResult mixed = solveMixed(matrix);
        if (!mixed.valid) { graph.error = mixed.error; return graph; }
        std::vector<int> activeRows, activeColumns;
        for (int i = 0; i < rows; ++i) activeRows.push_back(i);
        for (int j = 0; j < columns; ++j) activeColumns.push_back(j);
        for (const DominanceStep &step : mixed.dominance) {
            auto &active = step.isRow ? activeRows : activeColumns;
            active.erase(std::remove(active.begin(), active.end(), step.removed), active.end());
        }
        if (activeRows.size() != 2 && activeColumns.size() != 2) {
            graph.error = QStringLiteral("График доступен для матриц 2 × n или m × 2, в том числе после сокращения.");
            return graph;
        }
        std::vector<std::vector<double>> reduced(activeRows.size(), std::vector<double>(activeColumns.size()));
        for (int i = 0; i < int(activeRows.size()); ++i)
            for (int j = 0; j < int(activeColumns.size()); ++j)
                reduced[i][j] = matrix[activeRows[i]][activeColumns[j]];
        graph = solveGraph(reduced);
        if (!graph.valid) return graph;
        graph.reduced = true;
        graph.firstStrategy = graph.rowsAreMixed ? activeRows[0] : activeColumns[0];
        for (GraphLine &line : graph.lines)
            line.strategy = graph.rowsAreMixed ? activeColumns[line.strategy] : activeRows[line.strategy];
        double comparisonScale = 0;
        for (const auto &row : matrix)
            for (double value : row) comparisonScale = std::max(comparisonScale, std::abs(value));
        if (comparisonScale == 0) comparisonScale = 1;
        if (std::abs(mixed.value / comparisonScale - graph.value / comparisonScale) > 1e-8) {
            graph.valid = false;
            graph.error = QStringLiteral("Не удалось подтвердить цену игры по сокращённой матрице.");
        }
        return graph;
    }
    graph.rowsAreMixed = rows == 2;
    double scale = 0;
    for (const auto &row : matrix)
        for (double value : row) scale = std::max(scale, std::abs(value));
    if (scale == 0) scale = 1;
    graph.scale = scale;
    int count = graph.rowsAreMixed ? columns : rows;
    for (int i = 0; i < count; ++i) {
        GraphLine line;
        line.strategy = i;
        if (graph.rowsAreMixed) {
            line.start = matrix[1][i] / scale;
            line.end = matrix[0][i] / scale;
        } else {
            line.start = matrix[i][1] / scale;
            line.end = matrix[i][0] / scale;
        }
        graph.lines.push_back(line);
    }
    graph.points = {0, 1};
    for (int i = 0; i < count; ++i) {
        for (int j = i + 1; j < count; ++j) {
            double denominator = (graph.lines[i].end - graph.lines[i].start) -
                                 (graph.lines[j].end - graph.lines[j].start);
            if (std::abs(denominator) < 1e-14) continue;
            double intersection = (graph.lines[j].start - graph.lines[i].start) / denominator;
            if (intersection > 0 && intersection < 1) graph.points.push_back(intersection);
        }
    }
    std::sort(graph.points.begin(), graph.points.end());
    graph.points.erase(std::unique(graph.points.begin(), graph.points.end(),
        [](double a, double b) { return std::abs(a - b) < 1e-12; }), graph.points.end());
    double best = graph.rowsAreMixed ? -std::numeric_limits<double>::infinity() : std::numeric_limits<double>::infinity();
    for (double probability : graph.points) {
        double envelope = graph.rowsAreMixed ? std::numeric_limits<double>::infinity() : -std::numeric_limits<double>::infinity();
        for (const GraphLine &line : graph.lines) {
            double value = std::lerp(line.start, line.end, probability);
            envelope = graph.rowsAreMixed ? std::min(envelope, value) : std::max(envelope, value);
        }
        if ((graph.rowsAreMixed && envelope > best) || (!graph.rowsAreMixed && envelope < best)) {
            best = envelope;
            graph.probability = probability;
        }
    }
    double expected = 0;
    if (!pure.saddles.empty()) expected = (pure.alpha / scale + pure.beta / scale) / 2;
    else {
        MixedResult mixed = solveMixed(matrix);
        if (!mixed.valid) { graph.error = mixed.error; return graph; }
        expected = mixed.value / scale;
    }
    if (!std::isfinite(best) || std::abs(best - expected) > 1e-8) {
        graph.error = QStringLiteral("Не удалось подтвердить точность графического решения.");
        return graph;
    }
    graph.value = best * scale;
    if (!std::isfinite(graph.value)) { graph.error = QStringLiteral("Цена игры выходит за допустимый диапазон."); return graph; }
    graph.valid = true;
    return graph;
}
