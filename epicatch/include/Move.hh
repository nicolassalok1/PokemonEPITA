#ifndef MOVE_HH
#define MOVE_HH

#include <string>

enum class MoveType { UP, DOWN, LEFT, RIGHT, BIKE, SURF, FLASH, CATCH, END };

struct Move {
	MoveType type;
	int cost;
	std::string toString() const;

	Position & getPosition() const;
};

#endif