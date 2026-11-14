//the learning Garden Code
//this code is being used to help create a physical interactive Garden 
//It is intended to be used in a high needs class room with non-verbal or low verbal autistic kids
#include <SPI.h>
#include <MFRC522.h>
#include <Adafruit_NeoPixel.h>
#include <DFRobotDFPlayerMini.h>
#include <Servo.h>

// RFID reader pins (Arduino Mega)
#define RST_PIN 5
#define SS_PIN  53

// LED ring
#define LED_PIN     6
#define LED_COUNT   16
#define BRIGHTNESS  5     // 0-255, kept low for students


//sound constants
const int YELLOW_SOUND = 1;
const int BLUE_SOUND = 2;
const int RED_SOUND = 3;
const int PURPLE_SOUND = 4;
const int ORANGE_SOUND = 5;

//color constants 
const uint32_t YELLOW = 0xFFFF4D;
const uint32_t BLUE = 0x0000FF;
const uint32_t RED = 0xFF0000;
const uint32_t PURPLE = 0x8000FF;
const uint32_t ORANGE = 0xFF3C00;

//setting up a Token structure
struct Token {
  byte id[4];
  uint32_t color;
  int sound;
};

//creating contstant Token for easier long term reusability.
// const Token is saying that we are using the struct Tokens shape. 
const Token tokens[] = {
  {{0x6E, 0x1C, 0xD7, 0x06}, YELLOW, YELLOW_SOUND},
  {{0x3D, 0x7C, 0xD7, 0x06}, BLUE, BLUE_SOUND},
  {{0xE9, 0xFF, 0xF9, 0x06}, RED, RED_SOUND},
  {{0x25, 0x33, 0xD8, 0x06}, PURPLE, PURPLE_SOUND},
  {{0x00, 0x00, 0x00, 0x00}, ORANGE, ORANGE_SOUND}
};

const int TOKEN_COUNT = sizeof(tokens) / sizeof(tokens[0]);

//RFID anteena ids listed with intended color
//old code keeping just incase for now
// byte yellow[] = {0x6E, 0x1C, 0xD7, 0x06};

//getting the audio player
DFRobotDFPlayerMini player;
//gettning the servo
Servo flower;

//setting up a timer so that the servo loop will not run into issues with delay

unsigned long lightOnAt = 0;
bool lightOn = false;
const unsigned long LIGHT_TIME_MS = 2000;  // how long the ring stays lit

//for flower shake
unsigned long lastWiggle = 0;
bool wiggleLeft = false;
const unsigned long WIGGLE_MS = 150;   // time between wiggles

MFRC522 reader(SS_PIN, RST_PIN);
Adafruit_NeoPixel ring(LED_COUNT, LED_PIN, NEO_GRB + NEO_KHZ800);

void setup() {
  Serial.begin(9600);
  SPI.begin();
  reader.PCD_Init();
  reader.PCD_SetAntennaGain(reader.RxGain_max);  

  ring.begin();
  ring.setBrightness(BRIGHTNESS);
  ring.clear();
  ring.show();

  Serial1.begin(9600);
  player.begin(Serial1, false, true);
  player.volume(20);

  flower.attach(9);
  flower.write(90);

  Serial.println("Ready. Place your flower.");
}

//this function prints the tag id for use in the code.
void printTagId(){
    // Print the card's ID so you can write it down
  Serial.print("Card UID:");
  for (byte i = 0; i < reader.uid.size; i++) {
    Serial.print(reader.uid.uidByte[i] < 0x10 ? " 0" : " ");
    Serial.print(reader.uid.uidByte[i], HEX);
  }
  Serial.println();
}

int findToken(byte* uid){

  for(int i = 0; i < TOKEN_COUNT; i++){
    if(memcmp(uid, tokens[i].id, 4) == 0){
      return i; //a real row number. Currently 0-4
    }
  }

  return -1; //checked every row none matched. 

}

void readAndReact() {

  // Wait until a new card is on the reader
  // returning information about the card
  if (!reader.PICC_IsNewCardPresent()) return;
  if (!reader.PICC_ReadCardSerial()) return;

  printTagId();

  int match = findToken(reader.uid.uidByte);
  if(match != -1){
    startReaction(match);
  }
  // Put the card to sleep so one tap gives one reaction
  reader.PICC_HaltA();
}

void startReaction(int match){

  ring.fill(tokens[match].color);
  ring.show();
  player.play(tokens[match].sound);
  lightOnAt = millis();
  lightOn = true;
  flower.write(150);

}

//move flower has its own function because it 
//has to move many times over to get the correct effect
void moveFlower(){
    if (lightOn && millis() - lastWiggle >= WIGGLE_MS) {
    lastWiggle = millis();
    wiggleLeft = !wiggleLeft;              // flip left/right
    flower.write(wiggleLeft ? 70 : 110);   // small shake around 90
  }
}

void checkAndClear(){

    if (lightOn && millis() - lightOnAt >= LIGHT_TIME_MS) {
    ring.clear();
    ring.show();
    lightOn = false;
    flower.write(90);
  }

}
void loop() {

  checkAndClear();

  readAndReact();

  moveFlower();

}
