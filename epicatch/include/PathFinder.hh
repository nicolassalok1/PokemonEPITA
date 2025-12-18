#ifndef PATHFINDER_HH
#define PATHFINDER_HH

#include "Map.hh"

class PathFinder {
public:
	PathFinder(const Map &m);
	std::vector<Position> findPath(int startX, int startY, int goalX, int goalY);

private:
	const Map &map;
};

#endif