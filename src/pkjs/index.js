/* global Pebble */
'use strict';

// Mario Time for PBT2 — reads weather and phone battery from the Pebble
// platform's built-in plugins (no API key, no direct network access).

var STORAGE_KEY = 'mario-time-pbt2-config';

var defaults = {
  show_weather: 1,
  show_battery: 1,
  show_no_phone: 1,
  show_phone_battery: 0,
  vibe: 0,
  vibe_hour: 0,
  background: 0,
  character: 0,
  random_character: 0,
  temperature_units: 1 // 1 = Celsius, 0 = Fahrenheit
};

var options = {};
try {
  var stored = localStorage.getItem(STORAGE_KEY);
  options = stored ? JSON.parse(stored) : {};
} catch (e) {
  options = {};
}
Object.keys(defaults).forEach(function (k) {
  options[k] = options[k] === undefined ? defaults[k] : Number(options[k]) || 0;
});

var subscriptions = [];
var preferredTempUnit = '°C';

function log(msg) {
  console.log('[MarioTime] ' + msg);
}

function send(payload) {
  try {
    Pebble.sendAppMessage(payload);
  } catch (e) {
    log('sendAppMessage failed: ' + e);
  }
}

function sendOptions() {
  send(options);
}

// condition_code -> original Mario Time icon IDs; the watch picks night variants.
function conditionToIcon(code) {
  switch (code) {
    case 'sun': return 1;
    case 'partly_cloudy': return 2;
    case 'cloudy': return 3;
    case 'light_rain': return 9;
    case 'heavy_rain': return 10;
    case 'light_snow':
    case 'heavy_snow': return 13;
    case 'rain_and_snow': return 9;
    default: return -1;
  }
}

function subscribe() {
  subscriptions.forEach(function (s) { s.unsubscribe(); });
  subscriptions = [];

  if (options.show_weather) {
    subscriptions.push(Pebble.subscribeToSource({
      category: 'weather',
      item: 'location',
      properties: ['temperature', 'condition_code'],
      onData: function (envelope) {
        var loc = envelope.instances && envelope.instances[0];
        if (!loc) return;
        var p = loc.properties || {};
        var payload = {};
        var temp = p.temperature && p.temperature.numericValue;
        if (temp && temp.value !== undefined) {
          var value = Math.round(temp.value);
          // numericValue is in the unit the plugin serves; convert if needed.
          var isF = temp.unit === '°F' || temp.unit === 'F';
          var wantF = options.temperature_units === 0;
          if (isF !== wantF) {
            value = wantF ? Math.round(value * 1.8 + 32) : Math.round((value - 32) / 1.8);
          }
          payload.weather_temperature = value;
        } else if (p.temperature && p.temperature.shortText) {
          var m = p.temperature.shortText.text.match(/-?\d+/);
          if (m) payload.weather_temperature = parseInt(m[0], 10);
        }
        var code = p.condition_code &&
          ((p.condition_code.shortText && p.condition_code.shortText.text) ||
           (p.condition_code.longText && p.condition_code.longText.text));
        payload.weather_icon_id = conditionToIcon(code);
        send(payload);
        log('weather: ' + payload.weather_temperature + ' icon ' + payload.weather_icon_id +
            ' (' + code + ')');
      },
      onError: function (err) { log('weather/location: ' + err.code); },
    }));

    subscriptions.push(Pebble.subscribeToSource({
      category: 'preferences',
      item: 'units',
      onData: function (envelope) {
        var units = envelope.instances && envelope.instances[0] && envelope.instances[0].properties;
        if (!units) return;
        var tempUnit = units.temperature && units.temperature.shortText &&
          units.temperature.shortText.text;
        if (!tempUnit || tempUnit === preferredTempUnit) return;
        preferredTempUnit = tempUnit;
        options.temperature_units = tempUnit === '°F' ? 0 : 1;
        sendOptions();
      },
      onError: function (err) { log('preferences/units: ' + err.code); },
    }));
  }

  if (options.show_phone_battery) {
    subscriptions.push(Pebble.subscribeToSource({
      category: 'phone',
      item: 'phone_state',
      properties: ['battery_level'],
      onData: function (envelope) {
        var state = envelope.instances && envelope.instances[0];
        if (!state) return;
        var level = state.properties && state.properties.battery_level &&
          state.properties.battery_level.numericValue;
        if (level && level.value !== undefined) {
          send({ battery_answer: Math.round(level.value) });
        }
      },
      onError: function (err) { log('phone/phone_state: ' + err.code); },
    }));
  }
}

// ---------------------------------------------------------------- settings page

Pebble.addEventListener('showConfiguration', function () {
  Pebble.openURL('config.html');
});

Pebble.addEventListener('configmessage', function (e) {
  var message = e.data || {};
  if (message.type === 'getOptions') {
    e.respond(options);
    return;
  }
  if (message.type !== 'setOptions') {
    e.respond({ error: 'unknown message type' });
    return;
  }
  Object.keys(defaults).forEach(function (k) {
    if (message[k] !== undefined) options[k] = Number(message[k]) || 0;
  });
  localStorage.setItem(STORAGE_KEY, JSON.stringify(options));
  sendOptions();
  subscribe();
  e.respond({ ok: true });
});

// ---------------------------------------------------------------- lifecycle

Pebble.addEventListener('ready', function () {
  log('ready');
  sendOptions();
  subscribe();
});

Pebble.addEventListener('appmessage', function (e) {
  var payload = e.payload || {};
  if (payload.hello) {
    sendOptions();
    subscribe();
  }
});
