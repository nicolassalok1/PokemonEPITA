#ifndef MAP_HH
#define MAP_HH

#include <string>
#include <tuple>
#include <vector>

enum class TileType { GRASS, WATER, DEEPWATER, BLOCK, POKEMON, CAVERN, END };

struct Tile {
	TileType type;
	int x, y;
	std::string content;
};

struct Position {
	int x, y;

	bool operator==(const Position &other) const { return x == other.x && y == other.y; }
	bool operator!=(const Position &other) const { return !(*this == other); }
	bool operator<(const Position &other) const { return std::tie(x, y) < std::tie(other.x, other.y); }
};

namespace std {
	template <>
	struct hash<Position> {
		size_t operator()(const Position &p) const {
			return hash<int>()(p.x) ^ (hash<int>()(p.y) << 1);
		}
	};
}

class Map {
public:
	Map(const std::string &filepath);

	const Tile &getTile(int x, int y) const;
	int getSize() const;
	int getMaxMoves() const;

	void print(bool showLegend = true) const;
	void printWithPath(const std::vector<Position> &path, bool showLegend = true, const Position *playerPos = nullptr) const;

	int getWidth() const;
	int getHeight() const;
	int getCell(int x, int y) const;

	int getStartX() const;
	int getStartY() const;

	TileType getTileType(int x, int y) const;
	void setTileType(int x, int y, TileType type);

	std::vector<std::pair<int, int>> getAllPokemonPositions() const;

private:
	std::vector<std::vector<Tile>> grid;
	int size;
	int maxMoves;
	int startX = 0;
	int startY = 0;
};

#endif
