#ifndef EASY_AI_HPP
#define EASY_AI_HPP

#include <random>
#include "IBaseAI.hpp"

/**
 * @file   EasyAI.hpp
 * @brief  IA naive ciblant les niveaux EASY_1 / EASY_2.
 *
 * Strategie un coup en avant, dans l'ordre :
 *   1. S'il existe un coup legal qui gagne IMMEDIATEMENT une
 *      mini-grille pour ME, le jouer.
 *   2. Sinon, s'il existe un coup legal qui empeche OPP de gagner
 *      IMMEDIATEMENT une mini-grille au tour suivant, le jouer.
 *   3. Sinon, choisir un coup legal aleatoirement (uniforme).
 *
 * Volontairement aucune consideration macro (alignement de
 * mini-grilles, "coup libre" offert a l'adversaire, valeur des
 * cases) : ces aspects feront l'objet de l'Etape 2.
 *
 * Le seed est injectable pour repondre au mode DEBUG du cahier
 * des charges (parties reproductibles).
 */
class EasyAI : public IBaseAI {
public:
    /// Seed par defaut = std::random_device : aleatoire reel.
    /// En mode DEBUG, passer une valeur fixe pour reproduire les parties.
    explicit EasyAI(unsigned int seed = std::random_device{}());

    GameMove chooseMove(const Board& board) override;

private:
    std::mt19937 rng_;

    /// Cherche dans 'moves' un coup qui ferait gagner immediatement
    /// 'player' dans sa mini-grille. Renvoie true et remplit 'out' si trouve.
    bool findImmediateWin(const Board& board,
                          const std::vector<GameMove>& moves,
                          Cell player,
                          GameMove& out) const;
};

#endif // EASY_AI_HPP
