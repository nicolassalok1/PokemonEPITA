#include "../include/AI.hh"
#include "../include/TemplateLoader.hh"
#include <limits>

AI::AI(const AttackDatabase &adb, const TypeMatrix &tmx, int depth)
    : atkDB(adb), typeMatrix(tmx), maxDepth(depth) {}




int AI::alphabeta(BattleState state, int depth, int alpha, int beta, bool maximizingPlayer) {
    if (depth == 0 ||
        isFainted(state.playerPokemon) ||
        isFainted(state.enemyPokemon)) {
        return evaluator.evaluate(state);
    }

    if (maximizingPlayer) {
        int maxEval = std::numeric_limits<int>::min();
        const Pokemon &enemy = state.enemyPokemon;
        for (int atkId : enemy.attacks) {
            BattleState next = state;
            applyAttack(atkDB.get(atkId),
                        next.enemyPokemon,
                        next.playerPokemon,
                        typeMatrix);
            int evalValue = alphabeta(next, depth - 1, alpha, beta, false);
            maxEval = std::max(maxEval, evalValue);
            alpha = std::max(alpha, evalValue);
            if (beta <= alpha) break; // Coupure beta
        }
        return maxEval;
    } else {
        int minEval = std::numeric_limits<int>::max();
        const Pokemon &player = state.playerPokemon;
        for (int atkId : player.attacks) {
            BattleState next = state;
            applyAttack(atkDB.get(atkId),
                        next.playerPokemon,
                        next.enemyPokemon,
                        typeMatrix);
            int evalValue = alphabeta(next, depth - 1, alpha, beta, true);
            minEval = std::min(minEval, evalValue);
            beta = std::min(beta, evalValue);
            if (beta <= alpha) break; // Coupure alpha
        }
        return minEval;
    }
}

int AI::chooseAttack(const BattleState &state) {
    int bestAttack = -1;
    int bestScore = std::numeric_limits<int>::min();

    const Pokemon &enemy = state.enemyPokemon;
    for (int atkId : enemy.attacks) {
        BattleState nextState = state;
        applyAttack(atkDB.get(atkId),
                    nextState.enemyPokemon,
                    nextState.playerPokemon,
                    typeMatrix);

        int score = alphabeta(nextState, maxDepth - 1,
                              std::numeric_limits<int>::min(),
                              std::numeric_limits<int>::max(),
                              false);
        if (score > bestScore) {
            bestScore = score;
            bestAttack = atkId;
        }
    }
    return bestAttack;
}