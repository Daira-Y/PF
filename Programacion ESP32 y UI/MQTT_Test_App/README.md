# VerMqtt

Página **estática** (HTML + CSS + JS, sin backend ni build) para monitorizar y
controlar el ESP32 por MQTT. Clasifica la información en secciones y además
incluye un apartado de **JSON crudo**.

```
index.html          estructura y secciones
styles.css          estilos (tema oscuro/claro)
app.js              conexión MQTT, render, comandos y diagnóstico
vendor/mqtt.min.js  mqtt.js v5.10.4 (local, sin CDN)
```

## Arrancar

**Opción A — doble clic** en `index.html`. Suele funcionar con `ws://`.

**Opción B — servidor local (recomendado):**

```powershell
cd C:\Users\alexr\Desktop\VerMqtt
python -m http.server 8000
```

Abrir <http://localhost:8000>.

**Opción C — tu servidor:** subir la carpeta tal cual como contenido estático.

## Conectar

| Campo | Valor |
|---|---|
| URL WebSocket | `ws://broker.emqx.io:8083/mqtt` (o `wss://broker.emqx.io:8084/mqtt`) |
| Prefijo | `tft480x320/4556b0` |
| Token | el del equipo (por defecto `da563bc3623d4120`) |
| Client ID | cualquiera único (`vermqtt-xxxxxx` por defecto) |

> El navegador **no puede** usar TCP `1883`; MQTT va por **WebSocket**.
> - Página en `http://` o `file://` → usa `ws://...:8083/mqtt`
> - Página en `https://` → usa `wss://...:8084/mqtt` (si no, el navegador bloquea el contenido mixto)

Pulsa **Conectar**. La app se suscribe a `<prefijo>/#` y a `tft480x320/+/status`
(para autodetección de prefijo).

## Secciones

- **Conexión** — URL WS, prefijo, token, client id, usuario/password opcional.
- **¿Funciona mi servidor?** — checklist en vivo: WS, suscripción, `status online`,
  telemetría reciente, ping→ack, autenticación, snapshot de reglas, retained y acks.
  Botón **Probar servidor** (ping + `alarms.list`).
- **Estado** — `online/offline`, antigüedad, retained, contadores.
- **Telemetría** — uptime, heap, RSSI, IP, alarmas, token, sensores y mini-gráficas.
- **Alarmas activas** — snapshot de `alarms/active`.
- **Reglas** — tabla de `alarms/rules`; switch enable/disable, editar, eliminar,
  reset por sensor, nueva regla.
- **Eventos** — `events/system` y `events/alarm` (raised/cleared).
- **Comandos** — botones rápidos, comando libre con payload JSON y simulación de sensor.
- **Acks** — respuestas del equipo (`ok`, `code`, `msg`, `applied`).
- **JSON crudo** — selector de tema, JSON formateado, copiar y stream de mensajes.

## Topics usados

| Topic | Dirección | Uso |
|---|---|---|
| `<prefijo>/status` | recibe | online/offline (LWT) |
| `<prefijo>/telemetry` | recibe | telemetría cada 30 s |
| `<prefijo>/events/system` | recibe | eventos del sistema |
| `<prefijo>/events/alarm` | recibe | raised/cleared |
| `<prefijo>/alarms/rules` | recibe | snapshot de reglas (retained) |
| `<prefijo>/alarms/active` | recibe | snapshot de activas (retained) |
| `<prefijo>/ack` | recibe | respuesta a comandos |
| `<prefijo>/cmd` | **envía** | comandos (QoS 1) |

## Comandos

`ping` (sin token), `alarms.list`, `alarms.get`, `alarms.add`, `alarms.update`,
`alarms.remove`, `alarms.enable`, `alarms.disable`, `alarms.reset`,
`sensor.simulate`.

El `id` se genera automáticamente si se deja vacío. Repetir el mismo `id`+`cmd`
en menos de 60 s devuelve el ack anterior (idempotencia). El rate limit del equipo
es 8 de ráfaga y 4/s; si se excede responde `rate_limited`.

## Notas

- Los ajustes y el token se guardan en `localStorage` del navegador.
- No hay backend ni se envían datos a ningún sitio salvo al broker MQTT.
- `vendor/mqtt.min.js` está incluido para funcionar sin internet/CDN.
