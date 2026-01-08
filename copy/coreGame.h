#ifndef CORE_GAME_H
#define CORE_GAME_H

#include <vector>
#include <string>
#include <utility> 
#include <algorithm>
#include <stdexcept>
#include <cmath> 
#include <map>
#include <iostream>
#include <tuple>
#include "SquareFinder.h" // Assurez-vous que SquareFinder.h est bien dans le même répertoire

// --- CONSTANTES GLOBALES ET TAILLE DU PLATEAU ---
const int BOARD_SIZE = 20; // 20x20 pour 2-4 joueurs
const int MAX_TILES_PER_PLAYER = 9; // Nombre de tuiles complexes par joueur
const int BONUS_E_POINTS = 3; // Points pour chaque tuile 'E' capturée
const int BONUS_S_POINTS = 5; // Points pour chaque tuile 'S' capturée

// --- CODES COULEUR ANSI (pour le CLI) ---
const std::string RESET = "\033[0m";
const std::string BOLD = "\033[1m";
const std::string FG_A = "\033[32m";   // Vert pour Joueur A
const std::string FG_B = "\033[34m";   // Bleu pour Joueur B
const std::string FG_C = "\033[31m";   // Rouge pour Joueur C
const std::string FG_D = "\033[36m";   // Cyan pour Joueur D
const std::string FG_E = "\033[96m";   // Light Cyan pour E (Exchange)
const std::string FG_S = "\033[33m";   // Jaune pour S (Stone)
const std::string FG_R = "\033[35m";   // Magenta pour R (Robbery)
const std::string FG_GREY = "\033[90m"; // Gris pour Pierre (#)

// Constantes pour les symboles sur le plateau
const char EMPTY_SPACE = '.';
const char STONE_CHAR = '#';
const char BONUS_EXCHANGE = 'E';
const char BONUS_STONE = 'S';
const char BONUS_ROBBERY = 'R';


// Déclaration de la fonction utilitaire parsePosition (défini dans main.cpp)
std::pair<int, int> parsePosition(const std::string& pos);


// --- Structures de Jeu ---

struct Point {
    int col;
    int row;
};

class Tile {
private:
    std::string name; // chaque tuile a un nom unique
    std::vector<Point> points; // Coordonnées relatives de la tuile
    int minX, minY, maxX, maxY; 
    std::vector<std::string> shapeGrid; // Motif visuel de la tuile 

public:
    Tile(); // Constructeur par défaut (utile pour les conteneurs)
    // Signature du constructeur mise à jour pour inclure la grille visuelle
    Tile(std::string n, std::vector<Point> p, const std::vector<std::string>& grid); 

    const std::string& getName() const { return name; } // ce sont des guetteurs
    const std::vector<Point>& getPoints() const { return points; }
    const std::vector<std::string>& getShapeGrid() const { return shapeGrid; } 
    int size() const { return points.size(); }
    
    // Déclarations pour l'implémentation dans CoreGame.cpp
    void calculateBounds();
    void setPoints(const std::vector<Point>& newPoints);
    
    int getMinX() const { return minX; }
};

class Player {
private:
    std::string name;
    char symbol;
    std::string color;
    int tileExchangeCoupons;
    std::vector<Point> territory;
    int tilesPlaced;
    std::vector<Tile> AllTileOfPlayer;
    std::vector<Point> choixJoueurPourPoserTuile;
    
    int capturedE;
    int capturedS;
    
public:
    Player(const std::string& n, char s, const std::string& c);

    // Getters
    const std::string& getName() const { return name; }
    char getSymbol() const { return symbol; }
    const std::string& getColor() const { return color; }
    int getCoupons() const { return tileExchangeCoupons; }
    int getTilesPlaced() const { return tilesPlaced; }
    int getTotalTileCount() const { return territory.size(); }
    const std::vector<Tile>& getAllTileOfPlayer() const { return AllTileOfPlayer; }
    const std::vector<Point>& getChoixJoueurPourPoserTuile() const { return choixJoueurPourPoserTuile; }
    
    // CORRECTION : Définition unique et inline
    const std::vector<Point>& getTerritory() const { return territory; }

    int getCapturedE() const { return capturedE; } // le 'const' sert à ne pas modifier par erreur
    int getCapturedS() const { return capturedS; }

    // Mutateurs
    void addCoupon() { tileExchangeCoupons++; }
    bool removeCoupon() { if (tileExchangeCoupons > 0) { tileExchangeCoupons--; return true; } return false; }
    void addTilePoint(int r, int c) { territory.push_back({c, r}); }
    void addFullTileToPlayer(Tile z) { AllTileOfPlayer.push_back(z); }
    void addChoixJoueurPourPoserTuile(Point y) { choixJoueurPourPoserTuile.push_back(y); }
    void removeTilePoint(int r, int c);
    void incrementTilesPlaced() { tilesPlaced++; }
    void decrementTilesPlaced() { tilesPlaced--; }
    void incrementCapturedE() { capturedE++; }
    void incrementCapturedS() { capturedS++; }
    void setName(const std::string& n) { name = n; }
};


class Game {
private:
    std::vector<std::vector<char>> board;
    std::vector<Player> players;
    std::vector<Tile> tileQueue;
    std::vector<Tile> nextTiles;
    
    int currentPlayerIndex;
    int totalTurnsPlayed;
    bool inFinalPhase;

    // --- SETUP ET INITIALISATION ---
    void initializeBoard();
    void generateTileQueue();
    void populateNextTiles(int count = 5);
    void distributeBonuses(int numPlayers);
    bool isPositionValidForBonus(int r, int c) const; 

    // --- LOGIQUE DE PLACEMENT ET DE BONUS ---
    bool isAdjacentToPlayerTerritory(int r, int c, char playerSymbol) const;
    bool isBonusSurrounded(int r, int c, char playerSymbol) const;
    
    void handleBonusAcquisition(int r, int c, Player& player);
    void useStoneBonus(Player& player);
    void useRobberyBonus(Player& player);
    bool isValidPlacement(char playerSymbol, const Tile& tile, int col, int row) const;


public:
    Game(int numPlayers);
    
    // Setup et état
    void initializeGameSetup();
    
    // Définition de isGameOver() inline pour éviter la redéfinition dans CoreGame.cpp
    bool isGameOver() const { 
        return players[0].getTilesPlaced() >= MAX_TILES_PER_PLAYER; 
    }
    
    void calculateWinner(); 

    // Getters Joueur
    Player& getCurrentPlayer();          
    const Player& getCurrentPlayer() const; 
    void nextTurn();
    const std::vector<Player>& getPlayers() const { return players; }
    
    // Affichage
    void displayBoard() const;
    void displayNextTiles() const;
    
    // --- 1. PLACEMENT INITIAL ---
    void placeInitialTiles();
    
    // --- 2. GESTION DES TUILES ET PLACEMENT ---
    Tile drawNextTile();
    Tile selectTileWithCoupon(int index);
    Tile rotateTile(const Tile& tile);
    Tile flipTile(const Tile& tile);
    
    bool tryPlaceTile(Tile& tile, int col, int row);
    bool removeStoneTile(int col, int row); // Nouvelle fonction pour retirer une pierre

    // --- 3. FIN DE PARTIE ---
    void startFinalPhase();
    void placeFinalOneByOneTile(int col, int row);
};

#endif // CORE_GAME_H