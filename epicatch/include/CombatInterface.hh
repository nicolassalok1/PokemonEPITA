// CombatInterface.hh
#ifndef COMBATINTERFACE_HH
#define COMBATINTERFACE_HH

#include <string>
#include <vector>
#include <utility>
#include "Player.hh"
#include "Map.hh"
#include "TemplateLoader.hh"


class CombatInterface {
public:
	CombatInterface();
	~CombatInterface();

	 static void resolveBattleIfNeeded(Player& player,
                                            Map& map,
                                            std::vector<Pokemon>& mesPokemons,
                                            std::vector<Pokemon>& pokedex,
                                            AttackDatabase& atkDB,
                                            TypeMatrix& typeMatrix, std::string& playerLogin);

	bool handleNextPokemon(std::vector<Pokemon>& team, Pokemon& pAdverse);
};


#endif // COMBATINTERFACE_HH