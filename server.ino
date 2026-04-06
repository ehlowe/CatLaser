// http://192.168.1.239/
//cntrl shift p upload to littlefs

//const int servoPin = 1; // Most common pin for the built-in LED on ESP32 boards
////#include<Servo.h>
//#include <ESP32Servo.h>
//
//
//Servo myservo;
//
//// the setup function runs once when you press reset or power the board
//void setup() {
//  // initialize digital pin ledPin as an output.
//  Serial.begin(9600);
//  myservo.attach(servoPin, 1000, 2000);
//}
//
//// the loop function runs over and over again forever
//void loop() {
//  Serial.println("TEST");
//  myservo.write(60); 
//  //digitalWrite(ledPin, HIGH);   // turn the LED on (HIGH is the voltage level)
//  delay(1000);                  // wait for a second (1000 milliseconds)
//  myservo.write(100); 
//  //digitalWrite(ledPin, LOW);    // turn the LED off by making the voltage LOW
//  delay(1000);                  // wait for a second
//}

/*********
  Rui Santos & Sara Santos - Random Nerd Tutorials
  Complete instructions at https://RandomNerdTutorials.com/esp32-websocket-server-sensor/
  Permission is hereby granted, free of charge, to any person obtaining a copy of this software and associated documentation files.
  The above copyright notice and this permission notice shall be included in all copies or substantial portions of the Software.
*********/


#include <Arduino.h>
#include <WiFi.h>
#include <AsyncTCP.h>
#include <ESPAsyncWebServer.h>
#include "LittleFS.h"
#include <Arduino_JSON.h>
#include <Adafruit_BME280.h>
#include <Adafruit_Sensor.h>
#include <ArduinoJson.h>
#include <ESP32Servo.h>


// Replace with your network credentials
const char* ssid = "PeemPalace";
const char* password = "greenbeanpeem";
int testvar = 0;
int recv = 0;
const int servoPin = 5;
Servo myservo;

// Create AsyncWebServer object on port 80
AsyncWebServer server(80);

// Create a WebSocket object
AsyncWebSocket ws("/ws");

// Json Variable to Hold Sensor Readings
JSONVar readings;
String sensorReadings;

// Timer variables
unsigned long lastTime = 0;
unsigned long timerDelay = 30000;


// Initialize LittleFS
void initLittleFS() {
  if (!LittleFS.begin(true)) {
    Serial.println("An error has occurred while mounting LittleFS");
  }
  Serial.println("LittleFS mounted successfully");
}

// Initialize WiFi
void initWiFi() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi ..");
  while (WiFi.status() != WL_CONNECTED) {
    Serial.print('.');
    delay(1000);
  }
  Serial.println(WiFi.localIP());
}

void notifyClients(String sensorReadings) {
  ws.textAll(sensorReadings);
}

String getSendData(){
  myservo.write(int(recv));
  return "{\"temperature\": 0, \"pressure\": "+String(recv)+", \"humidity\": "+String(testvar)+"}";
  //return "humidity: "+String(testvar)
}


void handleWebSocketMessage(void *arg, uint8_t *data, size_t len) {
  AwsFrameInfo *info = (AwsFrameInfo*)arg;
  if (info->final && info->index == 0 && info->len == len && info->opcode == WS_TEXT) {
    data[len] = 0;
    //String message = (char*)data;
    //recv
    const char* json = (char*)data; //"{\"sensor\":\"gps\",\"time\":1351824120,\"data\":[48.75, 2.30]}";
    StaticJsonDocument<200> doc;
    DeserializationError error = deserializeJson(doc, json);
    recv=int(doc["test"]);


    // Check if the message is "getReadings"
    //if (strcmp((char*)data, "getReadings") == 0) {
      //if it is, send current sensor readings
      
    String sensorReadings = getSendData(); //String(testvar);//getSensorReadings();
    Serial.print(sensorReadings);
    notifyClients(sensorReadings);
    //}
  }
}

void onEvent(AsyncWebSocket *server, AsyncWebSocketClient *client, AwsEventType type, void *arg, uint8_t *data, size_t len) {
  switch (type) {
    case WS_EVT_CONNECT:
      Serial.printf("WebSocket client #%u connected from %s\n", client->id(), client->remoteIP().toString().c_str());
      break;
    case WS_EVT_DISCONNECT:
      Serial.printf("WebSocket client #%u disconnected\n", client->id());
      break;
    case WS_EVT_DATA:
      handleWebSocketMessage(arg, data, len);
      break;
    case WS_EVT_PONG:
    case WS_EVT_ERROR:
      break;
  }
}

void initWebSocket() {
  ws.onEvent(onEvent);
  server.addHandler(&ws);
}

void setup() {
  Serial.begin(115200);
  //initBME();
  initWiFi();
  initLittleFS();
  initWebSocket();
  myservo.attach(servoPin, 1000, 2000);
  

  // Web Server Root URL
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request) {
    request->send(LittleFS, "/index.html", "text/html");
  });

  server.serveStatic("/", LittleFS, "/");

  // Start server
  server.begin();
}

void loop() {
  if ((millis() - lastTime) > timerDelay) {
    String sensorReadings = getSendData();//String(testvar);//getSensorReadings();
    Serial.print(sensorReadings);
    notifyClients(sensorReadings);
    lastTime = millis();
    testvar+=1;
  }
  ws.cleanupClients();
}
