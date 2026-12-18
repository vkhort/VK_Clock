#pragma once
#include <Arduino.h>

// ====================================================================
// === PART 1: GLOBAL STYLES AND PAGE HEADER (BLUE THEME)           ===
// ====================================================================
const char HTML_STYLE[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="ru">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<title>VK_Clock — Настройки</title>
<style>
  body { font-family: 'Segoe UI', Tahoma, sans-serif; background: linear-gradient(135deg, #0d1b2a 0%, #1b263b 100%); color: #e0f2fe; margin: 0; padding: 16px; display: flex; justify-content: center; align-items: center; min-height: 100vh; }
  .card { background: rgba(16, 37, 66, 0.92); border: 1px solid #0284c7; border-radius: 14px; padding: 22px; width: 100%; max-width: 440px; box-shadow: 0 10px 30px rgba(0, 119, 182, 0.4); }
  h1 { text-align: center; color: #38bdf8; margin: 0 0 6px; font-size: 24px; letter-spacing: 1px; }
  .status { text-align: center; font-size: 12px; color: #7dd3fc; margin-bottom: 16px; padding: 6px; background: rgba(2, 132, 199, 0.2); border-radius: 6px; }
  .sec-title { font-size: 12px; color: #38bdf8; font-weight: bold; margin: 12px 0 6px; text-transform: uppercase; letter-spacing: 0.4px; }
  .net-row { display: grid; grid-template-columns: 18px 1fr 1fr; gap: 6px; align-items: center; margin-bottom: 6px; }
  .net-idx { font-size: 12px; color: #7dd3fc; font-weight: bold; text-align: center; }
  .pass-wrap { position: relative; display: flex; align-items: center; }
  input, select { width: 100%; padding: 8px 10px; border: 1px solid #0369a1; border-radius: 6px; background: #0f172a; color: #f0f9ff; font-size: 13px; box-sizing: border-box; }
  .pass-wrap input { padding-right: 30px; }
  input:focus, select:focus { outline: none; border-color: #38bdf8; box-shadow: 0 0 6px rgba(56, 189, 248, 0.4); }
  .eye-btn { position: absolute; right: 6px; background: none; border: none; color: #7dd3fc; cursor: pointer; font-size: 14px; padding: 0; }
  .btn { width: 100%; padding: 11px; border: none; border-radius: 8px; background: linear-gradient(90deg, #0284c7, #0ea5e9); color: #fff; font-size: 15px; font-weight: bold; cursor: pointer; margin-top: 14px; }
  .btn:hover { background: linear-gradient(90deg, #0369a1, #0284c7); }
  .msg { text-align: center; margin-top: 10px; font-size: 13px; color: #34d399; display: none; }
</style>
</head>
)rawliteral";

// ====================================================================
// === PART 2: PAGE BODY (ACTIVE DIAL + 3 COMPACT WIFI ROWS)        ===
// ====================================================================
const char HTML_BODY[] PROGMEM = R"rawliteral(
<body>
<div class="card">
  <h1>VK_Clock</h1>
  <div class="status">%MODE_INFO%</div>
  <form id="wifiForm" action="/save" method="POST">
    <div class="sec-title">Активный циферблат</div>
    <select name="active_dial">%DIAL_OPTIONS%</select>

    <div class="sec-title">Сети Wi-Fi (1 → 3)</div>
    <div class="net-row">
      <span class="net-idx">1</span>
      <input type="text" name="ssid0" value="%SSID0_VAL%" placeholder="SSID 1">
      <div class="pass-wrap">
        <input type="password" id="pass0" name="pass0" value="%PASS0_VAL%" placeholder="Пароль 1">
        <button type="button" class="eye-btn" onclick="togglePass('pass0', this)">👁</button>
      </div>
    </div>
    <div class="net-row">
      <span class="net-idx">2</span>
      <input type="text" name="ssid1" value="%SSID1_VAL%" placeholder="SSID 2">
      <div class="pass-wrap">
        <input type="password" id="pass1" name="pass1" value="%PASS1_VAL%" placeholder="Пароль 2">
        <button type="button" class="eye-btn" onclick="togglePass('pass1', this)">👁</button>
      </div>
    </div>
    <div class="net-row">
      <span class="net-idx">3</span>
      <input type="text" name="ssid2" value="%SSID2_VAL%" placeholder="SSID 3">
      <div class="pass-wrap">
        <input type="password" id="pass2" name="pass2" value="%PASS2_VAL%" placeholder="Пароль 3">
        <button type="button" class="eye-btn" onclick="togglePass('pass2', this)">👁</button>
      </div>
    </div>

    <button type="submit" class="btn">Сохранить и перезагрузить</button>
  </form>
  <div class="msg" id="msgBox">Настройки сохранены! Устройство перезагружается...</div>
</div>
)rawliteral";

// ====================================================================
// === PART 3: JAVASCRIPT FUNCTIONS                                 ===
// ====================================================================
const char HTML_SCRIPT[] PROGMEM = R"rawliteral(
<script>
function togglePass(id, btn) {
  const inp = document.getElementById(id);
  if (inp.type === 'password') {
    inp.type = 'text';
    btn.textContent = '🙈';
  } else {
    inp.type = 'password';
    btn.textContent = '👁';
  }
}

document.getElementById('wifiForm').addEventListener('submit', function(e) {
  e.preventDefault();
  const formData = new URLSearchParams(new FormData(this));
  fetch('/save', { method: 'POST', body: formData })
    .then(r => {
      if (r.ok) {
        document.getElementById('msgBox').style.display = 'block';
        setTimeout(() => location.reload(), 4000);
      }
    });
});
</script>
</body>
</html>
)rawliteral";
