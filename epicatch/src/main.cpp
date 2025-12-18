#include "../include/CombatInterface.hh"
#include "../include/Map.hh"
#include "../include/Move.hh"
#include "../include/NetworkClient.hh"
#include "../include/PathFinder.hh"
#include "../include/Player.hh"
#include "../include/TemplateLoader.hh"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

// Conversion d'un déplacement (dx, dy) en direction texte
static std::string directionFromDelta(const Position& from, const Position& to) {
    const int dx = to.x - from.x;
    const int dy = to.y - from.y;

    if (dx >= 1 && dy == 0) return "R";
    if (dx <= -1 && dy == 0) return "L";
    if (dx == 0 && dy >= 1) return "D";
    if (dx == 0 && dy <= -1) return "U";

    return "WAIT";
}

static bool envIsTruthy(const char* name) {
    const char* value = std::getenv(name);
    if (!value) return false;

    std::string s(value);
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return s == "1" || s == "true" || s == "yes" || s == "on";
}

static bool isVerbose() { return envIsTruthy("EPIC_VERBOSE"); }

static bool showStepMaps() { return envIsTruthy("EPIC_STEP_MAPS"); }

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
                    std::cerr << "[WARN] Entrée invalide ignorée: " << entry << '\n';
                }
            }
        }
    }

    return teams;
}

int main() {
    const std::string ip = "127.0.0.1";
    const int port = 8080;

    NetworkClient client(ip, port);
    (void)client;

    const std::string dataPath = "./given_files/data/";
    const std::string attacksFile = dataPath + "attacks.csv";
    const std::string pokemonsFile = dataPath + "pokemons.csv";
    const std::string typesFile = dataPath + "type.csv";
    const std::string teamFile = dataPath + "pokemons_per_player.csv";
    const std::string mapFile = dataPath + "map.csv";

    AttackDatabase atkDB;
    if (!atkDB.load(attacksFile)) {
        std::cerr << "Erreur de chargement des attaques.\n";
        return 1;
    }

    auto pokedex = loadPokemonsV(pokemonsFile);

    TypeMatrix typeMatrix;
    if (!typeMatrix.load(typesFile)) {
        std::cerr << "Erreur chargement type.csv\n";
        return 1;
    }

    const auto teams = getTeams(teamFile);
    const std::string playerLogin = "nicolas.pelletier";

    std::cout << "=== EPICATCH ===\n";
    std::cout << "Joueur : " << playerLogin << '\n';
    std::cout << "Logs : " << (isVerbose() ? "verbose (EPIC_VERBOSE=1)" : "normal") << "\n\n";

    std::vector<std::pair<int, int>> team;
    const auto itTeam = teams.find(playerLogin);
    if (itTeam != teams.end()) {
        team = itTeam->second;
    }

    std::cout << "Équipe (" << team.size() << " Pokémon) :\n";
    for (const auto& p : team) {
        auto it = std::find_if(pokedex.begin(), pokedex.end(),
                               [&p](const Pokemon& pt) { return pt.id == p.first; });

        if (it != pokedex.end()) {
            std::cout << "  - " << std::left << std::setw(14) << it->name << " lvl " << std::setw(2) << p.second
                      << " (id " << it->id << ")\n";
        } else {
            std::cout << "  - [ID " << p.first << "] introuvable dans le pokedex (lvl " << p.second << ")\n";
        }
    }

    Map map(mapFile);

    const int startX = map.getStartX();
    const int startY = map.getStartY();

    PathFinder pathFinder(map);
    Player player(startX, startY);

    std::vector<Position> route;
    route.push_back(Position{player.getX(), player.getY()});

    std::cout << "\n🗺️  Carte du labyrinthe :\n";
    map.print(true);

    const auto pokemons = map.getAllPokemonPositions();
    std::cout << "\n🎯 Objectif : capturer " << pokemons.size() << " Pokémon.\n";

    size_t targetIndex = 0;
    for (const auto& target : pokemons) {
        ++targetIndex;

        std::cout << "\n🎯 Cible " << targetIndex << "/" << pokemons.size() << " : (" << target.first << ", "
                  << target.second << ")\n";

        std::vector<Position> path =
            pathFinder.findPath(player.getX(), player.getY(), target.first, target.second);

        if (path.empty()) {
            std::cout << "⚠️  Aucun chemin trouvé. Passage au suivant.\n";
            continue;
        }

        std::cout << "🧭 Chemin trouvé : " << path.size() << " étape(s).\n";

        for (const Position& next : path) {
            const Position current{player.getX(), player.getY()};
            const std::string dir = directionFromDelta(current, next);
            player.move(dir);
            route.push_back(Position{player.getX(), player.getY()});
        }

        if (showStepMaps()) {
            map.printWithPath(route, false);
        }

        std::cout << "📍 Position atteinte : (" << player.getX() << "," << player.getY() << "). ⚔️  Combat !\n";

        std::vector<Pokemon> mesPokemons;
        mesPokemons.reserve(team.size());

        for (const auto& data : team) {
            const int pokemonId = data.first;
            const int pokemonLevel = data.second;
            mesPokemons.push_back(makePokemon(pokemonId, pokemonLevel, pokedex));
        }

        std::string loginForBattle = playerLogin;
        CombatInterface::resolveBattleIfNeeded(player, map, mesPokemons, pokedex, atkDB, typeMatrix, loginForBattle);
        std::cout << "✅ Combat terminé à la position (" << player.getX() << "," << player.getY() << ").\n";
    }

    int goalX = -1;
    int goalY = -1;
    for (int y = 0; y < map.getHeight(); ++y) {
        for (int x = 0; x < map.getWidth(); ++x) {
            if (map.getTile(x, y).type == TileType::END) {
                goalX = x;
                goalY = y;
            }
        }
    }

    if (goalX != -1 && goalY != -1) {
        std::vector<Position> path = pathFinder.findPath(player.getX(), player.getY(), goalX, goalY);
        for (const Position& next : path) {
            const Position current{player.getX(), player.getY()};
            const std::string dir = directionFromDelta(current, next);
            player.move(dir);
            route.push_back(Position{player.getX(), player.getY()});
        }
    }

    std::cout << "\n🏁 Tous les Pokémon de la carte ont été vaincus.\n";
    std::cout << "Chemin parcouru :\n";
    map.printWithPath(route, true);

    return 0;
}
