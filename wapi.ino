#include "arduino_secrets.h"
#include <ArduinoGraphics.h>
#include <Arduino_LED_Matrix.h>
#include <WiFiS3.h>

char ssid[] = SECRET_SSID;
char pass[] = SECRET_PASSWORD;
char HOST[] = SECRET_HOST;
char PATH[] = SECRET_PATH;
ArduinoLEDMatrix matrix;
WiFiClient client;

char message[100];
bool inBody = false;
char window[4] = {0};
unsigned long previousTime = 0;
const unsigned long intvl = 300000;
void setup() {
  Serial.begin(115200);

  // wait until serial responsive
  while (!Serial) {
    ;
  }
  
  // attempt to connect to wifi
  Serial.println("Attempting to connect to network...");
  WiFi.begin(ssid,pass);
  // init delay for connection
  delay(3000);
  // hold until wifi connected
  while (WiFi.status() != WL_CONNECTED) {
    Serial.println("Couldn't establish wifi connection. Trying again in 5 seconds...");
    delay(5000);
  }
  Serial.println("Network connected");

  // attempt initial weather fetch
  delay(1000);
  Serial.println("Attempting first fetch");
  fetchDataAndStore(&client,message);
  Serial.println("Fetch attempted. Attempting to print message");
  // init matrix obj
  matrix.begin();
}

void loop() {
  unsigned long currentTime = millis();
  if (currentTime - previousTime >= intvl) {
    previousTime = currentTime;
    Serial.println("interval hit, fetching again");
    fetchDataAndStore(&client,message);
  }

  // send message across matrix
  scrollMessage(message);
  delay(1000);
}

void fetchDataAndStore(WiFiClient* client, char* store) {
  client->connect(HOST,80);
  client->print("GET ");
  client->print(PATH);
  client->println(" HTTP/1.0");
  client->print("Host: ");
  client->println(HOST);
  client->println("Connection: close");
  client->println();
  delay(3000);
  int i = 0;
  inBody = false;
  while (client->available()) {
    char c = client->read();
    if (!inBody) {
      // shift window
      window[0] = window[1];
      window[1] = window[2];
      window[2] = window[3];
      window[3] = c;

      if (window[0] == '\r' && window[1] == '\n' &&
          window[2] == '\r' && window[3] == '\n') {
        inBody = true;
        continue;
      }
    } else {
      // pad first 4 spaces
      while (i < 4) {
        store[i] = ' ';
        i++;
      }
      store[i] = c;
      i++;
    }
  }
  store[i] = '\0';
  client.stop();
}

void scrollMessage(char message[]) {
  matrix.beginDraw();
  matrix.stroke(0xFFFFFFFF);
  // lower is faster
  matrix.textScrollSpeed(100);
  matrix.textFont(Font_5x7);
  matrix.beginText(0, 1, 0xFFFFFF);
  matrix.println(message);
  matrix.endText(SCROLL_LEFT);

  matrix.endDraw();
}

