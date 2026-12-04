# WiFi UI

Integracion de WiFi para la pantalla EEZ de `TFT480x320` (ESP32-S3).

## Que hace

- Escanea redes 2.4 GHz al entrar en la pantalla **Configuracion Wi-Fi** y cada ~15 s.
- Muestra las redes en `objects.wifi_list` ordenadas por senal.
- Al tocar una red actualiza `wifi_details_title` y `wifi_details_segu_answer`.
- Al pulsar **Conectar** lee la contrasena de `objects.input_wifi_details_pass`,
  guarda SSID/contrasena en NVS **solo si la conexion termina bien** y se conecta.
- Al conectar correctamente borra la contrasena del textarea y cambia el boton a
  **Desconectar**.
- Al pulsar **Desconectar** se desconecta y borra `ssid`/`pass` de NVS para que no
  se auto-conecte al reiniciar.
- Auto-conecta al arrancar si hay credenciales guardadas (maximo 3 reintentos).
- Actualiza el estado WiFi en **todas** las pantallas: LEDs y textos de los 8
  navbars, la tarjeta de `main` (`obj6`) y la de `diagnostic`
  (`card_medition_13` + `card_unit_9`).
- Actualiza `conecction_state_wifi`, `ip_direction_wifi`, `send_dates_state` y
  `lastdate_sendinfo_wifi`.
- Textos del navbar:
  - `WiFi OK` (verde): conectado
  - `WiFi...` (naranja): conectando / obteniendo IP
  - `WiFi Error` (rojo): error
  - `WiFi Off` (rojo): desconectado
  - `WiFi --` (gris): iniciando / sin conexion
- El estado se escribe completo en la etiqueta `navbar_state_text_*`. En las
  pantallas que tenian una etiqueta `OK` separada (`navbar_state_text`,
  `_2`, `_4`, `_6`) esa etiqueta se oculta para no duplicar el texto.

## Archivos que NO se deben borrar al reexportar desde EEZ Studio

Conservar tal cual:

```
components/wifi_ui/            (componente completo)
components/clock_ui/           (reloj, NTP y ajuste manual)
components/ui/                 (lvgl_port.c, ui_calibration.c, include/)
components/gui/CMakeLists.txt
components/gui/include/        (shim de <lvgl/lvgl.h>)
sdkconfig.defaults
partitions.csv                 (si algun dia se crea)
```

Los archivos generados por EEZ (`ui.c/h`, `screens.c/h`, `styles.*`, `images.*`,
`fonts.h`, `vars.h`, `actions.h`, `structs.h`, `eez-flow.*`, `ui_image_id.c`) se
pueden reemplazar sin problema: la logica WiFi vive fuera de ellos.

## Integracion

`components/ui/lvgl_port.c` llama a `wifi_ui_start()` y `clock_ui_start()` una
sola vez, dentro de la tarea de LVGL, justo despues de `ui_init()`:

```c
ui_init();
wifi_ui_start();
clock_ui_start();
```

`wifi_ui_start()` crea un `lv_timer` de 200 ms. Todo el acceso a LVGL se hace
desde ese timer (tarea de LVGL). Los eventos de WiFi solo actualizan flags
atomicos, y el timer los aplica a la UI.

## NVS

Namespace `wifi_ui`:

- `ssid`: nombre de la red
- `pass`: contrasena (texto plano; el NVS del ESP32 no esta cifrado por defecto)

Namespace `clock_ui`:

- `epoch`: ultima hora valida (se guarda al sincronizar NTP o al ajustar a mano)

## Fecha y hora

El componente `components/clock_ui/` se arranca justo despues de `wifi_ui_start()`:

```c
ui_init();
wifi_ui_start();
clock_ui_start();
```

- Zona horaria **UTC-4** (Republica Dominicana, sin horario de verano).
- Sincroniza por NTP (`pool.ntp.org`) cuando hay conexion WiFi.
- Si NVS no tiene una hora valida (por ejemplo, justo despues de flashear), usa
  la hora de compilacion como aproximacion hasta que NTP sincronice.
- Actualiza las 8 etiquetas `navbar_time*` y la fila `card_unit_12` de Settings.
- Las horas del navbar se alinean a la derecha en `x=442` (ancho 36) y el texto WiFi en `x=360` (ancho 80), para que nada se salga del navbar.
- Al entrar en **Diagnostic** actualiza `card_unit_7` con la hora del chequeo.
- La fila **Fecha y hora** de Settings es pulsable: abre un dialogo con rollers
  para dia, mes, ano, hora y minuto.
- Un ajuste manual detiene NTP durante esa sesion; al reiniciar NTP vuelve a
  sincronizar.
- Si no hay hora valida se muestra `--:--` / `--/--/---- - --:--`.

## API para el futuro envio de datos

Declarada en `include/wifi_ui.h`:

```c
bool wifi_ui_is_connected(void);
bool wifi_ui_get_ip(char *buffer, size_t buffer_size);

void wifi_ui_set_send_status(const char *text);      /* "Enviando", "Error", ... */
void wifi_ui_set_last_send_time(const char *text);   /* "27/11/2026 10:18" */

void wifi_ui_scan(void);
esp_err_t wifi_ui_connect(const char *ssid, const char *password);
void wifi_ui_disconnect(void);
void wifi_ui_forget(void);   /* desconecta y borra SSID/clave de NVS */
```

`wifi_ui_set_send_status()` y `wifi_ui_set_last_send_time()` se pueden llamar
desde cualquier tarea; el timer aplica el texto en la UI. El envio real de datos
todavia no esta implementado.

## Notas

- El ESP32-S3 solo trabaja en 2.4 GHz.
- Soporta WPA2/WPA3 Personal. Las redes Enterprise no estan soportadas por esta UI.
- Las contrasenas WPA/WPA2/WPA3 deben tener entre 8 y 64 caracteres.
- Los textos de la UI van sin acentos porque las fuentes Montserrat incluidas no
  traen Latin-1.
- El escaneo se pausa mientras el teclado esta visible o el textarea tiene foco.


