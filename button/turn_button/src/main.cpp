#include <Arduino.h>
#include <WiFi.h>

/*
The Arcade connectors I got can cleanly connect to ports, so it's easier
to make a port act as ground in software than add two more wires.
*/

const int ground      = D0;  // COM
const int switchInput = D1;  // NO

const char* ssid     = "cs4250";
const char* password = "ultrasecure";

void setup() {
    Serial.begin(115200);

    WiFi.begin(ssid, password);
    while (WiFi.status() != WL_CONNECTED)
        delay(500);

    digitalWrite(ground, LOW);
    pinMode(ground, OUTPUT);
    pinMode(switchInput, INPUT_PULLUP);
}

void loop() {
    /*
    if (digitalRead(switchInput) == LOW) {
        Serial.println("Pressed");
        delay(250);
        while (digitalRead(switchInput) == LOW)
            delay(10);
    }
    delay(10);
    */
    WiFiClient client;

    // TODO: don't hardcode server IP
    if (client.connect("10.42.0.1", 5000)) {
        unsigned long timeout = millis();
        while (client.available() == 0) {
            if (millis() - timeout > 2000) {
                Serial.println("Server response timeout");
                break;
            }
        }
        while (client.available()) {
            String reply = client.readStringUntil('\n');
            Serial.println("Received: " + reply);
        }

        client.stop();
    }
}
