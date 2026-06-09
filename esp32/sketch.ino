// =====================================================
// Projeto P2 - IOT + Mobile
// ESP32 + DHT22 + LCD I2C + Servomotor
// Simulação para Wokwi
// =====================================================

#include <WiFi.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <DHT.h>
#include <ESP32Servo.h>
#include <PubSubClient.h>

// ===== CONFIGURAÇÕES DO ALUNO =====
const char* NOME_ALUNO = "Vitoria Santos";

// ===== CONFIGURAÇÕES WiFi =====
const char* WIFI_SSID = "Wokwi-GUEST";
const char* WIFI_PASSWORD = "";

// ===== CONFIGURAÇÕES MQTT (HiveMQ) =====
const char* MQTT_BROKER = "broker.hivemq.com";
const int MQTT_PORT = 1883;
const char* MQTT_CLIENT_ID = "esp32-iot-mobile";

// ===== PINOS =====
#define DHT_PIN 15          // Pino do sensor DHT22
#define DHT_TYPE DHT22      // Tipo do sensor
#define SERVO_PIN 13        // Pino do servomotor
#define SDA_PIN 21          // Pino SDA do LCD I2C
#define SCL_PIN 22          // Pino SCL do LCD I2C

// ===== OBJETOS =====
LiquidCrystal_I2C lcd(0x27, 16, 2);  // Endereço I2C 0x27, 16 colunas, 2 linhas
DHT dht(DHT_PIN, DHT_TYPE);
Servo servo;
WiFiClient espClient;
PubSubClient mqttClient(espClient);

// ===== VARIÁVEIS =====
float temperatura = 0;
float umidade = 0;
int anguloServo = 90;  // Ângulo padrão
String nomeDisplay = "Vitoria Santos";
unsigned long ultimaLeitura = 0;
const long intervaloLeitura = 2000;  // Leitura a cada 2 segundos

// ===== SETUP =====
void setup() {
  Serial.begin(115200);
  Serial.println("=== Projeto IOT + Mobile ===");
  Serial.println("Inicializando...");

  // Inicializa LCD
  Wire.begin(SDA_PIN, SCL_PIN);
  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("Inicializando...");

  // Inicializa DHT
  dht.begin();

  // Inicializa Servo
  servo.attach(SERVO_PIN);
  servo.write(anguloServo);

  // Conecta WiFi
  conectarWiFi();

  // Configura MQTT
  mqttClient.setServer(MQTT_BROKER, MQTT_PORT);
  mqttClient.setCallback(callbackMQTT);

  // Conecta ao broker MQTT
  conectarMQTT();

  Serial.println("Sistema inicializado com sucesso!");
}

// ===== LOOP PRINCIPAL =====
void loop() {
  // Mantém conexão MQTT
  if (!mqttClient.connected()) {
    conectarMQTT();
  }
  mqttClient.loop();

  // Leitura periódica dos sensores
  unsigned long agora = millis();
  if (agora - ultimaLeitura >= intervaloLeitura) {
    ultimaLeitura = agora;
    lerSensores();
    atualizarDisplay();
    enviarDadosSerial();
  }
}

// ===== FUNÇÕES =====

void conectarWiFi() {
  Serial.print("Conectando ao WiFi: ");
  Serial.println(WIFI_SSID);

  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  int tentativas = 0;
  while (WiFi.status() != WL_CONNECTED && tentativas < 20) {
    delay(500);
    Serial.print(".");
    tentativas++;
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nWiFi conectado!");
    Serial.print("IP: ");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("\nFalha ao conectar WiFi!");
  }
}

void conectarMQTT() {
  int tentativas = 0;
  while (!mqttClient.connected() && tentativas < 5) {
    Serial.print("Conectando ao MQTT...");

    if (mqttClient.connect(MQTT_CLIENT_ID)) {
      Serial.println("Conectado ao HiveMQ!");

      // Inscreve nos tópicos que o app envia
      mqttClient.subscribe("aluno/nome");
      mqttClient.subscribe("aluno/angulo");
      mqttClient.subscribe("aluno/ler");

      Serial.println("Inscrito nos topicos: aluno/nome, aluno/angulo, aluno/ler");
    } else {
      Serial.print("Falha, rc=");
      Serial.print(mqttClient.state());
      Serial.println(" Tentando novamente em 2s...");
      delay(2000);
      tentativas++;
    }
  }
}

// Callback quando recebe mensagem MQTT
void callbackMQTT(char* topic, byte* payload, unsigned int length) {
  String mensagem = "";
  for (unsigned int i = 0; i < length; i++) {
    mensagem += (char)payload[i];
  }

  Serial.print("Mensagem recebida [");
  Serial.print(topic);
  Serial.print("]: ");
  Serial.println(mensagem);

  // Recebe nome do app
  if (String(topic) == "aluno/nome") {
    nomeDisplay = mensagem;
    Serial.print("Nome atualizado: ");
    Serial.println(nomeDisplay);
    atualizarDisplay();
  }

  // Recebe ângulo do app
  if (String(topic) == "aluno/angulo") {
    int novoAngulo = mensagem.toInt();
    if (novoAngulo >= 0 && novoAngulo <= 180) {
      anguloServo = novoAngulo;
      servo.write(anguloServo);
      Serial.print("Servo movido para: ");
      Serial.print(anguloServo);
      Serial.println("°");
    }
  }

  // Solicitação de leitura dos sensores pelo app
  if (String(topic) == "aluno/ler") {
    lerSensores();
    publicarSensores();
  }
}

void lerSensores() {
  float t = dht.readTemperature();
  float u = dht.readHumidity();

  if (!isnan(t) && !isnan(u)) {
    temperatura = t;
    umidade = u;
  } else {
    Serial.println("Erro na leitura do DHT!");
  }
}

void atualizarDisplay() {
  lcd.clear();

  // Linha 1: Nome do aluno
  lcd.setCursor(0, 0);
  String linha1 = "Nome:" + nomeDisplay;
  if (linha1.length() > 16) {
    linha1 = linha1.substring(0, 16);
  }
  lcd.print(linha1);

  // Linha 2: Temperatura e Umidade
  lcd.setCursor(0, 1);
  String linha2 = "T:" + String((int)temperatura) + "C U:" + String((int)umidade) + "%";
  lcd.print(linha2);
}

void enviarDadosSerial() {
  Serial.println("--- Dados dos Sensores ---");
  Serial.print("Temperatura: ");
  Serial.print(temperatura);
  Serial.println(" °C");
  Serial.print("Umidade: ");
  Serial.print(umidade);
  Serial.println(" %");
  Serial.print("Servo: ");
  Serial.print(anguloServo);
  Serial.println("°");
  Serial.print("Nome: ");
  Serial.println(nomeDisplay);
  Serial.println("--------------------------");
}

void publicarSensores() {
  // Publica temperatura
  String tempStr = String(temperatura, 1);
  mqttClient.publish("aluno/temperatura", tempStr.c_str());

  // Publica umidade
  String umidStr = String(umidade, 1);
  mqttClient.publish("aluno/umidade", umidStr.c_str());

  Serial.println("Dados publicados via MQTT:");
  Serial.print("  aluno/temperatura: ");
  Serial.println(tempStr);
  Serial.print("  aluno/umidade: ");
  Serial.println(umidStr);
}
