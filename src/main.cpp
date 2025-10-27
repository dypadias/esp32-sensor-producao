#include <Arduino.h>
#include <WiFi.h>          // Biblioteca para conectar ao Wi-Fi
#include <HTTPClient.h>    // Biblioteca para fazer requisições HTTP (falar com nossa API)
#include <ArduinoJson.h>   // Biblioteca para criar o pacote de dados JSON
#include <OneWire.h>
#include <DallasTemperature.h>

// --- 1. CONFIGURAÇÕES DA SUA REDE ---
const char* ssid = "Senha123";    // <-- COLOQUE O NOME DO SEU WI-FI AQUI
const char* password = "parangarico"; // <-- COLOQUE A SENHA DO SEU WI-FI AQUI

// --- 2. CONFIGURAÇÕES DO SENSOR ---
const int ONE_WIRE_BUS = 4; // Pino GPIO onde o sensor está conectado
OneWire oneWire(ONE_WIRE_BUS);
DallasTemperature sensors(&oneWire);

// --- 3. CONFIGURAÇÕES DO SERVIDOR (NOSSA API .NET) ---
const char* serverName = "http://192.168.0.9:5190/leitura"; // <-- CONFIRA A PORTA!

// Variável para guardar o tempo da última vez que enviamos dados
unsigned long lastTime = 0;
// Intervalo de envio em milissegundos (ex: 10 segundos)
const long timerDelay = 10000;

void setup() {
  Serial.begin(115200);

  // Inicia o sensor
  sensors.begin();

  // Inicia a conexão Wi-Fi
  WiFi.begin(ssid, password);
  Serial.println("Conectando ao Wi-Fi...");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nConectado!");
  Serial.print("Endereço IP do ESP32: ");
  Serial.println(WiFi.localIP());
}

void loop() {
  // Envia dados para o servidor apenas se já passou o tempo definido
  if ((millis() - lastTime) > timerDelay) {

    // Verifica se o Wi-Fi ainda está conectado
    if (WiFi.status() == WL_CONNECTED) {

      // 1. LER O SENSOR
      sensors.requestTemperatures();
      float tempC = sensors.getTempCByIndex(0);

      // Verifica se a leitura foi válida
      if (tempC != DEVICE_DISCONNECTED_C) {
        Serial.printf("Temperatura lida: %.2f C\n", tempC);

        // 2. CRIAR O PACOTE DE DADOS (JSON)
        JsonDocument doc;
        doc["valor"] = tempC;
        String requestBody;
        serializeJson(doc, requestBody);

        // 3. ENVIAR OS DADOS PARA A API
        HTTPClient http;
        http.begin(serverName); // Inicia a conexão com o endereço da nossa API
        http.addHeader("Content-Type", "application/json"); // Avisa que estamos enviando um JSON

        Serial.println("Enviando dados para a API...");
        int httpResponseCode = http.POST(requestBody); // Envia a requisição POST

        // 4. VERIFICAR A RESPOSTA DO SERVIDOR
        if (httpResponseCode > 0) {
          Serial.print("Código de resposta HTTP: ");
          Serial.println(httpResponseCode);
          String payload = http.getString();
          Serial.print("Resposta do servidor: ");
          Serial.println(payload);
        } else {
          Serial.print("Erro no envio. Código: ");
          Serial.println(httpResponseCode);
        }

        http.end(); // Libera os recursos
      } else {
        Serial.println("Erro ao ler o sensor.");
      }
    } else {
      Serial.println("Conexão Wi-Fi perdida.");
    }

    lastTime = millis(); // Reseta o contador de tempo
  }
}