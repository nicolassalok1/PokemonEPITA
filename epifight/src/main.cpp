#include "../include/AI.hh"
#include "../include/NetworkClient.hh"
#include "../include/BattleState.hh"
#include "../include/Evaluator.hh"
#include "../include/Pokemon.hh"

#include <iostream>
#include <vector>
#include <string>
#include <fstream>
#include <sstream>
#include <map>
#include <random>
#include <ctime>
#include <algorithm>

static std::map<std::string, std::vector<std::pair<int, int>>> getTeams (){
      std::ifstream f("./given_files/data/type.csv");
    std::map<std::string, std::vector<std::pair<int, int>>> teams;
    std::string line;
    while (std::getline(f, line)) {
        if (line.empty()) continue;
        size_t first_comma = line.find(',');
        if (first_comma == std::string::npos) continue;

        std::string login = line.substr(0, first_comma);
        std::string rest = line.substr(first_comma + 1);

        std::stringstream ss(rest);
        std::string entry;
        while (std::getline(ss, entry, ',')) {
            size_t sep = entry.find(':');
            if (sep == std::string::npos) continue;
            try {
                int id = std::stoi(entry.substr(0, sep));
                int lvl = std::stoi(entry.substr(sep + 1));
                teams[login].emplace_back(id, lvl);
            } catch (...) {
                std::cerr << "[WARN] Entrée invalide ignorée: " << entry << std::endl;
            }
        }
    }
    return teams;
}

int main(int argc, char **argv) {
    if (argc != 3) {
        std::cerr << "Usage: ./epifight <ip> <port>" << std::endl;
        return 1;
    }

    std::string ip = argv[1];
    int port = std::stoi(argv[2]);

    std::string dataPath = "./given_files/data/";
    std::string attacksFile = dataPath + "attacks.csv";
    std::string pokemonsFile = dataPath + "pokemons.csv";
    std::string typesFile = dataPath + "type.csv";
    std::string teamFile = dataPath + "pokemons_per_player.csv";

    AttackDatabase atkDB;
    if (!atkDB.load(attacksFile)) {
        std::cerr << "Erreur de chargement des attaques." << std::endl;
        return 1;
    }
    auto pokedex = loadPokemonTemplates(pokemonsFile);

    TypeMatrix typeMatrix;
    if (!typeMatrix.load(typesFile)) {
        std::cerr << "Erreur chargement type.csv" << std::endl;
        return 1;
    }

	auto teams = getTeams();

    std::string playerLogin = "nicolas.pelletier";
    std::string aiLogin = "sofiene.rmadi";

    std::cerr << "[DEBUG] Taille équipe joueur: " << teams[playerLogin].size() << std::endl;
    std::cerr << "[DEBUG] Taille équipe IA: " << teams[aiLogin].size() << std::endl;

    for (const auto &p : teams[playerLogin]) {
        if (pokedex.count(p.first)) {
            const auto &pt = pokedex[p.first];
            std::cerr << "[DEBUG] IA " << playerLogin << " a Pokémon: " << pt.name << " (id=" << pt.id
                      << ", lvl=" << p.second << ")" << std::endl;
        } else {
            std::cerr << "[WARN] ID " << p.first << " introuvable dans le pokedex." << std::endl;
        }
    }

    for (const auto &p : teams[aiLogin]) {
        if (pokedex.count(p.first)) {
            const auto &pt = pokedex[p.first];
            std::cerr << "[DEBUG] IA " << aiLogin << " a Pokémon: " << pt.name << " (id=" << pt.id
                      << ", lvl=" << p.second << ")" << std::endl;
        } else {
            std::cerr << "[WARN] ID " << p.first << " introuvable dans le pokedex." << std::endl;
        }
    }


    if (teams[playerLogin].empty() || teams[aiLogin].empty()) {
        std::cerr << "Erreur: équipe du joueur ou de l'adversaire IA vide." << std::endl;
        return 1;
    }

    NetworkClient client(ip, port);
    client.sendLogin(playerLogin);

    std::cout << "[INFO] Combat entre joueur: " << playerLogin << " (vous) et IA: " << aiLogin << std::endl;

    BattleState state;
    for (const auto &p : teams[playerLogin]) {
        if (pokedex.count(p.first))
            state.playerPokemons.push_back(makePokemon(p.first, p.second, pokedex[p.first]));
    }
    for (const auto &p : teams[aiLogin]) {
        if (pokedex.count(p.first))
            state.enemyPokemons.push_back(makePokemon(p.first, p.second, pokedex[p.first]));
    }

    if (state.playerPokemons.empty() || state.enemyPokemons.empty()) {
        std::cerr << "Erreur: une des équipes est vide." << std::endl;
        return 1;
    }

    state.activePlayer = 0;
    state.activeEnemy = 0;
    AI ai(atkDB, typeMatrix);

	size_t playerIndex = 0;
	size_t enemyIndex = 0;

	while (playerIndex < state.playerPokemons.size() && enemyIndex < state.enemyPokemons.size()) {
	    Pokemon &player = state.playerPokemons[playerIndex];
	    Pokemon &enemy = state.enemyPokemons[enemyIndex];

	    if (isFainted(player)) {
	        std::cout << "💀 " << player.name << " est K.O. !\n";
	        playerIndex++;
	        if (playerIndex < state.playerPokemons.size())
	            std::cout << "⚔️ Nouveau Pokémon envoyé : " << state.playerPokemons[playerIndex].name << "\n";
	        continue;
    	}

	    if (isFainted(enemy)) {
	        std::cout << "💀 " << enemy.name << " est K.O. !\n";
	        enemyIndex++;
	        if (enemyIndex < state.enemyPokemons.size())
	            std::cout << "⚔️ L'IA envoie : " << state.enemyPokemons[enemyIndex].name << "\n";
	        continue;
	    }

	    int enemyAttackId = ai.chooseAttack(state);
	    const Attack &enemyAtk = atkDB.get(enemyAttackId);
	    std::cout << "[IA] Utilise: " << enemyAtk.name << " (" << enemyAtk.type << ")" << std::endl;

	    std::cout << "[CHOIX] Attaques disponibles pour " << player.name << ":\n";
	    for (int atkId : player.attacks) {
	        const Attack &a = atkDB.get(atkId);
	        std::cout << "- ID " << a.id << ": " << a.name << " (" << a.type << ")" << std::endl;
	    }

	    int playerAttackId;
	    std::cout << "[CHOIX] Entrez l'ID de l'attaque à utiliser: ";
	    std::cin >> playerAttackId;
	    const Attack &playerAtk = atkDB.get(playerAttackId);

	    applyAttack(playerAtk, player, enemy, typeMatrix);
	    applyAttack(enemyAtk, enemy, player, typeMatrix);

	    std::cout << "[État] " << player.name << " HP=" << player.hp
	              << " | " << enemy.name << " HP=" << enemy.hp << std::endl;
	}

	// Résultat final
	if (playerIndex >= state.playerPokemons.size()){
	    std::cout << "💀 Tous vos Pokémon sont K.O. ! Défaite.\n";
	}
	else{
	    std::cout << "🏆 Tous les Pokémon ennemis sont K.O. ! Victoire !\n";
	}
	    return 0;
}