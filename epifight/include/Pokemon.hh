#ifndef POKEMON_HH
#define POKEMON_HH

#include <string>
#include <vector>
#include <map>
#include <fstream>
#include <sstream>
#include <iostream>
#include <string>


struct Pokemon {
	int id, level;
	std::string name, type;
	int hp, attack, defense, spAttack, spDefense, speed;
	std::vector<int> attacks;
};

struct PokemonTemplate {
    int id;
    std::string name, type;
    int hp, attack, defense, spatk, spdef, speed;
    std::vector<int> attacks;
};

enum class Category { PHYSICAL, SPECIAL, STATUS };

struct Attack {
	int id;
	std::string name, type;
	Category category;
	int power;
	bool self;
	int atk, def, spatk, spdef, spd;
};




class AttackDatabase {
public:
    bool load(const std::string &csvPath) {
        std::ifstream file(csvPath);
        if (!file.is_open()) return false;

        std::string line;
        std::getline(file, line);
        while (std::getline(file, line)) {
            std::stringstream ss(line);
            std::string token;
            Attack atk;

            std::getline(ss, token, ','); atk.id = std::stoi(token);
            std::getline(ss, atk.name, ',');
            std::getline(ss, atk.type, ',');
            std::getline(ss, token, ','); atk.category = token == "PHYSICAL" ? Category::PHYSICAL : token == "SPECIAL" ? Category::SPECIAL : Category::STATUS;
            std::getline(ss, token, ','); atk.power = std::stoi(token);
            std::getline(ss, token, ','); atk.self = std::stoi(token);
            std::getline(ss, token, ','); atk.atk = std::stoi(token);
            std::getline(ss, token, ','); atk.def = std::stoi(token);
            std::getline(ss, token, ','); atk.spatk = std::stoi(token);
            std::getline(ss, token, ','); atk.spdef = std::stoi(token);
            std::getline(ss, token, ','); atk.spd = std::stoi(token);

            db[atk.id] = atk;
        }
        return true;
    }

    const Attack &get(int id) const {
        static Attack fallback = {-1, "Unknown", "NORMAL", Category::STATUS, 0, 0, 0, 0, 0, 0, 0};
        auto it = db.find(id);
        return it != db.end() ? it->second : fallback;
    }

private:
    std::map<int, Attack> db;
};


class TypeMatrix {
public:
    bool load(const std::string &csvPath) {
        std::ifstream file(csvPath);
        if (!file.is_open()) return false;

        std::string header;
        std::getline(file, header);
        std::stringstream sh(header);
        std::string cell;
        std::getline(sh, cell, ',');
        while (std::getline(sh, cell, ',')) types.push_back(cell);

        std::string line;
        while (std::getline(file, line)) {
            std::stringstream ss(line);
            std::string rowType;
            std::getline(ss, rowType, ',');
            for (size_t i = 0; i < types.size(); ++i) {
                std::getline(ss, cell, ',');
                matrix[{rowType, types[i]}] = std::stof(cell);
            }
        }
        return true;
    }

    float getMultiplier(const std::string &defType, const std::string &atkType) const {
        auto it = matrix.find({defType, atkType});
        return it != matrix.end() ? it->second : 1.0f;
    }

private:
    std::vector<std::string> types;
    std::map<std::pair<std::string, std::string>, float> matrix;
};

void applyAttack(const Attack &atk, Pokemon &user, Pokemon &target, const TypeMatrix &types);
Pokemon makePokemon(int id, int level, const PokemonTemplate &base);
Pokemon makePokemonFromScratch();
bool isFainted(const Pokemon &p);
std::map<int, PokemonTemplate> loadPokemonTemplates(const std::string &csvPath);

#endif

