#include "../include/Player.hh"
#include <iostream>

Player::Player(int startX, int startY) : x(startX), y(startY), state(PlayerState::NORMAL) {}

void Player::move(const std::string &direction) {


	if (direction == "U") this->y += 1;
	else if (direction == "D") this->y += 1;
	else if (direction == "L") this->x -= 1;
	else if (direction == "R") this->x += 1;

	moves.push_back(direction);
}

void Player::changeState(PlayerState newState) {
	state = newState;
}

void Player::catchPokemon() {
	moves.push_back("C");
}

Position Player::getPosition() const {
	return {x, y};
}
int Player::getX() const { return x; }
int Player::getY() const { return y; }
PlayerState Player::getState() const { return state; }
const std::vector<std::string> &Player::getMoves() const { return moves; }

void Player::resetPosition(Map &map) {
	x = map.getStartX();
	y = map.getStartY();
}

