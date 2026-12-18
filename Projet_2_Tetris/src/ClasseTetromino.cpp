#include "ClasseTetromino.h"

// 1 = il y a un bloc, 0 = vide
int formeI[4][4] = { 
  1, 1, 1, 1,
  0, 0, 0, 0,
  0, 0, 0, 0,
  0, 0, 0, 0 };
int formeO[4][4] = { 
  1, 1, 0, 0,
  1, 1, 0, 0,
  0, 0, 0, 0,
  0, 0, 0, 0 };
int formeT[4][4] = {
  1, 1, 1, 0,
  0, 1, 0, 0,
  0, 0, 0, 0,
  0, 0, 0, 0 };
int formeL[4][4] = {
  1, 1, 1, 0,
  1, 0, 0, 0,
  0, 0, 0, 0,
  0, 0, 0, 0 };
int formeJ[4][4] = {
  1, 1, 1, 0,
  0, 0, 1, 0,
  0, 0, 0, 0,
  0, 0, 0, 0 };
int formeZ[4][4] = {
  1, 1, 0, 0,
  0, 1, 1, 0,
  0, 0, 0, 0,
  0, 0, 0, 0 };
int formeS[4][4] = {
  0, 1, 1, 0,
  1, 1, 0, 0,
  0, 0, 0, 0,
  0, 0, 0, 0 };


// Forme vide au depart, les enfants ajoutent leurs blocs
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
  // on garde une copie de la forme pour la tourner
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

// Copie une des formes ci-dessus dans la forme de la piece et choisit sa couleur
void Tetromino::choisirForme(int forme[4][4], int couleur)
{
  for (int l = 0; l < 4; l++) {
    for (int c = 0; c < 4; c++) {
      iForme[l][c] = forme[l][c];
    }
  }
  iCouleur = couleur;
}

// Chaque classe choisit sa forme et sa couleur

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
