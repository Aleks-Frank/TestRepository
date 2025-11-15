#include <ESP8266WiFi.h>
#include <ESP8266HTTPClient.h>
#include <WiFiClient.h>
#include <DHT.h>

// ========== Настройки WiFi ==========
const char* ssid = "TP-Link_194B";
const char* password = "46488862";

// ========== Настройки сервера ==========
const char* serverUrl = "http://your-server.com/api/sensor_data"; // Полный URL до endpoint

// ========== Пины и настройки датчиков ==========
#define DHTPIN 4
#define DHTTYPE DHT11
#define SOIL_PIN A0
const int relayPins[4] = {14, 12, 13, 15};

// ========== Объекты ==========
DHT dht(DHTPIN, DHTTYPE);
WiFiClient client;
HTTPClient http;

// ========== Переменные для данных ==========
float humidity = 0.0;           // Влажность воздуха
int soilMoisture = 0;           // Влажность почвы (water level)
int waterLevel = 0;             // Уровень воды

// ========== Таймеры ==========
unsigned long previousSensorSend = 0;
const long sensorInterval = 60000; // 1 минута

// ========== Функция настройки WiFi ==========
void setupWiFi() {
  Serial.begin(115200);
  WiFi.begin(ssid, password);
  
  Serial.println("Подключение к WiFi...");

  while (WiFi.status() != WL_CONNECTED) {
    delay(1000);
    Serial.print(".");
  }

  Serial.println("\nWiFi подключен!");
  Serial.print("IP адрес: ");
  Serial.println(WiFi.localIP());
}

// ========== Функция чтения данных с датчиков ==========
void readSensors() {
  humidity = dht.readHumidity();
  
  int rawValue = analogRead(SOIL_PIN);
  soilMoisture = map(rawValue, 1023, 0, 0, 100);
  soilMoisture = constrain(soilMoisture, 0, 100);
  
  // waterLevel пока оставляем 0, добавьте датчик если нужно
  waterLevel = 0;
  
  if (isnan(humidity)) {
    Serial.println("Ошибка чтения DHT11");
    humidity = 0.0;
  }
  
  Serial.print("Влажность воздуха: ");
  Serial.print(humidity);
  Serial.print("%, Влажность почвы: ");
  Serial.print(soilMoisture);
  Serial.print("%, Уровень воды: ");
  Serial.print(waterLevel);
  Serial.println("%");
}

// ========== Функция создания JSON для данных датчиков ==========
String createSensorDataJson() {
  String json = "{";
  json += "\"humidity\":" + String(humidity, 1) + ",";    // влажность воздуха
  json += "\"water_level\":" + String(waterLevel) + ",";  // уровень воды
  json += "\"water_level_soil\":" + String(soilMoisture); // влажность почвы
  json += "}";
  return json;
}

// ========== Функция отправки данных датчиков на сервер ==========
void sendSensorData() {
  if (WiFi.status() == WL_CONNECTED) {
    http.begin(client, String(serverUrl));
    http.addHeader("Content-Type", "application/json");
    
    String requestBody = createSensorDataJson();
    
    Serial.println("Отправка данных датчиков...");
    Serial.println("Данные: " + requestBody);
    
    int httpResponseCode = http.POST(requestBody);
    
    if (httpResponseCode > 0) {
      Serial.println("Данные отправлены успешно! Код: " + String(httpResponseCode));
      if (httpResponseCode == 200) {
        String response = http.getString();
        Serial.println("Ответ сервера: " + response);
      }
    } else {
      Serial.println("Ошибка отправки: " + String(httpResponseCode));
    }
    
    http.end();
  } else {
    Serial.println("WiFi не подключен");
  }
}

// ========== Функция setup ==========
void setup() {
  setupWiFi();
  dht.begin();

  for (int i = 0; i < 4; i++) {
    pinMode(relayPins[i], OUTPUT);
    digitalWrite(relayPins[i], HIGH);
  }

  Serial.println("Умная теплица инициализирована.");
}

// ========== Главный цикл ==========
void loop() {
  unsigned long currentMillis = millis();
  
  if (currentMillis - previousSensorSend >= sensorInterval) {
    previousSensorSend = currentMillis;
    readSensors();
    sendSensorData();
  }
  
  delay(1000);
}
