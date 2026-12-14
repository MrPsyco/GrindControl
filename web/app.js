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
