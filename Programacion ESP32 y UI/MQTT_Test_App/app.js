'use strict';

/* =====================================================================
   VerMqtt · monitor del ESP32 por MQTT sobre WebSocket
   Sin backend. Estado en memoria + localStorage para ajustes.
   ===================================================================== */

const $ = (sel, root = document) => root.querySelector(sel);
const $$ = (sel, root = document) => Array.from(root.querySelectorAll(sel));

const LS_SETTINGS = 'vermqtt.settings.v1';
const LS_THEME = 'vermqtt.theme';
const CAP = { raw: 300, events: 200, alarmEvents: 200, acks: 100, history: 60, stream: 40 };

const TOPICS = [
  'status', 'telemetry', 'events/system', 'events/alarm',
  'alarms/rules', 'alarms/active', 'ack', 'cmd'
];

const COND_LABEL = {
  out_of_range: 'Fuera de rango',
  above: 'Por encima',
  below: 'Por debajo',
  rapid_change: 'Cambio rápido'
};
const SEV_LABEL = { warn: 'Aviso', critical: 'Crítico' };

const S = {
  client: null,
  connected: false,
  connecting: false,
  settings: {},
  prefix: 'tft480x320/4556b0',
  subscribedPrefix: null,

  last: Object.create(null),
  knownTopics: new Set(),
  rawLog: [],

  sysEvents: [],
  alarmEvents: [],
  acks: [],

  telemetry: null,
  telemetryAt: 0,
  history: [],
  statusText: null,
  statusAt: 0,
  statusRetained: false,

  rules: [],
  active: [],

  stats: { in: 0, out: 0, err: 0, reconnects: 0 },
  msgTimes: [],

  lastPingId: null,
  pingOk: null,
  pingRtt: null,
  authOk: false,
  listOk: false,
  retainedSeen: false,

  pending: new Map(),
  discoveredPrefix: null,
  selectedRaw: null,
  ruleEditingId: null
};

/* ----------------------------- utilidades ----------------------------- */

function esc(value) {
  return String(value == null ? '' : value).replace(/[&<>"']/g, (c) => ({
    '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;', "'": '&#39;'
  }[c]));
}

function genId() {
  return 'web-' + Date.now().toString(36) + '-' + Math.random().toString(36).slice(2, 6);
}

function setText(id, value) {
  const el = document.getElementById(id);
  if (el) el.textContent = value;
}

function num(value) {
  if (value === null || value === undefined || value === '') return '—';
  const n = Number(value);
  if (!Number.isFinite(n)) return String(value);
  if (Number.isInteger(n)) return String(n);
  return String(parseFloat(n.toFixed(3)));
}

function fmtTime(epochSec) {
  if (!epochSec) return '—';
  try {
    return new Intl.DateTimeFormat('es-ES', {
      timeZone: 'Etc/GMT+4', hour12: false,
      year: 'numeric', month: '2-digit', day: '2-digit',
      hour: '2-digit', minute: '2-digit', second: '2-digit'
    }).format(new Date(epochSec * 1000));
  } catch { return String(epochSec); }
}

function fmtTimeMs(ms) {
  return fmtTime(Math.floor(ms / 1000));
}

function rel(ms) {
  if (!ms) return '—';
  const s = Math.max(0, Math.round((Date.now() - ms) / 1000));
  if (s < 2) return 'ahora';
  if (s < 60) return 'hace ' + s + ' s';
  const m = Math.floor(s / 60);
  if (m < 60) return 'hace ' + m + ' min';
  const h = Math.floor(m / 60);
  if (h < 24) return 'hace ' + h + ' h';
  return 'hace ' + Math.floor(h / 24) + ' d';
}

function fmtUptime(sec) {
  if (sec === null || sec === undefined || !Number.isFinite(Number(sec))) return '—';
  let s = Math.max(0, Math.floor(Number(sec)));
  const d = Math.floor(s / 86400); s -= d * 86400;
  const h = Math.floor(s / 3600); s -= h * 3600;
  const m = Math.floor(s / 60); s -= m * 60;
  return (d ? d + 'd ' : '') +
    String(h).padStart(2, '0') + 'h ' +
    String(m).padStart(2, '0') + 'm ' +
    String(s).padStart(2, '0') + 's';
}

function toast(message, kind = 'info') {
  const box = $('#toasts');
  if (!box) return;
  const el = document.createElement('div');
  el.className = 'toast ' + kind;
  el.textContent = message;
  box.appendChild(el);
  setTimeout(() => {
    el.style.opacity = '0';
    el.style.transform = 'translateY(6px)';
    el.style.transition = 'opacity .2s, transform .2s';
    setTimeout(() => el.remove(), 220);
  }, 4200);
}

function normalizePrefix(value) {
  return String(value || '').trim().replace(/^\/+|\/+$/g, '');
}

/* ----------------------------- ajustes ----------------------------- */

function loadSettings() {
  let saved = {};
  try { saved = JSON.parse(localStorage.getItem(LS_SETTINGS) || '{}') || {}; } catch { saved = {}; }

  const clientId = saved.clientId || ('vermqtt-' + Math.random().toString(16).slice(2, 8));

  S.settings = {
    wsUrl: saved.wsUrl || 'ws://broker.emqx.io:8083/mqtt',
    prefix: normalizePrefix(saved.prefix || 'tft480x320/4556b0'),
    token: saved.token !== undefined ? saved.token : 'da563bc3623d4120',
    clientId,
    username: saved.username || '',
    password: saved.password || ''
  };
  S.prefix = S.settings.prefix;

  $('#wsUrl').value = S.settings.wsUrl;
  $('#prefix').value = S.settings.prefix;
  $('#token').value = S.settings.token;
  $('#clientId').value = S.settings.clientId;
  $('#username').value = S.settings.username;
  $('#password').value = S.settings.password;
}

function saveSettings() {
  S.settings.wsUrl = $('#wsUrl').value.trim();
  S.settings.prefix = normalizePrefix($('#prefix').value);
  S.settings.token = $('#token').value.trim();
  S.settings.clientId = $('#clientId').value.trim();
  S.settings.username = $('#username').value;
  S.settings.password = $('#password').value;
  try { localStorage.setItem(LS_SETTINGS, JSON.stringify(S.settings)); } catch { /* ignore */ }
  updateMixedWarn();
  updateTopicLabels();
}

function updateMixedWarn() {
  const warn = $('#mixedWarn');
  if (!warn) return;
  const wsUrl = $('#wsUrl').value.trim();
  warn.hidden = !(location.protocol === 'https:' && /^ws:\/\//i.test(wsUrl));
}

function updateTopicLabels() {
  S.prefix = normalizePrefix($('#prefix').value) || S.settings.prefix;
  const label = S.prefix + '/cmd';
  setText('cmdTopicLabel', label);
  renderRawTopics();
}

/* ----------------------------- tema ----------------------------- */

function applyTheme(theme) {
  document.documentElement.dataset.theme = theme;
  const btn = $('#themeBtn');
  if (btn) btn.textContent = theme === 'dark' ? '🌙 Tema' : '☀️ Tema';
  try { localStorage.setItem(LS_THEME, theme); } catch { /* ignore */ }
}

function initTheme() {
  let theme = null;
  try { theme = localStorage.getItem(LS_THEME); } catch { /* ignore */ }
  if (!theme) theme = window.matchMedia && window.matchMedia('(prefers-color-scheme: light)').matches ? 'light' : 'dark';
  applyTheme(theme);
}

/* ----------------------------- conexión ----------------------------- */

function setConnState(kind, text) {
  const pill = $('#connPill');
  const txt = $('#connPillText');
  const map = {
    connected: 'pill-ok',
    connecting: 'pill-warn',
    disconnected: 'pill-idle',
    error: 'pill-err'
  };
  if (pill) {
    pill.className = 'pill ' + (map[kind] || 'pill-idle');
  }
  if (txt) txt.textContent = text || kind;
  if ($('#connectBtn')) $('#connectBtn').disabled = kind === 'connected' || kind === 'connecting';
  if ($('#disconnectBtn')) $('#disconnectBtn').disabled = kind === 'disconnected' || kind === 'error';
  if ($('#pingBtn')) $('#pingBtn').disabled = kind !== 'connected';
  if ($('#selfTestBtn')) $('#selfTestBtn').disabled = kind !== 'connected';
  const meta = $('#connMeta');
  if (meta && kind === 'disconnected') meta.textContent = 'Sin conexión.';
}

function connect() {
  if (S.client) return;
  saveSettings();

  if (!window.mqtt) {
    toast('No se cargó mqtt.js (vendor/mqtt.min.js).', 'err');
    return;
  }
  if (!S.settings.wsUrl) {
    toast('Falta la URL WebSocket.', 'warn');
    return;
  }
  if (!S.settings.clientId) {
    S.settings.clientId = 'vermqtt-' + Math.random().toString(16).slice(2, 8);
    $('#clientId').value = S.settings.clientId;
  }

  const opts = {
    clientId: S.settings.clientId,
    clean: true,
    reconnectPeriod: 4000,
    connectTimeout: 10000,
    keepalive: 60,
    protocolVersion: 4
  };
  if (S.settings.username) opts.username = S.settings.username;
  if (S.settings.password) opts.password = S.settings.password;

  let client;
  try {
    client = mqtt.connect(S.settings.wsUrl, opts);
  } catch (err) {
    toast('No se pudo iniciar MQTT: ' + err.message, 'err');
    return;
  }

  S.client = client;
  S.pingOk = null;
  S.pingRtt = null;
  setConnState('connecting', 'Conectando…');

  client.on('connect', onMqttConnect);

  client.on('reconnect', () => {
    S.stats.reconnects++;
    S.connected = false;
    S.subscribedPrefix = null;
    setConnState('connecting', 'Reconectando…');
    renderDiagnostics();
  });

  client.on('close', () => {
    S.connected = false;
    S.subscribedPrefix = null;
    if (S.client) setConnState('disconnected', 'Conexión cerrada');
    renderDiagnostics();
  });

  client.on('offline', () => {
    S.connected = false;
    if (S.client) setConnState('connecting', 'Sin conexión MQTT');
    renderDiagnostics();
  });

  client.on('error', (err) => {
    S.stats.err++;
    toast('MQTT: ' + (err && err.message ? err.message : String(err)), 'err');
    renderStats();
    renderDiagnostics();
  });

  client.on('message', onMessage);
}

function onMqttConnect() {
  S.connected = true;
  S.connecting = false;
  S.stats.err = 0;
  setConnState('connected', 'Conectado');
  subscribeAll();
  renderDiagnostics();
  renderStats();
  setTimeout(() => doPing(true), 500);
}

function subscribeAll() {
  const client = S.client;
  if (!client) return;

  if (S.subscribedPrefix && S.subscribedPrefix !== S.prefix) {
    try { client.unsubscribe(S.subscribedPrefix + '/#'); } catch { /* ignore */ }
  }

  const filters = [S.prefix + '/#', 'tft480x320/+/status'];
  client.subscribe(filters, { qos: 1 }, (err) => {
    if (err) {
      toast('Error al suscribirse: ' + err.message, 'err');
      return;
    }
    S.subscribedPrefix = S.prefix;
    renderDiagnostics();
  });
}

function applyPrefix(newPrefix) {
  const p = normalizePrefix(newPrefix);
  if (!p) return;
  const changed = p !== S.prefix;
  S.prefix = p;
  S.settings.prefix = p;
  $('#prefix').value = p;
  try { localStorage.setItem(LS_SETTINGS, JSON.stringify(S.settings)); } catch { /* ignore */ }
  updateTopicLabels();
  if (changed && S.connected) {
    subscribeAll();
    toast('Prefijo cambiado a ' + p, 'ok');
  }
  renderDiagnostics();
}

function disconnect() {
  const c = S.client;
  S.client = null;
  S.connected = false;
  S.subscribedPrefix = null;
  if (c) {
    try { c.end(true); } catch { /* ignore */ }
  }
  setConnState('disconnected', 'Desconectado');
  renderDiagnostics();
}

/* ----------------------------- mensajes ----------------------------- */

function onMessage(topic, payload, packet) {
  S.stats.in++;

  let text = '';
  try { text = payload.toString('utf8'); } catch { text = String(payload); }

  let obj = null;
  let jsonError = false;
  try {
    obj = JSON.parse(text);
  } catch { jsonError = true; }

  const retained = !!(packet && packet.retained);
  const at = Date.now();

  const entry = { topic, text, obj, jsonError, at, retained, qos: packet && packet.qos };
  S.last[topic] = entry;
  S.knownTopics.add(topic);
  S.rawLog.unshift(entry);
  if (S.rawLog.length > CAP.raw) S.rawLog.length = CAP.raw;
  if (retained) S.retainedSeen = true;

  S.msgTimes.push(at);
  const cutoff = at - 60000;
  while (S.msgTimes.length && S.msgTimes[0] < cutoff) S.msgTimes.shift();

  // autodetección de prefijo
  const m = /^tft480x320\/([^/]+)\/status$/.exec(topic);
  if (m) {
    const found = 'tft480x320/' + m[1];
    if (found !== S.prefix) {
      S.discoveredPrefix = found;
      const wrap = $('#detectWrap');
      if (wrap) wrap.hidden = false;
      setText('detectPrefix', found);
    }
  }

  const suffix = topic === S.prefix ? '' :
    (topic.startsWith(S.prefix + '/') ? topic.slice(S.prefix.length + 1) : null);

  if (suffix === 'status') {
    S.statusText = text.trim();
    S.statusAt = at;
    S.statusRetained = retained;
    renderStatus();
  } else if (suffix === 'telemetry') {
    if (obj && typeof obj === 'object') {
      S.telemetry = obj;
      S.telemetryAt = at;
      if (obj.token && !$('#token').value.trim()) {
        $('#token').value = obj.token;
        S.settings.token = obj.token;
        try { localStorage.setItem(LS_SETTINGS, JSON.stringify(S.settings)); } catch { /* ignore */ }
        setText('tokenNote', 'Token autocompletado desde telemetry.');
      }
      S.history.push({
        at,
        heap: Number(obj.heap) || null,
        rssi: Number(obj.rssi) || null
      });
      if (S.history.length > CAP.history) S.history.shift();
      renderTelemetry();
    }
  } else if (suffix === 'events/system') {
    if (obj && typeof obj === 'object') {
      S.sysEvents.unshift({ ...obj, _at: at });
      if (S.sysEvents.length > CAP.events) S.sysEvents.length = CAP.events;
      renderSysEvents();
    }
  } else if (suffix === 'events/alarm') {
    if (obj && typeof obj === 'object') {
      S.alarmEvents.unshift({ ...obj, _at: at });
      if (S.alarmEvents.length > CAP.alarmEvents) S.alarmEvents.length = CAP.alarmEvents;
      renderAlarmEvents();
    }
  } else if (suffix === 'alarms/rules') {
    if (Array.isArray(obj)) {
      S.rules = obj;
      renderRules();
      renderStats();
    }
  } else if (suffix === 'alarms/active') {
    if (Array.isArray(obj)) {
      S.active = obj;
      renderActive();
      renderStats();
    }
  } else if (suffix === 'ack') {
    if (obj && typeof obj === 'object') onAck(obj, at);
  }

  renderStats();
  if (S.selectedRaw === topic || !S.selectedRaw) {
    if (!S.selectedRaw) S.selectedRaw = topic;
    renderRawView();
  }
  renderRawStream();
  if (S.knownTopics.size !== $$('#rawTopic option').length) renderRawTopics();
  renderDiagnostics();
}

function onAck(ack, at) {
  S.acks.unshift({ ...ack, _at: at });
  if (S.acks.length > CAP.acks) S.acks.length = CAP.acks;

  if (ack.id && ack.id === S.lastPingId) {
    const sent = S.pending.get(ack.id);
    S.pingRtt = sent ? at - sent : null;
    S.pingOk = !!ack.ok;
  }
  if (ack.cmd && ack.cmd !== 'ping' && ack.ok) S.authOk = true;
  if (ack.cmd === 'alarms.list' && ack.ok) S.listOk = true;

  const box = $('#lastAck');
  if (box) {
    box.classList.remove('empty');
    box.textContent = JSON.stringify(ack, null, 2);
  }

  renderAcks();
  renderDiagnostics();
}

/* ----------------------------- estado / telemetría ----------------------------- */

function renderStatus() {
  const badge = $('#statusBadge');
  if (badge) {
    if (S.statusText === 'online') {
      badge.className = 'pill pill-ok';
      badge.innerHTML = '<span class="dot"></span><span>online</span>';
    } else if (S.statusText === 'offline') {
      badge.className = 'pill pill-err';
      badge.innerHTML = '<span class="dot"></span><span>offline</span>';
    } else if (S.statusText != null) {
      badge.className = 'pill pill-warn';
      badge.innerHTML = '<span class="dot"></span><span>' + esc(S.statusText) + '</span>';
    } else {
      badge.className = 'pill pill-idle';
      badge.innerHTML = '<span class="dot"></span><span>sin dato</span>';
    }
  }
  setText('statusAge', S.statusAt ? rel(S.statusAt) : '—');
  setText('statusRetained', S.statusAt ? (S.statusRetained ? 'sí' : 'no') : '—');
}

function renderTelemetry() {
  const t = S.telemetry || {};
  setText('tUptime', t.uptime !== undefined ? fmtUptime(t.uptime) : '—');
  setText('tHeap', t.heap !== undefined ? num(Math.round(Number(t.heap) / 1024)) + ' KB' : '—');
  setText('tRssi', t.rssi !== undefined ? num(t.rssi) + ' dBm' : '—');
  setText('tIp', t.ip || '—');
  setText('tAlarms', t.alarms !== undefined ? num(t.alarms) : '—');
  setText('tActive', t.active_alarms !== undefined ? num(t.active_alarms) : '—');
  setText('tTs', t.ts ? fmtTime(t.ts) : '—');
  setText('tToken', t.token || '—');
  setText('telemetryAge', S.telemetryAt ? rel(S.telemetryAt) : 'sin datos');

  const list = $('#sensors');
  if (list) {
    const sensors = Array.isArray(t.sensors) ? t.sensors : null;
    if (!sensors || !sensors.length) {
      list.innerHTML = '<p class="empty">Sin lecturas todavía.</p>';
    } else {
      list.innerHTML = sensors.map((v, i) => {
        const invalid = v === null || v === undefined;
        return '<div class="sensor ' + (invalid ? 'invalid' : '') + '">' +
          '<span>Sensor ' + i + '</span>' +
          '<strong>' + (invalid ? 'sin dato' : esc(v)) + '</strong>' +
          '</div>';
      }).join('');
    }
    setText('sensorsHint', sensors ? sensors.length + ' sensores' : '');
  }

  const heaps = S.history.map((h) => h.heap).filter((v) => v !== null);
  const rssis = S.history.map((h) => h.rssi).filter((v) => v !== null);
  drawSpark($('#sparkHeap'), heaps, 'var(--accent)');
  drawSpark($('#sparkRssi'), rssis, 'var(--ok)');
}

function drawSpark(svg, values, color) {
  if (!svg) return;
  svg.innerHTML = '';
  if (!values.length) return;

  const w = 100;
  const h = 30;
  const pad = 2;
  let min = Math.min(...values);
  let max = Math.max(...values);
  if (max - min < 1e-9) { min -= 1; max += 1; }

  const points = values.map((v, i) => {
    const x = values.length === 1 ? w / 2 : (i / (values.length - 1)) * w;
    const y = h - pad - ((v - min) / (max - min)) * (h - pad * 2);
    return x.toFixed(2) + ',' + y.toFixed(2);
  }).join(' ');

  const line = document.createElementNS('http://www.w3.org/2000/svg', 'polyline');
  line.setAttribute('points', points);
  line.setAttribute('stroke', color);
  svg.appendChild(line);
}

/* ----------------------------- reglas / activas ----------------------------- */

function renderRules() {
  const body = $('#rulesBody');
  if (!body) return;
  setText('rulesCount', String(S.rules.length));
  setText('statRules', String(S.rules.length));

  if (!S.rules.length) {
    body.innerHTML = '<tr><td colspan="10" class="empty">Sin reglas. Pulsa «Refrescar» o envía <code>alarms.list</code>.</td></tr>';
    return;
  }

  body.innerHTML = S.rules.map((r) => {
    const id = esc(r.id);
    const range = r.condition === 'rapid_change' ? '—' : num(r.low) + ' … ' + num(r.high);
    const clear = r.condition === 'rapid_change' ? '—' : num(r.clear_low) + ' … ' + num(r.clear_high);
    return '<tr class="' + (r.enabled ? '' : 'row-disabled') + '">' +
      '<td class="mono">' + id + '</td>' +
      '<td>' + esc(r.name || '') + '</td>' +
      '<td>' + esc(r.sensor) + '</td>' +
      '<td>' + esc(COND_LABEL[r.condition] || r.condition) + '</td>' +
      '<td><span class="tag">' + esc(SEV_LABEL[r.severity] || r.severity) + '</span></td>' +
      '<td class="switch-cell"><input type="checkbox" data-act="toggle" data-id="' + id + '"' + (r.enabled ? ' checked' : '') + '></td>' +
      '<td class="mono">' + range + '</td>' +
      '<td class="mono">' + clear + '</td>' +
      '<td class="mono">' + num(r.delay_on_ms) + ' / ' + num(r.delay_off_ms) + ' ms</td>' +
      '<td><div class="actions-cell">' +
        '<button class="btn btn-sm" data-act="edit" data-id="' + id + '">Editar</button>' +
        '<button class="btn btn-sm btn-danger" data-act="remove" data-id="' + id + '">Eliminar</button>' +
        '<button class="btn btn-sm btn-ghost" data-act="reset" data-id="' + id + '" data-sensor="' + esc(r.sensor) + '">Reset</button>' +
      '</div></td>' +
      '</tr>';
  }).join('');
}

function renderActive() {
  const body = $('#activeBody');
  if (!body) return;
  setText('activeCount', String(S.active.length));
  setText('statActive', String(S.active.length));

  if (!S.active.length) {
    body.innerHTML = '<tr><td colspan="7" class="empty">Sin alarmas activas.</td></tr>';
    return;
  }

  body.innerHTML = S.active.map((a) => {
    const sev = a.severity === 'critical' ? 'badge-err' : 'badge-warn';
    return '<tr>' +
      '<td class="mono">' + esc(a.id) + '</td>' +
      '<td>' + esc(a.name || '') + '</td>' +
      '<td>' + esc(a.sensor) + '</td>' +
      '<td><span class="badge ' + sev + '">' + esc(SEV_LABEL[a.severity] || a.severity) + '</span></td>' +
      '<td>' + esc(a.state) + '</td>' +
      '<td class="mono">' + (a.valid ? esc(a.value) : 'inválido') + '</td>' +
      '<td class="mono">' + (a.since ? fmtTime(a.since) : '—') + '</td>' +
      '</tr>';
  }).join('');
}

/* ----------------------------- eventos ----------------------------- */

function renderSysEvents() {
  const list = $('#sysEvents');
  if (!list) return;
  if (!S.sysEvents.length) {
    list.innerHTML = '<li class="empty">Sin eventos.</li>';
    return;
  }
  list.innerHTML = S.sysEvents.slice(0, 80).map((e) => {
    const when = e.ts ? fmtTime(e.ts) : fmtTimeMs(e._at);
    return '<li><time>' + esc(when) + '</time><div class="log-body">' +
      '<span class="tag">' + esc(e.type || 'evento') + '</span>' +
      esc(e.msg || '') +
      (e.value !== undefined ? ' <span class="hint">(' + esc(e.value) + ')</span>' : '') +
      '</div></li>';
  }).join('');
}

function renderAlarmEvents() {
  const list = $('#alarmEvents');
  if (!list) return;
  if (!S.alarmEvents.length) {
    list.innerHTML = '<li class="empty">Sin eventos.</li>';
    return;
  }
  list.innerHTML = S.alarmEvents.slice(0, 80).map((e) => {
    const when = e.ts ? fmtTime(e.ts) : fmtTimeMs(e._at);
    const event = e.event || e.state || 'evento';
    const cls = event === 'raised' ? 'event-raised' : (event === 'cleared' ? 'event-cleared' : '');
    return '<li class="' + cls + '"><time>' + esc(when) + '</time><div class="log-body">' +
      '<span class="tag">' + esc(event) + '</span>' +
      (e.name ? '<strong>' + esc(e.name) + '</strong> ' : '') +
      (e.id ? '<span class="hint">' + esc(e.id) + '</span> ' : '') +
      (e.sensor !== undefined ? 'sensor ' + esc(e.sensor) + ' = ' : '') +
      (e.value !== undefined ? esc(e.value) : '') +
      (e.state ? ' · ' + esc(e.state) : '') +
      '</div></li>';
  }).join('');
}

/* ----------------------------- acks ----------------------------- */

function renderAcks() {
  const body = $('#acksBody');
  if (!body) return;
  if (!S.acks.length) {
    body.innerHTML = '<tr><td colspan="7" class="empty">Sin acks.</td></tr>';
    return;
  }
  body.innerHTML = S.acks.slice(0, 60).map((a) => {
    const cls = a.ok ? 'badge-ok' : (a.code === 'unauthorized' || a.code === 'rate_limited' ? 'badge-warn' : 'badge-err');
    return '<tr>' +
      '<td class="mono">' + esc(fmtTimeMs(a._at)) + '</td>' +
      '<td class="mono">' + esc(a.id) + '</td>' +
      '<td class="mono">' + esc(a.cmd) + '</td>' +
      '<td><span class="badge ' + cls + '">' + (a.ok ? 'sí' : 'no') + '</span></td>' +
      '<td class="mono">' + esc(a.code) + '</td>' +
      '<td>' + esc(a.msg) + '</td>' +
      '<td>' + (a.applied ? 'sí' : 'no') + '</td>' +
      '</tr>';
  }).join('');
}

/* ----------------------------- raw ----------------------------- */

function rawTopicsList() {
  const list = Array.from(S.knownTopics);
  for (const suffix of TOPICS) {
    const t = S.prefix + '/' + suffix;
    if (!list.includes(t)) list.push(t);
  }
  return list.sort();
}

function renderRawTopics() {
  const select = $('#rawTopic');
  if (!select) return;
  const current = select.value || S.selectedRaw;
  const topics = rawTopicsList();
  const preferred = [S.prefix + '/alarms/rules', S.prefix + '/telemetry', S.prefix + '/status'];
  const fallback = preferred.find((t) => topics.includes(t)) || topics[0];
  select.innerHTML = '';
  for (const t of topics) {
    const opt = document.createElement('option');
    opt.value = t;
    opt.textContent = t;
    select.appendChild(opt);
  }
  if (current && topics.includes(current)) {
    select.value = current;
    S.selectedRaw = current;
  } else if (topics.length) {
    S.selectedRaw = fallback;
    select.value = fallback;
  }
  renderRawView();
}

function renderRawView() {
  const select = $('#rawTopic');
  const view = $('#rawView');
  if (!select || !view) return;
  const topic = select.value || S.selectedRaw;
  S.selectedRaw = topic;
  const entry = topic ? S.last[topic] : null;

  if (!entry) {
    view.textContent = 'Sin datos para este tema.';
    view.classList.add('empty');
    return;
  }
  view.classList.remove('empty');
  const pretty = $('#rawPretty') && $('#rawPretty').checked;
  if (pretty && entry.obj !== null && !entry.jsonError) {
    view.textContent = JSON.stringify(entry.obj, null, 2);
  } else {
    view.textContent = entry.text;
  }
}

function renderRawStream() {
  const list = $('#rawStream');
  if (!list) return;
  setText('rawCount', String(S.rawLog.length));
  if (!S.rawLog.length) {
    list.innerHTML = '<li class="empty">Sin mensajes.</li>';
    return;
  }
  list.innerHTML = '';
  for (const e of S.rawLog.slice(0, CAP.stream)) {
    const li = document.createElement('li');
    li.dataset.topic = e.topic;
    const rt = document.createElement('span');
    rt.className = 'rt';
    rt.textContent = e.topic + (e.retained ? '  ⟲ retained' : '');
    const rp = document.createElement('span');
    rp.className = 'rp';
    rp.textContent = e.text.length > 150 ? e.text.slice(0, 150) + '…' : e.text;
    li.appendChild(rt);
    li.appendChild(rp);
    li.addEventListener('click', () => {
      const select = $('#rawTopic');
      if (select) {
        if (!Array.from(select.options).some((o) => o.value === e.topic)) renderRawTopics();
        select.value = e.topic;
      }
      S.selectedRaw = e.topic;
      renderRawView();
    });
    list.appendChild(li);
  }
}

function copyRaw() {
  const view = $('#rawView');
  if (!view) return;
  const text = view.textContent || '';
  const done = () => toast('JSON copiado.', 'ok');
  if (navigator.clipboard && navigator.clipboard.writeText) {
    navigator.clipboard.writeText(text).then(done).catch(() => toast('No se pudo copiar.', 'err'));
  } else {
    const ta = document.createElement('textarea');
    ta.value = text;
    document.body.appendChild(ta);
    ta.select();
    try { document.execCommand('copy'); done(); } catch { toast('No se pudo copiar.', 'err'); }
    ta.remove();
  }
}

/* ----------------------------- estadísticas / diagnóstico ----------------------------- */

function renderStats() {
  setText('statIn', String(S.stats.in));
  setText('statOut', String(S.stats.out));
  setText('statRules', String(S.rules.length));
  setText('statActive', String(S.active.length));

  const meta = $('#connMeta');
  if (meta) {
    const rate = S.msgTimes.length;
    meta.textContent = (S.connected ? 'WS ' + S.settings.wsUrl : 'Sin conexión') +
      ' · prefijo ' + S.prefix +
      ' · ' + rate + ' msg/min' +
      ' · reconexiones ' + S.stats.reconnects +
      (S.stats.err ? ' · errores ' + S.stats.err : '');
  }
}

function renderDiagnostics() {
  const list = $('#diagList');
  if (!list) return;
  const now = Date.now();

  const items = [
    {
      label: 'WebSocket conectado',
      ok: S.connected,
      pending: !S.connected && !!S.client,
      detail: S.connected ? S.settings.wsUrl : (S.client ? 'reintentando' : 'sin conexión')
    },
    {
      label: 'Suscripción al prefijo',
      ok: S.connected && S.subscribedPrefix === S.prefix,
      pending: S.connected && S.subscribedPrefix !== S.prefix,
      detail: S.prefix + '/#'
    },
    {
      label: 'status online',
      ok: S.statusText === 'online' && (now - S.statusAt) < 120000,
      warn: S.statusText === 'offline',
      pending: S.statusText == null,
      detail: S.statusText == null ? 'sin status' : (S.statusText + ' · ' + rel(S.statusAt))
    },
    {
      label: 'Telemetría reciente (< 45 s)',
      ok: !!S.telemetryAt && (now - S.telemetryAt) < 45000,
      pending: !S.telemetryAt,
      detail: S.telemetryAt ? rel(S.telemetryAt) : 'sin telemetría'
    },
    {
      label: 'Ping → ack',
      ok: S.pingOk === true,
      pending: S.pingOk === null,
      detail: S.pingRtt != null ? S.pingRtt + ' ms' : (S.pingOk === false ? 'sin ack' : 'pendiente')
    },
    {
      label: 'Autenticación de comandos',
      ok: S.authOk,
      pending: !S.authOk,
      detail: S.authOk ? 'token aceptado' : 'envía un comando con token'
    },
    {
      label: 'Snapshot de reglas',
      ok: S.listOk && Array.isArray(S.rules),
      pending: !S.listOk,
      detail: S.listOk ? S.rules.length + ' reglas' : 'envía alarms.list'
    },
    {
      label: 'Mensajes retenidos recibidos',
      ok: S.retainedSeen,
      pending: !S.retainedSeen,
      detail: S.retainedSeen ? 'sí' : 'aún no'
    },
    {
      label: 'Acks recibidos',
      ok: S.acks.length > 0,
      pending: S.acks.length === 0,
      detail: S.acks.length + ' acks'
    }
  ];

  list.innerHTML = items.map((it) => {
    let cls = 'check-pending';
    let icon = '…';
    if (it.ok) { cls = 'check-ok'; icon = '✓'; }
    else if (it.warn) { cls = 'check-warn'; icon = '!'; }
    else if (!it.pending) { cls = 'check-fail'; icon = '✕'; }
    return '<li class="' + cls + '">' +
      '<span class="check-icon">' + icon + '</span>' +
      '<span class="check-text">' + esc(it.label) + '</span>' +
      '<span class="check-detail">' + esc(it.detail || '') + '</span>' +
      '</li>';
  }).join('');
}

/* ----------------------------- comandos ----------------------------- */

function sendCommand(cmd, payload, id, opts = {}) {
  if (!S.connected || !S.client) {
    if (!opts.quiet) toast('Conecta primero.', 'warn');
    return null;
  }
  cmd = String(cmd || '').trim();
  if (!cmd) {
    if (!opts.quiet) toast('Falta cmd.', 'warn');
    return null;
  }

  const finalId = String(id || '').trim() || genId();
  const obj = { id: finalId, cmd };

  if (cmd !== 'ping') {
    const token = $('#token').value.trim();
    if (token) obj.token = token;
    else toast('Este comando requiere token.', 'warn');
  }
  if (payload !== undefined && payload !== null) obj.payload = payload;

  try {
    S.client.publish(S.prefix + '/cmd', JSON.stringify(obj), { qos: 1, retain: false });
  } catch (err) {
    toast('No se pudo publicar: ' + err.message, 'err');
    return null;
  }

  S.stats.out++;
  S.pending.set(finalId, Date.now());
  renderStats();
  if (!opts.quiet) toast('Enviado ' + cmd + ' (' + finalId + ')', 'ok');
  return finalId;
}

function doPing(quiet) {
  if (!S.connected) {
    if (!quiet) toast('Conecta primero.', 'warn');
    return;
  }
  const id = genId();
  S.lastPingId = id;
  S.pingOk = null;
  S.pingRtt = null;
  sendCommand('ping', undefined, id, { quiet: true });
  if (!quiet) toast('Ping enviado.', 'info');
  renderDiagnostics();
}

function runSelfTest() {
  if (!S.connected) {
    toast('Conecta primero.', 'warn');
    return;
  }
  const state = $('#selfTestState');
  if (state) state.textContent = 'Ejecutando…';

  const pingId = genId();
  S.lastPingId = pingId;
  S.pingOk = null;
  S.pingRtt = null;
  sendCommand('ping', undefined, pingId, { quiet: true });

  setTimeout(() => sendCommand('alarms.list', undefined, undefined, { quiet: true }), 900);
  setTimeout(() => {
    if (state) state.textContent = 'Completado';
    renderDiagnostics();
  }, 4000);

  toast('Prueba iniciada: ping + alarms.list.', 'info');
}

function sendFreeCommand() {
  const cmd = $('#freeCmd').value.trim();
  const id = $('#freeId').value.trim();
  const raw = $('#freePayload').value.trim();
  let payload;
  if (raw) {
    try { payload = JSON.parse(raw); }
    catch (err) { toast('payload no es JSON válido: ' + err.message, 'err'); return; }
  }
  const sent = sendCommand(cmd, payload, id);
  if (sent) {
    $('#freeId').value = '';
    $('#freePayload').value = '';
  }
}

function sendSimulation() {
  const sensor = Number($('#simSensor').value);
  const value = Number($('#simValue').value);
  const duration = Number($('#simDuration').value);
  const restore = $('#simRestore').value;
  const valid = $('#simValid').checked;

  if (!Number.isInteger(sensor) || sensor < 0) { toast('sensor inválido.', 'warn'); return; }
  if (!Number.isFinite(value)) { toast('value inválido.', 'warn'); return; }

  const payload = { sensor, value, valid };
  if (Number.isFinite(duration) && duration > 0) payload.duration_ms = duration;
  if (restore) payload.restore = restore;

  sendCommand('sensor.simulate', payload);
}

function quickCommand(cmd) {
  if (!S.connected) { toast('Conecta primero.', 'warn'); return; }

  if (cmd === 'ping') { doPing(false); return; }
  if (cmd === 'alarms.list') { sendCommand('alarms.list'); return; }
  if (cmd === 'alarms.get') {
    const id = prompt('ID de la regla (ej. al-000002):');
    if (id) sendCommand('alarms.get', { id: id.trim() });
    return;
  }
  if (cmd === 'alarms.reset') {
    const s = prompt('Sensor a restablecer (0, 1, 2…):', '0');
    if (s !== null && s !== '') {
      const n = Number(s);
      if (Number.isInteger(n) && n >= 0) sendCommand('alarms.reset', { sensor: n });
      else toast('sensor inválido.', 'warn');
    }
    return;
  }
  if (cmd === 'sensor.simulate') {
    const s = prompt('Sensor:', '0');
    if (s === null) return;
    const v = prompt('Valor:', '1');
    if (v === null) return;
    const n = Number(s), value = Number(v);
    if (!Number.isInteger(n) || n < 0 || !Number.isFinite(value)) { toast('valores inválidos.', 'warn'); return; }
    sendCommand('sensor.simulate', { sensor: n, value, valid: true, duration_ms: 5000, restore: 'previous' });
  }
}

/* ----------------------------- diálogo de regla ----------------------------- */

function openRuleDialog(rule) {
  S.ruleEditingId = rule ? rule.id : null;
  setText('ruleDialogTitle', rule ? 'Editar regla ' + rule.id : 'Nueva regla');

  const set = (id, value) => { const el = document.getElementById(id); if (el) el.value = value; };
  set('ruleSensor', rule ? rule.sensor : 0);
  set('ruleName', rule ? (rule.name || '') : '');
  set('ruleCondition', rule ? rule.condition : 'out_of_range');
  set('ruleSeverity', rule ? rule.severity : 'warn');
  set('ruleLow', rule ? rule.low : 0);
  set('ruleHigh', rule ? rule.high : 100);
  set('ruleClearLow', rule ? rule.clear_low : 0);
  set('ruleClearHigh', rule ? rule.clear_high : 100);
  set('ruleDelayOn', rule ? rule.delay_on_ms : 0);
  set('ruleDelayOff', rule ? rule.delay_off_ms : 0);
  const enabled = document.getElementById('ruleEnabled');
  if (enabled) enabled.checked = rule ? !!rule.enabled : true;

  const dlg = $('#ruleDialog');
  if (dlg && dlg.showModal) dlg.showModal();
}

function saveRuleFromDialog(event) {
  event.preventDefault();
  const id = S.ruleEditingId;

  const sensor = Number($('#ruleSensor').value);
  const condition = $('#ruleCondition').value;
  const low = Number($('#ruleLow').value);
  const high = Number($('#ruleHigh').value);
  const clearLow = Number($('#ruleClearLow').value);
  const clearHigh = Number($('#ruleClearHigh').value);

  if (!Number.isInteger(sensor) || sensor < 0) { toast('sensor inválido.', 'warn'); return; }
  if (![low, high, clearLow, clearHigh].every(Number.isFinite)) { toast('valores numéricos inválidos.', 'warn'); return; }
  if (condition !== 'rapid_change' && high <= low) { toast('high debe ser mayor que low.', 'warn'); return; }

  const payload = {
    sensor,
    name: $('#ruleName').value.trim(),
    condition,
    severity: $('#ruleSeverity').value,
    enabled: $('#ruleEnabled').checked,
    low,
    high,
    clear_low: clearLow,
    clear_high: clearHigh,
    delay_on_ms: Math.max(0, Number($('#ruleDelayOn').value) || 0),
    delay_off_ms: Math.max(0, Number($('#ruleDelayOff').value) || 0)
  };

  if (id) {
    payload.id = id;
    sendCommand('alarms.update', payload);
  } else {
    sendCommand('alarms.add', payload);
  }

  const dlg = $('#ruleDialog');
  if (dlg) dlg.close();
}

/* ----------------------------- eventos UI ----------------------------- */

function bindEvents() {
  $('#connectBtn').addEventListener('click', connect);
  $('#disconnectBtn').addEventListener('click', disconnect);
  $('#pingBtn').addEventListener('click', () => doPing(false));
  $('#selfTestBtn').addEventListener('click', runSelfTest);

  $('#detectBtn').addEventListener('click', () => {
    if (!S.connected) { toast('Conecta primero.', 'warn'); return; }
    S.client.subscribe('tft480x320/+/status', { qos: 1 });
    toast('Escuchando tft480x320/+/status…', 'info');
  });

  $('#useDetectedBtn').addEventListener('click', () => {
    if (S.discoveredPrefix) {
      applyPrefix(S.discoveredPrefix);
      const wrap = $('#detectWrap');
      if (wrap) wrap.hidden = true;
    }
  });

  $$('.preset-row [data-preset]').forEach((btn) => {
    btn.addEventListener('click', () => {
      $('#wsUrl').value = btn.dataset.preset;
      saveSettings();
    });
  });

  ['wsUrl', 'prefix', 'token', 'clientId', 'username', 'password'].forEach((id) => {
    const el = document.getElementById(id);
    if (!el) return;
    el.addEventListener('change', () => {
      saveSettings();
      if (id === 'prefix') applyPrefix(el.value);
    });
  });

  $('#prefix').addEventListener('blur', () => {
    const p = normalizePrefix($('#prefix').value);
    if (p && p !== S.prefix) applyPrefix(p);
  });

  $('#themeBtn').addEventListener('click', () => {
    const next = document.documentElement.dataset.theme === 'dark' ? 'light' : 'dark';
    applyTheme(next);
  });

  $$('[data-quick]').forEach((btn) => {
    btn.addEventListener('click', () => quickCommand(btn.dataset.quick));
  });

  $('#sendFreeBtn').addEventListener('click', sendFreeCommand);
  $('#simSendBtn').addEventListener('click', sendSimulation);

  $('#newRuleBtn').addEventListener('click', () => openRuleDialog(null));
  $('#refreshRulesBtn').addEventListener('click', () => sendCommand('alarms.list'));
  $('#resetSensorBtn').addEventListener('click', () => {
    const s = prompt('Sensor a restablecer (0, 1, 2…):', '0');
    if (s === null || s === '') return;
    const n = Number(s);
    if (Number.isInteger(n) && n >= 0) sendCommand('alarms.reset', { sensor: n });
    else toast('sensor inválido.', 'warn');
  });

  $('#rulesBody').addEventListener('click', (ev) => {
    const btn = ev.target.closest('[data-act]');
    if (!btn) return;
    const act = btn.dataset.act;
    const id = btn.dataset.id;
    const rule = S.rules.find((r) => r.id === id);

    if (act === 'edit') {
      if (rule) openRuleDialog(rule);
    } else if (act === 'remove') {
      if (confirm('¿Eliminar la regla ' + id + '?')) sendCommand('alarms.remove', { id });
    } else if (act === 'reset') {
      const sensor = Number(btn.dataset.sensor);
      sendCommand('alarms.reset', { sensor: Number.isInteger(sensor) ? sensor : 0 });
    }
  });

  $('#rulesBody').addEventListener('change', (ev) => {
    const input = ev.target.closest('[data-act="toggle"]');
    if (!input) return;
    const id = input.dataset.id;
    sendCommand(input.checked ? 'alarms.enable' : 'alarms.disable', { id });
  });

  $('#rawTopic').addEventListener('change', () => {
    S.selectedRaw = $('#rawTopic').value;
    renderRawView();
  });
  $('#rawPretty').addEventListener('change', renderRawView);
  $('#rawCopyBtn').addEventListener('click', copyRaw);
  $('#rawClearBtn').addEventListener('click', () => {
    S.rawLog = [];
    S.knownTopics.clear();
    renderRawStream();
    renderRawTopics();
  });

  $('#ruleCancelBtn').addEventListener('click', () => {
    const dlg = $('#ruleDialog');
    if (dlg) dlg.close();
  });
  $('#ruleForm').addEventListener('submit', saveRuleFromDialog);

  window.addEventListener('beforeunload', () => {
    if (S.client) { try { S.client.end(true); } catch { /* ignore */ } }
  });

  $('#wsUrl').addEventListener('input', updateMixedWarn);
}

/* ----------------------------- arranque ----------------------------- */

function init() {
  initTheme();
  loadSettings();
  bindEvents();
  updateMixedWarn();
  updateTopicLabels();

  setConnState('disconnected', 'Desconectado');
  renderStatus();
  renderTelemetry();
  renderActive();
  renderRules();
  renderSysEvents();
  renderAlarmEvents();
  renderAcks();
  renderRawTopics();
  renderRawStream();
  renderStats();
  renderDiagnostics();

  setInterval(() => {
    renderStatus();
    setText('telemetryAge', S.telemetryAt ? rel(S.telemetryAt) : 'sin datos');
    renderDiagnostics();
    renderStats();
  }, 1000);

  // Auto-conexión opcional para pruebas/servidor: index.html?connect=1
  try {
    if (new URLSearchParams(location.search).has('connect')) {
      setTimeout(connect, 400);
    }
  } catch { /* ignore */ }
}

document.addEventListener('DOMContentLoaded', init);
