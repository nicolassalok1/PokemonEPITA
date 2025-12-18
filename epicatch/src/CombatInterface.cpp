#include "../include/CombatInterface.hh"
#include "../include/TemplateLoader.hh"
#include "../include/BattleState.hh"
#include "../include/NetworkClient.hh"
#include "../include/AI.hh"

#include <algorithm>
#include <fstream>
#include <iostream>
#include <cstdlib>
#include <ctime>

CombatInterface::CombatInterface() {
    std::srand(static_cast<unsigned int>(std::time(nullptr)));
}

CombatInterface::~CombatInterface() = default;

void updatePlayerTeam(const std::string& playerLogin, int newId) {
    std::ifstream infile("./given_files/data/pokemons_per_player.csv");
    std::ofstream tempfile("./given_files/data/pokemons_per_player.tmp");

    std::string line;
    while (std::getline(infile, line)) {
        if (line.empty()) continue;

        size_t first_comma = line.find(',');
        if (first_comma == std::string::npos) continue;

        std::string login = line.substr(0, first_comma);
        std::string rest = line.substr(first_comma + 1);

        std::vector<std::string> entries;
        std::stringstream ss(rest);
        std::string token;
        while (std::getline(ss, token, ',')) {
            entries.push_back(token);
        }

        if (login == playerLogin) {
            tempfile << login;

            for (std::string& e : entries) {
                size_t sep = e.find(':');
                int id = std::stoi(e.substr(0, sep));
                int lvl = std::stoi(e.substr(sep + 1)) + 1;
                tempfile << "," << id << ":" << lvl;
            }

            // Ajouter le nouveau Pokémon capturé
            tempfile << "," << newId << ":1\n";
        } else {
            tempfile << line << "\n";
        }
    }

    infile.close();
    tempfile.close();

    std::remove("./given_files/data/pokemons_per_player.csv");
    std::rename("./given_files/data/pokemons_per_player.tmp",
                "./given_files/data/pokemons_per_player.csv");
}

bool COMBAAAAAAAT(Pokemon& monPokemon, Pokemon& pokemonAdverse, AttackDatabase& atkDB, TypeMatrix& typeMatrix) {

    BattleState state;

    state.enemyPokemon = pokemonAdverse;
    state.playerPokemon = monPokemon;
    state.activePlayer = 0;
    state.activeEnemy = 0;

    AI ai(atkDB, typeMatrix);

    while (monPokemon.hp > 0 && pokemonAdverse.hp > 0) {
        int enemyAttackId = ai.chooseAttack(state);
        const Attack &enemyAtk = atkDB.get(enemyAttackId);

        applyAttack(enemyAtk, pokemonAdverse, monPokemon, typeMatrix);
        std::cout << "[IA] Utilise: " << enemyAtk.name << " (" << enemyAtk.type << ")" << std::endl;

        std::cout << std::endl << "[État] " << monPokemon.name << " HP=" << monPokemon.hp
          << " | " << pokemonAdverse.name << " HP=" << pokemonAdverse.hp << std::endl << std::endl;

        if (monPokemon.hp <= 0) {
          return false;
        }

        std::cout << "[CHOIX] Attaques disponibles pour " << monPokemon.name << ":\n";
        for (int atkId : monPokemon.attacks) {
            const Attack &a = atkDB.get(atkId);
            std::cout << "- ID " << a.id << ": " << a.name << " (" << a.type << ")" << std::endl;
        }

        int playerAttackId;

        std::cout << "[CHOIX] Entrez l'ID de l'attaque à utiliser: ";
        std::cin >> playerAttackId;

        const Attack &playerAtk = atkDB.get(playerAttackId);

        applyAttack(playerAtk, monPokemon, pokemonAdverse, typeMatrix);

        if (pokemonAdverse.hp <= 0) {
            return true;
        }

        std::cout << std::endl << "[État] " << monPokemon.name << " HP=" << monPokemon.hp
                  << " | " << pokemonAdverse.name << " HP=" << pokemonAdverse.hp << std::endl << std::endl;
    }
    return true;
}

void CombatInterface::resolveBattleIfNeeded(Player& player,
                                            Map& map,
                                            std::vector<Pokemon>& mesPokemons,
                                            std::vector<Pokemon>& pokedex,
                                            AttackDatabase& atkDB,
                                            TypeMatrix& typeMatrix,
                                            std::string& playerLogin) {

    Position pos{ player.getX(), player.getY() };
    std::cout << "[DEBUG] Position du joueur : (" << pos.x << ", " << pos.y << ")" << std::endl;

    bool win = false;
    Pokemon pokemonAdverse;
    try {
        pokemonAdverse = makePokemonFromScratch(pokedex);
        std::cout << "[DEBUG] Nom du Pokemon ennemi = " << pokemonAdverse.name << ", HP = " << pokemonAdverse.hp << std::endl;
    } catch (const std::exception& e) {
        std::cerr << "[ERROR] Erreur dans makePokemonFromScratch: " << e.what() << std::endl;
        return;
    }

    for (Pokemon& monPokemon : mesPokemons) {

        std::string monPokemonName = monPokemon.name;
        std::string type = monPokemon.type;

        std::cout << "[DEBUG] Nom de mon Pokemon = " << monPokemon.name << ", HP = " << monPokemon.hp << std::endl << std::endl;

        // Combat
        win = COMBAAAAAAAT(monPokemon, pokemonAdverse, atkDB, typeMatrix);

        if (win) {
            std::cout << "[COMBAT] Victoire contre " << pokemonAdverse.name << " !" << std::endl;

            const std::string playerLogin = "nicolas.pelletier";
            const std::string inputPath = "./given_files/data/pokemons_per_player.csv";
            const std::string tempPath = "./given_files/data/pokemons_per_player.tmp";

            try {
                std::ifstream infile(inputPath);
                if (!infile) throw std::runtime_error("Impossible d'ouvrir le fichier original.");

                std::ofstream tempfile(tempPath);
                if (!tempfile) throw std::runtime_error("Impossible de créer le fichier temporaire.");

                std::string line;
                bool updated = false;

                while (std::getline(infile, line)) {
                    if (line.empty()) continue;

                    size_t first_comma = line.find(',');
                    if (first_comma == std::string::npos) {
                        tempfile << line << "\n"; // ligne invalide, la conserver telle quelle
                        continue;
                    }

                    std::string login = line.substr(0, first_comma);
                    std::string rest = line.substr(first_comma + 1);

                    if (login == playerLogin) {
                        tempfile << login;

                        std::stringstream ss(rest);
                        std::string entry;
                        while (std::getline(ss, entry, ',')) {
                            size_t sep = entry.find(':');
                            if (sep == std::string::npos) continue;
                            int id = std::stoi(entry.substr(0, sep));
                            int lvl = std::stoi(entry.substr(sep + 1));
                            ++lvl;  // montée de niveau
                            tempfile << "," << id << ":" << lvl;
                        }

                        // ajout du nouveau Pokémon capturé (niveau 1)
                        tempfile << "," << pokemonAdverse.id << ":1\n";
                        updated = true;
                    } else {
                        tempfile << line << "\n";
                    }
                }

                // Si le joueur n'existe pas encore, l'ajouter
                if (!updated) {
                    tempfile << playerLogin << "," << pokemonAdverse.id << ":1\n";
                }

                infile.close();
                tempfile.close();

                std::remove(inputPath.c_str());
                std::rename(tempPath.c_str(), inputPath.c_str());

                std::cout << "[DEBUG] Equipe mise à jour et capture enregistrée.\n";
            } catch (const std::exception& e) {
                std::cerr << "[ERROR] Erreur mise à jour CSV équipe : " << e.what() << "\n";
            }
            break;
        }
    }

    if (!win) {
        std::cout << "[COMBAT] Défaite contre " << pokemonAdverse.name << ". Retour au départ." << std::endl;
        player.resetPosition(map);
        return;
    }

    map.setTileType(pos.x, pos.y, TileType::GRASS);
    std::cout << "[COMBAT] Pokemon vaincu. Case nettoyée." << std::endl;
}

