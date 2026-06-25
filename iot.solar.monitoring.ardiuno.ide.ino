#include <Wire.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <BH1750.h>
#include <LiquidCrystal_I2C.h>
#include <WiFi.h>
#include <BlynkSimpleEsp32.h>

// Blynk Credentials (Replace with your own)
char auth[] = "xTriGj0sjaI-Ce6qy8GisBkZsqIokBrY";  
char ssid[] = "ASEPD-10";          
char pass[] = "11223344";      

// Define voltage sensor input
#define SIGNAL_PIN 27
float adc_voltage = 0.0;
float R1 = 30000.0;
float R2 = 7500.0;
float ref_voltage = 5;
float in_voltage = 0.0;
int adc_value = 0;

// ACS712 Current Sensor
const int sensorIn = 34;      
int mVperAmp = 185;          
double Voltage = 0;
double VRMS = 0;
double AmpsRMS = 0;

// DS18B20 Temperature Sensor
#define ONE_WIRE_BUS 15
OneWire oneWire(ONE_WIRE_BUS);
DallasTemperature sensors(&oneWire);

// BH1750 Light Sensor
BH1750 lightMeter(0x23);

// LCD Display
LiquidCrystal_I2C lcd(0x27, 16, 2);

void setup() {
  Serial.begin(9600);
  Blynk.begin(auth, ssid, pass);

  lcd.init();
  lcd.backlight();
  lcd.print("Solar monitor");

  sensors.begin();  
  Wire.begin();
  if (lightMeter.begin(BH1750::CONTINUOUS_HIGH_RES_MODE)) {
    Serial.println(F("BH1750 Initialized"));
  } else {
    Serial.println(F("Error initializing BH1750"));
  }

  delay(3000);
  lcd.clear();
}

void loop() {
  Blynk.run(); // Run Blynk
  
  // Read Voltage
  adc_value = analogRead(SIGNAL_PIN);
  adc_voltage = (adc_value * ref_voltage) / 4096.0;
  in_voltage = adc_voltage / (R2 / (R1 + R2));

  // Read Current
  Voltage = getVPP();
  VRMS = (Voltage / 2.0) * 0.707; 
  AmpsRMS = ((VRMS * 1000) / mVperAmp) - 0.3;

  // Read Temperature
  sensors.requestTemperatures();
  float temp = sensors.getTempCByIndex(0);

  // Read Light
  int lux = lightMeter.readLightLevel();

  // Send Data to Serial Plotter
  Serial.print("Voltage: "); Serial.println(in_voltage, 2); 
  Serial.print("Current: "); Serial.println(AmpsRMS, 2); 
  Serial.print("Temperature: "); Serial.println(temp);

  // Send Data to Blynk
  Blynk.virtualWrite(V0, in_voltage);
  Blynk.virtualWrite(V1, AmpsRMS);
  Blynk.virtualWrite(V2, temp);
  Blynk.virtualWrite(V3, lux);

  // Display on LCD
  lcd.setCursor(0, 0);
  lcd.print("V=");
  lcd.print(in_voltage, 2);
  lcd.print("v|");

  lcd.setCursor(8, 0);
  lcd.print("C=");
  lcd.print(AmpsRMS, 2);
  lcd.print("A");

  lcd.setCursor(0, 1);
  lcd.print("T=");
  lcd.print(temp, 1);
  lcd.print("c|");

  lcd.setCursor(8, 1);
  lcd.print("L=");
  lcd.print(lux);

  delay(1000);
}

// Function to measure AC voltage (for ACS712)
float getVPP() {
  float result;
  int readValue;
  int maxValue = 0;
  int minValue = 4096; 

  uint32_t start_time = millis();
  while ((millis() - start_time) < 1000) {
    readValue = analogRead(sensorIn);
    if (readValue > maxValue) maxValue = readValue;
    if (readValue < minValue) minValue = readValue;
  }
  
  result = ((maxValue - minValue) * 3.3) / 4096.0; 
  return result;
}
