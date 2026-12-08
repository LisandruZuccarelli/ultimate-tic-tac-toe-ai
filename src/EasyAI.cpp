#include "EasyAI.hpp"

// ============================================================
// Constructeur : initialisation du Mersenne Twister avec seed
// ============================================================
EasyAI::EasyAI(unsigned int seed)
    : rng_(seed)
{}

// ============================================================
// Heuristique : trouver un coup gagnant immediat pour 'player'
// ============================================================
bool EasyAI::findImmediateWin(const Board& board,
                              const std::vector<GameMove>& moves,
                              Cell player,
                              GameMove& out) const
{
    for (const auto& m : moves) {
        if (board.isLocalWinningMove(m, player)) {
            out = m;
            return true;
        }
    }
    return false;
}

// ============================================================
// Decision principale : 3 etages dans l'ordre de priorite
// ============================================================
GameMove EasyAI::chooseMove(const Board& board) {
    const std::vector<GameMove> moves = board.getLegalMoves();

    // Garde-fou : ne devrait jamais arriver tant que la partie n'est
    // pas terminee, mais on protege contre une eventuelle desync.
    if (moves.empty()) {
        return GameMove{0, 0};
    }

    GameMove choice{0, 0};

    // 1) Si on peut gagner une mini-grille tout de suite, on le fait.
    if (findImmediateWin(board, moves, Cell::ME, choice)) {
        return choice;
    }

    // 2) Sinon, on regarde si l'adversaire pourrait gagner une mini-grille
    //    en jouant a l'une des cases qui nous sont actuellement legales.
    //    Note : cette heuristique reste myope : elle ne tient compte ni
    //    de la grille forcee imposee a l'adversaire au coup d'apres, ni
    //    du fait qu'il pourrait obtenir un coup libre. C'est volontaire
    //    pour le niveau EASY ; corrige a l'Etape 2.
    if (findImmediateWin(board, moves, Cell::OPP, choice)) {
        return choice;
    }

    // 3) Choix uniformement aleatoire parmi les coups legaux.
    std::uniform_int_distribution<std::size_t> dist(0, moves.size() - 1);
    return moves[dist(rng_)];
}
