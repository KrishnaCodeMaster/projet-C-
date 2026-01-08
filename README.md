# LayingGrass 🌿

Un jeu de stratégie basé sur le placement de tuiles en C++, où les joueurs s'affrontent pour conquérir le plus de territoire sur un plateau de jeu 20x20.

## 📋 Description

LayingGrass est un jeu de plateau multijoueur (2-4 joueurs) où chaque participant doit placer stratégiquement des tuiles complexes pour :
- Maximiser son territoire
- Former le plus grand carré contigu possible
- Capturer des bonus spéciaux
- Utiliser des mécaniques avancées (rotation, retournement, échange de tuiles)

## 🎮 Fonctionnalités

- **Plateau de jeu 20x20** avec système de coordonnées (A-T, 0-19)
- **9 tuiles complexes** par joueur avec formes variées
- **Système de bonus** :
  - 🔄 **E (Exchange)** : Bonus de 3 points par tuile capturée
  - 🪨 **S (Stone)** : Bonus de 5 points par tuile capturée
  - 💰 **R (Robbery)** : Tuile spéciale de vol
  - **# (Pierre)** : Obstacles sur le plateau
- **Mécanique de coupons** : Échanger des tuiles pendant le jeu
- **Calcul automatique du plus grand carré** : Algorithme de programmation dynamique
- **Interface colorée** : Chaque joueur a sa propre couleur (ANSI)

## 🛠️ Structure du Projet

```
copy/
├── main.cpp           # Point d'entrée et gestion des tours
├── coreGame.cpp       # Logique principale du jeu
├── coreGame.h         # Définitions des classes (Game, Player, Tile)
├── SquareFinder.cpp   # Algorithme de recherche de carré maximal
└── SquareFinder.h     # Interface du SquareFinder
```

## 🚀 Compilation et Exécution

### Prérequis
- Compilateur C++ (g++, clang++, MSVC)
- Support C++11 minimum

### Compilation

**Windows (MinGW/MSVC)** :
```bash
g++ -std=c++11 main.cpp coreGame.cpp SquareFinder.cpp -o LayingGrass.exe
```

**Linux/Mac** :
```bash
g++ -std=c++11 main.cpp coreGame.cpp SquareFinder.cpp -o LayingGrass
```

### Exécution

**Windows** :
```bash
.\LayingGrass.exe
```

**Linux/Mac** :
```bash
./LayingGrass
```

## 📖 Comment Jouer

1. **Choix du nombre de joueurs** : 2 à 4 joueurs
2. **Placement de tuiles** :
   - Chaque joueur place une tuile à son tour
   - Format de position : `A05` (colonne A, ligne 5)
   - Actions disponibles :
     - **(P)lacer** : Poser la tuile
     - **(R)otate** : Rotation à 90° sens horaire
     - **(F)lip** : Retournement horizontal
     - **(C)oupon** : Échanger la tuile (si coupons disponibles)
     - **(S)kip** : Passer le tour
3. **Règles de placement** :
   - Première tuile placée librement
   - Tuiles suivantes doivent toucher le territoire existant
   - Pas de chevauchement autorisé
4. **Fin de partie** : Après 9 tuiles placées par joueur
5. **Calcul des scores** :
   - Points de territoire
   - Bonus E et S capturés
   - Taille du plus grand carré × 3

## 🎯 Système de Score

```
Score Final = Territoire + (Carré Max² × 3) + (Bonus E × 3) + (Bonus S × 5)
```

- **Territoire** : Nombre total de cases contrôlées
- **Carré Max** : Plus grand carré N×N formé
- **Bonus E** : +3 points par tuile
- **Bonus S** : +5 points par tuile

## 🎨 Codes Couleur

- 🟢 **Vert** : Joueur A
- 🔵 **Bleu** : Joueur B
- 🔴 **Rouge** : Joueur C
- 🔷 **Cyan** : Joueur D
- 💎 **Light Cyan** : Bonus E
- 💛 **Jaune** : Bonus S
- 💜 **Magenta** : Bonus R
- ⚫ **Gris** : Pierre (#)

## 🧩 Algorithmes Clés

### SquareFinder (Programmation Dynamique)
Utilise l'algorithme du *Maximal Square* pour trouver le plus grand carré de tuiles contiguës :
- Complexité : O(n × m) où n et m sont les dimensions du plateau
- Basé sur une matrice de programmation dynamique

## 🤝 Contribution

Les contributions sont les bienvenues ! N'hésitez pas à :
- Signaler des bugs
- Proposer de nouvelles fonctionnalités
- Améliorer le code existant

## 📝 Licence

Projet libre d'utilisation à des fins éducatives et personnelles.

## 👨‍💻 Auteur

Développé avec ❤️ pour les amateurs de jeux de stratégie et de programmation C++.

---

*Bon jeu ! 🎲*
