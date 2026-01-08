#include "CoreGame.h"
#include "SquareFinder.h" 
#include <cstdlib>
#include <ctime>
#include <iostream>
#include <iomanip>
#include <stdexcept>
#include <algorithm> 
#include <sstream>
#include <vector>
#include <random> 
#include <map>
#include <chrono> 
#include <cmath>
#include <limits> 
#include <tuple> 

using namespace std;

void clearInputBuffer() {
    cin.clear();
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
}

// --- UTILS IMPLEMENTATION ---

// Fournit la couleur ANSI pour un symbole donné
string getPlayerColor(char symbol) {
    if (symbol == 'A') return FG_A; // va charcher le symbole dans coreGame.h
    if (symbol == 'B') return FG_B;
    if (symbol == 'C') return FG_C;
    if (symbol == 'D') return FG_D;
    if (symbol == BONUS_EXCHANGE) return FG_E; 
    if (symbol == BONUS_STONE) return FG_S; 
    if (symbol == BONUS_ROBBERY) return FG_R; 
    if (symbol == STONE_CHAR) return FG_GREY; 
    return RESET; 
}


// --- 1. TILE IMPLEMENTATION ---

Tile::Tile() : name(""), minX(0), minY(0), maxX(0), maxY(0) {} 

Tile::Tile(string n, vector<Point> p, const vector<string>& grid) 
    : name(n), points(std::move(p)), shapeGrid(grid) {
    calculateBounds();
}

/**
 * Calcule les bornes (min/max X/Y) de la tuile pour faciliter le placement et la vérification des limites.
 */
void Tile::calculateBounds() {
    if (points.empty()) { // Sécurité cas vide
        minX = minY = maxX = maxY = 0; 
        return;
    }
    minX = maxX = points[0].col; // initialisation avec le premier point (on le change plus tard)
    minY = maxY = points[0].row;
    for (const auto& p : points) { // itère sur tous les points (en le 'nommant' p) pour trouver les min/max et "auto&" évite de copier inutilement
        minX = std::min(minX, p.col);
        maxX = std::max(maxX, p.col);
        minY = std::min(minY, p.row);
        maxY = std::max(maxY, p.row);
    }
}

/**
 * Définit de nouveaux points pour la tuile (utilisé pour la rotation/le retournement) 
 * et recalcule les bornes.
 */
void Tile::setPoints(const std::vector<Point>& newPoints) { 
    points = newPoints; 
    calculateBounds(); // Recalcule les bornes après la mise à jour des points
}

// --- 2. PLAYER IMPLEMENTATION ---

Player::Player(const std::string& n, char s, const std::string& c) 
    : name(n), symbol(s), color(c), tileExchangeCoupons(1), tilesPlaced(0), capturedE(0), capturedS(0) {}

/* *
 * Retire un point de la territoire du joueur.
 * Mais ce n'est pas ce qu'on veut faire, on veut retirer la tuile du territoire ennemi
 * puis ajouter cette tuile au territoire du joueur qui vole la tuile.
 */

/* *
 * si la condition '[&](const Point& p){ return p.col == c && p.row == r; })'
 * est vraie, on le fais passer à la fin du vecteur et on le supprime avec erase.
*/
void Player::removeTilePoint(int r, int c) {
    auto it = std::remove_if(territory.begin(), territory.end(), 
    [&](const Point& p){ return p.col == c && p.row == r; }); 
    if (it != territory.end()) {
        territory.erase(it, territory.end());
    }
}

// CORRECTION : La définition de getTerritory() n'est plus ici car elle est inline dans CoreGame.h


// --- 3. GAME IMPLEMENTATION ---

Game::Game(int numPlayers) 
    : board(BOARD_SIZE, vector<char>(BOARD_SIZE, EMPTY_SPACE)), currentPlayerIndex(0), totalTurnsPlayed(0), inFinalPhase(false) {
    
    // Initialiser les joueurs avec leurs symboles et couleurs
    vector<pair<char, string>> playerSetup = {
        {'A', FG_A}, {'B', FG_B}, {'C', FG_C}, {'D', FG_D} 
    };
    
    for (int i = 0; i < numPlayers; ++i) {
        // Initialisation du nom à "Joueur X"
        players.emplace_back("Joueur " + string(1, playerSetup[i].first), playerSetup[i].first, playerSetup[i].second); // 'A' devient "A"
    }
}

// --- SETUP ET INITIALISATION ---

void Game::distributeBonuses(int numPlayers) {
    // Calcul du nombre de bonus nécessaires (selon les règles)
    int numE = (int)ceil(1.5 * numPlayers); 
    int numS = (int)ceil(0.5 * numPlayers);
    int numR = numPlayers; 
    
    vector<char> bonusTypes;
    for(int i = 0; i < numE; ++i) bonusTypes.push_back(BONUS_EXCHANGE);
    for(int i = 0; i < numS; ++i) bonusTypes.push_back(BONUS_STONE);
    for(int i = 0; i < numR; ++i) bonusTypes.push_back(BONUS_ROBBERY);

    unsigned seed = chrono::system_clock::now().time_since_epoch().count(); // pour l'aléatoire
    default_random_engine rng(seed);
    shuffle(bonusTypes.begin(), bonusTypes.end(), rng);
    
    cout << "Distribution des bonus : E=" << numE << ", S=" << numS << ", R=" << numR << endl;

    for (char bonus : bonusTypes) {
        bool placed = false;
        int attempts = 0;
        while (!placed && attempts < 500) { // Limiter les tentatives
            int r = rng() % BOARD_SIZE;
            int c = rng() % BOARD_SIZE;
            
            if (isPositionValidForBonus(r, c)) {
                board[r][c] = bonus;
                placed = true;
            }
            attempts++;
        }
        if (!placed) {
            cerr << "AVERTISSEMENT: Impossible de placer le bonus " << bonus << " après 500 tentatives." << endl;
        }
    }
}

// Vérifie si la position est valide pour un bonus (pas sur les bords, pas sur un autre bonus/joueur/pierre)
bool Game::isPositionValidForBonus(int r, int c) const {
    // 1. Ne pas être contre un bord (au moins 1 case de marge)
    if (r <= 0 || r >= BOARD_SIZE - 1 || c <= 0 || c >= BOARD_SIZE - 1) {
        return false;
    }
    // 2. Ne pas être sur une case déjà occupée (y compris un autre bonus)
    if (board[r][c] != EMPTY_SPACE) {
        return false;
    }
    
    // 3. Ne pas être adjacent à un autre bonus
    int dr[] = {-1, 1, 0, 0};
    int dc[] = {0, 0, -1, 1};
    for (int i = 0; i < 4; ++i) {
        int nr = r + dr[i];
        int nc = c + dc[i];
        char neighbor = board[nr][nc];
        if (neighbor == BONUS_EXCHANGE || neighbor == BONUS_STONE || neighbor == BONUS_ROBBERY) {
            return false;
        }
    }
    return true;
}


void Game::initializeBoard() {
    // Initialise le plateau vide
    board.assign(BOARD_SIZE, vector<char>(BOARD_SIZE, EMPTY_SPACE));
    
    // Distribution aléatoire des bonus
    distributeBonuses(players.size());
    
    cout << "Plateau de " << BOARD_SIZE << "x" << BOARD_SIZE << " initialisé." << endl;
}


void Game::generateTileQueue() {
    // --- DÉFINITIONS DES TUILES AVEC MOTIFS (Utilisation de std::make_tuple pour la compatibilité C++11/14) ---
    
    // Tuple: (Nom, Coordonnées relatives, Motif visuel)
    vector<tuple<string, vector<Point>, vector<string>>> baseTiles = {
        // TUILE 1: S4 (Forme 'S')
        std::make_tuple("S4", vector<Point>{{{1,0}, {2,0}, {0,1}, {1,1}}}, // carrée 2x2 décalée
         vector<string>{" ██", "██ "}),
        
        // TUILE 2: U5 (Forme 'U' ou J de Tetris, 5 pièces)
        std::make_tuple("U5", vector<Point>{{{0,0}, {1,0}, {2,0}, {0,1}, {0,2}}}, // forme appareil construction 
         vector<string>{"███", "█  ", "█  "}),
         
        // TUILE 3: O4 (Carré 2x2)
        std::make_tuple("O4", vector<Point>{{{0,0}, {1,0}, {0,1}, {1,1}}}, // carré 2x2
         vector<string>{"██", "██"}),

        // TUILE 4: I4 (Ligne 4x1)
        std::make_tuple("I4", vector<Point>{{{0,0}, {1,0}, {2,0}, {3,0}}},  // ligne horizontale
         vector<string>{"████"})
    };
    
    // Mélanger et ajouter à la pioche
    unsigned seed = chrono::system_clock::now().time_since_epoch().count();
    default_random_engine rng(seed);
    
    // Générer suffisamment de tuiles pour la partie
    for(size_t i = 0; i < MAX_TILES_PER_PLAYER * players.size() * 2; ++i) { 
        int tileIndex = i % baseTiles.size(); // le '&' permet de boucler sur les tuiles de base
        
        // Création de la tuile à partir du tuple
        tileQueue.emplace_back( // tileQueu est le vecteur de tuiles dans Game
            get<0>(baseTiles[tileIndex]) + "_" + to_string(i), // Nom unique de la tuile
            get<1>(baseTiles[tileIndex]), // Coordonnées relatives de la tuile en gros ici c'est { {0,0}, {1,0}, {0,1}, {1,1} } pour la tuile O4 par exemple
            get<2>(baseTiles[tileIndex]) // Motif visuel de la tuile
        );
    }
    
    // Mélanger la pioche
    shuffle(tileQueue.begin(), tileQueue.end(), rng);
    
    cout << "Pioche générée (" << tileQueue.size() << " tuiles)." << endl;
}


void Game::populateNextTiles(int count) {
    // Assurer que nextTiles a `count` tuiles si possible
    while (nextTiles.size() < count && !tileQueue.empty()) {
        nextTiles.push_back(tileQueue.front()); // ici tu remplis nextTiles avec la première tuile de tileQueue
        tileQueue.erase(tileQueue.begin());
    }
}

Tile Game::drawNextTile() {
    if (nextTiles.empty()) {
        return Tile(); 
    }
    // La première tuile est la tuile du tour
    return nextTiles.front();
}

Tile Game::selectTileWithCoupon(int index) {
    if (index >= 0 && index < nextTiles.size()) {
        Tile selected = nextTiles[index];
        
        // Celles avant l'index choisi (y compris la tuile [0]) sont remises dans la pioche (défaussées)
        for(int i = 0; i < index; ++i) {
            tileQueue.push_back(nextTiles.front());
            nextTiles.erase(nextTiles.begin());
        }
        
        // On retire la tuile choisie (qui est maintenant en position [0])
        nextTiles.erase(nextTiles.begin()); 
        
        // Ajouter les tuiles suivantes pour remplir la liste jusqu'à 5
        populateNextTiles(5); 

        return selected; 
    }
    return Tile();
}


void Game::initializeGameSetup() {
    // Entrée des noms des joueurs
    for (size_t i = 0; i < players.size(); ++i) {
        string name;
        cout << "Entrez le nom du " << players[i].getColor() << "Joueur " << players[i].getSymbol() << RESET << " : ";
        // Vérification de la saisie
        if (!(cin >> name)) {
             name = "Joueur " + string(1, players[i].getSymbol()); // Nom par défaut
             cin.clear(); cin.ignore(numeric_limits<streamsize>::max(), '\n');
        }
        players[i].setName(name);
    }

    initializeBoard(); // Maintenant, cette fonction distribue les bonus
    generateTileQueue(); // les tile sont génerer ici
    populateNextTiles(5); // Les 5 prochaines tuiles visibles
    placeInitialTiles();
}

// --- AFFICHAGE ---

void Game::displayBoard() const {
    cout << "\n   ";
    // En-tête des colonnes (A, B, C...)
    for (int j = 0; j < BOARD_SIZE; ++j) {
        cout << " " << (char)('A' + j);
    }
    cout << endl;

    for (int i = 0; i < BOARD_SIZE; ++i) {
        // En-tête des lignes (00, 01, ...)
        cout << (i < 10 ? "0" : "") << i << " ";
        for (int j = 0; j < BOARD_SIZE; ++j) {
            char symbol = board[i][j];
            cout << " " << getPlayerColor(symbol) << symbol << RESET;
        }
        cout << endl;
    }
}

void Game::displayNextTiles() const {
    cout << "\n--- PROCHAINES TUILES DISPONIBLES (Coup: Normal, 1-5) --- Pioche restante: " << tileQueue.size() << "\n";

    for (size_t i = 0; i < nextTiles.size(); ++i) { // les tuiles qu'ont va utiliser sont dans nextTiles
        const Tile& tile = nextTiles[i]; // on passe par référence pour éviter de copier inutilement de nextTiles[i]
        
        // Affichage de l'en-tête [N] ID
        cout << "[" << i + 1 << "] " << BOLD << tile.getName() << RESET; // dans les tuile tu a acces aux différents vecteurs points qui définissent les tuiles
        if (i == 0) cout << " (Tuile par défaut)";
        cout << endl;
        
        // Affichage du motif de la tuile
        for (const auto& line : tile.getShapeGrid()) {
            cout << " " << line << endl;
        }
    }
    
    // Affichage des coupons avec le symbole €
    const Player& player = getCurrentPlayer();
    cout << "Coupons restants: ";
    for (int i = 0; i < player.getCoupons(); ++i) {
        cout << FG_E << "€ " << RESET; 
    }
    cout << "(" << player.getCoupons() << ")" << endl;
}


// --- GESTION DU TOUR ET PLACEMENT ---

Player& Game::getCurrentPlayer() {
    return players[currentPlayerIndex];
}

const Player& Game::getCurrentPlayer() const {
    return players[currentPlayerIndex];
}

void Game::nextTurn() {
    currentPlayerIndex = (currentPlayerIndex + 1) % players.size();
    totalTurnsPlayed++;
    
    // Remplir la liste des tuiles si nécessaire après un tour
    populateNextTiles(5);
}

// 1. Placement initial manuel du 1x1
void Game::placeInitialTiles() {
    cout << "\n--- 1. Placement des Tuiles de Départ (1x1) ---\n";
    for (auto &player : players) {
        int row, col;
        string pos;
        displayBoard();
        cout << player.getColor() << player.getName() << RESET 
             << " : Placez votre tuile de départ (1x1). (ex: A05)" << endl;
        
        while (true) {
            try {
                cout << "Entrez la position : ";
                if (!(cin >> pos)) { // ce que le joueuer entre est stocké dans 'pos'
                    throw runtime_error("Erreur de lecture de la position."); // en cas d'erreur de saisie
                }
                
                pair<int, int> coords = parsePosition(pos); // le string 'pos' est converti en coordonnées
                col = coords.first;
                row = coords.second;

                if (row < 0 || row >= BOARD_SIZE || col < 0 || col >= BOARD_SIZE) {
                    throw runtime_error("Position hors limites.");
                }
                
                // La tuile de départ ne doit pas chevaucher de bonus ou de pierre
                if (board[row][col] != EMPTY_SPACE) { // si la case n'est pas vide
                    throw runtime_error("Position déjà occupée ou contient un bonus (impossible pour la tuile de départ).");
                }
                break;
            } catch (const exception& e) { 
                cout << "❌ Erreur: " << e.what() << " Réessayez." << endl; 
                cin.clear(); cin.ignore(numeric_limits<streamsize>::max(), '\n');
            }
        }
        board[row][col] = player.getSymbol(); // modifie le board
        player.addTilePoint(row, col);
    }
}

// Transformations
Tile Game::rotateTile(const Tile& t) { // initialise classe Game dans Tile
    Tile rotated = t; // cette ligne sert à copier le tuile t (car elle est en 'const')
    vector<Point> newPoints;
    
    for (const auto& p : t.getPoints()) {
        // Rotation de 90 degrés: (c, r) -> (-r, c)
        newPoints.push_back({-p.row, p.col});
    }
    rotated.setPoints(newPoints);
    return rotated;
}

Tile Game::flipTile(const Tile& t) {
    Tile flipped = t; // même principe
    vector<Point> newPoints;
    
    for (const auto& p : t.getPoints()) {
        // Retournement (horizontal): (c, r) -> (-c, r)
        newPoints.push_back({-p.col, p.row});
    }
    flipped.setPoints(newPoints);
    return flipped;
}

// Logique de placement

// Vérifie si (r, c) est adjacent au territoire du joueur
bool Game::isAdjacentToPlayerTerritory(int r, int c, char playerSymbol) const {
    int dr[] = {-1, 1, 0, 0};
    int dc[] = {0, 0, -1, 1};

    for (int i = 0; i < 4; ++i) {
        int nr = r + dr[i]; // ici 'r' et 'c' sont les coordonnée que le joueur à rentrer pour où il veut placer
        int nc = c + dc[i];

        if (nr >= 0 && nr < BOARD_SIZE && nc >= 0 && nc < BOARD_SIZE) {
            if (board[nr][nc] == playerSymbol) { // verifie si ca touche le territoire du joueur
                return true;
            }
        }
    }
    return false;
}

// Vérifie la validité du placement
bool Game::isValidPlacement(char playerSymbol, const Tile& tile, int col, int row) const { // je fournis un tile lors de l'appel de cette méthode
    bool isTouchingTerritory = false;
    
    for (const auto& coord : tile.getPoints()) { // ici on parcourt chaque veteur<Point> du vecteur<Points> (il y a plusieur vecteurs<point> dans le vecteur<points> du style { {0,0},{0,1},{1,0}  }) 
        int r = row + coord.row; // on parcourt automatiquement chaque {0,0}, ensuite {0,1} etc...
        int c = col + coord.col; // et le row, c'est le premier élement de {0,0} et ainsi...

        // A. Vérification des limites de la grille
        if (r < 0 || r >= BOARD_SIZE || c < 0 || c >= BOARD_SIZE) { // suppose que 'row' et 'col' ils sont dans les board limite
            cout << "❌ Erreur: Dépassement des limites du plateau." << endl;
            return false;
        }

        // B. Vérification du non-chevauchement / territoire adverse
        char target = board[r][c];
        if (target != EMPTY_SPACE && target != BONUS_EXCHANGE && 
            target != BONUS_STONE && target != BONUS_ROBBERY) {
            
            // Si l'espace est déjà pris par un autre joueur ou une pierre, c'est invalide
            if (target != playerSymbol) { 
                cout << "❌ Erreur: Chevauchement avec un autre territoire ou une pierre." << endl;
                return false;
            }
        }
        
        // Règle: Interdit de chevaucher son propre territoire avec une nouvelle tuile.
        if (target == playerSymbol) {
             cout << "❌ Erreur: Chevauchement avec votre propre territoire existant." << endl;
             return false;
        }


        // C. Vérification du contact avec le territoire existant
        if (isAdjacentToPlayerTerritory(r, c, playerSymbol)) { // si au moins un des côté de la tuile touche, c'est bon
            isTouchingTerritory = true; // la condition est respeter
        }
    }

    // Règle: La tuile doit toucher le territoire existant du joueur.
    if (!isTouchingTerritory) { // qu'on vérifie ici
         cout << "❌ Erreur: La tuile doit toucher votre territoire existant (côté à côté)." << endl;
         return false;
    }
    
    return true;
}

// Tente de placer la tuile et met à jour le plateau/joueur
bool Game::tryPlaceTile(Tile& tile, int col, int row) { // fournit encore la tile en para
    Player& player = getCurrentPlayer();

    // si on a bien une un côté de la tuile qui touche le territoire du joueur
    if (isValidPlacement(player.getSymbol(), tile, col, row)) { // le '.getSymbol' c'est pour avoir le char du joueur actuel
        
        // Appliquer le placement sur le plateau
        for (const auto& coord : tile.getPoints()) {
            int r = row + coord.row;
            int c = col + coord.col;
            
            // Un bonus peut être perdu/couvert si on le place DESSUS. On ne peut pas couvrir une pierre.
            if (board[r][c] != STONE_CHAR) { 
                board[r][c] = player.getSymbol(); // on change le board par la lettre du joueur
                player.addTilePoint(r, c); // 
            }
        }
        
        /*
         * Peut directement regarder 
         * avec les coordonnées du bonus (gain de temps)
        */
        // Vérifier les bonus autour du placement
        for (const auto& coord : tile.getPoints()) {
            int r = row + coord.row;
            int c = col + coord.col;
            
            // Vérifier les 8 voisins pour les bonus potentiels
            int dr[] = {-1, 1, 0, 0, -1, 1, 1, -1};
            int dc[] = {0, 0, -1, 1, 1, 1, -1, -1};
            for (int i = 0; i < 8; ++i) {
                int nr = r + dr[i];
                int nc = c + dc[i];
                if (nr >= 0 && nr < BOARD_SIZE && nc >= 0 && nc < BOARD_SIZE) {
                    handleBonusAcquisition(nr, nc, player);
                }
            }
        }
        
        player.incrementTilesPlaced();

        // ici j'ai ajouter une tuile entiere au player utilisable plus tard
        player.addFullTileToPlayer(tile); 

        // ici j'ajoute la coordonnee entrer par le joueur pour placer la tuile
        Point p = {col, row}; // je créer un struct point pour l'ajouter à joueuer
        player.addChoixJoueurPourPoserTuile(p); // ajoute coordonner entrer par joueur pour placer tuile
        
        // Retirer la tuile par défaut (la première)
        nextTiles.erase(nextTiles.begin());

        nextTurn(); // Le tour est complet (appelle populateNextTiles)
        return true;
    }
    return false;
}

// Logique de bonus

// Vérifie si un bonus est entouré par les tuiles du joueur ou par des pierres
bool Game::isBonusSurrounded(int r, int c, char playerSymbol) const {
    char bonusType = board[r][c];
    if (bonusType != BONUS_EXCHANGE && bonusType != BONUS_STONE && bonusType != BONUS_ROBBERY) {
        return false; // Pas un bonus non capturé
    }
    
    int dr[] = {-1, 1, 0, 0, -1, 1, 1, -1};
    int dc[] = {0, 0, -1, 1, 1, 1, -1, -1};
    int surroundedCount = 0;
    
    for (int i = 0; i < 8; ++i) {
        int nr = r + dr[i];
        int nc = c + dc[i];

        // Règle: Les bords du plateau NE comptent PAS comme un mur pour entourer un bonus
        if (nr < 0 || nr >= BOARD_SIZE || nc < 0 || nc >= BOARD_SIZE) {
            continue; 
        }

        char neighbor = board[nr][nc];
        // Seules les tuiles du joueur ou les pierres (#) comptent comme bordure
        if (neighbor == playerSymbol || neighbor == STONE_CHAR) {
            surroundedCount++;
        }
    }
    // Le bonus est capturé si 8 voisins sur 8 (disponibles) sont soit la tuile du joueur, soit une pierre.
    return surroundedCount == 8;
}

void Game::handleBonusAcquisition(int r, int c, Player& player) {
    if (isBonusSurrounded(r, c, player.getSymbol())) {
        char bonusType = board[r][c];
        
        cout << BOLD << "\n🎉 BONUS CAPTURÉ (" << bonusType << ") par " << player.getName() << RESET << endl;
        
        // Remplacer le bonus sur le plateau et l'ajouter au territoire du joueur
        board[r][c] = player.getSymbol();
        player.addTilePoint(r, c); 

        if (bonusType == BONUS_EXCHANGE) {
            player.addCoupon();
            player.incrementCapturedE();
            cout << "  -> Reçu un coupon d'échange. Coupons actuels: " << player.getCoupons() << endl;
        } else if (bonusType == BONUS_STONE) {
            player.incrementCapturedS();
            useStoneBonus(player); // Utilisation immédiate
        } else if (bonusType == BONUS_ROBBERY) {
            useRobberyBonus(player); // Utilisation immédiate
        }
    }
}

void Game::useStoneBonus(Player& player) {
    int r, c;
    string pos;
    cout << player.getColor() << "STONE BONUS" << RESET << " : Placez immédiatement une pierre (#) sur un espace vide (ex: A05)." << endl;
    
    while (true) {
        try {
            cout << "Entrez la position de la pierre : ";
            if (!(cin >> pos)) {
                 throw runtime_error("Erreur de lecture de la position.");
            }
            
            // Assurez-vous que parsePosition est accessible et correcte
            pair<int, int> coords = parsePosition(pos); 
            int col = coords.first;
            int row = coords.second;

            if (row < 0 || row >= BOARD_SIZE || col < 0 || col >= BOARD_SIZE) {
                throw runtime_error("Position hors limites.");
            }
            if (board[row][col] != EMPTY_SPACE) {
                throw runtime_error("Position déjà occupée par autre chose que de l'espace vide.");
            }
            board[row][col] = STONE_CHAR;
            cout << "✅ Pierre placée en " << pos << "." << endl;
            break;
        } catch (const exception& e) {
            cout << "❌ Erreur: " << e.what() << " Réessayez." << endl;
            // Nécessaire pour vider le buffer en cas d'erreur de format
            if (cin.fail()) {
                cin.clear(); cin.ignore(numeric_limits<streamsize>::max(), '\n');
            }
        }
    }
}

// Nouvelle fonction pour retirer une pierre (coûte 1 coupon)
bool Game::removeStoneTile(int col, int row) {
    Player& player = getCurrentPlayer();
    
    if (row < 0 || row >= BOARD_SIZE || col < 0 || col >= BOARD_SIZE) {
        cout << "❌ Position hors limites." << endl;
        return false;
    }

    if (player.getCoupons() == 0) {
        cout << "❌ Vous n'avez pas de coupon pour retirer une pierre." << endl;
        return false;
    }
    
    if (board[row][col] == STONE_CHAR) {
        player.removeCoupon();
        board[row][col] = EMPTY_SPACE;
        cout << "✅ Pierre retirée en " << (char)('A' + col) << row << ". Coupon utilisé." << endl;
        return true;
    } else {
        cout << "❌ Il n'y a pas de pierre à cette position." << endl;
        return false;
    }
}


void Game::useRobberyBonus(Player& player) {
    Player* targetPlayer = nullptr;
    
    cout << player.getColor() << "ROBBERY BONUS" << RESET << " : Volez la tuile d' un autre joueur." << endl;
    
    // 1. Choisir la cible
    cout << "Choisissez un joueur cible (sauf vous) :" << endl;
    vector<Player*> validTargets; // vecteur de pointeurs vers les joueurs valides
    for (size_t i = 0; i < players.size(); ++i) { // boucle sur tous les joueurs
        // Viser uniquement les autres joueurs qui ont au moins 1 tuile dans leur territoire
        if (&players[i] != &player && players[i].getTotalTileCount() > 0) { // condition pour exclure soi-même et vérifier le territoire ennemi
            validTargets.push_back(&players[i]); // ajouter le pointeur du joueur valide dans le vecteur
            cout << "  [" << validTargets.size() << "] " << players[i].getName() << " (" << players[i].getTotalTileCount() << " tuiles)" << endl;
        }
    }

    if (validTargets.empty()) {
        cout << "❌ Aucun joueur n'a de tuile à voler." << endl;
        return;
    }
    
    int choice;
    if (validTargets.size() == 1) {
        targetPlayer = validTargets[0];
        cout << "Seul joueur disponible. Cible sélectionnée : " << targetPlayer->getName() << endl;
    }
    else { // au cas où il y a plus de joueur dispo dans la liste d'adversaire à voler
        while (true) {
            cout << "Choix (numéro 1-" << validTargets.size() << ") : ";
            if (!(cin >> choice)) { // Gestion des erreurs de saisie
                cin.clear(); cin.ignore(numeric_limits<streamsize>::max(), '\n');
            }

            if (choice >= 1 && choice <= validTargets.size()) {
                targetPlayer = validTargets[choice - 1]; // Récupérer le pointeur du joueur cible
                break;
            } else {
                cout << "Choix invalide. Réessayez." << endl;
            }
        }
    }
    

    // 2. Choisir la tuile à voler (la plus récemment ajoutée = la dernière du vecteur territory)
    if (targetPlayer->getTerritory().empty()) {
        cout << "❌ Le joueur cible n'a plus de tuile à voler. Arrêt du bonus." << endl;
        return;
    }
    
    // On prend la dernière tuile placée du territoire
    int r = targetPlayer->getTerritory().back().row;
    int c = targetPlayer->getTerritory().back().col;

    /*saisi coordonnee de où on veut prendre la tuile*/
    int row1, col1;
    string pos1;
    while (true) {
        try {
            cout << "Entrez la position : ";
            if (!(cin >> pos1)) {
                throw runtime_error("Erreur de lecture de la position.");
            }
            
            pair<int, int> coords = parsePosition(pos1); // le string pos est converti en coordonnées
            col1 = coords.first;
            row1 = coords.second;

            if (row1 < 0 || row1 >= BOARD_SIZE || col1 < 0 || col1 >= BOARD_SIZE) {
                throw runtime_error("Position hors limites.");
            }
            
            // La tuile de départ ne doit pas chevaucher de bonus ou de pierre
            if (board[row1][col1] != EMPTY_SPACE) {
                throw runtime_error("Position déjà occupée ou contient un bonus (impossible pour la tuile de départ).");
            }
            break;
        } catch (const exception& e) {
            cout << "❌ Erreur: " << e.what() << " Réessayez." << endl;
            cin.clear(); cin.ignore(numeric_limits<streamsize>::max(), '\n');
        }
    }

    // cherche quelle tuile correspond à la coordonnée saisi
    // on va sauvegarder la liste de tile et coordonnees entrer par joueur
    vector<Tile> listeDeTousLesTile = targetPlayer->getAllTileOfPlayer();
    vector<Point> listeDeCoordonneEntrerParJoueur = targetPlayer->getChoixJoueurPourPoserTuile();
    // va sauvegarder la tuile coorespondante
    Tile tileVoler;
    // on va itérer dans la liste de Tile
    for (int i = 0; listeDeTousLesTile.size(); i++) {
        int col2 = listeDeCoordonneEntrerParJoueur[i].col; 
        int row2 = listeDeCoordonneEntrerParJoueur[i].row;
        for (const auto& coord : listeDeTousLesTile[i].getPoints()) { // ici on parcourt chaque veteur<Point> du vecteur<Points> (il y a plusieur vecteurs<point> dans le vecteur<points> du style { {0,0},{0,1},{1,0}  }) 
            int r = row2 + coord.row; // on parcourt automatiquement chaque {0,0}, ensuite {0,1} etc...
            int c = col2 + coord.col; // et le row, c'est le premier élement de {0,0} et ainsi...

            if (r == row1-1 && c == col1-1) {
                cout << "J'ai trouver la tuile coorespondante" << endl;
                tileVoler = listeDeTousLesTile[i]; // on sauvegarde la tuile coorespondante

                for (const auto& coord : listeDeTousLesTile[i].getPoints()) { // ici on parcourt chaque veteur<Point> du vecteur<Points> (il y a plusieur vecteurs<point> dans le vecteur<points> du style { {0,0},{0,1},{1,0}  }) 
                    int r = row2 + coord.row; // on parcourt automatiquement chaque {0,0}, ensuite {0,1} etc...
                    int c = col2 + coord.col; // et le row, c'est le premier élement de {0,0} et ainsi...

                    board[r][c] = '.';

                    // retire les tuile coorespondante
                    targetPlayer->decrementTilesPlaced();
                }

                int row4, col4; // ce seront les coordonne saisi par le joueur pour replacer la tuile voler
                string pos4; // position que le joueur va saisir
                char temporaire = player.getSymbol(); // symbole du joueur qui vole la tuile
                bool condition = true;

                // Initialise un Game
                Game game = *this; // copie l'état actuel du jeu

                // Affichage du motif de la tuile
                for (const auto& line : tileVoler.getShapeGrid()) { // il y a plusieur string donc 'for'
                    cout << " " << line << endl;
                }

                // appel des autres fonctions de transformation
                bool placed = false;
                bool skipped = false;
                
                while (!placed && !skipped) {
                    char action;
                    int choice;

                    cout << "\nTuile en cours : " << tileVoler.getName() 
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

                            if (game.tryPlaceTile(tileVoler, col, row)) {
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
                        tileVoler = game.rotateTile(tileVoler);
                        cout << "Tuile pivotée. Nouveau placement à considérer. Test" << endl;
                        for (const auto& line : tileVoler.getShapeGrid()) {
                            cout << " " << line << endl;
                        }
                    } else if (action == 'F') {
                        // NOTE: L'implémentation du flip ne met pas à jour le shapeGrid
                        tileVoler = game.flipTile(tileVoler);
                        cout << "Tuile retournée. Nouveau placement à considérer." << endl;
                        for (const auto& line : tileVoler.getShapeGrid()) {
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
                                    tileVoler = selected;
                                    cout << "✅ Coupon utilisé. Nouvelle tuile: " << tileVoler.getName() << endl;
                                    for (const auto& line : tileVoler.getShapeGrid()) {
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

                /*
                // Affichage du motif de la tuile après transformation
                cout << " " << tileVolerTransformer2.getShapeGrid() << endl;

                // ici on va demander au joueur où il veut placer la tuile voler
                cout << player.getColor() << player.getName() << RESET 
                     << " : Placez la tuile volée. (ex: A05)" << endl;
                
                while (condition) {
                    try {
                        cout << "Entrez la position : ";
                        if (!(cin >> pos4)) {
                            throw runtime_error("Erreur de lecture de la position.");
                            condition = false;
                        }
                        
                        pair<int, int> coords = parsePosition(pos4); // le string pos est converti en coordonnées
                        col4 = coords.first;
                        row4 = coords.second;

                        if (row4 < 0 || row4 >= BOARD_SIZE || col4 < 0 || col4 >= BOARD_SIZE) {
                            throw runtime_error("Position hors limites.");
                            condition = false;
                        }
                        
                        // La tuile de départ ne doit pas chevaucher de bonus ou de pierre
                        if (board[row4][col4] != EMPTY_SPACE) {
                            throw runtime_error("Position déjà occupée ou contient un bonus (impossible pour la tuile de départ).");
                            condition = false;
                        }
                        break;
                    } catch (const exception& e) {
                        cout << "❌ Erreur: " << e.what() << " Réessayez." << endl;
                        cin.clear(); cin.ignore(numeric_limits<streamsize>::max(), '\n');
                        condition = false;
                    }

                    // Placer la tuile voler
                    condition = !(tryPlaceTile(tileVolerTransformer2, col4, row4));
                }
                */

                /*
                 * pas besoin de isAdjacentToPlayerTerritory(int r, int c, char playerSymbol) / return true 
                 * car isValidPlacement est deja dans autre fonction tryPlaceTile
                 * 
                 * de même isValidPlacement(char playerSymbol, const Tile& tile, int col, int row) / return true
                 * car isValidPlacement est deja dans autre fonction tryPlaceTile
                */
                
                cout << "je passe avant le break" << endl;
                break;
            }
            cout << "je passe dans le 2eme for?" << endl;
        }
        cout << "je passe dans le 1ere for?" << endl;
    }
}


// 3. Fin de partie et Victoire

void Game::startFinalPhase() {
    cout << BOLD << "\n--- DÉBUT DE LA PHASE FINALE (Tuile 1x1) ---\n" << RESET;
    inFinalPhase = true;
    currentPlayerIndex = 0; // Recommencer le cycle des joueurs
}

void Game::placeFinalOneByOneTile(int col, int row) {
    Player& player = getCurrentPlayer();
    
    if (player.getCoupons() == 0) {
        cout << "❌ Vous n'avez plus de coupon pour acheter une tuile 1x1." << endl;
        return;
    }
    
    if (row < 0 || row >= BOARD_SIZE || col < 0 || col >= BOARD_SIZE) {
        cout << "❌ Position hors limites." << endl;
        return;
    }

    char target = board[row][col];
    if (target != EMPTY_SPACE && target != BONUS_EXCHANGE && target != BONUS_STONE && target != BONUS_ROBBERY) {
        cout << "❌ Position déjà occupée." << endl;
        return;
    }

    // Vérifier l'adjacence au territoire (une tuile 1x1 doit toucher le territoire)
    if (!isAdjacentToPlayerTerritory(row, col, player.getSymbol())) {
        cout << "❌ La tuile 1x1 doit toucher votre territoire existant." << endl;
        return;
    }
    
    // Placement
    player.removeCoupon();
    board[row][col] = player.getSymbol();
    player.addTilePoint(row, col);
    cout << "✅ Tuile 1x1 placée en " << (char)('A' + col) << row << ". Coupon utilisé. Coupons restants: " << player.getCoupons() << endl;
    
    // Vérification immédiate des bonus capturés autour
    int dr[] = {-1, 1, 0, 0};
    int dc[] = {0, 0, -1, 1};
    for (int i = 0; i < 4; ++i) {
        int nr = row + dr[i];
        int nc = col + dc[i];
        if (nr >= 0 && nr < BOARD_SIZE && nc >= 0 && nc < BOARD_SIZE) {
            handleBonusAcquisition(nr, nc, player);
        }
    }
}


void Game::calculateWinner() {
    cout << BOLD << "\n--- 3. Détermination du Gagnant ---" << RESET << endl;
    
    long maxScore = -1;
    vector<long> finalScores;
    
    // Préparer le plateau pour SquareFinder
    vector<vector<char>> boardVec;
    for (int i = 0; i < BOARD_SIZE; ++i) {
        boardVec.emplace_back(board[i].begin(), board[i].end());
    }

    for (const auto &player : players) {
        // 1. Calculer la taille du plus grand carré (N)
        int squareSize = SquareFinder::calculateLargestSquareSize(boardVec, player.getSymbol());
        int squarePoints = squareSize * squareSize; 
        
        long tileCount = player.getTotalTileCount();
        int coupons = player.getCoupons();
        int capturedE = player.getCapturedE();
        int capturedS = player.getCapturedS();

        // 2. Calcul du score final 
        // Score = (Tuiles totales - Coupons restants) + Carré Max + Points Bonus
        long totalScore = (tileCount - coupons) + squarePoints + (capturedE * BONUS_E_POINTS) + (capturedS * BONUS_S_POINTS);
        finalScores.push_back(totalScore);

        cout << player.getColor() << player.getName() << RESET 
             << " | Tuiles (Total): " << tileCount
             << " | Coupons: " << coupons
             << " | Carré Max: " << BOLD << squareSize << "x" << squareSize << " (" << squarePoints << " pts)" << RESET
             << " | E: " << capturedE << " (" << capturedE * BONUS_E_POINTS << " pts)"
             << " | S: " << capturedS << " (" << capturedS * BONUS_S_POINTS << " pts)"
             << " | " << BOLD << "TOTAL: " << totalScore << RESET << " points." << endl;
             
        maxScore = std::max(maxScore, totalScore);
    }
    
    vector<const Player*> winners;
    for (size_t i = 0; i < players.size(); ++i) {
        if (finalScores[i] == maxScore) {
            winners.push_back(&players[i]);
        }
    }

    if (winners.size() == 1) {
        cout << "\n👑 " << winners[0]->getColor() << winners[0]->getName() << RESET << BOLD << " est le grand vainqueur avec " << maxScore << " points!" << RESET << endl;
    } else if (winners.size() > 1) {
        cout << "\n🏆 Égalité entre ";
        for (size_t i = 0; i < winners.size(); ++i) {
            cout << winners[i]->getColor() << winners[i]->getName() << RESET;
            if (i < winners.size() - 2) cout << ", ";
            else if (i == winners.size() - 2) cout << " et ";
        }
        cout << BOLD << " avec " << maxScore << " points!" << RESET << endl;
    } else {
        cout << "Aucun gagnant déterminé." << endl;
    }
}