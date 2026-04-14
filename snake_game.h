#ifndef SNAKE_GAME_H
#define SNAKE_GAME_H

#include "snake_logic.h"

#include <QLabel>
#include <QList>
#include <QPoint>
#include <QPushButton>
#include <QRect>
#include <QTimer>
#include <QWidget>

class SnakeGame : public QWidget {
    Q_OBJECT

public:
    // Main widget that owns UI, game state, and AI decision flow.
    explicit SnakeGame(QWidget *parent = nullptr);

protected:
    void keyPressEvent(QKeyEvent *event) override;
    void keyReleaseEvent(QKeyEvent *event) override;
    void focusInEvent(QFocusEvent *event) override;
    void focusOutEvent(QFocusEvent *event) override;
    void paintEvent(QPaintEvent *event) override;

private slots:
    void gameLoop();
    void togglePause();

private:
    enum Direction { Up, Down, Left, Right };

    // UI/game lifecycle helpers.
    void setupUI();
    void initGame();

    // Movement and AI decision pipeline.
    void moveSnake();
    QPoint nextHeadPosition() const;
    void calculateDirection();
    void followPath();
    void findSafeDirection(int width, int height);
    // Validate whether a candidate food path keeps the snake survivable.
    bool isPathTailReachableAfterFood(const QList<QPoint> &foodPath, int width, int height) const;

    // Unified rule checks reused by movement, food generation and obstacles.
    bool isPositionSafe(const QPoint &pos, int width, int height, bool includeTail) const;
    bool isCellAvailableForFood(const QPoint &pos, int width, int height) const;
    bool isCellAvailableForObstacle(const QPoint &pos, int width, int height) const;
    bool tryPlaceRandomCell(QPoint &outPos, int width, int height);

    // Cached occupancy used by A* to avoid repeated O(n) body scans.
    void rebuildOccupiedCache(bool includeTail);
    Direction oppositeDirection(Direction dir) const;
    // Core rule updates per tick.
    void checkCollision();
    void checkFood();
    void generateFood();
    void generateObstacle();
    void endAsVictory();

    QRect gameArea;
    QList<QPoint> snake;
    QPoint food;
    QList<QPoint> obstacles;
    QList<QPoint> pathToFood;
    // Occupied grid cells (snake + obstacles) for fast collision/path queries.
    snake::CellSet occupiedCells;

    Direction direction = Right;
    Direction nextDirection = Right;
    int score = 0;
    bool gameOver = false;
    bool paused = false;
    bool isAccelerating = false;
    bool autoMode = false;
    bool showPath = true;
    bool pathFound = false;
    bool hasFood = false;

    // Last planning snapshot to avoid needless path recomputation every frame.
    QPoint lastPathHead;
    QPoint lastPathFood;

    const int cellSize = 20;
    const int normalSpeed = 150;
    const int acceleratedSpeed = 75;

    QTimer *timer = nullptr;
    QLabel *scoreLabel = nullptr;
    QLabel *statusLabel = nullptr;
    QPushButton *pauseButton = nullptr;
};

#endif // SNAKE_GAME_H
