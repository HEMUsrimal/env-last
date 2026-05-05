// ----------- BLYNK CONFIG -----------
#define BLYNK_TEMPLATE_ID "TMPL6g9l3LrQc"
#define BLYNK_TEMPLATE_NAME "Environment Monitoring "
#define BLYNK_AUTH_TOKEN "8HOyV_zKwOM3lN6eDKSwQ1H5G6Kwz7X9"

#include <WiFi.h>
#include <BlynkSimpleEsp32.h>
#include "DHT.h"

// ----------- WIFI -----------
char ssid[] = "US";
char pass[] = "20021120";

// ----------- SENSOR SETUP -----------
// DHT11 Setup
#define DHTPIN 4        
#define DHTTYPE DHT11   
DHT dht(DHTPIN, DHTTYPE);

// MQ Sensor Setup
const int mqPin = 1;    // Connected to GPIO 1 (Analog pin)
// Sound Sensor
const int soundPin = 2; // Connected to GPIO 2

// ----------- TIMER -----------
BlynkTimer timer;


// -------- DECIBEL CALCULATION FUNCTION --------
float getSoundDecibels() {
  unsigned long startMillis = millis();
  int signalMax = 0;
  int signalMin = 4095; 

  while (millis() - startMillis < 50) {
    int sample = analogRead(soundPin);
    if (sample > signalMax) signalMax = sample;
    if (sample < signalMin) signalMin = sample;
  }

  int peakToPeak = signalMax - signalMin;
  if (peakToPeak <= 0) peakToPeak = 1; 

  return (20.0 * log10(peakToPeak)) + 35.0; 
}

// -------- ENVIRONMENT SCORING ENGINE --------
// Calculates a Study Suitability Score out of 100
int calculateStudyScore(float temp, float hum, float sound, int air) {
  int totalScore = 0;

  if (temp >= 20.0 && temp <= 24.0) totalScore += 25;      
  else if (temp >= 18.0 && temp <= 26.0) totalScore += 15; 
  else totalScore += 5;                                    

  if (hum >= 40.0 && hum <= 60.0) totalScore += 25;        
  else if (hum >= 30.0 && hum <= 70.0) totalScore += 15;   
  else totalScore += 5;                                    

  if (sound < 45.0) totalScore += 25;                      
  else if (sound < 55.0) totalScore += 15;                 
  else if (sound < 65.0) totalScore += 5;                  
  else totalScore += 0;                                    

  if (air < 500) totalScore += 25;                         
  else if (air < 1000) totalScore += 15;                   
  else totalScore += 0;                                    

  return totalScore;
}

String getStatusMessage(int score) {
  if (score >= 90) return "Excellent! Perfect for deep focus.";
  if (score >= 70) return "Good. Acceptable for studying.";
  if (score >= 50) return "Fair. Distractions or fatigue likely.";
  return "Poor. Not recommended for studying.";
}

// -------- NEW: SUGGESTIONS ENGINE --------
// Generates specific advice based on the exact inputs
String getSuggestions(float temp, float hum, float sound, int air) {
  String advice = "";

  if (temp > 26.0) advice += "- Too warm. Turn on a fan or AC.\n";
  else if (temp < 18.0) advice += "- Too cold. Grab a sweater or turn up the heat.\n";

  if (hum > 65.0) advice += "- High humidity. Open a window or turn on AC to clear the air.\n";
  else if (hum < 30.0) advice += "- Air is too dry. Consider a humidifier or drinking extra water.\n";

  if (sound > 55.0) advice += "- Noisy environment. Try noise-canceling headphones or find a quieter space.\n";

  if (air > 500) advice += "- Stuffy air. Please open a window for fresh oxygen to prevent brain fog.\n";

  if (advice == "") advice = "- Conditions are perfect! You are ready to study.";

  return advice;
}
// ----------------------------------------------


// ----------- MAIN SENSOR ROUTINE -----------
void sendSensorData() {
  // Read sensors
  float humidity = dht.readHumidity();
  float temperature = dht.readTemperature(); 

  if (isnan(humidity) || isnan(temperature)) {
    Serial.println("Failed to read from DHT11 sensor! Check wiring.");
    return;
  }
  
  float soundLevel = getSoundDecibels();
  int airQualityRaw = analogRead(mqPin); 

  // Calculate the Scores & Advice
  int studyScore = calculateStudyScore(temperature, humidity, soundLevel, airQualityRaw);
  String statusMessage = getStatusMessage(studyScore);
  String suggestions = getSuggestions(temperature, humidity, soundLevel, airQualityRaw);
  
  // Print inputs FIRST, then suggestions
  Serial.println("=============================");
  Serial.println("CURRENT INPUTS:");
  Serial.print("Temp: "); Serial.print(temperature); Serial.println(" °C");
  Serial.print("Humidity: "); Serial.print(humidity); Serial.println(" %");
  Serial.print("Air Quality: "); Serial.println(airQualityRaw);
  Serial.print("Sound Level: "); Serial.print(soundLevel); Serial.println(" dB");
  
  Serial.println("-----------------------------");
  Serial.println("ANALYSIS:");
  Serial.print("STUDY SCORE: "); Serial.print(studyScore); Serial.println("/100");
  Serial.println("STATUS: " + statusMessage);
  
  Serial.println("-----------------------------");
  Serial.println("ACTIONABLE SUGGESTIONS:");
  Serial.print(suggestions); // Print the generated list of advice
  if (!suggestions.endsWith("\n")) Serial.println(); // Ensure clean formatting
  Serial.println("=============================\n");

  // Send to Blynk Dashboard
  Blynk.virtualWrite(V0, temperature);
  Blynk.virtualWrite(V1, humidity);
  Blynk.virtualWrite(V3, airQualityRaw); 
  Blynk.virtualWrite(V4, soundLevel);
  Blynk.virtualWrite(V5, studyScore);       
  Blynk.virtualWrite(V6, statusMessage);    
  Blynk.virtualWrite(V7, suggestions);      // NEW: Send suggestions to app
}

// ----------- SETUP -----------
void setup() {
  Serial.begin(115200);
  analogReadResolution(12);
  dht.begin();

  Serial.println("Connecting to WiFi and Blynk...");
  Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass);

  // Read sensors every 4 seconds
  timer.setInterval(4000L, sendSensorData);
  
  Serial.println("Setup complete! Initializing Smart Monitor...");
}

// ----------- LOOP -----------
void loop() {
  Blynk.run(); 
  timer.run();
  
  // Handle serial input commands
  if (Serial.available() > 0) {
    String command = Serial.readStringUntil('\n');
    command.trim(); 
    
    if (command == "temp") {
      Serial.print("Temperature: "); Serial.print(dht.readTemperature()); Serial.println(" °C");
    }
    else if (command == "humidity") {
      Serial.print("Humidity: "); Serial.print(dht.readHumidity()); Serial.println(" %");
    }
    else if (command == "sound") {
      Serial.print("Sound Level: "); Serial.print(getSoundDecibels()); Serial.println(" dB");
    }
    else if (command == "score") {
      // Manual Score Check
      float t = dht.readTemperature();
      float h = dht.readHumidity();
      float s = getSoundDecibels();
      int a = analogRead(mqPin);
      
      int score = calculateStudyScore(t, h, s, a);
      String status = getStatusMessage(score);
      String advice = getSuggestions(t, h, s, a);
      
      Serial.println("\n--- INSTANT ROOM ANALYSIS ---");
      Serial.print("Score: "); Serial.print(score); Serial.println("/100");
      Serial.println(status);
      Serial.println("Suggestions:");
      Serial.print(advice);
      if (!advice.endsWith("\n")) Serial.println();
      Serial.println("-----------------------------\n");
    }
    else if (command == "help") {
      Serial.println("Commands: temp, humidity, sound, score, help");
    }
    else {
      Serial.println("Unknown command. Type 'help' for available commands.");
    }
  }
}