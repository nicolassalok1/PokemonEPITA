#ifndef EVALUATOR_HH
#define EVALUATOR_HH

#include "Map.hh"
#include "Battlestate.hh"
#include <vector>
#include <string>


class Evaluator {
public:
	int evaluatePath(const std::vector<std::string> &path);
	int evaluate(const BattleState &state);
};

#endif