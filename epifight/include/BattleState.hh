#ifndef BATTLESTATE_HH
#define BATTLESTATE_HH

#include "Pokemon.hh"
#include <vector>

struct BattleState {
	std::vector<Pokemon> playerPokemons;
	std::vector<Pokemon> enemyPokemons;
	int activePlayer;
	int activeEnemy;
};

#endif