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
