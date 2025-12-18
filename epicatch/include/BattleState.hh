#ifndef BATTLESTATE_HH
#define BATTLESTATE_HH

#include "TemplateLoader.hh"
#include <vector>

struct BattleState {
	Pokemon playerPokemon;
	Pokemon enemyPokemon;
	int activePlayer;
	int activeEnemy;
};

#endif