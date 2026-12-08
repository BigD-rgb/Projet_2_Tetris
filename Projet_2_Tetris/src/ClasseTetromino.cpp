#include "ClasseTetromino.h"

int formeI[4][4] = {1, 1, 1, 1,
                    0, 0, 0, 0,
                    0, 0, 0, 0,
                    0, 0, 0, 0 };
int formeO[4][4] = {1, 1, 0, 0,
                    1, 1, 0, 0,
                    0, 0, 0, 0,
                    0, 0, 0, 0 };
int formeT[4][4] = {1, 1, 1, 0,
                    0, 1, 0, 0,
                    0, 0, 0, 0,
                    0, 0, 0, 0 };
int formeL[4][4] = {1, 1, 1, 0,
                    1, 0, 0, 0,
                    0, 0, 0, 0,
                    0, 0, 0, 0 };
int formeJ[4][4] = {1, 1, 1, 0,
                    0, 0, 1, 0,
                    0, 0, 0, 0,
                    0, 0, 0, 0 };
int formeZ[4][4] = {1, 1, 0, 0,
                    0, 1, 1, 0,
                    0, 0, 0, 0,
                    0, 0, 0, 0 };
int formeS[4][4] = {0, 1, 1, 0,
                    1, 1, 0, 0,
                    0, 0, 0, 0,
                    0, 0, 0, 0 };


Tetromino::Tetromino()
{
  for (int l = 0; l < 4; l++) {
    for (int c = 0; c < 4; c++) {
      iForme[l][c] = 0;
    }
  }
  iCouleur = 1;
}

int Tetromino::getCase(int iLigne, int iColonne)
{
  return iForme[iLigne][iColonne];
}

int Tetromino::getCouleur()
{
  return iCouleur;
}

void Tetromino::tourne(int iSens)
{
  int temp[4][4];
  for (int l = 0; l < 4; l++) {
    for (int c = 0; c < 4; c++) {
      temp[l][c] = iForme[l][c];
    }
  }

  for (int l = 0; l < 4; l++) {
    for (int c = 0; c < 4; c++) {
      if (iSens > 0) {
        iForme[l][c] = temp[3 - c][l];
      } else {
        iForme[l][c] = temp[c][3 - l];
      }
    }
  }
}

void Tetromino::choisirForme(int forme[4][4], int couleur)
{
  for (int l = 0; l < 4; l++) {
    for (int c = 0; c < 4; c++) {
      iForme[l][c] = forme[l][c];
    }
  }
  iCouleur = couleur;
}

// I 
TetrominoI::TetrominoI()
{
  choisirForme(formeI, 7);
}

// O 
TetrominoO::TetrominoO()
{
  choisirForme(formeO, 7);
}

// T 
TetrominoT::TetrominoT()
{
  choisirForme(formeT, 7);
}

// L 
TetrominoL::TetrominoL()
{
  choisirForme(formeL, 7);
}

// J 
TetrominoJ::TetrominoJ()
{
  choisirForme(formeJ, 7);
}

// Z 
TetrominoZ::TetrominoZ()
{
  choisirForme(formeZ, 7);
}

// S 
TetrominoS::TetrominoS()
{
  choisirForme(formeS, 7);
}
