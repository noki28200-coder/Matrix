#include "../src/game.h"
#include <QtTest>
#include <limits>
#include <cmath>
#include <random>
class GameTest : public QObject {
    Q_OBJECT
private slots:
 void pure() { auto r=solvePure({{3,1},{4,2}}); QVERIFY(r.valid); QCOMPARE(r.alpha,2.0); QCOMPARE(r.beta,2.0); QCOMPARE(r.saddles.size(),size_t(1)); QCOMPARE(r.saddles[0],(std::pair<int,int>{1,1})); }
 void mixed() { auto r=solvePure({{1,-1},{-1,1}}); QCOMPARE(r.alpha,-1.0); QCOMPARE(r.beta,1.0); QVERIFY(r.saddles.empty()); }
 void mixedStrategies() {
     auto a = solveMixed({{4, 1}, {2, 3}});
     QVERIFY2(a.valid, qPrintable(a.error));
     QVERIFY(std::abs(a.value - 2.5) < 1e-8);
     QVERIFY(std::abs(a.p[0] - 0.25) < 1e-8);
     QVERIFY(std::abs(a.q[0] - 0.5) < 1e-8);
     auto b = solveMixed({{1, -1, 0}, {-1, 0, 1}, {0, 1, -1}});
     QVERIFY2(b.valid, qPrintable(b.error));
     QVERIFY(std::abs(b.value) < 1e-8);
     QVERIFY(std::abs(b.gap) < 1e-8);
     auto c = solveMixed({{1, -1, 0}, {-1, 1, 0}});
     QVERIFY2(c.valid, qPrintable(c.error));
     QVERIFY(std::abs(c.value) < 1e-8);
 }
 void dominance() {
     auto answer = solveMixed({{1, -1, 2}, {-1, 1, 2}, {-2, -2, -2}});
     QVERIFY2(answer.valid, qPrintable(answer.error));
     QCOMPARE(answer.dominance.size(), size_t(2));
     QCOMPARE(answer.p.size(), size_t(3));
     QCOMPARE(answer.q.size(), size_t(3));
     QVERIFY(std::abs(answer.p[2]) < 1e-8);
     QVERIFY(std::abs(answer.q[2]) < 1e-8);
     QVERIFY(std::abs(answer.value) < 1e-8);
     QVERIFY(std::abs(answer.gap) < 1e-8);
 }
 void negativeAndScaled() {
     auto negative = solveMixed({{-3, -1}, {-1, -3}});
     QVERIFY2(negative.valid, qPrintable(negative.error));
     QVERIFY(std::abs(negative.value + 2) < 1e-8);
     auto scaled = solveMixed({{40, 10}, {20, 30}});
     QVERIFY2(scaled.valid, qPrintable(scaled.error));
     QVERIFY(std::abs(scaled.value - 25) < 1e-8);
     QVERIFY(std::abs(scaled.p[0] - 0.25) < 1e-8);
     auto shifted = solveMixed({{11, 9, 10}, {9, 10, 11}, {10, 11, 9}});
     QVERIFY2(shifted.valid, qPrintable(shifted.error));
     QVERIFY(std::abs(shifted.value - 10) < 1e-8);
 }
 void tiedStrategies() {
     auto answer = solveMixed({{1, -1, 0}, {-1, 1, 0}});
     QVERIFY2(answer.valid, qPrintable(answer.error));
     QVERIFY(std::abs(answer.value) < 1e-8);
     QVERIFY(std::abs(answer.gap) < 1e-8);
 }
 void graphical() {
     auto rows = solveGraph({{1, -1, 0}, {-1, 1, 0}});
     QVERIFY2(rows.valid, qPrintable(rows.error));
     QVERIFY(rows.rowsAreMixed);
     QVERIFY(std::abs(rows.probability - 0.5) < 1e-8);
     QVERIFY(std::abs(rows.value) < 1e-8);
     auto columns = solveGraph({{1, -1}, {-1, 1}, {0, 0}});
     QVERIFY2(columns.valid, qPrintable(columns.error));
     QVERIFY(!columns.rowsAreMixed);
     QVERIFY(std::abs(columns.probability - 0.5) < 1e-8);
     QVERIFY(std::abs(columns.value) < 1e-8);
     auto analytical = solveGraph({{4, 1}, {2, 3}});
     QVERIFY2(analytical.valid, qPrintable(analytical.error));
     QVERIFY(std::abs(analytical.probability - 0.25) < 1e-8);
     QVERIFY(std::abs(analytical.value - 2.5) < 1e-8);
     auto flat = solveGraph({{0, 0, 2}, {0, 0, 1}});
     QVERIFY2(flat.valid, qPrintable(flat.error));
     QVERIFY(std::abs(flat.value) < 1e-8);
     auto reduced = solveGraph({{1, 2, 3}, {2, 4, 6}, {4, 2, 9}});
     QVERIFY2(reduced.valid, qPrintable(reduced.error));
     QVERIFY(reduced.reduced);
     QVERIFY(reduced.rowsAreMixed);
     QCOMPARE(reduced.firstStrategy, 1);
     QCOMPARE(reduced.lines[0].strategy, 0);
     QCOMPARE(reduced.lines[1].strategy, 1);
     QVERIFY(std::abs(reduced.probability - 0.5) < 1e-8);
     QVERIFY(std::abs(reduced.value - 3) < 1e-8);
     auto pureGraph = solveGraph({{3, 1}, {4, 2}});
     QVERIFY2(pureGraph.valid, qPrintable(pureGraph.error));
     QVERIFY(std::abs(pureGraph.value - 2) < 1e-8);
     QVERIFY(!solveGraph({{1, -1, 0}, {-1, 0, 1}, {0, 1, -1}}).valid);
 }
 void extremePayoffs() {
     double largest = std::numeric_limits<double>::max();
     double smallest = std::numeric_limits<double>::denorm_min();
     auto pure = solvePure({{largest, smallest}});
     QVERIFY(pure.valid);
     QCOMPARE(pure.alpha, smallest);
     QCOMPARE(pure.beta, smallest);
     QCOMPARE(pure.saddles.size(), size_t(1));

     for (double scale : {1e-250, 1.0, 1e250}) {
         auto balanced = solveMixed({{scale, -scale, 0}, {-scale, 0, scale}, {0, scale, -scale}});
         QVERIFY2(balanced.valid, qPrintable(balanced.error));
         QVERIFY(std::abs(balanced.value / scale) < 1e-8);
         QVERIFY(std::abs(balanced.p[0] - balanced.p[1]) < 1e-8);
         QVERIFY(std::abs(balanced.q[0] - balanced.q[1]) < 1e-8);
     }

     auto near = solvePure({{1.0, 1.0 + 1e-12}, {1.0 + 1e-12, 1.0}});
     QVERIFY(near.approximate);
     QCOMPARE(near.saddles.size(), size_t(4));
 }
 void randomGames() {
     std::mt19937 generator(12345);
     std::uniform_int_distribution<int> value(-9, 9);
     for (int sample = 0; sample < 100; ++sample) {
         std::vector<std::vector<double>> matrix(3, std::vector<double>(4));
         for (auto &row : matrix)
             for (double &number : row) number = value(generator);
         Result pure = solvePure(matrix);
         QVERIFY(pure.valid);
         if (!pure.saddles.empty()) continue;
         MixedResult answer = solveMixed(matrix);
         QVERIFY2(answer.valid, qPrintable(answer.error));
         QVERIFY(answer.value >= pure.alpha - 1e-7);
         QVERIFY(answer.value <= pure.beta + 1e-7);
         QVERIFY(std::abs(answer.gap) < 1e-7);
         double sumP = 0, sumQ = 0;
         for (double p : answer.p) { QVERIFY(p >= 0); sumP += p; }
         for (double q : answer.q) { QVERIFY(q >= 0); sumQ += q; }
         QVERIFY(std::abs(sumP - 1) < 1e-8);
         QVERIFY(std::abs(sumQ - 1) < 1e-8);
         for (int col = 0; col < 4; ++col) {
             double guaranteed = 0;
             for (int row = 0; row < 3; ++row) guaranteed += answer.p[row] * matrix[row][col];
             QVERIFY(guaranteed >= answer.value - 1e-7);
         }
         for (int row = 0; row < 3; ++row) {
             double maximum = 0;
             for (int col = 0; col < 4; ++col) maximum += matrix[row][col] * answer.q[col];
             QVERIFY(maximum <= answer.value + 1e-7);
         }
     }
 }
 void zeros() { QCOMPARE(solvePure({{0,0},{0,0}}).saddles.size(),size_t(4)); }
 void input() { double x; QVERIFY(parseNumber("-1,2e2",x)); QCOMPARE(x,-120.0); QVERIFY(!parseNumber("1,000.2",x)); QVERIFY(!parseNumber("NaN",x)); QVERIFY(!solvePure({{1},{1,2}}).valid); QVERIFY(!solvePure({{std::numeric_limits<double>::infinity()}}).valid); }
};
QTEST_APPLESS_MAIN(GameTest)
#include "test_game.moc"
