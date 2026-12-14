#pragma once
#include <pgmspace.h>

// Auto-generated from web/ by scripts/build_web_ui.py
static const char WEB_UI_HTML[] PROGMEM = R"rawliteral(<!doctype html>
<html lang="de">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Grind Control</title>
<style>
:root{
  --bg:#0f172a;--card:#162033;--card2:#1e293b;--border:#2c3a50;
  --accent:#2ca4f6;--accent2:#67c4ff;--green:#1ffba3;--red:#f62c2c;--warn:#fbbe23;
  --text:#fafafa;--muted:#94a3b8;
}
*{box-sizing:border-box}
body{margin:0;padding:14px 12px 54px;background:var(--bg);color:var(--text);font-family:system-ui,-apple-system,Segoe UI,Roboto,sans-serif;line-height:1.4;-webkit-tap-highlight-color:transparent}
.wrap{max-width:740px;margin:0 auto;display:grid;gap:12px}
header{display:flex;flex-wrap:wrap;justify-content:space-between;align-items:center;gap:10px;padding:2px}
.brand{font-size:1.25rem;font-weight:800;letter-spacing:.2px;display:flex;align-items:baseline;gap:8px}
.brand span{color:var(--accent)}
.brand small{font-size:.76rem;color:var(--muted);font-weight:600}
.badges{display:flex;flex-wrap:wrap;gap:7px;align-items:center}
.pill{display:inline-flex;align-items:center;gap:6px;padding:5px 11px;border-radius:999px;font-size:.8rem;font-weight:600;background:var(--card2);border:1px solid var(--border);color:var(--text)}
.dot{width:8px;height:8px;border-radius:50%;background:var(--muted);flex:none}
.dot.ok{background:var(--green)}.dot.warn{background:var(--warn)}.dot.err{background:var(--red)}.dot.cyan{background:var(--accent)}
.tabs{display:grid;grid-template-columns:repeat(3,1fr);gap:6px;background:var(--card);border:1px solid var(--border);border-radius:14px;padding:5px}
.tabbtn{display:flex;align-items:center;justify-content:center;gap:7px;padding:9px 8px;border-radius:10px;border:none;background:transparent;color:var(--muted);font-size:.88rem;font-weight:700;cursor:pointer;transition:all .15s}
.tabbtn svg{width:17px;height:17px;flex:none}
.tabbtn.on{background:var(--accent);color:#06121d}
.tabpanel{display:none;gap:12px}.tabpanel.on{display:grid}
.card{background:var(--card);border:1px solid var(--border);border-radius:16px;padding:15px}
.card-head{display:flex;justify-content:space-between;align-items:center;gap:10px;margin-bottom:12px;flex-wrap:wrap}
h2{margin:0;font-size:1.02rem;color:var(--accent)}
.dial-grid{display:grid;grid-template-columns:204px 1fr;gap:18px;align-items:center}
@media(max-width:580px){.dial-grid{grid-template-columns:1fr;justify-items:center}}
.dial-svg{position:relative;width:200px;height:200px;cursor:pointer;user-select:none}
.dial-center{position:absolute;inset:24px;border-radius:50%;display:flex;flex-direction:column;align-items:center;justify-content:center;text-align:center;gap:1px}
.dial-sub{font-size:.73rem;color:var(--muted);line-height:1.2}
.dial-val{font-size:2.1rem;font-weight:800;letter-spacing:-.6px;line-height:1.05;margin:1px 0}
.dial-method{font-size:.82rem;font-weight:700;margin-top:2px}
.dial-actual{font-size:.7rem;color:var(--green);margin-top:2px;min-height:14px}
.controls{width:100%;display:grid;gap:10px}
input[type=range]{width:100%;accent-color:var(--accent);height:26px;cursor:pointer}
.step-row{display:grid;grid-template-columns:repeat(4,1fr);gap:7px}
.step-row button{min-height:40px;padding:8px 6px}
.inline-row{display:flex;gap:8px;flex-wrap:wrap;align-items:center}
input[type=text],input[type=number],input[type=password],input[type=file],select{
  width:100%;padding:9px 11px;border-radius:10px;border:1px solid var(--border);background:var(--card2);color:var(--text);font-size:.93rem
}
button{
  border:none;border-radius:10px;padding:9px 14px;font-size:.88rem;font-weight:700;cursor:pointer;
  background:var(--accent);color:#08131e;transition:opacity .15s,background .15s
}
button:hover{opacity:.92}
button:disabled{opacity:.5;cursor:wait}
.btn-sec{background:var(--card2);color:var(--text);border:1px solid var(--border)}
.btn-danger{background:var(--red);color:#fff}
.btn-danger-out{background:transparent;color:var(--red);border:1px solid rgba(246,44,44,.55)}
.btn-sm{padding:6px 10px;font-size:.8rem;border-radius:8px}
.bean-bar{display:flex;align-items:center;justify-content:space-between;gap:8px;padding:9px 11px;border-radius:11px;background:var(--card2);border:1px solid var(--border)}
.bean-bar-name{font-weight:700;font-size:.9rem;white-space:nowrap;overflow:hidden;text-overflow:ellipsis}
.bean-bar-acts{display:flex;gap:6px;flex:none}
.plist{display:grid;gap:8px}
.pitem{display:flex;justify-content:space-between;align-items:center;gap:10px;padding:12px 14px;border-radius:12px;background:var(--card2);border:1px solid var(--border)}
.pitem.active{border-color:var(--accent);background:#152a3f}
.pname{font-weight:700;font-size:.98rem;display:flex;align-items:center;gap:7px;flex-wrap:wrap}
.tag{font-size:.7rem;padding:2px 8px;border-radius:999px;font-weight:700;background:var(--accent);color:#08131e}
.tag-gm{background:#122d3a;color:var(--green);border:1px solid #1e5954}
.pmeta{font-size:.82rem;color:var(--muted);margin-top:2px}
.pright{display:flex;align-items:center;gap:8px;flex-wrap:wrap;justify-content:flex-end}
.pgrind{font-size:1.3rem;font-weight:800;color:var(--accent);min-width:44px;text-align:right;margin-right:4px}
.field{margin-bottom:10px}.field label{display:block;font-size:.82rem;color:var(--muted);margin-bottom:4px}
.mech-grid{display:grid;grid-template-columns:repeat(3,1fr);gap:8px}
@media(max-width:520px){.mech-grid{grid-template-columns:1fr}}
.sw-row{display:flex;align-items:center;justify-content:space-between;gap:12px;padding:10px 12px;border-radius:12px;background:var(--card2);border:1px solid var(--border);cursor:pointer}
.sw-txt{font-size:.88rem}.sw-txt small{display:block;font-size:.76rem;color:var(--muted);margin-top:2px}
.sw{position:relative;width:44px;height:25px;flex:none}
.sw input{opacity:0;width:0;height:0;position:absolute}
.sw-track{position:absolute;inset:0;border-radius:999px;background:#334155;border:1px solid var(--border);transition:background .18s}
.sw-track:before{content:"";position:absolute;width:19px;height:19px;left:2px;top:2px;border-radius:50%;background:#fafafa;transition:transform .18s}
.sw input:checked+.sw-track{background:#0d3b2e;border-color:var(--green)}
.sw input:checked+.sw-track:before{transform:translateX(19px);background:var(--green)}
.hint{font-size:.79rem;color:var(--muted)}
.seg{display:grid;grid-template-columns:repeat(3,1fr);gap:6px}
.seg button{background:var(--card2);color:var(--text);border:1px solid var(--border);padding:7px 8px;font-size:.81rem}
.seg button.active{background:var(--accent);color:#08131e;border-color:var(--accent)}
.method-tags{display:flex;flex-wrap:wrap;gap:6px;margin-top:10px}
.mtag{font-size:.74rem;padding:3px 9px;border-radius:999px;background:var(--card2);border:1px solid var(--border);color:var(--muted);font-weight:600}
.mtag.on{background:#152a3f;border-color:var(--accent);color:var(--accent2)}
.gtable{width:100%;border-collapse:collapse;font-size:.85rem;margin-top:10px}
.gtable th,.gtable td{padding:7px 6px;border-bottom:1px solid var(--border);text-align:left}
.gtable th{color:var(--muted);font-weight:600;font-size:.77rem}
.gtable tr.on td{color:var(--accent2);font-weight:700;background:#152538}
details summary{cursor:pointer;font-weight:700;color:var(--accent);list-style:none;display:flex;justify-content:space-between;align-items:center}
details summary::-webkit-details-marker{display:none}
.prev-grid{display:grid;grid-template-columns:220px 1fr;gap:16px;align-items:center}
@media(max-width:560px){.prev-grid{grid-template-columns:1fr;justify-items:center}}
#fbCanvas{width:216px;height:216px;border-radius:50%;background:#000;border:2px solid var(--border);display:block}
.scr-btns{display:flex;flex-wrap:wrap;gap:6px}
.diag-grid{display:grid;grid-template-columns:repeat(3,1fr);gap:8px;margin-top:10px}
@media(max-width:500px){.diag-grid{grid-template-columns:repeat(2,1fr)}}
.diag-box{padding:8px 10px;border-radius:10px;background:var(--card2);border:1px solid var(--border)}
.diag-box small{display:block;font-size:.72rem;color:var(--muted)}
.diag-box b{font-size:.88rem}
.prog-wrap{width:100%;height:10px;border-radius:999px;background:var(--card2);border:1px solid var(--border);overflow:hidden;display:none}
.prog-fill{height:100%;width:0%;background:linear-gradient(90deg,var(--accent),var(--green));transition:width .15s}
.ota-grid{display:grid;grid-template-columns:1fr 1.3fr;gap:10px}
@media(max-width:560px){.ota-grid{grid-template-columns:1fr}}
.ota-divider{border-top:1px solid var(--border);padding-top:10px;margin-top:4px;font-size:.78rem;color:var(--muted);font-weight:700}
.pill.upd{border-color:var(--green);color:var(--green)}
.modal-bg{position:fixed;inset:0;background:rgba(0,0,0,.72);display:none;align-items:center;justify-content:center;padding:14px;z-index:50}
.modal-bg.open{display:flex}
.modal{background:var(--card);border:1px solid var(--border);border-radius:16px;padding:18px;width:100%;max-width:440px;max-height:90vh;overflow-y:auto}
.chk-inline{display:flex;align-items:center;gap:8px;font-size:.88rem;cursor:pointer;margin-top:8px}
.chk-inline input{width:17px;height:17px;accent-color:var(--accent)}
#toast{position:fixed;bottom:18px;left:50%;transform:translateX(-50%);background:#162033;color:#fafafa;border:1px solid var(--accent);padding:9px 16px;border-radius:999px;font-size:.86rem;font-weight:600;opacity:0;pointer-events:none;transition:opacity .2s;z-index:80;max-width:90vw;text-align:center}
#toast.show{opacity:1}
</style>
</head>
<body>
<div class="wrap">
  <header>
    <div class="brand">Grind <span>Control</span> <small id="hdrModeTag"></small></div>
    <div class="badges">
      <span class="pill"><span class="dot" id="dotMotor"></span><span id="badgeMotor">Motor: -</span></span>
      <span class="pill"><span class="dot" id="dotGm"></span><span id="badgeGm">GM: -</span></span>
      <button class="btn-sec btn-sm" id="btnStandbyTop" onclick="toggleStandbyHeader()">Standby</button>
    </div>
  </header>

  <nav class="tabs" aria-label="Bereiche">
    <button class="tabbtn on" id="tabBtn-mill" onclick="switchTab('mill')">
      <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.9" stroke-linecap="round" stroke-linejoin="round"><path d="M7.5 18.5A8 8 0 1 1 16.5 18.5"/><circle cx="12" cy="12" r="2.2"/><path d="M12 12l4-4"/></svg>
      <span>Mühle</span>
    </button>
    <button class="tabbtn" id="tabBtn-beans" onclick="switchTab('beans')">
      <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.9" stroke-linecap="round" stroke-linejoin="round"><ellipse cx="12" cy="12" rx="8.5" ry="5.8" transform="rotate(-38 12 12)"/><path d="M6.5 17.5c2.2-3 4.2-2.2 5.5-5.5s3.3-2.5 5.5-5.5"/></svg>
      <span>Bohnen</span>
    </button>
    <button class="tabbtn" id="tabBtn-settings" onclick="switchTab('settings')">
      <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.9" stroke-linecap="round" stroke-linejoin="round"><line x1="4" y1="7" x2="20" y2="7"/><line x1="4" y1="12" x2="20" y2="12"/><line x1="4" y1="17" x2="20" y2="17"/><circle cx="9" cy="7" r="2" fill="var(--bg)"/><circle cx="16" cy="12" r="2" fill="var(--bg)"/><circle cx="11" cy="17" r="2" fill="var(--bg)"/></svg>
      <span>Einstellungen</span>
    </button>
  </nav>

  <!-- TAB 1: MUEHLE -->
  <div id="tab-mill" class="tabpanel on">
    <section class="card">
      <div class="dial-grid">
        <div class="dial-svg" onclick="cycleDisplayMode()" title="Tippen wechselt Hauptanzeige">
          <svg viewBox="0 0 200 200" width="200" height="200">
            <g transform="rotate(135 100 100)">
              <circle id="zArc0" cx="100" cy="100" r="92" fill="none" stroke="#2d1010" stroke-width="3.5" stroke-dasharray="27.30 580" stroke-dashoffset="0"/>
              <circle id="zArc1" cx="100" cy="100" r="92" fill="none" stroke="#0c2233" stroke-width="3.5" stroke-dasharray="112.40 580" stroke-dashoffset="-30.51"/>
              <circle id="zArc2" cx="100" cy="100" r="92" fill="none" stroke="#09241b" stroke-width="3.5" stroke-dasharray="179.84 580" stroke-dashoffset="-146.12"/>
              <circle id="zArc3" cx="100" cy="100" r="92" fill="none" stroke="#2d2108" stroke-width="3.5" stroke-dasharray="64.23 580" stroke-dashoffset="-329.17"/>
              <circle id="zArc4" cx="100" cy="100" r="92" fill="none" stroke="#1b222d" stroke-width="3.5" stroke-dasharray="36.93 580" stroke-dashoffset="-396.60"/>
              <circle cx="100" cy="100" r="81" fill="none" stroke="#1e293b" stroke-width="11" stroke-dasharray="381.7 510" stroke-linecap="round"/>
              <circle id="arcTarget" cx="100" cy="100" r="81" fill="none" stroke="#2ca4f6" stroke-width="11" stroke-dasharray="0 510" stroke-linecap="round"/>
              <circle cx="100" cy="100" r="68" fill="none" stroke="#111927" stroke-width="4" stroke-dasharray="320.4 430" stroke-linecap="round"/>
              <circle id="arcActual" cx="100" cy="100" r="68" fill="none" stroke="#1ffba3" stroke-width="4" stroke-dasharray="0 430" stroke-linecap="round"/>
            </g>
            <circle id="arcKnob" cx="100" cy="100" r="5.5" fill="#fafafa"/>
          </svg>
          <div class="dial-center">
            <div class="dial-sub" id="dialTop">Burr Gap 88 µm</div>
            <div class="dial-val" id="dialMain">14.0</div>
            <div class="dial-sub" id="dialSub">Partikel ~249 µm</div>
            <div class="dial-method" id="dialMethod" style="color:var(--accent)">Espresso</div>
            <div class="dial-actual" id="dialActual"></div>
          </div>
        </div>

        <div class="controls">
          <input type="range" id="dialSlider" min="0" max="90" step="0.1" value="14.0" oninput="onSliderPreview(this.value)" onchange="moveTo(this.value)">
          <div class="step-row">
            <button class="btn-sec" onclick="nudge(-1.0)">-1.0</button>
            <button class="btn-sec" onclick="nudge(-0.1)">-0.1</button>
            <button class="btn-sec" onclick="nudge(0.1)">+0.1</button>
            <button class="btn-sec" onclick="nudge(1.0)">+1.0</button>
          </div>
          <div class="inline-row" style="flex-wrap:nowrap">
            <input type="number" id="manualGrind" min="0" max="90" step="0.1" value="14.0" style="max-width:120px" onkeydown="if(event.key==='Enter')moveTo(this.value)">
            <button onclick="moveTo(document.getElementById('manualGrind').value)">Anfahren</button>
          </div>
          <div class="bean-bar">
            <div style="display:flex;align-items:center;gap:7px;min-width:0;flex-wrap:wrap">
              <div class="bean-bar-name" id="activeBeanBar">Bohne: -</div>
              <span class="tag tag-gm" id="activeBeanGm" style="display:none"></span>
            </div>
            <div class="bean-bar-acts">
              <button class="btn-sec btn-sm" id="btnQuickSave" onclick="saveCurrentToBean()">Speichern</button>
              <button class="btn-sec btn-sm" onclick="switchTab('beans')">Bohnen</button>
            </div>
          </div>
          <div>
            <div class="hint" style="margin-bottom:4px">Display Hauptanzeige</div>
            <div class="seg">
              <button id="dm0" class="active" onclick="setDisplayMode(0)">Skala</button>
              <button id="dm1" onclick="setDisplayMode(1)">Burr Gap</button>
              <button id="dm2" onclick="setDisplayMode(2)">Partikel</button>
            </div>
          </div>
        </div>
      </div>
      <div class="method-tags" id="methodTags"></div>
    </section>

    <section class="card">
      <details>
        <summary>Grind Size Chart &amp; Burr Gap <span>&#9662;</span></summary>
        <div class="hint" style="margin-top:8px"><b>Burr Gap:</b> physischer Scheibenabstand ab Nullpunkt <b>CAL 0</b> (<code>Dial × Steigung × 1000 / <span id="chartUnitsPerRev">120</span></code>, aktuell <span id="chartPitchInfo">0.75</span> mm/Umdr.).<br><b>Partikelgrösse:</b> ca. <code>135–<span id="chartMaxParticle">870</span> µm</code> über Skala 0–<span id="chartMaxScale">90</span> (Referenz-Chart):</div>
        <table class="gtable">
          <thead><tr><th>Brühmethode</th><th>Skala</th><th>Partikel (µm)</th><th style="text-align:right">Mitte</th></tr></thead>
          <tbody id="grindTableBody"></tbody>
        </table>
      </details>
    </section>
  </div>

  <!-- TAB 2: BOHNEN -->
  <div id="tab-beans" class="tabpanel">
    <section class="card">
      <div class="card-head">
        <div class="inline-row">
          <h2>Bohnenprofile</h2>
          <span class="pill" id="beansCountPill">0 / 20</span>
        </div>
        <button onclick="openModal()">+ Neue Bohne</button>
      </div>
      <div class="plist" id="profileList"></div>
    </section>
  </div>

  <!-- TAB 3: EINSTELLUNGEN -->
  <div id="tab-settings" class="tabpanel">
    <section class="card">
      <div class="card-head">
        <h2>Motor &amp; Kalibrierung</h2>
        <span class="pill" id="coilPill">Spulen: -</span>
      </div>
      <div style="display:grid;gap:12px">
        <label class="sw-row">
          <div class="sw-txt">
            <b>Auto-Hold (Haltestrom für 3 Min)</b>
            <small>Schaltet im Standby automatisch ab; deaktiviert = Freilauf</small>
          </div>
          <div class="sw">
            <input type="checkbox" id="chkHold" onchange="toggleHold(this.checked)">
            <span class="sw-track"></span>
          </div>
        </label>
        <div>
          <div class="field" style="margin-bottom:4px"><label for="motorSpeed">Motor-Geschwindigkeit (1–40, Standard 10): <b id="motorSpeedVal">10</b></label></div>
          <div class="inline-row" style="flex-wrap:nowrap">
            <input type="range" id="motorSpeed" min="1" max="40" step="1" value="10" style="flex:1" oninput="document.getElementById('motorSpeedVal').textContent=this.value" onchange="saveMotorSpeed()">
            <button class="btn-sec" onclick="saveMotorSpeed()">Speichern</button>
          </div>
          <div class="hint" style="margin-top:4px">Niedriger = leiser und mehr Drehmoment am Mahlscheiben-Gewinde (Empfehlung 8–15).</div>
        </div>
        <div>
          <div class="field" style="margin-bottom:4px"><label for="backlashUnits">Anti-Backlash (Überfahrt ins Grobe, 0.0–3.0, Standard 0.8)</label></div>
          <div class="inline-row" style="flex-wrap:nowrap">
            <input type="number" id="backlashUnits" min="0.0" max="3.0" step="0.1" value="0.8" style="max-width:120px">
            <button class="btn-sec" onclick="saveBacklash()">Speichern</button>
          </div>
          <div class="hint" style="margin-top:4px">Überfahrt ins Grobe + Rückfahrt ins Feine gegen Gewindespiel (0.0 = aus, Empfehlung 0.5–1.0).</div>
        </div>
        <div>
          <div class="field" style="margin-bottom:4px"><label for="pitchMm">Gewindesteigung (mm pro 360°-Umdrehung)</label></div>
          <div class="inline-row" style="flex-wrap:nowrap">
            <input type="number" id="pitchMm" min="0.30" max="2.00" step="0.05" value="0.75" style="max-width:120px">
            <button class="btn-sec" onclick="savePitch()">Speichern</button>
          </div>
        </div>
        <div>
          <div class="field" style="margin-bottom:4px"><label for="maxScale">Max. Skala (Obergrenze 90–180, Standard 90)</label></div>
          <div class="inline-row" style="flex-wrap:nowrap">
            <input type="number" id="maxScale" min="90" max="180" step="5" value="90" style="max-width:120px">
            <button class="btn-sec" onclick="saveMaxScale()">Speichern</button>
          </div>
          <div class="hint" style="margin-top:4px">Skala 0–90 = 270° (~870 µm). Werte &gt; 90 erst setzen, nachdem von Hand geprüft wurde, wie weit die Mühle sicher ins Grobe dreht.</div>
        </div>
        <div style="border-top:1px solid var(--border);padding-top:12px">
          <div style="font-weight:700;font-size:.92rem;margin-bottom:4px">Nullpunkt-Kalibrierung (CAL 0)</div>
          <div class="hint" style="margin-bottom:8px">Setzt die aktuelle physische Position im NVS auf 0.0. Encoder-Stand: <span id="rawEnc">0</span> | Kalibriert: <span id="calState">-</span></div>
          <button class="btn-danger" onclick="calZero()">CAL 0 (Nullpunkt auf 0.0 setzen)</button>
        </div>
      </div>
    </section>

    <section class="card">
      <details id="detMech">
        <summary><span>Mühlen-Mechanik (Universal)</span><span class="inline-row" style="gap:8px"><span class="pill" id="mechRatioPill">5.50:1</span><span>&#9662;</span></span></summary>
        <div style="display:grid;gap:12px;margin-top:12px">
          <div class="mech-grid">
            <div class="field" style="margin-bottom:0">
              <label for="mechRingTeeth">Ring-Zähne (20–300)</label>
              <input type="number" id="mechRingTeeth" min="20" max="300" step="1" value="110" oninput="updateMechRatioPreview()">
            </div>
            <div class="field" style="margin-bottom:0">
              <label for="mechPulleyTeeth">Pulley-Zähne (10–80)</label>
              <input type="number" id="mechPulleyTeeth" min="10" max="80" step="1" value="20" oninput="updateMechRatioPreview()">
            </div>
            <div class="field" style="margin-bottom:0">
              <label for="mechUnitsPerRev">Skala / 360° (10–360)</label>
              <input type="number" id="mechUnitsPerRev" min="10" max="360" step="1" value="120">
            </div>
          </div>
          <label class="sw-row">
            <div class="sw-txt">
              <b>Motor-Drehrichtung invertieren</b>
              <small>An = CCW gröber (+) / CW feiner (-)</small>
            </div>
            <div class="sw">
              <input type="checkbox" id="chkInvertDir" checked>
              <span class="sw-track"></span>
            </div>
          </label>
          <div class="inline-row" style="justify-content:space-between">
            <div class="hint">Aktueller Mahlgrad bleibt erhalten; Nullpunkt-Offset wird automatisch angepasst.</div>
            <button class="btn-sec" id="btnSaveMech" onclick="saveMechanics()">Mechanik speichern</button>
          </div>
        </div>
      </details>
    </section>

    <section class="card">
      <details id="detDisplayPrev">
        <summary><span>Display &amp; Live-Vorschau</span><span class="inline-row" style="gap:8px"><span class="pill" id="dispStatusPill">Aktiv · 80 %</span><span>&#9662;</span></span></summary>
        <div class="prev-grid" style="margin-top:12px">
          <canvas id="fbCanvas" width="480" height="480"></canvas>
          <div style="display:grid;gap:10px;width:100%">
            <div class="inline-row">
              <button id="btnLoadFb" onclick="loadScreenPreview()">Live-Screenshot laden</button>
              <button class="btn-sec" id="btnStandbyCard" onclick="toggleStandbyHeader()">Standby</button>
            </div>
            <div class="hint">Screen direkt am CrowPanel wechseln &amp; laden:</div>
            <div class="scr-btns">
              <button class="btn-sec btn-sm" onclick="loadScreenPreview('main')">Main</button>
              <button class="btn-sec btn-sm" onclick="loadScreenPreview('setup')">Setup</button>
              <button class="btn-sec btn-sm" onclick="loadScreenPreview('gm')">GM</button>
              <button class="btn-sec btn-sm" onclick="loadScreenPreview('cal')">Kalibrieren</button>
              <button class="btn-sec btn-sm" onclick="loadScreenPreview('info')">QR / Info</button>
              <button class="btn-sec btn-sm" onclick="loadScreenPreview('profiles')">Bohnen</button>
              <button class="btn-sec btn-sm" onclick="loadScreenPreview('standby')">Standby</button>
            </div>
          </div>
        </div>
      </details>
    </section>

    <section class="card">
      <details id="detGmConn">
        <summary><span>GaggiMate Verbindung</span><span class="inline-row" style="gap:8px"><span class="pill" id="gmCountPill">0 GM-Profile</span><span>&#9662;</span></span></summary>
        <div style="margin-top:12px">
          <div class="hint" id="gmStatusLine" style="margin-bottom:10px">Status: -</div>
          <div class="field">
            <label for="gmHost">GaggiMate IP / Hostname</label>
            <div class="inline-row" style="flex-wrap:nowrap">
              <input type="text" id="gmHost" placeholder="z. B. 192.168.1.126">
              <button onclick="saveGmHost()">Verbinden</button>
              <button class="btn-sec" id="btnDiscover" onclick="discoverGm()">Suchen</button>
            </div>
          </div>
          <label class="sw-row">
            <div class="sw-txt">
              <b>GM Auto-Sync bei Bohnenwechsel</b>
              <small>Schaltet verknüpftes GaggiMate-Profil automatisch um</small>
            </div>
            <div class="sw">
              <input type="checkbox" id="chkSyncToGm" onchange="toggleSyncToGm(this.checked)">
              <span class="sw-track"></span>
            </div>
          </label>
        </div>
      </details>
    </section>

    <section class="card">
      <details id="detOta">
        <summary><span>Firmware-Update (OTA)</span><span class="inline-row" style="gap:8px"><span class="pill" id="fwVerPill">v0.9.6</span><span>&#9662;</span></span></summary>
        <div style="display:grid;gap:10px;margin-top:12px">
          <div class="ota-grid">
            <div class="field" style="margin-bottom:0">
              <label for="otaChannel">Update-Kanal</label>
              <select id="otaChannel" onchange="saveOtaConfig()">
                <option value="stable">Stable (Empfohlen)</option>
                <option value="nightly">Nightly (Entwicklung)</option>
              </select>
            </div>
            <div class="field" style="margin-bottom:0">
              <label for="otaRepo">GitHub-Repository (<code>owner/repo</code>)</label>
              <div class="inline-row" style="flex-wrap:nowrap">
                <input type="text" id="otaRepo" placeholder="MrPsyco/GrindControl">
                <button class="btn-sec" id="btnSaveOtaRepo" onclick="saveOtaConfig()">Speichern</button>
              </div>
            </div>
          </div>
          <div class="inline-row">
            <button class="btn-sec" id="btnOtaCheck" onclick="checkGithubUpdate()">Nach Update suchen</button>
            <button id="btnOtaGithubInstall" onclick="installGithubUpdate()" disabled>Update installieren</button>
          </div>
          <div class="hint" id="otaGithubInfo">Kanal wählen und nach Updates suchen.</div>
          <div class="prog-wrap" id="otaProg"><div class="prog-fill" id="otaFill"></div></div>
          <span class="hint" id="otaStatus">Bereit · Aktuelle Position wird vor jedem Update im NVS gesichert.</span>
          <div class="ota-divider">Manueller Fallback (lokale Datei)</div>
          <div class="field" style="margin-bottom:0">
            <label for="otaFile">Firmware-Datei (<code>firmware.bin</code>)</label>
            <input type="file" id="otaFile" accept=".bin">
          </div>
          <div class="inline-row">
            <button class="btn-sec" id="btnOtaUpload" onclick="uploadFirmware()">Lokale .bin installieren</button>
          </div>
        </div>
      </details>
    </section>

    <section class="card">
      <details>
        <summary>WLAN &amp; System-Diagnose <span>&#9662;</span></summary>
        <div style="margin-top:12px">
          <div style="font-weight:700;font-size:.9rem;margin-bottom:6px">WLAN-Zugangsdaten</div>
          <div class="inline-row" style="flex-wrap:nowrap">
            <input type="text" id="wifiSsid" placeholder="WLAN SSID">
            <input type="password" id="wifiPass" placeholder="Neues Passwort">
            <button class="btn-sec" onclick="saveWifi()">Speichern</button>
          </div>
          <div class="diag-grid">
            <div class="diag-box"><small>IP-Adresse</small><b id="diagIp">-</b></div>
            <div class="diag-box"><small>Laufzeit</small><b id="diagUptime">-</b></div>
            <div class="diag-box"><small>Internal Heap</small><b id="diagHeap">-</b></div>
            <div class="diag-box"><small>LCD Desyncs</small><b id="diagDesync">-</b></div>
            <div class="diag-box"><small>LCD Frame EOFs</small><b id="diagEofs">-</b></div>
            <div class="diag-box"><small>GaggiMate</small><b id="diagGm">-</b></div>
          </div>
        </div>
      </details>
    </section>
  </div>
</div>

<div class="modal-bg" id="modalBg">
  <div class="modal">
    <div class="card-head">
      <h2 id="modalTitle">Bohne anlegen</h2>
      <button type="button" class="btn-sec btn-sm" onclick="closeModal()">&#10005;</button>
    </div>
    <form onsubmit="submitProfile(event)">
      <input type="hidden" id="fId">
      <div class="field">
        <label for="fName">Bohnenname</label>
        <input type="text" id="fName" maxlength="24" required placeholder="z. B. Kimbo Napoletano">
      </div>
      <div class="field">
        <label for="fGrind">Mahlgrad (0.0 – <span id="modalMaxScale">90</span>.0)</label>
        <div class="inline-row" style="flex-wrap:nowrap">
          <input type="number" id="fGrind" min="0" max="90" step="0.1" required>
          <button type="button" class="btn-sec btn-sm" onclick="document.getElementById('fGrind').value=Number(state.dialTarget).toFixed(1)">Aktuellen Dial übernehmen</button>
        </div>
      </div>
      <div class="field">
        <label for="fNote">Notiz (optional)</label>
        <input type="text" id="fNote" maxlength="32" placeholder="z. B. Dunkel / 18g in -> 32g out">
      </div>
      <div class="field">
        <label for="fGm">Verknüpftes GaggiMate-Profil</label>
        <select id="fGm"></select>
        <div class="hint">Mehrere Bohnen dürfen dasselbe GaggiMate-Profil nutzen.</div>
      </div>
      <label class="chk-inline">
        <input type="checkbox" id="fActivate" checked>
        Direkt aktivieren &amp; Mahlgrad anfahren
      </label>
      <div class="inline-row" style="margin-top:14px;justify-content:space-between">
        <button type="button" class="btn-danger-out" id="btnModalDelete" style="display:none" onclick="deleteEditingProfile()">Löschen</button>
        <div class="inline-row" style="margin-left:auto">
          <button type="button" class="btn-sec" onclick="closeModal()">Abbrechen</button>
          <button type="submit">Speichern</button>
        </div>
      </div>
    </form>
  </div>
</div>

<div id="toast"></div>

<script>
let state = {
  dialCurrent:14, dialTarget:14, displayMode:0, threadPitchMm:0.75, maxSetting:90,
  motorSpeed:10, backlashUnits:0.8, ringTeeth:110, pulleyTeeth:20, unitsPerRev:120, invertDir:true,
  motorDetected:false, motorEnergized:false, holdTorque:true, standby:false, backlight:80,
  gmConnected:false, gmProfilesCount:0, profilesCount:0, firmwareVersion:'v0.9.6',
  otaChannel:'stable', otaRepo:'MrPsyco/GrindControl', otaUpdateAvailable:false, otaLatestVersion:''
};
let profData = {activeIndex:0, profiles:[], gmProfiles:[]};
let sliding = false;
let otaUploading = false;
let otaPollTimer = null;
let lastChartKey = '';
let lastProfKey = '';
let lastMaxScale = 90;

const ZONES = [
  {max:6,  name:'Turkish',       dim:'#2d1010', on:'#f62c2c'},
  {max:30, name:'Espresso',      dim:'#0c2233', on:'#2ca4f6'},
  {max:68, name:'Filter / Moka', dim:'#09241b', on:'#1ffba3'},
  {max:82, name:'French Press',  dim:'#2d2108', on:'#fbbe23'},
  {max:91, name:'Cold Brew',     dim:'#1b222d', on:'#cbd5e1'}
];

const GRIND_CHART = [
  ['Turkish',0,10],['Espresso',6,30],['Filter Coffee Machine',21,94],
  ['Aeropress',23,101],['Moka Pot',28,64],['Siphon',30,81],
  ['V60',33,69],['Pour Over',34,97],['Steep-and-release',39,84],
  ['Cupping',40,87],['French Press',68,143],['Cold Brew',82,160],['Cold Drip',84,139]
];

function esc(s){return String(s||'').replace(/[&<>"']/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]));}
function toast(msg){const t=document.getElementById('toast');t.textContent=msg;t.classList.add('show');clearTimeout(t._tm);t._tm=setTimeout(()=>t.classList.remove('show'),2600);}

async function api(url, body){
  const opt = body ? {method:'POST', headers:{'Content-Type':'application/x-www-form-urlencoded'}, body:new URLSearchParams(body)} : {};
  const r = await fetch(url, opt);
  let data = {};
  try{ data = await r.json(); }catch(e){}
  if(!r.ok){
    if(data && typeof data === 'object'){
      data.ok = false;
      if(!data.error) data.error = 'HTTP ' + r.status;
    }
  }
  return data;
}

function switchTab(tab){
  if(!['mill','beans','settings'].includes(tab)) tab='mill';
  ['mill','beans','settings'].forEach(k=>{
    document.getElementById('tab-'+k).classList.toggle('on', k===tab);
    document.getElementById('tabBtn-'+k).classList.toggle('on', k===tab);
  });
  try{sessionStorage.setItem('cf64v_tab', tab);}catch(e){}
}

function getZoneIndex(v){
  for(let i=0;i<ZONES.length;i++){ if(v < ZONES[i].max) return i; }
  return 4;
}

function fmtUptime(ms){
  const s = Math.floor((Number(ms)||0)/1000);
  const h = Math.floor(s/3600), m = Math.floor((s%3600)/60);
  return h > 0 ? `${h}h ${m}m` : `${m}m ${s%60}s`;
}

function renderDisplayMode(mode){
  [0,1,2].forEach(i => document.getElementById('dm'+i).classList.toggle('active', i === Number(mode)));
}

function calcBurrGapUm(dial, pitchMm, unitsRev){
  const u = Number(unitsRev) || 120;
  return Math.round(Math.max(0, Number(dial)||0) * ((Number(pitchMm)||0.75) * 1000 / u));
}

function renderGrindGuide(dial, pitch, maxS){
  const v = Number(dial) || 0;
  const m = Number(maxS) || 90;
  const u = Number(state.unitsPerRev) || 120;
  const key = v.toFixed(1) + ':' + pitch.toFixed(2) + ':' + m + ':' + u.toFixed(0);
  if(key === lastChartKey) return;
  lastChartKey = key;
  const rows = GRIND_CHART.map(r => [r[0], r[1], Math.min(r[2], m)]);
  const matches = rows.filter(r => v >= r[1] && v <= r[2]);
  document.getElementById('methodTags').innerHTML = matches.length
    ? matches.map(r => `<span class="mtag on">${esc(r[0])} (${r[1]}–${r[2]})</span>`).join('')
    : '<span class="mtag">Ausserhalb Bereich</span>';
  document.getElementById('grindTableBody').innerHTML = rows.map(r => {
    const on = v >= r[1] && v <= r[2];
    const mid = ((r[1] + r[2]) / 2).toFixed(1);
    const pLo = Math.round(135 + r[1] * 735 / 90);
    const pHi = Math.round(135 + r[2] * 735 / 90);
    return `<tr class="${on ? 'on' : ''}"><td>${esc(r[0])}</td><td>${r[1]}–${r[2]}</td><td>${pLo}–${pHi} µm</td><td style="text-align:right"><button class="btn-sec btn-sm" onclick="moveTo(${mid})">${mid}</button></td></tr>`;
  }).join('');
}

function updateScaleControls(maxS){
  const m = Math.max(90, Math.min(180, Number(maxS)||90));
  lastMaxScale = m;
  document.getElementById('dialSlider').max = String(m);
  document.getElementById('manualGrind').max = String(m);
  document.getElementById('fGrind').max = String(m);
  document.getElementById('chartMaxScale').textContent = String(m);
  document.getElementById('chartMaxParticle').textContent = String(Math.round(135 + (m / 90) * 735));
  const ms = document.getElementById('modalMaxScale');
  if(ms) ms.textContent = String(m);

  const L = 433.54, gap = 1.605;
  const b = [0, 6, 30, 68, 82, m];
  for(let i=0;i<5;i++){
    const a0 = (b[i] / m) * L;
    const a1 = (b[i+1] / m) * L;
    const s = i === 0 ? 0 : (a0 + gap);
    const e = i === 4 ? L : (a1 - gap);
    const len = Math.max(1, e - s);
    const el = document.getElementById('zArc'+i);
    if(el){
      el.setAttribute('stroke-dasharray', `${len.toFixed(2)} 580`);
      el.setAttribute('stroke-dashoffset', s === 0 ? '0' : `-${s.toFixed(2)}`);
    }
  }
}

function updateDialUI(target, actual){
  const maxS = Number(state.maxSetting) || 90;
  const t = Math.max(0, Math.min(maxS, Number(target)||0));
  const a = Math.max(0, Math.min(maxS, Number(actual)||0));
  const tLen = (t/maxS) * 381.7;
  const aLen = (a/maxS) * 320.4;
  document.getElementById('arcTarget').setAttribute('stroke-dasharray', `${tLen.toFixed(1)} 510`);
  document.getElementById('arcActual').setAttribute('stroke-dasharray', `${aLen.toFixed(1)} 430`);
  document.getElementById('arcActual').setAttribute('stroke', state.isMoving ? '#2ca4f6' : '#1ffba3');

  const rad = (135 + (t/maxS)*270) * Math.PI / 180;
  const knob = document.getElementById('arcKnob');
  knob.setAttribute('cx', (100 + 81 * Math.cos(rad)).toFixed(1));
  knob.setAttribute('cy', (100 + 81 * Math.sin(rad)).toFixed(1));

  const zi = getZoneIndex(t);
  ZONES.forEach((z, idx) => document.getElementById('zArc'+idx).setAttribute('stroke', idx === zi ? z.on : z.dim));

  const pitch = Number(state.threadPitchMm) || 0.75;
  const uRev = Number(state.unitsPerRev) || 120;
  const gap = calcBurrGapUm(t, pitch, uRev);
  const part = Math.round(135 + t * (735 / 90));
  const dm = Number(state.displayMode) || 0;
  let top='', main='', sub='';
  if(dm === 1){
    top = `Partikel ~${part} µm`; main = `${gap} µm`; sub = `Skala ${t.toFixed(1)}`;
  } else if(dm === 2){
    top = `Skala ${t.toFixed(1)}`; main = `~${part} µm`; sub = `Burr Gap ${gap} µm`;
  } else {
    top = `Burr Gap ${gap} µm`; main = t.toFixed(1); sub = `Partikel ~${part} µm`;
  }
  document.getElementById('dialTop').textContent = top;
  document.getElementById('dialMain').textContent = main;
  document.getElementById('dialSub').textContent = sub;
  const mEl = document.getElementById('dialMethod');
  mEl.textContent = ZONES[zi].name;
  mEl.style.color = ZONES[zi].on;
  document.getElementById('dialActual').textContent = (state.isMoving || Math.abs(t - a) >= 0.1) ? `Ist ${a.toFixed(1)}` : '';

  const mod = state.activeProfileName && Math.abs(t - Number(state.activeProfileGrind||0)) >= 0.05;
  document.getElementById('activeBeanBar').textContent = `${state.activeProfileName || 'Kein Profil'}${mod ? '*' : ''}`;
  const qBtn = document.getElementById('btnQuickSave');
  qBtn.className = mod ? 'btn-sm' : 'btn-sec btn-sm';
  updateActiveGmBadge();

  renderGrindGuide(t, pitch, maxS);
}

function gmLabelById(id){
  if(!id) return '';
  const g = (profData.gmProfiles||[]).find(x => x.id === id);
  return g ? g.label : id;
}

function updateActiveGmBadge(){
  const badge = document.getElementById('activeBeanGm');
  if(!badge) return;
  const lbl = gmLabelById(state.activeProfileGm);
  if(lbl){
    badge.textContent = `GM: ${lbl}`;
    badge.style.display = '';
  } else {
    badge.style.display = 'none';
  }
}

function onSliderPreview(v){
  sliding = true;
  document.getElementById('manualGrind').value = Number(v).toFixed(1);
  updateDialUI(Number(v), state.dialCurrent);
}

async function moveTo(v){
  sliding = false;
  const maxS = Number(state.maxSetting) || 90;
  const val = Math.max(0, Math.min(maxS, Number(v)||0)).toFixed(1);
  try{
    await fetch(`/api/move?grind=${encodeURIComponent(val)}&json=1`);
    toast(`Fahre auf ${val}`);
    refreshStatus();
  }catch(e){ toast('Verbindungsfehler'); }
}

async function nudge(delta){
  const maxS = Number(state.maxSetting) || 90;
  await moveTo(Math.max(0, Math.min(maxS, Number(state.dialTarget) + delta)));
}

async function setDisplayMode(mode){
  await api('/api/display/mode', {mode: String(mode), json:'1'});
  state.displayMode = Number(mode);
  renderDisplayMode(state.displayMode);
  updateDialUI(state.dialTarget, state.dialCurrent);
  toast('Display-Ansicht aktualisiert');
}

function cycleDisplayMode(){
  setDisplayMode(((Number(state.displayMode)||0) + 1) % 3);
}

async function saveCurrentToBean(){
  await api('/api/profiles/save-current', {json:'1'});
  toast('Mahlgrad in aktiver Bohne gespeichert');
  await refreshAll(true);
}

async function toggleStandbyHeader(){
  const targetScreen = state.standby ? 'main' : 'standby';
  await fetch(`/api/ui/screen?name=${targetScreen}`);
  toast(state.standby ? 'Display geweckt' : 'Display in Standby (Motor aus)');
  await refreshStatus();
}

async function savePitch(){
  try{
    const raw = document.getElementById('pitchMm').value;
    const res = await api('/api/cal/pitch', {pitchMm: String(raw), json:'1'});
    if(res.ok){
      state.threadPitchMm = Number(res.threadPitchMm) || 0.75;
      document.getElementById('pitchMm').value = state.threadPitchMm.toFixed(2);
      document.getElementById('chartPitchInfo').textContent = state.threadPitchMm.toFixed(2);
      updateDialUI(state.dialTarget, state.dialCurrent);
      toast('Gewindesteigung gespeichert');
    } else toast('Fehler beim Speichern');
  }catch(e){ toast('Verbindungsfehler'); }
}

async function saveMaxScale(){
  try{
    const raw = document.getElementById('maxScale').value;
    const res = await api('/api/cal/max-scale', {maxSetting: String(raw), json:'1'});
    if(res.ok){
      const m = Number(res.maxSetting) || 90;
      state.maxSetting = m;
      document.getElementById('maxScale').value = String(Math.round(m));
      updateScaleControls(m);
      updateDialUI(state.dialTarget, state.dialCurrent);
      toast(`Max. Skala auf ${Math.round(m)} gespeichert`);
      refreshStatus();
    } else toast('Fehler beim Speichern');
  }catch(e){ toast('Verbindungsfehler'); }
}

async function saveMotorSpeed(){
  try{
    const raw = document.getElementById('motorSpeed').value;
    const res = await api('/api/motor/speed', {speed: String(raw), json:'1'});
    if(res.ok){
      const sp = Number(res.motorSpeed) || 10;
      state.motorSpeed = sp;
      document.getElementById('motorSpeed').value = String(sp);
      document.getElementById('motorSpeedVal').textContent = String(sp);
      toast(`Motor-Geschwindigkeit auf ${sp} gespeichert`);
    } else toast('Fehler beim Speichern');
  }catch(e){ toast('Verbindungsfehler'); }
}

async function saveBacklash(){
  try{
    const raw = document.getElementById('backlashUnits').value;
    const res = await api('/api/motor/backlash', {backlash: String(raw), json:'1'});
    if(res.ok){
      const bl = Number(res.backlashUnits ?? 0.8);
      state.backlashUnits = bl;
      document.getElementById('backlashUnits').value = bl.toFixed(1);
      toast(`Anti-Backlash auf ${bl.toFixed(1)} gespeichert`);
    } else toast('Fehler beim Speichern');
  }catch(e){ toast('Verbindungsfehler'); }
}

function updateMechRatioPreview(){
  const r = Number(document.getElementById('mechRingTeeth').value) || 110;
  const p = Number(document.getElementById('mechPulleyTeeth').value) || 20;
  if(p > 0){
    document.getElementById('mechRatioPill').textContent = `${(r / p).toFixed(2)}:1`;
  }
}

async function saveMechanics(){
  const btn = document.getElementById('btnSaveMech');
  btn.disabled = true;
  try{
    const res = await api('/api/cal/mechanics', {
      ringTeeth: String(document.getElementById('mechRingTeeth').value),
      pulleyTeeth: String(document.getElementById('mechPulleyTeeth').value),
      unitsPerRev: String(document.getElementById('mechUnitsPerRev').value),
      invertDir: document.getElementById('chkInvertDir').checked ? '1' : '0'
    });
    if(res.ok){
      state.ringTeeth = Number(res.ringTeeth) || 110;
      state.pulleyTeeth = Number(res.pulleyTeeth) || 20;
      state.unitsPerRev = Number(res.unitsPerRev) || 120;
      state.invertDir = !!res.invertDir;
      document.getElementById('chartUnitsPerRev').textContent = String(Math.round(state.unitsPerRev));
      updateMechRatioPreview();
      updateDialUI(state.dialTarget, state.dialCurrent);
      toast(`Mechanik gespeichert (${Number(res.beltRatio).toFixed(2)}:1)`);
      refreshStatus();
    } else {
      toast(res.error === 'motor_moving_or_invalid' ? 'Motor bewegt sich oder ungültig' : ('Fehler: ' + (res.error || 'Speichern fehlgeschlagen')));
    }
  } catch(e){
    toast('Verbindungsfehler');
  } finally {
    btn.disabled = false;
  }
}

async function calZero(){
  if(!confirm('Aktuelle physische Position wirklich dauerhaft als Nullpunkt 0.0 setzen?')) return;
  try{
    await api('/api/zero', {json:'1'});
    toast('Nullpunkt auf 0.0 gesetzt');
    await refreshAll(true);
  }catch(e){ toast('Verbindungsfehler'); }
}

async function toggleHold(on){
  await api('/api/motor/hold', {hold: on ? '1' : '0', json:'1'});
  toast(on ? 'Auto-Hold (3 Min) aktiv' : 'Freilauf aktiv');
  refreshStatus();
}

async function saveGmHost(){
  const host = document.getElementById('gmHost').value.trim();
  if(!host) return;
  await api('/api/gm/config', {host, json:'1'});
  toast(`Verbinde mit ${host}...`);
  setTimeout(()=>refreshAll(true), 1000);
}

async function discoverGm(){
  const btn = document.getElementById('btnDiscover');
  btn.disabled = true; btn.textContent = 'Suche...';
  try{
    const res = await api('/api/gm/discover', {json:'1'});
    if(res.found){
      document.getElementById('gmHost').value = res.host;
      toast(`GaggiMate gefunden: ${res.host}`);
      setTimeout(()=>refreshAll(true), 1200);
    } else {
      toast('Kein GaggiMate im mDNS gefunden');
    }
  } catch(e){
    toast('Suche fehlgeschlagen');
  } finally {
    btn.disabled = false; btn.textContent = 'Suchen';
  }
}

async function toggleSyncToGm(on){
  try{
    await api('/api/gm/config', {syncToGm: on ? '1' : '0', json:'1'});
    toast(on ? 'GM Auto-Sync aktiv' : 'GM Auto-Sync aus');
  }catch(e){ toast('Verbindungsfehler'); }
}

async function saveWifi(){
  const ssid = document.getElementById('wifiSsid').value.trim();
  const pass = document.getElementById('wifiPass').value;
  if(!ssid) return;
  try{
    await api('/api/wifi', {ssid, pass, json:'1'});
    toast('WLAN gespeichert, verbinde...');
  }catch(e){ toast('Verbindungsfehler'); }
}

function formatOtaErr(code){
  const map = {
    no_release_found: 'Noch kein Release für diesen Kanal auf GitHub gefunden.',
    sha256_mismatch: 'SHA-256-Prüfsumme stimmt nicht überein (Abbruch).',
    motor_moving: 'Motor bewegt sich gerade – bitte kurz warten.',
    wifi_offline: 'Keine aktive WLAN-Verbindung.',
    url_untrusted: 'Download-URL aus Manifest nicht vertrauenswürdig.',
    ota_busy: 'Es läuft bereits ein Update oder Check.',
    tls_or_net_error: 'HTTPS-Verbindung zu GitHub fehlgeschlagen.',
    invalid_repo: 'Ungültiges Repo-Format (erwartet owner/repo).',
    invalid_channel: 'Ungültiger Update-Kanal.',
    invalid_esp_image: 'Ungültiges ESP32-Firmware-Image.',
    manifest_invalid_json: 'Release-Manifest (manifest.json) ungültig.',
    manifest_invalid_sha256: 'SHA-256 im Manifest fehlt oder ist ungültig.',
    manifest_invalid_size: 'Ungültige Dateigrösse im Manifest.',
    download_failed: 'Firmware-Download von GitHub abgebrochen.',
    size_mismatch: 'Heruntergeladene Dateigrösse weicht vom Manifest ab.'
  };
  return map[code] || ('Fehler: ' + (code || 'Unbekannt'));
}

function setOtaButtonsDisabled(dis){
  ['btnOtaUpload','btnOtaCheck','btnSaveOtaRepo','otaChannel'].forEach(id => {
    const el = document.getElementById(id);
    if(el) el.disabled = dis;
  });
  const inst = document.getElementById('btnOtaGithubInstall');
  if(inst) inst.disabled = dis || !inst.dataset.ver;
}

function startWaitOnlineLoop(stEl){
  let tries = 0;
  let checking = false;
  const waitOnline = setInterval(async () => {
    if(checking) return;
    if(++tries > 45){
      clearInterval(waitOnline);
      otaUploading = false;
      setOtaButtonsDisabled(false);
      stEl.textContent = 'Neustart dauert länger – bitte Seite neu laden.';
      return;
    }
    checking = true;
    try{
      const ac = new AbortController();
      const tm = setTimeout(()=>ac.abort(), 1800);
      const r = await fetch('/api/status', {signal: ac.signal});
      clearTimeout(tm);
      if(r.ok){
        const s = await r.json();
        if(s && s.firmwareVersion){
          clearInterval(waitOnline);
          location.reload();
        }
      }
    }catch(e){}
    finally{ checking = false; }
  }, 2000);
}

async function saveOtaConfig(){
  const channel = document.getElementById('otaChannel').value;
  const repo = document.getElementById('otaRepo').value.trim();
  const info = document.getElementById('otaGithubInfo');
  const instBtn = document.getElementById('btnOtaGithubInstall');
  try{
    const res = await api('/api/ota/config', {channel, repo});
    if(res.ok){
      document.getElementById('otaChannel').value = res.channel;
      document.getElementById('otaRepo').value = res.repo;
      instBtn.disabled = true;
      instBtn.dataset.ver = '';
      info.textContent = `Kanal "${res.channel}" (${res.repo}) gespeichert. Bereit zur Update-Suche.`;
      toast('Update-Konfiguration gespeichert');
      refreshStatus();
    } else {
      const msg = formatOtaErr(res.error);
      info.textContent = msg;
      toast(msg);
    }
  }catch(e){ toast('Verbindungsfehler'); }
}

async function checkGithubUpdate(){
  const btn = document.getElementById('btnOtaCheck');
  const instBtn = document.getElementById('btnOtaGithubInstall');
  const info = document.getElementById('otaGithubInfo');
  btn.disabled = true;
  instBtn.disabled = true;
  info.textContent = 'Suche auf GitHub nach Releases...';
  try{
    const res = await api('/api/ota/check', {});
    if(res.ok){
      startGithubOtaPoll();
    } else {
      btn.disabled = false;
      const msg = formatOtaErr(res.error);
      info.textContent = msg;
      toast(msg);
    }
  }catch(e){
    btn.disabled = false;
    info.textContent = 'Verbindungsfehler bei Update-Suche';
  }
}

async function installGithubUpdate(){
  const ver = document.getElementById('btnOtaGithubInstall').dataset.ver || 'neu';
  const ch = document.getElementById('otaChannel').value;
  if(!confirm(`Firmware "${ver}" (${ch}) jetzt von GitHub laden und installieren? Das Gerät startet danach neu.`)) return;

  const st = document.getElementById('otaStatus');
  const prog = document.getElementById('otaProg');
  const fill = document.getElementById('otaFill');
  otaUploading = true;
  setOtaButtonsDisabled(true);
  prog.style.display = 'block';
  fill.style.width = '0%';
  st.textContent = 'Starte GitHub-Download...';
  try{
    const res = await api('/api/ota/github/install', {});
    if(res.ok){
      startGithubOtaPoll();
    } else {
      otaUploading = false;
      setOtaButtonsDisabled(false);
      const msg = formatOtaErr(res.error);
      st.textContent = msg;
      toast(msg);
    }
  }catch(e){
    otaUploading = false;
    setOtaButtonsDisabled(false);
    st.textContent = 'Verbindungsfehler beim Starten des Updates';
  }
}

function startGithubOtaPoll(){
  if(otaPollTimer) clearInterval(otaPollTimer);
  const pollOnce = async () => {
    try{
      const s = await api('/api/ota/status');
      const info = document.getElementById('otaGithubInfo');
      const stEl = document.getElementById('otaStatus');
      const prog = document.getElementById('otaProg');
      const fill = document.getElementById('otaFill');
      const chkBtn = document.getElementById('btnOtaCheck');
      const instBtn = document.getElementById('btnOtaGithubInstall');

      if(s.checking){
        info.textContent = `Prüfe ${s.repo} (${s.channel})...`;
        return;
      }
      if(s.installing){
        otaUploading = true;
        setOtaButtonsDisabled(true);
        prog.style.display = 'block';
        fill.style.width = (s.progress || 0) + '%';
        if(s.stage === 'verifying'){
          stEl.textContent = 'Prüfe SHA-256 Signatur & Flash...';
        } else if(s.stage === 'downloading'){
          stEl.textContent = `Lade von GitHub... ${s.progress || 0}%`;
        } else {
          stEl.textContent = 'Bereite GitHub-Update vor...';
        }
        return;
      }

      clearInterval(otaPollTimer);
      otaPollTimer = null;
      chkBtn.disabled = false;

      if(s.stage === 'rebooting'){
        fill.style.width = '100%';
        stEl.textContent = 'Update verifiziert & installiert. Gerät startet neu...';
        toast('GitHub OTA OK, warte auf Neustart...');
        startWaitOnlineLoop(stEl);
        return;
      }

      if(otaUploading){
        otaUploading = false;
        setOtaButtonsDisabled(false);
      }

      if(s.error){
        const msg = formatOtaErr(s.error);
        info.textContent = msg;
        stEl.textContent = msg;
        instBtn.disabled = true;
      instBtn.dataset.ver = '';
        toast(msg);
        return;
      }

      if(s.checked){
        const kb = Math.round((Number(s.latestSize) || 0) / 1024);
        const notes = s.latestNotes ? ` · ${s.latestNotes}` : '';
        if(s.updateAvailable){
          info.textContent = `Update verfügbar (${s.channel}): ${s.latestVersion} (${kb} KB)${notes}`;
          instBtn.disabled = false;
          instBtn.dataset.ver = s.latestVersion || '';
          stEl.textContent = `Bereit zur Installation von ${s.latestVersion} (SHA-256 geprüft).`;
        } else {
          info.textContent = `Aktuell (${s.channel}): ${s.currentVersion} ist auf dem neuesten Stand (${s.latestVersion}).`;
          instBtn.disabled = true;
      instBtn.dataset.ver = '';
          instBtn.dataset.ver = '';
        }
        refreshStatus();
      }
    }catch(e){
      if(otaUploading){
        clearInterval(otaPollTimer);
        otaPollTimer = null;
        const stEl = document.getElementById('otaStatus');
        stEl.textContent = 'Gerät startet neu...';
        startWaitOnlineLoop(stEl);
      }
    }
  };
  pollOnce();
  otaPollTimer = setInterval(pollOnce, 800);
}

function uploadFirmware(){
  const inp = document.getElementById('otaFile');
  const file = inp.files && inp.files[0];
  if(!file){ toast('Bitte zuerst firmware.bin wählen'); return; }
  if(!file.name.toLowerCase().endsWith('.bin')){ toast('Nur .bin-Dateien erlaubt'); return; }
  if(!confirm(`Firmware "${file.name}" jetzt installieren? Das Gerät startet danach neu.`)) return;

  const st = document.getElementById('otaStatus');
  const prog = document.getElementById('otaProg');
  const fill = document.getElementById('otaFill');
  otaUploading = true;
  setOtaButtonsDisabled(true);
  prog.style.display = 'block';
  fill.style.width = '0%';
  st.textContent = 'Übertrage Firmware... 0%';

  const fd = new FormData();
  fd.append('firmware', file, file.name);
  const xhr = new XMLHttpRequest();
  xhr.open('POST', '/api/ota/upload', true);
  xhr.timeout = 120000;
  const resetFail = msg => {
    otaUploading = false;
    setOtaButtonsDisabled(false);
    st.textContent = msg;
    toast('Firmware-Update fehlgeschlagen');
  };
  xhr.upload.onprogress = e => {
    if(e.lengthComputable){
      const pct = Math.min(99, Math.round((e.loaded * 100) / e.total));
      fill.style.width = pct + '%';
      st.textContent = `Übertrage Firmware... ${pct}%`;
    }
  };
  xhr.onload = () => {
    let res = {};
    try{ res = JSON.parse(xhr.responseText || '{}'); }catch(e){}
    if(xhr.status === 200 && res.ok){
      fill.style.width = '100%';
      st.textContent = 'Update installiert. Gerät startet neu...';
      toast('OTA OK, warte auf Neustart...');
      startWaitOnlineLoop(st);
    } else {
      resetFail('Fehler: ' + (res.error || ('HTTP ' + xhr.status)));
    }
  };
  xhr.onerror = () => resetFail('Verbindungsfehler beim Upload');
  xhr.onabort = () => resetFail('Upload abgebrochen');
  xhr.ontimeout = () => resetFail('Zeitüberschreitung beim Upload');
  xhr.send(fd);
}

async function loadScreenPreview(screenName){
  const btn = document.getElementById('btnLoadFb');
  btn.disabled = true; btn.textContent = 'Lade...';
  try{
    if(screenName){
      await fetch(`/api/ui/screen?name=${encodeURIComponent(screenName)}`);
      await new Promise(r=>setTimeout(r, 180));
    }
    const r = await fetch('/api/screen.raw');
    if(!r.ok) throw new Error('HTTP ' + r.status);
    const w = Number(r.headers.get('X-Width')) || 480;
    const h = Number(r.headers.get('X-Height')) || 480;
    const swap = r.headers.get('X-SwapRB') === '1';
    const rot = Number(r.headers.get('X-Rotation')) || 0;
    const u16 = new Uint16Array(await r.arrayBuffer());
    const cv = document.getElementById('fbCanvas');
    cv.width = w; cv.height = h;
    const ctx = cv.getContext('2d');
    const img = ctx.createImageData(w, h);
    const d = img.data;
    for(let ly=0;ly<h;ly++){
      for(let lx=0;lx<w;lx++){
        const srcIdx = (rot === 270) ? ((h - 1 - lx) * w + ly) : (ly * w + lx);
        const px = u16[srcIdx];
        const hi = (px >> 11) & 0x1F;
        const g6 = (px >> 5) & 0x3F;
        const lo = px & 0x1F;
        const r5 = swap ? lo : hi;
        const b5 = swap ? hi : lo;
        const o = (ly * w + lx) * 4;
        d[o] = (r5 << 3) | (r5 >> 2);
        d[o+1] = (g6 << 2) | (g6 >> 4);
        d[o+2] = (b5 << 3) | (b5 >> 2);
        d[o+3] = 255;
      }
    }
    ctx.putImageData(img, 0, 0);
    if(screenName) refreshStatus();
  } catch(e){
    toast('Screenshot fehlgeschlagen');
  } finally {
    btn.disabled = false; btn.textContent = 'Live-Screenshot laden';
  }
}

function renderProfiles(){
  const list = document.getElementById('profileList');
  const arr = profData.profiles||[];
  document.getElementById('beansCountPill').textContent = `${arr.length} / 20`;
  list.innerHTML = arr.map((p, idx) => {
    const isAct = idx === profData.activeIndex;
    const gmLbl = gmLabelById(p.gm);
    return `<div class="pitem ${isAct ? 'active' : ''}">
      <div>
        <div class="pname">${esc(p.name)}
          ${isAct ? '<span class="tag">AKTIV</span>' : ''}
          ${gmLbl ? `<span class="tag tag-gm">GM: ${esc(gmLbl)}</span>` : ''}
        </div>
        ${p.note ? `<div class="pmeta">${esc(p.note)}</div>` : ''}
      </div>
      <div class="pright">
        <div class="pgrind">${Number(p.grind).toFixed(1)}</div>
        ${!isAct ? `<button class="btn-sm" data-action="select" data-id="${esc(p.id)}">Aktivieren</button>` : ''}
        <button class="btn-sec btn-sm" data-action="edit" data-id="${esc(p.id)}">Bearbeiten</button>
      </div>
    </div>`;
  }).join('');
}

document.getElementById('profileList').addEventListener('click', e => {
  const btn = e.target.closest('button[data-action][data-id]');
  if(!btn) return;
  const id = btn.getAttribute('data-id');
  if(btn.getAttribute('data-action') === 'select') selectProfile(id);
  else if(btn.getAttribute('data-action') === 'edit') openModal(id);
});

function openModal(id){
  const sel = document.getElementById('fGm');
  sel.innerHTML = '<option value="">-- Kein GaggiMate-Profil --</option>' +
    (profData.gmProfiles||[]).map(g => `<option value="${esc(g.id)}">${esc(g.label)}</option>`).join('');
  const delBtn = document.getElementById('btnModalDelete');
  if(id){
    const p = (profData.profiles||[]).find(x => x.id === id);
    if(!p) return;
    document.getElementById('modalTitle').textContent = 'Bohne bearbeiten';
    document.getElementById('fId').value = p.id;
    document.getElementById('fName').value = p.name;
    document.getElementById('fGrind').value = Number(p.grind).toFixed(1);
    document.getElementById('fNote').value = p.note || '';
    sel.value = p.gm || '';
    delBtn.style.display = ((profData.profiles||[]).length > 1) ? '' : 'none';
  } else {
    document.getElementById('modalTitle').textContent = 'Neue Bohne anlegen';
    document.getElementById('fId').value = '';
    document.getElementById('fName').value = '';
    document.getElementById('fGrind').value = Number(state.dialTarget).toFixed(1);
    document.getElementById('fNote').value = '';
    sel.value = '';
    delBtn.style.display = 'none';
  }
  document.getElementById('fActivate').checked = true;
  document.getElementById('modalBg').classList.add('open');
}
function closeModal(){document.getElementById('modalBg').classList.remove('open');}

async function submitProfile(e){
  e.preventDefault();
  try{
    const res = await api('/api/profiles/save', {
      id: document.getElementById('fId').value,
      name: document.getElementById('fName').value.trim(),
      grind: document.getElementById('fGrind').value,
      note: document.getElementById('fNote').value.trim(),
      gm: document.getElementById('fGm').value,
      activate: document.getElementById('fActivate').checked ? '1' : '0',
      json: '1'
    });
    if(res.ok){
      closeModal();
      toast('Bohnenprofil gespeichert');
      await refreshAll(true);
    } else {
      toast('Fehler beim Speichern');
    }
  }catch(err){ toast('Verbindungsfehler'); }
}

async function selectProfile(id){
  await api('/api/profiles/select', {id, json:'1'});
  toast('Bohnenprofil aktiviert');
  await refreshAll(true);
}

async function deleteProfile(id, name){
  if(!confirm(`Bohnenprofil "${name}" wirklich löschen?`)) return false;
  await api('/api/profiles/delete', {id, json:'1'});
  toast('Gelöscht');
  await refreshAll(true);
  return true;
}

async function deleteEditingProfile(){
  const id = document.getElementById('fId').value;
  const name = document.getElementById('fName').value;
  if(!id) return;
  if(await deleteProfile(id, name)) closeModal();
}

async function refreshStatus(){
  if(otaUploading) return;
  try{
    state = await api('/api/status');
    document.getElementById('hdrModeTag').textContent = (state.firmwareVersion ? state.firmwareVersion + ' · ' : '') + (state.motorDetected ? 'SERVO42C' : 'SIM');
    const fwPill = document.getElementById('fwVerPill');
    const hasUpd = !!(state.otaUpdateAvailable && state.otaLatestVersion);
    fwPill.textContent = hasUpd ? `${state.firmwareVersion || 'v0.9.6'} -> ${state.otaLatestVersion}` : (state.firmwareVersion || 'v0.9.6');
    fwPill.classList.toggle('upd', hasUpd);

    const dotM = document.getElementById('dotMotor');
    const txtM = document.getElementById('badgeMotor');
    if(!state.motorDetected){
      dotM.className = 'dot warn';
      txtM.textContent = state.standby ? 'SIM · Standby' : 'SIM · Aktiv';
    } else if(state.standby){
      dotM.className = 'dot';
      txtM.textContent = 'Standby (Kalt)';
    } else if(state.motorEnergized){
      dotM.className = 'dot ok';
      txtM.textContent = 'Auto-Hold (Bestromt)';
    } else {
      dotM.className = 'dot cyan';
      txtM.textContent = state.holdTorque ? 'Leerlauf (Kalt)' : 'Freilauf';
    }

    document.getElementById('dotGm').className = 'dot ' + (state.gmConnected ? 'ok' : 'err');
    document.getElementById('badgeGm').textContent = state.gmConnected ? `GM: ${state.gmProfile} · ${Number(state.gmTemp).toFixed(1)}°C` : 'GM: Offline';

    const sbTxt = state.standby ? 'Wecken' : 'Standby';
    document.getElementById('btnStandbyTop').textContent = sbTxt;
    document.getElementById('btnStandbyCard').textContent = sbTxt;
    document.getElementById('dispStatusPill').textContent = `${state.standby ? 'Standby' : 'Aktiv'} · ${state.backlight ?? 80} %`;

    const coilP = document.getElementById('coilPill');
    coilP.textContent = state.motorEnergized ? 'Spulen: Bestromt' : 'Spulen: Kalt';
    coilP.style.color = state.motorEnergized ? 'var(--green)' : 'var(--muted)';

    document.getElementById('gmCountPill').textContent = `${state.gmProfilesCount||0} GM-Profile`;
    document.getElementById('gmStatusLine').textContent = state.gmConnected
      ? `Verbunden mit ${state.gmHost} · Profil: ${state.gmProfile} (${Number(state.gmTemp).toFixed(1)} °C)`
      : `Nicht verbunden (${state.gmHost})`;
    document.getElementById('rawEnc').textContent = state.rawEncoder || 0;
    document.getElementById('calState').textContent = state.calibrated ? 'Ja (NVS)' : 'Nein';
    document.getElementById('chkHold').checked = !!state.holdTorque;
    document.getElementById('chkSyncToGm').checked = !!state.syncToGm;
    document.getElementById('chkInvertDir').checked = state.invertDir !== undefined ? !!state.invertDir : true;
    renderDisplayMode(state.displayMode || 0);

    const ae = document.activeElement ? document.activeElement.id : '';
    const pitch = Number(state.threadPitchMm) || 0.75;
    const maxS = Number(state.maxSetting) || 90;
    const uRev = Number(state.unitsPerRev) || 120;
    if(maxS !== lastMaxScale) updateScaleControls(maxS);
    document.getElementById('chartPitchInfo').textContent = pitch.toFixed(2);
    document.getElementById('chartUnitsPerRev').textContent = String(Math.round(uRev));
    if(ae !== 'pitchMm') document.getElementById('pitchMm').value = pitch.toFixed(2);
    if(ae !== 'maxScale') document.getElementById('maxScale').value = String(Math.round(maxS));
    const mSp = Number(state.motorSpeed) || 10;
    if(ae !== 'motorSpeed'){
      document.getElementById('motorSpeed').value = String(mSp);
      document.getElementById('motorSpeedVal').textContent = String(mSp);
    }
    const bl = Number(state.backlashUnits ?? 0.8);
    if(ae !== 'backlashUnits') document.getElementById('backlashUnits').value = bl.toFixed(1);
    const rT = Number(state.ringTeeth) || 110;
    const pT = Number(state.pulleyTeeth) || 20;
    if(ae !== 'mechRingTeeth') document.getElementById('mechRingTeeth').value = String(Math.round(rT));
    if(ae !== 'mechPulleyTeeth') document.getElementById('mechPulleyTeeth').value = String(Math.round(pT));
    if(ae !== 'mechUnitsPerRev') document.getElementById('mechUnitsPerRev').value = String(Math.round(uRev));
    updateMechRatioPreview();
    if(ae !== 'otaChannel' && state.otaChannel) document.getElementById('otaChannel').value = state.otaChannel;
    if(ae !== 'otaRepo' && state.otaRepo) document.getElementById('otaRepo').value = state.otaRepo;
    if(ae !== 'gmHost' && !document.getElementById('gmHost').value) document.getElementById('gmHost').value = state.gmHost || '';

    document.getElementById('diagIp').textContent = state.ip || '-';
    document.getElementById('diagUptime').textContent = fmtUptime(state.uptimeMs);
    document.getElementById('diagHeap').textContent = `${Math.round((state.freeInternalHeap||0)/1024)} KB`;
    document.getElementById('diagDesync').textContent = String(state.lcdDesyncCount ?? 0);
    document.getElementById('diagEofs').textContent = String(state.lcdLastFrameEofs ?? 0);
    document.getElementById('diagGm').textContent = state.gmConnected ? 'Online' : 'Offline';

    if(!sliding){
      updateDialUI(state.dialTarget, state.dialCurrent);
      document.getElementById('dialSlider').value = state.dialTarget;
      if(ae !== 'manualGrind') document.getElementById('manualGrind').value = Number(state.dialTarget).toFixed(1);
    }

    const profKey = `${state.profilesCount}:${state.activeProfileId}:${state.gmProfilesCount}`;
    if(profKey !== lastProfKey){
      lastProfKey = profKey;
      await refreshProfiles();
    }
  }catch(e){}
}

async function refreshProfiles(){
  try{
    profData = await api('/api/profiles');
    renderProfiles();
    updateActiveGmBadge();
  }catch(e){}
}

async function refreshAll(forceProfiles){
  if(forceProfiles) lastProfKey = '';
  await refreshStatus();
  if(forceProfiles && lastProfKey === '') await refreshProfiles();
}

try{ switchTab(sessionStorage.getItem('cf64v_tab') || 'mill'); }catch(e){}
refreshAll(true);
function isModalOpen(){ return document.getElementById('modalBg').classList.contains('open'); }
setInterval(()=>{ if(!document.hidden && !isModalOpen() && !otaUploading) refreshStatus(); }, 1500);
document.addEventListener('visibilitychange', ()=>{ if(!document.hidden && !isModalOpen() && !otaUploading) refreshStatus(); });
document.addEventListener('keydown', e=>{ if(e.key==='Escape' && isModalOpen()) closeModal(); });
</script>
</body>
</html>
)rawliteral";
