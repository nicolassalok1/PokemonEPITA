#include "../include/Pokemon.hh"

Pokemon makePokemon(int id, int level, const PokemonTemplate &base) {
	return {id, level, base.name, base.type, base.hp, base.attack, base.defense, base.spatk, base.spdef, base.speed, base.attacks};
}
bool isFainted(const Pokemon &p) {
	return p.hp <= 0;
}

std::map<int, PokemonTemplate> loadPokemonTemplates(const std::string &csvPath) {
	std::ifstream file(csvPath);
	std::string line;
	std::map<int, PokemonTemplate> pokedex;
	std::getline(file, line);
	while (std::getline(file, line)) {
		std::stringstream ss(line);
		std::string cell;
		PokemonTemplate p;
		std::getline(ss, cell, ','); p.id = std::stoi(cell);
		std::getline(ss, p.name, ',');
		std::getline(ss, p.type, ',');
		std::getline(ss, cell, ','); p.hp = std::stoi(cell);
		std::getline(ss, cell, ','); p.attack = std::stoi(cell);
		std::getline(ss, cell, ','); p.defense = std::stoi(cell);
		std::getline(ss, cell, ','); p.spatk = std::stoi(cell);
		std::getline(ss, cell, ','); p.spdef = std::stoi(cell);
		std::getline(ss, cell, ','); p.speed = std::stoi(cell);
		for (int i = 0; i < 4; ++i) {
			std::getline(ss, cell, ',');
			p.attacks.push_back(std::stoi(cell));
		}
		pokedex[p.id] = p;
	}
	return pokedex;
}

void applyAttack(const Attack &atk, Pokemon &user, Pokemon &target, const TypeMatrix &types) {
	float multiplier = types.getMultiplier(target.type, atk.type);
	int damage = 0;
	if (atk.category == Category::PHYSICAL) {
		damage = static_cast<int>((atk.power + (user.attack - target.defense)) * multiplier);
	} else if (atk.category == Category::SPECIAL) {
		damage = static_cast<int>((atk.power + (user.spAttack - target.spDefense)) * multiplier);
	} else if (atk.category == Category::STATUS) {
		Pokemon &targeted = atk.self ? user : target;
		targeted.attack += atk.atk;
		targeted.defense += atk.def;
		targeted.spAttack += atk.spatk;
		targeted.spDefense += atk.spdef;
		targeted.speed += atk.spd;
		if (atk.power != 0) targeted.hp += atk.power;
	}
	if (damage > 0) target.hp -= std::max(1, damage);
	if (target.hp < 0) target.hp = 0;
}

Pokemon makePokemonFromScratch(){
  auto pokedex = loadPokemonTemplates("../../given_files/data/pokemon.csv");
	TypeMatrix typeMatrix;
	if (!typeMatrix.load("../../given_files/data/pokemon.csv")) {
		std::cerr << "Erreur chargement type.csv" << std::endl;
                return Pokemon();
	}
  Pokemon p;

  return p;
 }