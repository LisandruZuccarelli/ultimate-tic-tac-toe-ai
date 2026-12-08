#ifndef CELL_HPP
#define CELL_HPP

/**
 * @file   Cell.hpp
 * @brief  Enumerations partagees pour la representation du plateau.
 *
 * Choix de conception : la perspective est RELATIVE a notre IA.
 *  - Cell::ME  designe systematiquement notre joueur.
 *  - Cell::OPP designe systematiquement l'adversaire.
 * Cela rend les heuristiques (gain, blocage, evaluation...) symetriques
 * et evite toute branche conditionnelle "suis-je croix ou rond ?" dans
 * le coeur algorithmique. La traduction croix/rond <-> ME/OPP est
 * confinee dans le GameRunner.
 */

// Identite d'une case du plateau 9x9.
enum class Cell : unsigned char {
    EMPTY = 0,
    ME    = 1,  // Notre IA.
    OPP   = 2   // L'adversaire pilote par le moteur IGame.
};

// Statut d'une mini-grille 3x3 ou de la grande grille 3x3 de mini-grilles.
enum class GridStatus : unsigned char {
    ONGOING = 0,  // Au moins une case vide ET pas encore d'alignement.
    WON_ME  = 1,  // Notre IA a aligne 3.
    WON_OPP = 2,  // L'adversaire a aligne 3.
    DRAW    = 3   // Aucune case vide et aucun alignement.
};

// Renvoie l'adversaire d'une cellule ME/OPP. Comportement non defini
// pour Cell::EMPTY (volontaire : appel illegal dans notre logique).
inline Cell opponent(Cell c) {
    return (c == Cell::ME) ? Cell::OPP : Cell::ME;
}

#endif // CELL_HPP
