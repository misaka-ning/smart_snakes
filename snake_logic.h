#ifndef SNAKE_LOGIC_H
#define SNAKE_LOGIC_H

#include <QList>
#include <QPoint>

#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace snake {

using CellKey = int;
using CellSet = std::unordered_set<CellKey>;

CellKey toCellKey(const QPoint &pos, int width);
bool isInsideBoard(const QPoint &pos, int width, int height);
int manhattan(const QPoint &a, const QPoint &b);

// A* pathfinding over a grid with blocked cells.
// Returns true and fills outPath (excluding start, including end) when reachable.
bool findPathAStar(const QPoint &start,
                   const QPoint &end,
                   int width,
                   int height,
                   const CellSet &blockedCells,
                   QList<QPoint> &outPath);

} // namespace snake

#endif // SNAKE_LOGIC_H
