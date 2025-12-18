#ifndef PLAYER_HH
#define PLAYER_HH

#include "State.hh"
#include "Map.hh"
#include <vector>
#include <string>

class Player {
public:

    Player(int startX, int startY);
    void move(const std::string &direction);
    void changeState(PlayerState newState);
    void catchPokemon();
    int getX() const;
    int getY() const;
    PlayerState getState() const;
    const std::vector<std::string> &getMoves() const;
    Position getPosition() const;
    void resetPosition(Map &map);

private:
    int x, y;
    PlayerState state;
    std::vector<std::string> moves;
};

#endif