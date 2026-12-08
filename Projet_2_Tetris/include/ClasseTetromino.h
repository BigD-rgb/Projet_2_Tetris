#pragma once


class Tetromino {
  protected:
  int iForme[4][4];
  int iCouleur;  

  void choisirForme(int forme[4][4], int couleur);

  public:
  Tetromino();
  int getCase(int iLigne, int iColonne);
  int getCouleur();
  void tourne(int iSens);
};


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
