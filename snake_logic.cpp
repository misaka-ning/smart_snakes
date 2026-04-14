#include "snake_logic.h"

#include <queue>

namespace snake {

CellKey toCellKey(const QPoint &pos, int width) {
    // Flatten (x,y) to one integer key for unordered containers.
    return pos.y() * width + pos.x();
}

bool isInsideBoard(const QPoint &pos, int width, int height) {
    return pos.x() >= 0 && pos.x() < width && pos.y() >= 0 && pos.y() < height;
}

int manhattan(const QPoint &a, const QPoint &b) {
    return qAbs(a.x() - b.x()) + qAbs(a.y() - b.y());
}

bool findPathAStar(const QPoint &start,
                   const QPoint &end,
                   int width,
                   int height,
                   const CellSet &blockedCells,
                   QList<QPoint> &outPath) {
    // Node stores the position and f/g scores.
    // h is recomputed from Manhattan distance when pushing.
    struct Node {
        QPoint pos;
        int f;
        int g;
        bool operator>(const Node &other) const { return f > other.f; }
    };

    static const std::vector<QPoint> kDirections = {
        QPoint(0, -1), QPoint(0, 1), QPoint(-1, 0), QPoint(1, 0)
    };

    outPath.clear();

    if (!isInsideBoard(start, width, height) || !isInsideBoard(end, width, height)) {
        return false;
    }

    const CellKey startKey = toCellKey(start, width);
    const CellKey endKey = toCellKey(end, width);
    if (blockedCells.find(endKey) != blockedCells.end()) {
        return false;
    }

    std::priority_queue<Node, std::vector<Node>, std::greater<Node>> openSet;
    // cameFrom maps childKey -> parentKey for path reconstruction.
    std::unordered_map<CellKey, CellKey> cameFrom;
    std::unordered_map<CellKey, int> gScore;
    std::unordered_set<CellKey> closedSet;

    openSet.push(Node{start, manhattan(start, end), 0});
    gScore[startKey] = 0;

    while (!openSet.empty()) {
        const Node current = openSet.top();
        openSet.pop();
        const CellKey currentKey = toCellKey(current.pos, width);

        if (closedSet.find(currentKey) != closedSet.end()) {
            continue;
        }
        closedSet.insert(currentKey);

        if (currentKey == endKey) {
            // Reconstruct path from end to start by following parent links.
            QPoint p = end;
            while (p != start) {
                outPath.prepend(p);
                p = QPoint(cameFrom[toCellKey(p, width)] % width,
                           cameFrom[toCellKey(p, width)] / width);
            }
            return true;
        }

        for (const QPoint &dir : kDirections) {
            const QPoint neighbor = current.pos + dir;
            if (!isInsideBoard(neighbor, width, height)) {
                continue;
            }

            const CellKey neighborKey = toCellKey(neighbor, width);
            if (blockedCells.find(neighborKey) != blockedCells.end()) {
                continue;
            }
            if (closedSet.find(neighborKey) != closedSet.end()) {
                continue;
            }

            const int tentativeG = gScore[currentKey] + 1;
            const auto it = gScore.find(neighborKey);
            if (it == gScore.end() || tentativeG < it->second) {
                // Found a better route to neighbor; refresh parent and score.
                cameFrom[neighborKey] = currentKey;
                gScore[neighborKey] = tentativeG;
                openSet.push(Node{neighbor, tentativeG + manhattan(neighbor, end), tentativeG});
            }
        }
    }

    return false;
}

} // namespace snake
