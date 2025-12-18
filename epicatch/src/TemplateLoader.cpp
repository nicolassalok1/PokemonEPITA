#include "../include/TemplateLoader.hh"

#include <random>  // pour std::random_device, std::mt19937, std::uniform_int_distribution

Pokemon makePokemon(int id, int level, std::vector<Pokemon> & pokedex) {
	return {id, level, pokedex[id].name, pokedex[id].type, pokedex[id].hp, pokedex[id].attack, pokedex[id].defense,
          pokedex[id].spAttack, pokedex[id].spDefense, pokedex[id].speed, pokedex[id].attacks};
}
bool isFainted(const Pokemon &p) {
	return p.hp <= 0;
}

std::map<int, Pokemon> loadPokemons(const std::string &csvPath) {
	std::ifstream file(csvPath);
	std::string line;
	std::map<int, Pokemon> pokedex;
	std::getline(file, line);
	while (std::getline(file, line)) {
		std::stringstream ss(line);
		std::string cell;
		Pokemon p;
		std::getline(ss, cell, ','); p.id = std::stoi(cell);
		std::getline(ss, p.name, ',');
		std::getline(ss, p.type, ',');
		std::getline(ss, cell, ','); p.hp = std::stoi(cell);
		std::getline(ss, cell, ','); p.attack = std::stoi(cell);
		std::getline(ss, cell, ','); p.defense = std::stoi(cell);
		std::getline(ss, cell, ','); p.spAttack = std::stoi(cell);
		std::getline(ss, cell, ','); p.spDefense = std::stoi(cell);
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


Pokemon makePokemonFromScratch(std::vector<Pokemon>& pokedex) {
	if (pokedex.empty()) {
		throw std::runtime_error("Pokedex is empty. Cannot generate a random Pokemon.");
	}

	// Tirage d'un index aléatoire
	size_t idx = rand() % pokedex.size();  // Version simple avec rand()

	Pokemon& p = pokedex[idx];

	return p;
}

std::vector<Pokemon> loadPokemonsV(const std::string& filePath) {
	std::vector<Pokemon> pokedex;
	std::ifstream file(filePath);
	if (!file.is_open()) {
		std::cerr << "[ERROR] Impossible d'ouvrir le fichier (loadPokemonsV) : " << filePath << std::endl;
		return pokedex;
	}

	std::string line;
	// Lecture de l'en-tête (skip)
	if (!std::getline(file, line)) {
		return pokedex;
	}

	// Lecture ligne par ligne
	while (std::getline(file, line)) {
		std::stringstream ss(line);
		std::string token;
		Pokemon pt;

		// ID
		if (!std::getline(ss, token, ',')) continue;
		pt.id = std::stoi(token);

		// Name
		if (!std::getline(ss, token, ',')) continue;
		pt.name = token;

		// Type
		if (!std::getline(ss, token, ',')) continue;
		pt.type = token;

		// Base HP
		if (!std::getline(ss, token, ',')) continue;
		pt.hp = std::stoi(token);

		if (!std::getline(ss, token, ',')) continue;
		pt.attack = std::stoi(token);

		if (!std::getline(ss, token, ',')) continue;
		pt.defense = std::stoi(token);

		if (!std::getline(ss, token, ',')) continue;
		pt.spAttack = std::stoi(token);

		if (!std::getline(ss, token, ',')) continue;
		pt.spDefense = std::stoi(token);

		if (!std::getline(ss, token, ',')) continue;
		pt.speed = std::stoi(token);

		for (int i = 0; i < 4; ++i) {
			std::getline(ss, token, ',');
			pt.attacks.push_back(std::stoi(token));
		}

		pokedex.push_back(pt);
	}

	return pokedex;
}