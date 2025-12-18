#ifndef BATTLE_EVALUATOR_HH
#define BATTLE_EVALUATOR_HH

#include "BattleState.hh"

class BattleEvaluator {
public:
	int evaluate(const BattleState &state);
};

#endif