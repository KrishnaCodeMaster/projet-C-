#ifndef SQUARE_FINDER_H
#define SQUARE_FINDER_H

#include <vector>

// Assurez-vous d'utiliser un namespace, et non une classe.
namespace SquareFinder {
    
    /**
     * Calcule la taille N du plus grand carré N x N de tuiles contiguës pour un joueur donné.
     * Utilise l'algorithme de programmation dynamique (Maximal Square).
     * @param board Le plateau de jeu (const std::vector<std::vector<char>>).
     * @param playerSymbol Le symbole du joueur ('A', 'B', etc.).
     * @return La taille (N) du plus grand carré N x N trouvé.
     */
    // Assurez-vous d'utiliser std::vector<std::vector<char>> dans la signature.
    int calculateLargestSquareSize(const std::vector<std::vector<char> >& board, char playerSymbol);
}

#endif // SQUARE_FINDER_H