# MQTT

Broker por defecto: `broker.emqx.io:1883` (TCP, sin TLS).

## Identidad y topics

- `client_id`: `tft-<ultimos 6 de la MAC>`
- Prefijo: `tft480x320/<ultimos 6 de la MAC>` (ej. `tft480x320/4556b0`)
- Token: 16 hex persistente en NVS (`mqtt_cfg/token`). Se muestra al arrancar en el log
  (`mqtt_link: ... token=...`) y se publica en `telemetry`.

| Topic | QoS | Retain | Contenido |
|---|---|---|---|
| `<prefijo>/status` | 1 | si | `online` / `offline` (LWT) |
| `<prefijo>/telemetry` | 0 | no | ts, uptime, heap, ip, rssi, token, sensors, alarmas |
| `<prefijo>/events/system` | 1 | no | eventos del sistema |
| `<prefijo>/events/alarm` | 1 | no | `raised` / `cleared` |
| `<prefijo>/alarms/rules` | 1 | si | snapshot de reglas |
| `<prefijo>/alarms/active` | 1 | si | snapshot de alarmas activas |
| `<prefijo>/cmd` | 1 | no | comandos entrantes |
| `<prefijo>/ack` | 1 | no | respuesta a cada comando |

## Formato de comando

```json
{
  "id": "uuid-o-texto-unico",
  "cmd": "alarms.add",
  "token": "da563bc3623d4120",
  "payload": { }
}
```

- `id` + `cmd` identifican el comando para la **idempotencia**.
- El `token` se acepta en la raiz o dentro de `payload`.
- `ping` no requiere token (diagnostico). El resto si.
- Orden interno: replay idempotente -> rate limit -> autenticacion -> ejecucion.
- Rate limit: bucket de **8** comandos con recarga de **4/s** (rafaga 8).
- Idempotencia: se cachean los ultimos 8 `ack` durante 60 s por `id`+`cmd`.
  Se cachean exitos y errores definitivos (`invalid_arg`, `unknown_sensor`,
  `unknown_cmd`, `not_found`). No se cachean `unauthorized` ni `rate_limited`.

## Ack

```json
{ "id": "...", "cmd": "...", "ok": true, "code": "ok", "msg": "...", "applied": true }
```

Los comandos CRUD anaden `result` con el objeto afectado.

Codigos: `ok`, `invalid_json`, `invalid_arg`, `unknown_cmd`, `unknown_sensor`,
`not_found`, `storage_error`, `unauthorized`, `rate_limited`, `busy`.

## Comandos

### ping (sin token)

```json
{ "id": "p1", "cmd": "ping" }
```

### sensor.simulate (token)

```json
{
  "id": "sim1",
  "cmd": "sensor.simulate",
  "token": "da563bc3623d4120",
  "payload": { "sensor": 0, "value": 12.5, "valid": true, "duration_ms": 5000, "restore": "previous" }
}
```

`restore`: `previous` | `hold` | omitido (invalida al terminar `duration_ms`).

### alarms.list (token)

Publica de nuevo `alarms/rules` y `alarms/active` y responde con el conteo.

```json
{ "id": "l1", "cmd": "alarms.list", "token": "da563bc3623d4120" }
```

### alarms.get (token)

```json
{ "id": "g1", "cmd": "alarms.get", "token": "da563bc3623d4120", "payload": { "id": "al-000001" } }
```

### alarms.add (token)

```json
{
  "id": "a1",
  "cmd": "alarms.add",
  "token": "da563bc3623d4120",
  "payload": {
    "sensor": 5,
    "condition": "above",
    "severity": "critical",
    "enabled": true,
    "low": 0,
    "high": 400,
    "clear_low": 0,
    "clear_high": 380,
    "delay_on_ms": 1500,
    "delay_off_ms": 500,
    "name": "TDS alta"
  }
}
```

`sensor` es obligatorio. `condition`: `out_of_range` | `above` | `below` | `rapid_change`.
`severity`: `warn` | `critical`. El `id` lo genera el equipo (`al-000001`, ...) y es
persistente; no se reindexa ni se reutiliza.

### alarms.update (token)

Aplica solo los campos presentes sobre la regla existente.

```json
{
  "id": "u1",
  "cmd": "alarms.update",
  "token": "da563bc3623d4120",
  "payload": { "id": "al-000007", "name": "TDS alta editada", "delay_on_ms": 2500 }
}
```

### alarms.enable / alarms.disable (token)

```json
{ "id": "e1", "cmd": "alarms.disable", "token": "da563bc3623d4120", "payload": { "id": "al-000007" } }
```

### alarms.remove (token)

```json
{ "id": "r1", "cmd": "alarms.remove", "token": "da563bc3623d4120", "payload": { "id": "al-000007" } }
```

### alarms.reset (token)

Restablece los limites por defecto del sensor indicado.

```json
{ "id": "rs1", "cmd": "alarms.reset", "token": "da563bc3623d4120", "payload": { "sensor": 0 } }
```

## Ejemplo rapido con mosquitto

```bash
P=tft480x320/4556b0
T=da563bc3623d4120

mosquitto_sub -h broker.emqx.io -t "$P/#" -v

mosquitto_pub -h broker.emqx.io -t "$P/cmd" -q 1 \
  -m "{\"id\":\"l1\",\"cmd\":\"alarms.list\",\"token\":\"$T\"}"

mosquitto_pub -h broker.emqx.io -t "$P/cmd" -q 1 \
  -m "{\"id\":\"a1\",\"cmd\":\"alarms.add\",\"token\":\"$T\",\"payload\":{\"sensor\":5,\"condition\":\"above\",\"high\":400,\"name\":\"TDS alta\"}}"
```
