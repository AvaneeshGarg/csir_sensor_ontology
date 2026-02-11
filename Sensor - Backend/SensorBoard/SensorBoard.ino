// =============================================================================
// SensorBoard.ino - Main Arduino Sketch (No Crypto, With Buffer, 30s Interval)
// =============================================================================

#include <ESP8266WiFi.h>
#include <ESP8266HTTPClient.h>
#include <WiFiClientSecure.h>
#include <DHT.h>
#include <NTPClient.h>
#include <WiFiUdp.h>
#include "./include/BufferLogic.h"
#include <time.h>
#include <WiFiClient.h>
#include <ArduinoJson.h>
#include "./include/ConfigManager.h"
#include "./include/SensorModel.h"
#include "./include/TransmitHandler.h"
#include "./include/JSONView.h"

// WiFi credentials
//const char* ssid = "SidOmi";
//const char* password = "28102003Omi";

const char* ssid = "Galaxy M31s41A8";
const char* password = "wjqp9516";
//const char* ssid = "OnePlus 12R";
//const char* password = "oneplus##";

// Server configuration
//const char* serverURL = "https://lostdevs.io/backend/ctrl1/master.php"; 
//const char* serverURL = "https://10.184.66.5/backend/ctrl1/master.php"; 
const char* serverURL = "https://10.170.217.5/backend/ctrl1/master.php"; 
//C:\xampp\htdocs\lostdevs\backend\ctrl1
//const char* secretKey = "lostdev-sensor1-1008200303082003";
//const char* serverURL = "http://172.29.94.5/backend/ctrl1/master.php";
//const char* serverURL = "http://10.170.217.5/backend/ctrl1/master.php";
const char* secretKey = "sb_secret_CQrgzzNmsh8hfZGYDpOAzQ_MCj0SvF-";

// DHT sensor configuration
//#define DHT_PIN 2
#define DHT_PIN 4
#define DHT_TYPE DHT11
DHT dht(DHT_PIN, DHT_TYPE);

// NTP Client
WiFiUDP ntpUDP;
NTPClient timeClient(ntpUDP, "pool.ntp.org", 19800, 60000);

const int SENSOR_ID = 1;
const float LATITUDE = 28.637270;
const float LONGITUDE = 77.170277;

unsigned long lastSensorReading = 0;
unsigned long lastDataTransmission = 0;
const unsigned long sensorReadInterval = 3000;    // Read DHT11 every 3 seconds
const unsigned long transmissionInterval = 30000; // Send data every 30 seconds

WiFiClientSecure secureClient;
HTTPClient http;

ConfigManager config;
SensorModel sensor;
BufferLogic bufferLogic;
TransmitHandler transmitter;
JSONView jsonView;

void setup() {
  Serial.begin(115200);
  Serial.println("\nStarting up...");
  
  // Initialize WiFi
  WiFi.mode(WIFI_STA);  // Set WiFi to station mode
  WiFi.disconnect();    // Disconnect from any previous connection
  delay(1000);         // Give some time to disconnect
  
  Serial.print("Connecting to WiFi network: ");
  Serial.println(ssid);
  Serial.print("Signal strength: ");
  Serial.println(WiFi.RSSI());
  
  WiFi.begin(ssid, password);
  
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 20) {
    delay(500);
    Serial.print(".");
    attempts++;
    
    // Print connection status
    switch(WiFi.status()) {
      case WL_IDLE_STATUS:
        Serial.print("\nStatus: Idle");
        break;
      case WL_NO_SSID_AVAIL:
        Serial.print("\nStatus: SSID not found");
        break;
      case WL_CONNECT_FAILED:
        Serial.print("\nStatus: Connection failed");
        break;
      case WL_CONNECTION_LOST:
        Serial.print("\nStatus: Connection lost");
        break;
      case WL_DISCONNECTED:
        Serial.print("\nStatus: Disconnected");
        break;
    }
  }
  
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nWiFi connected!");
    Serial.print("IP address: ");
    Serial.println(WiFi.localIP());
    Serial.print("Signal strength: ");
    Serial.println(WiFi.RSSI());
  } else {
    Serial.println("\nFailed to connect to WiFi!");
    Serial.println("Please check:");
    Serial.println("1. WiFi network is in range");
    Serial.println("2. SSID and password are correct");
    Serial.println("3. Network is 2.4GHz (not 5GHz)");
    Serial.println("4. Network allows new connections");
    // Continue anyway to see if we can get time sync
  }
  
  // Initialize time
  configTime(0, 0, "pool.ntp.org", "time.nist.gov");
  Serial.println("Waiting for time sync...");
  while (time(nullptr) < 1000000000) {
    delay(100);
    Serial.print(".");
  }
  Serial.println("\nTime synchronized!");
  
  // Initialize components with their configurations
  SensorConfig sensorConfig;
  sensorConfig.pin = DHT_PIN;
  sensorConfig.type = DHT_TYPE;
  sensor.initialize(sensorConfig);
  
  BufferConfig bufferConfig;
  bufferConfig.maxSize = 100;  // Maximum number of readings to store
  bufferLogic.initialize(bufferConfig);
  
  transmitter.initialize(config.getNetworkConfig());
  
  // Print initial status
  jsonView.printSystemStatus(config, sensor, bufferLogic);

  dht.begin();
  timeClient.begin();
  timeClient.setTimeOffset(19800);
  Serial.println("\nSetup complete. Starting 30s interval transmission with buffer.");
}
String urlEncode(const String &value) {
  String encoded = "";
  char c;
  char buf[4];
  for (int i = 0; i < value.length(); i++) {
    c = value.charAt(i);
    if (isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~') {
      encoded += c;
    } else {
      sprintf(buf, "%%%02X", c);
      encoded += buf;
    }
  }
  return encoded;
}

void loop() {

  static int loopcount = 1;
  static unsigned long lastPrint = 0;
  // --- Debug Prints
  Serial.print("1. Milliseconds in Loop function = ");
  Serial.println(millis());
  if (millis() - lastPrint > 5000) { // Print every 5 seconds
    Serial.print("Free Heap: ");
    Serial.println(ESP.getFreeHeap());
    lastPrint = millis();
    // ---New changes
    Serial.print("2. Value in Loop function = ");
    Serial.println(lastPrint);
  }
  Serial.println("Starting loop...");
  timeClient.update();

  unsigned long currentmillis = millis();
  // --- Debug Prints
  Serial.print("3. Current Milliseconds in Loop function = ");
  Serial.println(currentmillis);

  unsigned long currentMillis = millis();
  if (currentMillis - lastSensorReading >= sensorReadInterval) {
    Serial.println("Reading sensor...");
    float t = dht.readTemperature();
    float h = dht.readHumidity();
    if (!isnan(t) && !isnan(h)) {
      SensorReading reading;
      reading.temperature = t;
      reading.humidity = h;
      reading.isValid = true;
      reading.timestamp = timeClient.getEpochTime();
      bufferLogic.addReading(reading);
      Serial.printf("New reading: %.1f°C, %.1f%%\n", t, h);
    } else {
      Serial.println("Failed to read from DHT sensor!");
    }
    lastSensorReading = currentMillis;
  }
  if (currentMillis - lastDataTransmission >= transmissionInterval) {
    Serial.println("Transmitting data...");
    SensorReading dataToSend = bufferLogic.getDataForTransmission();
    if (dataToSend.isValid) {
      String payload = "";

      /*payload += "secret_key=" + String(secretKey);
      payload += "&sensor_unique_id=" + String(SENSOR_ID);
      payload += "&Temperature(K)=" + String(dataToSend.temperature + 273.15, 2);
      payload += "&humidity(%)=" + String((int)round(dataToSend.humidity));
      payload += "&sensor_longitude=" + String(LONGITUDE, 6);
      payload += "&sensor_latitude=" + String(LATITUDE, 6);
      payload += "&receiving_date=" + String(dataToSend.timestamp);
      payload += "&rdf_metadata=sensor_type:DHT11,location:indoor,purpose:environmental_monitoring,transmission_mode:buffered";
      payload += "&download_metadata=chip_id:" + String(ESP.getChipId(), HEX);*/

      payload += "secret_key=" + String(secretKey);
      payload += "&sensor_unique_id=" + String(SENSOR_ID);
      payload += "&"+ urlEncode("Temperature(K)")+ "=" + String(dataToSend.temperature + 273.15, 2);
      payload += "&"+ urlEncode("humidity(%)") + "=" + String((int)round(dataToSend.humidity));
      payload += "&sensor_longitude=" + String(LONGITUDE, 6);
      payload += "&sensor_latitude=" + String(LATITUDE, 6);
      payload += "&receiving_date=" + String(dataToSend.timestamp);
      payload += "&rdf_metadata=sensor_type:DHT11,location:indoor,purpose:environmental_monitoring,transmission_mode:buffered";
      payload += "&download_metadata=chip_id:" + String(ESP.getChipId(), HEX);

      // Payload Print

      Serial.println("\n ----- Payload Start ------");
      Serial.println(payload);
      Serial.println("\n ----- Payload End ------");

      // Added WiFiClient
      secureClient.setInsecure();
      //WiFiClient client;
      http.begin(secureClient, serverURL);
      http.addHeader("Content-Type", "application/x-www-form-urlencoded");
      http.addHeader("User-Agent", "ESP8266");
      http.addHeader("Accept", "*/*");
      int httpResponseCode = http.POST(payload);
      String response = http.getString();  // ADD THIS LINE
      http.end();
// ADD THESE LINES:
      Serial.println("\n===== HTTP Response =====");
      Serial.printf("HTTP POST code: %d\n", httpResponseCode);
      Serial.println("Response Body:");
      Serial.println(response);
      Serial.println("===== End Response =====\n");
                 
    } else {
      Serial.println("No valid data to transmit.");
    }
    lastDataTransmission = currentMillis;
  }

  
  time_t now = time(nullptr);
  Serial.print("4. Current timestamp: ");
  Serial.println(now);

  Serial.print("Loop");
  Serial.print(loopcount);
  Serial.println("Ended");
  Serial.print("-----------------------------------");

  //Serial.println("End of loop.");

  loopcount++; //Increase counter
  delay(1000);
} 