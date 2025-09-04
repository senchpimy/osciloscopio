
# Mini Osciloscopio con Arduino + OLED

Este proyecto implementa un **osciloscopio básico** usando un **Arduino Uno** (o similar) y una pantalla **OLED SSD1306 128x64**.
Permite visualizar señales analógicas en tiempo real, ajustar escalas de voltaje y tiempo, y guardar parámetros en la **EEPROM**.

---

## ✨ Características

*  Visualización de la señal en una pantalla OLED (128x64, I2C).
*  Escalas de voltaje de `0.2V` hasta `50V`.
*  Escalas de tiempo desde `200µs` hasta `50ms`.
*  Modos de disparo: automático y normal.
*  Función de **Hold** para congelar la señal en pantalla.
*  Guardado automático de configuraciones en la **EEPROM**.

---

## 📦 Dependencias

Este proyecto utiliza las siguientes librerías de Arduino:

* [`Wire`](https://www.arduino.cc/en/reference/wire) – comunicación I2C.
* [`Adafruit GFX`](https://github.com/adafruit/Adafruit-GFX-Library) – librería base para gráficos.
* [`Adafruit SSD1306`](https://github.com/adafruit/Adafruit_SSD1306) – controlador para pantallas OLED.
* [`EEPROM`](https://www.arduino.cc/en/Reference/EEPROM) – para guardar configuraciones.

Instálalas desde el **Library Manager** del IDE de Arduino.

---

## 🔧 Conexiones de Hardware

* **OLED SSD1306** (I2C, dirección `0x3C`)

  * `VCC → 5V`
  * `GND → GND`
  * `SDA → A4`
  * `SCL → A5`

* **Botones de control**

  * `Pin 8` → Select
  * `Pin 9` → Up
  * `Pin 10` → Down
  * `Pin 11` → Hold

* **Entrada de señal**

  * `A0` (con divisor resistivo si se miden señales mayores a 5V).

---

## ▶️ Uso

1. Carga el código en tu Arduino desde el IDE.
2. Conecta la señal al pin `A0`.
3. Usa los botones para:

   * **Select** → cambiar entre escala de tiempo/voltaje/disparo.
   * **Up / Down** → modificar el valor seleccionado.
   * **Hold** → pausar la señal en pantalla.
4. La pantalla mostrará:

   * Gráfica en tiempo real de la señal.
   * Valores de voltaje promedio, mínimo y máximo.
   * Escalas activas (horizontal y vertical).

---

## 📈 Limitaciones

* Resolución de **200 muestras por captura**.
* Velocidad limitada por el ADC del Arduino.
* Precisión dependiente de resistencias/divisores externos.
* No sustituye un osciloscopio profesional.

---


## 📜 Licencia

MIT – libre para usar y modificar.
