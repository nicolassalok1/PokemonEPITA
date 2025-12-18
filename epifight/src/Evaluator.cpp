#include "../include/Evaluator.hh"

int BattleEvaluator::evaluate(const BattleState &state) {
	int score = 0;

	for (const auto &p : state.enemyPokemons) {
		if (!isFainted(p)) score += p.hp;
	}

	for (const auto &p : state.playerPokemons) {
		if (!isFainted(p)) score -= p.hp;
	}

	return score;
}
