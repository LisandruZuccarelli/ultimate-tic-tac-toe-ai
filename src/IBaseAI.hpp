#ifndef IBASE_AI_HPP
#define IBASE_AI_HPP

#include "GameMove.hpp"
#include "Board.hpp"

/**
 * @file   IBaseAI.hpp
 * @brief  Interface commune a toutes nos IA (Easy, Medium, Hard).
 *
 * Le choix d'une interface abstraite repond directement a la
 * contrainte de "haute modularite" du cahier des charges : le
 * GameRunner manipule un IBaseAI* sans connaitre la strategie reelle,
 * ce qui permet de remplacer l'IA Easy par une IA Minimax aux
 * etapes suivantes sans modifier une ligne du runner.
 */
class IBaseAI {
public:
    virtual ~IBaseAI() = default;

    /// Choisit un coup pour Cell::ME a partir de l'etat courant.
    /// Le coup retourne DOIT etre legal (i.e. present dans
    /// board.getLegalMoves()).
    virtual GameMove chooseMove(const Board& board) = 0;
};

#endif // IBASE_AI_HPP
