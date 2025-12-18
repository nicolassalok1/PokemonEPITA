#include "../include/Map.hh"
#include "../include/PathFinder.hh"
#include "../include/Player.hh"
#include "../include/Move.hh"
#include "../include/CombatInterface.hh"
#include "../include/TemplateLoader.hh"
#include "../include/NetworkClient.hh"

#include <iostream>
#include <string>
#include <vector>
#include <algorithm>


// Conversion d’un déplacement (dx, dy) en direction texte
std::string directionFromDelta(const Position &from, const Position &to) {

    int dx = to.x - from.x;
    int dy = to.y - from.y;

    if (dx >= 1 && dy == 0) return "R";
    if (dx <= -1 && dy == 0) return "L";
    if (dx == 0 && dy >= 1) return "D";
    if (dx == 0 && dy <= -1) return "U";

    return "WAIT";
}

static std::map<std::string, std::vector<std::pair<int, int>>> getTeams (std::string teamFile){
    std::ifstream f(teamFile);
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



int main() {

    std::string ip = "127.0.0.1";
    int port = 8080;

    NetworkClient client(ip, port);

    std::string dataPath = "./given_files/data/";
    std::string attacksFile = dataPath + "attacks.csv";
    std::string pokemonsFile = dataPath + "pokemons.csv";
    std::string typesFile = dataPath + "type.csv";
    std::string teamFile = dataPath + "pokemons_per_player.csv";
    std::string mapFile = dataPath + "map.csv";

    AttackDatabase atkDB;
    if (!atkDB.load(attacksFile)) {
        std::cerr << "Erreur de chargement des attaques." << std::endl;
        return 1;
    }

    auto pokedex = loadPokemonsV(pokemonsFile);

    TypeMatrix typeMatrix;
    if (!typeMatrix.load(typesFile)) {
        std::cerr << "Erreur chargement type.csv" << std::endl;
        return 1;
    }

    auto teams = getTeams(teamFile);

    std::string playerLogin = "nicolas.pelletier";

    std::cerr << "[DEBUG] Taille équipe joueur: " << teams[playerLogin].size() << std::endl;

    for (const auto &p : teams[playerLogin]) {
        auto it = std::find_if(
            pokedex.begin(), pokedex.end(),
            [&p](const Pokemon& pt) {
                return pt.id == p.first;
            }
        );

        if (it != pokedex.end()) {
            std::cerr << "[DEBUG]  " << playerLogin
                      << " a Pokémon: " << it->name
                      << " (id=" << it->id
                      << ", lvl=" << p.second << ")" << std::endl;
        } else {
            std::cerr << "[WARN] ID " << p.first << " introuvable dans le pokedex." << std::endl;
        }
    }


    Map map(mapFile);

    int startX = map.getStartX();
    int startY = map.getStartY();

    PathFinder pathFinder(map);
    Player player(startX, startY);

    std::vector<Position> route;
    route.push_back(Position{player.getX(), player.getY()});
    std::cout << "Carte du labyrinthe :\n";
    map.print();
    auto pokemons = map.getAllPokemonPositions();

    for (const auto& target : pokemons) {

        std::cerr << "[INFO] Nouveau Pokémon ciblé en position ("
                  << target.first << ", " << target.second << ")" << std::endl;

        std::vector<Position> path =
            pathFinder.findPath(player.getX(), player.getY(), target.first, target.second);

        if (path.empty()) {
            std::cerr << "[WARN] Aucun chemin trouvé vers (" << target.first
                      << ", " << target.second << "). Passage au suivant." << std::endl;
            continue;
        }

        std::cerr << "[INFO] Chemin trouvé (" << path.size() << " étapes). Déplacement du joueur..." << std::endl;

        for (const Position& next : path) {
            Position current{ player.getX(), player.getY() };
            std::string dir = directionFromDelta(current, next);
            player.move(dir);
            route.push_back(Position{ player.getX(), player.getY() });
        }

        map.printWithPath(route);

        std::cerr << "[INFO] Position finale atteinte : ("
                  << player.getX() << "," << player.getY() << "). Déclenchement du combat..." << std::endl;  //TODO si un pokemon est sur la route alors ccombattre

        std::vector<Pokemon> mesPokemons;

        for (const auto& data : teams[playerLogin]) {
            int pokemonId    = data.first;
            int pokemonLevel = data.second;

            Pokemon monPokemon = makePokemon(pokemonId, pokemonLevel, pokedex);
            mesPokemons.push_back(monPokemon);
        }

        CombatInterface::resolveBattleIfNeeded(player, map, mesPokemons, pokedex, atkDB, typeMatrix, playerLogin);
        std::cerr << "[INFO] Combat terminé à la position ("
                  << player.getX() << "," << player.getY() << ")." << std::endl;
    }


    int goalX = -1, goalY = -1;

    for (int y = 0; y < map.getHeight(); ++y) {
        for (int x = 0; x < map.getWidth(); ++x) {
            if (map.getTile(x, y).type == TileType::END) {
                goalX = x;
                goalY = y;
            }
        }
    }

    std::vector<Position> path =
    pathFinder.findPath(player.getX(), player.getY(), goalX, goalY);

    for (const Position& next : path) {
        Position current{ player.getX(), player.getY() };
        std::string dir = directionFromDelta(current, next);
        player.move(dir);
        route.push_back(Position{ player.getX(), player.getY() });
    }

    std::cout << "Vous avez vaincu tous les Pokémons de la carte, voici le chemin parcouru :\n";
    map.printWithPath(route);


    return 0;
}