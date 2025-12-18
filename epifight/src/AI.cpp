#include "../include/AI.hh"
#include "../include/Pokemon.hh"
#include <limits>

AI::AI(const AttackDatabase &adb, const TypeMatrix &tmx, int depth)
    : atkDB(adb), typeMatrix(tmx), maxDepth(depth) {}




int AI::alphabeta(BattleState state, int depth, int alpha, int beta, bool maximizingPlayer) {
    if (depth == 0 ||
        isFainted(state.playerPokemons[state.activePlayer]) ||
        isFainted(state.enemyPokemons[state.activeEnemy])) {
        return evaluator.evaluate(state);
    }

    if (maximizingPlayer) {
        int maxEval = std::numeric_limits<int>::min();
        const Pokemon &enemy = state.enemyPokemons[state.activeEnemy];
        for (int atkId : enemy.attacks) {
            BattleState next = state;
            applyAttack(atkDB.get(atkId),
                        next.enemyPokemons[next.activeEnemy],
                        next.playerPokemons[next.activePlayer],
                        typeMatrix);
            int evalValue = alphabeta(next, depth - 1, alpha, beta, false);
            maxEval = std::max(maxEval, evalValue);
            alpha = std::max(alpha, evalValue);
            if (beta <= alpha) break; // Coupure beta
        }
        return maxEval;
    } else {
        int minEval = std::numeric_limits<int>::max();
        const Pokemon &player = state.playerPokemons[state.activePlayer];
        for (int atkId : player.attacks) {
            BattleState next = state;
            applyAttack(atkDB.get(atkId),
                        next.playerPokemons[next.activePlayer],
                        next.enemyPokemons[next.activeEnemy],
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

    const Pokemon &enemy = state.enemyPokemons[state.activeEnemy];
    for (int atkId : enemy.attacks) {
        BattleState nextState = state;
        applyAttack(atkDB.get(atkId),
                    nextState.enemyPokemons[nextState.activeEnemy],
                    nextState.playerPokemons[nextState.activePlayer],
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