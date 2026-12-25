#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include "secrets.h"  // copiar secrets.example.h como secrets.h

// --- CREDENCIALES ---
const char* ssid = WIFI_SSID;
const char* password = WIFI_PASSWORD;
const char* mqtt_server = "broker.hivemq.com"; 

// --- PINES ---
const int PIN_POT1 = 32;   const int PIN_POT2 = 33;   
const int PIN_LDR = 34;    const int PIN_EMERG = 35;
const int LED_V = 25;      const int LED_A = 26;      const int LED_R = 27;
const int BUZZER = 14;

// --- VARIABLES DE CONTROL ---
bool emergenciaActiva = false;
bool alarmaSilenciada = false; 
bool alarmaForzadaManual = false;
bool sistemaDetenido = false;  
unsigned long lastMsg = 0;
unsigned long tiempoPresionado = 0;
bool botonPresionadoAntes = false;

WiFiClient espClient;
PubSubClient client(espClient);

// --- FUNCIÓN PARA ESCUCHAR ÓRDENES (MQTT CALLBACK) ---
void callback(char* topic, byte* payload, unsigned int length) {
  String mensaje = "";
  for (int i = 0; i < length; i++) { mensaje += (char)payload[i]; }
  
  if(mensaje == "RESET") {
    emergenciaActiva = false;
    alarmaSilenciada = false;
    alarmaForzadaManual = false;
    noTone(BUZZER);
    Serial.println("Comando Remoto: RESET RECIBIDO");
  }
  else if(mensaje == "ALARMA_OFF") {
    alarmaForzadaManual = false; 
    alarmaSilenciada = true;     
    noTone(BUZZER);
    Serial.println("Comando Remoto: ALARMA DESACTIVADA/SILENCIADA");
  }
  else if(mensaje == "ALARMA_ON") {
    alarmaForzadaManual = true;  
    alarmaSilenciada = false;
    Serial.println("Comando Remoto: ALARMA ACTIVADA MANUALMENTE");
  }
  else if(mensaje == "STOP") { 
    sistemaDetenido = true; 
    Serial.println("Comando Remoto: SISTEMA DETENIDO"); 
  }
  else if(mensaje == "START") { 
    sistemaDetenido = false; 
    Serial.println("Comando Remoto: SISTEMA INICIADO"); 
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_EMERG, INPUT); 
  pinMode(LED_V, OUTPUT); pinMode(LED_A, OUTPUT); pinMode(LED_R, OUTPUT);
  pinMode(BUZZER, OUTPUT);
  
  setup_wifi();
  client.setServer(mqtt_server, 1883);
  client.setCallback(callback); 
}

void setup_wifi() {
  delay(10);
  Serial.println("Conectando a WiFi...");
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) { delay(500); Serial.print("."); }
  Serial.println("\nWiFi OK");
}

void reconnect() {
  while (!client.connected()) {
    if (client.connect("ESP32_Industria_Final_Definitivo")) { 
      client.subscribe("industria/p1/control"); 
      Serial.println("Conectado al Broker MQTT y escuchando comandos...");
    } else { 
      delay(5000); 
    }
  }
}

void loop() {
  if (!client.connected()) reconnect();
  client.loop();

  if (sistemaDetenido) {
    digitalWrite(LED_V, LOW); digitalWrite(LED_A, LOW); digitalWrite(LED_R, LOW); 
    noTone(BUZZER);
    return;
  }

  // --- Lógica del Botón de Emergencia (Pin 35) ---
  int lecturaBoton = digitalRead(PIN_EMERG);
  if (lecturaBoton == LOW) {
    if (!botonPresionadoAntes) { 
      tiempoPresionado = millis(); 
      botonPresionadoAntes = true; 
    }
    
    if (!emergenciaActiva) { 
      emergenciaActiva = true; 
      Serial.println("EMERGENCIA LOCAL ACTIVADA POR BOTÓN"); 
    }

    // Reset si se mantiene 3 segundos
    if (emergenciaActiva && (millis() - tiempoPresionado > 3000)) {
      float p_check = map(analogRead(PIN_POT2), 0, 4095, 0, 150);
      if (p_check < 130) { 
        emergenciaActiva = false; 
        alarmaForzadaManual = false;
        alarmaSilenciada = false;
        noTone(BUZZER); 
        Serial.println("SISTEMA REINICIADO LOCALMENTE");
        delay(500); 
      }
    }
  } else { 
    botonPresionadoAntes = false; 
  }

  // --- Envío de Datos y Control de Estados (cada 1 segundo) ---
  unsigned long now = millis();
  if (now - lastMsg > 1000) {
    lastMsg = now;
    
    // Promediado de sensores para estabilizar lecturas
    long sV = 0, sP = 0;
    for(int i=0; i<10; i++){ sV += analogRead(PIN_POT1); sP += analogRead(PIN_POT2); }
    float vel = map(sV/10, 0, 4095, 0, 100);
    float pres = map(sP/10, 0, 4095, 0, 150);
    int prod = (analogRead(PIN_LDR) < 1200) ? 1 : 0; 

    String estado_txt = "NORMAL"; 
    int cod_estado = 0;

    // --- Lógica de Estados y LEDs ---
    if (emergenciaActiva || pres > 130.0 || alarmaForzadaManual) {
      estado_txt = "Critico"; 
      cod_estado = 2;
      if (pres > 130.0) emergenciaActiva = true; 
      digitalWrite(LED_R, HIGH); digitalWrite(LED_V, LOW); digitalWrite(LED_A, LOW);
    } 
    else if (pres > 100.0 || vel > 85.0) {
      estado_txt = "Advertencia"; 
      cod_estado = 1;
      digitalWrite(LED_A, HIGH); digitalWrite(LED_V, LOW); digitalWrite(LED_R, LOW);
    } 
    else {
      estado_txt = "Normal"; 
      cod_estado = 0;
      digitalWrite(LED_V, HIGH); digitalWrite(LED_A, LOW); digitalWrite(LED_R, LOW);
    }

    // --- Lógica Jerárquica del Buzzer ---
    bool debeSonar = false;

    // 1. Prioridad Máxima: Forzado desde Telegram (/alarma_on)
    if (alarmaForzadaManual) {
        debeSonar = true;
    } 
    // 2. Prioridad Automática: Estado Crítico y alarma NO silenciada (/alarma_off)
    else if (estado_txt == "Critico" && !alarmaSilenciada) {
        debeSonar = true;
    }

    // Ejecución física del buzzer
    if (debeSonar) {
        tone(BUZZER, 1000); 
    } else {
        noTone(BUZZER);     
    }

    // --- Empaquetado JSON para MQTT ---
    StaticJsonDocument<256> doc;
    doc["velocidad"] = vel; 
    doc["presion"] = pres; 
    doc["producto"] = prod; 
    doc["estado"] = estado_txt; 
    doc["cod_estado"] = cod_estado; 
    doc["emergencia"] = emergenciaActiva ? 1 : 0; 

    char buffer[256]; 
    serializeJson(doc, buffer);
    client.publish("industria/p1/datos", buffer);
    
    // Imprimir en monitor serie para validación local
    Serial.printf("V: %.0f%% | P: %.0f PSI | E: %s | AlarmaManual: %d | Buzzer: %d\n", 
                  vel, pres, estado_txt.c_str(), alarmaForzadaManual, debeSonar);
  }
}