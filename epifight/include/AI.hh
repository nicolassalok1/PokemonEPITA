#ifndef AI_HH
#define AI_HH

#include "BattleState.hh"
#include "Evaluator.hh"

class AI {
public:
	AI(const AttackDatabase &adb, const TypeMatrix &tmx, int depth = 3);
	int chooseAttack(const BattleState &state);
	int alphabeta(BattleState state, int depth, int alpha, int beta, bool maximizingPlayer);

private:
	const AttackDatabase &atkDB;
	const TypeMatrix &typeMatrix;
	BattleEvaluator evaluator;
	int maxDepth;
};


#endif