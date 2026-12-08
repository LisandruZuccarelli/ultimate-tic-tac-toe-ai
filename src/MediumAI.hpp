#ifndef MEDIUM_AI_HPP
#define MEDIUM_AI_HPP

#include <random>
#include "IBaseAI.hpp"

/**
 * @file   MediumAI.hpp
 * @brief  IA tactique 1-ply pour les niveaux MEDIUM_1 / MEDIUM_2.
 *
 * v2 : tout est integre dans un score unique (pas de cascade rigide).
 * Cela permet d'arbitrer entre "gagner une mini-grille" et "ne pas
 * offrir un coup catastrophique a l'adversaire".
 *
 * Score additif, composantes :
 *   D+ : gain de partie immediat                          -> +100000
 *   D- : OPP peut gagner la partie au tour suivant        -> -100000
 *   B1 : gain d'une mini-grille                           ->     +30
 *   B2 : blocage d'un gain de mini-grille                 ->     +25
 *   B3 : gain qui cree un alignement macro de 2 pour ME   ->     +15
 *   B4 : blocage qui casse un alignement macro de 2 OPP   ->     +20
 *   P1 : envoie OPP vers une mini-grille terminee         ->     -30
 *   P2 : envoie OPP vers une mini-grille ou il peut gagner->     -25
 *   B5 : envoie OPP vers une mini-grille ou ME peut gagner->      +5
 *   B6 : centre local (case 4)                            ->      +5
 *   B7 : coin local (cases 0, 2, 6, 8)                    ->      +2
 *   B8 : cree un alignement "2 + 1 vide" en mini-grille   ->      +3
 *   B9 : casse un alignement "2 + 1 vide" de OPP          ->      +2
 *   M  : valeur macro de la mini-grille jouee             ->      x1
 *
 * Strategie 1-ply : pas de simulation profonde. Si MEDIUM n'est pas
 * battu malgre tout, l'Etape 3 (Minimax + Alpha-Beta) s'imposera.
 */
class MediumAI : public IBaseAI {
public:
    explicit MediumAI(unsigned int seed = std::random_device{}());

    GameMove chooseMove(const Board& board) override;

private:
    std::mt19937 rng_;

    /// Score heuristique total d'un coup pour ME.
    int scoreMove(const Board& board, const GameMove& move) const;

    /// Vrai si dans l'etat 'sim' (apres notre coup), OPP dispose d'un
    /// coup qui gagnerait immediatement la grande grille. On regarde
    /// la mini-grille forcee (ou toutes les mini-grilles ONGOING en cas
    /// de coup libre).
    bool oppCanWinGameNext(const Board& sim) const;

    /// Valeur macro d'une mini-grille (nombre d'alignements macro auxquels
    /// elle appartient : centre=4, coins=3, bords=2).
    static int macroValue(int gridIdx);
};

#endif // MEDIUM_AI_HPP
