#include <QtTest/QtTest>

#include "snake_logic.h"

class SnakeLogicTest : public QObject {
    Q_OBJECT

private slots:
    void insideBoardCheck();
    void blockedTargetHasNoPath();
    void simplePathFound();
};

void SnakeLogicTest::insideBoardCheck() {
    QVERIFY(snake::isInsideBoard(QPoint(0, 0), 10, 8));
    QVERIFY(snake::isInsideBoard(QPoint(9, 7), 10, 8));
    QVERIFY(!snake::isInsideBoard(QPoint(-1, 0), 10, 8));
    QVERIFY(!snake::isInsideBoard(QPoint(10, 0), 10, 8));
}

void SnakeLogicTest::blockedTargetHasNoPath() {
    snake::CellSet blocked;
    blocked.insert(snake::toCellKey(QPoint(3, 3), 10));
    QList<QPoint> path;
    QVERIFY(!snake::findPathAStar(QPoint(0, 0), QPoint(3, 3), 10, 10, blocked, path));
    QVERIFY(path.isEmpty());
}

void SnakeLogicTest::simplePathFound() {
    snake::CellSet blocked;

    // Build a vertical wall and keep exactly one opening.
    for (int y = 0; y < 6; ++y) {
        if (y == 2) continue;
        blocked.insert(snake::toCellKey(QPoint(3, y), 8));
    }

    QList<QPoint> path;
    QVERIFY(snake::findPathAStar(QPoint(1, 2), QPoint(6, 2), 8, 6, blocked, path));
    QVERIFY(!path.isEmpty());
    QCOMPARE(path.last(), QPoint(6, 2));
}

QTEST_MAIN(SnakeLogicTest)
#include "snake_logic_test.moc"
