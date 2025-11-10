#include <WiFi.h>
#include <PubSubClient.h>
#include <Adafruit_NeoPixel.h>
#include <DHT.h>

const char* ssid = "Amitabh Mama";
const char* password = "gearboys@123";
const char* mqtt_server = "192.168.1.74";

#define DHTPIN 4
#define DHTTYPE DHT11
#define LED_PIN 5
#define NUMPIXELS 1
#define RED_LED 6
#define GREEN_LED 7

DHT dht(DHTPIN, DHTTYPE);
Adafruit_NeoPixel strip(NUMPIXELS, LED_PIN, NEO_GRB + NEO_KHZ800);
WiFiClient espClient;
PubSubClient mqtt(espClient);

unsigned long lastReading = 0;

void connectWiFi() {
    Serial.begin(115200);
    Serial.print("Connecting to WiFi");
    WiFi.begin(ssid, password);
    
    while (WiFi.status() != WL_CONNECTED) {
        delay(300);
        Serial.print(".");
    }
    Serial.println("\nConnected!");
}

void onMqttMessage(char* topic, byte* payload, unsigned int length) {
    String command = "";
    for (int i = 0; i < length; i++) {
        command += (char)payload[i];
    }
    
  
    if (strcmp(topic, "incubator/ledcontrol") == 0) {
        if (command == "RED") {
            strip.setPixelColor(0, 255, 0, 0);
        } else if (command == "GREEN") {
            strip.setPixelColor(0, 0, 255, 0);
        } else if (command == "BLUE") {
            strip.setPixelColor(0, 0, 0, 255);
        } else {
            strip.setPixelColor(0, 0, 0, 0); // off
        }
        strip.show();
    }
    
   
    if (strcmp(topic, "incubator/humidledcontrol") == 0) {
        if (command == "RED") {
            digitalWrite(RED_LED, HIGH);
            digitalWrite(GREEN_LED, LOW);
        } else if (command == "GREEN") {
            digitalWrite(GREEN_LED, HIGH);
            digitalWrite(RED_LED, LOW);
        } else {
            // turn both off
            digitalWrite(GREEN_LED, LOW);
            digitalWrite(RED_LED, LOW);
        }
    }
}

void connectMQTT() {
    while (!mqtt.connected()) {
        Serial.print("Connecting to MQTT...");
        if (mqtt.connect("ESP32_Incubator_v2")) {
            Serial.println("OK");
            mqtt.subscribe("incubator/ledcontrol");
            mqtt.subscribe("incubator/humidledcontrol");
        } else {
            Serial.println("Failed, trying again in 5s");
            delay(5000);
        }
    }
}

void setup() {
    connectWiFi();
    
    dht.begin();
    strip.begin();
    strip.clear();
    strip.show();
    
    pinMode(RED_LED, OUTPUT);
    pinMode(GREEN_LED, OUTPUT);
    
    mqtt.setServer(mqtt_server, 1883);
    mqtt.setCallback(onMqttMessage);
}

void loop() {
    if (!mqtt.connected()) {
        connectMQTT();
    }
    mqtt.loop();
    
   
    if (millis() - lastReading > 5000) {
        lastReading = millis();
        
        float temp = dht.readTemperature();
        float humidity = dht.readHumidity();
        
        if (!isnan(temp) && !isnan(humidity)) {
            Serial.println("Temp: " + String(temp) + "C, Humidity: " + String(humidity) + "%");
            
            
            mqtt.publish("incubator/temperature", String(temp).c_str());
            mqtt.publish("incubator/humidity", String(humidity).c_str());
            
            
            if (temp > 38.6) {
                strip.setPixelColor(0, 255, 0, 0); // too hot = red
            } else if (temp >= 37.5) {
                strip.setPixelColor(0, 0, 255, 0); // good = green
            } else {
                strip.setPixelColor(0, 0, 0, 255); // too cold = blue
            }
            strip.show();
            
                        if (humidity > 70) {
                digitalWrite(RED_LED, HIGH);
                digitalWrite(GREEN_LED, LOW);
            } else if (humidity >= 45 && humidity <= 55) {
                digitalWrite(GREEN_LED, HIGH);
                digitalWrite(RED_LED, LOW);
            } else {
                digitalWrite(GREEN_LED, LOW);
                digitalWrite(RED_LED, LOW);
            }
        }
    }
}