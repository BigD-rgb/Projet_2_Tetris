#include <Arduino.h>
#include <defines_matrice.h>
#include <bits_manip.h>
#include <ClasseTetromino.h>
#include <EEPROM.h>

volatile long encoderVal = 0; // valeur de l'encodeur
volatile unsigned long compteurMs = 0; // le Timer4 ajoute 1 ici toutes les millisecondes
long dernierEncodeur = 0; // valeur de l'encodeur a la derniere lecture dans la partie

// Les 3 etats du jeu : le titre (debut), la partie (milieu) et le game over (fin)
enum Etats
{
  DEBUT,
  JEU,
  PERDU
};
Etats etatDuJeu = DEBUT;


#define POTENTIOMETRE A6
#define NB_CHOIX_FIN 2 // les deux choix de l'ecran de game over : 0 = JOUER (rejouer), 1 = MENU (retour au titre)
int choixFin = 0;
bool finAffichee = false; // true quand l'ecran de game over est deja dessine
bool toutRedessiner = true; // Si c'est true, on efface tout l'ecran et on redessine le terrain. Sinon on bouge seulement la piece

// Chaque case du terrain = un bloc de 2x2 pixels
#define COLONNES 15 // 15 blocs x 2 pixels + 2 murs = 32 pixels (toute la largeur)
#define LIGNES 24
#define TERRAIN_X 1 // position du terrain sur l'ecran (en pixels)
#define TERRAIN_Y 15 // les 14 pixels du haut sont libres pour le score


int terrain[LIGNES][COLONNES]; 

long score = 0;
long scoreAffiche = -1;   // le score qui est actuellement dessine sur l'ecran
int lignesTotal = 0;      // nombre de lignes effacees depuis le debut
int niveau = 1;           // +1 niveau toutes les 10 lignes

#define ADRESSE_RECORD 0   // le meilleur score est sauvegarde a l'adresse 0 de l'EEPROM
long meilleurScore = 0;

// ----- Le code de triche -----
// Sur l'ecran titre, appuyer sur le bouton A de la matrice l'active ou le desactive
// si actif , la piece tombe lentement (1 seconde) et le score n'est pas sauvegarde
bool triche = false;

// Les chiffres 0 a 9 en petit (3 pixels de large, 5 de haut).
// Chaque nombre = une ligne du chiffre, en binaire (ex: 5 = 101 = pixel, vide, pixel)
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

// La piece qui tombe et sa position (en blocs, pas en pixels)
Tetromino piece;
int pieceX ;
int pieceY ;
int dernierChoix = -1; // pour ne pas avoir deux fois la meme piece de suite

unsigned long vitesse = 500; // temps entre chaque descente (ms)
unsigned long dernierTemps = 0;

// Les couleurs (rouge, vert, bleu de 0 a 7)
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
  {0, 7, 7}, // I  cyan
  {7, 7, 0}, // O  jaune
  {7, 0, 7}, // T  violet
  {7, 4, 0}, // L  orange
  {0, 7, 0}, // J  bleu
  {7, 0, 0}, // Z  rouge
  {0, 0, 7}, // S  vert
  {7, 7, 7}  // blanc
};

// Dessine un pixel de la matrice avec la couleur donnee (0 a 8)
void setPixel(int x, int y, int couleur) {
  matrix.drawPixel(x, y, matrix.Color333(couleurs[couleur][0], couleurs[couleur][1], couleurs[couleur][2]));
}

// Dessine un bloc de 2x2 pixels a la case (colonne, ligne) du terrain
void dessinerBloc(int colonne, int ligne, int couleur) {
  int x = TERRAIN_X + colonne * 2;
  int y = TERRAIN_Y + ligne * 2;

  setPixel(x,     y,     couleur);
  setPixel(x + 1, y,     couleur);
  setPixel(x,     y + 1, couleur);
  setPixel(x + 1, y + 1, couleur);
}

// Pour effacer la piece on la dessine en noir (couleur = NOIR)
void dessinerPiece(int couleur) {
  for (int ligne = 0; ligne < 4; ligne++) {
    for (int colonne = 0; colonne < 4; colonne++) {
      if (piece.getCase(ligne, colonne) == 1) {
        dessinerBloc(pieceX + colonne, pieceY + ligne, couleur);
      }
    }
  }
}

// Dessine les murs, le toit, le plancher et les blocs deja poses
void dessinerTerrain() {
    // murs de gauche et de droite
    for (int y = TERRAIN_Y - 1; y <= TERRAIN_Y + (LIGNES * 2); y++) {
        setPixel(TERRAIN_X - 1, y, BLANC);
        setPixel(TERRAIN_X + (COLONNES * 2), y, BLANC);
    }
    // toit et plancher
    for (int x = TERRAIN_X - 1; x <= TERRAIN_X + (COLONNES * 2); x++) {
        setPixel(x, TERRAIN_Y - 1, BLANC);
        setPixel(x, TERRAIN_Y + (LIGNES * 2), BLANC);
    }
    // blocs poses
    for (int ligne = 0; ligne < LIGNES; ligne++) {
        for (int colonne = 0; colonne < COLONNES; colonne++) {
            if (terrain[ligne][colonne] != NOIR) {
                dessinerBloc(colonne, ligne, terrain[ligne][colonne]);
            }
        }
    }
}

// Affiche un nombre (score ou meilleur score) a gauche, avec le haut des chiffres
// a la hauteur y (6 chiffres, avec des zeros devant)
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

// Retourne true si la piece ne peut pas etre placee a (x, y)
bool verifierCollision(int x, int y) {
  for (int ligne = 0; ligne < 4; ligne++) {
    for (int colonne = 0; colonne < 4; colonne++) {
      if (piece.getCase(ligne, colonne) == 0) {
        continue; // pas de bloc ici, on passe
      }
        int caseX = x + colonne;
        int caseY = y + ligne;
      
      // murs ou plancher
      if (caseX < 0 || caseX >= COLONNES || caseY >= LIGNES) {
        return true;
      }
      // bloc deja pose (caseY < 0 = au dessus du terrain, on ne regarde pas)
      if (caseY >= 0 && terrain[caseY][caseX] != 0) {
        return true;
      }
    }
  }
  return false;
}

// Tire une piece au hasard et la place en haut au centre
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
    
    // Si la piece touche deja quelque chose, le terrain est plein : game over
    if (verifierCollision(pieceX, pieceY)) {
    etatDuJeu = PERDU;
    finAffichee = false; // l'ecran de game over doit etre dessine
  }
}

// Points pour les lignes effacees , multiplies par le niveau :
// 1 ligne = 100, 2 = 300, 3 = 500, 4 (un "Tetris") = 800
void ajouterPoints(int nbLignes) {
  switch (nbLignes) { // score selon le nombre de lignes effacees
    case 1: score += 100 * niveau; break; // 1 ligne
    case 2: score += 300 * niveau; break; // 2 lignes
    case 3: score += 500 * niveau; break; // 3 lignes
    case 4: score += 800 * niveau; break; // 4 lignes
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

// Enleve les lignes pleines et fait descendre tout ce qui est au dessus
void effacerLignes() {
  int ligne = LIGNES - 1; // on part du bas
  int nbLignes = 0; // combien de lignes on a effacees d'un coup

  while (ligne >= 0) {
    bool pleine = true;
    for (int colonne = 0; colonne < COLONNES; colonne++) {
      if (terrain[ligne][colonne] == 0) {
        pleine = false;
      }
    }

    if (pleine) {
      // on copie chaque ligne du dessus vers le bas
      for (int l = ligne; l > 0; l--) {
        for (int colonne = 0; colonne < COLONNES; colonne++) {
          terrain[l][colonne] = terrain[l - 1][colonne];
        }
      }
      // la premiere ligne devient vide
      for (int colonne = 0; colonne < COLONNES; colonne++) {
        terrain[0][colonne] = 0;
      }
      toutRedessiner = true;
      nbLignes++;
      // on ne change pas de ligne : celle qui vient de descendre peut etre pleine aussi
    } else {
      ligne--;
    }
  }

  if (nbLignes > 0) {
    ajouterPoints(nbLignes);
  }
}

// Colle la piece dans le terrain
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

// direction : 'G' gauche, 'D' droite, 'B' bas
void deplacerPiece(char direction) {
    dessinerPiece(NOIR); // on efface avant de bouger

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
        // elle ne peut plus descendre : on la redessine (elle venait d'etre
        // effacee), on la pose et on prend une nouvelle piece
        dessinerPiece(piece.getCouleur());
        fixerPiece();
        nouvellePiece();
      }
      break;
  }
}

// Descend la piece jusqu'au fond d'un coup
void chute() {
  dessinerPiece(NOIR);
  while (!verifierCollision(pieceX, pieceY + 1)) {
    pieceY++;
    score += 2; // 2 points par case
  }
  deplacerPiece('B');
}

// sens : 1 = horaire, -1 = anti-horaire
void tournerPiece(int sens) {
  dessinerPiece(NOIR);
  piece.tourne(sens);
  if (verifierCollision(pieceX, pieceY)) {
    piece.tourne(-sens); // ca ne rentre pas, on annule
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

// S'execute automatiquement toutes les 1 ms (voir setup)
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

// Remet tout a zero et commence une nouvelle partie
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
  dernierEncodeur = encoderVal; // sinon la piece tournerait avec ce qu'on a tourne avant
  interrupts();

  // La graine change a chaque partie (millis() depend du moment ou on appuie)
  randomSeed(analogRead(A0) + analogRead(A1) + millis());
  nouvellePiece();

  matrix.fillScreen(matrix.Color333(0, 0, 0));
  etatDuJeu = JEU;
  delay(500); // pour ne pas compter l'appui sur le bouton comme autre chose
}

// DEBUT : l'ecran titre. On attend que le joueur appuie sur le bouton de l'encodeur.
void etatDebut() {
  // Le titre en 3 lignes de grosses lettres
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

  if (boutonA == 0 && dernierA == 1) { //si le bouton est appuye on change l'etat de la triche
    triche = !triche;
    if (triche) {
      Serial.println("Triche activee");
    } else {
      Serial.println("Triche desactivee");
    }
    delay(50); // petite pause pour eviter de compter deux fois le meme appui
  }
  dernierA = boutonA;

  //si le bouton de l'encodeur est appuye, on commence une nouvelle partie
  if (isBitSet(PING, PG5) == 0) {
    nouvellePartie();
  }
}

// JEU : la partie
void etatJeu() {
  // etat precedent des boutons, pour detecter seulement le moment ou on appuie
  // (le bouton DROITE n'est pas utilise)
  static bool dernierGauche = true;
  static bool dernierBas = true;
  static bool dernierHaut = true;

  bool Gauche = isBitSet(PINC, BTN_GAUCHE);
  bool Bas = isBitSet(PINC, BTN_BAS);
  bool Haut = isBitSet(PINC, BTN_HAUT);

  bool bouge = toutRedessiner; // true = il faut mettre l'affichage a jour

  // L'ecran est tourne : le bouton HAUT va a gauche et le bouton BAS va a droite
  if (Haut == 0 && dernierHaut == 1) {
    deplacerPiece('G');
    bouge = true;
  }
  // Le bouton GAUCHE fait tomber la piece d'un coup
  if (Gauche == 0 && dernierGauche == 1) {
    deplacerPiece('B');
    chute();
    bouge = true;
  }
  if (Bas == 0 && dernierBas == 1) {
    deplacerPiece('D');
    bouge = true;
  }

  // Gravite : la piece descend toute seule (on utilise le compteur du Timer4)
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

  // Encodeur : on copie la valeur sans interruption pour ne pas la lire a moitie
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
  
  // Mise a jour de l'ecran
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

// Lit le potentiometre et retourne un choix de 0 a nbChoix - 1
// (on coupe les 1024 valeurs possibles en nbChoix parties egales)
int lireChoix(int nbChoix) {
  long valeur = analogRead(POTENTIOMETRE);
  return valeur * nbChoix / 1024;
}

// Dessine un cadre vert autour du choix du joueur (et enleve les autres cadres)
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

// PERDU : game over. Le joueur choisit avec le potentiometre : JOUER (rejouer) ou MENU (titre).
// Le bouton de l'encodeur confirme le choix.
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

  // Bouton de l'encodeur : on confirme le choix
  if (isBitSet(PING, PG5) == 0) {
    switch (choixFin) {
      case 0:
        nouvellePartie();
        break;

      case 1: // MENU
        matrix.fillScreen(matrix.Color333(0, 0, 0));
        etatDuJeu = DEBUT;
        delay(500); // sinon l'appui demarre aussi une partie sur le titre
        break;
    }
  }
}


void setup() {
    Serial.begin(9600);
    matrix.begin();
    matrix.setRotation(1); // met l'ecran envertical
    matrix.fillScreen(matrix.Color333(0, 0, 0));
    matrix.setTextColor(matrix.Color333(7, 7, 7));
    matrix.setTextSize(1);
    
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