#ifndef HARD_AI_HPP
#define HARD_AI_HPP

#include <chrono>
#include <vector>
#include <utility>
#include "IBaseAI.hpp"

/**
 * @file   HardAI.hpp
 * @brief  Minimax + Alpha-Beta + Iterative Deepening.
 *
 * Algorithme :
 *   1. On explore l'arbre jusqu'a une profondeur d fixee.
 *   2. On maximise notre score, on minimise celui de l'adversaire.
 *   3. Alpha-Beta elaguer les branches inutiles.
 *   4. Iterative Deepening : on repete pour d=1,2,3,...
 *      jusqu'a expiration du budget temps, en gardant le meilleur
 *      coup de la derniere iteration complete.
 */
class HardAI : public IBaseAI {
public:
    explicit HardAI(unsigned int seed      = 0,
                    int budgetFirstMs      = 1000,
                    int budgetMs           = 200);

    GameMove chooseMove(const Board& board) override;

private:
    using Clock      = std::chrono::steady_clock;
    using TimePt     = Clock::time_point;
    using ScoredMove = std::pair<int, GameMove>;

    int budgetFirstMs_;
    int budgetMs_;

    // Iterative deepening : renvoie le meilleur coup dans le budget
    GameMove findBestMove(const Board& board, TimePt deadline);

    // Retourne le score minimax de 'board' a la profondeur 'depth'
    int alphaBeta(Board& board, int depth, int alpha, int beta,
                  bool maximizing, TimePt deadline, bool& timeUp);

    // Evaluation statique de la position (positif = avantage ME)
    // oppToMove = true si c'est OPP qui va jouer depuis cette position
    int evaluate(const Board& board, bool oppToMove) const;

    // Vrai si OPP a un coup qui gagne la grande grille depuis cette position
    bool oppCanWinGameNext(const Board& board) const;

    // Score pour ordonner les coups avant la recherche (gain > blocage > positif)
    int orderingScore(const Board& board, const GameMove& move, Cell player) const;

    static bool timeExceeded(TimePt deadline);
};

#endif // HARD_AI_HPP
