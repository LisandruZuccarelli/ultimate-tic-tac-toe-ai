#ifndef BOARD_HPP
#define BOARD_HPP

#include <array>
#include <cstdint>
#include <vector>
#include "GameMove.hpp"
#include "Cell.hpp"

/**
 * @file   Board.hpp
 * @brief  Representation complete d'une partie d'Ultimate Tic-Tac-Toe.
 *
 * Composants :
 *   - cells_        : 9x9 cases, indexees par (row, col) globaux.
 *   - localStatus_  : statut de chacune des 9 mini-grilles
 *                     (ONGOING / WON_ME / WON_OPP / DRAW).
 *   - forcedGrid_   : index 0..8 de la mini-grille obligatoire pour
 *                     le PROCHAIN coup, ou -1 si "coup libre".
 *
 * La classe est concue pour etre rapide a copier (membres POD/array)
 * afin de servir naturellement aux simulations Minimax/MCTS des
 * etapes ulterieures, sans necessiter d'undo explicite.
 *
 * Indexation :
 *   gridIndex(gr, gc) = 3*gr + gc        (gr = row/3, gc = col/3)
 *   localCell(lr, lc) = 3*lr + lc        (lr = row%3, lc = col%3)
 */
class Board {
public:
    Board();

    // ---------- Mutation ----------

    /// Applique un coup pour 'player'. Met a jour la mini-grille concernee
    /// puis recalcule la contrainte forcedGrid_ pour le prochain coup.
    void applyMove(const GameMove& move, Cell player);

    // ---------- Lecture ----------

    Cell        getCell(int row, int col)        const;
    GridStatus  getLocalStatus(int gridIdx)      const;
    GridStatus  getGlobalStatus()                const;
    bool        isFinished()                     const;

    /// -1 si coup libre, sinon 0..8.
    int getForcedGrid() const;

    /// Hash Zobrist de la position courante (pieces + grille forcee).
    uint64_t getHash() const;

    // ---------- Generation de coups ----------

    /// Liste tous les coups legaux conformes a la contrainte de
    /// deplacement et a la regle "coup libre" (si forcedGrid_ pointe
    /// vers une mini-grille terminee, on peut jouer ailleurs).
    std::vector<GameMove> getLegalMoves() const;

    // ---------- Tests sans mutation ----------

    /// Vrai si jouer 'move' pour 'player' completerait immediatement
    /// un alignement de 3 dans la mini-grille concernee. Utilise par
    /// EasyAI pour les heuristiques "gagner" et "bloquer".
    bool isLocalWinningMove(const GameMove& move, Cell player) const;

    /// Vrai si 'player' dispose d'au moins une case vide dans la
    /// mini-grille gridIdx telle que jouer cette case completerait
    /// un alignement de 3. Utilise par MediumAI pour evaluer le
    /// danger de la mini-grille forcee envoyee a l'adversaire.
    bool canWinInGrid(int gridIdx, Cell player) const;

    /// Compte les alignements de la mini-grille gridIdx qui contiennent
    /// exactement 2 cases 'player' et 1 case vide. Sert aux heuristiques
    /// de creation / cassage de menace.
    int countOpenTwos(int gridIdx, Cell player) const;

    /// Si 'player' gagnait la mini-grille gridIdx (statut WON_<player>),
    /// completerait-il par la-meme un alignement macro de 3 ?
    /// Permet de detecter les coups gagnants / perdants de partie.
    bool wouldCompleteMacroAlign(int gridIdx, Cell player) const;

    /// Compte les alignements macro "ouverts" pour 'player' :
    /// 2 mini-grilles deja WON_<player> + 1 mini-grille ONGOING.
    /// Sert a valoriser les coups qui creent / cassent un alignement macro.
    int countMacroOpenTwos(Cell player) const;

    // ---------- Helpers statiques ----------

    static int gridIndexOf(const GameMove& m); // 3*(row/3) + (col/3)
    static int cellIndexOf(const GameMove& m); // 3*(row%3) + (col%3)

private:
    std::array<std::array<Cell, 9>, 9> cells_;
    std::array<GridStatus, 9>          localStatus_;
    int                                forcedGrid_; // -1 ou 0..8
    uint64_t                           hash_;

    /// Recalcule localStatus_[gridIdx] apres un coup dans cette mini-grille.
    void recomputeLocalStatus(int gridIdx);

    /// Verifie un alignement de 3 pour 'player' dans la mini-grille gridIdx.
    bool checkLocalWin(int gridIdx, Cell player) const;

    /// Verifie un alignement de 3 mini-grilles de meme statut 's' au niveau macro.
    bool checkGlobalAlign(GridStatus s) const;
};

#endif // BOARD_HPP
