// include/web_ui.h
#pragma once

#include <pgmspace.h>

static const char INDEX_HTML[] PROGMEM = R"rawliteral(<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>ESP32-Deauther</title>
<style>
:root{--bg:#11161d;--card:#1a222d;--fg:#e6edf3;--mut:#8b949e;--acc:#2f81f7;--red:#f85149;--grn:#3fb950;--bd:#30363d}
*{box-sizing:border-box;font-family:system-ui,-apple-system,Segoe UI,Roboto,sans-serif}
body{margin:0;background:var(--bg);color:var(--fg);padding:12px;max-width:960px;margin-inline:auto}
h1{font-size:1.25rem;margin:0 0 10px;display:flex;justify-content:space-between;align-items:center}
.badge{font-size:.75rem;padding:3px 8px;border-radius:12px;background:var(--card);border:1px solid var(--bd);color:var(--mut)}
.grid{display:grid;gap:12px}
.card{background:var(--card);border:1px solid var(--bd);border-radius:8px;padding:12px}
.row{display:flex;gap:8px;flex-wrap:wrap;align-items:center}
button{background:var(--acc);color:#fff;border:0;border-radius:6px;padding:7px 12px;cursor:pointer;font-weight:600;font-size:.85rem}
button.red{background:var(--red)}
button.grn{background:var(--grn);color:#0d1117}
button.mut{background:#21262d;border:1px solid var(--bd);color:var(--fg)}
input,select{background:#0d1117;color:var(--fg);border:1px solid var(--bd);border-radius:6px;padding:6px 8px;font-size:.85rem}
table{width:100%;border-collapse:collapse;font-size:.82rem;margin-top:8px}
th,td{padding:6px;border-bottom:1px solid var(--bd);text-align:left}
th{color:var(--mut);font-weight:600}
tr.sel{background:rgba(47,129,247,.15)}
.mono{font-family:ui-monospace,SFMono-Regular,Consolas,monospace}
</style>
</head>
<body>
<h1>
  <span>ESP32-WROOM-32 Deauther</span>
  <span id="stat" class="badge">IDLE | TX:0 | RX:0</span>
</h1>

<div class="grid">
  <div class="card">
    <div class="row">
      <button onclick="api('/scan?action=start')">Scan (8s)</button>
      <button class="mut" onclick="api('/scan?action=stop')">Stop Scan</button>
      <button class="red" onclick="api('/deauth?action=start')">Start Deauth</button>
      <button class="grn" onclick="api('/beacon?action=start')">Start Beacon</button>
      <button class="mut" onclick="api('/deauth?action=stop')">Stop Attack</button>
      <button class="mut" onclick="refresh()">Refresh</button>
    </div>
  </div>

  <div class="card">
    <strong>Access Points (<span id="ap_cnt">0</span>)</strong>
    <table>
      <thead><tr><th>Sel</th><th>SSID</th><th>BSSID</th><th>Ch</th><th>RSSI</th><th>Enc</th></tr></thead>
      <tbody id="aps"></tbody>
    </table>
  </div>

  <div class="card">
    <strong>Stations (<span id="sta_cnt">0</span>)</strong>
    <table>
      <thead><tr><th>Sel</th><th>Station MAC</th><th>AP BSSID</th><th>Ch</th><th>RSSI</th></tr></thead>
      <tbody id="stas"></tbody>
    </table>
  </div>

  <div class="card">
    <strong>Beacon Flood SSIDs</strong>
    <div class="row" style="margin-top:8px">
      <input id="new_ssid" placeholder="SSID name" maxlength="32">
      <input id="new_ch" type="number" min="1" max="13" value="1" style="width:68px">
      <label><input id="new_wpa" type="checkbox"> WPA2</label>
      <button onclick="addSsid()">Add SSID</button>
      <button class="mut" onclick="api('/beacon?action=clear')">Clear</button>
    </div>
    <div id="ssids" style="margin-top:8px;font-size:.82rem;color:var(--mut)"></div>
  </div>

  <div class="card">
    <strong>Settings (NVS)</strong>
    <div class="row" style="margin-top:8px">
      <label>Reason <input id="s_reason" type="number" min="1" max="255" value="7" style="width:70px"></label>
      <label>Pkts/tick <input id="s_pkt" type="number" min="1" max="50" value="4" style="width:70px"></label>
      <label>Delay(ms) <input id="s_dly" type="number" min="5" max="1000" value="20" style="width:80px"></label>
      <label><input id="s_rnd" type="checkbox" checked> Random Beacon MAC</label>
      <button onclick="saveSettings()">Save</button>
    </div>
  </div>
</div>

<script>
const $=id=>document.getElementById(id);
async function api(url){
  await fetch(url);
  setTimeout(refresh,150);
}
async function sel(type,idx,val){
  await fetch(`/select?type=${type}&idx=${idx}&val=${val?1:0}`);
  refresh();
}
async function addSsid(){
  const s=encodeURIComponent($('new_ssid').value);
  const c=$('new_ch').value;
  const w=$('new_wpa').checked?1:0;
  if(!s)return;
  await fetch(`/beacon?action=add&ssid=${s}&ch=${c}&wpa2=${w}`);
  $('new_ssid').value='';
  refresh();
}
async function saveSettings(){
  const r=$('s_reason').value, p=$('s_pkt').value, d=$('s_dly').value, m=$('s_rnd').checked?1:0;
  await fetch(`/settings?reason=${r}&pkt=${p}&delay=${d}&rnd=${m}`);
  refresh();
}
async function refresh(){
  try{
    const res=await fetch('/targets');
    const d=await res.json();
    $('stat').textContent=`${d.mode} | CH:${d.ch} | TX:${d.tx} | RX:${d.rx}${d.scanning?' | SCANNING':''}`;
    $('ap_cnt').textContent=d.aps.length;
    $('sta_cnt').textContent=d.stas.length;
    $('aps').innerHTML=d.aps.map((a,i)=>`<tr class="${a.sel?'sel':''}">
      <td><input type="checkbox" ${a.sel?'checked':''} onchange="sel('ap',${i},this.checked)"></td>
      <td>${a.ssid}</td><td class="mono">${a.bssid}</td><td>${a.ch}</td><td>${a.rssi}</td><td>${a.enc}</td>
    </tr>`).join('');
    $('stas').innerHTML=d.stas.map((s,i)=>`<tr class="${s.sel?'sel':''}">
      <td><input type="checkbox" ${s.sel?'checked':''} onchange="sel('sta',${i},this.checked)"></td>
      <td class="mono">${s.mac}</td><td class="mono">${s.bssid}</td><td>${s.ch}</td><td>${s.rssi}</td>
    </tr>`).join('');
    $('ssids').textContent=d.ssids.map(x=>`${x.ssid}(ch${x.ch}${x.wpa2?',WPA2':''})`).join(' | ');
  }catch(e){}
}
refresh();
setInterval(refresh,2500);
</script>
</body>
</html>)rawliteral";
