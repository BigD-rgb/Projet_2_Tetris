#include <Arduino.h>
#include <defines_matrice.h>
#include <bits_manip.h>

volatile long encoderVal = 0; // valeur de l'encodeur
long dernierEncodeur = 0;

enum Etats
{
  DEBUT,
  JEU,
  PERDU
};
Etats etatDuJeu = DEBUT;

#define POTENTIOMETRE A6
#define NB_CHOIX_FIN 2
int choixFin = 0;
bool finAffichee = false;
bool toutRedessiner = true;

#define COLONNES 15
#define LIGNES 24
#define TERRAIN_X 1
#define TERRAIN_Y 15

int terrain[LIGNES][COLONNES]; 

int pieceX ;
int pieceY ;

unsigned long vitesse = 300;
unsigned long dernierTemps = 0;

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



int forme[4][4];

#define NOIR 0
#define CYAN 1
#define JAUNE 2
#define MAUVE 3
#define ORANGE 4
#define BLEU 5
#define ROUGE 6
#define VERT 7
#define BLANC 8

int couleurs[9][3] = {
  {0, 0, 0}, // noir
  {0, 7, 7}, // I / cyan
  {7, 7, 0}, // O / jaune
  {7, 0, 7}, // T / violet
  {7, 4, 0}, // L / orange
  {0, 7, 0}, // J / bleu
  {7, 0, 0}, // Z / rouge
  {0, 0, 7}, // S / vert
  {7, 7, 7}  // blanc
};

void setPixel(int x, int y, int couleur) {
  matrix.drawPixel(x, y, matrix.Color333(couleurs[couleur][0], couleurs[couleur][1], couleurs[couleur][2]));
}

void dessinerBloc(int colonne, int ligne, int couleur) {
  int x = TERRAIN_X + colonne * 2;
  int y = TERRAIN_Y + ligne * 2;

  setPixel(x,     y,     couleur);
  setPixel(x + 1, y,     couleur);
  setPixel(x,     y + 1, couleur);
  setPixel(x + 1, y + 1, couleur);
}

void dessinerPiece(int couleur) {
    for (int ligne = 0; ligne < 4; ligne++) {
        for (int colonne = 0; colonne < 4; colonne++) {
            if (forme[ligne][colonne] == 1) {
                dessinerBloc(pieceX + colonne, pieceY + ligne, couleur);
            }
        }
    }
}

void dessinerTerrain() {
    for (int y = TERRAIN_Y - 1; y <= TERRAIN_Y + (LIGNES * 2); y++) {
        setPixel(TERRAIN_X - 1, y, VERT);
        setPixel(TERRAIN_X + (COLONNES * 2), y, VERT);
    }
    for (int x = TERRAIN_X - 1; x <= TERRAIN_X + (COLONNES * 2); x++) {
        setPixel(x, TERRAIN_Y - 1, VERT);
        setPixel(x, TERRAIN_Y + (LIGNES * 2), VERT);
    }
    for (int ligne = 0; ligne < LIGNES; ligne++) {
        for (int colonne = 0; colonne < COLONNES; colonne++) {
            if (terrain[ligne][colonne] != NOIR) {
                dessinerBloc(colonne, ligne, terrain[ligne][colonne]);
            }
        }
    }
}

bool verifierCollision(int posX, int posY) {
    for (int ligne = 0; ligne < 4; ligne++) {
        for (int colonne = 0; colonne < 4; colonne++) {
            if (forme[ligne][colonne] == 1) {
                int x = posX + colonne;
                int y = posY + ligne;
                if (x < 0 || x >= COLONNES || y >= LIGNES) {
                    return true;
                }
                if (y >= 0 && terrain[y][x] != NOIR) {
                    return true;
                }
            }
        }
    }
    return false;
}

void nouvellePiece() {

  int (*modele)[4];
  int choix = random(7);

    if (choix == 0) modele = formeI;
    else if (choix == 1) modele = formeO;
    else if (choix == 2) modele = formeT;
    else if (choix == 3) modele = formeL;
    else if (choix == 4) modele = formeJ;
    else if (choix == 5) modele = formeZ;
    else modele = formeS;

    for (int l = 0; l < 4; l++) {
      for (int c = 0; c < 4; c++) {
        forme[l][c] = modele[l][c];
      }
    }
    pieceX = COLONNES / 2 - 2;
    pieceY = 0;
  
    if (verifierCollision(pieceX, pieceY)) {
    etatDuJeu = PERDU;
    finAffichee = false;
  }
}

void effacerLignes() {
  int ligne = LIGNES - 1;
  int nbLignes = 0;

  while (ligne >= 0) {
    bool pleine = true;
    for (int colonne = 0; colonne < COLONNES; colonne++) {
      if (terrain[ligne][colonne] == 0) {
        pleine = false;
      }
    }

    if (pleine) {
      for (int l = ligne; l > 0; l--) {
        for (int colonne = 0; colonne < COLONNES; colonne++) {
          terrain[l][colonne] = terrain[l - 1][colonne];
        }
      }
      for (int colonne = 0; colonne < COLONNES; colonne++) {
        terrain[0][colonne] = 0;
      }
      toutRedessiner = true;
      nbLignes++;
    } else {
      ligne--;
    }
  }
}

void fixerPiece() {
  for (int ligne = 0; ligne < 4; ligne++) {
    for (int colonne = 0; colonne < 4; colonne++) {
      if (forme[ligne][colonne] == 1) {
        int x = pieceX + colonne;
        int y = pieceY + ligne;
        if (y >= 0 && y < LIGNES && x >= 0 && x < COLONNES) {
          terrain[y][x] = VERT;
        }
      }
    }
  }
  effacerLignes();
}

void deplacerPiece(char direction) {
    if (direction == 'G') { // Gauche
        if (!verifierCollision(pieceX - 1, pieceY)) {
            pieceX--;
        }
    }
    else if (direction == 'D') { // Droite
        if (!verifierCollision(pieceX + 1, pieceY)) {
            pieceX++;
        }
    }
    else if (direction == 'B') { // Bas
        if (!verifierCollision(pieceX, pieceY + 1)) {
            pieceY++;
        }
        else {
            
            fixerPiece();
            nouvellePiece();

        }
    }
}

void chute() {
  dessinerPiece(NOIR);
  while (!verifierCollision(pieceX, pieceY + 1)) {
    pieceY++;
  }
  deplacerPiece('B');
}

void tournerPiece(int sens) {
  int temp[4][4];
  
  
  for (int l = 0; l < 4; l++) {
    for (int c = 0; c < 4; c++) {
      temp[l][c] = forme[l][c];
    }
  }
 
  
  for (int l = 0; l < 4; l++) {
    for (int c = 0; c < 4; c++) {
      if (sens > 0) {
        forme[l][c] = temp[3 - c][l];
      } else {
        forme[l][c] = temp[c][3 - l];
      }
    }
  }
}

void ISR_encodeur()
{
  bool valeurCHB = isBitSet(PINE, ENC_CHB); // lire l'état du channel B

  // Déterminer le sens de rotation
  if (!valeurCHB)
  {
    encoderVal++;
    //Attention à ne pas mettre de Serial dans une ISR en pratique
    //on peut le faire avec parcimonie pour du debug
    //Serial.println("Sens horaire"); 
  }
  else
  {
    encoderVal--;
  }
}

void viderTerrain() {
  for (int ligne = 0; ligne < LIGNES; ligne++) {
    for (int colonne = 0; colonne < COLONNES; colonne++) {
      terrain[ligne][colonne] = 0;
    }
  }
  toutRedessiner = true;
}

void nouvellePartie() {
  viderTerrain();
  dernierTemps = millis();
  noInterrupts();
  dernierEncodeur = encoderVal;
  interrupts();

  
  randomSeed(analogRead(A0) + analogRead(A1) + millis());
  nouvellePiece();

  matrix.fillScreen(matrix.Color333(0, 0, 0));
  etatDuJeu = JEU;
  delay(500);
}

void etatDebut() {
  matrix.setTextSize(2);
  matrix.setTextColor(matrix.Color333(7, 0, 0));
  matrix.setCursor(4, 4);
  matrix.print("TE");
  matrix.setTextColor(matrix.Color333(7, 4, 0));
  matrix.setCursor(4, 20);
  matrix.print("TR");
  matrix.setTextColor(matrix.Color333(0, 7, 0));
  matrix.setCursor(4, 36);
  matrix.print("IS");

  matrix.setTextSize(1);
  matrix.setTextColor(matrix.Color333(7, 7, 7));
  matrix.setCursor(1, 54);
  matrix.print("JOUER");

  if (isBitSet(PING, PG5) == 0) {
    nouvellePartie();
  }
}

void etatJeu() {
  static bool dernierGauche = true;
  static bool dernierBas = true;
  static bool dernierHaut = true;

  bool Gauche = isBitSet(PINC, BTN_GAUCHE);
  bool Bas = isBitSet(PINC, BTN_BAS);
  bool Haut = isBitSet(PINC, BTN_HAUT);

  bool bouge = toutRedessiner;

  if (Haut == 0 && dernierHaut == 1) {
    dessinerPiece(NOIR);
    deplacerPiece('G');
    bouge = true;
  }
  if (Gauche == 0 && dernierGauche == 1) {
    dessinerPiece(NOIR);
    deplacerPiece('B');
    chute();
    bouge = true;
  }
  if (Bas == 0 && dernierBas == 1) {
    dessinerPiece(NOIR);
    deplacerPiece('D');
    bouge = true;
  }

  if (millis() - dernierTemps >= vitesse) {
    dernierTemps = millis();
    dessinerPiece(NOIR);
    deplacerPiece('B');
    bouge = true;
  }

dernierGauche = Gauche;
dernierBas = Bas;
dernierHaut = Haut;

  noInterrupts();
  long encodeur = encoderVal;
  interrupts();
 
  if (encodeur > dernierEncodeur) {
    dessinerPiece(NOIR);
    tournerPiece(1);
    bouge = true;
  } else if (encodeur < dernierEncodeur) {
    dessinerPiece(NOIR);
    tournerPiece(-1);
    bouge = true;
  }
  dernierEncodeur = encodeur;
  
  if (bouge) {
    dessinerPiece(NOIR);
    dessinerTerrain();
    dessinerPiece(BLANC);
  }

  toutRedessiner = false;
}

int lireChoix(int nbChoix) {
  long valeur = analogRead(POTENTIOMETRE);
  return valeur * nbChoix / 1024;
}

void dessinerChoixFin() {
  uint16_t blanc = matrix.Color333(7, 7, 7);
  uint16_t noir = matrix.Color333(0, 0, 0);

  for (int i = 0; i < NB_CHOIX_FIN; i++) {
    if (i == choixFin) {
      matrix.drawRect(0, 39 + i * 12, 32, 11, blanc);
    } else {
      matrix.drawRect(0, 39 + i * 12, 32, 11, noir);
    }
  }
}

void etatPerdu() {
  if (!finAffichee) {
    matrix.fillScreen(matrix.Color333(0, 0, 0));

    matrix.setTextSize(1);
    matrix.setTextColor(matrix.Color333(0, 0, 7));
    matrix.setCursor(4, 2);
    matrix.print("GAME");
    matrix.setCursor(4, 11);
    matrix.print("OVER");

    matrix.setCursor(1, 41);
    matrix.print("JOUER");
    matrix.setCursor(4, 53);
    matrix.print("MENU");

    choixFin = lireChoix(NB_CHOIX_FIN);
    dessinerChoixFin();
    finAffichee = true;
  }
  
  int nouveauChoix = lireChoix(NB_CHOIX_FIN);
  if (nouveauChoix != choixFin) {
    choixFin = nouveauChoix;
    dessinerChoixFin();
  }

  if (isBitSet(PING, PG5) == 0) {
    switch (choixFin) {
      case 0:
        nouvellePartie();
        break;

      case 1:
        matrix.fillScreen(matrix.Color333(0, 0, 0));
        etatDuJeu = DEBUT;
        delay(500);
        break;
    }
  }
}


void setup() {
    Serial.begin(9600);
    matrix.begin();
    matrix.setRotation(1);
    matrix.fillScreen(matrix.Color333(0, 0, 0));
    matrix.setTextColor(matrix.Color333(7, 7, 7));
    matrix.setTextSize(1);
    
    randomSeed(analogRead(A0) + analogRead(A1) + millis());
    nouvellePiece();
    
    DDRG = setBitM(DDRG, B00000111); // Configure les broches de la DEL1 RVB comme sorties
    DDRL = setBitM(DDRL, B11111100); // Configure les broches de la DEL2 et DEL3 RVB comme sorties
    DDRC = clearBitM(DDRC,B11111110);// Configure les broches des boutons-poussoirs comme entrées
    PORTC = setBitM(PORTC,B11111110);// Active les résistances de pullups des broches des boutons-poussoirs
    DDRG = clearBitM(DDRG,B00100000);
    PORTG = setBitM(PORTG,B00100000);// Active les résistances de pullups de la broches de l'encodeur
    DDRE &= ~(1 << ENC_CHA); // configure ENC_CHA comme entrée
    DDRE &= ~(1 << ENC_CHB); // configure ENC_CHB comme entrée

    // Ici on attache une interruption sur le channel A de l'encodeur
    // L'interruption se déclenche sur le front montant (RISING)
    // ici on utilise le numéro d'interruption Arduino correspondant à la pin 3
    // soit l'interruption 1.
    attachInterrupt(1, ISR_encodeur, RISING);
    Serial.println(" mode actuel: TITRE "); // affichage du mode des le début 
}

void loop() {
  switch (etatDuJeu) {
    case DEBUT:
      etatDebut();
      break;

    case JEU:
      etatJeu();
      break;

    case PERDU:
      etatPerdu();
      break;
  }
}