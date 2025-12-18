#include "../include/Evaluator.hh"

int Evaluator::evaluatePath(const std::vector<std::string> &path) {
	return static_cast<int>(path.size()); // naive example: cost = path length
}

int Evaluator::evaluate(const BattleState &state) {
	int score = 0;

	if (!isFainted(state.enemyPokemon)) score += state.enemyPokemon.hp;
	if (!isFainted(state.playerPokemon)) score -= state.playerPokemon.hp;

	return score;
}
