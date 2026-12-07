#include <Arduino.h>
#include <defines_matrice.h>
#include <bits_manip.h>

volatile long encoderVal = 0; // valeur de l'encodeur

enum Etats
{
  DEBUT,
  JEU,
  PERDU
};
Etats etatDuJeu = DEBUT;

#define COLONNES 15
#define LIGNES 24
#define TERRAIN_X 1
#define TERRAIN_Y 15

int terrain[LIGNES][COLONNES]; 

int currentX = COLONNES / 2 - 2;
int currentY = 0;

unsigned long gravitySpeed = 500;
unsigned long lastGravityTime = 0;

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

void dessinepiece(int couleur) {
    for (int row = 0; row < 4; row++) {
        for (int col = 0; col < 4; col++) {
            if (forme[row][col] == 1) {
                dessinerBloc(currentX + col, currentY + row, couleur);
            }
        }
    }
}

void dessineTerrain() {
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

bool collision(int posX, int posY) {
    for (int row = 0; row < 4; row++) {
        for (int col = 0; col < 4; col++) {
            if (forme[row][col] == 1) {
                int x = posX + col;
                int y = posY + row;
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

    for (int r = 0; r < 4; r++) {
      for (int c = 0; c < 4; c++) {
        forme[r][c] = modele[r][c];
      }
    }
    currentX = COLONNES / 2 - 2;
    currentY = 0;
}

void fixePiece() {
  for (int row = 0; row < 4; row++) {
    for (int col = 0; col < 4; col++) {
      if (forme[row][col] == 1) {
        int x = currentX + col;
        int y = currentY + row;
        if (y >= 0 && y < LIGNES && x >= 0 && x < COLONNES) {
          terrain[y][x] = VERT;
        }
      }
    }
  }

  currentX = COLONNES / 2 - 2;
  currentY = 0;
}

void deplacePiece(char direction) {
    if (direction == 'G') { // Gauche
        if (!collision(currentX - 1, currentY)) {
            currentX--;
        }
    }
    else if (direction == 'D') { // Droite
        if (!collision(currentX + 1, currentY)) {
            currentX++;
        }
    }
    else if (direction == 'B') { // Bas
        if (!collision(currentX, currentY + 1)) {
            currentY++;
        }
        else {
            
            fixePiece();
            nouvellePiece();
        }
    }
}

void tournePiece(int sens) {
  int temp[4][4];
  
  
  for (int r = 0; r < 4; r++) {
    for (int c = 0; c < 4; c++) {
      temp[r][c] = forme[r][c];
    }
  }
 
  
  for (int r = 0; r < 4; r++) {
    for (int c = 0; c < 4; c++) {
      if (sens > 0) {
        forme[r][c] = temp[3 - c][r];
      } else {
        forme[r][c] = temp[c][3 - r];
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
    //Serial.println("Sens anti-horaire");
  }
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
    etatDuJeu = JEU;
  }
}

void etatJeu() {
  static bool lastGauche = true;
  static bool lastBas = true;
  static bool lastHaut = true;

  bool currentGauche = isBitSet(PINC, BTN_GAUCHE);
  bool currentBas = isBitSet(PINC, BTN_BAS);
  bool currentHaut = isBitSet(PINC, BTN_HAUT);

  bool moved = false;

  if (currentHaut == 0 && lastHaut == 1) {
    deplacePiece('G');
    moved = true;
  }
  if (currentGauche == 0 && lastGauche == 1) {
    deplacePiece('B');
    moved = true;
  }
  if (currentBas == 0 && lastBas == 1) {
    deplacePiece('D');
    moved = true;
  }

  if (millis() - lastGravityTime >= gravitySpeed){
    lastGravityTime = millis();
    deplacePiece('B');
    moved = true;
  }

lastGauche = currentGauche;
lastBas = currentBas;
lastHaut = currentHaut;

  static long lastEncoderVal = 0;
 
  noInterrupts();
  long currentEncoderVal = encoderVal;
  interrupts();
 
  if (currentEncoderVal != lastEncoderVal) {
    if (currentEncoderVal > lastEncoderVal) {
      tournePiece(1);
      if (collision(currentX, currentY)) {
        tournePiece(-1);
      }
    } else {
      tournePiece(-1);
      if (collision(currentX, currentY)) {
        tournePiece(1);
      }
    }
    lastEncoderVal = currentEncoderVal;
    moved = true;
  }

  if (moved) {
    matrix.fillScreen(matrix.Color333(0, 0, 0));
    dessineTerrain();
    dessinepiece(BLANC);
  }
}

void etatPerdu() {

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