
#include "arduino_secrets.h"
#include "Stepper.h"
#include <ArduinoJson.h>
#include <WiFiNINA.h>
#include <WebSocketsClient.h>
float Vin = 3.3;    // [V]
float Rt = 10000;   // Resistor t [ohm]
float R0 = 10000;   // value of rct in T0 [ohm]
float T0 = 298.15;  // use T0 in Kelvin [K]
float Vout = 0.0;   // Vout in A0
float Rout = 0.0;   // Rout in A0
// use the datasheet to get this data.
float T1 = 273.15;  // [K] in datasheet 0º C
float T2 = 373.15;  // [K] in datasheet 100° C
float RT1 = 35563;  // [ohms]  resistence in T1
float RT2 = 549;    // [ohms]   resistence in T2
float beta = 0.0;   // initial parameters [K]
float Rinf = 0.0;   // initial parameters [ohm]
float TempK = 0.0;  // variable output
float TempC = 0.0;  // variable output
float ph_act = 7;
int last_sec = 0;
float phRead = 0.0;  // variable output
bool doFeed = false;
int feedCount = 0;
unsigned long nFeedSec = 0;
Stepper s = Stepper(2048, 8, 10, 9, 11);

const int cseconds_in_day = 86400;
const int cseconds_in_hour = 3600;
const int cseconds_in_minute = 60;
const int cseconds = 1;

const float calibration_value = 21.34;



int doStep = 0;
int status = WL_IDLE_STATUS;
void yellowButton() {
  doStep = 1;
}
WiFiClient client;
WebSocketsClient webSocket;

const unsigned int FLASH_TIME_MS = 500;
const unsigned int FAST_FLASH_TIME_MS = 200;

void onDoFeed() {

  Serial.println("utfodra");
  nFeedSec = millis() / 1000;
  ++feedCount;
  char buff[100];
  sprintf(buff, "Utfodra !!!! %d", feedCount);
  Serial.println(buff);
  digitalWrite(6, HIGH);
  delay(FAST_FLASH_TIME_MS);
  s.step(256);
  digitalWrite(6, LOW);
}

void sendMalMetrics() {
  JsonDocument doc;
  doc["cmd"] = "malmatare";
  doc["ph"] = ph_act;
  doc["temp"] = TempC;
  String pz = doc.as<String>();
  webSocket.sendTXT(pz);
}

void webSocketEvent(WStype_t type, uint8_t* payload, size_t length) {

  switch (type) {
    case WStype_DISCONNECTED:
      Serial.println("[WSc] Disconnected!");
      break;
    case WStype_CONNECTED:
      {
        Serial.println("[WSc] Connected!");
        JsonDocument doc;
        doc["cmd"] = "connected";
        String pz = doc.as<String>();
        webSocket.sendTXT(pz);
        digitalWrite(5, HIGH);
      }
      break;
    case WStype_TEXT:
      Serial.print("[WSc]");
      Serial.println((char*)payload);

      if (strcmp((char*)payload, "utfodra") == 0) {
        sendMalMetrics();
        onDoFeed();
      }
      break;
    case WStype_BIN:
      break;
    case WStype_ERROR:
      digitalWrite(7, HIGH);
      break;
    case WStype_FRAGMENT_TEXT_START:
    case WStype_FRAGMENT_BIN_START:
    case WStype_FRAGMENT:
    case WStype_PING:
    case WStype_PONG:
    case WStype_FRAGMENT_FIN:
      break;
  }
}



void setup() {
  Serial.println("Setup");
  // Initialize serial and wait for port to open:
  Serial.begin(9600);
  pinMode(PIN_A2, INPUT);
  pinMode(PIN_A1, INPUT);
  pinMode(5, OUTPUT);  // Grön diod
  pinMode(6, OUTPUT);  // Blå diod
  pinMode(7, OUTPUT);  // Röd diod (
  Serial.println("Init");
  beta = (log(RT1 / RT2)) / ((1 / T2) - (1 / T1));
  Rinf = R0 * exp(-beta / T0);
  // This delay gives the chance to wait for a Serial Monitor without blocking if none is found
  digitalWrite(6, HIGH);
  delay(1500);

  pinMode(3, INPUT_PULLUP);
  pinMode(2, INPUT_PULLUP);

  if (WiFi.status() == WL_NO_MODULE) {
    Serial.println("Communication with WiFi module failed!");
    // don't continue
    while (true)
      ;
  }

  // attempt to connect to WiFi network:
  while (status != WL_CONNECTED) {
    Serial.print("Attempting to connect to SSID: ");
    Serial.println(SECRET_SSID);
    // Connect to WPA/WPA2 network. Change this line if using open or WEP network:
    status = WiFi.begin(SECRET_SSID, SECRET_OPTIONAL_PASS);

    // wait 10 seconds for connection:
    delay(1000);
  }
  digitalWrite(5, LOW);
  digitalWrite(6, LOW);
  digitalWrite(7, HIGH);
  IPAddress ip = WiFi.localIP();
  Serial.print(ip);
  Serial.println(" Connected to WiFi");

  // server address, port and URL
  webSocket.begin("mss7000.com", 80, "/registerMalmatare");

  // event handler
  webSocket.onEvent(webSocketEvent);

  // try ever 5000 again if connection has failed
  webSocket.setReconnectInterval(5000);

  s.setSpeed(1);
  Serial.println("Feed Start");

}

void loop() {
  if (digitalRead(3) == LOW) {
    s.step(1);
  }
  webSocket.loop();

  int input_seconds = millis() / 1000;

  if ((input_seconds % 10) == 0 && input_seconds != last_sec) {
    last_sec = input_seconds;
    input_seconds -= nFeedSec;
    float tempratureSensorValue = (float)analogRead(PIN_A1);

    Vout = Vin * (tempratureSensorValue / (1024.0));  // calc for ntc
    Rout = (Rt * Vout / (Vin - Vout));

    TempK = (beta / log(Rout / Rinf));  // calc for temperature
    TempC = TempK - 273.15 - 6;

    float phRead = (float)analogRead(PIN_A2);
    float volt = (float)phRead * 3.3 / 1024;
    ph_act = 6 - ((1.65 - volt) / 0.07);
    //  sprintf(buff, "PH ph_act %f v = %f", ph_act, volt);
    sendMalMetrics();
  }
  delay(10);
}
