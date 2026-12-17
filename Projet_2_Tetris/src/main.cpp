#include <Arduino.h>
#include <defines_matrice.h>
#include <bits_manip.h>
#include <ClasseTetromino.h>
#include <EEPROM.h>

volatile long encoderVal = 0; // valeur de l'encodeur
volatile unsigned long compteurMs = 0;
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

long score = 0;
long scoreAffiche = -1;   // le score qui est actuellement dessine sur l'ecran
int lignesTotal = 0;      // nombre de lignes effacees depuis le debut
int niveau = 1;           // +1 niveau toutes les 10 lignes

#define ADRESSE_RECORD 0   // le meilleur score est sauvegarde a l'adresse 0 de l'EEPROM
long meilleurScore = 0;

bool triche = false;

int chiffres[10][5] = { 
  {7, 5, 5, 5, 7},   // 0
  {2, 6, 2, 2, 7},   // 1
  {7, 1, 7, 4, 7},   // 2
  {7, 1, 7, 1, 7},   // 3
  {5, 5, 7, 1, 1},   // 4
  {7, 4, 7, 1, 7},   // 5
  {7, 4, 7, 5, 7},   // 6
  {7, 1, 1, 1, 1},   // 7
  {7, 5, 7, 5, 7},   // 8
  {7, 5, 7, 1, 7}};  // 9

Tetromino piece;
int pieceX ;
int pieceY ;
int dernierChoix = -1;

unsigned long vitesse = 500;
unsigned long dernierTemps = 0;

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
      if (piece.getCase(ligne, colonne) == 1) {
        dessinerBloc(pieceX + colonne, pieceY + ligne, couleur);
      }
    }
  }
}

void dessinerTerrain() {
    for (int y = TERRAIN_Y - 1; y <= TERRAIN_Y + (LIGNES * 2); y++) {
        setPixel(TERRAIN_X - 1, y, BLANC);
        setPixel(TERRAIN_X + (COLONNES * 2), y, BLANC);
    }
    for (int x = TERRAIN_X - 1; x <= TERRAIN_X + (COLONNES * 2); x++) {
        setPixel(x, TERRAIN_Y - 1, BLANC);
        setPixel(x, TERRAIN_Y + (LIGNES * 2), BLANC);
    }
    for (int ligne = 0; ligne < LIGNES; ligne++) {
        for (int colonne = 0; colonne < COLONNES; colonne++) {
            if (terrain[ligne][colonne] != NOIR) {
                dessinerBloc(colonne, ligne, terrain[ligne][colonne]);
            }
        }
    }
}

void dessinerScore(long valeur, int y, int couleur) {
  long reste = valeur;

  // on dessine de droite a gauche, un chiffre a la fois
  for (int position = 5; position >= 0; position--) {
    int chiffre = reste % 10;
    reste = reste / 10;

    int x0 = 1 + position * 4; // 3 pixels de large + 1 d'espace
    for (int ligne = 0; ligne < 5; ligne++) {
      for (int colonne = 0; colonne < 3; colonne++) {
        // on regarde le bit de la colonne (la colonne 0 est le bit de gauche)
        if (chiffres[chiffre][ligne] & (4 >> colonne)) {
          setPixel(x0 + colonne, y + ligne, couleur);
        } else {
          setPixel(x0 + colonne, y + ligne, NOIR); // ca efface l'ancien chiffre
        }
      }
    }
  }
}

bool verifierCollision(int x, int y) {
  for (int ligne = 0; ligne < 4; ligne++) {
    for (int colonne = 0; colonne < 4; colonne++) {
      if (piece.getCase(ligne, colonne) == 0) {
        continue;
      }
        int caseX = x + colonne;
        int caseY = y + ligne;

      if (caseX < 0 || caseX >= COLONNES || caseY >= LIGNES) {
        return true;
      }
      if (caseY >= 0 && terrain[caseY][caseX] != 0) {
        return true;
      }
    }
  }
  return false;
}

void nouvellePiece() {
  int choix = random(7);
    while (choix == dernierChoix) {
      choix = random(7);
    }
    dernierChoix = choix;

    switch (choix) {
      case 0: piece = TetrominoI(); break;
      case 1: piece = TetrominoO(); break;
      case 2: piece = TetrominoT(); break;
      case 3: piece = TetrominoL(); break;
      case 4: piece = TetrominoJ(); break;
      case 5: piece = TetrominoZ(); break;
      case 6: piece = TetrominoS(); break;
    }

    pieceX = COLONNES / 2 - 2;
    pieceY = 0;
  
    if (verifierCollision(pieceX, pieceY)) {
    etatDuJeu = PERDU;
    finAffichee = false;
  }
}

void ajouterPoints(int nbLignes) {
  switch (nbLignes) {
    case 1: score += 100 * niveau; break;
    case 2: score += 300 * niveau; break;
    case 3: score += 500 * niveau; break;
    case 4: score += 800 * niveau; break;
  }
  if (score > 999999) {
    score = 999999; // l'affichage a seulement 6 chiffres
  }

  // niveau suivant toutes les 10 lignes, et la piece tombe plus vite
  lignesTotal += nbLignes;
  niveau = lignesTotal / 10 + 1;
  vitesse = 500 - (niveau - 1) * 40;
  if (vitesse < 100) {
    vitesse = 100; // limite de vitesse
  }
  if (triche) {
    vitesse = 1000; // avec la triche, la piece reste lente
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
      if (piece.getCase(ligne, colonne) == 1) {
        int caseY = pieceY + ligne;
        if (caseY >= 0) {
          terrain[caseY][pieceX + colonne] = piece.getCouleur();
        }
      }
    }
  }
  effacerLignes();
}

void deplacerPiece(char direction) {
    dessinerPiece(NOIR);

  switch (direction) {
    case 'G':
      if (!verifierCollision(pieceX - 1, pieceY)) {
        pieceX--;
      }
      break;

    case 'D':
      if (!verifierCollision(pieceX + 1, pieceY)) {
        pieceX++;
      }
      break;

    case 'B':
      if (!verifierCollision(pieceX, pieceY + 1)) {
        pieceY++;
      } else {
        dessinerPiece(piece.getCouleur());
        fixerPiece();
        nouvellePiece();
      }
      break;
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
  dessinerPiece(NOIR);
  piece.tourne(sens);
  if (verifierCollision(pieceX, pieceY)) {
    piece.tourne(-sens);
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

ISR(TIMER4_COMPA_vect)
{
  compteurMs++;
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
  score = 0;
  scoreAffiche = -1;
  lignesTotal = 0;
  niveau = 1;
  vitesse = 500;
  if (triche) {
    vitesse = 1000;
  }

  noInterrupts();
  dernierTemps = compteurMs;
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

  // "JOUER" devient vert quand le code de triche est active
  matrix.setTextSize(1);
  if (triche) {
    matrix.setTextColor(matrix.Color333(0, 7, 0));
  } else {
    matrix.setTextColor(matrix.Color333(7, 7, 7));
  }
  matrix.setCursor(1, 54);
  matrix.print("JOUER");

  // Bouton A : active ou desactive la triche (on regarde si on vient de l'appuyer)
  static bool dernierA = true;
  bool boutonA = isBitSet(PINC, BTN_A);

  if (boutonA == 0 && dernierA == 1) {
    triche = !triche;
    if (triche) {
      Serial.println("Triche activee");
    } else {
      Serial.println("Triche desactivee");
    }
    delay(50); // petite pause pour eviter de compter deux fois le meme appui
  }
  dernierA = boutonA;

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
    deplacerPiece('G');
    bouge = true;
  }
  if (Gauche == 0 && dernierGauche == 1) {
    deplacerPiece('B');
    chute();
    bouge = true;
  }
  if (Bas == 0 && dernierBas == 1) {
    deplacerPiece('D');
    bouge = true;
  }

  noInterrupts();
  unsigned long maintenant = compteurMs;
  interrupts();

  if (maintenant - dernierTemps >= vitesse) {
    dernierTemps = maintenant;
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
    tournerPiece(1);
    bouge = true;
  } else if (encodeur < dernierEncodeur) {
    tournerPiece(-1);
    bouge = true;
  }
  dernierEncodeur = encodeur;
  
  if (bouge) {
    if (toutRedessiner) {
      matrix.fillScreen(matrix.Color333(0, 0, 0));
      dessinerTerrain();
      dessinerScore(score, 2, BLANC);
      dessinerScore(meilleurScore, 8, JAUNE); // le meilleur score, en jaune
      scoreAffiche = score;
      toutRedessiner = false;
    }
    if (score != scoreAffiche) { // on redessine le score seulement s'il a change
      dessinerScore(score, 2, BLANC);
      scoreAffiche = score;
    }
    dessinerPiece(piece.getCouleur());
  }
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
  // On dessine l'ecran une seule fois
  if (!finAffichee) {
    // Nouveau record ? On le sauvegarde dans l'EEPROM (pas si on a triche)
    if (score > meilleurScore && !triche) {
      meilleurScore = score;
      EEPROM.put(ADRESSE_RECORD, meilleurScore);
    }

    matrix.fillScreen(matrix.Color333(0, 0, 0));

    matrix.setTextSize(1);
    matrix.setTextColor(matrix.Color333(7, 0, 0));
    matrix.setCursor(4, 1);
    matrix.print("GAME");
    matrix.setCursor(4, 10);
    matrix.print("OVER");

    matrix.setTextColor(matrix.Color333(7, 7, 7));
    matrix.setCursor(1, 18);
    matrix.print("SCORE");
    dessinerScore(score, 26, BLANC);
    dessinerScore(meilleurScore, 32, JAUNE); // le meilleur score, en jaune

    matrix.setCursor(1, 41);
    matrix.print("JOUER");
    matrix.setCursor(4, 53);
    matrix.print("MENU");

    choixFin = lireChoix(NB_CHOIX_FIN);
    dessinerChoixFin();
    finAffichee = true;
  }

  // Potentiometre : on change le cadre seulement si le choix a change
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

    // Timer4 en mode CTC : une interruption toutes les 1 ms
    // 16 MHz / prescaler 64 = 250 000 impulsions par seconde, donc 250 impulsions = 1 ms
    TCCR4A = 0;
    TCCR4B = (1 << WGM42) | (1 << CS41) | (1 << CS40); // mode CTC, prescaler 64
    OCR4A = 249;                                       // on compte de 0 a 249
    TIMSK4 = (1 << OCIE4A);                            // active l'interruption de comparaison

    // Lire le meilleur score dans l'EEPROM
    EEPROM.get(ADRESSE_RECORD, meilleurScore);
    if (meilleurScore < 0 || meilleurScore > 999999) {
      meilleurScore = 0; // une EEPROM neuve contient des 1 partout, donc pas un vrai score
    }
    
  etatDuJeu = DEBUT;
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