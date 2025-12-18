#include "../include/PathFinder.hh"
#include <queue>
#include <unordered_map>
#include <cmath>
#include <algorithm>

struct Node {
    Position pos;
    int cost;
    int g;

    bool operator>(const Node &other) const {
        return cost > other.cost;
    }
};

static int heuristic(const Position &a, const Position &b) {
    return std::abs(a.x - b.x) + std::abs(a.y - b.y);
}

static bool isWalkable(const Map &map, int x, int y) {
    return x >= 0 && x < map.getWidth() &&
           y >= 0 && y < map.getHeight() &&
           map.getCell(x, y) == 0;
}

PathFinder::PathFinder(const Map &m) : map(m) {}

std::vector<Position> PathFinder::findPath(int startX, int startY, int goalX, int goalY) {
    Position start = {startX, startY};
    Position goal = {goalX, goalY};

    std::priority_queue<Node, std::vector<Node>, std::greater<Node>> openSet;
    std::unordered_map<Position, Position> cameFrom;
    std::unordered_map<Position, int> gScore;

    openSet.push({start, heuristic(start, goal), 0});
    gScore[start] = 0;

    std::vector<Position> directions = {{1,0}, {-1,0}, {0,1}, {0,-1}};

    while (!openSet.empty()) {
        Node current = openSet.top();
        openSet.pop();

        if (current.pos == goal) {
            std::vector<Position> path;
            Position p = goal;
            while (p != start) {
                path.push_back(p);
                p = cameFrom[p];
            }
            path.push_back(start);
            std::reverse(path.begin(), path.end());
            return path;
        }

        for (const auto &dir : directions) {
            Position neighbor = {current.pos.x + dir.x, current.pos.y + dir.y};
            if (!isWalkable(map, neighbor.x, neighbor.y)) continue;

            int tentativeG = current.g + 1;
            if (!gScore.count(neighbor) || tentativeG < gScore[neighbor]) {
                cameFrom[neighbor] = current.pos;
                gScore[neighbor] = tentativeG;
                int fScore = tentativeG + heuristic(neighbor, goal);
                openSet.push({neighbor, fScore, tentativeG});
            }
        }
    }

    return {};
}