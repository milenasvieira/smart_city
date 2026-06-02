/*
 * ============================================================
 *  Smart City – Monitoramento Ambiental com ESP32
 *  Artigo A4 – Milena Soares Vieira
 *  Universidade Presbiteriana Mackenzie – FCI
 *
 *  Componentes:
 *    - ESP32 DevKit C V4
 *    - Sensor DHT22  (temperatura e umidade)  -> GPIO 4
 *    - Potenciometro (simula MQ-135 / CO2)    -> GPIO 34 (ADC)
 *    - Modulo Rele SSR                        -> GPIO 26
 *    - LED vermelho (representa ventilacao)   -> saida do rele
 *
 *  Protocolo: MQTT (broker publico HiveMQ)
 *  Topicos publicados:
 *    milena/smartcity/sensor/temperatura
 *    milena/smartcity/sensor/umidade
 *    milena/smartcity/sensor/co2_ppm
 *    milena/smartcity/atuador/rele
 * ============================================================
 */

#include <WiFi.h>
#include <PubSubClient.h>
#include <DHT.h>
#include <ArduinoJson.h>

// -- Wi-Fi -----------------------------------------------------
const char* WIFI_SSID     = "Wokwi-GUEST";
const char* WIFI_PASSWORD = "";

// -- Broker MQTT publico HiveMQ --------------------------------
const char* MQTT_BROKER = "broker.hivemq.com";
const int   MQTT_PORT   = 1883;
const char* MQTT_CLIENT_BASE = "esp32_smartcity_milena";
String      mqttClientId;

// -- Topicos MQTT --
const char* TOPIC_TEMP = "milena/smartcity/sensor/temperatura";
const char* TOPIC_UMID = "milena/smartcity/sensor/umidade";
const char* TOPIC_CO2  = "milena/smartcity/sensor/co2_ppm";
const char* TOPIC_RELE = "milena/smartcity/atuador/rele";

// -- Pinos -----------------------------------------------------
#define PIN_DHT22  4
#define PIN_MQ135  34
#define PIN_RELE   26

// -- Limiares de CO2 com histerese (ppm) -----------------------
#define CO2_LIGA    1000.0f
#define CO2_DESLIGA  900.0f

// -- Intervalo entre ciclos de leitura (ms) --------------------
#define INTERVALO_LEITURA 5000UL

// -- Objetos globais -------------------------------------------
DHT          dht(PIN_DHT22, DHT22);
WiFiClient   wifiClient;
PubSubClient mqtt(wifiClient);

bool          releLigado    = false;
unsigned long ultimaLeitura = 0;
unsigned long contadorCiclo = 0;

// ==============================================================
//  Conexoes
// ==============================================================

void conectarWiFi() {
  Serial.print("[WiFi] Conectando a ");
  Serial.print(WIFI_SSID);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  int tentativas = 0;
  while (WiFi.status() != WL_CONNECTED && tentativas < 20) {
    delay(500); Serial.print("."); tentativas++;
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\n[WiFi] Conectado! IP: " + WiFi.localIP().toString());
  } else {
    Serial.println("\n[WiFi] Falha. Operando offline.");
  }
}

void conectarMQTT() {
  int tentativasMQTT = 0;
  while (!mqtt.connected() && tentativasMQTT < 5) {
    Serial.printf("[MQTT] Tentativa %d - Conectando como '%s'... ",
                  tentativasMQTT + 1, mqttClientId.c_str());
    if (mqtt.connect(mqttClientId.c_str())) {
      Serial.println("OK");
      mqtt.publish("milena/smartcity/status",
        "{\"dispositivo\":\"esp32_milena_mackenzie_2026\",\"status\":\"online\"}", true);
      Serial.println("[MQTT] Mensagem de presenca publicada em milena/smartcity/status");
      return;
    } else {
      Serial.printf("Falhou (rc=%d). Tentando em 3s...\n", mqtt.state());
      delay(3000);
      tentativasMQTT++;
    }
  }
  if (!mqtt.connected()) {
    Serial.println("[MQTT] Nao foi possivel conectar. Continuando offline...");
  }
}

// ==============================================================
//  Funcoes auxiliares
// ==============================================================

float adcParaPpm(int valorAdc) {
  return (float)map(valorAdc, 0, 4095, 0, 2000);
}

void publicarObservacao(const char* topico, float valor, const char* unidade) {
  // Formato JSON inspirado no padrao OGC SensorThings API
  StaticJsonDocument<200> doc;
  doc["phenomenonTime"]    = millis();
  doc["result"]            = valor;
  doc["unitOfMeasurement"] = unidade;

  char payload[200];
  serializeJson(doc, payload);

  if (mqtt.publish(topico, payload)) {
    Serial.printf("[MQTT-PUB] %-30s %s\n", topico, payload);
  } else {
    Serial.println("[MQTT] Falha ao publicar.");
  }
}

void controlarRele(float co2Ppm) {
  bool novoEstado = releLigado;

  if (!releLigado && co2Ppm >= CO2_LIGA) {
    novoEstado = true;
    Serial.println(">>> [ALERTA] CO2 acima de 1000 ppm! Ligando ventilacao.");
  } else if (releLigado && co2Ppm <= CO2_DESLIGA) {
    novoEstado = false;
    Serial.println(">>> [OK] CO2 abaixo de 900 ppm. Desligando ventilacao.");
  }

  if (novoEstado != releLigado) {
    releLigado = novoEstado;
    digitalWrite(PIN_RELE, releLigado ? HIGH : LOW);

    StaticJsonDocument<128> doc;
    doc["rele"]    = releLigado ? "LIGADO" : "DESLIGADO";
    doc["motivo"]  = releLigado ? "CO2 alto" : "CO2 normalizado";
    doc["co2_ppm"] = co2Ppm;
    char payload[128];
    serializeJson(doc, payload);
    mqtt.publish(TOPIC_RELE, payload);
    Serial.printf("[MQTT-PUB] %-30s %s\n", TOPIC_RELE, payload);
  }
}

// ==============================================================
//  Setup
// ==============================================================

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println("\n=============================================");
  Serial.println("  Smart City - Monitoramento Ambiental IoT");
  Serial.println("  Mackenzie FCI - Milena Soares Vieira");
  Serial.println("  Protocolo: MQTT | Broker: broker.hivemq.com");
  Serial.println("=============================================\n");

  pinMode(PIN_RELE, OUTPUT);
  digitalWrite(PIN_RELE, LOW);
  pinMode(PIN_MQ135, INPUT);

  dht.begin();
  Serial.println("[Setup] DHT22 inicializado no GPIO 4");
  Serial.println("[Setup] MQ-135 (potenciometro) no GPIO 34");
  Serial.println("[Setup] Rele no GPIO 26\n");

  mqttClientId = String(MQTT_CLIENT_BASE) + "_" + String((uint32_t)ESP.getEfuseMac(), HEX);
  Serial.println("[Setup] MQTT ClientID: " + mqttClientId);

  conectarWiFi();
  mqtt.setServer(MQTT_BROKER, MQTT_PORT);
  mqtt.setKeepAlive(60);
  conectarMQTT();

  Serial.printf("\n[Sistema] Ciclos a cada %lu segundos. Aguardando...\n\n",
                INTERVALO_LEITURA / 1000);
}

// ==============================================================
//  Loop principal
// ==============================================================

void loop() {
  static unsigned long ultimaTentativaReconexao = 0;
  if (!mqtt.connected()) {
    if (millis() - ultimaTentativaReconexao > 5000) {
      ultimaTentativaReconexao = millis();
      conectarMQTT();
    }
  } else {
    mqtt.loop();
  }

  unsigned long agora = millis();
  if (agora - ultimaLeitura < INTERVALO_LEITURA) return;
  ultimaLeitura = agora;
  contadorCiclo++;

  Serial.printf("\n----- Ciclo #%lu (t=%lus) -----\n",
                contadorCiclo, agora / 1000);

  // -- 1. DHT22 -------------------------------------------------
  float temperatura = dht.readTemperature();
  float umidade     = dht.readHumidity();

  if (isnan(temperatura) || isnan(umidade)) {
    Serial.println("[DHT22] Leitura invalida.");
  } else {
    Serial.printf("[DHT22]  Temperatura: %.1f C | Umidade: %.1f %%\n",
                  temperatura, umidade);
    publicarObservacao(TOPIC_TEMP, temperatura, "C");
    publicarObservacao(TOPIC_UMID, umidade,     "%");
  }

  // -- 2. MQ-135 (potenciometro) --------------------------------
  int   valorAdc = analogRead(PIN_MQ135);
  float co2Ppm   = adcParaPpm(valorAdc);
  Serial.printf("[MQ-135] ADC: %4d -> CO2: %.1f ppm\n", valorAdc, co2Ppm);
  publicarObservacao(TOPIC_CO2, co2Ppm, "ppm");

  // -- 3. Controle do rele com histerese ------------------------
  controlarRele(co2Ppm);
}
