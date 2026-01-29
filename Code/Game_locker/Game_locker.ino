#include <WiFi.h>
#include <ThingSpeak.h>
#include <EEPROM.h>

/* ---------- WiFi & ThingSpeak ---------- */
const char* ssid = "YOUR_WIFI_NAME";
const char* password = "YOUR_WIFI_PASSWORD";
unsigned long channelID = 0000000;      // Your ThingSpeak Channel ID
const char* apiKey = "YOUR_THINGSPEAK_API_KEY";
WiFiClient client;

/* ---------- Pins ---------- */
const int redLED = 5;
const int greenLED = 6;
const int buzzer = 7;
const int VRx = A0;
const int VRy = A1;

/* ---------- Game Variables ---------- */
String playerName = "";
bool nameEntered = false;
bool gameUnlocked = false;

int score = 0;
int bestScore = 0;
int lives = 3;

/* ---------- Joystick Pattern ---------- */
char correctPattern[4] = {'U', 'R', 'D', 'L'};
char userPattern[4];
int inputIndex = 0;

/* ---------- Maze ---------- */
char maze[10][10];
int playerX = 1;
int playerY = 1;

/* ---------- Function Prototypes ---------- */
char getDirection();
bool checkPattern();
void generateRandomMaze();
void drawMaze();
bool inBounds(int x, int y);
void playMazeGame();
void sendToThingSpeak();

/* ---------- Setup ---------- */
void setup() {
  Serial.begin(9600);

  pinMode(redLED, OUTPUT);
  pinMode(greenLED, OUTPUT);
  pinMode(buzzer, OUTPUT);

  EEPROM.begin(64);
  bestScore = EEPROM.read(0);

  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi Connected");

  ThingSpeak.begin(client);

  Serial.println("Welcome to Secure Game Locker");
  Serial.println("Enter your name:");
}

/* ---------- Loop ---------- */
void loop() {

  /* ---- Name Entry ---- */
  if (!nameEntered) {
    if (Serial.available()) {
      playerName = Serial.readStringUntil('\n');
      playerName.trim();
      nameEntered = true;

      Serial.println("Welcome " + playerName);
      Serial.println("Enter unlock pattern: U R D L");
    }
    return;
  }

  /* ---- Unlock System ---- */
  if (!gameUnlocked) {
    char dir = getDirection();

    if (dir != 'C') {
      userPattern[inputIndex++] = dir;
      Serial.println(dir);
      delay(800);
    }

    if (inputIndex == 4) {
      if (checkPattern()) {
        Serial.println("Unlocked!");
        digitalWrite(greenLED, HIGH);
        tone(buzzer, 1000, 300);
        delay(2000);
        digitalWrite(greenLED, LOW);

        gameUnlocked = true;
        generateRandomMaze();
        drawMaze();
        sendToThingSpeak();
      } else {
        Serial.println("Wrong Pattern");
        digitalWrite(redLED, HIGH);
        tone(buzzer, 200, 500);
        delay(2000);
        digitalWrite(redLED, LOW);
      }
      inputIndex = 0;
    }
    return;
  }

  /* ---- Maze Game ---- */
  playMazeGame();
}

/* ---------- Functions ---------- */

bool checkPattern() {
  for (int i = 0; i < 4; i++) {
    if (userPattern[i] != correctPattern[i]) {
      return false;
    }
  }
  return true;
}

char getDirection() {
  int x = analogRead(VRx);
  int y = analogRead(VRy);

  if (x < 300) return 'L';
  if (x > 700) return 'R';
  if (y < 300) return 'U';
  if (y > 700) return 'D';
  return 'C';
}

void generateRandomMaze() {
  for (int i = 0; i < 10; i++) {
    for (int j = 0; j < 10; j++) {
      if (i == 0 || j == 0 || i == 9 || j == 9)
        maze[i][j] = '#';
      else
        maze[i][j] = (random(0, 2) == 0) ? ' ' : '#';
    }
  }

  playerX = 1;
  playerY = 1;
  maze[playerX][playerY] = 'P';
  maze[9][9] = 'E';
}

void drawMaze() {
  Serial.println("Maze:");
  for (int i = 0; i < 10; i++) {
    for (int j = 0; j < 10; j++) {
      Serial.print(maze[i][j]);
    }
    Serial.println();
  }
}

bool inBounds(int x, int y) {
  return x > 0 && x < 10 && y > 0 && y < 10;
}

void playMazeGame() {
  char dir = getDirection();
  int newX = playerX;
  int newY = playerY;

  if (dir == 'U') newX--;
  if (dir == 'D') newX++;
  if (dir == 'L') newY--;
  if (dir == 'R') newY++;

  if (dir != 'C' && inBounds(newX, newY)) {
    if (maze[newX][newY] == ' ' || maze[newX][newY] == 'E') {
      score += 10;
      maze[playerX][playerY] = ' ';
      playerX = newX;
      playerY = newY;
      maze[playerX][playerY] = 'P';

      if (score > bestScore) {
        bestScore = score;
        EEPROM.write(0, bestScore);
        EEPROM.commit();
      }

      drawMaze();
      sendToThingSpeak();

      if (maze[playerX][playerY] == 'E') {
        Serial.println("You Win!");
        tone(buzzer, 1500, 500);
        while (true);
      }
    } else {
      score -= 5;
      lives--;
      tone(buzzer, 300, 300);
      sendToThingSpeak();

      if (lives == 0) {
        Serial.println("Game Over");
        while (true);
      }
    }
  }
}

void sendToThingSpeak() {
  ThingSpeak.setField(1, score);
  ThingSpeak.setField(2, lives);
  ThingSpeak.setField(3, bestScore);
  ThingSpeak.setField(4, gameUnlocked ? 1 : 0);
  ThingSpeak.writeFields(channelID, apiKey);
}

