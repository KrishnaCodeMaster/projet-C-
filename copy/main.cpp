#include "CoreGame.h"
#include <iostream>
#include <sstream> 
#include <string>
#include <limits> 
#include <stdexcept>
#include <cctype> 
#include <algorithm> 
#include <vector>
#include <utility> 

#ifdef _WIN32
#include <windows.h> 
#endif

using namespace std;

// --- UTILS ET ENTRÉES UTILISATEUR ---

void clearInputBuffer() {
    cin.clear();
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
}

/**
 * Convertit une position de type 'A15' en coordonnées (col, row).
 */
pair<int, int> parsePosition(const string& pos) {
    if (pos.empty()) {
        throw runtime_error("La position ne peut pas être vide.");
    }

    char colChar = toupper(pos[0]);
    int col = colChar - 'A';
    int row;

    if (col < 0 || col >= BOARD_SIZE) { 
        stringstream ss;
        ss << "Format de colonne invalide (doit être A-" << (char)('A' + BOARD_SIZE - 1) << ").";
        throw runtime_error(ss.str());
    }

    try {
        row = stoi(pos.substr(1));
    } catch (...) {
        throw runtime_error("Format de ligne invalide (doit être un nombre).");
    }

    if (row < 0 || row >= BOARD_SIZE) {
        stringstream ss;
        ss << "La ligne doit être comprise entre 0 et " << BOARD_SIZE - 1 << ".";
        throw runtime_error(ss.str());
    }

    return {col, row};
}


// --- GESTION DES TOURS DE JEU ---

void playerTurn(Game& game) {
    Player& player = game.getCurrentPlayer();
    
    // Si le joueur a déjà placé ses 9 tuiles, il passe son tour
    if (player.getTilesPlaced() >= MAX_TILES_PER_PLAYER) {
        cout << player.getColor() << player.getName() << RESET << " a déjà placé ses 9 tuiles. Tour sauté." << endl;
        game.nextTurn();
        return;
    }

    cout << "\n=================================================================" << endl;
    cout << "▶️  TOUR DE " << player.getColor() << player.getName() << RESET 
         << " | Tuiles placées: " << player.getTilesPlaced() 
         << "/" << MAX_TILES_PER_PLAYER << endl;
    cout << "=================================================================" << endl;
    
    game.displayBoard();
    game.displayNextTiles();
    
    // La tuile par défaut est la première de la liste nextTiles
    Tile tileToPlace = game.drawNextTile(); 
    bool placed = false;
    bool skipped = false;
    
    while (!placed && !skipped) {
        char action;
        int choice;

        cout << "\nTuile en cours : " << tileToPlace.getName() 
             << " | Action: (P)lacer, (R)otate, (F)lip, (C)oupon, (S)kip : ";
        if (!(cin >> action)) {
            clearInputBuffer();
            continue;
        }
        
        action = toupper(action);

        if (action == 'P') {
            string posStr;
            cout << "Position de placement (ex: A05 pour le coin supérieur gauche de la tuile): ";
            cin >> posStr;
            
            try {
                pair<int, int> coords = parsePosition(posStr);
                int col = coords.first;
                int row = coords.second;

                if (game.tryPlaceTile(tileToPlace, col, row)) {
                    cout << "✅ Tuile placée avec succès!" << endl;
                    placed = true;
                } else {
                    cout << "❌ Placement invalide. Veuillez réessayer." << endl;
                }
            } catch (const exception& e) {
                cout << "❌ Erreur de saisie: " << e.what() << endl;
                clearInputBuffer();
            }
        } else if (action == 'R') {
            // NOTE: L'implémentation de la rotation ne met pas à jour le shapeGrid
            tileToPlace = game.rotateTile(tileToPlace);
            cout << "Tuile pivotée. Nouveau placement à considérer. Est ce lu?" << endl;
            cout << "Est ce lu?" << endl;
            for (const auto& line : tileToPlace.getShapeGrid()) {
                cout << " " << line << endl;
            }
        } else if (action == 'F') {
            // NOTE: L'implémentation du flip ne met pas à jour le shapeGrid
            tileToPlace = game.flipTile(tileToPlace);
            cout << "Tuile retournée. Nouveau placement à considérer." << endl;
            for (const auto& line : tileToPlace.getShapeGrid()) {
                cout << " " << line << endl;
            }
        } else if (action == 'C') {
            if (player.getCoupons() > 0) {
                cout << "Choisissez la tuile à échanger (1-5) : ";
                if (cin >> choice && choice >= 1 && choice <= 5) {
                    if (choice == 1) {
                        cout << "Le choix 1 est la tuile par défaut. Utilisez 'P' pour placer." << endl;
                    } else {
                        // Mise à jour de la tuile à placer et gestion de la pioche
                        Tile selected = game.selectTileWithCoupon(choice - 1); 
                        player.removeCoupon();
                        tileToPlace = selected;
                        cout << "✅ Coupon utilisé. Nouvelle tuile: " << tileToPlace.getName() << endl;
                        for (const auto& line : tileToPlace.getShapeGrid()) {
                            cout << " " << line << endl;
                        }
                    }
                } else {
                    cout << "Choix invalide ou tuile hors de portée (1-5)." << endl;
                    clearInputBuffer();
                }
            } else {
                cout << "❌ Vous n'avez pas de coupon d'échange de tuile." << endl;
            }
        } else if (action == 'S') {
            cout << "Tour ignoré. Tuile défaussée." << endl;
            // Retirer la tuile par défaut et passer au joueur suivant
            game.drawNextTile(); 
            skipped = true;
        } else {
            cout << "Action non reconnue." << endl;
            clearInputBuffer();
        }
    }
    
    // Si la tuile n'a pas été placée, le tour est passé.
    if (!placed) {
        game.nextTurn();
    }
}


void finalPhaseTurn(Game& game) {
    Player& player = game.getCurrentPlayer();
    
    if (player.getCoupons() == 0) {
        cout << player.getColor() << player.getName() << RESET << " n'a plus de coupon pour la phase finale. Tour ignoré." << endl;
        game.nextTurn();
        return;
    }

    cout << "\n--- PHASE FINALE (1x1) - " << player.getColor() << player.getName() << RESET << " | Coupons: " << player.getCoupons() << endl;
    game.displayBoard();
    
    char action;
    cout << "Action: (P)lacer tuile 1x1 (coût 1 coupon), (S)kip : ";
    if (!(cin >> action)) {
        clearInputBuffer();
        game.nextTurn();
        return;
    }
    
    action = toupper(action);
    
    if (action == 'P') {
        string posStr;
        cout << "Position de placement (ex: A05) : ";
        cin >> posStr;
        
        try {
            pair<int, int> coords = parsePosition(posStr);
            game.placeFinalOneByOneTile(coords.first, coords.second);
        } catch (const exception& e) {
            cout << "❌ Erreur de saisie: " << e.what() << endl;
            clearInputBuffer();
        }
    } else if (action == 'S') {
        cout << "Tour de phase finale ignoré." << endl;
    } else {
        cout << "Action non reconnue. Tour ignoré." << endl;
        clearInputBuffer();
    }

    game.nextTurn();
}


// --- FONCTION PRINCIPALE (POINT D'ENTRÉE) ---

int main() {
    
    #ifdef _WIN32
        SetConsoleOutputCP(65001); 
    #endif
    
    cout << BOLD << "🎮 --- LAYING GRASS C++ --- 🎮" << RESET << endl;
    
    int numPlayers; 
    while (true) {
        cout << "Entrez le nombre de joueurs (2-4) : "; 
        if (!(cin >> numPlayers)) {
            cout << "❌ Entrée invalide. Veuillez entrer un nombre.\n";
            clearInputBuffer();
            continue;
        }
        if (numPlayers >= 2 && numPlayers <= 4) {
            break;
        } else {
            cout << "❌ Le nombre de joueurs doit être compris entre 2 et 4.\n";
        }
    }
    
    try {
        Game game(numPlayers);
        game.initializeGameSetup();

        int maxRounds = MAX_TILES_PER_PLAYER * numPlayers; 
        int roundsPlayed = 0;
        
        // --- PHASE PRINCIPALE (Tuiles complexes) ---
        // La condition maxRounds est une sécurité, la condition game.isGameOver() est vérifiée dans playerTurn
        while (roundsPlayed < maxRounds) { 
            playerTurn(game);
            roundsPlayed++;
        }
        
        // --- PHASE FINALE (Tuiles 1x1) ---
        game.startFinalPhase();
        int passCount = 0;
        
        // La phase finale se termine lorsque tous les joueurs n'ont plus de coupon ou ont passé leur tour
        while (passCount < numPlayers) {
            finalPhaseTurn(game);
            
            // Logique de 'pass' : si le joueur actuel a 0 coupon, on compte un pass.
            // Si le joueur suivant a des coupons, le compteur est réinitialisé.
            if (game.getCurrentPlayer().getCoupons() == 0) {
                passCount++;
            } else {
                passCount = 0; // Un joueur actif réinitialise la condition d'arrêt
            }
        }
        
        // --- CALCUL DU GAGNANT ---
        game.calculateWinner();
        
    } catch (const exception& e) {
        cerr << "\nERREUR CRITIQUE: " << e.what() << endl;
        return 1;
    }
    
    return 0;
}