#pragma once
#include <pgmspace.h>

// Auto-generated from web/ by scripts/build_web_ui.py
static const char WEB_UI_HTML[] PROGMEM = R"rawliteral(<!doctype html>
<html lang="en">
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
.badges{display:flex;flex-wrap:wrap;gap:6px;align-items:center}
@media(max-width:560px){
  header{gap:8px}
  .badges{width:100%;justify-content:flex-start}
  .pill{padding:4px 9px;font-size:.76rem}
}
.pill{display:inline-flex;align-items:center;gap:6px;padding:5px 11px;border-radius:999px;font-size:.8rem;font-weight:600;background:var(--card2);border:1px solid var(--border);color:var(--text);white-space:nowrap}
.dot{width:8px;height:8px;border-radius:50%;background:var(--muted);flex:none}
.dot.ok{background:var(--green)}.dot.warn{background:var(--warn)}.dot.err{background:var(--red)}.dot.cyan{background:var(--accent)}
#btnLangToggle{border-color:rgba(44,164,246,.45);color:var(--accent2);min-width:40px;padding:5px 9px}
.tabs{display:grid;grid-template-columns:repeat(3,1fr);gap:6px;background:var(--card);border:1px solid var(--border);border-radius:14px;padding:5px}
.tabbtn{display:flex;align-items:center;justify-content:center;gap:7px;padding:9px 8px;border-radius:10px;border:none;background:transparent;color:var(--muted);font-size:.88rem;font-weight:700;cursor:pointer;transition:all .15s;white-space:nowrap}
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
input[type=range]{width:100%;accent-color:var(--accent);height:26px;cursor:pointer;margin:0}
.step-row{display:grid;grid-template-columns:repeat(4,1fr);gap:7px}
.step-row button{min-height:40px;padding:8px 6px}
.go-row{display:grid;grid-template-columns:1fr auto;gap:8px;align-items:stretch}
.go-row button{min-width:96px}
.inline-row{display:flex;gap:8px;flex-wrap:wrap;align-items:center}
input[type=text],input[type=number],input[type=password],select{
  width:100%;padding:9px 11px;border-radius:10px;border:1px solid var(--border);background:var(--card2);color:var(--text);font-size:.93rem;transition:border-color .15s,box-shadow .15s
}
input[type=text]:focus,input[type=number]:focus,input[type=password]:focus,select:focus{
  border-color:var(--accent);box-shadow:0 0 0 2px rgba(44,164,246,.22);outline:none
}
button{
  border:none;border-radius:10px;padding:9px 14px;font-size:.88rem;font-weight:700;cursor:pointer;
  background:var(--accent);color:#08131e;transition:opacity .15s,background .15s,border-color .15s;white-space:nowrap
}
button:hover:not(:disabled){opacity:.92}
button:disabled{background:#1e334a;color:#7ca2c4;border:1px solid #28425e;opacity:.75;cursor:not-allowed}
.btn-sec{background:var(--card2);color:var(--text);border:1px solid var(--border)}
.btn-sec:disabled{background:#182334;color:#64748b;border-color:#243247;opacity:.75;cursor:not-allowed}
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
.cal-block{padding:12px;border-radius:12px;background:var(--card2);border:1px solid var(--border);display:grid;gap:8px}
.cal-block-head{display:flex;justify-content:space-between;align-items:center;gap:10px;font-size:.86rem}
.cal-grid{display:grid;grid-template-columns:repeat(3,1fr);gap:10px}
@media(max-width:540px){.cal-grid{grid-template-columns:1fr}}
.mech-grid{display:grid;grid-template-columns:repeat(3,1fr);gap:8px}
@media(max-width:520px){.mech-grid{grid-template-columns:1fr}}
.gm-row{display:grid;grid-template-columns:1fr auto auto;gap:8px;align-items:stretch}
@media(max-width:520px){
  .gm-row{grid-template-columns:1fr 1fr}
  .gm-row input{grid-column:1 / -1}
}
.wifi-row{display:grid;grid-template-columns:1fr 1fr auto;gap:8px;align-items:stretch}
@media(max-width:520px){.wifi-row{grid-template-columns:1fr}}
.repo-row{display:grid;grid-template-columns:1fr auto;gap:8px;align-items:stretch}
.modal-dial-row{display:grid;grid-template-columns:1fr auto;gap:8px;align-items:stretch}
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
.method-tags{display:flex;flex-wrap:wrap;gap:6px;margin-top:12px;padding-top:12px;border-top:1px solid var(--border)}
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
.fb-wrap{position:relative;width:216px;height:216px;border-radius:50%;overflow:hidden;border:2px solid var(--border);background:radial-gradient(circle at 50% 35%,#132033 0%,#070b12 100%);flex:none}
#fbCanvas{width:100%;height:100%;display:block;border:none;border-radius:0;background:transparent}
.fb-placeholder{position:absolute;inset:0;display:flex;flex-direction:column;align-items:center;justify-content:center;gap:6px;text-align:center;padding:24px;color:var(--muted);font-size:.78rem;pointer-events:none}
.fb-placeholder svg{width:32px;height:32px;opacity:.6;color:var(--accent)}
.fb-placeholder b{color:var(--text);font-size:.84rem;font-weight:700}
.scr-btns{display:grid;grid-template-columns:repeat(auto-fit,minmax(100px,1fr));gap:6px}
.diag-grid{display:grid;grid-template-columns:repeat(3,1fr);gap:8px;margin-top:10px}
@media(max-width:500px){.diag-grid{grid-template-columns:repeat(2,1fr)}}
.diag-box{padding:8px 10px;border-radius:10px;background:var(--card2);border:1px solid var(--border)}
.diag-box small{display:block;font-size:.72rem;color:var(--muted)}
.diag-box b{font-size:.88rem}
.prog-wrap{width:100%;height:10px;border-radius:999px;background:#0f172a;border:1px solid var(--border);overflow:hidden;display:none}
.prog-fill{height:100%;width:0%;background:linear-gradient(90deg,var(--accent),var(--green));transition:width .15s}
.ota-grid{display:grid;grid-template-columns:1fr 1.3fr;gap:10px;align-items:end}
@media(max-width:560px){.ota-grid{grid-template-columns:1fr}}
.ota-box{padding:10px 12px;border-radius:12px;background:var(--card2);border:1px solid var(--border);display:grid;gap:8px}
.ota-divider{border-top:1px solid var(--border);padding-top:10px;margin-top:4px;font-size:.78rem;color:var(--muted);font-weight:700}
.sr-file{position:absolute;width:1px;height:1px;opacity:0;pointer-events:none}
.file-picker{display:flex;align-items:center;gap:10px;padding:8px 10px;border-radius:11px;background:var(--card2);border:1px dashed var(--border);cursor:pointer;transition:border-color .15s}
.file-picker:hover{border-color:var(--accent)}
.file-btn{padding:6px 11px;border-radius:8px;background:#1a2d44;color:var(--accent2);border:1px solid #2b4b6e;font-size:.8rem;font-weight:700;white-space:nowrap;flex:none}
.file-name{font-size:.83rem;color:var(--muted);overflow:hidden;text-overflow:ellipsis;white-space:nowrap;min-width:0}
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
      <button class="btn-sec btn-sm" id="btnLangToggle" onclick="toggleLanguage()" title="Switch language (EN / DE)" data-i18n-title="langToggleTitle">EN</button>
      <button class="btn-sec btn-sm" id="btnStandbyTop" onclick="toggleStandbyHeader()">Standby</button>
    </div>
  </header>

  <nav class="tabs" aria-label="Sections" data-i18n-aria="navSections">
    <button class="tabbtn on" id="tabBtn-mill" onclick="switchTab('mill')">
      <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.9" stroke-linecap="round" stroke-linejoin="round"><path d="M7.5 18.5A8 8 0 1 1 16.5 18.5"/><circle cx="12" cy="12" r="2.2"/><path d="M12 12l4-4"/></svg>
      <span data-i18n="tabGrinder">Grinder</span>
    </button>
    <button class="tabbtn" id="tabBtn-beans" onclick="switchTab('beans')">
      <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.9" stroke-linecap="round" stroke-linejoin="round"><ellipse cx="12" cy="12" rx="8.5" ry="5.8" transform="rotate(-38 12 12)"/><path d="M6.5 17.5c2.2-3 4.2-2.2 5.5-5.5s3.3-2.5 5.5-5.5"/></svg>
      <span data-i18n="tabBeans">Beans</span>
    </button>
    <button class="tabbtn" id="tabBtn-settings" onclick="switchTab('settings')">
      <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.9" stroke-linecap="round" stroke-linejoin="round"><line x1="4" y1="7" x2="20" y2="7"/><line x1="4" y1="12" x2="20" y2="12"/><line x1="4" y1="17" x2="20" y2="17"/><circle cx="9" cy="7" r="2" fill="var(--bg)"/><circle cx="16" cy="12" r="2" fill="var(--bg)"/><circle cx="11" cy="17" r="2" fill="var(--bg)"/></svg>
      <span data-i18n="tabSettings">Settings</span>
    </button>
  </nav>

  <!-- TAB 1: GRINDER -->
  <div id="tab-mill" class="tabpanel on">
    <section class="card">
      <div class="dial-grid">
        <div class="dial-svg" onclick="cycleDisplayMode()" title="Tap to cycle primary readout" data-i18n-title="dialCycleTitle">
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
            <div class="dial-sub" id="dialSub">Particle ~249 µm</div>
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
          <div class="go-row">
            <input type="number" id="manualGrind" min="0" max="90" step="0.1" value="14.0" onkeydown="if(event.key==='Enter')moveTo(this.value)">
            <button onclick="moveTo(document.getElementById('manualGrind').value)" data-i18n="btnGo">Go</button>
          </div>
          <div class="bean-bar">
            <div style="display:flex;align-items:center;gap:7px;min-width:0;flex-wrap:wrap">
              <div class="bean-bar-name" id="activeBeanBar">Bean: -</div>
              <span class="tag tag-gm" id="activeBeanGm" style="display:none"></span>
            </div>
            <div class="bean-bar-acts">
              <button class="btn-sec btn-sm" id="btnQuickSave" onclick="saveCurrentToBean()" data-i18n="btnSave">Save</button>
              <button class="btn-sec btn-sm" onclick="switchTab('beans')" data-i18n="tabBeans">Beans</button>
            </div>
          </div>
          <div>
            <div class="hint" style="margin-bottom:4px" data-i18n="lblPrimaryMode">Display primary readout</div>
            <div class="seg">
              <button id="dm0" class="active" onclick="setDisplayMode(0)" data-i18n="modeScale">Scale</button>
              <button id="dm1" onclick="setDisplayMode(1)" data-i18n="modeGap">Burr Gap</button>
              <button id="dm2" onclick="setDisplayMode(2)" data-i18n="modeParticle">Particle</button>
            </div>
          </div>
        </div>
      </div>
      <div class="method-tags" id="methodTags"></div>
    </section>

    <section class="card">
      <details>
        <summary><span data-i18n="chartSummary">Grind Size Chart &amp; Burr Gap</span> <span>&#9662;</span></summary>
        <div class="hint" style="margin-top:8px"><b data-i18n="chartGapTitle">Burr Gap:</b> <span data-i18n="chartGapDesc">physical burr clearance from zero point</span> <b>CAL 0</b> (<code>Dial × Pitch × 1000 / <span id="chartUnitsPerRev">120</span></code>, <span data-i18n="chartCurrent">currently</span> <span id="chartPitchInfo">0.75</span> <span data-i18n="chartMmRev">mm/rev</span>).<br><b data-i18n="chartPartTitle">Particle size:</b> <span data-i18n="chartApprox">approx.</span> <code>135–<span id="chartMaxParticle">870</span> µm</code> <span data-i18n="chartOverScale">across scale 0–</span><span id="chartMaxScale">90</span> <span data-i18n="chartRefSuffix">(reference chart):</span></div>
        <table class="gtable">
          <thead><tr><th data-i18n="thMethod">Brew Method</th><th data-i18n="thScale">Scale</th><th data-i18n="thParticle">Particle (µm)</th><th style="text-align:right" data-i18n="thMid">Mid</th></tr></thead>
          <tbody id="grindTableBody"></tbody>
        </table>
      </details>
    </section>
  </div>

  <!-- TAB 2: BEANS -->
  <div id="tab-beans" class="tabpanel">
    <section class="card">
      <div class="card-head">
        <div class="inline-row">
          <h2 data-i18n="beansHeading">Bean Profiles</h2>
          <span class="pill" id="beansCountPill">0 / 20</span>
        </div>
        <button onclick="openModal()" data-i18n="btnNewBean">+ New Bean</button>
      </div>
      <div class="plist" id="profileList"></div>
    </section>
  </div>

  <!-- TAB 3: SETTINGS -->
  <div id="tab-settings" class="tabpanel">
    <section class="card">
      <div class="card-head">
        <h2 data-i18n="secMotorCal">Motor &amp; Calibration</h2>
        <span class="pill" id="coilPill">Coils: -</span>
      </div>
      <div style="display:grid;gap:12px">
        <label class="sw-row">
          <div class="sw-txt">
            <b data-i18n="lblHoldTitle">Auto-Hold (holding torque for 3 min)</b>
            <small data-i18n="lblHoldDesc">Releases automatically in standby; disabled = freewheel</small>
          </div>
          <div class="sw">
            <input type="checkbox" id="chkHold" onchange="toggleHold(this.checked)">
            <span class="sw-track"></span>
          </div>
        </label>
        <div class="cal-block">
          <div class="cal-block-head">
            <label for="motorSpeed" style="font-weight:700" data-i18n="lblMotorSpeed">Motor Speed (1–40)</label>
            <span class="pill" id="motorSpeedVal">10</span>
          </div>
          <input type="range" id="motorSpeed" min="1" max="40" step="1" value="10" oninput="document.getElementById('motorSpeedVal').textContent=this.value" onchange="saveMotorSpeed()">
          <div class="hint" data-i18n="hintMotorSpeed">Lower values are quieter with more torque on the burr thread (recommended 8–15).</div>
        </div>
        <div class="cal-block">
          <div class="cal-grid">
            <div class="field" style="margin-bottom:0">
              <label for="backlashUnits" data-i18n="lblBacklash">Anti-Backlash (0.0–3.0)</label>
              <input type="number" id="backlashUnits" min="0.0" max="3.0" step="0.1" value="0.8">
            </div>
            <div class="field" style="margin-bottom:0">
              <label for="pitchMm" data-i18n="lblPitch">Thread Pitch (mm/rev)</label>
              <input type="number" id="pitchMm" min="0.30" max="2.00" step="0.05" value="0.75">
            </div>
            <div class="field" style="margin-bottom:0">
              <label for="maxScale" data-i18n="lblMaxScale">Max. Scale (90–180)</label>
              <input type="number" id="maxScale" min="90" max="180" step="5" value="90">
            </div>
          </div>
          <div class="inline-row" style="justify-content:space-between">
            <div class="hint" style="flex:1;min-width:200px" data-i18n="hintCalGroup">Anti-backlash takes up thread play (0.0 = off). Only raise Max. Scale above 90 after checking travel by hand.</div>
            <button class="btn-sec" id="btnSaveCalGroup" onclick="saveMotorCalGroup()" data-i18n="btnSaveCalGroup">Save settings</button>
          </div>
        </div>
        <div style="border-top:1px solid var(--border);padding-top:12px">
          <div style="font-weight:700;font-size:.92rem;margin-bottom:4px" data-i18n="lblCalZeroTitle">Zero Point Calibration (CAL 0)</div>
          <div class="hint" style="margin-bottom:8px"><span data-i18n="lblCalZeroDesc">Stores the current physical position as 0.0 in NVS. Encoder:</span> <span id="rawEnc">0</span> | <span data-i18n="lblCalibrated">Calibrated:</span> <span id="calState">-</span></div>
          <button class="btn-danger" onclick="calZero()" data-i18n="btnCalZero">CAL 0 (Set current position to 0.0)</button>
        </div>
      </div>
    </section>

    <section class="card">
      <details id="detMech">
        <summary><span data-i18n="secMech">Grinder Mechanics (Universal)</span><span class="inline-row" style="gap:8px"><span class="pill" id="mechRatioPill">5.50:1</span><span>&#9662;</span></span></summary>
        <div style="display:grid;gap:12px;margin-top:12px">
          <div class="mech-grid">
            <div class="field" style="margin-bottom:0">
              <label for="mechRingTeeth" data-i18n="lblRingTeeth">Ring Teeth (20–300)</label>
              <input type="number" id="mechRingTeeth" min="20" max="300" step="1" value="110" oninput="updateMechRatioPreview()">
            </div>
            <div class="field" style="margin-bottom:0">
              <label for="mechPulleyTeeth" data-i18n="lblPulleyTeeth">Pulley Teeth (10–80)</label>
              <input type="number" id="mechPulleyTeeth" min="10" max="80" step="1" value="20" oninput="updateMechRatioPreview()">
            </div>
            <div class="field" style="margin-bottom:0">
              <label for="mechUnitsPerRev" data-i18n="lblUnitsPerRev">Scale / 360° (10–360)</label>
              <input type="number" id="mechUnitsPerRev" min="10" max="360" step="1" value="120">
            </div>
          </div>
          <label class="sw-row">
            <div class="sw-txt">
              <b data-i18n="lblInvertDir">Invert motor direction</b>
              <small data-i18n="hintInvertDir">On = CCW coarser (+) / CW finer (-)</small>
            </div>
            <div class="sw">
              <input type="checkbox" id="chkInvertDir" checked>
              <span class="sw-track"></span>
            </div>
          </label>
          <div class="inline-row" style="justify-content:space-between">
            <div class="hint" data-i18n="hintMechSave">Current grind setting is preserved; zero offset adjusts automatically.</div>
            <button class="btn-sec" id="btnSaveMech" onclick="saveMechanics()" data-i18n="btnSaveMech">Save mechanics</button>
          </div>
        </div>
      </details>
    </section>

    <section class="card">
      <details id="detDisplayPrev">
        <summary><span data-i18n="secDisplayPrev">Display &amp; Live Preview</span><span class="inline-row" style="gap:8px"><span class="pill" id="dispStatusPill">Active · 80 %</span><span>&#9662;</span></span></summary>
        <div class="prev-grid" style="margin-top:12px">
          <div class="fb-wrap">
            <canvas id="fbCanvas" width="480" height="480"></canvas>
            <div class="fb-placeholder" id="fbPlaceholder">
              <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.7" stroke-linecap="round" stroke-linejoin="round"><circle cx="12" cy="12" r="9"/><path d="M9.5 9.5a3.5 3.5 0 0 1 5 0"/><circle cx="12" cy="14" r="1.2"/></svg>
              <b data-i18n="fbPlaceholderTitle">Live Preview</b>
              <span data-i18n="fbPlaceholderSub">Tap "Load live screenshot"</span>
            </div>
          </div>
          <div style="display:grid;gap:10px;width:100%">
            <div class="inline-row">
              <button id="btnLoadFb" onclick="loadScreenPreview()" data-i18n="btnLoadFb">Load live screenshot</button>
              <button class="btn-sec" id="btnStandbyCard" onclick="toggleStandbyHeader()">Standby</button>
            </div>
            <div class="hint" data-i18n="hintScreenSwitch">Switch screen on CrowPanel &amp; capture:</div>
            <div class="scr-btns">
              <button class="btn-sec btn-sm" onclick="loadScreenPreview('main')">Main</button>
              <button class="btn-sec btn-sm" onclick="loadScreenPreview('setup')">Setup</button>
              <button class="btn-sec btn-sm" onclick="loadScreenPreview('gm')">GM</button>
              <button class="btn-sec btn-sm" onclick="loadScreenPreview('cal')" data-i18n="scrCal">Calibrate</button>
              <button class="btn-sec btn-sm" onclick="loadScreenPreview('info')">QR / Info</button>
              <button class="btn-sec btn-sm" onclick="loadScreenPreview('profiles')" data-i18n="tabBeans">Beans</button>
              <button class="btn-sec btn-sm" onclick="loadScreenPreview('standby')">Standby</button>
            </div>
          </div>
        </div>
      </details>
    </section>

    <section class="card">
      <details id="detGmConn">
        <summary><span data-i18n="secGmConn">GaggiMate Connection</span><span class="inline-row" style="gap:8px"><span class="pill" id="gmCountPill">0 GM Profiles</span><span>&#9662;</span></span></summary>
        <div style="margin-top:12px">
          <div class="hint" id="gmStatusLine" style="margin-bottom:10px">Status: -</div>
          <div class="field">
            <label for="gmHost" data-i18n="lblGmHost">GaggiMate IP / Hostname</label>
            <div class="gm-row">
              <input type="text" id="gmHost" placeholder="e.g. gaggimate.local" data-i18n-ph="phGmHost">
              <button onclick="saveGmHost()" data-i18n="btnConnect">Connect</button>
              <button class="btn-sec" id="btnDiscover" onclick="discoverGm()" data-i18n="btnDiscover">Discover</button>
            </div>
          </div>
          <label class="sw-row">
            <div class="sw-txt">
              <b data-i18n="lblGmSync">GM Auto-Sync on bean change</b>
              <small data-i18n="hintGmSync">Automatically selects the linked GaggiMate profile</small>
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
        <summary><span data-i18n="secOta">Firmware Update (OTA)</span><span class="inline-row" style="gap:8px"><span class="pill" id="fwVerPill">v0.9.8</span><span>&#9662;</span></span></summary>
        <div style="display:grid;gap:10px;margin-top:12px">
          <div class="ota-grid">
            <div class="field" style="margin-bottom:0">
              <label for="otaChannel" data-i18n="lblOtaChannel">Update Channel</label>
              <select id="otaChannel" onchange="saveOtaConfig()">
                <option value="stable" data-i18n="optStable">Stable (Recommended)</option>
                <option value="nightly" data-i18n="optNightly">Nightly (Development)</option>
              </select>
            </div>
            <div class="field" style="margin-bottom:0">
              <label for="otaRepo"><span data-i18n="lblOtaRepo">GitHub Repository</span> (<code>owner/repo</code>)</label>
              <div class="repo-row">
                <input type="text" id="otaRepo" placeholder="MrPsyco/GrindControl">
                <button class="btn-sec" id="btnSaveOtaRepo" onclick="saveOtaConfig()" data-i18n="btnSave">Save</button>
              </div>
            </div>
          </div>
          <div class="inline-row">
            <button class="btn-sec" id="btnOtaCheck" onclick="checkGithubUpdate()" data-i18n="btnOtaCheck">Check for updates</button>
            <button id="btnOtaGithubInstall" onclick="installGithubUpdate()" disabled data-i18n="btnOtaInstall">Install update</button>
          </div>
          <div class="ota-box">
            <div class="hint" id="otaGithubInfo" data-i18n="otaInfoInit">Select a channel and check for updates.</div>
            <div class="prog-wrap" id="otaProg"><div class="prog-fill" id="otaFill"></div></div>
            <span class="hint" id="otaStatus" data-i18n="otaReady">Ready · Current position is saved to NVS before every update.</span>
          </div>
          <div class="ota-divider" data-i18n="otaManualHeader">Manual fallback (local file)</div>
          <div class="field" style="margin-bottom:0">
            <label for="otaFile"><span data-i18n="lblOtaFile">Firmware file</span> (<code>firmware.bin</code>)</label>
            <div style="position:relative">
              <input type="file" id="otaFile" accept=".bin" class="sr-file" onchange="onOtaFileChange(this)">
              <label for="otaFile" class="file-picker">
                <span class="file-btn" data-i18n="btnChooseBin">Choose .bin file</span>
                <span class="file-name" id="otaFileName" data-i18n="noFileSelected">No file selected</span>
              </label>
            </div>
          </div>
          <div class="inline-row">
            <button class="btn-sec" id="btnOtaUpload" onclick="uploadFirmware()" data-i18n="btnOtaUpload">Install local .bin</button>
          </div>
        </div>
      </details>
    </section>

    <section class="card">
      <details id="detWifiDiag">
        <summary><span data-i18n="secWifiDiag">WiFi &amp; System Diagnostics</span><span class="inline-row" style="gap:8px"><span class="pill" id="wifiSsidPill">-</span><span>&#9662;</span></span></summary>
        <div style="margin-top:12px">
          <div class="hint" id="wifiStatusLine" style="margin-bottom:10px">Status: -</div>
          <div style="font-weight:700;font-size:.9rem;margin-bottom:6px" data-i18n="lblWifiCreds">WiFi credentials</div>
          <div class="wifi-row">
            <input type="text" id="wifiSsid" placeholder="WiFi SSID" data-i18n-ph="phWifiSsid">
            <input type="password" id="wifiPass" placeholder="New password" data-i18n-ph="phWifiPass">
            <button class="btn-sec" onclick="saveWifi()" data-i18n="btnSave">Save</button>
          </div>
          <div class="diag-grid">
            <div class="diag-box"><small data-i18n="diagIpLbl">IP Address</small><b id="diagIp">-</b></div>
            <div class="diag-box"><small data-i18n="diagUptimeLbl">Uptime</small><b id="diagUptime">-</b></div>
            <div class="diag-box"><small data-i18n="diagHeapLbl">Internal Heap</small><b id="diagHeap">-</b></div>
            <div class="diag-box"><small data-i18n="diagDesyncLbl">LCD Desyncs</small><b id="diagDesync">-</b></div>
            <div class="diag-box"><small data-i18n="diagEofsLbl">LCD Frame EOFs</small><b id="diagEofs">-</b></div>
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
      <h2 id="modalTitle">Add Bean</h2>
      <button type="button" class="btn-sec btn-sm" onclick="closeModal()">&#10005;</button>
    </div>
    <form onsubmit="submitProfile(event)">
      <input type="hidden" id="fId">
      <div class="field">
        <label for="fName" data-i18n="lblBeanName">Bean name</label>
        <input type="text" id="fName" maxlength="24" required placeholder="e.g. House Espresso" data-i18n-ph="phBeanName">
      </div>
      <div class="field">
        <label for="fGrind"><span data-i18n="lblGrindSetting">Grind setting</span> (0.0 – <span id="modalMaxScale">90</span>.0)</label>
        <div class="modal-dial-row">
          <input type="number" id="fGrind" min="0" max="90" step="0.1" required>
          <button type="button" class="btn-sec btn-sm" id="btnUseCurrentDial" onclick="document.getElementById('fGrind').value=Number(state.dialTarget).toFixed(1)" data-i18n="btnUseCurrentDial">Use current</button>
        </div>
      </div>
      <div class="field">
        <label for="fNote" data-i18n="lblNote">Note (optional)</label>
        <input type="text" id="fNote" maxlength="32" placeholder="e.g. Dark / 18g in -> 32g out" data-i18n-ph="phNote">
      </div>
      <div class="field">
        <label for="fGm" data-i18n="lblLinkedGm">Linked GaggiMate profile</label>
        <select id="fGm"></select>
        <div class="hint" data-i18n="hintLinkedGm">Multiple beans can share the same GaggiMate profile.</div>
      </div>
      <label class="chk-inline">
        <input type="checkbox" id="fActivate" checked>
        <span data-i18n="lblActivateNow">Activate immediately &amp; move to grind setting</span>
      </label>
      <div class="inline-row" style="margin-top:14px;justify-content:space-between">
        <button type="button" class="btn-danger-out" id="btnModalDelete" style="display:none" onclick="deleteEditingProfile()" data-i18n="btnDelete">Delete</button>
        <div class="inline-row" style="margin-left:auto">
          <button type="button" class="btn-sec" onclick="closeModal()" data-i18n="btnCancel">Cancel</button>
          <button type="submit" data-i18n="btnSave">Save</button>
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
  wifiSsid:'', wifiRssi:0, wifiMode:'',
  gmConnected:false, gmProfilesCount:0, profilesCount:0, firmwareVersion:'v0.9.8',
  language:'en',
  otaChannel:'stable', otaRepo:'MrPsyco/GrindControl', otaUpdateAvailable:false, otaLatestVersion:''
};
let currentLang = 'en';
let profData = {activeIndex:0, profiles:[], gmProfiles:[]};
let sliding = false;
let otaUploading = false;
let otaPollTimer = null;
let lastChartKey = '';
let lastProfKey = '';
let lastMaxScale = 90;

const I18N = {
  en: {
    langToggleTitle:'Switch language (EN / DE)',
    navSections:'Sections',
    tabGrinder:'Grinder',
    tabBeans:'Beans',
    tabSettings:'Settings',
    dialCycleTitle:'Tap to cycle primary readout',
    btnGo:'Go',
    btnSave:'Save',
    lblPrimaryMode:'Display primary readout',
    modeScale:'Scale',
    modeGap:'Burr Gap',
    modeParticle:'Particle',
    chartSummary:'Grind Size Chart & Burr Gap',
    chartGapTitle:'Burr Gap:',
    chartGapDesc:'physical burr clearance from zero point',
    chartCurrent:'currently',
    chartMmRev:'mm/rev',
    chartPartTitle:'Particle size:',
    chartApprox:'approx.',
    chartOverScale:'across scale 0–',
    chartRefSuffix:'(reference chart):',
    thMethod:'Brew Method',
    thScale:'Scale',
    thParticle:'Particle (µm)',
    thMid:'Mid',
    beansHeading:'Bean Profiles',
    btnNewBean:'+ New Bean',
    secMotorCal:'Motor & Calibration',
    lblHoldTitle:'Auto-Hold (holding torque for 3 min)',
    lblHoldDesc:'Releases automatically in standby; disabled = freewheel',
    lblMotorSpeed:'Motor Speed (1–40)',
    hintMotorSpeed:'Lower values are quieter with more torque on the burr thread (recommended 8–15). Saves automatically on release.',
    lblBacklash:'Anti-Backlash (0.0–3.0)',
    hintBacklash:'Overshoots coarser then returns finer to take up thread play (0.0 = off, recommended 0.5–1.0).',
    lblPitch:'Thread Pitch (mm/rev)',
    lblMaxScale:'Max. Scale (90–180)',
    hintMaxScale:'Scale 0–90 = 270° (~870 µm). Only raise above 90 after checking safe mechanical travel by hand.',
    hintCalGroup:'Anti-backlash takes up thread play (0.0 = off). Only raise Max. Scale above 90 after checking travel by hand.',
    btnSaveCalGroup:'Save settings',
    calGroupSaved:'Settings saved',
    lblCalZeroTitle:'Zero Point Calibration (CAL 0)',
    lblCalZeroDesc:'Stores the current physical position as 0.0 in NVS. Encoder:',
    lblCalibrated:'Calibrated:',
    btnCalZero:'CAL 0 (Set current position to 0.0)',
    secMech:'Grinder Mechanics (Universal)',
    lblRingTeeth:'Ring Teeth (20–300)',
    lblPulleyTeeth:'Pulley Teeth (10–80)',
    lblUnitsPerRev:'Scale / 360° (10–360)',
    lblInvertDir:'Invert motor direction',
    hintInvertDir:'On = CCW coarser (+) / CW finer (-)',
    hintMechSave:'Current grind setting is preserved; zero offset adjusts automatically.',
    btnSaveMech:'Save mechanics',
    secDisplayPrev:'Display & Live Preview',
    btnLoadFb:'Load live screenshot',
    fbPlaceholderTitle:'Live Preview',
    fbPlaceholderSub:'Tap "Load live screenshot"',
    loading:'Loading...',
    hintScreenSwitch:'Switch screen on CrowPanel & capture:',
    scrCal:'Calibrate',
    secGmConn:'GaggiMate Connection',
    lblGmHost:'GaggiMate IP / Hostname',
    phGmHost:'e.g. gaggimate.local',
    btnConnect:'Connect',
    btnDiscover:'Discover',
    btnSearching:'Searching...',
    lblGmSync:'GM Auto-Sync on bean change',
    hintGmSync:'Automatically selects the linked GaggiMate profile',
    secOta:'Firmware Update (OTA)',
    lblOtaChannel:'Update Channel',
    optStable:'Stable (Recommended)',
    optNightly:'Nightly (Development)',
    lblOtaRepo:'GitHub Repository',
    btnOtaCheck:'Check for updates',
    btnOtaInstall:'Install update',
    otaInfoInit:'Select a channel and check for updates.',
    otaReady:'Ready · Current position is saved to NVS before every update.',
    otaManualHeader:'Manual fallback (local file)',
    lblOtaFile:'Firmware file',
    btnChooseBin:'Choose .bin file',
    noFileSelected:'No file selected',
    btnOtaUpload:'Install local .bin',
    secWifiDiag:'WiFi & System Diagnostics',
    lblWifiCreds:'WiFi credentials',
    phWifiSsid:'WiFi SSID',
    phWifiPass:'New password',
    diagIpLbl:'IP Address',
    diagUptimeLbl:'Uptime',
    diagHeapLbl:'Internal Heap',
    diagDesyncLbl:'LCD Desyncs',
    diagEofsLbl:'LCD Frame EOFs',
    lblBeanName:'Bean name',
    phBeanName:'e.g. House Espresso',
    lblGrindSetting:'Grind setting',
    btnUseCurrentDial:'Use current',
    lblNote:'Note (optional)',
    phNote:'e.g. Dark / 18g in -> 32g out',
    lblLinkedGm:'Linked GaggiMate profile',
    hintLinkedGm:'Multiple beans can share the same GaggiMate profile.',
    lblActivateNow:'Activate immediately & move to grind setting',
    btnDelete:'Delete',
    btnCancel:'Cancel',
    noProfile:'No profile',
    outOfRange:'Out of range',
    lblParticle:'Particle',
    lblScale:'Scale',
    lblActual:'Actual',
    movingTo:'Moving to {v}',
    connErr:'Connection error',
    dispModeSaved:'Display readout updated',
    beanGrindSaved:'Grind setting saved to active bean',
    standbyOn:'Display in standby (motor released)',
    standbyOff:'Display woken up',
    pitchSaved:'Thread pitch saved',
    saveErr:'Error saving',
    maxScaleSaved:'Max. scale saved to {v}',
    motorSpeedSaved:'Motor speed saved to {v}',
    backlashSaved:'Anti-backlash saved to {v}',
    mechSaved:'Mechanics saved ({v}:1)',
    mechErrMoving:'Motor is moving or invalid values',
    errPrefix:'Error: ',
    confirmZero:'Set the current physical position permanently as zero point 0.0?',
    zeroSaved:'Zero point set to 0.0',
    holdOnToast:'Auto-Hold (3 min) enabled',
    holdOffToast:'Freewheel enabled',
    connectingTo:'Connecting to {v}...',
    gmFound:'GaggiMate found: {v}',
    gmNotFound:'No GaggiMate found via mDNS',
    gmSearchErr:'Discovery failed',
    gmSyncOn:'GM Auto-Sync enabled',
    gmSyncOff:'GM Auto-Sync disabled',
    wifiSaved:'WiFi saved, connecting...',
    otaConfigSaved:'Channel "{ch}" ({repo}) saved. Ready to check for updates.',
    otaConfigToast:'Update settings saved',
    otaCheckingGithub:'Checking GitHub for releases...',
    otaCheckErr:'Connection error while checking updates',
    confirmGithubOta:'Download and install firmware "{ver}" ({ch}) from GitHub? The device will reboot.',
    otaStarting:'Starting GitHub download...',
    otaStartErr:'Connection error while starting update',
    otaCheckingRepo:'Checking {repo} ({ch})...',
    otaVerifying:'Verifying SHA-256 checksum & flash...',
    otaDownloading:'Downloading from GitHub... {p}%',
    otaPreparing:'Preparing GitHub update...',
    otaRebootWait:'Update verified & installed. Rebooting...',
    otaRebootToast:'GitHub OTA OK, waiting for reboot...',
    otaRebootSlow:'Reboot is taking longer than expected. Please reload the page.',
    otaRebootingShort:'Device is rebooting...',
    otaAvail:'Update available ({ch}): {ver} ({kb} KB){notes}',
    otaReadyInstall:'Ready to install {ver} (SHA-256 verified).',
    otaUpToDate:'Up to date ({ch}): {cur} matches latest ({lat}).',
    otaPickBin:'Please select firmware.bin first',
    otaOnlyBin:'Only .bin files are allowed',
    confirmLocalOta:'Install firmware "{name}" now? The device will reboot.',
    otaUploadingPct:'Uploading firmware... {p}%',
    otaLocalDone:'Update installed. Rebooting...',
    otaLocalToast:'OTA OK, waiting for reboot...',
    otaFailedToast:'Firmware update failed',
    otaUploadNetErr:'Connection error during upload',
    otaUploadAbort:'Upload aborted',
    otaUploadTimeout:'Upload timed out',
    shotErr:'Screenshot failed',
    tagActive:'ACTIVE',
    btnActivate:'Activate',
    btnEdit:'Edit',
    noGmOption:'-- No GaggiMate profile --',
    modalEditTitle:'Edit Bean',
    modalNewTitle:'New Bean',
    beanSaved:'Bean profile saved',
    beanActivated:'Bean profile activated',
    confirmDelete:'Delete bean profile "{name}"?',
    deleted:'Deleted',
    simStandby:'SIM · Standby',
    simActive:'SIM · Active',
    motorStandby:'Standby (Cold)',
    motorHold:'Auto-Hold (Energized)',
    motorIdle:'Idle (Cold)',
    motorFree:'Freewheel',
    coilsOn:'Coils: Energized',
    coilsOff:'Coils: Cold',
    statusStandby:'Standby',
    statusActive:'Active',
    wakeBtn:'Wake',
    standbyBtn:'Standby',
    gmProfileCount:'{n} GM Profiles',
    gmConnLine:'Connected to {host} · Profile: {prof} ({temp} °C)',
    gmDisconnLine:'Disconnected ({host})',
    wifiConnLine:'Connected to {ssid} ({rssi} dBm)',
    wifiApLine:'Setup AP active: {ssid}',
    wifiConnectingLine:'Connecting to {ssid}...',
    wifiOffline:'Not connected',
    yesNvs:'Yes (NVS)',
    no:'No',
    langSwitched:'Language set to English',
    otaErr_no_release_found:'No release found on GitHub for this channel yet.',
    otaErr_sha256_mismatch:'SHA-256 checksum mismatch (aborted).',
    otaErr_motor_moving:'Motor is currently moving. Please wait.',
    otaErr_wifi_offline:'No active WiFi connection.',
    otaErr_url_untrusted:'Download URL in manifest is untrusted.',
    otaErr_ota_busy:'Another update or check is already running.',
    otaErr_tls_or_net_error:'HTTPS connection to GitHub failed.',
    otaErr_invalid_repo:'Invalid repository format (expected owner/repo).',
    otaErr_invalid_channel:'Invalid update channel.',
    otaErr_invalid_esp_image:'Invalid ESP32 firmware image.',
    otaErr_manifest_invalid_json:'Release manifest (manifest.json) is invalid.',
    otaErr_manifest_invalid_sha256:'SHA-256 in manifest is missing or invalid.',
    otaErr_manifest_invalid_size:'Invalid file size in manifest.',
    otaErr_download_failed:'Firmware download from GitHub aborted.',
    otaErr_size_mismatch:'Downloaded file size does not match manifest.',
    otaErr_unknown:'Unknown'
  },
  de: {
    langToggleTitle:'Sprache wechseln (EN / DE)',
    navSections:'Bereiche',
    tabGrinder:'Mühle',
    tabBeans:'Bohnen',
    tabSettings:'Einstellungen',
    dialCycleTitle:'Tippen wechselt Hauptanzeige',
    btnGo:'Anfahren',
    btnSave:'Speichern',
    lblPrimaryMode:'Display Hauptanzeige',
    modeScale:'Skala',
    modeGap:'Burr Gap',
    modeParticle:'Partikel',
    chartSummary:'Grind Size Chart & Burr Gap',
    chartGapTitle:'Burr Gap:',
    chartGapDesc:'physischer Scheibenabstand ab Nullpunkt',
    chartCurrent:'aktuell',
    chartMmRev:'mm/Umdr.',
    chartPartTitle:'Partikelgrösse:',
    chartApprox:'ca.',
    chartOverScale:'über Skala 0–',
    chartRefSuffix:'(Referenz-Chart):',
    thMethod:'Brühmethode',
    thScale:'Skala',
    thParticle:'Partikel (µm)',
    thMid:'Mitte',
    beansHeading:'Bohnenprofile',
    btnNewBean:'+ Neue Bohne',
    secMotorCal:'Motor & Kalibrierung',
    lblHoldTitle:'Auto-Hold (Haltestrom für 3 Min)',
    lblHoldDesc:'Schaltet im Standby automatisch ab; deaktiviert = Freilauf',
    lblMotorSpeed:'Motor-Geschwindigkeit (1–40)',
    hintMotorSpeed:'Niedriger = leiser und mehr Drehmoment am Gewinde (Empfehlung 8–15). Speichert beim Loslassen.',
    lblBacklash:'Anti-Backlash (0.0–3.0)',
    hintBacklash:'Überfahrt ins Grobe + Rückfahrt ins Feine gegen Gewindespiel (0.0 = aus, Empfehlung 0.5–1.0).',
    lblPitch:'Gewindesteigung (mm/Umdr.)',
    lblMaxScale:'Max. Skala (90–180)',
    hintMaxScale:'Skala 0–90 = 270° (~870 µm). Werte > 90 erst setzen, nachdem von Hand geprüft wurde, wie weit die Mühle sicher ins Grobe dreht.',
    hintCalGroup:'Anti-Backlash gleicht Gewindespiel aus (0.0 = aus). Max. Skala erst > 90 nach Handprüfung erhöhen.',
    btnSaveCalGroup:'Speichern',
    calGroupSaved:'Einstellungen gespeichert',
    lblCalZeroTitle:'Nullpunkt-Kalibrierung (CAL 0)',
    lblCalZeroDesc:'Setzt die aktuelle physische Position im NVS auf 0.0. Encoder-Stand:',
    lblCalibrated:'Kalibriert:',
    btnCalZero:'CAL 0 (Nullpunkt auf 0.0 setzen)',
    secMech:'Mühlen-Mechanik (Universal)',
    lblRingTeeth:'Ring-Zähne (20–300)',
    lblPulleyTeeth:'Pulley-Zähne (10–80)',
    lblUnitsPerRev:'Skala / 360° (10–360)',
    lblInvertDir:'Motor-Drehrichtung invertieren',
    hintInvertDir:'An = CCW gröber (+) / CW feiner (-)',
    hintMechSave:'Aktueller Mahlgrad bleibt erhalten; Nullpunkt-Offset wird automatisch angepasst.',
    btnSaveMech:'Mechanik speichern',
    secDisplayPrev:'Display & Live-Vorschau',
    btnLoadFb:'Live-Screenshot laden',
    fbPlaceholderTitle:'Live-Vorschau',
    fbPlaceholderSub:'Tippe auf "Live-Screenshot laden"',
    loading:'Lade...',
    hintScreenSwitch:'Screen direkt am CrowPanel wechseln & laden:',
    scrCal:'Kalibrieren',
    secGmConn:'GaggiMate Verbindung',
    lblGmHost:'GaggiMate IP / Hostname',
    phGmHost:'z. B. gaggimate.local',
    btnConnect:'Verbinden',
    btnDiscover:'Suchen',
    btnSearching:'Suche...',
    lblGmSync:'GM Auto-Sync bei Bohnenwechsel',
    hintGmSync:'Schaltet verknüpftes GaggiMate-Profil automatisch um',
    secOta:'Firmware-Update (OTA)',
    lblOtaChannel:'Update-Kanal',
    optStable:'Stable (Empfohlen)',
    optNightly:'Nightly (Entwicklung)',
    lblOtaRepo:'GitHub-Repository',
    btnOtaCheck:'Nach Update suchen',
    btnOtaInstall:'Update installieren',
    otaInfoInit:'Kanal wählen und nach Updates suchen.',
    otaReady:'Bereit · Aktuelle Position wird vor jedem Update im NVS gesichert.',
    otaManualHeader:'Manueller Fallback (lokale Datei)',
    lblOtaFile:'Firmware-Datei',
    btnChooseBin:'.bin-Datei wählen',
    noFileSelected:'Keine Datei gewählt',
    btnOtaUpload:'Lokale .bin installieren',
    secWifiDiag:'WLAN & System-Diagnose',
    lblWifiCreds:'WLAN-Zugangsdaten',
    phWifiSsid:'WLAN SSID',
    phWifiPass:'Neues Passwort',
    diagIpLbl:'IP-Adresse',
    diagUptimeLbl:'Laufzeit',
    diagHeapLbl:'Internal Heap',
    diagDesyncLbl:'LCD Desyncs',
    diagEofsLbl:'LCD Frame EOFs',
    lblBeanName:'Bohnenname',
    phBeanName:'z. B. Hausmischung',
    lblGrindSetting:'Mahlgrad',
    btnUseCurrentDial:'Aktuellen Wert',
    lblNote:'Notiz (optional)',
    phNote:'z. B. Dunkel / 18g in -> 32g out',
    lblLinkedGm:'Verknüpftes GaggiMate-Profil',
    hintLinkedGm:'Mehrere Bohnen dürfen dasselbe GaggiMate-Profil nutzen.',
    lblActivateNow:'Direkt aktivieren & Mahlgrad anfahren',
    btnDelete:'Löschen',
    btnCancel:'Abbrechen',
    noProfile:'Kein Profil',
    outOfRange:'Ausserhalb Bereich',
    lblParticle:'Partikel',
    lblScale:'Skala',
    lblActual:'Ist',
    movingTo:'Fahre auf {v}',
    connErr:'Verbindungsfehler',
    dispModeSaved:'Display-Ansicht aktualisiert',
    beanGrindSaved:'Mahlgrad in aktiver Bohne gespeichert',
    standbyOn:'Display in Standby (Motor aus)',
    standbyOff:'Display geweckt',
    pitchSaved:'Gewindesteigung gespeichert',
    saveErr:'Fehler beim Speichern',
    maxScaleSaved:'Max. Skala auf {v} gespeichert',
    motorSpeedSaved:'Motor-Geschwindigkeit auf {v} gespeichert',
    backlashSaved:'Anti-Backlash auf {v} gespeichert',
    mechSaved:'Mechanik gespeichert ({v}:1)',
    mechErrMoving:'Motor bewegt sich oder ungültig',
    errPrefix:'Fehler: ',
    confirmZero:'Aktuelle physische Position wirklich dauerhaft als Nullpunkt 0.0 setzen?',
    zeroSaved:'Nullpunkt auf 0.0 gesetzt',
    holdOnToast:'Auto-Hold (3 Min) aktiv',
    holdOffToast:'Freilauf aktiv',
    connectingTo:'Verbinde mit {v}...',
    gmFound:'GaggiMate gefunden: {v}',
    gmNotFound:'Kein GaggiMate im mDNS gefunden',
    gmSearchErr:'Suche fehlgeschlagen',
    gmSyncOn:'GM Auto-Sync aktiv',
    gmSyncOff:'GM Auto-Sync aus',
    wifiSaved:'WLAN gespeichert, verbinde...',
    otaConfigSaved:'Kanal "{ch}" ({repo}) gespeichert. Bereit zur Update-Suche.',
    otaConfigToast:'Update-Konfiguration gespeichert',
    otaCheckingGithub:'Suche auf GitHub nach Releases...',
    otaCheckErr:'Verbindungsfehler bei Update-Suche',
    confirmGithubOta:'Firmware "{ver}" ({ch}) jetzt von GitHub laden und installieren? Das Gerät startet danach neu.',
    otaStarting:'Starte GitHub-Download...',
    otaStartErr:'Verbindungsfehler beim Starten des Updates',
    otaCheckingRepo:'Prüfe {repo} ({ch})...',
    otaVerifying:'Prüfe SHA-256 Signatur & Flash...',
    otaDownloading:'Lade von GitHub... {p}%',
    otaPreparing:'Bereite GitHub-Update vor...',
    otaRebootWait:'Update verifiziert & installiert. Gerät startet neu...',
    otaRebootToast:'GitHub OTA OK, warte auf Neustart...',
    otaRebootSlow:'Neustart dauert länger. Bitte Seite neu laden.',
    otaRebootingShort:'Gerät startet neu...',
    otaAvail:'Update verfügbar ({ch}): {ver} ({kb} KB){notes}',
    otaReadyInstall:'Bereit zur Installation von {ver} (SHA-256 geprüft).',
    otaUpToDate:'Aktuell ({ch}): {cur} ist auf dem neuesten Stand ({lat}).',
    otaPickBin:'Bitte zuerst firmware.bin wählen',
    otaOnlyBin:'Nur .bin-Dateien erlaubt',
    confirmLocalOta:'Firmware "{name}" jetzt installieren? Das Gerät startet danach neu.',
    otaUploadingPct:'Übertrage Firmware... {p}%',
    otaLocalDone:'Update installiert. Gerät startet neu...',
    otaLocalToast:'OTA OK, warte auf Neustart...',
    otaFailedToast:'Firmware-Update fehlgeschlagen',
    otaUploadNetErr:'Verbindungsfehler beim Upload',
    otaUploadAbort:'Upload abgebrochen',
    otaUploadTimeout:'Zeitüberschreitung beim Upload',
    shotErr:'Screenshot fehlgeschlagen',
    tagActive:'AKTIV',
    btnActivate:'Aktivieren',
    btnEdit:'Bearbeiten',
    noGmOption:'-- Kein GaggiMate-Profil --',
    modalEditTitle:'Bohne bearbeiten',
    modalNewTitle:'Neue Bohne anlegen',
    beanSaved:'Bohnenprofil gespeichert',
    beanActivated:'Bohnenprofil aktiviert',
    confirmDelete:'Bohnenprofil "{name}" wirklich löschen?',
    deleted:'Gelöscht',
    simStandby:'SIM · Standby',
    simActive:'SIM · Aktiv',
    motorStandby:'Standby (Kalt)',
    motorHold:'Auto-Hold (Bestromt)',
    motorIdle:'Leerlauf (Kalt)',
    motorFree:'Freilauf',
    coilsOn:'Spulen: Bestromt',
    coilsOff:'Spulen: Kalt',
    statusStandby:'Standby',
    statusActive:'Aktiv',
    wakeBtn:'Wecken',
    standbyBtn:'Standby',
    gmProfileCount:'{n} GM-Profile',
    gmConnLine:'Verbunden mit {host} · Profil: {prof} ({temp} °C)',
    gmDisconnLine:'Nicht verbunden ({host})',
    wifiConnLine:'Verbunden mit {ssid} ({rssi} dBm)',
    wifiApLine:'Setup-AP aktiv: {ssid}',
    wifiConnectingLine:'Verbinde mit {ssid}...',
    wifiOffline:'Nicht verbunden',
    yesNvs:'Ja (NVS)',
    no:'Nein',
    langSwitched:'Sprache auf Deutsch gestellt',
    otaErr_no_release_found:'Noch kein Release für diesen Kanal auf GitHub gefunden.',
    otaErr_sha256_mismatch:'SHA-256-Prüfsumme stimmt nicht überein (Abbruch).',
    otaErr_motor_moving:'Motor bewegt sich gerade. Bitte kurz warten.',
    otaErr_wifi_offline:'Keine aktive WLAN-Verbindung.',
    otaErr_url_untrusted:'Download-URL aus Manifest nicht vertrauenswürdig.',
    otaErr_ota_busy:'Es läuft bereits ein Update oder Check.',
    otaErr_tls_or_net_error:'HTTPS-Verbindung zu GitHub fehlgeschlagen.',
    otaErr_invalid_repo:'Ungültiges Repo-Format (erwartet owner/repo).',
    otaErr_invalid_channel:'Ungültiger Update-Kanal.',
    otaErr_invalid_esp_image:'Ungültiges ESP32-Firmware-Image.',
    otaErr_manifest_invalid_json:'Release-Manifest (manifest.json) ungültig.',
    otaErr_manifest_invalid_sha256:'SHA-256 im Manifest fehlt oder ist ungültig.',
    otaErr_manifest_invalid_size:'Ungültige Dateigrösse im Manifest.',
    otaErr_download_failed:'Firmware-Download von GitHub abgebrochen.',
    otaErr_size_mismatch:'Heruntergeladene Dateigrösse weicht vom Manifest ab.',
    otaErr_unknown:'Unbekannt'
  }
};

function t(key, vars){
  const dict = I18N[currentLang] || I18N.en;
  let s = (dict[key] !== undefined) ? dict[key] : (I18N.en[key] !== undefined ? I18N.en[key] : key);
  if(vars){
    Object.keys(vars).forEach(k => { s = s.replaceAll('{'+k+'}', String(vars[k])); });
  }
  return s;
}

function applyLanguage(lang){
  currentLang = (lang === 'de') ? 'de' : 'en';
  document.documentElement.lang = currentLang;
  const btn = document.getElementById('btnLangToggle');
  if(btn) btn.textContent = currentLang.toUpperCase();
  document.querySelectorAll('[data-i18n]').forEach(el => {
    el.textContent = t(el.getAttribute('data-i18n'));
  });
  document.querySelectorAll('[data-i18n-ph]').forEach(el => {
    el.setAttribute('placeholder', t(el.getAttribute('data-i18n-ph')));
  });
  document.querySelectorAll('[data-i18n-title]').forEach(el => {
    el.setAttribute('title', t(el.getAttribute('data-i18n-title')));
  });
  document.querySelectorAll('[data-i18n-aria]').forEach(el => {
    el.setAttribute('aria-label', t(el.getAttribute('data-i18n-aria')));
  });
  lastChartKey = '';
  const fInp = document.getElementById('otaFile');
  if(fInp && (!fInp.files || !fInp.files[0])){
    const fn = document.getElementById('otaFileName');
    if(fn) fn.textContent = t('noFileSelected');
  }
  updateDialUI(state.dialTarget, state.dialCurrent);
  renderProfiles();
  renderStatusTexts();
}

async function toggleLanguage(){
  const next = (currentLang === 'de') ? 'en' : 'de';
  try{
    const res = await api('/api/display/language', {lang: next});
    if(res.ok){
      state.language = res.language || next;
      applyLanguage(state.language);
      toast(t('langSwitched'));
    } else {
      toast(t('saveErr'));
    }
  }catch(e){ toast(t('connErr')); }
}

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
function toast(msg){const el=document.getElementById('toast');el.textContent=msg;el.classList.add('show');clearTimeout(el._tm);el._tm=setTimeout(()=>el.classList.remove('show'),2600);}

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
  try{sessionStorage.setItem('gc_tab', tab);}catch(e){}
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
  const key = currentLang + ':' + v.toFixed(1) + ':' + pitch.toFixed(2) + ':' + m + ':' + u.toFixed(0);
  if(key === lastChartKey) return;
  lastChartKey = key;
  const rows = GRIND_CHART.map(r => [r[0], r[1], Math.min(r[2], m)]);
  const matches = rows.filter(r => v >= r[1] && v <= r[2]);
  document.getElementById('methodTags').innerHTML = matches.length
    ? matches.map(r => `<span class="mtag on">${esc(r[0])} (${r[1]}–${r[2]})</span>`).join('')
    : `<span class="mtag">${esc(t('outOfRange'))}</span>`;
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
  const tVal = Math.max(0, Math.min(maxS, Number(target)||0));
  const aVal = Math.max(0, Math.min(maxS, Number(actual)||0));
  const tLen = (tVal/maxS) * 381.7;
  const aLen = (aVal/maxS) * 320.4;
  document.getElementById('arcTarget').setAttribute('stroke-dasharray', `${tLen.toFixed(1)} 510`);
  document.getElementById('arcActual').setAttribute('stroke-dasharray', `${aLen.toFixed(1)} 430`);
  document.getElementById('arcActual').setAttribute('stroke', state.isMoving ? '#2ca4f6' : '#1ffba3');

  const rad = (135 + (tVal/maxS)*270) * Math.PI / 180;
  const knob = document.getElementById('arcKnob');
  knob.setAttribute('cx', (100 + 81 * Math.cos(rad)).toFixed(1));
  knob.setAttribute('cy', (100 + 81 * Math.sin(rad)).toFixed(1));

  const zi = getZoneIndex(tVal);
  ZONES.forEach((z, idx) => document.getElementById('zArc'+idx).setAttribute('stroke', idx === zi ? z.on : z.dim));

  const pitch = Number(state.threadPitchMm) || 0.75;
  const uRev = Number(state.unitsPerRev) || 120;
  const gap = calcBurrGapUm(tVal, pitch, uRev);
  const part = Math.round(135 + tVal * (735 / 90));
  const dm = Number(state.displayMode) || 0;
  let top='', main='', sub='';
  if(dm === 1){
    top = `${t('lblParticle')} ~${part} µm`; main = `${gap} µm`; sub = `${t('lblScale')} ${tVal.toFixed(1)}`;
  } else if(dm === 2){
    top = `${t('lblScale')} ${tVal.toFixed(1)}`; main = `~${part} µm`; sub = `Burr Gap ${gap} µm`;
  } else {
    top = `Burr Gap ${gap} µm`; main = tVal.toFixed(1); sub = `${t('lblParticle')} ~${part} µm`;
  }
  document.getElementById('dialTop').textContent = top;
  document.getElementById('dialMain').textContent = main;
  document.getElementById('dialSub').textContent = sub;
  const mEl = document.getElementById('dialMethod');
  mEl.textContent = ZONES[zi].name;
  mEl.style.color = ZONES[zi].on;
  document.getElementById('dialActual').textContent = (state.isMoving || Math.abs(tVal - aVal) >= 0.1) ? `${t('lblActual')} ${aVal.toFixed(1)}` : '';

  const mod = state.activeProfileName && Math.abs(tVal - Number(state.activeProfileGrind||0)) >= 0.05;
  document.getElementById('activeBeanBar').textContent = `${state.activeProfileName || t('noProfile')}${mod ? '*' : ''}`;
  const qBtn = document.getElementById('btnQuickSave');
  qBtn.className = mod ? 'btn-sm' : 'btn-sec btn-sm';
  updateActiveGmBadge();

  renderGrindGuide(tVal, pitch, maxS);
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
    toast(t('movingTo', {v: val}));
    refreshStatus();
  }catch(e){ toast(t('connErr')); }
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
  toast(t('dispModeSaved'));
}

function cycleDisplayMode(){
  setDisplayMode(((Number(state.displayMode)||0) + 1) % 3);
}

async function saveCurrentToBean(){
  await api('/api/profiles/save-current', {json:'1'});
  toast(t('beanGrindSaved'));
  await refreshAll(true);
}

async function toggleStandbyHeader(){
  const targetScreen = state.standby ? 'main' : 'standby';
  await fetch(`/api/ui/screen?name=${targetScreen}`);
  toast(state.standby ? t('standbyOff') : t('standbyOn'));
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
      toast(t('pitchSaved'));
    } else toast(t('saveErr'));
  }catch(e){ toast(t('connErr')); }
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
      toast(t('maxScaleSaved', {v: Math.round(m)}));
      refreshStatus();
    } else toast(t('saveErr'));
  }catch(e){ toast(t('connErr')); }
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
      toast(t('motorSpeedSaved', {v: sp}));
    } else toast(t('saveErr'));
  }catch(e){ toast(t('connErr')); }
}

async function saveBacklash(){
  try{
    const raw = document.getElementById('backlashUnits').value;
    const res = await api('/api/motor/backlash', {backlash: String(raw), json:'1'});
    if(res.ok){
      const bl = Number(res.backlashUnits ?? 0.8);
      state.backlashUnits = bl;
      document.getElementById('backlashUnits').value = bl.toFixed(1);
      toast(t('backlashSaved', {v: bl.toFixed(1)}));
    } else toast(t('saveErr'));
  }catch(e){ toast(t('connErr')); }
}

async function saveMotorCalGroup(){
  const btn = document.getElementById('btnSaveCalGroup');
  if(btn) btn.disabled = true;
  try{
    const blRes = await api('/api/motor/backlash', {backlash: String(document.getElementById('backlashUnits').value), json:'1'});
    const pRes = await api('/api/cal/pitch', {pitchMm: String(document.getElementById('pitchMm').value), json:'1'});
    const mRes = await api('/api/cal/max-scale', {maxSetting: String(document.getElementById('maxScale').value), json:'1'});
    if(blRes.ok && pRes.ok && mRes.ok){
      state.backlashUnits = Number(blRes.backlashUnits ?? 0.8);
      state.threadPitchMm = Number(pRes.threadPitchMm) || 0.75;
      state.maxSetting = Number(mRes.maxSetting) || 90;
      document.getElementById('backlashUnits').value = state.backlashUnits.toFixed(1);
      document.getElementById('pitchMm').value = state.threadPitchMm.toFixed(2);
      document.getElementById('maxScale').value = String(Math.round(state.maxSetting));
      document.getElementById('chartPitchInfo').textContent = state.threadPitchMm.toFixed(2);
      updateScaleControls(state.maxSetting);
      updateDialUI(state.dialTarget, state.dialCurrent);
      toast(t('calGroupSaved'));
      refreshStatus();
    } else {
      toast(t('saveErr'));
    }
  }catch(e){ toast(t('connErr')); }
  finally{ if(btn) btn.disabled = false; }
}

function onOtaFileChange(inp){
  const el = document.getElementById('otaFileName');
  if(!el) return;
  const f = inp && inp.files && inp.files[0];
  el.textContent = f ? `${f.name} (${(f.size / (1024 * 1024)).toFixed(2)} MB)` : t('noFileSelected');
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
      toast(t('mechSaved', {v: Number(res.beltRatio).toFixed(2)}));
      refreshStatus();
    } else {
      toast(res.error === 'motor_moving_or_invalid' ? t('mechErrMoving') : (t('errPrefix') + (res.error || t('saveErr'))));
    }
  } catch(e){
    toast(t('connErr'));
  } finally {
    btn.disabled = false;
  }
}

async function calZero(){
  if(!confirm(t('confirmZero'))) return;
  try{
    await api('/api/zero', {json:'1'});
    toast(t('zeroSaved'));
    await refreshAll(true);
  }catch(e){ toast(t('connErr')); }
}

async function toggleHold(on){
  await api('/api/motor/hold', {hold: on ? '1' : '0', json:'1'});
  toast(on ? t('holdOnToast') : t('holdOffToast'));
  refreshStatus();
}

async function saveGmHost(){
  const host = document.getElementById('gmHost').value.trim();
  if(!host) return;
  await api('/api/gm/config', {host, json:'1'});
  toast(t('connectingTo', {v: host}));
  setTimeout(()=>refreshAll(true), 1000);
}

async function discoverGm(){
  const btn = document.getElementById('btnDiscover');
  btn.disabled = true; btn.textContent = t('btnSearching');
  try{
    const res = await api('/api/gm/discover', {json:'1'});
    if(res.found){
      document.getElementById('gmHost').value = res.host;
      toast(t('gmFound', {v: res.host}));
      setTimeout(()=>refreshAll(true), 1200);
    } else {
      toast(t('gmNotFound'));
    }
  } catch(e){
    toast(t('gmSearchErr'));
  } finally {
    btn.disabled = false; btn.textContent = t('btnDiscover');
  }
}

async function toggleSyncToGm(on){
  try{
    await api('/api/gm/config', {syncToGm: on ? '1' : '0', json:'1'});
    toast(on ? t('gmSyncOn') : t('gmSyncOff'));
  }catch(e){ toast(t('connErr')); }
}

async function saveWifi(){
  const ssid = document.getElementById('wifiSsid').value.trim();
  const pass = document.getElementById('wifiPass').value;
  if(!ssid) return;
  try{
    await api('/api/wifi', {ssid, pass, json:'1'});
    toast(t('wifiSaved'));
  }catch(e){ toast(t('connErr')); }
}

function formatOtaErr(code){
  const key = 'otaErr_' + (code || '');
  const dict = I18N[currentLang] || I18N.en;
  if(dict[key]) return dict[key];
  return t('errPrefix') + (code || t('otaErr_unknown'));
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
      stEl.textContent = t('otaRebootSlow');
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
      info.textContent = t('otaConfigSaved', {ch: res.channel, repo: res.repo});
      toast(t('otaConfigToast'));
      refreshStatus();
    } else {
      const msg = formatOtaErr(res.error);
      info.textContent = msg;
      toast(msg);
    }
  }catch(e){ toast(t('connErr')); }
}

async function checkGithubUpdate(){
  const btn = document.getElementById('btnOtaCheck');
  const instBtn = document.getElementById('btnOtaGithubInstall');
  const info = document.getElementById('otaGithubInfo');
  btn.disabled = true;
  instBtn.disabled = true;
  info.textContent = t('otaCheckingGithub');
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
    info.textContent = t('otaCheckErr');
  }
}

async function installGithubUpdate(){
  const ver = document.getElementById('btnOtaGithubInstall').dataset.ver || 'new';
  const ch = document.getElementById('otaChannel').value;
  if(!confirm(t('confirmGithubOta', {ver, ch}))) return;

  const st = document.getElementById('otaStatus');
  const prog = document.getElementById('otaProg');
  const fill = document.getElementById('otaFill');
  otaUploading = true;
  setOtaButtonsDisabled(true);
  prog.style.display = 'block';
  fill.style.width = '0%';
  st.textContent = t('otaStarting');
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
    st.textContent = t('otaStartErr');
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
        info.textContent = t('otaCheckingRepo', {repo: s.repo, ch: s.channel});
        return;
      }
      if(s.installing){
        otaUploading = true;
        setOtaButtonsDisabled(true);
        prog.style.display = 'block';
        fill.style.width = (s.progress || 0) + '%';
        if(s.stage === 'verifying'){
          stEl.textContent = t('otaVerifying');
        } else if(s.stage === 'downloading'){
          stEl.textContent = t('otaDownloading', {p: s.progress || 0});
        } else {
          stEl.textContent = t('otaPreparing');
        }
        return;
      }

      clearInterval(otaPollTimer);
      otaPollTimer = null;
      chkBtn.disabled = false;

      if(s.stage === 'rebooting'){
        fill.style.width = '100%';
        stEl.textContent = t('otaRebootWait');
        toast(t('otaRebootToast'));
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
          info.textContent = t('otaAvail', {ch: s.channel, ver: s.latestVersion, kb, notes});
          instBtn.disabled = false;
          instBtn.dataset.ver = s.latestVersion || '';
          stEl.textContent = t('otaReadyInstall', {ver: s.latestVersion});
        } else {
          info.textContent = t('otaUpToDate', {ch: s.channel, cur: s.currentVersion, lat: s.latestVersion});
          instBtn.disabled = true;
          instBtn.dataset.ver = '';
        }
        refreshStatus();
      }
    }catch(e){
      if(otaUploading){
        clearInterval(otaPollTimer);
        otaPollTimer = null;
        const stEl = document.getElementById('otaStatus');
        stEl.textContent = t('otaRebootingShort');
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
  if(!file){ toast(t('otaPickBin')); return; }
  if(!file.name.toLowerCase().endsWith('.bin')){ toast(t('otaOnlyBin')); return; }
  if(!confirm(t('confirmLocalOta', {name: file.name}))) return;

  const st = document.getElementById('otaStatus');
  const prog = document.getElementById('otaProg');
  const fill = document.getElementById('otaFill');
  otaUploading = true;
  setOtaButtonsDisabled(true);
  prog.style.display = 'block';
  fill.style.width = '0%';
  st.textContent = t('otaUploadingPct', {p: 0});

  const fd = new FormData();
  fd.append('firmware', file, file.name);
  const xhr = new XMLHttpRequest();
  xhr.open('POST', '/api/ota/upload', true);
  xhr.timeout = 120000;
  const resetFail = msg => {
    otaUploading = false;
    setOtaButtonsDisabled(false);
    st.textContent = msg;
    toast(t('otaFailedToast'));
  };
  xhr.upload.onprogress = e => {
    if(e.lengthComputable){
      const pct = Math.min(99, Math.round((e.loaded * 100) / e.total));
      fill.style.width = pct + '%';
      st.textContent = t('otaUploadingPct', {p: pct});
    }
  };
  xhr.onload = () => {
    let res = {};
    try{ res = JSON.parse(xhr.responseText || '{}'); }catch(e){}
    if(xhr.status === 200 && res.ok){
      fill.style.width = '100%';
      st.textContent = t('otaLocalDone');
      toast(t('otaLocalToast'));
      startWaitOnlineLoop(st);
    } else {
      resetFail(t('errPrefix') + (res.error || ('HTTP ' + xhr.status)));
    }
  };
  xhr.onerror = () => resetFail(t('otaUploadNetErr'));
  xhr.onabort = () => resetFail(t('otaUploadAbort'));
  xhr.ontimeout = () => resetFail(t('otaUploadTimeout'));
  xhr.send(fd);
}

async function loadScreenPreview(screenName){
  const btn = document.getElementById('btnLoadFb');
  btn.disabled = true; btn.textContent = t('loading');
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
    const ph = document.getElementById('fbPlaceholder');
    if(ph) ph.style.display = 'none';
    if(screenName) refreshStatus();
  } catch(e){
    toast(t('shotErr'));
  } finally {
    btn.disabled = false; btn.textContent = t('btnLoadFb');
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
          ${isAct ? `<span class="tag">${esc(t('tagActive'))}</span>` : ''}
          ${gmLbl ? `<span class="tag tag-gm">GM: ${esc(gmLbl)}</span>` : ''}
        </div>
        ${p.note ? `<div class="pmeta">${esc(p.note)}</div>` : ''}
      </div>
      <div class="pright">
        <div class="pgrind">${Number(p.grind).toFixed(1)}</div>
        ${!isAct ? `<button class="btn-sm" data-action="select" data-id="${esc(p.id)}">${esc(t('btnActivate'))}</button>` : ''}
        <button class="btn-sec btn-sm" data-action="edit" data-id="${esc(p.id)}">${esc(t('btnEdit'))}</button>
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
  sel.innerHTML = `<option value="">${esc(t('noGmOption'))}</option>` +
    (profData.gmProfiles||[]).map(g => `<option value="${esc(g.id)}">${esc(g.label)}</option>`).join('');
  const delBtn = document.getElementById('btnModalDelete');
  if(id){
    const p = (profData.profiles||[]).find(x => x.id === id);
    if(!p) return;
    document.getElementById('modalTitle').textContent = t('modalEditTitle');
    document.getElementById('fId').value = p.id;
    document.getElementById('fName').value = p.name;
    document.getElementById('fGrind').value = Number(p.grind).toFixed(1);
    document.getElementById('fNote').value = p.note || '';
    sel.value = p.gm || '';
    delBtn.style.display = ((profData.profiles||[]).length > 1) ? '' : 'none';
  } else {
    document.getElementById('modalTitle').textContent = t('modalNewTitle');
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
      toast(t('beanSaved'));
      await refreshAll(true);
    } else {
      toast(t('saveErr'));
    }
  }catch(err){ toast(t('connErr')); }
}

async function selectProfile(id){
  await api('/api/profiles/select', {id, json:'1'});
  toast(t('beanActivated'));
  await refreshAll(true);
}

async function deleteProfile(id, name){
  if(!confirm(t('confirmDelete', {name}))) return false;
  await api('/api/profiles/delete', {id, json:'1'});
  toast(t('deleted'));
  await refreshAll(true);
  return true;
}

async function deleteEditingProfile(){
  const id = document.getElementById('fId').value;
  const name = document.getElementById('fName').value;
  if(!id) return;
  if(await deleteProfile(id, name)) closeModal();
}

function renderStatusTexts(){
  const dotM = document.getElementById('dotMotor');
  const txtM = document.getElementById('badgeMotor');
  if(!state.motorDetected){
    dotM.className = 'dot warn';
    txtM.textContent = state.standby ? t('simStandby') : t('simActive');
  } else if(state.standby){
    dotM.className = 'dot';
    txtM.textContent = t('motorStandby');
  } else if(state.motorEnergized){
    dotM.className = 'dot ok';
    txtM.textContent = t('motorHold');
  } else {
    dotM.className = 'dot cyan';
    txtM.textContent = state.holdTorque ? t('motorIdle') : t('motorFree');
  }

  document.getElementById('dotGm').className = 'dot ' + (state.gmConnected ? 'ok' : 'err');
  document.getElementById('badgeGm').textContent = state.gmConnected ? `GM: ${state.gmProfile} · ${Number(state.gmTemp).toFixed(1)}°C` : 'GM: Offline';

  const sbTxt = state.standby ? t('wakeBtn') : t('standbyBtn');
  document.getElementById('btnStandbyTop').textContent = sbTxt;
  document.getElementById('btnStandbyCard').textContent = sbTxt;
  document.getElementById('dispStatusPill').textContent = `${state.standby ? t('statusStandby') : t('statusActive')} · ${state.backlight ?? 80} %`;

  const coilP = document.getElementById('coilPill');
  coilP.textContent = state.motorEnergized ? t('coilsOn') : t('coilsOff');
  coilP.style.color = state.motorEnergized ? 'var(--green)' : 'var(--muted)';

  document.getElementById('gmCountPill').textContent = t('gmProfileCount', {n: state.gmProfilesCount||0});
  document.getElementById('gmStatusLine').textContent = state.gmConnected
    ? t('gmConnLine', {host: state.gmHost, prof: state.gmProfile, temp: Number(state.gmTemp).toFixed(1)})
    : t('gmDisconnLine', {host: state.gmHost || '-'});
  const wifiPill = document.getElementById('wifiSsidPill');
  if(wifiPill){
    wifiPill.textContent = state.wifiMode === 'ap'
      ? ('AP: ' + (state.wifiSsid || 'GrindControl-Setup'))
      : (state.wifiSsid || '-');
  }
  const wifiLine = document.getElementById('wifiStatusLine');
  if(wifiLine){
    if(state.wifiMode === 'sta' && state.wifiSsid){
      wifiLine.textContent = t('wifiConnLine', {ssid: state.wifiSsid, rssi: state.wifiRssi ?? 0});
    } else if(state.wifiMode === 'ap'){
      wifiLine.textContent = t('wifiApLine', {ssid: state.wifiSsid || 'GrindControl-Setup'});
    } else if(state.wifiSsid){
      wifiLine.textContent = t('wifiConnectingLine', {ssid: state.wifiSsid});
    } else {
      wifiLine.textContent = t('wifiOffline');
    }
  }
  document.getElementById('calState').textContent = state.calibrated ? t('yesNvs') : t('no');
}

async function refreshStatus(){
  if(otaUploading) return;
  try{
    state = await api('/api/status');
    if(state.language && state.language !== currentLang){
      applyLanguage(state.language);
    }
    document.getElementById('hdrModeTag').textContent = (state.firmwareVersion ? state.firmwareVersion + ' · ' : '') + (state.motorDetected ? 'SERVO42C' : 'SIM');
    const fwPill = document.getElementById('fwVerPill');
    const hasUpd = !!(state.otaUpdateAvailable && state.otaLatestVersion);
    fwPill.textContent = hasUpd ? `${state.firmwareVersion || 'v0.9.8'} -> ${state.otaLatestVersion}` : (state.firmwareVersion || 'v0.9.8');
    fwPill.classList.toggle('upd', hasUpd);

    renderStatusTexts();
    document.getElementById('rawEnc').textContent = state.rawEncoder || 0;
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
    if(ae !== 'wifiSsid' && !document.getElementById('wifiSsid').value && state.wifiMode !== 'ap' && state.wifiSsid) document.getElementById('wifiSsid').value = state.wifiSsid;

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

applyLanguage('en');
try{ switchTab(sessionStorage.getItem('gc_tab') || sessionStorage.getItem('cf64v_tab') || 'mill'); }catch(e){}
refreshAll(true);
function isModalOpen(){ return document.getElementById('modalBg').classList.contains('open'); }
setInterval(()=>{ if(!document.hidden && !isModalOpen() && !otaUploading) refreshStatus(); }, 1500);
document.addEventListener('visibilitychange', ()=>{ if(!document.hidden && !isModalOpen() && !otaUploading) refreshStatus(); });
document.addEventListener('keydown', e=>{ if(e.key==='Escape' && isModalOpen()) closeModal(); });
</script>
</body>
</html>
)rawliteral";
