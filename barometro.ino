#include <Wire.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_BMP280.h>
#include <LiquidCrystal.h>
#include <EEPROM.h>

LiquidCrystal lcd(8, 9, 4, 5, 6, 7);
Adafruit_BMP280 bmp;

const float ALTITUD_METROS = 00.0; // Ajustar altura del barómetro sobre el nivel del mar, por ejemplo: 59.0
const float OFFSET_HPA     = 0.0; // Ajustar diferencia contra barómetro patrón, por ejemplo -1.0

// === EEPROM CONFIG ===
// Buffer circular de 18 posiciones (10 min c/u = 3 horas de historial)
#define EEPROM_ADDR_PRESSURE 0       // 18 floats (72 bytes): presiones guardadas
#define EEPROM_ADDR_TIMESTAMP 72     // 18 unsigned long (72 bytes): timestamps en ms
#define NUM_SLOTS 18
#define SAVE_INTERVAL_MS 600000UL  // 10 minutos = 600,000 ms

// Variables globales
unsigned long lastSaveTime = 0;
int currentSlot = 0;
float tendenciaBarica = 0.0;
bool tieneDatosHistoricos = false;
float presionActualMar = 0.0;  // Presión actual a nivel del mar (se actualiza en cada loop)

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
  
  // Inicializar lastSaveTime al momento actual para primer save en 10 min
  lastSaveTime = millis();
  
  // Cargar datos históricos de EEPROM y calcular tendencia (sin presión actual aún)
  tendenciaBarica = cargarYCalcularTendencia(0);
  
  // Mensaje inicial
  lcd.clear();
  if (tieneDatosHistoricos) {
    lcd.print("Tendencia:");
    lcd.print(tendenciaBarica, 1);
    lcd.print(" hPa");
  } else {
    lcd.print("Sin datos 3h");
  }
  
  Serial.println("=== BMP280 con Tendencia Barometrica ===");
  Serial.println("Comandos Serial:");
  Serial.println("  HISTORIAL - muestra los 4 valores guardados");
  Serial.println("  RESET     - borra la EEPROM");
  Serial.println("  INFO      - muestra estado actual");
  Serial.println("");
}

void loop() {
  // Procesar comandos seriales
  procesarComandosSerial();
  
  // Leer sensores
  float presion_raw = bmp.readPressure() / 100.0F;
  float presion_abs = presion_raw + OFFSET_HPA;
  float presion_mar  = presion_abs / pow(1.0 - (ALTITUD_METROS / 44330.0), 5.255);
  
  // Guardar presión actual para cálculo de tendencia
  presionActualMar = presion_mar;
  
  unsigned long currentTime = millis();
  
  // Guardar cada 10 minutos
  if (currentTime - lastSaveTime >= SAVE_INTERVAL_MS) {
    guardarPresion(presion_mar, currentTime);
    lastSaveTime = currentTime;
  }
  
  // Calcular tendencia en cada loop (presión actual - presión de hace 3h)
  tendenciaBarica = cargarYCalcularTendencia(presionActualMar);
  
  // Mostrar en LCD (alternando cada 3 segundos)
  static unsigned long lastDisplayChange = 0;
  static bool mostrarTendencia = false;
  
  if (currentTime - lastDisplayChange >= 3000) {
    lastDisplayChange = currentTime;
    mostrarTendencia = !mostrarTendencia;
  }
  
  lcd.clear();
  if (mostrarTendencia && tieneDatosHistoricos) {
    // Mostrar tendencia barica
    lcd.setCursor(0, 0);
    lcd.print("Tendencia:");
    
    lcd.setCursor(0, 1);
    if (tendenciaBarica > 0) {
      lcd.print("+");
    }
    lcd.print(tendenciaBarica, 1);
    lcd.print(" hPa");
    
    // Indicador de dirección
    if (tendenciaBarica > 1.0) {
      lcd.print(" ^");  // Subiendo
    } else if (tendenciaBarica < -1.0) {
      lcd.print(" v");  // Bajando
    } else {
      lcd.print(" -");  // Estable
    }
  } else {
    // Mostrar presiones
    lcd.setCursor(0, 0);
    lcd.print("P.Abs:");
    lcd.print(presion_abs, 1);
    lcd.print(" hPa");

    lcd.setCursor(0, 1);
    lcd.print("P.Mar:");
    lcd.print(presion_mar, 1);
    lcd.print(" hPa");
  }
  
  // Serial
  Serial.print("Presión abs: ");
  Serial.print(presion_abs, 2);
  Serial.println(" hPa");
  Serial.print("Presión mar: ");
  Serial.print(presion_mar, 2);
  Serial.println(" hPa");
  Serial.print("Tendencia: ");
  Serial.print(tendenciaBarica, 2);
  Serial.println(" hPa (3h)");
  Serial.print("Proximo save en: ");
  Serial.print((SAVE_INTERVAL_MS - (currentTime - lastSaveTime)) / 60000);
  Serial.println(" min");
  Serial.println("");
  
  delay(2000);
}

// === FUNCIONES EEPROM ===

// Guardar presión en slot circular
void guardarPresion(float presion, unsigned long timestamp) {
  // Usarmemcpy para guardar float (4 bytes)
  EEPROM.put(EEPROM_ADDR_PRESSURE + currentSlot * sizeof(float), presion);
  EEPROM.put(EEPROM_ADDR_TIMESTAMP + currentSlot * sizeof(unsigned long), timestamp);
  
  Serial.print("[SAVE] Slot ");
  Serial.print(currentSlot);
  Serial.print(": P=");
  Serial.print(presion, 2);
  Serial.print(" hPa, T=");
  Serial.print(timestamp);
  Serial.println(" ms");
  
  currentSlot = (currentSlot + 1) % NUM_SLOTS;
}

// Cargar historial y calcular tendencia (presionActual - presion de 3h antes)
float cargarYCalcularTendencia(float presionActual) {
  float presiones[NUM_SLOTS];
  unsigned long timestamps[NUM_SLOTS];
  
  // Cargar todos los slots
  for (int i = 0; i < NUM_SLOTS; i++) {
    EEPROM.get(EEPROM_ADDR_PRESSURE + i * sizeof(float), presiones[i]);
    EEPROM.get(EEPROM_ADDR_TIMESTAMP + i * sizeof(unsigned long), timestamps[i]);
  }
  
  // Buscar el valor más antiguo (hace ~3 horas)
  float presionAntigua = 0;
  unsigned long tiempoAntiguo = 0;
  bool primerDato = true;
  
  for (int i = 0; i < NUM_SLOTS; i++) {
    unsigned long t = timestamps[i];
    if (t != 0xFFFFFFFF && t != 0) {
      if (primerDato) {
        tiempoAntiguo = t;
        presionAntigua = presiones[i];
        primerDato = false;
      } else {
        if (t < tiempoAntiguo) {
          tiempoAntiguo = t;
          presionAntigua = presiones[i];
        }
      }
    }
  }
  
  // Si no hay datos históricos, no hay tendencia
  if (primerDato) {
    tieneDatosHistoricos = false;
    return 0.0;
  }
  
  // Verificar que haya al menos ~3 horas de diferencia
  unsigned long diffTiempo = millis() - tiempoAntiguo;
  if (diffTiempo < (SAVE_INTERVAL_MS * 17)) {  // 17 intervals = ~170 min (casi 3 horas)
    tieneDatosHistoricos = false;
    return 0.0;
  }
  
  tieneDatosHistoricos = true;
  
  Serial.print("[HISTORIAL] Presion hace 3h: ");
  Serial.print(presionAntigua, 2);
  Serial.print(" hPa (hace ");
  Serial.print(diffTiempo / 60000);
  Serial.println(" min)");
  Serial.print("[TENDENCIA] Actual: ");
  Serial.print(presionActual, 2);
  Serial.print(" - Antigua: ");
  Serial.print(presionAntigua, 2);
  Serial.print(" = ");
  
  return presionActual - presionAntigua;
}

// Mostrar historial por serial
void mostrarHistorial() {
  Serial.println("\n=== HISTORIAL EEPROM ===");
  
  for (int i = 0; i < NUM_SLOTS; i++) {
    float p;
    unsigned long t;
    EEPROM.get(EEPROM_ADDR_PRESSURE + i * sizeof(float), p);
    EEPROM.get(EEPROM_ADDR_TIMESTAMP + i * sizeof(unsigned long), t);
    
    Serial.print("Slot ");
    Serial.print(i);
    Serial.print(": ");
    
    if (t == 0xFFFFFFFF || t == 0) {
      Serial.println("VACIO");
    } else {
      Serial.print(p, 2);
      Serial.print(" hPa, T=");
      Serial.print(t);
      Serial.print(" ms (");
      Serial.print(t / 3600000UL);
      Serial.println(" h)");
    }
  }
  
  Serial.print("Tendencia actual: ");
  Serial.print(tendenciaBarica, 2);
  Serial.println(" hPa");
  Serial.println("");
}

// Resetear EEPROM
void resetearEEPROM() {
  Serial.println("[RESET] Borrando EEPROM...");
  for (int i = 0; i < EEPROM.length(); i++) {
    EEPROM.write(i, 0xFF);
  }
  currentSlot = 0;
  lastSaveTime = millis();
  tendenciaBarica = 0.0;
  tieneDatosHistoricos = false;
  Serial.println("[RESET] EEPROM reseteada.");
}

// Procesar comandos seriales
void procesarComandosSerial() {
  if (Serial.available()) {
    String cmd = Serial.readString();
    cmd.trim();
    cmd.toUpperCase();
    
    if (cmd == "HISTORIAL") {
      mostrarHistorial();
    } else if (cmd == "RESET") {
      resetearEEPROM();
    } else if (cmd == "INFO") {
      Serial.println("\n=== ESTADO ACTUAL ===");
      Serial.print("Slot actual: ");
      Serial.println(currentSlot);
      Serial.print("Ultimo save hace: ");
      Serial.print((millis() - lastSaveTime) / 60000);
      Serial.println(" min");
      Serial.print("Proximo save en: ");
      Serial.print((SAVE_INTERVAL_MS - (millis() - lastSaveTime)) / 60000);
      Serial.println(" min");
      Serial.print("Tendencia: ");
      Serial.print(tendenciaBarica, 2);
      Serial.println(" hPa");
      Serial.print("Tiene datos 3h: ");
      Serial.println(tieneDatosHistoricos ? "SI" : "NO");
    } else if (cmd.length() > 0) {
      Serial.print("Comando desconocido: ");
      Serial.println(cmd);
      Serial.println("Comandos disponibles: HISTORIAL, RESET, INFO");
    }
  }
}
