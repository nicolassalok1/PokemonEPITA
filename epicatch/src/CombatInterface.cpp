#include "../include/CombatInterface.hh"

#include "../include/AI.hh"
#include "../include/BattleState.hh"
#include "../include/TemplateLoader.hh"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <iostream>
#include <limits>
#include <sstream>
#include <string>
#include <vector>

namespace {
bool isVerbose() {
	const char* value = std::getenv("EPIC_VERBOSE");
	if (!value) return false;

	std::string s(value);
	std::transform(s.begin(), s.end(), s.begin(),
	               [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
	return s == "1" || s == "true" || s == "yes" || s == "on";
}

int recommendedAttackId(const Pokemon& pokemon, const AttackDatabase& atkDB) {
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

std::string hpBar(int hp, int maxHp, int width = 12) {
	if (width <= 0) return {};
	if (maxHp <= 0) return std::string(static_cast<size_t>(width), '?');

	const int clamped = std::max(0, std::min(hp, maxHp));
	const int filled = (clamped * width) / maxHp;
	const int empty = width - filled;

	return std::string(static_cast<size_t>(filled), '=') + std::string(static_cast<size_t>(empty), '-');
}

void printState(const Pokemon& player, int playerMaxHp, const Pokemon& enemy, int enemyMaxHp) {
	std::cout << "État : " << player.name << " [" << hpBar(player.hp, playerMaxHp) << "] " << player.hp << "/"
	          << playerMaxHp << "  |  " << enemy.name << " [" << hpBar(enemy.hp, enemyMaxHp) << "] " << enemy.hp << "/"
	          << enemyMaxHp << "\n";
}

int promptPlayerAttackId(const Pokemon& monPokemon, const AttackDatabase& atkDB) {
	static bool autoMode = false;
	static int cachedAutoAttackId = -1;

	if (autoMode) return cachedAutoAttackId;

	while (true) {
		std::cout << "\nChoisissez une attaque :\n";
		for (size_t i = 0; i < monPokemon.attacks.size(); ++i) {
			const int atkId = monPokemon.attacks[i];
			const Attack& a = atkDB.get(atkId);
			std::cout << "  " << (i + 1) << ") " << a.name << " [" << a.type << "] (id " << a.id << ", puissance "
			          << a.power << ")\n";
		}

		std::cout << "Votre choix (id ou 1-" << monPokemon.attacks.size() << ") : " << std::flush;

		int input = -1;
		if (!(std::cin >> input)) {
			if (std::cin.eof()) {
				autoMode = true;
				cachedAutoAttackId = recommendedAttackId(monPokemon, atkDB);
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
		if (std::find(monPokemon.attacks.begin(), monPokemon.attacks.end(), input) != monPokemon.attacks.end()) {
			attackId = input;
		} else if (input >= 1 && input <= static_cast<int>(monPokemon.attacks.size())) {
			attackId = monPokemon.attacks[static_cast<size_t>(input - 1)];
		}

		const Attack& a = atkDB.get(attackId);
		if (a.id == -1) {
			std::cout << "⚠️  Choix invalide.\n";
			continue;
		}

		return attackId;
	}
}

enum class BattleOutcome { Victory, Defeat, Timeout };

BattleOutcome runBattle(Pokemon& monPokemon, Pokemon& pokemonAdverse, AttackDatabase& atkDB, TypeMatrix& typeMatrix) {
	const int maxTurns = 200;
	const int noProgressLimit = 30;

	const int playerMaxHp = monPokemon.hp;
	const int enemyMaxHp = pokemonAdverse.hp;

	BattleState state;
	state.activePlayer = 0;
	state.activeEnemy = 0;

	AI ai(atkDB, typeMatrix);

	std::cout << "\n⚔️  " << monPokemon.name << " affronte " << pokemonAdverse.name << " !\n";
	printState(monPokemon, playerMaxHp, pokemonAdverse, enemyMaxHp);

	int noProgressTurns = 0;
	for (int turn = 1; turn <= maxTurns && monPokemon.hp > 0 && pokemonAdverse.hp > 0; ++turn) {
		const int beforePlayerHp = monPokemon.hp;
		const int beforeEnemyHp = pokemonAdverse.hp;

		state.playerPokemon = monPokemon;
		state.enemyPokemon = pokemonAdverse;

		const int enemyAttackId = ai.chooseAttack(state);
		const Attack& enemyAtk = atkDB.get(enemyAttackId);

		applyAttack(enemyAtk, pokemonAdverse, monPokemon, typeMatrix);
		std::cout << "🤖 " << pokemonAdverse.name << " utilise " << enemyAtk.name << " (" << enemyAtk.type << ")\n";
		printState(monPokemon, playerMaxHp, pokemonAdverse, enemyMaxHp);

		if (monPokemon.hp <= 0) return BattleOutcome::Defeat;

		const int playerAttackId = promptPlayerAttackId(monPokemon, atkDB);
		const Attack& playerAtk = atkDB.get(playerAttackId);
		if (playerAtk.id == -1) {
			std::cout << "\n⚠️  Aucune attaque valide. Fin du combat.\n";
			return BattleOutcome::Timeout;
		}

		applyAttack(playerAtk, monPokemon, pokemonAdverse, typeMatrix);
		std::cout << "🧑 " << monPokemon.name << " utilise " << playerAtk.name << " (" << playerAtk.type << ")\n";

		if (pokemonAdverse.hp <= 0) {
			printState(monPokemon, playerMaxHp, pokemonAdverse, enemyMaxHp);
			return BattleOutcome::Victory;
		}

		printState(monPokemon, playerMaxHp, pokemonAdverse, enemyMaxHp);

		if (monPokemon.hp == beforePlayerHp && pokemonAdverse.hp == beforeEnemyHp) {
			++noProgressTurns;
		} else {
			noProgressTurns = 0;
		}
		if (noProgressTurns >= noProgressLimit) {
			std::cout << "\n⏱️  Combat interrompu : aucun changement de PV depuis " << noProgressLimit << " tours.\n";
			return BattleOutcome::Timeout;
		}
	}

	if (monPokemon.hp > 0 && pokemonAdverse.hp > 0) {
		std::cout << "\n⏱️  Combat interrompu : limite de " << maxTurns << " tours atteinte.\n";
		return BattleOutcome::Timeout;
	}

	return (pokemonAdverse.hp <= 0) ? BattleOutcome::Victory : BattleOutcome::Defeat;
}

void recordCaptureAndLevelUp(const std::string& playerLogin, int capturedPokemonId) {
	const std::string inputPath = "./given_files/data/pokemons_per_player.csv";
	const std::string tempPath = "./given_files/data/pokemons_per_player.tmp";

	std::ifstream infile(inputPath);
	if (!infile) throw std::runtime_error("Impossible d'ouvrir le fichier original.");

	std::ofstream tempfile(tempPath);
	if (!tempfile) throw std::runtime_error("Impossible de créer le fichier temporaire.");

	std::string line;
	bool updated = false;

	while (std::getline(infile, line)) {
		if (line.empty()) continue;

		const size_t firstComma = line.find(',');
		if (firstComma == std::string::npos) {
			tempfile << line << "\n";
			continue;
		}

		const std::string login = line.substr(0, firstComma);
		const std::string rest = line.substr(firstComma + 1);

		if (login == playerLogin) {
			tempfile << login;

			std::stringstream ss(rest);
			std::string entry;
			while (std::getline(ss, entry, ',')) {
				const size_t sep = entry.find(':');
				if (sep == std::string::npos) continue;

				const int id = std::stoi(entry.substr(0, sep));
				int lvl = std::stoi(entry.substr(sep + 1));
				++lvl;
				tempfile << "," << id << ":" << lvl;
			}

			tempfile << "," << capturedPokemonId << ":1\n";
			updated = true;
		} else {
			tempfile << line << "\n";
		}
	}

	if (!updated) {
		tempfile << playerLogin << "," << capturedPokemonId << ":1\n";
	}

	infile.close();
	tempfile.close();

	std::remove(inputPath.c_str());
	std::rename(tempPath.c_str(), inputPath.c_str());
}
} // namespace

CombatInterface::CombatInterface() { std::srand(static_cast<unsigned int>(std::time(nullptr))); }

CombatInterface::~CombatInterface() = default;

void CombatInterface::resolveBattleIfNeeded(Player& player,
                                            Map& map,
                                            std::vector<Pokemon>& mesPokemons,
                                            std::vector<Pokemon>& pokedex,
                                            AttackDatabase& atkDB,
                                            TypeMatrix& typeMatrix,
                                            std::string& playerLogin) {
	const Position pos{player.getX(), player.getY()};
	if (isVerbose()) {
		std::cout << "[DEBUG] Position du joueur : (" << pos.x << ", " << pos.y << ")\n";
	}

	Pokemon pokemonAdverse;
	try {
		pokemonAdverse = makePokemonFromScratch(pokedex);
	} catch (const std::exception& e) {
		std::cerr << "[ERROR] Erreur dans makePokemonFromScratch: " << e.what() << "\n";
		return;
	}

	std::cout << "\n👾 Un " << pokemonAdverse.name << " sauvage apparaît ! (HP " << pokemonAdverse.hp << ")\n";

	bool win = false;
	for (Pokemon& monPokemon : mesPokemons) {
		if (monPokemon.hp <= 0) continue;

		std::cout << "\n➡️  Vous envoyez " << monPokemon.name << " (HP " << monPokemon.hp << ")\n";
		const BattleOutcome outcome = runBattle(monPokemon, pokemonAdverse, atkDB, typeMatrix);

		if (outcome == BattleOutcome::Victory) {
			win = true;
			std::cout << "\n🎉 Victoire contre " << pokemonAdverse.name << " !\n";
			try {
				recordCaptureAndLevelUp(playerLogin, pokemonAdverse.id);
				std::cout << "✅ Capture enregistrée (+1 niveau sur votre équipe)\n";
			} catch (const std::exception& e) {
				std::cerr << "[ERROR] Erreur mise à jour CSV équipe : " << e.what() << "\n";
			}
			break;
		}

		if (outcome == BattleOutcome::Timeout) {
			std::cout << "\n🤝 Combat interrompu. Vous prenez la fuite.\n";
			return;
		}

		std::cout << "💥 " << monPokemon.name << " est K.O.\n";
	}

	if (!win) {
		std::cout << "\n❌ Défaite contre " << pokemonAdverse.name << ". Retour au départ.\n";
		player.resetPosition(map);
		return;
	}

	map.setTileType(pos.x, pos.y, TileType::GRASS);
	std::cout << "✨ Pokémon vaincu. Case nettoyée.\n";
}
