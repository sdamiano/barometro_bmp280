# Barómetro BMP280 con tendencia bárica
Barómetro con sensor BMP280 y LCD, con persistencia eeprom con Arduino Uno

Este proyecto implementa una **estación de medición barométrica** utilizando un microcontrolador Arduino Uno, un sensor **BMP280** y una pantalla **LCD 16x2**.

El sistema calcula y muestra tanto la **presión atmosférica absoluta** de la ubicación actual como la **presión equivalente al nivel del mar**, permitiendo realizar seguimiento de variaciones meteorológicas locales con tendencia bárica (trihoraria).

---

## 📌 Características

* **Detección automática de bus I2C:** Busca automáticamente el sensor BMP280 en las direcciones `0x76` y `0x77`.
* **Calibración de hardware:** Permite compensar desviaciones del sensor mediante un valor *offset*.
* **Compensación por altitud:** Aplica la fórmula barométrica estándar para calcular la presión al nivel del mar.
* **Filtrado del sensor:** Configurado con sobremuestreo y filtro IIR para reducir el ruido en las mediciones.
* **Salida dual:** Muestra lecturas en pantalla LCD 16x2 y por el Puerto Serie (9600 baudios).

---

## 🛠️ Requisitos e Instalación

### Hardware Necesario

* **Microcontrolador:** Arduino Uno / Nano / Mega.
* **Sensor de presión:** BMP280 (I2C).
* **Display:** LCD 16x2 (compatible con HD44780).
* Cables de conexión y protoboard (o un LCD Shield con botonera).

## 🔌 Pinout y Esquema de Conexiones

A continuación se detallan las conexiones físicas necesarias entre el microcontrolador (Arduino Uno / Nano / Mega), el Shield LCD 16x2 y el módulo sensor de presión BMP280.

### 1. Pantalla LCD 16x2 (Configuración LCD Shield)

Si utilizas un **LCD Keypad Shield**, este se conecta directamente sobre los pines del Arduino. Si estás realizando el cableado de un display LCD 16x2 directamente, sigue esta asignación de pines:

| Pin LCD | Función | Pin en Arduino | Notas |
| :--- | :--- | :---: | :--- |
| **VSS** | Tierra | `GND` | Línea de alimentación |
| **VDD** | Alimentación | `5V` | Línea de alimentación |
| **VO** | Contraste | `Potenciómetro` | Ajuste de contraste del LCD |
| **RS** | Register Select | `Pin 8` | Control de comandos / datos |
| **Enable (E)** | Enable Clock | `Pin 9` | Sincronización de reloj |
| **D4** | Bus de Datos | `Pin 4` | Modo de operación 4-bits |
| **D5** | Bus de Datos | `Pin 5` | Modo de operación 4-bits |
| **D6** | Bus de Datos | `Pin 6` | Modo de operación 4-bits |
| **D7** | Bus de Datos | `Pin 7` | Modo de operación 4-bits |
| **A (LED+)** | Anodo Backlight | `5V` | Iluminación de fondo (LCD Shield usa Pin 10) |
| **K (LED-)** | Cátodo Backlight | `GND` | Iluminación de fondo |

---

### 2. Sensor de Presión y Temperatura BMP280 (I2C)

El sensor se comunica mediante protocolo **I2C**. El código incluye autodetección de dirección en `0x76` o `0x77`.

| Pin BMP280 | Función | Pin Arduino Uno / Nano | Pin Arduino Mega | Notas |
| :--- | :--- | :---: | :---: | :--- |
| **VCC** | Alimentación | `3.3V` / `5V` | `3.3V` / `5V` | *Verificar si el módulo tiene regulador* |
| **GND** | Tierra | `GND` | `GND` | Masa común |
| **SDA** | Datos I2C | `A4` | `Pin 20` | Bus I2C de datos |
| **SCL** | Reloj I2C | `A5` | `Pin 21` | Bus I2C de reloj |

> ⚠️ **Atención con la alimentación del BMP280:** El chip BMP280 opera nativamente a **3.3V**. Si tu módulo no integra regulador de voltaje en la placa, conéctalo estrictamente a la salida de **3.3V** del Arduino para no dañar el sensor.


### 🗺️ Esquema de Conexiones Rápido

               +-----------------------+
               |      ARDUINO UNO      |
               +-----------------------+
               |                       |
               |  3.3V O 5V -------------> VCC  [BMP280]
               |       GND -------------> GND  [BMP280]
               |        A4 -------------> SDA  [BMP280]
               |        A5 -------------> SCL  [BMP280]
               |                       |
               |     Pin 8 -------------> RS   [LCD 16x2]
               |     Pin 9 -------------> EN   [LCD 16x2]
               |     Pin 4 -------------> D4   [LCD 16x2]
               |     Pin 5 -------------> D5   [LCD 16x2]
               |     Pin 6 -------------> D6   [LCD 16x2]
               |     Pin 7 -------------> D7   [LCD 16x2]
               +-----------------------+

### Librerías Requeridas

Asegúrate de instalar las siguientes librerías desde el **Gestor de Librerías de Arduino IDE**:

1. `Adafruit BMP280 Library` (por Adafruit)
2. `Adafruit Unified Sensor` (por Adafruit)
3. `LiquidCrystal` (incluida por defecto en Arduino)
4. `Wire` (incluida por defecto en Arduino)

## ⚙️ Configuración y Calibración

> **⚠️ NOTA IMPORTANTE:** Los valores incluidos por defecto en el código (`ALTITUD_METROS = 59.0` y `OFFSET_HPA = -1.73`) corresponden a las coordenadas físicas/altitud de **mi ubicación actual** y a la **calibración específica de mi sensor** comparado contra un barómetro patrón. 
> 
> **Cada usuario debe reemplazar estas constantes con los datos correspondientes a su propia estación/ubicación.**

// Reemplaza 59.0 con la altitud real de tu ubicación (en metros msnm)
const float ALTITUD_METROS = 59.0;

// Reemplaza -1.0 con el offset de tu sensor respecto a un barómetro patrón de referencia
const float OFFSET_HPA     = -1.0;
