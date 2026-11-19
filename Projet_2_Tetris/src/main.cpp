#include <Arduino.h>
#include <defines_matrice.h>
#include <bits_manip.h>

volatile long encoderVal = 0; // valeur de l'encodeur
int currentX = 16;
int currentY = 8;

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



int (*forme)[4] = formeI;

void setPixel(int x, int y, int color) {

  int physX = 31 - y;
  int physY = x;
  
  matrix.drawPixel(physX, physY, color ? matrix.Color333(7, 7, 7) : matrix.Color333(0, 0, 0));
}

void dessinepiece() {
    for (int row = 0; row < 4; row++) {
        for (int col = 0; col < 4; col++) {
            
            
            if (forme[row][col] == 1) {
                
                
                int pixelX = currentX + (col * 2);
                int pixelY = currentY + (row * 2);
                
                
                setPixel(pixelX,     pixelY,     1);
                setPixel(pixelX + 1, pixelY,     1);
                setPixel(pixelX,     pixelY + 1, 1);
                setPixel(pixelX + 1, pixelY + 1, 1);
            }
        }
    }
}

void deplacePiece(char direction) {
    if (direction == 'G') { // Gauche
        currentX--;
    }
    else if (direction == 'D') { // Droite
        currentX++;
    }
    else if (direction == 'B') { // Bas
        currentY++;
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

void setup() {
    Serial.begin(9600);
    matrix.begin();
    matrix.fillScreen(matrix.Color333(0, 0, 0));
    matrix.setTextColor(matrix.Color333(7, 7, 7));
    matrix.setTextSize(1);
    
    randomSeed(analogRead(A0) + analogRead(A1) + millis());
    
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
static bool lastGauche = true;
static bool lastDroite = true;
static bool lastBas = true;
static bool lastHaut = true;

bool currentGauche = isBitSet(PINC, BTN_GAUCHE);
bool currentDroite = isBitSet(PINC, BTN_DROITE);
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
lastDroite = currentDroite;
lastBas = currentBas;
lastHaut = currentHaut;

  static long lastEncoderVal = 0;
 
  noInterrupts();
  long currentEncoderVal = encoderVal;
  interrupts();
 
  if (currentEncoderVal != lastEncoderVal) {
    if (currentEncoderVal > lastEncoderVal) {
      tournePiece(1); 
    } else {
      tournePiece(-1);
    }
    lastEncoderVal = currentEncoderVal;
    moved = true;
  }

if (moved) {
  matrix.fillScreen(matrix.Color333(0, 0, 0));
  dessinepiece();
}
}