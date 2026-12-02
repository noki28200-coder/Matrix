#include "../src/game.h"
#include <QtTest>
#include <limits>
class GameTest : public QObject {
    Q_OBJECT
private slots:
 void pure() { auto r=solvePure({{3,1},{4,2}}); QVERIFY(r.valid); QCOMPARE(r.alpha,2.0); QCOMPARE(r.beta,2.0); QCOMPARE(r.saddles.size(),size_t(1)); QCOMPARE(r.saddles[0],(std::pair<int,int>{1,1})); }
 void mixed() { auto r=solvePure({{1,-1},{-1,1}}); QCOMPARE(r.alpha,-1.0); QCOMPARE(r.beta,1.0); QVERIFY(r.saddles.empty()); }
 void zeros() { QCOMPARE(solvePure({{0,0},{0,0}}).saddles.size(),size_t(4)); }
 void input() { double x; QVERIFY(parseNumber("-1,2e2",x)); QCOMPARE(x,-120.0); QVERIFY(!parseNumber("1,000.2",x)); QVERIFY(!parseNumber("NaN",x)); QVERIFY(!solvePure({{1},{1,2}}).valid); QVERIFY(!solvePure({{std::numeric_limits<double>::infinity()}}).valid); }
};
QTEST_APPLESS_MAIN(GameTest)
#include "test_game.moc"
