#include <WiFi.h>
#include <HTTPClient.h>
#include <ESP32Servo.h>
#include "TensorFlowLite.h"
#include "model.h"       // your .tflite model converted to C header
#include "base64.h"      // Base64 encoder library for image upload

// ===== Wi-Fi =====
const char* ssid = "YOUR_SSID";
const char* password = "YOUR_PASSWORD";

// ===== Firebase =====
const char* firebaseURL = "https://agriconnect-50b10-default-rtdb.asia-southeast1.firebasedatabase.app/alerts.json";

// ===== Cloudinary =====
const char* cloudName = "dt40sr4ic";
const char* uploadPreset = "unsigned_upload";

// ===== Pins =====
#define SERVO_PIN 13
#define BUZZER_PIN 12
#define LED_RED_PIN 14
#define LED_GREEN_PIN 27
#define LDR_PIN 32
#define DOOM_LIGHT 33
#define 
#define 
#define CAM_TRIGGER_PIN 26

#define threshold=200;

Servo servo;

// ===== TinyML Labels =====
const char* classLabels[] = {"cow","goat","monkey","deer","buffalo"}; // all your trained labels
#define NUM_CLASSES 5
#define MODEL_INPUT_SIZE 224*224  // adjust to your model input

// ===== Harmful Animals =====
const char* harmfulAnimals[] = {"monkey","deer","wild_boar"};
const int numHarmful = 3;

// ===== Setup =====
void setup() {
  Serial.begin(115200);
  delay(1000);

  connectWiFi();

  servo.attach(SERVO_PIN);
  servo.write(0);

  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(LED_RED_PIN, OUTPUT);
  pinMode(LED_GREEN_PIN, OUTPUT);
  pinMode(RELAY_PIN, OUTPUT);
  pinMode(LDR_PIN, INPUT);
  pinMode(CAM_TRIGGER_PIN, OUTPUT);
  digitalWrite(CAM_TRIGGER_PIN, LOW);

  setupTinyML(); // Initialize TensorFlow Lite Micro
}

// ===== Main Loop =====
void loop() {
  // Check LRD sensors for animal movement
  if (digitalRead(LDR_PIN>threshold)) {
    digitalWrite(DOOM_LIGHT, HIGH);
    
    // Trigger ESP32-CAM to capture image
    digitalWrite(CAM_TRIGGER_PIN, HIGH);
    delay(500);
    digitalWrite(CAM_TRIGGER_PIN, LOW);

    // TODO: capture image into buffer
    uint8_t capturedImageData[MODEL_INPUT_SIZE]; // placeholder for camera data
    size_t imageSize = sizeof(capturedImageData);

    // ===== TinyML Classification =====
    int predictedClass = classifyAnimal(capturedImageData, imageSize);
    String animalName = classLabels[predictedClass];
    Serial.println("Detected Animal: " + animalName);

    // ===== Check if animal is harmful =====
    if (isHarmful(animalName)) {
      triggerAlerts();
      String imageUrl = uploadImageToCloudinary(capturedImageData, imageSize);
      sendNotificationToFirebase(animalName, imageUrl);
    } else {
      digitalWrite(LED_GREEN_PIN, HIGH);
      delay(1000);
      digitalWrite(LED_GREEN_PIN, LOW);
    }
  }

  delay(200); // debounce
}

// ===== Wi-Fi Connection =====
void connectWiFi() {
  Serial.print("Connecting to Wi-Fi: ");
  Serial.println(ssid);
  WiFi.begin(ssid, password);

  int retries = 0;
  while (WiFi.status() != WL_CONNECTED && retries < 20) {
    delay(500);
    Serial.print(".");
    retries++;
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\n✅ Wi-Fi connected! IP: " + WiFi.localIP().toString());
  } else {
    Serial.println("\n❌ Wi-Fi connection failed. Retrying...");
    delay(5000);
    connectWiFi();
  }
}

// ===== Alerts =====
void triggerAlerts() {
  digitalWrite(BUZZER_PIN, HIGH);
  digitalWrite(LED_RED_PIN, HIGH);
  digitalWrite(RELAY_PIN, HIGH);
  delay(2000);
  digitalWrite(BUZZER_PIN, LOW);
  digitalWrite(LED_RED_PIN, LOW);
  digitalWrite(RELAY_PIN, LOW);
}

// ===== TinyML Classification =====
int classifyAnimal(uint8_t* imageData, size_t size) {
  // TODO: Replace this with TensorFlow Lite Micro inference code
  // Example placeholder: random class for testing
  return random(0, NUM_CLASSES);
}

// ===== Check Harmful Animal =====
bool isHarmful(String animalName) {
  for (int i = 0; i < numHarmful; i++) {
    if (animalName == harmfulAnimals[i]) return true;
  }
  return false;
}

// ===== Cloudinary Upload =====
String uploadImageToCloudinary(uint8_t* imageData, size_t size) {
  String base64Image = base64::encode(imageData, size);
  String url = "https://api.cloudinary.com/v1_1/";
  url += cloudName;
  url += "/image/upload";

  HTTPClient http;
  http.begin(url);
  http.addHeader("Content-Type", "application/x-www-form-urlencoded");

  String payload = "file=data:image/jpeg;base64," + base64Image;
  payload += "&upload_preset=" + String(uploadPreset);

  int httpCode = http.POST(payload);
  String response = http.getString();
  http.end();

  Serial.println("Cloudinary Response: " + response);

  // Extract secure_url from JSON
  int start = response.indexOf("\"secure_url\":\"") + 14;
  int end = response.indexOf("\"", start);
  String imageUrl = response.substring(start, end);
  return imageUrl;
}

// ===== Firebase Notification =====
void sendNotificationToFirebase(String animal, String imageUrl) {
  if (WiFi.status() != WL_CONNECTED) {
    connectWiFi();
  }

  HTTPClient http;
  http.begin(firebaseURL);
  http.addHeader("Content-Type", "application/json");

  String payload = "{";
  payload += "\"event\":\"harmful_animal_detected\",";
  payload += "\"animal\":\"" + animal + "\",";
  payload += "\"time\":\"2025-11-11T18:30:00\",";
  payload += "\"location\":\"Field 1\",";
  payload += "\"image_url\":\"" + imageUrl + "\"";
  payload += "}";

  int httpCode = http.POST(payload);
  if (httpCode > 0) Serial.println("📩 Notification sent to Firebase!");
  else Serial.println("❌ Failed to send notification");

  http.end();
}