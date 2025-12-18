#include "../include/AI.hh"
#include "../include/BattleState.hh"
#include "../include/NetworkClient.hh"
#include "../include/Pokemon.hh"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <limits>
#include <map>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

static bool isVerbose() {
    const char* value = std::getenv("EPIC_VERBOSE");
    if (!value) return false;

    std::string s(value);
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return s == "1" || s == "true" || s == "yes" || s == "on";
}

static bool isDigits(const std::string& s) {
    return !s.empty() && std::all_of(s.begin(), s.end(), [](unsigned char c) { return std::isdigit(c) != 0; });
}

static std::map<std::string, std::vector<std::pair<int, int>>> getTeams(const std::string& teamFile) {
    std::ifstream f(teamFile);
    std::map<std::string, std::vector<std::pair<int, int>>> teams;

    std::string line;
    while (std::getline(f, line)) {
        if (line.empty()) continue;

        const size_t firstComma = line.find(',');
        if (firstComma == std::string::npos) continue;

        const std::string login = line.substr(0, firstComma);
        const std::string rest = line.substr(firstComma + 1);

        if (login == "login") continue; // header

        std::stringstream ss(rest);
        std::string entry;
        while (std::getline(ss, entry, ',')) {
            const size_t sep = entry.find(':');
            if (sep == std::string::npos) continue;

            const std::string idStr = entry.substr(0, sep);
            const std::string lvlStr = entry.substr(sep + 1);
            if (!isDigits(idStr) || !isDigits(lvlStr)) continue;

            try {
                const int id = std::stoi(idStr);
                const int lvl = std::stoi(lvlStr);
                teams[login].emplace_back(id, lvl);
            } catch (...) {
                if (isVerbose()) {
                    std::cerr << "[WARN] Entrée invalide ignorée: " << entry << "\n";
                }
            }
        }
    }

    return teams;
}

static std::string hpBar(int hp, int maxHp, int width = 12) {
    if (width <= 0) return {};
    if (maxHp <= 0) return std::string(static_cast<size_t>(width), '?');

    const int clamped = std::max(0, std::min(hp, maxHp));
    const int filled = (clamped * width) / maxHp;
    const int empty = width - filled;

    return std::string(static_cast<size_t>(filled), '=') + std::string(static_cast<size_t>(empty), '-');
}

static void printState(const Pokemon& player,
                       int playerMaxHp,
                       const Pokemon& enemy,
                       int enemyMaxHp) {
    std::cout << "État : " << player.name << " [" << hpBar(player.hp, playerMaxHp) << "] " << player.hp << "/"
              << playerMaxHp << "  |  " << enemy.name << " [" << hpBar(enemy.hp, enemyMaxHp) << "] " << enemy.hp << "/"
              << enemyMaxHp << "\n";
}

static int recommendedAttackId(const Pokemon& pokemon, const AttackDatabase& atkDB) {
    if (pokemon.attacks.empty()) return -1;

    int bestId = pokemon.attacks.front();
    int bestScore = std::numeric_limits<int>::min();

    for (int atkId : pokemon.attacks) {
        const Attack& atk = atkDB.get(atkId);
        int score = atk.power;

        if (atk.category == Category::PHYSICAL || atk.category == Category::SPECIAL) {
            score += 100000;
        }
        if (atk.id == -1) {
            score = std::numeric_limits<int>::min();
        }

        if (score > bestScore) {
            bestScore = score;
            bestId = atkId;
        }
    }

    return bestId;
}

static int promptPlayerAttackId(const Pokemon& player, const AttackDatabase& atkDB) {
    static bool autoMode = false;
    static int cachedAutoAttackId = -1;

    if (autoMode) return cachedAutoAttackId;

    while (true) {
        std::cout << "\nChoisissez une attaque :\n";
        for (size_t i = 0; i < player.attacks.size(); ++i) {
            const int atkId = player.attacks[i];
            const Attack& a = atkDB.get(atkId);
            std::cout << "  " << (i + 1) << ") " << a.name << " [" << a.type << "] (id " << a.id << ", puissance "
                      << a.power << ")\n";
        }

        std::cout << "Votre choix (id ou 1-" << player.attacks.size() << ") : " << std::flush;

        int input = -1;
        if (!(std::cin >> input)) {
            if (std::cin.eof()) {
                autoMode = true;
                cachedAutoAttackId = recommendedAttackId(player, atkDB);
                const Attack& a = atkDB.get(cachedAutoAttackId);
                std::cout << "\n⚠️  Entrée indisponible (stdin fermé) — mode auto : " << a.name << " (id " << a.id << ")\n";
                return cachedAutoAttackId;
            }
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::cout << "⚠️  Merci d'entrer un nombre.\n";
            continue;
        }

        int attackId = -1;
        if (std::find(player.attacks.begin(), player.attacks.end(), input) != player.attacks.end()) {
            attackId = input;
        } else if (input >= 1 && input <= static_cast<int>(player.attacks.size())) {
            attackId = player.attacks[static_cast<size_t>(input - 1)];
        }

        const Attack& a = atkDB.get(attackId);
        if (a.id == -1) {
            std::cout << "⚠️  Choix invalide.\n";
            continue;
        }

        return attackId;
    }
}

int main(int argc, char** argv) {
    if (argc != 3) {
        std::cerr << "Usage: ./epifight <ip> <port>\n";
        return 1;
    }

    const std::string ip = argv[1];
    const int port = std::stoi(argv[2]);

    const std::string dataPath = "./given_files/data/";
    const std::string attacksFile = dataPath + "attacks.csv";
    const std::string pokemonsFile = dataPath + "pokemons.csv";
    const std::string typesFile = dataPath + "type.csv";
    const std::string teamFile = dataPath + "pokemons_per_player.csv";

    AttackDatabase atkDB;
    if (!atkDB.load(attacksFile)) {
        std::cerr << "Erreur de chargement des attaques.\n";
        return 1;
    }

    const auto pokedex = loadPokemonTemplates(pokemonsFile);

    TypeMatrix typeMatrix;
    if (!typeMatrix.load(typesFile)) {
        std::cerr << "Erreur chargement type.csv\n";
        return 1;
    }

    const auto teams = getTeams(teamFile);

    const std::string playerLogin = "nicolas.pelletier";
    const std::string aiLogin = "sofiene.rmadi";

    std::cout << "=== EPIFIGHT ===\n";
    std::cout << "Serveur : " << ip << ":" << port << "\n";
    std::cout << "Vous : " << playerLogin << "\n";
    std::cout << "Adversaire : " << aiLogin << "\n";
    std::cout << "Logs : " << (isVerbose() ? "verbose (EPIC_VERBOSE=1)" : "normal") << "\n\n";

    const auto itPlayer = teams.find(playerLogin);
    const auto itEnemy = teams.find(aiLogin);
    const auto playerTeam = (itPlayer != teams.end()) ? itPlayer->second : std::vector<std::pair<int, int>>{};
    const auto enemyTeam = (itEnemy != teams.end()) ? itEnemy->second : std::vector<std::pair<int, int>>{};

    if (playerTeam.empty() || enemyTeam.empty()) {
        std::cerr << "Erreur: équipe du joueur ou de l'adversaire IA vide.\n";
        return 1;
    }

    std::cout << "Équipe joueur (" << playerTeam.size() << ") : ";
    for (size_t i = 0; i < playerTeam.size(); ++i) {
        const auto& p = playerTeam[i];
        const auto it = pokedex.find(p.first);
        const std::string name = (it != pokedex.end()) ? it->second.name : ("ID " + std::to_string(p.first));
        std::cout << name << " lvl " << p.second << ((i + 1 < playerTeam.size()) ? ", " : "\n");
    }

    std::cout << "Équipe IA (" << enemyTeam.size() << ") : ";
    for (size_t i = 0; i < enemyTeam.size(); ++i) {
        const auto& p = enemyTeam[i];
        const auto it = pokedex.find(p.first);
        const std::string name = (it != pokedex.end()) ? it->second.name : ("ID " + std::to_string(p.first));
        std::cout << name << " lvl " << p.second << ((i + 1 < enemyTeam.size()) ? ", " : "\n");
    }

    NetworkClient client(ip, port);
    client.sendLogin(playerLogin);

    BattleState state;
    for (const auto& p : playerTeam) {
        const auto it = pokedex.find(p.first);
        if (it != pokedex.end()) state.playerPokemons.push_back(makePokemon(p.first, p.second, it->second));
    }
    for (const auto& p : enemyTeam) {
        const auto it = pokedex.find(p.first);
        if (it != pokedex.end()) state.enemyPokemons.push_back(makePokemon(p.first, p.second, it->second));
    }

    if (state.playerPokemons.empty() || state.enemyPokemons.empty()) {
        std::cerr << "Erreur: une des équipes est vide.\n";
        return 1;
    }

    std::vector<int> playerMaxHp;
    playerMaxHp.reserve(state.playerPokemons.size());
    for (const auto& p : state.playerPokemons) playerMaxHp.push_back(p.hp);

    std::vector<int> enemyMaxHp;
    enemyMaxHp.reserve(state.enemyPokemons.size());
    for (const auto& p : state.enemyPokemons) enemyMaxHp.push_back(p.hp);

    AI ai(atkDB, typeMatrix);

    size_t playerIndex = 0;
    size_t enemyIndex = 0;

    std::cout << "\n⚔️  Combat lancé !\n";

    const int maxTurns = 500;
    int turns = 0;
    bool timedOut = false;

    while (playerIndex < state.playerPokemons.size() && enemyIndex < state.enemyPokemons.size()) {
        state.activePlayer = static_cast<int>(playerIndex);
        state.activeEnemy = static_cast<int>(enemyIndex);

        Pokemon& player = state.playerPokemons[playerIndex];
        Pokemon& enemy = state.enemyPokemons[enemyIndex];

        if (isFainted(player)) {
            std::cout << "💀 " << player.name << " est K.O. !\n";
            ++playerIndex;
            if (playerIndex < state.playerPokemons.size()) {
                std::cout << "➡️  Nouveau Pokémon : " << state.playerPokemons[playerIndex].name << "\n";
            }
            continue;
        }

        if (isFainted(enemy)) {
            std::cout << "💀 " << enemy.name << " est K.O. !\n";
            ++enemyIndex;
            if (enemyIndex < state.enemyPokemons.size()) {
                std::cout << "🤖 L'IA envoie : " << state.enemyPokemons[enemyIndex].name << "\n";
            }
            continue;
        }

        if (++turns > maxTurns) {
            timedOut = true;
            break;
        }

        const int enemyAttackId = ai.chooseAttack(state);
        const Attack& enemyAtk = atkDB.get(enemyAttackId);

        const int playerAttackId = promptPlayerAttackId(player, atkDB);
        const Attack& playerAtk = atkDB.get(playerAttackId);
        if (playerAtk.id == -1) {
            timedOut = true;
            break;
        }

        std::cout << "\n🧑 " << player.name << " utilise " << playerAtk.name << " (" << playerAtk.type << ")\n";
        applyAttack(playerAtk, player, enemy, typeMatrix);

        if (isFainted(enemy)) {
            printState(player, playerMaxHp[playerIndex], enemy, enemyMaxHp[enemyIndex]);
            continue;
        }

        std::cout << "🤖 " << enemy.name << " utilise " << enemyAtk.name << " (" << enemyAtk.type << ")\n";
        applyAttack(enemyAtk, enemy, player, typeMatrix);

        printState(player, playerMaxHp[playerIndex], enemy, enemyMaxHp[enemyIndex]);
    }

    if (timedOut) {
        auto aliveCount = [](const std::vector<Pokemon>& team) -> size_t {
            size_t count = 0;
            for (const auto& p : team) {
                if (!isFainted(p)) ++count;
            }
            return count;
        };
        auto hpSum = [](const std::vector<Pokemon>& team) -> long long {
            long long sum = 0;
            for (const auto& p : team) {
                sum += std::max(0, p.hp);
            }
            return sum;
        };

        const size_t playerAlive = aliveCount(state.playerPokemons);
        const size_t enemyAlive = aliveCount(state.enemyPokemons);
        const long long playerTotalHp = hpSum(state.playerPokemons);
        const long long enemyTotalHp = hpSum(state.enemyPokemons);

        std::cout << "\n⏱️  Limite de tours atteinte (" << maxTurns << "). Décision aux points.\n";
        std::cout << "Points : vous=" << playerAlive << " Pokémon, " << playerTotalHp << " PV | IA=" << enemyAlive
                  << " Pokémon, " << enemyTotalHp << " PV\n";

        if (playerAlive != enemyAlive) {
            std::cout << ((playerAlive > enemyAlive) ? "\n🏆 Victoire !\n" : "\n💀 Défaite.\n");
        } else if (playerTotalHp != enemyTotalHp) {
            std::cout << ((playerTotalHp > enemyTotalHp) ? "\n🏆 Victoire !\n" : "\n💀 Défaite.\n");
        } else {
            std::cout << "\n🤝 Match nul.\n";
        }
        return 0;
    }

    if (playerIndex >= state.playerPokemons.size()) {
        std::cout << "\n💀 Tous vos Pokémon sont K.O. ! Défaite.\n";
    } else {
        std::cout << "\n🏆 Tous les Pokémon ennemis sont K.O. ! Victoire !\n";
    }

    return 0;
}
