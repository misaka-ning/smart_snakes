#include "snake_game.h"

#include <QFocusEvent>
#include <QKeyEvent>
#include <QMessageBox>
#include <QPainter>

#include <random>

namespace {
int randomBounded(int upperExclusive) {
    // Single RNG instance avoids re-seeding cost per call.
    static std::mt19937 engine(std::random_device{}());
    std::uniform_int_distribution<int> dist(0, upperExclusive - 1);
    return dist(engine);
}
} // namespace

SnakeGame::SnakeGame(QWidget *parent) : QWidget(parent) {
    setFixedSize(800, 600);
    setWindowTitle("misaka\u7684\u8d2a\u5403\u86c7\u6e38\u620f");
    setStyleSheet("background-color: #2c3e50;");
    setFocusPolicy(Qt::StrongFocus);
    setFocus();

    setupUI();

    timer = new QTimer(this);
    // Tick-driven game loop; all game state updates run here.
    connect(timer, &QTimer::timeout, this, &SnakeGame::gameLoop);

    initGame();
    timer->start(normalSpeed);
}

void SnakeGame::keyPressEvent(QKeyEvent *event) {
    // Input is intentionally ignored for direction switches in auto mode
    // so AI and user controls never fight each other.
    switch (event->key()) {
    case Qt::Key_Up:
        if (!autoMode && direction != Down) direction = Up;
        break;
    case Qt::Key_Down:
        if (!autoMode && direction != Up) direction = Down;
        break;
    case Qt::Key_Left:
        if (!autoMode && direction != Right) direction = Left;
        break;
    case Qt::Key_Right:
        if (!autoMode && direction != Left) direction = Right;
        break;
    case Qt::Key_Space:
        // Toggle acceleration instead of "hold to sprint".
        if (!gameOver && !paused) isAccelerating = !isAccelerating;
        break;
    case Qt::Key_P:
        if (gameOver) {
            initGame();
            gameOver = false;
            statusLabel->setText("\u6e38\u620f\u8fdb\u884c\u4e2d");
            setFocus();
        } else {
            togglePause();
        }
        break;
    case Qt::Key_A:
        // Switching mode invalidates the current path immediately.
        autoMode = !autoMode;
        statusLabel->setText(autoMode ? "\u81ea\u52a8\u6a21\u5f0f" : "\u624b\u52a8\u6a21\u5f0f");
        pathFound = false;
        pathToFood.clear();
        update();
        break;
    case Qt::Key_M:
        showPath = !showPath;
        update();
        break;
    default:
        break;
    }
    if (!hasFocus()) setFocus();
}

void SnakeGame::keyReleaseEvent(QKeyEvent *event) {
    QWidget::keyReleaseEvent(event);
}

void SnakeGame::focusInEvent(QFocusEvent *event) {
    Q_UNUSED(event);
    setStyleSheet("background-color: #2c3e50; border: 2px solid #3498db;");
}

void SnakeGame::focusOutEvent(QFocusEvent *event) {
    Q_UNUSED(event);
    setStyleSheet("background-color: #2c3e50; border: 2px solid #e74c3c;");
}

void SnakeGame::paintEvent(QPaintEvent *event) {
    Q_UNUSED(event);
    QPainter painter(this);

    painter.setPen(QPen(QColor("#3498db"), 3));
    painter.drawRect(gameArea);

    // Draw size is slightly smaller than cell size for visual separation.
    const int snakeDrawSize = cellSize - 2;
    painter.setBrush(autoMode ? QColor("#3498db") : QColor("#2ecc71"));
    for (const QPoint &point : snake) {
        painter.drawRoundedRect(QRectF(gameArea.left() + point.x() * cellSize,
                                       gameArea.top() + point.y() * cellSize,
                                       snakeDrawSize,
                                       snakeDrawSize),
                                3,
                                3);
    }

    if (!snake.isEmpty()) {
        painter.setBrush(QColor("#c0ff31"));
        painter.drawRoundedRect(QRectF(gameArea.left() + snake.first().x() * cellSize,
                                       gameArea.top() + snake.first().y() * cellSize,
                                       snakeDrawSize,
                                       snakeDrawSize),
                                5,
                                5);
    }

    if (hasFood) {
        painter.setBrush(QColor("#e74c3c"));
        painter.drawEllipse(QRectF(gameArea.left() + food.x() * cellSize,
                                   gameArea.top() + food.y() * cellSize,
                                   cellSize,
                                   cellSize));
    }

    painter.setBrush(QColor("#9b59b6"));
    for (const QPoint &obstacle : obstacles) {
        painter.drawRect(QRectF(gameArea.left() + obstacle.x() * cellSize,
                                gameArea.top() + obstacle.y() * cellSize,
                                cellSize,
                                cellSize));
    }

    if (autoMode && showPath && !pathToFood.isEmpty()) {
        painter.setPen(QPen(QColor("#f1c40f"), 2, Qt::DotLine));
        QPoint lastPoint = snake.first();
        for (const QPoint &point : pathToFood) {
            const QPointF p1(gameArea.left() + lastPoint.x() * cellSize + cellSize / 2,
                             gameArea.top() + lastPoint.y() * cellSize + cellSize / 2);
            const QPointF p2(gameArea.left() + point.x() * cellSize + cellSize / 2,
                             gameArea.top() + point.y() * cellSize + cellSize / 2);
            painter.drawLine(p1, p2);
            lastPoint = point;
        }

        painter.setBrush(QColor(241, 196, 15, 100));
        for (const QPoint &point : pathToFood) {
            painter.drawEllipse(QRectF(gameArea.left() + point.x() * cellSize + cellSize / 4,
                                       gameArea.top() + point.y() * cellSize + cellSize / 4,
                                       cellSize / 2,
                                       cellSize / 2));
        }
    }

    if (gameOver) {
        painter.fillRect(rect(), QColor(0, 0, 0, 150));
        painter.setPen(Qt::white);
        painter.setFont(QFont("Arial", 24, QFont::Bold));
        painter.drawText(rect(),
                         Qt::AlignCenter,
                         "\u6e38\u620f\u7ed3\u675f!\n\u5f97\u5206: " + QString::number(score) +
                             "\n\u6309P\u952e\u91cd\u65b0\u5f00\u59cb");
    }

    if (!hasFocus()) {
        painter.fillRect(rect(), QColor(0, 0, 0, 100));
        painter.setPen(Qt::white);
        painter.setFont(QFont("Arial", 16, QFont::Bold));
        painter.drawText(rect(),
                         Qt::AlignCenter,
                         "\u70b9\u51fb\u6e38\u620f\u533a\u57df\u83b7\u53d6\u7126\u70b9\n"
                         "\u7136\u540e\u4f7f\u7528\u65b9\u5411\u952e\u63a7\u5236");
    }

    painter.setPen(Qt::white);
    painter.setFont(QFont("Arial", 12));
    painter.drawText(QRect(20, 550, 200, 30),
                     autoMode ? "\u6a21\u5f0f: \u81ea\u52a8 (A\u952e\u5207\u6362)"
                              : "\u6a21\u5f0f: \u624b\u52a8 (A\u952e\u5207\u6362)");
    painter.drawText(QRect(250, 550, 200, 30),
                     showPath ? "\u8def\u5f84: \u663e\u793a (M\u952e\u5207\u6362)"
                              : "\u8def\u5f84: \u9690\u85cf (M\u952e\u5207\u6362)");
}

void SnakeGame::gameLoop() {
    // Keep timer interval in sync with current speed mode.
    if (isAccelerating && timer->interval() != acceleratedSpeed) {
        timer->setInterval(acceleratedSpeed);
    } else if (!isAccelerating && timer->interval() != normalSpeed) {
        timer->setInterval(normalSpeed);
    }

    if (gameOver) return;
    if (paused) {
        // Keep repaint active while paused so UI state (label/button) never appears stale.
        update();
        return;
    }

    if (autoMode) {
        calculateDirection();
    }

    const int width = gameArea.width() / cellSize;
    const int height = gameArea.height() / cellSize;
    const QPoint nextHead = nextHeadPosition();
    // Pre-check boundary before movement to avoid one-frame out-of-bounds render.
    if (!snake::isInsideBoard(nextHead, width, height)) {
        gameOver = true;
        timer->stop();
        statusLabel->setText("\u6e38\u620f\u7ed3\u675f");
        update();
        return;
    }

    moveSnake();
    checkCollision();
    checkFood();
    update();
}

void SnakeGame::togglePause() {
    if (gameOver) return;

    paused = !paused;
    if (paused) {
        statusLabel->setText("\u6e38\u620f\u6682\u505c");
        pauseButton->setText("\u7ee7\u7eed\u6e38\u620f");
    } else {
        statusLabel->setText(autoMode ? "\u81ea\u52a8\u6a21\u5f0f" : "\u624b\u52a8\u6a21\u5f0f");
        pauseButton->setText("\u6682\u505c\u6e38\u620f");
    }
    update();
}

void SnakeGame::setupUI() {
    // Logical board area: all game coordinates are mapped into this rectangle.
    gameArea = QRect(50, 50, 700, 440);

    scoreLabel = new QLabel("\u5f97\u5206: 0", this);
    scoreLabel->setGeometry(20, 10, 150, 30);
    scoreLabel->setStyleSheet("QLabel { color: white; font-size: 16px; font-weight: bold; }");

    statusLabel = new QLabel("\u6e38\u620f\u8fdb\u884c\u4e2d", this);
    statusLabel->setGeometry(300, 10, 200, 30);
    statusLabel->setAlignment(Qt::AlignCenter);
    statusLabel->setStyleSheet("QLabel { color: #f39c12; font-size: 16px; font-weight: bold; }");

    pauseButton = new QPushButton("\u6682\u505c\u6e38\u620f", this);
    pauseButton->setGeometry(600, 10, 120, 30);
    pauseButton->setStyleSheet(
        "QPushButton { background-color: #3498db; color: white; border: none; border-radius: 5px; font-weight: bold; }"
        "QPushButton:hover { background-color: #2980b9; }");
    connect(pauseButton, &QPushButton::clicked, this, &SnakeGame::togglePause);

    QLabel *instructions = new QLabel(
        "\u65b9\u5411\u952e\u63a7\u5236\u79fb\u52a8 | "
        "\u7a7a\u683c\u952e\u5207\u6362\u52a0\u901f | "
        "P\u952e\u6682\u505c/\u91cd\u65b0\u5f00\u59cb | "
        "A\u952e\u81ea\u52a8\u6a21\u5f0f | M\u952e\u663e\u793a\u8def\u5f84",
        this);
    instructions->setGeometry(150, 520, 500, 30);
    instructions->setAlignment(Qt::AlignCenter);
    instructions->setStyleSheet("QLabel { color: #bdc3c7; font-size: 14px; }");
}

void SnakeGame::initGame() {
    // Reset all dynamic game state to a clean start.
    snake.clear();
    obstacles.clear();
    pathToFood.clear();
    occupiedCells.clear();
    pathFound = false;

    const int width = gameArea.width() / cellSize;
    const int height = gameArea.height() / cellSize;
    const int startX = width / 2;
    const int startY = height / 2;

    snake.append(QPoint(startX, startY));
    snake.append(QPoint(startX - 1, startY));
    snake.append(QPoint(startX - 2, startY));

    direction = Right;
    nextDirection = direction;
    score = 0;
    gameOver = false;
    paused = false;
    isAccelerating = false;
    autoMode = false;
    showPath = true;
    hasFood = false;
    lastPathHead = QPoint(-1, -1);
    lastPathFood = QPoint(-1, -1);

    generateFood();
    for (int i = 0; i < 5; ++i) {
        generateObstacle();
    }

    scoreLabel->setText("\u5f97\u5206: " + QString::number(score));
    statusLabel->setText("\u624b\u52a8\u6a21\u5f0f");
    pauseButton->setText("\u6682\u505c\u6e38\u620f");
    timer->setInterval(normalSpeed);
    if (!timer->isActive()) {
        timer->start(normalSpeed);
    }
    setFocus();
}

void SnakeGame::moveSnake() {
    if (snake.isEmpty()) return;

    QPoint head = snake.first();
    if (autoMode) direction = nextDirection;

    switch (direction) {
    case Up:
        head.ry()--;
        break;
    case Down:
        head.ry()++;
        break;
    case Left:
        head.rx()--;
        break;
    case Right:
        head.rx()++;
        break;
    }

    snake.prepend(head);
    // Regular movement keeps length constant (growth is handled in checkFood()).
    snake.removeLast();
}

QPoint SnakeGame::nextHeadPosition() const {
    if (snake.isEmpty()) return QPoint(-1, -1);

    QPoint head = snake.first();
    const Direction stepDir = autoMode ? nextDirection : direction;

    switch (stepDir) {
    case Up:
        head.ry()--;
        break;
    case Down:
        head.ry()++;
        break;
    case Left:
        head.rx()--;
        break;
    case Right:
        head.rx()++;
        break;
    }
    return head;
}

void SnakeGame::calculateDirection() {
    if (snake.isEmpty() || !hasFood) return;

    const int width = gameArea.width() / cellSize;
    const int height = gameArea.height() / cellSize;
    const QPoint head = snake.first();

    static int frameCount = 0;
    // Replan when world state changes, plus periodic refresh every few frames.
    const bool needReplanBecauseStateChanged = (head != lastPathHead) || (food != lastPathFood);
    const bool needPeriodicReplan = (frameCount++ % 5 == 0);

    if (!needReplanBecauseStateChanged && !needPeriodicReplan && pathFound) {
        followPath();
        return;
    }

    // Build occupancy once for path planning, then reuse O(1) lookup during A*.
    rebuildOccupiedCache(false);
    pathFound = snake::findPathAStar(head, food, width, height, occupiedCells, pathToFood);
    if (pathFound && !isPathTailReachableAfterFood(pathToFood, width, height)) {
        // Reject shortest-to-food paths that trap the snake after eating.
        pathFound = false;
        pathToFood.clear();
    }

    lastPathHead = head;
    lastPathFood = food;

    if (pathFound) {
        followPath();
    } else {
        findSafeDirection(width, height);
    }
}

bool SnakeGame::isPathTailReachableAfterFood(const QList<QPoint> &foodPath, int width, int height) const {
    if (snake.isEmpty() || foodPath.isEmpty()) {
        return false;
    }

    QList<QPoint> simulatedSnake = snake;

    // Replay candidate path to evaluate connectivity after eating.
    // This is cheaper than running full lookahead search trees.
    for (const QPoint &step : foodPath) {
        simulatedSnake.prepend(step);
        const bool eatsFoodThisStep = (step == food);
        if (!eatsFoodThisStep) {
            simulatedSnake.removeLast();
        }
    }

    const QPoint simulatedHead = simulatedSnake.first();
    const QPoint simulatedTail = simulatedSnake.last();
    if (simulatedHead == simulatedTail) {
        return true;
    }

    snake::CellSet blocked;
    blocked.reserve(static_cast<size_t>(obstacles.size() + simulatedSnake.size()));

    for (const QPoint &obstacle : obstacles) {
        blocked.insert(snake::toCellKey(obstacle, width));
    }

    // Keep tail passable because tail advances over time and is a valid target.
    for (int i = 0; i < simulatedSnake.size() - 1; ++i) {
        blocked.insert(snake::toCellKey(simulatedSnake[i], width));
    }

    QList<QPoint> tailPath;
    return snake::findPathAStar(simulatedHead, simulatedTail, width, height, blocked, tailPath);
}

void SnakeGame::followPath() {
    if (pathToFood.isEmpty()) {
        pathFound = false;
        return;
    }

    const QPoint nextPoint = pathToFood.first();
    const QPoint head = snake.first();

    if (nextPoint.x() > head.x()) nextDirection = Right;
    else if (nextPoint.x() < head.x()) nextDirection = Left;
    else if (nextPoint.y() > head.y()) nextDirection = Down;
    else if (nextPoint.y() < head.y()) nextDirection = Up;

    pathToFood.removeFirst();
}

void SnakeGame::findSafeDirection(int width, int height) {
    const QPoint head = snake.first();
    const QList<Direction> directions = {Up, Down, Left, Right};
    QList<Direction> safeDirections;

    // Reuse same occupancy rule as A*: body (except tail) + obstacles are blocked.
    rebuildOccupiedCache(false);

    for (Direction dir : directions) {
        if (dir == oppositeDirection(direction)) continue;

        QPoint next = head;
        switch (dir) {
        case Up:
            next.ry()--;
            break;
        case Down:
            next.ry()++;
            break;
        case Left:
            next.rx()--;
            break;
        case Right:
            next.rx()++;
            break;
        }

        if (isPositionSafe(next, width, height, false)) {
            safeDirections.append(dir);
        }
    }

    // Prefer continuing current direction to avoid needless zig-zag.
    if (!safeDirections.isEmpty()) {
        nextDirection = safeDirections.contains(direction) ? direction : safeDirections.first();
    } else {
        nextDirection = oppositeDirection(direction);
    }
}

bool SnakeGame::isPositionSafe(const QPoint &pos, int width, int height, bool includeTail) const {
    if (!snake::isInsideBoard(pos, width, height)) {
        return false;
    }

    // Single rule entry to keep movement/path/placement constraints consistent.
    if (includeTail) {
        for (const QPoint &p : snake) {
            if (p == pos) return false;
        }
    } else {
        const int bodyCount = qMax(0, snake.size() - 1);
        for (int i = 0; i < bodyCount; ++i) {
            if (snake[i] == pos) return false;
        }
    }

    for (const QPoint &obs : obstacles) {
        if (obs == pos) return false;
    }

    return true;
}

bool SnakeGame::isCellAvailableForFood(const QPoint &pos, int width, int height) const {
    return isPositionSafe(pos, width, height, true);
}

bool SnakeGame::isCellAvailableForObstacle(const QPoint &pos, int width, int height) const {
    if (!isPositionSafe(pos, width, height, true)) {
        return false;
    }
    if (hasFood && pos == food) {
        return false;
    }
    return !(pos.x() == 0 || pos.x() == width - 1 || pos.y() == 0 || pos.y() == height - 1);
}

bool SnakeGame::tryPlaceRandomCell(QPoint &outPos, int width, int height) {
    // Random-first strategy keeps placement cheap in sparse maps.
    int tries = 100;
    while (tries-- > 0) {
        const QPoint candidate(randomBounded(width), randomBounded(height));
        if (isCellAvailableForFood(candidate, width, height)) {
            outPos = candidate;
            return true;
        }
    }
    return false;
}

void SnakeGame::rebuildOccupiedCache(bool includeTail) {
    occupiedCells.clear();
    const int width = gameArea.width() / cellSize;
    if (width <= 0) return;

    // Excluding tail is useful for movement planning because tail usually vacates.
    const int bodyCount = includeTail ? snake.size() : qMax(0, snake.size() - 1);
    for (int i = 0; i < bodyCount; ++i) {
        occupiedCells.insert(snake::toCellKey(snake[i], width));
    }
    for (const QPoint &obstacle : obstacles) {
        occupiedCells.insert(snake::toCellKey(obstacle, width));
    }
}

SnakeGame::Direction SnakeGame::oppositeDirection(Direction dir) const {
    switch (dir) {
    case Up:
        return Down;
    case Down:
        return Up;
    case Left:
        return Right;
    case Right:
        return Left;
    default:
        return dir;
    }
}

void SnakeGame::checkCollision() {
    if (snake.isEmpty()) return;

    const QPoint head = snake.first();
    const int width = gameArea.width() / cellSize;
    const int height = gameArea.height() / cellSize;

    if (!snake::isInsideBoard(head, width, height)) {
        gameOver = true;
    }

    // Start from index 1 to skip head-head comparison.
    for (int i = 1; i < snake.size(); ++i) {
        if (head == snake[i]) {
            gameOver = true;
            break;
        }
    }

    if (!gameOver) {
        for (const QPoint &obstacle : obstacles) {
            if (head == obstacle) {
                gameOver = true;
                break;
            }
        }
    }

    if (gameOver) {
        timer->stop();
        statusLabel->setText("\u6e38\u620f\u7ed3\u675f");
        update();
    }
}

void SnakeGame::checkFood() {
    if (!hasFood || snake.isEmpty()) return;

    if (snake.first() == food) {
        score += 10;
        scoreLabel->setText("\u5f97\u5206: " + QString::number(score));

        const QPoint tail = snake.last();
        // Growth by duplicating current tail segment.
        snake.append(tail);

        generateFood();
        if (score % 30 == 0) {
            generateObstacle();
        }

        pathToFood.clear();
        pathFound = false;
    }
}

void SnakeGame::generateFood() {
    const int width = qMax(1, gameArea.width() / cellSize);
    const int height = qMax(1, gameArea.height() / cellSize);

    QPoint candidate;
    if (tryPlaceRandomCell(candidate, width, height)) {
        food = candidate;
        hasFood = true;
        return;
    }

    // Deterministic scan guarantees placement when any empty cell exists.
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            const QPoint pos(x, y);
            if (isCellAvailableForFood(pos, width, height)) {
                food = pos;
                hasFood = true;
                return;
            }
        }
    }

    // No free cell means board is full; treat as victory.
    endAsVictory();
}

void SnakeGame::generateObstacle() {
    if (gameOver) return;

    const int width = qMax(1, gameArea.width() / cellSize);
    const int height = qMax(1, gameArea.height() / cellSize);

    // Bounded attempts avoid stalls on near-full boards.
    int tries = 100;
    while (tries-- > 0) {
        const QPoint obstacle(randomBounded(width), randomBounded(height));
        if (isCellAvailableForObstacle(obstacle, width, height)) {
            obstacles.append(obstacle);
            return;
        }
    }

    statusLabel->setText("\u969c\u788d\u751f\u6210\u5931\u8d25: \u7a7a\u4f4d\u4e0d\u8db3");
}

void SnakeGame::endAsVictory() {
    // Unified terminal transition for "board fully occupied" condition.
    hasFood = false;
    gameOver = true;
    timer->stop();
    statusLabel->setText("\u80dc\u5229: \u5730\u56fe\u5df2\u586b\u6ee1");
    QMessageBox::information(this,
                             "\u80dc\u5229",
                             "\u5df2\u65e0\u53ef\u7528\u98df\u7269\u4f4d\u7f6e\uff0c\u6e38\u620f\u80dc\u5229\uff01");
}
