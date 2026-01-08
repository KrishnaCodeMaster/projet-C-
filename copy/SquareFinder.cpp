#include "SquareFinder.h"
#include <vector>
#include <algorithm>
#include <cmath> 
#include <iostream>

namespace SquareFinder {

    /**
     * Calcule la taille N du plus grand carré N x N de tuiles contiguës pour un joueur donné.
     * Utilise l'algorithme de programmation dynamique (Maximal Square).
     */
    int calculateLargestSquareSize(const std::vector<std::vector<char> >& board, char playerSymbol) {
        if (board.empty() || board[0].empty()) return 0;

        int n = board.size(); // Nombre de lignes
        int m = board[0].size(); // Nombre de colonnes
        int maxSize = 0;

        // dp[i][j] = taille du plus grand carré dont le coin inférieur droit est (i,j)
        std::vector<std::vector<int>> dp(n, std::vector<int>(m, 0));

        for (int i = 0; i < n; ++i) {
            for (int j = 0; j < m; ++j) {
                if (board[i][j] == playerSymbol) {
                    if (i == 0 || j == 0) {
                        // Un carré de 1x1 sur le bord
                        dp[i][j] = 1; 
                    } else {
                        // Cœur de la DP : 1 + minimum des trois voisins
                        dp[i][j] = 1 + std::min({dp[i - 1][j - 1], dp[i - 1][j], dp[i][j - 1]});
                    }
                    // Mettre à jour la taille maximale trouvée
                    maxSize = std::max(maxSize, dp[i][j]);
                } else {
                    dp[i][j] = 0;
                }
            }
        }
        return maxSize; // Retourne N
    }
}