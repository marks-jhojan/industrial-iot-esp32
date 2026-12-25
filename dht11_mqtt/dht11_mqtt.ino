#include <WiFi.h>
#include <PubSubClient.h>
#include <DHT.h>
#include "secrets.h"  // copiar secrets.example.h como secrets.h

// --- Configuración de WiFi ---
const char* ssid = WIFI_SSID;
const char* password = WIFI_PASSWORD;

// --- Configuración MQTT ---
const char* mqtt_server = "broker.hivemq.com"; 
const int mqtt_port = 1883;

// --- Configuración DHT11 ---
#define DHTPIN 4      // Pino sensor (D4)
#define DHTTYPE DHT11 
DHT dht(DHTPIN, DHTTYPE);

WiFiClient espClient;
PubSubClient client(espClient);

void setup_wifi() {
  delay(10);
  Serial.println();
  Serial.print("Conectando a ");
  Serial.println(ssid);
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println(" WiFi conectado.");
}

void reconnect() {
  while (!client.connected()) {
    Serial.print("Intentando conexión MQTT...");
    // ID de cliente aleatorio
    String clientId = "ESP32Client-";
    clientId += String(random(0xffff), HEX);
    
    if (client.connect(clientId.c_str())) {
      Serial.println("Conectado!");
    } else {
      Serial.print("Falló, rc=");
      Serial.print(client.state());
      Serial.println(" intentando de nuevo en 5 segundos");
      delay(5000);
    }
  }
}

void setup() {
  Serial.begin(115200);
  dht.begin();
  setup_wifi();
  client.setServer(mqtt_server, mqtt_port);
}

void loop() {
  if (!client.connected()) {
    reconnect();
  }
  client.loop();

  // Leer datos cada 5 segundos
  static unsigned long lastMsg = 0;
  unsigned long now = millis();
  if (now - lastMsg > 5000) {
    lastMsg = now;

    float t = dht.readTemperature();
    float h = dht.readHumidity();

    if (isnan(t) || isnan(h)) {
      Serial.println("¡Error al leer el sensor DHT!");
      return;
    }

    // Convertir a String y publicar
    String tempStr = String(t);
    String humStr = String(h);
    
    client.publish("ucacue/practica/temperatura", tempStr.c_str());
    client.publish("ucacue/practica/humedad", humStr.c_str());

    Serial.print("Temp: ");
    Serial.print(t);
    Serial.print(" *C, Hum: ");
    Serial.print(h);
    Serial.println(" % publicadas en MQTT.");
  }
}