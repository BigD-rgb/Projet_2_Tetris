#pragma once


class Tetromino {
  protected: // les classes enfants peuvent les modifier
  int iForme[4][4]; // 1 = il y a un bloc, 0 = vide
  int iCouleur; // numero de la couleur

  void choisirForme(int forme[4][4], int couleur); // copie une forme dans iForme

  public:
  Tetromino();
  int getCase(int iLigne, int iColonne);
  int getCouleur();
  void tourne(int iSens); // 1 = horaire, -1 = anti-horaire
};

// chacune des classes enfant a sa forme et sa couleur
class TetrominoI : public Tetromino {
  public:
  TetrominoI();
};

class TetrominoO : public Tetromino {
  public:
  TetrominoO();
};

class TetrominoT : public Tetromino {
  public:
  TetrominoT();
};

class TetrominoL : public Tetromino {
  public:
  TetrominoL();
};

class TetrominoJ : public Tetromino {
  public:
  TetrominoJ();
};

class TetrominoZ : public Tetromino {
  public:
  TetrominoZ();
};

class TetrominoS : public Tetromino {
  public:
  TetrominoS();
};
