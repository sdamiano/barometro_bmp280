#include <Wire.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_BMP280.h>
#include <LiquidCrystal.h>

LiquidCrystal lcd(8, 9, 4, 5, 6, 7);
Adafruit_BMP280 bmp;

const float ALTITUD_METROS = 59.0; //Ajuste necesario de la altura del barómetro sobre el nivel del mar
const float OFFSET_HPA     = -1.73; //Ajuste necesario con barómetro patrón

void setup() {
  Serial.begin(9600);
  
  lcd.begin(16, 2);
  lcd.clear();
  lcd.print("Iniciando...");
  
  delay(1000);

  // Intentar detectar BMP280
  bool sensorOK = false;
  
  lcd.clear();
  lcd.print("Buscando BMP280...");
  
  if (bmp.begin(0x76)) {
    sensorOK = true;
    lcd.setCursor(0, 1);
    lcd.print("Encontrado en 0x76");
  } 
  else if (bmp.begin(0x77)) {
    sensorOK = true;
    lcd.setCursor(0, 1);
    lcd.print("Encontrado en 0x77");
  }

  if (!sensorOK) {
    lcd.clear();
    lcd.print("BMP280 NO");
    lcd.setCursor(0, 1);
    lcd.print("encontrado!");
    
    Serial.println("BMP280 NO encontrado. Revisa conexiones.");
    while(1) delay(10);   // se detiene aquí
  }

  // Configuración del sensor
  bmp.setSampling(Adafruit_BMP280::MODE_NORMAL, Adafruit_BMP280::SAMPLING_X2,
                  Adafruit_BMP280::SAMPLING_X16, Adafruit_BMP280::FILTER_X16,
                  Adafruit_BMP280::STANDBY_MS_500);

  delay(1500);
  lcd.clear();
}

void loop() {
  float presion_raw = bmp.readPressure() / 100.0F;
  float presion_abs = presion_raw + OFFSET_HPA;
  float presion_mar  = presion_abs / pow(1.0 - (ALTITUD_METROS / 44330.0), 5.255);

  // Mostrar en LCD
  lcd.setCursor(0, 0);
  lcd.print("P.Abs:");
  lcd.print(presion_abs, 1);
  lcd.print(" hPa");

  lcd.setCursor(0, 1);
  lcd.print("P.Mar:");
  lcd.print(presion_mar, 1);
  lcd.print(" hPa");

  Serial.print("Presión absoluta: ");
  Serial.print(presion_abs, 2);
  Serial.println(" hPa");

  Serial.print("Presión mar: ");
  Serial.print(presion_mar, 2);
  Serial.println(" hPa");
  
  delay(2000);
}
