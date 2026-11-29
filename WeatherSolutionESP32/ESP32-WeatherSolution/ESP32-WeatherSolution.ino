// #include <WiFi.h>
// #include <WiFiClientSecure.h>
// #include <PubSubClient.h>
// #include <DHT.h>
// #include <time.h>
// #include <Preferences.h>
// #include <ArduinoJson.h>
// #include <BLEDevice.h>
// #include <BLEServer.h>
// #include <BLEUtils.h>
// #include <BLE2902.h>

// // =============================================================
// //  VALORES POR DEFEITO (usados se a NVS estiver vazia)
// // =============================================================
// const char* DEFAULT_WIFI_SSID     = "MEO-D775E0";
// const char* DEFAULT_WIFI_PASSWORD = "571c6ae4d6";
// const char* DEFAULT_MQTT_SERVER   = "ritoluis.duckdns.org";
// const int   DEFAULT_MQTT_PORT     = 1883;
// const char* DEFAULT_MQTT_USER     = "SensorJardim";
// const char* DEFAULT_MQTT_PASSWORD = "1978?Capicua";
// const char* DEFAULT_API_HOST      = "ritoluis.duckdns.org";
// const int   DEFAULT_API_PORT      = 443;
// const int   DEFAULT_DEVICE_ID     = 1;
// const char* DEFAULT_API_KEY       = "dev_N7YC3vBN4JTbebYrkn4tTfbfe75G45tQ57Qv7vk70cA";

// // =============================================================
// //  VARIÁVEIS DE CONFIGURAÇÃO (carregadas da NVS)
// // =============================================================
// String cfgWifiSsid;
// String cfgWifiPassword;
// String cfgMqttServer;
// int    cfgMqttPort;
// String cfgMqttUser;
// String cfgMqttPassword;
// String cfgApiHost;
// int    cfgApiPort;
// int    cfgDeviceId;
// String cfgApiKey;

// // =============================================================
// //  PINOS
// // =============================================================
// #define DHT_PIN    25
// #define DHT_TYPE   DHT11
// #define LED_POWER  26
// #define LED_MQTT   27
// #define LED_WIFI   32
// #define LED_CONFIG 33
// #define BOTAO_CFG  14

// // =============================================================
// //  BLE — UUIDs
// // =============================================================
// #define SERVICE_UUID        "0000A001-0000-1000-8000-00805F9B34FB"
// #define CHAR_CONFIG_UUID    "0000A002-0000-1000-8000-00805F9B34FB"
// #define CHAR_LOG_UUID       "0000A003-0000-1000-8000-00805F9B34FB"
// #define CHAR_CANCEL_UUID    "0000A004-0000-1000-8000-00805F9B34FB"

// // =============================================================
// //  TIMEOUTS
// // =============================================================
// const unsigned long TIMEOUT_SEM_CONEXAO_MS   = 300000;   // 5 minutos
// const unsigned long TIMEOUT_SEM_JSON_MS      = 300000;   // 5 minutos
// const unsigned long TIMEOUT_WIFI_MS          = 20000;
// const unsigned long INTERVALO_PISCA_MS       = 500;
// const unsigned long INTERVALO_KEEPALIVE_MS   = 10000;
// const unsigned long INTERVALO_NTP_RETRY_MS   = 30000;

// // =============================================================
// //  OBJETOS
// // =============================================================
// DHT dht(DHT_PIN, DHT_TYPE);
// WiFiClient espClient;
// PubSubClient mqtt(espClient);
// Preferences preferences;

// BLECharacteristic* charLog = nullptr;

// bool dispositivoConectado = false;
// bool jsonRecebido = false;
// bool modoConfiguracao = false;
// String jsonBuffer = "";

// // =============================================================
// //  ESTADO
// // =============================================================
// struct DailyReading {
//   int   count;
//   float sum;
// };
// DailyReading todayReadings = { 0, 0.0 };

// struct PendingDay {
//   bool  active;
//   char  date[11];
//   float average;
// };
// PendingDay pendingSend = { false, "", 0.0 };

// unsigned long lastHourlyReading = 0;
// unsigned long lastNtpSync       = 0;
// unsigned long lastNtpAttempt    = 0;
// bool          timeInitialized   = false;
// unsigned long lastPendingTry    = 0;
// unsigned long lastKeyCheck      = 0;
// bool          firstKeyCheckDone = false;

// // Forward declaration
// void entrarModoConfiguracao();

// // =============================================================
// //  LOGS PARA A APP (Notify)
// // =============================================================
// void enviarLog(String mensagem) {
//   Serial.println("[LOG] " + mensagem);
//   if (charLog != nullptr && dispositivoConectado) {
//     charLog->setValue(mensagem.c_str());
//     charLog->notify();
//   }
// }

// // =============================================================
// //  TÓPICOS MQTT
// // =============================================================
// String topicCommands() { return "devices/" + String(cfgDeviceId) + "/commands"; }
// String topicReadings() { return "devices/" + String(cfgDeviceId) + "/readings"; }

// // =============================================================
// //  LEITURA DE TEMPERATURA
// // =============================================================
// const bool USE_SIMULATED_READING = true;

// float readTemperature() {
//   if (USE_SIMULATED_READING) {
//     float temp = 18.0 + (random(0, 1000) / 100.0);
//     Serial.print("[SIMULADO] Temperatura: ");
//     Serial.println(temp);
//     return temp;
//   }
//   float temp = dht.readTemperature();
//   if (isnan(temp)) {
//     Serial.println("Falha ao ler DHT11!");
//     return NAN;
//   }
//   return temp;
// }

// // =============================================================
// //  CARREGAR / GUARDAR CONFIGURAÇÃO NA NVS
// // =============================================================
// void aplicarDefaults() {
//   cfgWifiSsid     = DEFAULT_WIFI_SSID;
//   cfgWifiPassword = DEFAULT_WIFI_PASSWORD;
//   cfgMqttServer   = DEFAULT_MQTT_SERVER;
//   cfgMqttPort     = DEFAULT_MQTT_PORT;
//   cfgMqttUser     = DEFAULT_MQTT_USER;
//   cfgMqttPassword = DEFAULT_MQTT_PASSWORD;
//   cfgApiHost      = DEFAULT_API_HOST;
//   cfgApiPort      = DEFAULT_API_PORT;
//   cfgDeviceId     = DEFAULT_DEVICE_ID;
//   cfgApiKey       = DEFAULT_API_KEY;
// }

// bool carregarConfiguracao() {
//   String json = preferences.getString("config", "");
//   if (json.length() == 0) {
//     Serial.println("NVS vazia. A usar valores por defeito.");
//     aplicarDefaults();
//     return false;
//   }

//   JsonDocument doc;
//   DeserializationError err = deserializeJson(doc, json);
//   if (err) {
//     Serial.print("Erro ao fazer parse do JSON da NVS: ");
//     Serial.println(err.c_str());
//     aplicarDefaults();
//     return false;
//   }

//   cfgWifiSsid     = doc["wifi"]["ssid"]     | DEFAULT_WIFI_SSID;
//   cfgWifiPassword = doc["wifi"]["password"] | DEFAULT_WIFI_PASSWORD;
//   cfgMqttServer   = doc["mqtt"]["server"]   | DEFAULT_MQTT_SERVER;
//   cfgMqttPort     = doc["mqtt"]["port"]     | DEFAULT_MQTT_PORT;
//   cfgMqttUser     = doc["mqtt"]["user"]     | DEFAULT_MQTT_USER;
//   cfgMqttPassword = doc["mqtt"]["password"] | DEFAULT_MQTT_PASSWORD;
//   cfgApiHost      = doc["api"]["host"]      | DEFAULT_API_HOST;
//   cfgApiPort      = doc["api"]["port"]      | DEFAULT_API_PORT;
//   cfgDeviceId     = doc["deviceId"]         | DEFAULT_DEVICE_ID;

//   cfgApiKey = preferences.getString("apiKey", "");
//   if (cfgApiKey.length() == 0) {
//     cfgApiKey = doc["apiKey"] | DEFAULT_API_KEY;
//     preferences.putString("apiKey", cfgApiKey);
//   }

//   Serial.println("Configuração carregada da NVS.");
//   return true;
// }

// bool guardarConfiguracaoJSON(String json) {
//   JsonDocument doc;
//   DeserializationError err = deserializeJson(doc, json);
//   if (err) {
//     enviarLog("ERRO: JSON invalido: " + String(err.c_str()));
//     return false;
//   }

//   if (!doc["wifi"]["ssid"] || String(doc["wifi"]["ssid"].as<String>()).length() == 0) {
//     enviarLog("ERRO: campo wifi.ssid e obrigatorio");
//     return false;
//   }

//   JsonDocument final;
//   JsonObject wifi = final["wifi"].to<JsonObject>();
//   JsonObject mqtt = final["mqtt"].to<JsonObject>();
//   JsonObject api = final["api"].to<JsonObject>();

//   wifi["ssid"] = doc["wifi"]["ssid"].as<String>();
//   String wifiPass = doc["wifi"]["password"] | "";
//   wifi["password"] = (wifiPass.length() > 0) ? wifiPass : cfgWifiPassword;

//   String mqttServer = doc["mqtt"]["server"] | "";
//   String mqttUser   = doc["mqtt"]["user"]   | "";
//   String mqttPass   = doc["mqtt"]["password"] | "";
//   int    mqttPort   = doc["mqtt"]["port"]   | 0;

//   mqtt["server"]   = (mqttServer.length() > 0) ? mqttServer : cfgMqttServer;
//   mqtt["port"]     = (mqttPort > 0) ? mqttPort : cfgMqttPort;
//   mqtt["user"]     = (mqttUser.length() > 0) ? mqttUser : cfgMqttUser;
//   mqtt["password"] = (mqttPass.length() > 0) ? mqttPass : cfgMqttPassword;

//   String apiHost = doc["api"]["host"] | "";
//   int    apiPort = doc["api"]["port"] | 0;

//   api["host"] = (apiHost.length() > 0) ? apiHost : cfgApiHost;
//   api["port"] = (apiPort > 0) ? apiPort : cfgApiPort;

//   int deviceId = doc["deviceId"] | 0;
//   final["deviceId"] = (deviceId > 0) ? deviceId : cfgDeviceId;

//   String finalJson;
//   serializeJson(final, finalJson);
//   preferences.putString("config", finalJson);

//   Serial.println("JSON final guardado: " + finalJson);

//   carregarConfiguracao();
//   enviarLog("OK: Configuracao guardada na NVS");
//   return true;
// }

// // =============================================================
// //  NTP
// // =============================================================
// void syncTime() {
//   Serial.println("A sincronizar hora via NTP...");
//   configTime(0, 0, "pool.ntp.org", "time.nist.gov");

//   struct tm timeinfo;
//   if (getLocalTime(&timeinfo, 3000)) {
//     timeInitialized = true;
//     lastNtpSync = millis();
//     Serial.print("Hora UTC sincronizada: ");
//     Serial.println(&timeinfo, "%Y-%m-%d %H:%M:%S");
//   } else {
//     Serial.println("Falha na sincronizacao NTP. Tentara novamente.");
//     timeInitialized = false;
//   }
// }

// bool getCurrentTime(struct tm& timeinfo) {
//   if (!getLocalTime(&timeinfo, 100)) return false;
//   return true;
// }

// String formatDate(struct tm& t) {
//   char buf[11];
//   strftime(buf, sizeof(buf), "%Y-%m-%d", &t);
//   return String(buf);
// }

// // =============================================================
// //  WI-FI
// // =============================================================
// bool ligarWiFi(unsigned long timeoutMs) {
//   Serial.print("A ligar ao Wi-Fi ");
//   Serial.println(cfgWifiSsid);
//   WiFi.mode(WIFI_STA);
//   WiFi.begin(cfgWifiSsid.c_str(), cfgWifiPassword.c_str());

//   unsigned long start = millis();
//   while (WiFi.status() != WL_CONNECTED && (millis() - start) < timeoutMs) {
//     if (digitalRead(BOTAO_CFG) == LOW) {
//       delay(50);
//       if (digitalRead(BOTAO_CFG) == LOW) {
//         Serial.println("\nBotao pressionado durante ligacao Wi-Fi. Modo config.");
//         entrarModoConfiguracao();
//         return false;
//       }
//     }
//     delay(100);
//     Serial.print(".");
//   }
//   Serial.println();

//   if (WiFi.status() == WL_CONNECTED) {
//     Serial.print("Wi-Fi ligado! IP: ");
//     Serial.println(WiFi.localIP());
//     digitalWrite(LED_WIFI, HIGH);
//     return true;
//   }
//   Serial.println("Falha ao ligar ao Wi-Fi.");
//   digitalWrite(LED_WIFI, LOW);
//   return false;
// }

// void ensureWifi() {
//   if (WiFi.status() == WL_CONNECTED) return;
//   Serial.println("Wi-Fi perdido. A reconectar...");
//   digitalWrite(LED_WIFI, LOW);
//   digitalWrite(LED_MQTT, LOW);
//   WiFi.disconnect();
//   if (ligarWiFi(10000)) {
//     timeInitialized = false;
//   }
// }

// // =============================================================
// //  MQTT
// // =============================================================
// void ensureMqtt() {
//   if (mqtt.connected()) return;

//   static unsigned long lastMqttAttempt = 0;
//   if (millis() - lastMqttAttempt < 10000) return;
//   lastMqttAttempt = millis();

//   // clientId único por tentativa (MAC + contador)
//   static unsigned int attemptCounter = 0;
//   attemptCounter++;
//   String clientId = "ESP32-" + String((uint32_t)ESP.getEfuseMac(), HEX) + "-" + String(attemptCounter);

//   Serial.print("A ligar ao MQTT (");
//   Serial.print(clientId);
//   Serial.print(")...");

//   if (mqtt.connect(clientId.c_str(), cfgMqttUser.c_str(), cfgMqttPassword.c_str())) {
//     Serial.println("ligado!");
//     mqtt.subscribe(topicCommands().c_str());
//     digitalWrite(LED_MQTT, HIGH);
//   } else {
//     Serial.print("falhou, rc=");
//     Serial.println(mqtt.state());
//     digitalWrite(LED_MQTT, LOW);
//   }
// }

// // =============================================================
// //  ENVIO HTTP
// // =============================================================
// bool sendDailyAverage(String date, float average) {
//   Serial.println("A enviar media diaria a API...");
//   Serial.print("  Data: ");
//   Serial.print(date);
//   Serial.print("  Media: ");
//   Serial.println(average, 2);

//   WiFiClientSecure client;
//   client.setInsecure();
//   client.setTimeout(20);

//   if (!client.connect(cfgApiHost.c_str(), cfgApiPort, 20)) {
//     Serial.println("  Falha ao ligar a API.");
//     return false;
//   }

//   String body = "{\"date\":\"" + date + "\",\"averageTemperature\":" +
//                 String(average, 2) + "}";

//   String request = String("POST /api/device/reading HTTP/1.1\r\n") +
//                    "Host: " + cfgApiHost + ":" + String(cfgApiPort) + "\r\n" +
//                    "X-Device-Key: " + cfgApiKey + "\r\n" +
//                    "Content-Type: application/json\r\n" +
//                    "Content-Length: " + String(body.length()) + "\r\n" +
//                    "Connection: close\r\n\r\n" +
//                    body;

//   client.print(request);

//   unsigned long start = millis();
//   while (client.available() == 0 && millis() - start < 15000) {
//     delay(100);
//   }

//   if (client.available() == 0) {
//     Serial.println("  Falha: sem resposta.");
//     client.stop();
//     return false;
//   }

//   String statusLine = client.readStringUntil('\n');
//   Serial.print("  Resposta: ");
//   Serial.println(statusLine);

//   while (client.available()) {
//     client.readStringUntil('\n');
//   }

//   bool success = statusLine.indexOf(" 200 ") > 0;
//   client.stop();
//   Serial.println(success ? "  Envio bem-sucedido." : "  Envio falhou.");
//   return success;
// }

// // =============================================================
// //  PROCESSAMENTO DIÁRIO
// // =============================================================
// void finalizeDayAndSend(struct tm& now) {
//   if (todayReadings.count == 0) {
//     Serial.println("Sem leituras para enviar.");
//     return;
//   }

//   time_t rawtime = mktime(&now);
//   rawtime -= 86400;
//   struct tm yesterday;
//   gmtime_r(&rawtime, &yesterday);
//   String date = formatDate(yesterday);

//   float average = todayReadings.sum / todayReadings.count;
//   Serial.print("Fim do dia. Media de ");
//   Serial.print(date);
//   Serial.print(": ");
//   Serial.println(average, 2);

//   if (sendDailyAverage(date, average)) {
//     todayReadings = { 0, 0.0 };
//   } else {
//     strncpy(pendingSend.date, date.c_str(), sizeof(pendingSend.date) - 1);
//     pendingSend.average = average;
//     pendingSend.active = true;
//     todayReadings = { 0, 0.0 };
//     Serial.println("Envio pendente guardado.");
//   }
// }

// void tryPendingSend() {
//   if (!pendingSend.active) return;
//   Serial.print("A tentar envio pendente de ");
//   Serial.println(pendingSend.date);
//   if (sendDailyAverage(String(pendingSend.date), pendingSend.average)) {
//     pendingSend.active = false;
//     pendingSend.date[0] = '\0';
//     pendingSend.average = 0.0;
//   }
// }

// // =============================================================
// //  TAREFAS
// // =============================================================
// void hourlyTask() {
//   float temp = readTemperature();
//   if (isnan(temp)) return;
//   todayReadings.sum += temp;
//   todayReadings.count++;
//   Serial.print("Leitura horaria: ");
//   Serial.print(temp, 2);
//   Serial.print(" C (total: ");
//   Serial.print(todayReadings.count);
//   Serial.println(")");
// }

// void dailyTask(struct tm& now) {
//   if (now.tm_hour == 0 && now.tm_min == 5) {
//     static int lastRunDay = -1;
//     if (lastRunDay != now.tm_mday) {
//       lastRunDay = now.tm_mday;
//       finalizeDayAndSend(now);
//     }
//   }
// }

// // =============================================================
// //  CALLBACK MQTT
// // =============================================================
// void onMqttMessage(char* topic, byte* payload, unsigned int length) {
//   String message;
//   for (unsigned int i = 0; i < length; i++) message += (char)payload[i];

//   Serial.print("MQTT recebido: ");
//   Serial.println(message);

//   if (message == "read_now") {
//     float temp = readTemperature();
//     if (isnan(temp)) return;
//     String tempStr = String(temp, 2);
//     mqtt.publish(topicReadings().c_str(), tempStr.c_str());
//     Serial.print("Leitura enviada via MQTT: ");
//     Serial.println(tempStr);
//   }
//   else if (message == "send_now") {
//     if (todayReadings.count > 0) {
//       float average = todayReadings.sum / todayReadings.count;
//       struct tm now;
//       String today = getCurrentTime(now) ? formatDate(now) : "2026-01-01";
//       if (sendDailyAverage(today, average)) {
//         todayReadings = { 0, 0.0 };
//       }
//     }
//   }
// }

// // =============================================================
// //  ROTAÇÃO DE CHAVE
// // =============================================================
// bool confirmKeyRotation(String newKey) {
//   WiFiClientSecure client;
//   client.setInsecure();
//   client.setTimeout(20);

//   if (!client.connect(cfgApiHost.c_str(), cfgApiPort, 20)) return false;

//   String request = String("POST /api/device/confirm-key HTTP/1.1\r\n") +
//                    "Host: " + cfgApiHost + ":" + String(cfgApiPort) + "\r\n" +
//                    "X-Device-Key: " + newKey + "\r\n" +
//                    "Content-Length: 0\r\n" +
//                    "Connection: close\r\n\r\n";

//   client.print(request);

//   unsigned long start = millis();
//   while (client.available() == 0 && millis() - start < 15000) {
//     delay(100);
//   }

//   if (client.available() == 0) {
//     client.stop();
//     return false;
//   }

//   String statusLine = client.readStringUntil('\n');
//   bool success = statusLine.indexOf(" 200 ") > 0;
//   client.stop();
//   return success;
// }

// bool checkKeyRotation() {
//   Serial.println("A verificar rotacao de chave...");

//   WiFiClientSecure client;
//   client.setInsecure();
//   client.setTimeout(20);

//   if (!client.connect(cfgApiHost.c_str(), cfgApiPort, 20)) {
//     Serial.println("  Falha ao ligar a API.");
//     return false;
//   }

//   String request = String("GET /api/device/config HTTP/1.1\r\n") +
//                    "Host: " + cfgApiHost + ":" + String(cfgApiPort) + "\r\n" +
//                    "X-Device-Key: " + cfgApiKey + "\r\n" +
//                    "Connection: close\r\n\r\n";

//   client.print(request);

//   unsigned long start = millis();
//   while (client.available() == 0 && millis() - start < 15000) {
//     delay(100);
//   }

//   if (client.available() == 0) {
//     client.stop();
//     return false;
//   }

//   String response = "";
//   while (client.available()) {
//     response += client.readStringUntil('\n');
//   }
//   client.stop();

//   if (response.indexOf("\"keyRotationPending\":true") > 0) {
//     int keyStart = response.indexOf("\"newApiKey\":\"");
//     if (keyStart < 0) return false;
//     keyStart += 13;
//     int keyEnd = response.indexOf("\"", keyStart);
//     if (keyEnd < 0) return false;

//     String newKey = response.substring(keyStart, keyEnd);

//     if (confirmKeyRotation(newKey)) {
//       cfgApiKey = newKey;
//       preferences.putString("apiKey", cfgApiKey);
//       Serial.println("  Nova chave adotada.");
//       return true;
//     }
//   }
//   return false;
// }

// // =============================================================
// //  BLE — CALLBACKS
// // =============================================================
// class ServidorCallbacks : public BLEServerCallbacks {
//   void onConnect(BLEServer* server) override {
//     Serial.println("BLE: cliente conectado");
//     dispositivoConectado = true;
//     digitalWrite(LED_CONFIG, HIGH);
//     enviarLog("INFO: Dispositivo conectado a app");
//   }
//   void onDisconnect(BLEServer* server) override {
//     Serial.println("BLE: cliente desconectado");
//     dispositivoConectado = false;
//     if (modoConfiguracao) {
//       digitalWrite(LED_CONFIG, LOW);
//     }
//   }
// };

// class ConfigCallbacks : public BLECharacteristicCallbacks {
//   void onWrite(BLECharacteristic* characteristic) override {
//     String valor = characteristic->getValue();
//     if (valor.length() == 0) return;

//     Serial.println("BLE: JSON recebido");
//     enviarLog("INFO: JSON recebido (" + String(valor.length()) + " bytes)");

//     if (guardarConfiguracaoJSON(valor)) {
//       jsonRecebido = true;
//       enviarLog("INFO: A aplicar configuracao e reiniciar...");
//       delay(3000);
//       ESP.restart();
//     } else {
//       enviarLog("ERRO: Falha ao guardar configuracao. Tenta novamente.");
//     }
//   }
// };

// class CancelCallbacks : public BLECharacteristicCallbacks {
//   void onWrite(BLECharacteristic* characteristic) override {
//     String valor = characteristic->getValue();
//     if (valor == "cancel") {
//       Serial.println("BLE: cancelamento recebido");
//       enviarLog("INFO: Configuracao cancelada pela app");
//       delay(3000);
//       ESP.restart();
//     }
//   }
// };

// // =============================================================
// //  MODO CONFIGURAÇÃO
// // =============================================================
// void entrarModoConfiguracao() {
//   Serial.println("=== MODO CONFIGURACAO ===");
//   modoConfiguracao = true;

//   mqtt.disconnect();
//   WiFi.disconnect(false);
//   WiFi.mode(WIFI_STA);
//   delay(100);

//   digitalWrite(LED_MQTT, LOW);
//   digitalWrite(LED_WIFI, LOW);

//   String nomeBLE = "PROV-Sensor" + String(cfgDeviceId);
//   BLEDevice::init(nomeBLE.c_str());
//   BLEServer* server = BLEDevice::createServer();
//   server->setCallbacks(new ServidorCallbacks());

//   BLEService* service = server->createService(SERVICE_UUID);

//   BLECharacteristic* charConfig = service->createCharacteristic(
//       CHAR_CONFIG_UUID,
//       BLECharacteristic::PROPERTY_WRITE);
//   charConfig->setCallbacks(new ConfigCallbacks());

//   charLog = service->createCharacteristic(
//       CHAR_LOG_UUID,
//       BLECharacteristic::PROPERTY_NOTIFY);
//   charLog->addDescriptor(new BLE2902());

//   BLECharacteristic* charCancel = service->createCharacteristic(
//       CHAR_CANCEL_UUID,
//       BLECharacteristic::PROPERTY_WRITE);
//   charCancel->setCallbacks(new CancelCallbacks());

//   service->start();
//   BLEAdvertising* advertising = BLEDevice::getAdvertising();
//   advertising->addServiceUUID(SERVICE_UUID);
//   advertising->start();

//   enviarLog("INFO: Modo configuracao ativo. Nome BLE: " + nomeBLE);
//   enviarLog("INFO: Aguardando conexao da app (5 minutos)...");

//   unsigned long inicio = millis();
//   unsigned long ultimaPisca = 0;
//   unsigned long ultimoKeepalive = 0;
//   bool ledAceso = false;
//   bool dadosEnviados = false;

//   while (millis() - inicio < TIMEOUT_SEM_CONEXAO_MS) {
//     if (!dispositivoConectado) {
//       if (millis() - ultimaPisca > INTERVALO_PISCA_MS) {
//         ultimaPisca = millis();
//         ledAceso = !ledAceso;
//         digitalWrite(LED_CONFIG, ledAceso ? HIGH : LOW);
//       }
//       dadosEnviados = false;
//     } else {
//       digitalWrite(LED_CONFIG, HIGH);

//       if (!dadosEnviados) {
//         dadosEnviados = true;
//         delay(300);
//         enviarLog("INFO: SSID atual: " + cfgWifiSsid);
//         enviarLog("INFO: MQTT: " + cfgMqttServer + ":" + String(cfgMqttPort) + " (user: " + cfgMqttUser + ")");
//         enviarLog("INFO: API: " + cfgApiHost + ":" + String(cfgApiPort));
//         enviarLog("INFO: Device ID: " + String(cfgDeviceId));
//         ultimoKeepalive = millis();
//       }

//       if (millis() - ultimoKeepalive > INTERVALO_KEEPALIVE_MS) {
//         ultimoKeepalive = millis();
//         if (charLog != nullptr) {
//           charLog->setValue(" ");
//           charLog->notify();
//         }
//       }

//       static unsigned long conexaoInicio = 0;
//       if (conexaoInicio == 0) conexaoInicio = millis();
//       if (millis() - conexaoInicio > TIMEOUT_SEM_JSON_MS) {
//         enviarLog("ERRO: Timeout - JSON nao recebido em 5 minutos");
//         delay(500);
//         ESP.restart();
//       }
//     }
//     delay(50);
//   }

//   Serial.println("Timeout do modo configuracao. A reiniciar...");
//   digitalWrite(LED_CONFIG, LOW);
//   BLEDevice::deinit(true);
//   delay(500);
//   ESP.restart();
// }

// // =============================================================
// //  SETUP
// // =============================================================
// void setup() {
//   Serial.begin(115200);
//   delay(1000);
//   Serial.println();
//   Serial.println("=== WeatherStationNode a iniciar ===");

//   randomSeed(esp_random());

//   pinMode(LED_POWER, OUTPUT);
//   pinMode(LED_MQTT, OUTPUT);
//   pinMode(LED_WIFI, OUTPUT);
//   pinMode(LED_CONFIG, OUTPUT);
//   pinMode(BOTAO_CFG, INPUT_PULLUP);

//   digitalWrite(LED_POWER, HIGH);
//   digitalWrite(LED_MQTT, LOW);
//   digitalWrite(LED_WIFI, LOW);
//   digitalWrite(LED_CONFIG, LOW);

//   delay(1000);
//   pinMode(DHT_PIN, INPUT);
//   dht.begin();

//   preferences.begin("weather", false);

//   carregarConfiguracao();

//   if (digitalRead(BOTAO_CFG) == LOW) {
//     Serial.println("Botao de configuracao pressionado no arranque.");
//     delay(100);
//     if (digitalRead(BOTAO_CFG) == LOW) {
//       entrarModoConfiguracao();
//       return;
//     }
//   }

//   if (!ligarWiFi(TIMEOUT_WIFI_MS)) {
//     Serial.println("Wi-Fi falhou. Continuar sem rede (para diagnostico).");
//   } else {
//     delay(2000);
//   }

//   Serial.print("Wi-Fi status: ");
//   Serial.println(WiFi.status());
//   Serial.print("IP local: ");
//   Serial.println(WiFi.localIP());
//   Serial.print("Gateway: ");
//   Serial.println(WiFi.gatewayIP());
//   Serial.print("DNS: ");
//   Serial.println(WiFi.dnsIP());
//   Serial.print("RSSI: ");
//   Serial.println(WiFi.RSSI());

//   IPAddress ipTeste;
//   if (WiFi.hostByName(cfgMqttServer.c_str(), ipTeste)) {
//     Serial.print("DNS resolve ");
//     Serial.print(cfgMqttServer);
//     Serial.print(" para: ");
//     Serial.println(ipTeste);
//   } else {
//     Serial.print("ERRO: DNS NAO resolve ");
//     Serial.println(cfgMqttServer);
//   }

//   mqtt.setServer(cfgMqttServer.c_str(), cfgMqttPort);
//   mqtt.setCallback(onMqttMessage);
//   mqtt.setKeepAlive(60);

//   if (WiFi.status() == WL_CONNECTED) {
//     syncTime();
//     if (timeInitialized) {
//       checkKeyRotation();
//       lastKeyCheck = millis();
//       firstKeyCheckDone = true;
//     }
//     hourlyTask();
//     lastHourlyReading = millis();
//   }

//   Serial.println("=== Pronto ===");
// }

// // =============================================================
// //  LOOP
// // =============================================================
// void loop() {
//   if (digitalRead(BOTAO_CFG) == LOW) {
//     delay(50);
//     if (digitalRead(BOTAO_CFG) == LOW) {
//       Serial.println("Botao de configuracao pressionado. A entrar em modo config.");
//       entrarModoConfiguracao();
//       return;
//     }
//   }

//   ensureWifi();
//   ensureMqtt();
//   mqtt.loop();

//   if (WiFi.status() == WL_CONNECTED) {
//     if (!timeInitialized && (millis() - lastNtpAttempt > INTERVALO_NTP_RETRY_MS)) {
//       lastNtpAttempt = millis();
//       syncTime();
//     }

//     if (timeInitialized && (millis() - lastNtpSync > 6UL * 3600UL * 1000UL)) {
//       syncTime();
//     }

//     if (timeInitialized && (millis() - lastHourlyReading >= 3600UL * 1000UL)) {
//       lastHourlyReading = millis();
//       hourlyTask();
//     }

//     if (timeInitialized && firstKeyCheckDone &&
//         (millis() - lastKeyCheck > 24UL * 3600UL * 1000UL)) {
//       lastKeyCheck = millis();
//       checkKeyRotation();
//     }

//     if (timeInitialized) {
//       struct tm now;
//       if (getCurrentTime(now)) {
//         dailyTask(now);
//       }
//     }

//     if (pendingSend.active && (millis() - lastPendingTry > 3600UL * 1000UL)) {
//       lastPendingTry = millis();
//       tryPendingSend();
//     }
//   } else {
//     digitalWrite(LED_MQTT, LOW);
//     digitalWrite(LED_WIFI, LOW);
//   }

//   delay(50);
// }




#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <DHT.h>
#include <time.h>
#include <Preferences.h>
#include <ArduinoJson.h>
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>
#include "mqtt_client.h"

// =============================================================
//  VALORES POR DEFEITO (usados se a NVS estiver vazia)
// =============================================================
const char* DEFAULT_WIFI_SSID     = "MEO-D775E0";
const char* DEFAULT_WIFI_PASSWORD = "571c6ae4d6";
const char* DEFAULT_MQTT_SERVER   = "ritoluis.duckdns.org";
const int   DEFAULT_MQTT_PORT     = 1883;
const char* DEFAULT_MQTT_USER     = "SensorJardim";
const char* DEFAULT_MQTT_PASSWORD = "1978?Capicua";
const char* DEFAULT_API_HOST      = "ritoluis.duckdns.org";
const int   DEFAULT_API_PORT      = 443;
const int   DEFAULT_DEVICE_ID     = 1;
const char* DEFAULT_API_KEY       = "dev_N7YC3vBN4JTbebYrkn4tTfbfe75G45tQ57Qv7vk70cA";

// =============================================================
//  VARIÁVEIS DE CONFIGURAÇÃO (carregadas da NVS)
// =============================================================
String cfgWifiSsid;
String cfgWifiPassword;
String cfgMqttServer;
int    cfgMqttPort;
String cfgMqttUser;
String cfgMqttPassword;
String cfgApiHost;
int    cfgApiPort;
int    cfgDeviceId;
String cfgApiKey;

// =============================================================
//  PINOS
// =============================================================
#define DHT_PIN    25
#define DHT_TYPE   DHT11
#define LED_POWER  26
#define LED_MQTT   27
#define LED_WIFI   32
#define LED_CONFIG 33
#define BOTAO_CFG  14

// =============================================================
//  BLE — UUIDs
// =============================================================
#define SERVICE_UUID        "0000A001-0000-1000-8000-00805F9B34FB"
#define CHAR_CONFIG_UUID    "0000A002-0000-1000-8000-00805F9B34FB"
#define CHAR_LOG_UUID       "0000A003-0000-1000-8000-00805F9B34FB"
#define CHAR_CANCEL_UUID    "0000A004-0000-1000-8000-00805F9B34FB"

// =============================================================
//  TIMEOUTS
// =============================================================
const unsigned long TIMEOUT_SEM_CONEXAO_MS   = 300000;
const unsigned long TIMEOUT_SEM_JSON_MS      = 300000;
const unsigned long TIMEOUT_WIFI_MS          = 20000;
const unsigned long INTERVALO_PISCA_MS       = 500;
const unsigned long INTERVALO_KEEPALIVE_MS   = 10000;
const unsigned long INTERVALO_NTP_RETRY_MS   = 30000;

// =============================================================
//  OBJETOS
// =============================================================
DHT dht(DHT_PIN, DHT_TYPE);
WiFiClient espClient;
Preferences preferences;
static esp_mqtt_client_handle_t mqtt_client = nullptr;

BLECharacteristic* charLog = nullptr;

bool dispositivoConectado = false;
bool jsonRecebido = false;
bool modoConfiguracao = false;
String jsonBuffer = "";

// =============================================================
//  ESTADO
// =============================================================
struct DailyReading {
  int   count;
  float sum;
};
DailyReading todayReadings = { 0, 0.0 };

struct PendingDay {
  bool  active;
  char  date[11];
  float average;
};
PendingDay pendingSend = { false, "", 0.0 };

unsigned long lastHourlyReading = 0;
unsigned long lastNtpSync       = 0;
unsigned long lastNtpAttempt    = 0;
bool          timeInitialized   = false;
unsigned long lastPendingTry    = 0;
unsigned long lastKeyCheck      = 0;
bool          firstKeyCheckDone = false;

// Forward declaration
void entrarModoConfiguracao();

// =============================================================
//  LOGS PARA A APP (Notify)
// =============================================================
void enviarLog(String mensagem) {
  Serial.println("[LOG] " + mensagem);
  if (charLog != nullptr && dispositivoConectado) {
    charLog->setValue(mensagem.c_str());
    charLog->notify();
  }
}

// =============================================================
//  TÓPICOS MQTT
// =============================================================
String topicCommands() { return "devices/" + String(cfgDeviceId) + "/commands"; }
String topicReadings() { return "devices/" + String(cfgDeviceId) + "/readings"; }

// =============================================================
//  LEITURA DE TEMPERATURA
// =============================================================
const bool USE_SIMULATED_READING = true;

float readTemperature() {
  if (USE_SIMULATED_READING) {
    float temp = 18.0 + (random(0, 1000) / 100.0);
    Serial.print("[SIMULADO] Temperatura: ");
    Serial.println(temp);
    return temp;
  }
  float temp = dht.readTemperature();
  if (isnan(temp)) {
    Serial.println("Falha ao ler DHT11!");
    return NAN;
  }
  return temp;
}

// =============================================================
//  CARREGAR / GUARDAR CONFIGURAÇÃO NA NVS
// =============================================================
void aplicarDefaults() {
  cfgWifiSsid     = DEFAULT_WIFI_SSID;
  cfgWifiPassword = DEFAULT_WIFI_PASSWORD;
  cfgMqttServer   = DEFAULT_MQTT_SERVER;
  cfgMqttPort     = DEFAULT_MQTT_PORT;
  cfgMqttUser     = DEFAULT_MQTT_USER;
  cfgMqttPassword = DEFAULT_MQTT_PASSWORD;
  cfgApiHost      = DEFAULT_API_HOST;
  cfgApiPort      = DEFAULT_API_PORT;
  cfgDeviceId     = DEFAULT_DEVICE_ID;
  cfgApiKey       = DEFAULT_API_KEY;
}

bool carregarConfiguracao() {
  String json = preferences.getString("config", "");
  if (json.length() == 0) {
    Serial.println("NVS vazia. A usar valores por defeito.");
    aplicarDefaults();
    return false;
  }

  JsonDocument doc;
  DeserializationError err = deserializeJson(doc, json);
  if (err) {
    Serial.print("Erro ao fazer parse do JSON da NVS: ");
    Serial.println(err.c_str());
    aplicarDefaults();
    return false;
  }

  cfgWifiSsid     = doc["wifi"]["ssid"]     | DEFAULT_WIFI_SSID;
  cfgWifiPassword = doc["wifi"]["password"] | DEFAULT_WIFI_PASSWORD;
  cfgMqttServer   = doc["mqtt"]["server"]   | DEFAULT_MQTT_SERVER;
  cfgMqttPort     = doc["mqtt"]["port"]     | DEFAULT_MQTT_PORT;
  cfgMqttUser     = doc["mqtt"]["user"]     | DEFAULT_MQTT_USER;
  cfgMqttPassword = doc["mqtt"]["password"] | DEFAULT_MQTT_PASSWORD;
  cfgApiHost      = doc["api"]["host"]      | DEFAULT_API_HOST;
  cfgApiPort      = doc["api"]["port"]      | DEFAULT_API_PORT;
  cfgDeviceId     = doc["deviceId"]         | DEFAULT_DEVICE_ID;

  cfgApiKey = preferences.getString("apiKey", "");
  if (cfgApiKey.length() == 0) {
    cfgApiKey = doc["apiKey"] | DEFAULT_API_KEY;
    preferences.putString("apiKey", cfgApiKey);
  }

  Serial.println("Configuração carregada da NVS.");
  return true;
}

bool guardarConfiguracaoJSON(String json) {
  JsonDocument doc;
  DeserializationError err = deserializeJson(doc, json);
  if (err) {
    enviarLog("ERRO: JSON invalido: " + String(err.c_str()));
    return false;
  }

  if (!doc["wifi"]["ssid"] || String(doc["wifi"]["ssid"].as<String>()).length() == 0) {
    enviarLog("ERRO: campo wifi.ssid e obrigatorio");
    return false;
  }

  JsonDocument final;
  JsonObject wifi = final["wifi"].to<JsonObject>();
  JsonObject mqtt = final["mqtt"].to<JsonObject>();
  JsonObject api = final["api"].to<JsonObject>();

  wifi["ssid"] = doc["wifi"]["ssid"].as<String>();
  String wifiPass = doc["wifi"]["password"] | "";
  wifi["password"] = (wifiPass.length() > 0) ? wifiPass : cfgWifiPassword;

  String mqttServer = doc["mqtt"]["server"] | "";
  String mqttUser   = doc["mqtt"]["user"]   | "";
  String mqttPass   = doc["mqtt"]["password"] | "";
  int    mqttPort   = doc["mqtt"]["port"]   | 0;

  mqtt["server"]   = (mqttServer.length() > 0) ? mqttServer : cfgMqttServer;
  mqtt["port"]     = (mqttPort > 0) ? mqttPort : cfgMqttPort;
  mqtt["user"]     = (mqttUser.length() > 0) ? mqttUser : cfgMqttUser;
  mqtt["password"] = (mqttPass.length() > 0) ? mqttPass : cfgMqttPassword;

  String apiHost = doc["api"]["host"] | "";
  int    apiPort = doc["api"]["port"] | 0;

  api["host"] = (apiHost.length() > 0) ? apiHost : cfgApiHost;
  api["port"] = (apiPort > 0) ? apiPort : cfgApiPort;

  int deviceId = doc["deviceId"] | 0;
  final["deviceId"] = (deviceId > 0) ? deviceId : cfgDeviceId;

  String finalJson;
  serializeJson(final, finalJson);
  preferences.putString("config", finalJson);

  Serial.println("JSON final guardado: " + finalJson);

  carregarConfiguracao();
  enviarLog("OK: Configuracao guardada na NVS");
  return true;
}

// =============================================================
//  NTP
// =============================================================
void syncTime() {
  Serial.println("A sincronizar hora via NTP...");
  configTime(0, 0, "pool.ntp.org", "time.nist.gov");

  struct tm timeinfo;
  if (getLocalTime(&timeinfo, 3000)) {
    timeInitialized = true;
    lastNtpSync = millis();
    Serial.print("Hora UTC sincronizada: ");
    Serial.println(&timeinfo, "%Y-%m-%d %H:%M:%S");
  } else {
    Serial.println("Falha na sincronizacao NTP. Tentara novamente.");
    timeInitialized = false;
  }
}

bool getCurrentTime(struct tm& timeinfo) {
  if (!getLocalTime(&timeinfo, 100)) return false;
  return true;
}

String formatDate(struct tm& t) {
  char buf[11];
  strftime(buf, sizeof(buf), "%Y-%m-%d", &t);
  return String(buf);
}

// =============================================================
//  WI-FI
// =============================================================
bool ligarWiFi(unsigned long timeoutMs) {
  Serial.print("A ligar ao Wi-Fi ");
  Serial.println(cfgWifiSsid);
  WiFi.mode(WIFI_STA);
  WiFi.begin(cfgWifiSsid.c_str(), cfgWifiPassword.c_str());

  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED && (millis() - start) < timeoutMs) {
    if (digitalRead(BOTAO_CFG) == LOW) {
      delay(50);
      if (digitalRead(BOTAO_CFG) == LOW) {
        Serial.println("\nBotao pressionado durante ligacao Wi-Fi. Modo config.");
        entrarModoConfiguracao();
        return false;
      }
    }
    delay(100);
    Serial.print(".");
  }
  Serial.println();

  if (WiFi.status() == WL_CONNECTED) {
    Serial.print("Wi-Fi ligado! IP: ");
    Serial.println(WiFi.localIP());
    digitalWrite(LED_WIFI, HIGH);
    return true;
  }
  Serial.println("Falha ao ligar ao Wi-Fi.");
  digitalWrite(LED_WIFI, LOW);
  return false;
}

void ensureWifi() {
  if (WiFi.status() == WL_CONNECTED) return;
  Serial.println("Wi-Fi perdido. A reconectar...");
  digitalWrite(LED_WIFI, LOW);
  digitalWrite(LED_MQTT, LOW);
  WiFi.disconnect();
  if (ligarWiFi(10000)) {
    timeInitialized = false;
  }
}

// =============================================================
//  MQTT (esp-mqtt — reconexão automática)
// =============================================================
static void mqtt_event_handler(void *handler_args, esp_event_base_t base, int32_t event_id, void *event_data) {
  auto *event = (esp_mqtt_event_handle_t)event_data;

  switch ((esp_mqtt_event_id_t)event_id) {
    case MQTT_EVENT_CONNECTED:
      Serial.println("MQTT ligado!");
      esp_mqtt_client_subscribe(mqtt_client, topicCommands().c_str(), 1);
      digitalWrite(LED_MQTT, HIGH);
      break;

    case MQTT_EVENT_DISCONNECTED:
      Serial.println("MQTT desligado.");
      digitalWrite(LED_MQTT, LOW);
      break;

    case MQTT_EVENT_DATA: {
      String message;
      for (int i = 0; i < event->data_len; i++) message += (char)event->data[i];

      Serial.print("MQTT recebido: ");
      Serial.println(message);

      if (message == "read_now") {
        float temp = readTemperature();
        if (isnan(temp)) break;
        String tempStr = String(temp, 2);
        esp_mqtt_client_publish(mqtt_client, topicReadings().c_str(), tempStr.c_str(), 0, 1, 0);
        Serial.print("Leitura enviada via MQTT: ");
        Serial.println(tempStr);
      }
      else if (message == "send_now") {
        if (todayReadings.count > 0) {
          float average = todayReadings.sum / todayReadings.count;
          struct tm now;
          String today = getCurrentTime(now) ? formatDate(now) : "2026-01-01";
          if (sendDailyAverage(today, average)) {
            todayReadings = { 0, 0.0 };
          }
        }
      }
      break;
    }

    case MQTT_EVENT_ERROR:
      Serial.println("MQTT erro.");
      break;

    default:
      break;
  }
}

void iniciarMqtt() {
  if (mqtt_client != nullptr) return;

  String uri = "mqtt://" + cfgMqttServer + ":" + String(cfgMqttPort);

  static unsigned int attemptCounter = 0;
  attemptCounter++;
  String clientId = "ESP32-" + String((uint32_t)ESP.getEfuseMac(), HEX) + "-" + String(attemptCounter);

  Serial.print("MQTT: clientId = ");
  Serial.println(clientId);

  esp_mqtt_client_config_t cfg = {};
  cfg.broker.address.uri = uri.c_str();
  cfg.credentials.client_id = clientId.c_str();
  cfg.credentials.username = cfgMqttUser.c_str();
  cfg.credentials.authentication.password = cfgMqttPassword.c_str();
  cfg.session.keepalive = 60;
  cfg.network.disable_auto_reconnect = false;
  cfg.network.reconnect_timeout_ms = 10000;

  mqtt_client = esp_mqtt_client_init(&cfg);
  esp_mqtt_client_register_event(mqtt_client, MQTT_EVENT_ANY, mqtt_event_handler, nullptr);
  esp_mqtt_client_start(mqtt_client);
}

// =============================================================
//  ENVIO HTTP
// =============================================================
bool sendDailyAverage(String date, float average) {
  Serial.println("A enviar media diaria a API...");
  Serial.print("  Data: ");
  Serial.print(date);
  Serial.print("  Media: ");
  Serial.println(average, 2);

  WiFiClientSecure client;
  client.setInsecure();
  client.setTimeout(20);

  if (!client.connect(cfgApiHost.c_str(), cfgApiPort, 20)) {
    Serial.println("  Falha ao ligar a API.");
    return false;
  }

  String body = "{\"date\":\"" + date + "\",\"averageTemperature\":" +
                String(average, 2) + "}";

  String request = String("POST /api/device/reading HTTP/1.1\r\n") +
                   "Host: " + cfgApiHost + ":" + String(cfgApiPort) + "\r\n" +
                   "X-Device-Key: " + cfgApiKey + "\r\n" +
                   "Content-Type: application/json\r\n" +
                   "Content-Length: " + String(body.length()) + "\r\n" +
                   "Connection: close\r\n\r\n" +
                   body;

  client.print(request);

  unsigned long start = millis();
  while (client.available() == 0 && millis() - start < 15000) {
    delay(100);
  }

  if (client.available() == 0) {
    Serial.println("  Falha: sem resposta.");
    client.stop();
    return false;
  }

  String statusLine = client.readStringUntil('\n');
  Serial.print("  Resposta: ");
  Serial.println(statusLine);

  while (client.available()) {
    client.readStringUntil('\n');
  }

  bool success = statusLine.indexOf(" 200 ") > 0;
  client.stop();
  Serial.println(success ? "  Envio bem-sucedido." : "  Envio falhou.");
  return success;
}

// =============================================================
//  PROCESSAMENTO DIÁRIO
// =============================================================
void finalizeDayAndSend(struct tm& now) {
  if (todayReadings.count == 0) {
    Serial.println("Sem leituras para enviar.");
    return;
  }

  time_t rawtime = mktime(&now);
  rawtime -= 86400;
  struct tm yesterday;
  gmtime_r(&rawtime, &yesterday);
  String date = formatDate(yesterday);

  float average = todayReadings.sum / todayReadings.count;
  Serial.print("Fim do dia. Media de ");
  Serial.print(date);
  Serial.print(": ");
  Serial.println(average, 2);

  if (sendDailyAverage(date, average)) {
    todayReadings = { 0, 0.0 };
  } else {
    strncpy(pendingSend.date, date.c_str(), sizeof(pendingSend.date) - 1);
    pendingSend.average = average;
    pendingSend.active = true;
    todayReadings = { 0, 0.0 };
    Serial.println("Envio pendente guardado.");
  }
}

void tryPendingSend() {
  if (!pendingSend.active) return;
  Serial.print("A tentar envio pendente de ");
  Serial.println(pendingSend.date);
  if (sendDailyAverage(String(pendingSend.date), pendingSend.average)) {
    pendingSend.active = false;
    pendingSend.date[0] = '\0';
    pendingSend.average = 0.0;
  }
}

// =============================================================
//  TAREFAS
// =============================================================
void hourlyTask() {
  float temp = readTemperature();
  if (isnan(temp)) return;
  todayReadings.sum += temp;
  todayReadings.count++;
  Serial.print("Leitura horaria: ");
  Serial.print(temp, 2);
  Serial.print(" C (total: ");
  Serial.print(todayReadings.count);
  Serial.println(")");
}

void dailyTask(struct tm& now) {
  if (now.tm_hour == 0 && now.tm_min == 5) {
    static int lastRunDay = -1;
    if (lastRunDay != now.tm_mday) {
      lastRunDay = now.tm_mday;
      finalizeDayAndSend(now);
    }
  }
}

// =============================================================
//  ROTAÇÃO DE CHAVE
// =============================================================
bool confirmKeyRotation(String newKey) {
  WiFiClientSecure client;
  client.setInsecure();
  client.setTimeout(20);

  if (!client.connect(cfgApiHost.c_str(), cfgApiPort, 20)) return false;

  String request = String("POST /api/device/confirm-key HTTP/1.1\r\n") +
                   "Host: " + cfgApiHost + ":" + String(cfgApiPort) + "\r\n" +
                   "X-Device-Key: " + newKey + "\r\n" +
                   "Content-Length: 0\r\n" +
                   "Connection: close\r\n\r\n";

  client.print(request);

  unsigned long start = millis();
  while (client.available() == 0 && millis() - start < 15000) {
    delay(100);
  }

  if (client.available() == 0) {
    client.stop();
    return false;
  }

  String statusLine = client.readStringUntil('\n');
  bool success = statusLine.indexOf(" 200 ") > 0;
  client.stop();
  return success;
}

bool checkKeyRotation() {
  Serial.println("A verificar rotacao de chave...");

  WiFiClientSecure client;
  client.setInsecure();
  client.setTimeout(20);

  if (!client.connect(cfgApiHost.c_str(), cfgApiPort, 20)) {
    Serial.println("  Falha ao ligar a API.");
    return false;
  }

  String request = String("GET /api/device/config HTTP/1.1\r\n") +
                   "Host: " + cfgApiHost + ":" + String(cfgApiPort) + "\r\n" +
                   "X-Device-Key: " + cfgApiKey + "\r\n" +
                   "Connection: close\r\n\r\n";

  client.print(request);

  unsigned long start = millis();
  while (client.available() == 0 && millis() - start < 15000) {
    delay(100);
  }

  if (client.available() == 0) {
    client.stop();
    return false;
  }

  String response = "";
  while (client.available()) {
    response += client.readStringUntil('\n');
  }
  client.stop();

  if (response.indexOf("\"keyRotationPending\":true") > 0) {
    int keyStart = response.indexOf("\"newApiKey\":\"");
    if (keyStart < 0) return false;
    keyStart += 13;
    int keyEnd = response.indexOf("\"", keyStart);
    if (keyEnd < 0) return false;

    String newKey = response.substring(keyStart, keyEnd);

    if (confirmKeyRotation(newKey)) {
      cfgApiKey = newKey;
      preferences.putString("apiKey", cfgApiKey);
      Serial.println("  Nova chave adotada.");
      return true;
    }
  }
  return false;
}

// =============================================================
//  BLE — CALLBACKS
// =============================================================
class ServidorCallbacks : public BLEServerCallbacks {
  void onConnect(BLEServer* server) override {
    Serial.println("BLE: cliente conectado");
    dispositivoConectado = true;
    digitalWrite(LED_CONFIG, HIGH);
    enviarLog("INFO: Dispositivo conectado a app");
  }
  void onDisconnect(BLEServer* server) override {
    Serial.println("BLE: cliente desconectado");
    dispositivoConectado = false;
    if (modoConfiguracao) {
      digitalWrite(LED_CONFIG, LOW);
    }
  }
};

class ConfigCallbacks : public BLECharacteristicCallbacks {
  void onWrite(BLECharacteristic* characteristic) override {
    String valor = characteristic->getValue();
    if (valor.length() == 0) return;

    jsonBuffer += valor;

    if (jsonBuffer.endsWith("}")) {
      String jsonFinal = jsonBuffer;
      jsonBuffer = "";
      Serial.println("BLE: JSON completo (" + String(jsonFinal.length()) + " bytes)");
      enviarLog("INFO: JSON recebido (" + String(jsonFinal.length()) + " bytes)");

      if (guardarConfiguracaoJSON(jsonFinal)) {
        enviarLog("INFO: A aplicar e reiniciar...");
        delay(5000);
        ESP.restart();
      } else {
        enviarLog("ERRO: Falha ao guardar.");
      }
    } else {
      Serial.println("BLE: pedaco (" + String(valor.length()) + " bytes), total " + String(jsonBuffer.length()));
    }
  }
};

// class ConfigCallbacks : public BLECharacteristicCallbacks {
//   void onWrite(BLECharacteristic* characteristic) override {
//     String valor = characteristic->getValue();
//     if (valor.length() == 0) return;

//     Serial.println("BLE: JSON recebido");
//     enviarLog("INFO: JSON recebido (" + String(valor.length()) + " bytes)");

//     if (guardarConfiguracaoJSON(valor)) {
//       jsonRecebido = true;
//       enviarLog("INFO: A aplicar configuracao e reiniciar...");
//       delay(3000);
//       ESP.restart();
//     } else {
//       enviarLog("ERRO: Falha ao guardar configuracao. Tenta novamente.");
//     }
//   }
// };

class CancelCallbacks : public BLECharacteristicCallbacks {
  void onWrite(BLECharacteristic* characteristic) override {
    String valor = characteristic->getValue();
    if (valor == "cancel") {
      Serial.println("BLE: cancelamento recebido");
      enviarLog("INFO: Configuracao cancelada pela app");
      delay(5000);
      ESP.restart();
    }
  }
};

// =============================================================
//  MODO CONFIGURAÇÃO
// =============================================================
void entrarModoConfiguracao() {
  Serial.println("=== MODO CONFIGURACAO ===");
  modoConfiguracao = true;

  // Parar o cliente MQTT (esp-mqtt)
  if (mqtt_client != nullptr) {
    esp_mqtt_client_stop(mqtt_client);
    esp_mqtt_client_destroy(mqtt_client);
    mqtt_client = nullptr;
  }

  WiFi.disconnect(false);
  WiFi.mode(WIFI_STA);
  delay(100);

  digitalWrite(LED_MQTT, LOW);
  digitalWrite(LED_WIFI, LOW);

  String nomeBLE = "PROV-Sensor" + String(cfgDeviceId);
  BLEDevice::init(nomeBLE.c_str());
  BLEServer* server = BLEDevice::createServer();
  server->setCallbacks(new ServidorCallbacks());

  BLEService* service = server->createService(SERVICE_UUID);

  BLECharacteristic* charConfig = service->createCharacteristic(
      CHAR_CONFIG_UUID,
      BLECharacteristic::PROPERTY_WRITE);
  charConfig->setCallbacks(new ConfigCallbacks());

  charLog = service->createCharacteristic(
      CHAR_LOG_UUID,
      BLECharacteristic::PROPERTY_NOTIFY);
  charLog->addDescriptor(new BLE2902());

  BLECharacteristic* charCancel = service->createCharacteristic(
      CHAR_CANCEL_UUID,
      BLECharacteristic::PROPERTY_WRITE);
  charCancel->setCallbacks(new CancelCallbacks());

  service->start();
  BLEAdvertising* advertising = BLEDevice::getAdvertising();
  advertising->addServiceUUID(SERVICE_UUID);
  advertising->start();

  enviarLog("INFO: Modo configuracao ativo. Nome BLE: " + nomeBLE);
  enviarLog("INFO: Aguardando conexao da app (5 minutos)...");

  unsigned long inicio = millis();
  unsigned long ultimaPisca = 0;
  unsigned long ultimoKeepalive = 0;
  bool ledAceso = false;
  bool dadosEnviados = false;

  while (millis() - inicio < TIMEOUT_SEM_CONEXAO_MS) {
    if (!dispositivoConectado) {
      if (millis() - ultimaPisca > INTERVALO_PISCA_MS) {
        ultimaPisca = millis();
        ledAceso = !ledAceso;
        digitalWrite(LED_CONFIG, ledAceso ? HIGH : LOW);
      }
      dadosEnviados = false;
    } else {
      digitalWrite(LED_CONFIG, HIGH);

      if (!dadosEnviados) {
        dadosEnviados = true;
        delay(300);
        enviarLog("INFO: SSID atual: " + cfgWifiSsid);
        enviarLog("INFO: MQTT: " + cfgMqttServer + ":" + String(cfgMqttPort) + " (user: " + cfgMqttUser + ")");
        enviarLog("INFO: API: " + cfgApiHost + ":" + String(cfgApiPort));
        enviarLog("INFO: Device ID: " + String(cfgDeviceId));
        ultimoKeepalive = millis();
      }

      if (millis() - ultimoKeepalive > INTERVALO_KEEPALIVE_MS) {
        ultimoKeepalive = millis();
        if (charLog != nullptr) {
          charLog->setValue(" ");
          charLog->notify();
        }
      }

      static unsigned long conexaoInicio = 0;
      if (conexaoInicio == 0) conexaoInicio = millis();
      if (millis() - conexaoInicio > TIMEOUT_SEM_JSON_MS) {
        enviarLog("ERRO: Timeout - JSON nao recebido em 5 minutos");
        delay(500);
        ESP.restart();
      }
    }
    delay(50);
  }

  Serial.println("Timeout do modo configuracao. A reiniciar...");
  digitalWrite(LED_CONFIG, LOW);
  BLEDevice::deinit(true);
  delay(500);
  ESP.restart();
}

// =============================================================
//  SETUP
// =============================================================
void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println();
  Serial.println("=== WeatherStationNode a iniciar ===");

  randomSeed(esp_random());

  pinMode(LED_POWER, OUTPUT);
  pinMode(LED_MQTT, OUTPUT);
  pinMode(LED_WIFI, OUTPUT);
  pinMode(LED_CONFIG, OUTPUT);
  pinMode(BOTAO_CFG, INPUT_PULLUP);

  digitalWrite(LED_POWER, HIGH);
  digitalWrite(LED_MQTT, LOW);
  digitalWrite(LED_WIFI, LOW);
  digitalWrite(LED_CONFIG, LOW);

  delay(1000);
  pinMode(DHT_PIN, INPUT);
  dht.begin();

  preferences.begin("weather", false);

  carregarConfiguracao();

  if (digitalRead(BOTAO_CFG) == LOW) {
    Serial.println("Botao de configuracao pressionado no arranque.");
    delay(100);
    if (digitalRead(BOTAO_CFG) == LOW) {
      entrarModoConfiguracao();
      return;
    }
  }

  if (!ligarWiFi(TIMEOUT_WIFI_MS)) {
    Serial.println("Wi-Fi falhou. Continuar sem rede (para diagnostico).");
  } else {
    delay(2000);
  }

  Serial.print("Wi-Fi status: ");
  Serial.println(WiFi.status());
  Serial.print("IP local: ");
  Serial.println(WiFi.localIP());
  Serial.print("Gateway: ");
  Serial.println(WiFi.gatewayIP());
  Serial.print("DNS: ");
  Serial.println(WiFi.dnsIP());
  Serial.print("RSSI: ");
  Serial.println(WiFi.RSSI());

  IPAddress ipTeste;
  if (WiFi.hostByName(cfgMqttServer.c_str(), ipTeste)) {
    Serial.print("DNS resolve ");
    Serial.print(cfgMqttServer);
    Serial.print(" para: ");
    Serial.println(ipTeste);
  } else {
    Serial.print("ERRO: DNS NAO resolve ");
    Serial.println(cfgMqttServer);
  }

  if (WiFi.status() == WL_CONNECTED) {
    syncTime();          // ← NTP PRIMEIRO (estabiliza o relógio)
    iniciarMqtt();       // ← MQTT depois (keepalive já com o tempo correto)
    if (timeInitialized) {
      checkKeyRotation();
      lastKeyCheck = millis();
      firstKeyCheckDone = true;
    }
    hourlyTask();
    lastHourlyReading = millis();
  }

  Serial.println("=== Pronto ===");
}

// =============================================================
//  LOOP
// =============================================================
void loop() {
  if (digitalRead(BOTAO_CFG) == LOW) {
    delay(50);
    if (digitalRead(BOTAO_CFG) == LOW) {
      Serial.println("Botao de configuracao pressionado. A entrar em modo config.");
      entrarModoConfiguracao();
      return;
    }
  }

  ensureWifi();
  // O esp-mqtt gere a reconexão automaticamente.
  // Não é necessário ensureMqtt() nem mqtt.loop().

  if (WiFi.status() == WL_CONNECTED) {
    if (!timeInitialized && (millis() - lastNtpAttempt > INTERVALO_NTP_RETRY_MS)) {
      lastNtpAttempt = millis();
      syncTime();
    }

    if (timeInitialized && (millis() - lastNtpSync > 6UL * 3600UL * 1000UL)) {
      syncTime();
    }

    if (timeInitialized && (millis() - lastHourlyReading >= 3600UL * 1000UL)) {
      lastHourlyReading = millis();
      hourlyTask();
    }

    if (timeInitialized && firstKeyCheckDone &&
        (millis() - lastKeyCheck > 24UL * 3600UL * 1000UL)) {
      lastKeyCheck = millis();
      checkKeyRotation();
    }

    if (timeInitialized) {
      struct tm now;
      if (getCurrentTime(now)) {
        dailyTask(now);
      }
    }

    if (pendingSend.active && (millis() - lastPendingTry > 3600UL * 1000UL)) {
      lastPendingTry = millis();
      tryPendingSend();
    }
  } else {
    digitalWrite(LED_MQTT, LOW);
    digitalWrite(LED_WIFI, LOW);
  }

  delay(50);
}