# TFT480x320

Proyecto base para **ESP32-S3** con una TFT de **4.0" 480x320 (ST7796S por SPI)** y
**touch resistivo XPT2046**, usando **ESP-IDF 5.5.4** y **LVGL 8.4.0**.

El objetivo de este proyecto es solo dejar el hardware funcionando (pantalla, colores
correctos y touch calibrado) para que encima se monte la interfaz hecha en **EEZ Studio**.

---

## Hardware

| Senal | GPIO | Notas |
|---|---|---|
| SCK / T_CLK | 12 | compartido pantalla + touch |
| MOSI / T_DIN | 11 | compartido pantalla + touch |
| MISO / T_DO | 13 | solo lo usa el touch |
| LCD CS | 14 | |
| LCD DC | 21 | |
| LCD RST | 2 | |
| LCD LED | 3V3 | fijo, sin control de brillo |
| Touch CS | 40 | |
| Touch IRQ | - | no existe en este modulo, se hace polling |

- Panel: **ST7796S**, 480x320, RGB565, bus SPI a **40 MHz**, en modo **apaisado** (`swap_xy`).
- Touch: **XPT2046** a **2 MHz**, modo SPI 0, sobre el mismo bus `SPI2_HOST`.
- Placa de pruebas: ESP32-S3, **16 MB** de flash, **8 MB** de PSRAM, consola por USB-Serial/JTAG.

Los pines y parametros se cambian en:

- `components/display/include/display_config.h` -> pines, frecuencia SPI, tamano del buffer,
  rotacion, espejado, inversion de color y orden RGB/BGR.
- `components/touch/include/touch_config.h` -> pin CS del touch, frecuencia, muestras
  promediadas y umbral de presion.

---

## Compilar y flashear

Cargar el entorno de ESP-IDF en la terminal (PowerShell):

```powershell
Set-ExecutionPolicy -Scope Process -ExecutionPolicy Bypass -Force
. 'C:\Espressif\tools\Microsoft.v5.5.4.PowerShell_profile.ps1'
```

Compilar:

```powershell
cd C:\Users\alexr\Desktop\TFT480x320
idf.py build
```

Flashear y ver el log (sustituye `COM12` por tu puerto):

```powershell
idf.py -p COM12 flash monitor
```

Salir del monitor con `Ctrl + ]`.

Si cambias pines, particiones o cualquier opcion de `sdkconfig.defaults`, borra
`sdkconfig` y vuelve a compilar para que se apliquen los valores por defecto:

```powershell
Remove-Item sdkconfig
idf.py build
```

---

## Que muestra al arrancar

`main/main.c` hace, en este orden:

1. `nvs_flash_init()` (necesario para guardar la calibracion del touch).
2. `display_init()` -> bus SPI + panel ST7796S + backlight.
3. `touch_init()` -> dispositivo SPI del XPT2046 y carga de calibracion de NVS.
4. Un auto-test de lectura del touch (aparece en el log).
5. `app_ui_start()` -> LVGL y, si hace falta, la pantalla de calibracion.

Log esperado al arrancar:

```
I display: ST7796S 480x320 listo (SPI 40 MHz, BGR, invert=0)
I touch:   XPT2046 listo en CS=40 (2000 kHz)
I app:     Auto-test touch: err=0 pressed=0 raw=0,0 z=0
I ui:      LVGL 8.4.0: 480x320, buffer 480x40 px (x2), 20 ms
I ui:      UI lista
```

La pantalla de prueba (`components/ui/ui_demo.c`) incluye:

- Cabecera con el modelo y un contador de FPS.
- Barras de color **R G B C M Y W K** (sirven para comprobar que los colores son correctos).
- Tres gradientes.
- Zona tactil donde se dibuja una estela al arrastrar, con los valores crudos y
  las coordenadas de pantalla en tiempo real.
- Un slider, un switch y un boton para comprobar que el touch responde donde debe.

---

## Calibracion del touch

La calibracion es de **2 puntos** y se guarda en NVS (namespace `touch`, clave `cal`),
asi que solo hace falta hacerla una vez.

- **Primer arranque**: como no hay calibracion guardada, se abre sola.
- **Recalibrar**: manten pulsada la pantalla mientras reinicias la placa (reset o
  `idf.py -p COM12 flash`). Al arrancar se detecta el toque y se vuelve a abrir.
- Toca el **circulo verde** que aparece arriba a la izquierda (60,60) y luego el de
  abajo a la derecha (420,260). Al terminar se guarda y se abre la pantalla de prueba.
- Hay un **timeout de 40 segundos**: si no tocas, se usa la calibracion por defecto y
  se continua.

Para borrar la calibracion desde codigo: `touch_calibration_reset()`.

Si el touch va "al reves" o los ejes estan cruzados, la propia calibracion lo detecta
automaticamente. Si aun asi no acierta, revisa el umbral `TOUCH_Z_THRESHOLD` en
`touch_config.h` (sube si se auto-toca, baja si cuesta detectar el toque).

---

## Ajustes tipicos si algo se ve mal

Todo en `components/display/include/display_config.h`:

| Sintoma | Cambio |
|---|---|
| La imagen sale en negativo | `DISPLAY_INVERT_COLOR` a `1` |
| El rojo y el azul salen cambiados | `DISPLAY_RGB_ORDER` a `LCD_RGB_ELEMENT_ORDER_RGB` |
| La imagen sale girada / espejada | `DISPLAY_MIRROR_X` / `DISPLAY_MIRROR_Y` |
| Quieres vertical en vez de apaisado | `DISPLAY_SWAP_XY` a `0` |
| Hay ruido o parpadeo | `DISPLAY_SPI_CLOCK_HZ` a `20 * 1000 * 1000` |
| El touch va invertido en un eje | recalibra manteniendo pulsado al reiniciar |

Si bajas la frecuencia del display, el touch no necesita cambios (va a 2 MHz aparte).

---

## Integrar la interfaz de EEZ Studio

El proyecto de EEZ Studio del usuario esta en `C:\Users\alexr\Desktop\UI_PF_EEZ\`
y declara LVGL **8.4.0**, que es exactamente la version de este proyecto.

1. En EEZ Studio, exporta el codigo (genera `ui.c`, `ui.h`, `screens.c`, `images.c`,
   `fonts.c`, `styles.c`, `vars.c`, etc.).
2. Copia esos archivos a `components/ui/` (o a una subcarpeta, por ejemplo
   `components/ui/eez/`).
3. Anade las fuentes nuevas a `components/ui/CMakeLists.txt`:

   ```cmake
   idf_component_register(
       SRCS "lvgl_port.c" "ui_demo.c" "ui_calibration.c"
            "eez/ui.c" "eez/screens.c" "eez/images.c"
            "eez/fonts.c" "eez/styles.c" "eez/vars.c"
       INCLUDE_DIRS "include" "eez"
       REQUIRES display touch
   )
   ```

4. En `components/ui/lvgl_port.c`, sustituye la llamada a `ui_demo_create()` por
   `ui_init()` (incluye antes `ui.h`). El hook esta marcado con un comentario en
   `ui_demo.c`.

Notas utiles:

- **Todo el manejo de LVGL debe hacerse dentro del lock**: `app_ui_lock()` /
  `app_ui_unlock()`. La tarea de LVGL corre aparte y protege su estado con un mutex
  recursivo.
- Las funciones de EEZ que se llamen desde otras tareas (por ejemplo al recibir datos
  por WiFi o UART) tienen que ir envueltas en `app_ui_lock(portMAX_DELAY)`.
- Los buffers de dibujo ya estan en RAM interna con capacidad DMA (2 x 480x40 px).
- `CONFIG_LV_COLOR_16_SWAP=y` esta activo en `sdkconfig.defaults`: el ST7796S por SPI
  espera el byte alto primero y asi LVGL lo manda ya ordenado.

---

## Estructura del proyecto

```
TFT480x320/
├── CMakeLists.txt
├── sdkconfig.defaults          # target, flash, consola USB y opciones de LVGL
├── main/
│   ├── main.c                  # nvs -> display -> touch -> LVGL
│   └── CMakeLists.txt
└── components/
    ├── display/
    │   ├── display.c           # bus SPI, panel ST7796S, flush
    │   ├── include/display.h
    │   ├── include/display_config.h
    │   └── idf_component.yml   # espressif/esp_lcd_st7796
    ├── touch/
    │   ├── touch.c             # driver XPT2046, calibracion, NVS
    │   ├── include/touch.h
    │   └── include/touch_config.h
    └── ui/
        ├── lvgl_port.c         # tarea LVGL, flush, indev, mutex
        ├── ui_demo.c           # pantalla de prueba (se sustituye por EEZ)
        ├── ui_calibration.c    # calibracion interactiva de 2 puntos
        ├── include/app_ui.h
        ├── include/ui_demo.h
        ├── include/ui_calibration.h
        └── idf_component.yml   # lvgl/lvgl ~8.4.0
```

---

## Detalles de implementacion que conviene conocer

- **Bus SPI compartido**: la pantalla y el touch usan `SPI2_HOST`. El flush de LVGL es
  **sincrono** (espera el fin de la transferencia DMA en un semaforo) para que la
  lectura del touch nunca compita con una transferencia de video en curso. Sin esto,
  el arbitraje del bus en ESP-IDF puede bloquearse.
- **Touch sin IRQ**: se lee por polling (LVGL lo consulta cada ~30 ms y la calibracion
  cada 25 ms).
- **GPIO 40** es el pin JTAG MTDO del ESP32-S3; se usa como CS del touch y no afecta
  al USB-Serial/JTAG.
- **Texto sin acentos**: las fuentes Montserrat por defecto de LVGL no incluyen los
  caracteres Latin-1, por eso los textos de la UI de prueba van sin tildes.
