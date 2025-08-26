#include <Arduino.h>
#include <LedControl.h>
// #include <Wifi.h>
#include <ESP8266WiFi.h>
#include <ArduinoHTTPClient.h>
#include <EthernetClient.h>
// #include "ESP8266.h"
// #define SSID "iPhone de Linux"
// #define PASSWORD "windows10"


const int triggerPin = D5; // Final=D8;
const int echoPin = D1; // Final=D6;
const int din = D2; // Final=D1;
const int cs = D3; // Final=D2;
const int clk = D4; // Final=D3;
const int safeButton = D7;

const char *ssid = "iPhone de Linux";
const char *password = "windows10";
const char siteUrl[] = "192.168.137.1";
WiFiClient wifi;

const byte numbers[10] = { 0b1111110, 0b0110000, 0b1101101, 0b1111001, 0b0110011, 0b1011011,
0b1011111, 0b1110000, 0b1111111, 0b1110011 };

const int totalTime = 20; /* 1 minute = 120 */
int amountOfPoints = 0, timeLeft = totalTime;
int gameState = 0; // 0 = Idle, 1 = Playing, 2 = Sending Data
bool ballEntered = false, lastState = false, sendingData = false, pressed = false; 
LedControl lc = LedControl(din,clk,cs,1);

long microsecondsToCentimeters(long microseconds) {
   return microseconds / 29 / 2;
}

//bool checkButtonInput() {
//  return digitalRead(safeButton);
//}

void getUltraSonicData() {
  long duration, distance, triggerDistance = 10;
  Serial.print(analogRead(echoPin));
  digitalWrite(triggerPin, LOW);  // Added this line
  Serial.print(analogRead(echoPin));
  delayMicroseconds(2); // Added this line
  digitalWrite(triggerPin, HIGH);
  Serial.print(analogRead(echoPin));
  delayMicroseconds(10); // Added this line
  digitalWrite(triggerPin, LOW);
  Serial.println(analogRead(echoPin));
  duration = pulseIn(echoPin, HIGH);
  distance = (duration/2) / 29.1;
  if (distance >= 200 || distance <= 0){
    Serial.print("Out of range "); //. Button Input: ");
    //ballEntered = checkButtonInput();
    //Serial.println(ballEntered);
  } else {
    Serial.print(distance);
    Serial.println(" cm");
    ballEntered = distance < triggerDistance && distance > 3;
  }
}

void clockTimeLeft() {
  if (timeLeft <= 0) {
    gameState = 2;
  } else {
    timeLeft = timeLeft - 1;
  }
}

void connectToNetwork() {
  // Connection mockup
  Serial.println("Connecting to local router...");
  delay(1000);
}

void lightSegments(int v) {
  //Now print the number digit by digit 
  for (int i = 0; i <= 7; i++) {
    lc.setDigit(0,i,v%10,false);
    v = v/10;
  }
}

void setOffDisplay() {
  lightSegments(0);
}

void displayPoints() {
  lightSegments(timeLeft*10000+amountOfPoints);
}

void testComponents() {
  displayPoints();
  delay(50);
  setOffDisplay();
}

void beginGame() {
  // Mocking game start
  Serial.println("Game beginning shortly...");
  delay(500);
  Serial.println("Start!");
  displayPoints();
  lastState = true;
  gameState = 1;
}

void restartGame() {
  gameState = 0;
  amountOfPoints = 0;
  timeLeft = totalTime;
  ballEntered = false;
  lastState = false;
  sendingData = false;
  setOffDisplay();
  Serial.println("Throw the ball at the basket to begin!");
  delay(500);
}

bool checkIfPoint() {
  return ballEntered && !lastState; 
}

void sendDataToServer() {
  if (sendingData) {
    return;
  }
  HttpClient client = HttpClient(wifi, siteUrl, 3000);
  char message[100];
  sprintf(message, "points=%d", amountOfPoints);
  //client.get("/pontuacaoTemporaria");
  client.post("/pontuacaoTemporaria","application/x-www-form-urlencoded", message);
  int httpResponseCode = client.responseStatusCode();
  Serial.println(client.responseBody());
  if (httpResponseCode == 302) {
    Serial.println("Data sent!");
    sendingData = true;
    delay(2000);
    restartGame();
  } else {
    Serial.print(" HTTP Code ");
    Serial.println(httpResponseCode);
  }
}

void buttonPressed() {
  if (!pressed) {
    pressed = true;
    if (gameState == 0) {
      beginGame();
    } else if (gameState == 1) {
      amountOfPoints += 2;
    }
  }
}

void setup() {
  Serial.begin(9600);
  lc.shutdown(0,false);
  lightSegments(88888888);
  delay(3000);
  Serial.println("System ON! Loading wifi...");
  WiFi.disconnect();
  WiFi.begin(ssid,password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(1000);
    Serial.println("Connecting...");
  }
  Serial.print("Wifi connected! SSID: ");
  Serial.println(WiFi.SSID());
  Serial.print("IP: ");
  Serial.println(WiFi.localIP());
  Serial.println(WiFi.status());
  pinMode(triggerPin,OUTPUT); // UltraSonic trigger
  pinMode(echoPin,INPUT); // UltraSonic echo
  pinMode(safeButton,INPUT);
  attachInterrupt(digitalPinToInterrupt(safeButton), buttonPressed, FALLING);
  testComponents();
  connectToNetwork();
  restartGame();
}

void loop() {
  if (gameState == 0) { // Idle Loop
    getUltraSonicData();
    if (checkIfPoint()) {
      beginGame();
    }
  }
  else if (gameState == 1) { // Playing Loop
    getUltraSonicData();
    if (checkIfPoint()) {
      amountOfPoints += 2;
    }
    displayPoints();
    clockTimeLeft();
    Serial.print("Time Left: ");
    Serial.print(timeLeft);
    Serial.print(" Points: ");
    Serial.println(amountOfPoints);
    displayPoints();
    lastState = ballEntered;
  }
  else if (gameState == 2) { // Finished Loop
    sendDataToServer();
  }
  pressed = false;
  delay(50);
}
