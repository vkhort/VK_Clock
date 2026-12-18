// ============================================================================
// VK_Clock DialEditor — Часть 1/3: Состояние, DOM и подключение (USB / WiFi)
// ============================================================================

// Размеры физического дисплея (240x280 портрет или 280x240 альбом)
let isRoundDisplay = false;
let displayWidth = 240;
let displayHeight = 280;
const PREVIEW_SCALE = 1.5; // Масштаб отображения на ПК
const STATUS_BAR_H = 18;

const state = {
  connected: false,
  connType: 'WiFi',
  serialPort: null,
  serialReader: null,
  serialBuffer: '',
  pendingSerialResolve: null,

  liveClock: true,
  manualTime: { hour: 10, min: 10, sec: 30, day: 14, month: 12, year: 2026 },

  selectedIndex: 0,
  draggingIndex: -1,

  // Дефолтный конфиг Rolex (совпадает с data/rolex/config)
  items: [
    { type: 'hand', source: 'Hour',   handType: 'hour',   x: 120, y: 140, pivotY: 0.78, scale: 1.0 },
    { type: 'hand', source: 'Minute', handType: 'minute', x: 120, y: 140, pivotY: 0.85, scale: 1.0 },
    { type: 'hand', source: 'Second', handType: 'second', x: 120, y: 140, pivotY: 0.76, scale: 1.0 },
    { type: 'hand', source: 'Month',  handType: 'small',  x: 58,  y: 134, pivotY: 0.82, scale: 1.0 },
    { type: 'hand', source: 'Date',   handType: 'small',  x: 182, y: 134, pivotY: 0.82, scale: 1.0 },
    { type: 'hand', source: 'Second', handType: 'small',  x: 120, y: 198, pivotY: 0.82, scale: 1.0 }
  ],

  sprites: {
    dial: null,
    hour: null,
    minute: null,
    second: null,
    small: null,
    seg_hour: null,
    seg_minute: null,
    seg_second: null,
    seg_small: null
  }
};

const el = {
  connType: document.getElementById('connType'),
  ipAddress: document.getElementById('ipAddress'),
  btnConnect: document.getElementById('btnConnect'),
  connStatus: document.getElementById('connStatus'),

  faceSelect: document.getElementById('faceSelect'),
  faceName: document.getElementById('faceName'),
  btnPreviewEsp: document.getElementById('btnPreviewEsp'),
  btnSaveEsp: document.getElementById('btnSaveEsp'),
  btnReadEsp: document.getElementById('btnReadEsp'),
  roundScale: document.getElementById('roundScale'),

  dialCenterX: document.getElementById('dialCenterX'),
  dialCenterY: document.getElementById('dialCenterY'),

  canvas: document.getElementById('watchCanvas'),
  cursorCoords: document.getElementById('cursorCoords'),
  chkStatusBar: document.getElementById('chkStatusBar'),

  btnToggleClock: document.getElementById('btnToggleClock'),
  btnNowTime: document.getElementById('btnNowTime'),
  rngHour: document.getElementById('rngHour'),
  rngMin: document.getElementById('rngMin'),
  rngSec: document.getElementById('rngSec'),
  rngDay: document.getElementById('rngDay'),
  rngMonth: document.getElementById('rngMonth'),

  screenProfile: document.getElementById('screenProfile'),

  dirPicker: document.getElementById('dirPicker'),
  btnDownloadCfg: document.getElementById('btnDownloadCfg'),
  itemsBody: document.getElementById('itemsBody'),
  btnAddItem: document.getElementById('btnAddItem'),
  rawConfig: document.getElementById('rawConfig'),
  logBox: document.getElementById('logBox')
};
// При загрузке страницы восстанавливаем последний IP из памяти браузера:
const savedIp = localStorage.getItem('vk_clock_ip');
if (savedIp) el.ipAddress.value = savedIp;

el.ipAddress.addEventListener('change', () => {
  localStorage.setItem('vk_clock_ip', el.ipAddress.value.trim());
});

const ctx = el.canvas.getContext('2d');

// ============================================================================
// Двуязычный интерфейс (RU / EN)
// ============================================================================
let currentLang = 'RU';

const I18N = {
  RU: {
    subtitle: 'Конструктор циферблатов (Waveshare ESP32-S3 240×280)',
    lblConn: 'Подключение',
    lblIp: 'IP-адрес ESP32',
    statusOff: 'Отключено',
    statusOn: 'Подключено',
    previewTitle: 'Предпросмотр экрана',
    chkStatus: 'Зона статуса (18 px)',
    btnPause: '⏸ Пауза / Ручное',
    btnResume: '▶ Запустить ход часов',
    btnNow: '🕒 Текущее время',
    slHour: 'Час',
    slMin: 'Мин',
    slSec: 'Сек',
    slDay: 'День',
    slMonth: 'Месяц',
    gfxTitle: 'Графика циферблата (PNG, прозрачность 0xF81F)',
    btnOpenDir: '📂 Открыть папку...',
    btnDownloadCfg: '💾 Скачать config',
    lblFace: 'Циферблат на ESP32',
    lblFolder: 'Имя папки (до 8 строчных)',
    btnPreview: '👁 Применить (без сохр.)',
    btnSave: '💾 Сохранить в config',
    btnRead: '🔄 Считать из config',
    tblTitle: 'Элементы циферблата (макс. 10)',
    btnAdd: '+ Добавить элемент',
    thType: 'Тип',
    thSource: 'Источник',
    thSub: 'Стрелка / Режим',
    thExtra: 'Доп. (rect)',
    lblRawCfg: 'Предпросмотр файла config:',
    logReady: 'Готов к работе. Выберите USB или WiFi и нажмите Connect (или откройте локальную папку).',
    lblCenterX: 'Центр X',
    lblCenterY: 'Центр Y'
  },
  EN: {
    subtitle: 'Watchface Designer (Waveshare ESP32-S3 240×280)',
    lblConn: 'Connection',
    lblIp: 'ESP32 IP Address',
    statusOff: 'Disconnected',
    statusOn: 'Connected',
    previewTitle: 'Screen Preview',
    chkStatus: 'Status bar (18 px)',
    btnPause: '⏸ Pause / Manual',
    btnResume: '▶ Resume Clock',
    btnNow: '🕒 Current Time',
    slHour: 'Hour',
    slMin: 'Min',
    slSec: 'Sec',
    slDay: 'Day',
    slMonth: 'Month',
    gfxTitle: 'Watchface Graphics (PNG, 0xF81F transparent)',
    btnOpenDir: '📂 Open folder...',
    btnDownloadCfg: '💾 Download config',
    lblFace: 'Watchface on ESP32',
    lblFolder: 'Folder name (max 8 lowercase)',
    btnPreview: '👁 Preview (no save)',
    btnSave: '💾 Save to config',
    btnRead: '🔄 Read from config',
    tblTitle: 'Dial Elements (max 10)',
    btnAdd: '+ Add element',
    thType: 'Type',
    thSource: 'Source',
    thSub: 'Hand / Mode',
    thExtra: 'Extra (rect)',
    lblRawCfg: 'Config file preview:',
    logReady: 'Ready. Select USB or WiFi and click Connect (or open a local watchface folder).',
    lblCenterX: 'Center X',
    lblCenterY: 'Center Y'
  }
};

function t(key) {
  return (I18N[currentLang] && I18N[currentLang][key]) || key;
}

function applyLanguage(lang) {
  currentLang = lang;
  document.documentElement.lang = lang.toLowerCase();

  document.querySelectorAll('[data-i18n]').forEach(node => {
    const k = node.dataset.i18n;
    if (I18N[lang][k]) node.textContent = I18N[lang][k];
  });

  // Обновляем динамические кнопки и заголовки таблицы
  el.btnToggleClock.textContent = state.liveClock ? t('btnPause') : t('btnResume');
  el.btnNowTime.textContent = t('btnNow');
  el.btnDownloadCfg.textContent = t('btnDownloadCfg');
  el.btnPreviewEsp.textContent = t('btnPreview');
  el.btnSaveEsp.textContent = t('btnSave');
  el.btnReadEsp.textContent = t('btnRead');
  el.btnAddItem.textContent = t('btnAdd');

  const ths = document.querySelectorAll('#itemsTable thead th');
  if (ths.length >= 9) {
    ths[1].textContent = t('thType');
    ths[2].textContent = t('thSource');
    ths[3].textContent = t('thSub');
    ths[8].textContent = t('thExtra');
  }

  // Подписи ползунков
  const slLabels = document.querySelectorAll('#manualTimePanel label');
  const slKeys = ['slHour', 'slMin', 'slSec', 'slDay', 'slMonth'];
  slLabels.forEach((lbl, i) => {
    if (lbl.firstChild && slKeys[i]) {
      lbl.firstChild.textContent = `${t(slKeys[i])}: `;
    }
  });

  updateConnectionUI();
  log(t('logReady'));
}

const langSelect = document.getElementById('langSelect');
if (langSelect) {
  langSelect.addEventListener('change', (e) => {
    applyLanguage(e.target.value);
  });
}

function log(msg) {
  el.logBox.textContent = msg;
}

// --- Переключение типа связи и единая кнопка Connect / Disconnect ---
el.connType.addEventListener('change', () => {
  state.connType = el.connType.value;
  el.ipAddress.disabled = (state.connType !== 'WiFi') || state.connected;
});

el.btnConnect.addEventListener('click', async () => {
  if (!state.connected) {
    await connectDevice();
  } else {
    await disconnectDevice();
  }
});

async function connectDevice() {
  try {
    if (state.connType === 'USB') {
      if (!('serial' in navigator)) {
        log('Ошибка: браузер не поддерживает Web Serial API (используйте Chrome или Edge).');
        return;
      }
      state.serialPort = await navigator.serial.requestPort();
      await state.serialPort.open({ baudRate: 115200 });
  await state.serialPort.setSignals({ dataTerminalReady: true, requestToSend: true });
      startSerialReadLoop();
      log('USB-порт открыт. Запрашиваем список циферблатов...');
    } else {
      const ip = el.ipAddress.value.trim();
      if (!ip) {
        log('Укажите IP-адрес ESP32.');
        return;
      }
      log(`Подключение по WiFi к http://${ip} ...`);
    }

    const faces = await sendCommand('LIST');
    updateFaceList(faces);

    state.connected = true;
    updateConnectionUI();

    if (el.faceSelect.options.length > 0 && el.faceSelect.value !== '__NEW__') {
      await loadFaceFromDevice(el.faceSelect.value);
    }
  } catch (err) {
    log(`Ошибка подключения: ${err.message}`);
    await disconnectDevice();
  }
}

async function disconnectDevice() {
  try {
    if (state.serialReader) {
      await state.serialReader.cancel();
      state.serialReader = null;
    }
    if (state.serialPort) {
      await state.serialPort.close();
      state.serialPort = null;
    }
  } catch (_) {}

  state.connected = false;
  updateConnectionUI();
  log('Соединение закрыто.');
}

function updateConnectionUI() {
  if (state.connected) {
    el.btnConnect.textContent = 'Disconnect';
    el.btnConnect.classList.remove('btn-primary');
    el.btnConnect.classList.add('btn-danger');
    el.connStatus.textContent = `${t('statusOn')} (${state.connType})`;
    el.connStatus.className = 'status-badge status-online';
    el.connType.disabled = true;
    el.ipAddress.disabled = true;
  } else {
    el.btnConnect.textContent = 'Connect';
    el.btnConnect.classList.remove('btn-danger');
    el.btnConnect.classList.add('btn-primary');
    el.connStatus.textContent = state.connected
      ? `${t('statusOn')} (${state.connType})`
      : t('statusOff');
    el.connStatus.className = 'status-badge status-offline';
    el.connType.disabled = false;
    el.ipAddress.disabled = (state.connType !== 'WiFi');
  }

  el.faceSelect.disabled = !state.connected;
  el.btnPreviewEsp.disabled = !state.connected;
  el.btnSaveEsp.disabled = !state.connected;
  el.btnReadEsp.disabled = !state.connected;
}

// ============================================================================
// VK_Clock DialEditor — Часть 2/3: Протокол обмена с ESP32 и парсер config
// ============================================================================

function startSerialReadLoop() {
  const decoder = new TextDecoderStream();
  state.serialPort.readable.pipeTo(decoder.writable);
  state.serialReader = decoder.readable.getReader();

  (async () => {
    try {
      while (true) {
        const { value, done } = await state.serialReader.read();
        if (done) break;
        if (value) {
          state.serialBuffer += value;
          const endIdx = state.serialBuffer.indexOf('\n<<END>>');
          if (endIdx !== -1 && state.pendingSerialResolve) {
            const startIdx = state.serialBuffer.lastIndexOf('<<RESP>>', endIdx);
            const payload = startIdx !== -1
              ? state.serialBuffer.slice(startIdx + 8, endIdx).trim()
              : state.serialBuffer.slice(0, endIdx).trim();
            state.serialBuffer = state.serialBuffer.slice(endIdx + 8);
            const resolve = state.pendingSerialResolve;
            state.pendingSerialResolve = null;
            resolve(payload);
          }
        }
      }
    } catch (_) {}
  })();
}

async function sendCommand(cmd, face = '', body = '') {
  if (state.connType === 'USB') {
    if (!state.serialPort || !state.serialPort.writable) {
      throw new Error('USB порт недоступен');
    }
    const writer = state.serialPort.writable.getWriter();
    const packet = `<<CMD:${cmd}:${face}>>\n${body}\n<<END>>\n`;
    await writer.write(new TextEncoder().encode(packet));
    writer.releaseLock();

    return new Promise((resolve, reject) => {
      const timer = setTimeout(() => {
        state.pendingSerialResolve = null;
        reject(new Error('Таймаут ответа от ESP32 по USB'));
      }, 3000);

      state.pendingSerialResolve = (resp) => {
        clearTimeout(timer);
        resolve(resp);
      };
    });
  } else {
    const ip = el.ipAddress.value.trim();
    const url = `http://${ip}/api/dial?cmd=${encodeURIComponent(cmd)}&face=${encodeURIComponent(face)}`;
    const res = await fetch(url, {
      method: body ? 'POST' : 'GET',
      body: body || undefined
    });
    if (!res.ok) throw new Error(`HTTP ${res.status}`);
    return await res.text();
  }
}

function updateFaceList(rawList) {
  const names = rawList
    .split(/\r?\n/)
    .map(s => s.trim())
    .filter(s => s && !s.startsWith('<<'));

  el.faceSelect.innerHTML = '';
  if (names.length === 0) names.push('rolex');

  names.forEach(name => {
    const opt = document.createElement('option');
    opt.value = name;
    opt.textContent = name;
    el.faceSelect.appendChild(opt);
  });

  const optNew = document.createElement('option');
  optNew.value = '__NEW__';
  optNew.textContent = 'New...';
  el.faceSelect.appendChild(optNew);

  el.faceSelect.selectedIndex = 0;
  syncFaceNameField();
}

function syncFaceNameField() {
  const val = el.faceSelect.value;
  if (val === '__NEW__') {
    el.faceName.value = '';
    el.faceName.disabled = false;
    el.faceName.focus();
  } else {
    el.faceName.value = val.toLowerCase().replace(/[^a-z0-9]/g, '').slice(0, 8);
    el.faceName.disabled = true;
  }
}

el.faceSelect.addEventListener('change', async () => {
  syncFaceNameField();
  if (state.connected && el.faceSelect.value !== '__NEW__') {
    await loadFaceFromDevice(el.faceSelect.value);
  }
});

// Только строчные латинские буквы и цифры, без спецсимволов, макс 8 символов
el.faceName.addEventListener('input', () => {
  el.faceName.value = el.faceName.value
    .toLowerCase()
    .replace(/[^a-z0-9]/g, '')
    .slice(0, 8);
  updateConfigPreview();
});
el.dialCenterX.addEventListener('input', updateConfigPreview);
el.dialCenterY.addEventListener('input', updateConfigPreview);
if (el.roundScale) {
  el.roundScale.addEventListener('input', updateConfigPreview);
}

function getTargetFaceFolder() {
  const raw = el.faceName.value.trim().toLowerCase().replace(/[^a-z0-9]/g, '');
  return raw || 'rolex';
}

// 1) Отправить на ESP32 без сохранения в config
el.btnPreviewEsp.addEventListener('click', async () => {
  try {
    const face = getTargetFaceFolder();
    const cfgText = generateConfigText();
    await sendCommand('PREVIEW_CFG', face, cfgText);
    log(`Параметры отправлены на экран ESP32 (${face}) БЕЗ сохранения в config.`);
  } catch (e) {
    log(`Ошибка отправки Preview: ${e.message}`);
  }
});

// 2) Сохранить в config во Flash ESP32
el.btnSaveEsp.addEventListener('click', async () => {
  try {
    const face = getTargetFaceFolder();
    const cfgText = generateConfigText();
    await sendCommand('SAVE_CFG', face, cfgText);
    log(`Конфигурация сохранена в /${face}/config на ESP32!`);
  } catch (e) {
    log(`Ошибка сохранения: ${e.message}`);
  }
});

// 3) Считать текущие значения из config ESP32
el.btnReadEsp.addEventListener('click', async () => {
  await loadFaceFromDevice(getTargetFaceFolder());
});

async function loadFaceFromDevice(face) {
  try {
    const cfgText = await sendCommand('GET_CFG', face);
    parseConfigText(cfgText);
    renderTable();
    updateConfigPreview();
    log(`Конфигурация /${face}/config успешно считана с ESP32.`);
  } catch (e) {
    log(`Не удалось прочитать /${face}/config: ${e.message}`);
  }
}

function generateConfigText() {
  const lines = [
    '# Конфигурация циферблата VK_Clock (сгенерировано DialEditor)'
  ];

  const rScale = el.roundScale ? (parseFloat(el.roundScale.value) || 1.0) : 1.0;
  if (Math.abs(rScale - 1.0) > 0.005) {
    lines.push(`roundScale=${rScale.toFixed(2)}`);
  }

  state.items.forEach((it, idx) => {
    if (it.type === 'hand') {
      lines.push(
        `item${idx}=hand|${it.handType}|${it.source}|${Math.round(it.x)}|${Math.round(it.y)}|${Number(it.pivotY).toFixed(2)}|${Number(it.scale).toFixed(2)}`
      );
    } else {
      lines.push(
        `item${idx}=rect|${it.handType || 'small'}|${it.source}|${Math.round(it.x)}|${Math.round(it.y)}|${Math.round(it.w || 60)}|${Math.round(it.h || 24)}|${it.fgColor || '0x18E3'}|${it.bgColor || '0xF81F'}|${it.blinkMs || 0}`
      );
    }
  });
  return lines.join('\n');
}

function parseConfigText(text) {
  const parsed = [];
  if (el.roundScale) el.roundScale.value = '1.00';

  text.split(/\r?\n/).forEach(line => {
    const clean = line.trim();

    if (clean.startsWith('# board_width=')) {
      const bw = parseInt(clean.split('=')[1], 10) || 240;
      const bh = isRoundDisplay ? bw : 280;
      setScreenProfile(bw, bh, isRoundDisplay);
      return;
    }
    if (clean.startsWith('# board_height=')) {
      const bh = parseInt(clean.split('=')[1], 10) || 280;
      setScreenProfile(displayWidth, bh, isRoundDisplay);
      return;
    }
    if (clean.startsWith('# board_round=')) {
      const br = parseInt(clean.split('=')[1], 10) === 1;
      setScreenProfile(displayWidth, displayHeight, br);
      return;
    }

    if (!clean || clean.startsWith('#')) return;
    const eq = clean.indexOf('=');
    if (eq === -1) return;
    const key = clean.slice(0, eq).trim();
    const val = clean.slice(eq + 1).trim();

    if (key === 'name') {
      el.faceName.value = val.toLowerCase().replace(/[^a-z0-9]/g, '').slice(0, 8);
    } else if (key === 'roundScale') {
      const rs = parseFloat(val);
      if (el.roundScale && !isNaN(rs)) el.roundScale.value = rs.toFixed(2);
    } else if (key === 'centerX') {
      el.dialCenterX.value = parseInt(val, 10) || Math.round(displayWidth / 2);
    } else if (key === 'centerY') {
      el.dialCenterY.value = parseInt(val, 10) || Math.round(displayHeight / 2);
    } else if (key.startsWith('item')) {
      const p = val.split('|').map(s => s.trim());
      if (p[0] === 'hand' && p.length >= 7) {
        parsed.push({
          type: 'hand',
          handType: p[1],
          source: p[2],
          x: parseFloat(p[3]) || 120,
          y: parseFloat(p[4]) || 140,
          pivotY: parseFloat(p[5]) || 0.8,
          scale: parseFloat(p[6]) || 1.0
        });
      } else if (p[0] === 'rect' && p.length >= 7) {
        parsed.push({
          type: 'rect',
          handType: p[1] || 'small',
          source: (p[2] === 'Colon') ? 'Blink' : p[2],
          x: parseFloat(p[3]) || 60,
          y: parseFloat(p[4]) || 120,
          w: parseFloat(p[5]) || 60,
          h: parseFloat(p[6]) || 24,
          fgColor: p[7] || '0x18E3',
          bgColor: p[8] || '0xF81F',
          blinkMs: parseInt(p[9], 10) || 0
        });
      }
    }
  });

  if (parsed.length > 0) {
    state.items = parsed.slice(0, 10);
  }
}

function updateConfigPreview() {
  el.rawConfig.value = generateConfigText();
}

// ============================================================================
// VK_Clock DialEditor — Часть 3А: Таблица элементов и загрузка папки PNG
// ============================================================================

const SOURCES = ['Hour', 'Minute', 'Second', 'Year', 'Month', 'Weekday', 'AMPM', 'Date', 'Blink'];
const HAND_TYPES = ['hour', 'minute', 'second', 'small'];

function renderTable() {
  el.itemsBody.innerHTML = '';

  state.items.forEach((it, idx) => {
    const tr = document.createElement('tr');
    if (idx === state.selectedIndex) tr.classList.add('selected-row');

    tr.addEventListener('click', () => {
      state.selectedIndex = idx;
      renderTable();
    });

    const sourceOptions = SOURCES.map(
      s => `<option value="${s}" ${it.source === s ? 'selected' : ''}>${s}</option>`
    ).join('');

    if (it.type === 'hand') {
      const handOptions = HAND_TYPES.map(
        h => `<option value="${h}" ${it.handType === h ? 'selected' : ''}>${h}</option>`
      ).join('');

      tr.innerHTML = `
        <td><b>${idx}</b></td>
        <td>
          <select data-field="type">
            <option value="hand" selected>hand</option>
            <option value="rect">rect</option>
          </select>
        </td>
        <td><select data-field="source">${sourceOptions}</select></td>
        <td><select data-field="handType">${handOptions}</select></td>
        <td><input type="number" data-field="x" value="${it.x}" min="0" max="240" /></td>
        <td><input type="number" data-field="y" value="${it.y}" min="0" max="258" /></td>
        <td><input type="number" data-field="pivotY" value="${it.pivotY}" step="0.01" min="0" max="1" /></td>
        <td><input type="number" data-field="scale" value="${it.scale}" step="0.05" min="0.1" max="3" /></td>
        <td>—</td>
        <td><button class="btn-del" title="Удалить">✕</button></td>
      `;
    } else {
      const styleOptions = HAND_TYPES.map(
        h => `<option value="${h}" ${(it.handType || 'small') === h ? 'selected' : ''}>${h}</option>`
      ).join('');

      tr.innerHTML = `
        <td><b>${idx}</b></td>
        <td>
          <select data-field="type">
            <option value="hand">hand</option>
            <option value="rect" selected>rect</option>
          </select>
        </td>
        <td><select data-field="source">${sourceOptions}</select></td>
        <td><select data-field="handType">${styleOptions}</select></td>
        <td><input type="number" data-field="x" value="${it.x}" min="0" max="240" /></td>
        <td><input type="number" data-field="y" value="${it.y}" min="0" max="280" /></td>
        <td><input type="number" data-field="w" value="${it.w || 60}" min="4" max="240" title="Ширина W" /></td>
        <td><input type="number" data-field="h" value="${it.h || 24}" min="4" max="280" title="Высота H" /></td>
        <td>
          <input type="text" data-field="fgColor" value="${it.fgColor || '0x18E3'}" style="width:56px;" title="Цвет RGB565" />
          <input type="number" data-field="blinkMs" value="${it.blinkMs || 0}" step="100" min="0" style="width:52px;" title="Мигание (мс)" />
        </td>
        <td><button class="btn-del" title="Удалить">✕</button></td>
      `;
    }

    tr.querySelectorAll('select, input').forEach(ctrl => {
      ctrl.addEventListener('change', (e) => {
        const field = e.target.dataset.field;
        const val = e.target.value;

        if (field === 'type') {
          if (val === 'hand') {
            state.items[idx] = { type: 'hand', source: it.source, handType: 'hour', x: it.x, y: it.y, pivotY: 0.8, scale: 1.0 };
          } else {
            state.items[idx] = { type: 'rect', source: it.source, handType: 'small', x: it.x, y: it.y, w: 54, h: 28, fgColor: '0x18E3', bgColor: '0xF81F', blinkMs: 0 };
          }
          renderTable();
        } else if (['x', 'y', 'pivotY', 'scale', 'w', 'h', 'blinkMs'].includes(field)) {
          state.items[idx][field] = parseFloat(val) || 0;
        } else {
          state.items[idx][field] = val;
        }
        updateConfigPreview();
      });
    });

    tr.querySelector('.btn-del').addEventListener('click', (e) => {
      e.stopPropagation();
      state.items.splice(idx, 1);
      if (state.selectedIndex >= state.items.length) {
        state.selectedIndex = Math.max(0, state.items.length - 1);
      }
      renderTable();
      updateConfigPreview();
    });

    el.itemsBody.appendChild(tr);
  });

  updateConfigPreview();
}

el.btnAddItem.addEventListener('click', () => {
  if (state.items.length >= 10) {
    log('Достигнут максимум: 10 элементов (item0..item9).');
    return;
  }
  state.items.push({
    type: 'hand',
    source: 'Second',
    handType: 'small',
    x: 120,
    y: 140,
    pivotY: 0.8,
    scale: 1.0
  });
  state.selectedIndex = state.items.length - 1;
  renderTable();
});

// --- Загрузка локальной папки (с вырезанием фона 0xF81F) ---
el.dirPicker.addEventListener('change', async (e) => {
  const files = Array.from(e.target.files);
  if (!files.length) return;

  // Определяем имя открытой локальной папки (например, "casio/dial.png" -> "casio")
  const relPath = files[0].webkitRelativePath || '';
  const rawFolder = relPath.split('/')[0] || '';
  const folderName = rawFolder.toLowerCase().replace(/[^a-z0-9]/g, '').slice(0, 8);

  if (folderName) {
    el.faceName.value = folderName;

    // Если такое имя уже есть в выпадающем списке — выбираем его, иначе переключаем на New...
    const existingOpt = Array.from(el.faceSelect.options).find(o => o.value === folderName);
    if (existingOpt) {
      el.faceSelect.value = folderName;
      el.faceName.disabled = true;
    } else {
      el.faceSelect.value = '__NEW__';
      el.faceName.disabled = false;
    }
  }

  // Сбрасываем старые индикаторы и спрайты перед загрузкой новой папки
  document.querySelectorAll('.chip').forEach(c => c.classList.remove('loaded'));
  Object.keys(state.sprites).forEach(k => { state.sprites[k] = null; });

  for (const file of files) {
    const name = file.name.toLowerCase();
    if (name === 'config') {
      const txt = await file.text();
      parseConfigText(txt);
      renderTable();
    } else if (name === 'dial.png') {
      state.sprites.dial = await loadImageClean(file, false);
      markChip('dial');
    } else if (name === 'hour_hand.png') {
      state.sprites.hour = await loadImageClean(file, true);
      markChip('hour');
    } else if (name === 'minute_hand.png') {
      state.sprites.minute = await loadImageClean(file, true);
      markChip('minute');
    } else if (name === 'second_hand.png') {
      state.sprites.second = await loadImageClean(file, true);
      markChip('second');
    } else if (name === 'subdial_hand.png') {
      state.sprites.small = await loadImageClean(file, true);
      markChip('small');
    } else if (name === 'hour_segment.png') {
      state.sprites.seg_hour = await loadImageClean(file, true);
      markChip('seg_hour');
    } else if (name === 'minute_segment.png') {
      state.sprites.seg_minute = await loadImageClean(file, true);
      markChip('seg_minute');
    } else if (name === 'second_segment.png') {
      state.sprites.seg_second = await loadImageClean(file, true);
      markChip('seg_second');
    } else if (name === 'small_segment.png') {
      state.sprites.seg_small = await loadImageClean(file, true);
      markChip('seg_small');
    }
  }
  log(`Загружено файлов из папки: ${files.length}. Перетаскивайте оси стрелок мышкой прямо на циферблате!`);
});

function markChip(key) {
  const chip = document.querySelector(`.chip[data-key="${key}"]`);
  if (chip) chip.classList.add('loaded');
}

function loadImageClean(file, stripMagenta) {
  return new Promise((resolve) => {
    const img = new Image();
    img.onload = () => {
      const off = document.createElement('canvas');
      off.width = img.width;
      off.height = img.height;
      const octx = off.getContext('2d');
      octx.drawImage(img, 0, 0);

      if (stripMagenta) {
        const imgData = octx.getImageData(0, 0, off.width, off.height);
        const d = imgData.data;
        for (let i = 0; i < d.length; i += 4) {
          if (d[i] > 230 && d[i + 1] < 40 && d[i + 2] > 230) {
            d[i + 3] = 0;
          }
        }
        octx.putImageData(imgData, 0, 0);
      }
      resolve(off);
    };
    img.src = URL.createObjectURL(file);
  });
}

el.btnDownloadCfg.addEventListener('click', () => {
  const blob = new Blob([generateConfigText()], { type: 'text/plain;charset=utf-8' });
  const a = document.createElement('a');
  a.href = URL.createObjectURL(blob);
  a.download = 'config';
  a.click();
});

// ============================================================================
// VK_Clock DialEditor — Часть 3Б: Управление временем и отрисовка Canvas
// ============================================================================

el.btnToggleClock.addEventListener('click', () => {
  state.liveClock = !state.liveClock;
  el.btnToggleClock.textContent = state.liveClock
    ? '⏸ Пауза / Ручное время'
    : '▶ Запустить ход часов';
});

el.btnNowTime.addEventListener('click', () => {
  const now = new Date();
  state.manualTime = {
    hour: now.getHours(),
    min: now.getMinutes(),
    sec: now.getSeconds(),
    day: now.getDate(),
    month: now.getMonth() + 1,
    year: now.getFullYear()
  };
  syncSlidersFromManual();
});

['Hour', 'Min', 'Sec', 'Day', 'Month'].forEach(k => {
  const rng = el[`rng${k}`];
  rng.addEventListener('input', () => {
    state.liveClock = false;
    el.btnToggleClock.textContent = '▶ Запустить ход часов';
    state.manualTime.hour = parseInt(el.rngHour.value, 10);
    state.manualTime.min = parseInt(el.rngMin.value, 10);
    state.manualTime.sec = parseInt(el.rngSec.value, 10);
    state.manualTime.day = parseInt(el.rngDay.value, 10);
    state.manualTime.month = parseInt(el.rngMonth.value, 10);
    syncSlidersFromManual();
  });
});

function syncSlidersFromManual() {
  el.rngHour.value = state.manualTime.hour;
  el.rngMin.value = state.manualTime.min;
  el.rngSec.value = state.manualTime.sec;
  el.rngDay.value = state.manualTime.day;
  el.rngMonth.value = state.manualTime.month;

  document.getElementById('valHour').textContent = String(state.manualTime.hour).padStart(2, '0');
  document.getElementById('valMin').textContent = String(state.manualTime.min).padStart(2, '0');
  document.getElementById('valSec').textContent = String(state.manualTime.sec).padStart(2, '0');
  document.getElementById('valDay').textContent = state.manualTime.day;
  document.getElementById('valMonth').textContent = state.manualTime.month;
}

function getCurrentTimeValues() {
  if (state.liveClock) {
    const d = new Date();
    return {
      hour: d.getHours(),
      min: d.getMinutes(),
      sec: d.getSeconds() + d.getMilliseconds() / 1000,
      day: d.getDate(),
      month: d.getMonth() + 1,
      year: d.getFullYear(),
      weekday: d.getDay()
    };
  }
  return { ...state.manualTime, weekday: 1 };
}

function calcAngleDegrees(source, t) {
  switch (source) {
    case 'Hour':   return ((t.hour % 12) + t.min / 60) * 30;
    case 'Minute': return (t.min + t.sec / 60) * 6;
    case 'Second': return t.sec * 6;
    case 'Month':  return (t.month % 12) * 30;
    case 'Date':   return ((t.day - 1) / 31) * 360;
    case 'Weekday':return (t.weekday / 7) * 360;
    default:       return 0;
  }
}

// Функция синхронизации размеров Canvas с переменными displayWidth и displayHeight
function applyDisplayDimensions() {
  const pcScale = (displayWidth > 300) ? 0.95 : PREVIEW_SCALE;
  el.canvas.width = displayWidth;
  el.canvas.height = displayHeight;
  el.canvas.style.width = `${Math.round(displayWidth * pcScale)}px`;
  el.canvas.style.height = `${Math.round(displayHeight * pcScale)}px`;
}

function setScreenProfile(w, h, round) {
  displayWidth = w;
  displayHeight = h;
  isRoundDisplay = !!round;
  if (el.screenProfile) {
    el.screenProfile.value = `${w}x${h}x${round ? 1 : 0}`;
  }
  el.canvas.style.borderRadius = isRoundDisplay ? '50%' : '36px';
  el.chkStatusBar.checked = !isRoundDisplay;
  el.chkStatusBar.disabled = isRoundDisplay;
  el.dialCenterX.value = 120;
  el.dialCenterY.value = isRoundDisplay ? 120 : 140;
  applyDisplayDimensions();
}

if (el.screenProfile) {
  el.screenProfile.addEventListener('change', () => {
    const [w, h, r] = el.screenProfile.value.split('x').map(Number);
    setScreenProfile(w, h, r === 1);
  });
}

function rgb565ToCss(hexStr) {
  const val = parseInt(hexStr, 16);
  if (isNaN(val)) return '#181c18';
  const r = ((val >> 11) & 0x1F) * 255 / 31;
  const g = ((val >> 5) & 0x3F) * 255 / 63;
  const b = (val & 0x1F) * 255 / 31;
  return `rgb(${Math.round(r)},${Math.round(g)},${Math.round(b)})`;
}

function formatRectValue(source, t) {
  const wdays = ['SUN', 'MON', 'TUE', 'WED', 'THU', 'FRI', 'SAT'];
  switch (source) {
    case 'Hour':    return String(t.hour).padStart(2, '0');
    case 'Minute':  return String(Math.floor(t.min)).padStart(2, '0');
    case 'Second':  return String(Math.floor(t.sec)).padStart(2, '0');
    case 'Month':   return String(t.month);
    case 'Date':    return String(t.day).padStart(2, '0');
    case 'Year':    return String(t.year);
    case 'Weekday': return wdays[t.weekday % 7] || 'TUE';
    case 'Blink':   return ':';
    default:        return source;
  }
}

// 7 сегментов: 'A B C D E F G' (1 - горит, 0 - выкл)
const SEG7 = {
  '0': '1111110',
  '1': '0110000',
  '2': '1101101',
  '3': '1111001',
  '4': '0110011',
  '5': '1011011',
  '6': '1011111',
  '7': '1110000',
  '8': '1111111',
  '9': '1111011',
  '-': '0000001'
};

// 14 сегментов для букв (SUN..SAT): 'A B C D E F G1 G2 H I J K L M'
const SEG14 = {
  'A': '11101111000000',
  'D': '11110000010010',
  'E': '10011111000000',
  'F': '10001111000000',
  'H': '01101111000000',
  'I': '10010000010010',
  'M': '01101100101000',
  'N': '01101100100001',
  'O': '11111100000000',
  'R': '11001111000001',
  'S': '10110111000000',
  'T': '10000000010010',
  'U': '01111100000000',
  'W': '01101100000101'
};

function drawSegmentSprite(ctx, sprite, cx, cy, len, thick, angleDeg, colorCss) {
  ctx.save();
  ctx.translate(cx, cy);
  ctx.rotate((angleDeg * Math.PI) / 180);
  if (sprite) {
    ctx.drawImage(sprite, -len / 2, -thick / 2, len, thick);
  } else {
    ctx.fillStyle = colorCss;
    ctx.beginPath();
    ctx.moveTo(-len / 2, 0);
    ctx.lineTo(-len / 2 + thick * 0.6, -thick / 2);
    ctx.lineTo(len / 2 - thick * 0.6, -thick / 2);
    ctx.lineTo(len / 2, 0);
    ctx.lineTo(len / 2 - thick * 0.6, thick / 2);
    ctx.lineTo(-len / 2 + thick * 0.6, thick / 2);
    ctx.closePath();
    ctx.fill();
  }
  ctx.restore();
}

function drawSevenSegmentItem(ctx, sprite, text, x, y, w, h, colorCss) {
  const chars = text.split('');
  const count = chars.length;
  if (!count) return;

  const gap = Math.max(2, Math.round(w * 0.08));
  const charW = (w - gap * (count - 1)) / count;
  const segLenH = charW * 0.78;
  const segLenV = (h * 0.5) * 0.82;
  const thick = Math.max(3, Math.min(charW * 0.24, h * 0.12));

  chars.forEach((ch, idx) => {
    const bx = x + idx * (charW + gap);
    if (ch === ':') {
      const r = Math.max(1.5, thick * 0.45);
      ctx.fillStyle = colorCss;
      ctx.fillRect(bx + charW / 2 - r, y + h * 0.30 - r, r * 2, r * 2);
      ctx.fillRect(bx + charW / 2 - r, y + h * 0.70 - r, r * 2, r * 2);
      return;
    }

    const m = SEG7[ch];
    if (!m) return;

    const midX = bx + charW / 2;
    const topY = y + thick * 0.6;
    const midY = y + h / 2;
    const botY = y + h - thick * 0.6;
    const leftX = bx + thick * 0.6;
    const rightX = bx + charW - thick * 0.6;

    if (m[0] === '1') drawSegmentSprite(ctx, sprite, midX, topY, segLenH, thick, 0, colorCss);
    if (m[1] === '1') drawSegmentSprite(ctx, sprite, rightX, (topY + midY) / 2, segLenV, thick, 90, colorCss);
    if (m[2] === '1') drawSegmentSprite(ctx, sprite, rightX, (midY + botY) / 2, segLenV, thick, 90, colorCss);
    if (m[3] === '1') drawSegmentSprite(ctx, sprite, midX, botY, segLenH, thick, 0, colorCss);
    if (m[4] === '1') drawSegmentSprite(ctx, sprite, leftX, (midY + botY) / 2, segLenV, thick, 90, colorCss);
    if (m[5] === '1') drawSegmentSprite(ctx, sprite, leftX, (topY + midY) / 2, segLenV, thick, 90, colorCss);
    if (m[6] === '1') drawSegmentSprite(ctx, sprite, midX, midY, segLenH, thick, 0, colorCss);
  });
}

function drawFourteenSegmentText(ctx, sprite, text, x, y, w, h, colorCss) {
  const chars = text.toUpperCase().split('');
  const count = chars.length;
  if (!count) return;

  const gap = Math.max(2, Math.round(w * 0.07));
  const charW = (w - gap * (count - 1)) / count;
  const thick = Math.max(2, Math.min(charW * 0.18, h * 0.11));
  const segH = charW * 0.76;
  const segHalfH = charW * 0.36;
  const segV = (h * 0.5) * 0.80;
  const diagLen = Math.hypot(charW * 0.34, h * 0.34);
  const diagAng = (Math.atan2(h * 0.34, charW * 0.34) * 180) / Math.PI;

  chars.forEach((ch, idx) => {
    const m = SEG14[ch];
    if (!m) return;

    const bx = x + idx * (charW + gap);
    const midX = bx + charW / 2;
    const topY = y + thick * 0.6;
    const midY = y + h / 2;
    const botY = y + h - thick * 0.6;
    const leftX = bx + thick * 0.6;
    const rightX = bx + charW - thick * 0.6;

    if (m[0]  === '1') drawSegmentSprite(ctx, sprite, midX, topY, segH, thick, 0, colorCss);
    if (m[1]  === '1') drawSegmentSprite(ctx, sprite, rightX, (topY + midY) / 2, segV, thick, 90, colorCss);
    if (m[2]  === '1') drawSegmentSprite(ctx, sprite, rightX, (midY + botY) / 2, segV, thick, 90, colorCss);
    if (m[3]  === '1') drawSegmentSprite(ctx, sprite, midX, botY, segH, thick, 0, colorCss);
    if (m[4]  === '1') drawSegmentSprite(ctx, sprite, leftX, (midY + botY) / 2, segV, thick, 90, colorCss);
    if (m[5]  === '1') drawSegmentSprite(ctx, sprite, leftX, (topY + midY) / 2, segV, thick, 90, colorCss);
    if (m[6]  === '1') drawSegmentSprite(ctx, sprite, (leftX + midX) / 2, midY, segHalfH, thick, 0, colorCss);
    if (m[7]  === '1') drawSegmentSprite(ctx, sprite, (midX + rightX) / 2, midY, segHalfH, thick, 0, colorCss);
    if (m[8]  === '1') drawSegmentSprite(ctx, sprite, (leftX + midX) / 2, (topY + midY) / 2, diagLen, thick, diagAng, colorCss);
    if (m[9]  === '1') drawSegmentSprite(ctx, sprite, midX, (topY + midY) / 2, segV, thick, 90, colorCss);
    if (m[10] === '1') drawSegmentSprite(ctx, sprite, (midX + rightX) / 2, (topY + midY) / 2, diagLen, thick, -diagAng, colorCss);
    if (m[11] === '1') drawSegmentSprite(ctx, sprite, (leftX + midX) / 2, (midY + botY) / 2, diagLen, thick, -diagAng, colorCss);
    if (m[12] === '1') drawSegmentSprite(ctx, sprite, midX, (midY + botY) / 2, segV, thick, 90, colorCss);
    if (m[13] === '1') drawSegmentSprite(ctx, sprite, (midX + rightX) / 2, (midY + botY) / 2, diagLen, thick, diagAng, colorCss);
  });
}

function getEffectiveScale() {
  const baseScale = displayWidth / 240;
  const rScale = (isRoundDisplay && el.roundScale) ? (parseFloat(el.roundScale.value) || 1.0) : 1.0;
  return baseScale * rScale;
}

function toScreenX(baseX, uiScale) {
  if (isRoundDisplay) return (displayWidth / 2) + (baseX - 120) * uiScale;
  return baseX * uiScale;
}

function toScreenY(baseY, uiScale) {
  if (isRoundDisplay) return (displayHeight / 2) + (baseY - 120) * uiScale;
  return baseY * uiScale;
}

function drawFrame() {
  const uiScale = getEffectiveScale();
  ctx.clearRect(0, 0, displayWidth, displayHeight);

  ctx.fillStyle = '#000000';
  ctx.fillRect(0, 0, displayWidth, displayHeight);
  const centerX = isRoundDisplay ? Math.round(displayWidth / 2) : (parseInt(el.dialCenterX.value, 10) || 120) * uiScale;
  const centerY = isRoundDisplay ? Math.round(displayHeight / 2) : (parseInt(el.dialCenterY.value, 10) || 140) * uiScale;

  if (state.sprites.dial) {
    const dw = state.sprites.dial.width * uiScale;
    const dh = state.sprites.dial.height * uiScale;
    const dx = Math.round(centerX - dw / 2);
    const dy = Math.round(centerY - dh / 2);
    ctx.drawImage(state.sprites.dial, dx, dy, dw, dh);
  } else {
    const r = Math.min(displayWidth, displayHeight) / 2 - 10;
    ctx.strokeStyle = '#38bdf8';
    ctx.lineWidth = 2;
    ctx.beginPath();
    ctx.arc(centerX, centerY, r, 0, Math.PI * 2);
    ctx.stroke();
  }

  const t = getCurrentTimeValues();

  state.items.forEach((it, idx) => {
    if (it.type === 'hand') {
      const angleRad = (calcAngleDegrees(it.source, t) * Math.PI) / 180;
      const sprite = state.sprites[it.handType];
      const sx = toScreenX(it.x, uiScale);
      const sy = toScreenY(it.y, uiScale);

      ctx.save();
      ctx.translate(sx, sy);
      ctx.rotate(angleRad);

      if (sprite) {
        const w = sprite.width * it.scale * uiScale;
        const h = sprite.height * it.scale * uiScale;
        const pivY = h * it.pivotY;
        ctx.drawImage(sprite, -w / 2, -pivY, w, h);
      } else {
        const lenMap = { hour: 65, minute: 92, second: 102, small: 26 };
        const widMap = { hour: 6, minute: 4, second: 2, small: 3 };
        const len = (lenMap[it.handType] || 60) * it.scale * uiScale;
        const wid = (widMap[it.handType] || 4) * uiScale;
        const tail = len * (1 - it.pivotY);
        const tip = len * it.pivotY;

        ctx.fillStyle = it.handType === 'second' ? '#f43f5e' : '#38bdf8';
        ctx.beginPath();
        ctx.roundRect(-wid / 2, -tip, wid, tip + tail, 2);
        ctx.fill();
      }
      ctx.restore();

      if (idx === state.selectedIndex) {
        ctx.save();
        ctx.strokeStyle = '#facc15';
        ctx.lineWidth = 1.5;
        ctx.beginPath();
        ctx.arc(sx, sy, 5 * uiScale, 0, Math.PI * 2);
        ctx.moveTo(sx - 9 * uiScale, sy);
        ctx.lineTo(sx + 9 * uiScale, sy);
        ctx.moveTo(sx, sy - 9 * uiScale);
        ctx.lineTo(sx, sy + 9 * uiScale);
        ctx.stroke();
        ctx.restore();
      }
    } else if (it.type === 'rect') {
 const rx = toScreenX(it.x, uiScale);
 const ry = toScreenY(it.y, uiScale);
 const rw = (it.w || 60) * uiScale;
 const rh = (it.h || 24) * uiScale;
      const blink = parseInt(it.blinkMs, 10) || 0;
      const visible = (blink <= 0) || (Math.floor(performance.now() / blink) % 2 === 0);

      ctx.save();
      if (it.bgColor && it.bgColor.toUpperCase() !== '0XF81F') {
        ctx.fillStyle = rgb565ToCss(it.bgColor);
        ctx.fillRect(rx, ry, rw, rh);
      }

      if (visible) {
        const textVal = formatRectValue(it.source, t);
        const fgCss = rgb565ToCss(it.fgColor || '0x18E3');
        const segSprite = state.sprites['seg_' + (it.handType || 'small')];
        const isNumeric = ['Hour', 'Minute', 'Second', 'Month', 'Date', 'Year', 'Blink'].includes(it.source);

        if (isNumeric) {
          drawSevenSegmentItem(ctx, segSprite, textVal, rx + 1, ry + 1, rw - 2, rh - 2, fgCss);
        } else {
          drawFourteenSegmentText(ctx, segSprite, textVal, rx + 1, ry + 1, rw - 2, rh - 2, fgCss);
        }
      }

      if (idx === state.selectedIndex) {
        ctx.strokeStyle = '#facc15';
        ctx.lineWidth = 1;
        ctx.setLineDash([3, 2]);
        ctx.strokeRect(rx, ry, rw, rh);
      }
      ctx.restore();
    }
  });

  // Нижняя служебная строка в чёрной полосе внизу экрана
  if (!isRoundDisplay && el.chkStatusBar.checked) {
    ctx.fillStyle = 'rgba(2, 132, 199, 0.25)';
    ctx.fillRect(0, displayHeight - STATUS_BAR_H, displayWidth, STATUS_BAR_H);
    ctx.strokeStyle = '#0284c7';
    ctx.beginPath();
    ctx.moveTo(0, displayHeight - STATUS_BAR_H);
    ctx.lineTo(displayWidth, displayHeight - STATUS_BAR_H);
    ctx.stroke();

    ctx.fillStyle = '#38bdf8';
    ctx.font = '10px monospace';
    ctx.fillText('STA: 192.168.1.xx | BAT 98%', 22, displayHeight - 5);
  }

  requestAnimationFrame(drawFrame);
}

function getCanvasCoords(e) {
  const rect = el.canvas.getBoundingClientRect();
  const scaleX = displayWidth / rect.width;
  const scaleY = displayHeight / rect.height;
  return {
    mx: Math.max(0, Math.min(displayWidth, Math.round((e.clientX - rect.left) * scaleX))),
    my: Math.max(0, Math.min(displayHeight, Math.round((e.clientY - rect.top) * scaleY)))
  };
}

el.canvas.addEventListener('mousedown', (e) => {
  const { mx, my } = getCanvasCoords(e);
  const uiScale = getEffectiveScale();

  let bestIdx = -1;
  let bestDist = 14 * uiScale;
  state.items.forEach((it, idx) => {
    const d = Math.hypot(toScreenX(it.x, uiScale) - mx, toScreenY(it.y, uiScale) - my);
    if (d < bestDist) {
      bestDist = d;
      bestIdx = idx;
    }
  });

  if (bestIdx !== -1) {
    state.selectedIndex = bestIdx;
    state.draggingIndex = bestIdx;
    renderTable();
  }
});

el.canvas.addEventListener('mousemove', (e) => {
  const { mx, my } = getCanvasCoords(e);
  const uiScale = getEffectiveScale();
  const baseX = isRoundDisplay
    ? Math.round(120 + (mx - displayWidth / 2) / uiScale)
    : Math.round(mx / uiScale);
  const baseY = isRoundDisplay
    ? Math.round(120 + (my - displayHeight / 2) / uiScale)
    : Math.round(my / uiScale);

  el.cursorCoords.textContent = `X: ${baseX}, Y: ${baseY}`;

  if (state.draggingIndex !== -1) {
    state.items[state.draggingIndex].x = baseX;
    state.items[state.draggingIndex].y = baseY;
    renderTable();
  }
});

window.addEventListener('mouseup', () => {
  state.draggingIndex = -1;
});

applyDisplayDimensions();
renderTable();
requestAnimationFrame(drawFrame);
