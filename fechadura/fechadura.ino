/*
  Projeto SafeZone - Controle de Acesso por EPI Multitenant
  Firmware: Fechadura Eletrônica com ESP32 e Servo SG90 via MQTT
  
  Conexões de Hardware (ESP32 + Servo Motor 9g SG90):
  - Fio Laranja/Amarelo (Sinal PWM) -> Pino GPIO 13 (D13)
  - Fio Vermelho (Alimentação VCC)   -> Pino VIN / 5V do ESP32
  - Fio Marrom/Preto (GND)          -> Pino GND do ESP32

  Bibliotecas necessárias (Instalar pelo Gerenciador de Bibliotecas da Arduino IDE):
  1. PubSubClient (por Nick O'Leary)
  2. ESP32Servo (por Kevin Harrington)
*/

#include <WiFi.h>
#include <PubSubClient.h>
#include <ESP32Servo.h>

// 1. Configurações de Rede Wi-Fi (Utilizar rede 2.4GHz)
const char* WIFI_SSID = "NEX-FIBRA-Santos";
const char* WIFI_PASSWORD = "santos25";

// 2. Configurações do Broker MQTT (HiveMQ público, sem necessidade de login)
const char* MQTT_BROKER = "broker.hivemq.com";
const int MQTT_PORT = 1883;
const char* MQTT_TOPIC_ACESSO = "safezone/fechadura/acesso";

// 3. Configurações do Servo Motor SG90
const int PINO_SERVO = 13;       // GPIO 13 para controle PWM do servo
const int ANGULO_FECHADO = 0;    // Posição trancada (0 graus)
const int ANGULO_ABERTO = 90;    // Posição liberada (90 graus)
const int TEMPO_ABERTO_MS = 5000;// Tempo que a fechadura permanece aberta (5 segundos)

// LED indicador onboard do ESP32 (GPIO 2)
const int PINO_LED = 2;

Servo servoFechadura;
WiFiClient espClient;
PubSubClient mqttClient(espClient);

unsigned long ultimoTempoAbertura = 0;
bool fechaduraAberta = false;

// Função chamada automaticamente ao receber uma mensagem no tópico MQTT
void callbackMqtt(char* topic, byte* payload, unsigned int length) {
  String mensagem = "";
  for (unsigned int i = 0; i < length; i++) {
    mensagem += (char)payload[i];
  }
  mensagem.trim();

  Serial.println("------------------------------------------");
  Serial.print("[MQTT] Mensagem recebida no topico [");
  Serial.print(topic);
  Serial.print("]: ");
  Serial.println(mensagem);

  // Se a mensagem for "ABRIR" ou contiver "PERMITIDO", aciona o servo
  if (mensagem.equalsIgnoreCase("ABRIR") || mensagem.indexOf("PERMITIDO") >= 0) {
    Serial.println("[ACESSO] Sinal de liberacao recebido! Abrindo fechadura...");
    
    // Gira o servo para 90 graus (aberto)
    servoFechadura.write(ANGULO_ABERTO);
    digitalWrite(PINO_LED, HIGH);
    
    fechaduraAberta = true;
    ultimoTempoAbertura = millis();
  } else {
    Serial.println("[ACESSO] Acesso negado ou comando ignorado. Fechadura permanece trancada.");
  }
}

// Conexão com o Wi-Fi
void conectarWiFi() {
  delay(10);
  Serial.println();
  Serial.print("[WiFi] Conectando a rede: ");
  Serial.println(WIFI_SSID);

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  int tentativas = 0;
  while (WiFi.status() != WL_CONNECTED && tentativas < 30) {
    delay(500);
    Serial.print(".");
    tentativas++;
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println();
    Serial.println("[WiFi] Conectado com sucesso!");
    Serial.print("[WiFi] Endereco IP do ESP32: ");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println();
    Serial.println("[WiFi] Falha ao conectar. Verifique o sinal da rede 2.4GHz.");
  }
}

// Conexão e reconexão com o Broker MQTT
void reconectarMQTT() {
  while (!mqttClient.connected()) {
    Serial.print("[MQTT] Tentando conectar ao broker HiveMQ...");
    
    // Identificador único para a conexão
    String clientId = "ESP32SafeZone-" + String(random(0xffff), HEX);

    if (mqttClient.connect(clientId.c_str())) {
      Serial.println(" Conectado!");
      Serial.print("[MQTT] Inscrito no topico: ");
      Serial.println(MQTT_TOPIC_ACESSO);
      
      mqttClient.subscribe(MQTT_TOPIC_ACESSO);
    } else {
      Serial.print(" Falha. Codigo de erro: ");
      Serial.print(mqttClient.state());
      Serial.println(" Tentando novamente em 3 segundos...");
      delay(3000);
    }
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(PINO_LED, OUTPUT);
  digitalWrite(PINO_LED, LOW);

  Serial.println();
  Serial.println("==========================================");
  Serial.println(" SafeZone - Inicializando Fechadura ESP32 ");
  Serial.println("==========================================");

  // Inicializa o Servo SG90 no ESP32
  ESP32PWM::allocateTimer(0);
  ESP32PWM::allocateTimer(1);
  ESP32PWM::allocateTimer(2);
  ESP32PWM::allocateTimer(3);
  servoFechadura.setPeriodHertz(50); // Frequência padrão de 50Hz para SG90
  servoFechadura.attach(PINO_SERVO, 500, 2400); // Faixa de pulso típica do SG90

  // Garante que inicia na posição fechada (0 graus)
  servoFechadura.write(ANGULO_FECHADO);
  Serial.println("[SERVO] Posicionado em 0 graus (Trancado).");

  // Conecta ao Wi-Fi e configura MQTT
  conectarWiFi();
  mqttClient.setServer(MQTT_BROKER, MQTT_PORT);
  mqttClient.setCallback(callbackMqtt);
}

void loop() {
  // Mantém conexão Wi-Fi ativa
  if (WiFi.status() != WL_CONNECTED) {
    conectarWiFi();
  }

  // Mantém conexão MQTT ativa
  if (!mqttClient.connected()) {
    reconectarMQTT();
  }
  mqttClient.loop();

  // Gerencia o fechamento automático após os 5 segundos
  if (fechaduraAberta && (millis() - ultimoTempoAbertura >= TEMPO_ABERTO_MS)) {
    Serial.println("[ACESSO] Tempo esgotado (5s). Fechando e trancando a fechadura...");
    servoFechadura.write(ANGULO_FECHADO);
    digitalWrite(PINO_LED, LOW);
    fechaduraAberta = false;
  }
}
