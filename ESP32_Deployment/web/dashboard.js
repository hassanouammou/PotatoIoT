'use strict';
const elements = {};
const el = id => elements[id] || (elements[id] = document.getElementById(id));
const labels = {Healthy:'Feuille saine', Early_Blight:'Alternariose', Late_Blight:'Mildiou'};
const labelFor = name => labels[name] || name;
const percent = value => (Math.max(0, Math.min(1, value)) * 100).toFixed(2).replace('.', ',') + ' %';
let shownVersion = 0, shownBoot = null, photoUrl = null, busy = false, pollTimer = null, ageBase = null, ageStart = 0;
let countdownStatus = 'waiting', countdownOnline = false;
let actionSending = false, backendBusy = false, cameraReady = false, activity = 'waiting';
let cameraAgeBase = null, cameraAgeStart = 0, cameraAgeProvided = false;
let soilFresh = false, calibrating = false;
const numberFr = (value, digits=0) => Number(value).toFixed(digits).replace('.', ',');
function updateSensorControls() {
  for (const id of ['calibrateDry','calibrateWet','calibrationReset'])
    el(id).disabled = !countdownOnline || !soilFresh || calibrating;
}
function renderTelemetry(data) {
  el('connectionLabel').textContent = data.engine === 'desktop' ? 'Mode PC' : 'S3 connecté · données en direct';
  el('totalAnalyses').textContent = Number.isFinite(data.analysis_count) ? data.analysis_count : data.accepted || 0;
  el('averageInference').textContent = data.analysis_count > 0 && Number.isFinite(data.average_inference_ms) ? numberFr(data.average_inference_ms,1)+' ms' : '—';
  el('cameraState').textContent = data.camera_ready === true ? 'Connectée' : 'En attente';
  el('cameraHint').textContent = data.camera_ready === true ? 'Liaison Wi-Fi active' : 'Aucun contact récent';
  el('wifiSignal').textContent = Number.isFinite(data.wifi_rssi) ? data.wifi_rssi+' dBm' : '—';
  const seconds = Number.isFinite(data.uptime_ms) ? Math.floor(data.uptime_ms/1000) : null;
  el('uptime').textContent = seconds === null ? '—' : Math.floor(seconds/3600)+' h '+Math.floor(seconds%3600/60)+' min';
  el('freeMemory').textContent = Number.isFinite(data.free_heap) ? numberFr(data.free_heap/1024)+' Kio' : '—';
  el('rejectedCount').textContent = data.rejected || 0;
  const counts = Array.isArray(data.class_counts) && data.class_counts.length === 3 && data.class_counts.every(v=>Number.isInteger(v)&&v>=0) ? data.class_counts : [0,0,0];
  const total = counts.reduce((a,b)=>a+b,0);
  counts.forEach((value,i)=>{el('classCount'+i).textContent=value;el('distribution'+i).style.width=(total?value/total*100:0)+'%';});
  const soil = data.soil || {};
  const available = soil.available === true && Number.isInteger(soil.raw) && soil.raw >= 0 && soil.raw <= 4095;
  soilFresh = available && Number.isFinite(soil.age_ms) && soil.age_ms < 5000;
  const calibrated = soil.calibrated === true && Number.isInteger(soil.dry) && soil.dry>=0 && soil.dry<=4095 && Number.isInteger(soil.wet) && soil.wet>=0 && soil.wet<=4095 && Math.abs(soil.dry-soil.wet)>=64;
  const relative = raw => Math.max(0,Math.min(100,100*(raw-soil.dry)/(soil.wet-soil.dry)));
  const value = available && calibrated ? relative(soil.raw) : null;
  el('soilPercent').textContent = value === null ? '—' : numberFr(value,1)+' %';
  el('soilCaption').textContent = !available ? 'Capteur indisponible' : !soilFresh ? 'Dernière mesure · données anciennes' : calibrated ? 'Indice relatif au sol calibré' : 'Calibration requise · ADC '+soil.raw;
  el('soilFill').style.width = value === null ? '0%' : value+'%';
  el('rawValue').textContent = available ? soil.raw+' / 4095' : '—';
  el('digitalValue').textContent = available && [0,1].includes(soil.digital) ? 'Niveau '+(soil.digital?'haut':'bas') : '—';
  el('calibrationValues').textContent = (Number.isInteger(soil.dry)&&soil.dry>=0?soil.dry:'—')+' / '+(Number.isInteger(soil.wet)&&soil.wet>=0?soil.wet:'—');
  el('soilReading').textContent = !available ? '—' : value === null ? soil.raw : numberFr(value,1)+' %';
  el('soilReadingUnit').textContent = calibrated ? 'humidité relative calibrée' : 'points ADC · GPIO4';
  el('chartUnit').textContent = calibrated ? 'Indice relatif · %' : 'Mesure brute · ADC';
  el('soilFreshness').textContent = !available ? 'Aucune mesure' : soilFresh ? 'Mesure chaque seconde' : 'Mesure ancienne';
  el('soilSamples').textContent = Number.isInteger(soil.samples) ? soil.samples : 0;
  el('axisTop').textContent = calibrated ? '100 %' : '4095';
  el('axisMid').textContent = calibrated ? '50 %' : '2048';
  const history = Array.isArray(soil.history) ? soil.history.filter(p=>Array.isArray(p)&&p.length===2&&Number.isFinite(p[0])&&p[0]>=0&&Number.isInteger(p[1])&&p[1]>=0&&p[1]<=4095).slice(-60) : [];
  const values = history.map(p=>calibrated?relative(p[1]):p[1]);
  for (const [id,fn] of [['soilMin',v=>Math.min(...v)],['soilMean',v=>v.reduce((a,b)=>a+b,0)/v.length],['soilMax',v=>Math.max(...v)]])
    el(id).textContent = values.length ? numberFr(fn(values),calibrated?1:0)+(calibrated?' %':' ADC') : '—';
  const maxAge = Math.max(5000,...history.map(p=>p[0]));
  el('historyRange').textContent = history.length ? 'Fenêtre : '+Math.max(1,Math.ceil(maxAge/60000))+' min · un point / 5 s' : 'Historique en cours de constitution';
  const coords = history.map((p,i)=>[(600*(1-p[0]/maxAge)).toFixed(1),(152-144*values[i]/(calibrated?100:4095)).toFixed(1)]);
  const grid = '<path d="M0 8H600M0 80H600M0 152H600" stroke="#e6ebe7" stroke-dasharray="3 5" fill="none"/>';
  const points = coords.map(p=>p.join(',')).join(' ');
  el('soilChart').innerHTML = grid+(coords.length>1?'<polygon points="'+coords[0][0]+',152 '+points+' '+coords[coords.length-1][0]+',152" fill="#edf3e7"/><polyline points="'+points+'" fill="none" stroke="#73946b" stroke-width="2.5" vector-effect="non-scaling-stroke"/>':'')+(coords.length?'<circle cx="'+coords[coords.length-1][0]+'" cy="'+coords[coords.length-1][1]+'" r="3" fill="#56794d"/>':'');
  if (soil.saved === false) el('calibrationMessage').textContent = 'Références en mémoire uniquement : sauvegarde permanente indisponible.';
  else if (available && soil.dry>=0 && soil.wet>=0 && !calibrated) el('calibrationMessage').textContent = 'Références trop proches : recommencez avec un sol sec et un sol bien humide.';
  updateSensorControls();
}
function updateControls() {
  updateSensorControls();
  const occupied = actionSending || backendBusy || ['receiving','analyzing','capturing'].includes(activity);
  el('importButton').disabled = !countdownOnline || occupied;
  el('captureButton').disabled = !countdownOnline || occupied || !cameraReady;
  el('captureButton').title = cameraReady ? '' : 'Caméra non détectée : vérifier son alimentation et sa connexion Wi-Fi.';
}
function countdownText(age, status, online) {
  if (!online) return 'Connexion au S3 en attente…';
  if (status === 'capturing') return 'Capture en cours…';
  if (status === 'receiving') return 'Réception de la photo…';
  if (status === 'analyzing') return 'Analyse en cours…';
  if (age === null) return 'En attente de la première photo…';
  const seconds = Math.max(0, Math.ceil((60000 - age) / 1000));
  if (seconds === 0) return 'En attente de la prochaine photo…';
  return String(Math.floor(seconds / 60)).padStart(2, '0') + ':' + String(seconds % 60).padStart(2, '0');
}
function ageText(ms) {
  const seconds = Math.max(0, Math.floor(ms / 1000));
  if (seconds < 5) return 'Analyse à l’instant';
  if (seconds < 60) return 'Analysée il y a ' + seconds + ' s';
  return 'Analysée il y a ' + Math.floor(seconds / 60) + ' min';
}
function updateAge() {
  const age = ageBase === null ? null : Math.max(0, ageBase + Date.now() - ageStart);
  if (age !== null) el('age').textContent = ageText(age);
  const cameraAge = cameraAgeProvided ? (cameraAgeBase === null ? null : Math.max(0, cameraAgeBase + Date.now() - cameraAgeStart)) : age;
  el('countdown').textContent = countdownText(cameraAge, countdownStatus, countdownOnline);
}
function statusMessage(data) {
  if (data.status === 'capturing') return ['Capture demandée à la caméra…', ''];
  if (data.status === 'receiving') return ['Réception de la photo…', ''];
  if (data.status === 'analyzing') return ['Analyse de la feuille en cours…', ''];
  if (data.status === 'error') return [data.message || 'Photo rejetée. En attente du prochain envoi.', 'warning'];
  if (data.has_result && data.age_ms > 120000) return ['Photo ancienne : en attente d’un nouvel envoi de la caméra.', 'warning'];
  return data.has_result ? ['Dernière analyse disponible · ' + (data.source === 'import' ? 'Image importée' : 'Photo caméra'), ''] : ['Importez une image ou attendez une photo de la caméra.', ''];
}
function renderStatus(data) {
  el('engine').hidden = data.engine !== 'desktop';
  countdownStatus = data.status; countdownOnline = true; updateAge();
  activity = data.status; backendBusy = data.action_busy === true; cameraReady = data.camera_ready === true;
  cameraAgeProvided = Object.prototype.hasOwnProperty.call(data, 'camera_age_ms');
  cameraAgeBase = Number.isFinite(data.camera_age_ms) && data.camera_age_ms >= 0 ? data.camera_age_ms : null;
  cameraAgeStart = Date.now(); updateAge(); updateControls();
  const [message, style] = statusMessage(data);
  el('status').textContent = message; el('banner').className = 'banner' + (style ? ' ' + style : '');
}
function validateResult(data) {
  return Array.isArray(data.classes) && data.classes.length === 3 &&
    Array.isArray(data.probabilities) && data.probabilities.length === 3 &&
    data.probabilities.every(v => Number.isFinite(v) && v >= 0 && v <= 1) &&
    Number.isInteger(data.predicted_index) && data.predicted_index >= 0 && data.predicted_index < 3 &&
    Number.isInteger(data.version) && data.version > 0 && Number.isInteger(data.boot_id) &&
    Number.isFinite(data.age_ms) && data.age_ms >= 0;
}
function renderResult(data, url) {
  el('photo').src = url; el('photo').hidden = false; el('empty').hidden = true;
  el('sequence').textContent = data.source === 'import' ? 'Image importée' : 'Photo caméra n° ' + data.sequence;
  el('actionMessage').textContent = '';
  el('dimensions').textContent = '320 × 240';
  el('prediction').textContent = labelFor(data.classes[data.predicted_index]);
  el('confidence').textContent = percent(data.probabilities[data.predicted_index]);
  for (let i = 0; i < 3; i++) {
    el('label'+i).textContent = labelFor(data.classes[i]);
    el('score'+i).textContent = percent(data.probabilities[i]);
    el('bar'+i).style.width = (Math.max(0, Math.min(1, data.probabilities[i])) * 100) + '%';
  }
  el('inference').textContent = Number(data.inference_ms).toFixed(1).replace('.', ',') + ' ms';
  el('count').textContent = data.accepted;
  ageBase = data.age_ms; ageStart = Date.now(); updateAge();
}
async function poll() {
  if (busy) return;
  clearTimeout(pollTimer); busy = true; el('refresh').disabled = true;
  const controller = new AbortController(), timeout = setTimeout(() => controller.abort(), 5000);
  try {
    const response = await fetch('/api/status', {cache:'no-store', signal:controller.signal});
    if (!response.ok) throw new Error('status');
    const data = await response.json();
    renderTelemetry(data);
    if (data.has_result) {
      if (!validateResult(data)) throw new Error('invalid result');
      if (data.version !== shownVersion || data.boot_id !== shownBoot) {
        const photo = await fetch('/photo.jpg?v=' + data.version + '&b=' + data.boot_id, {cache:'no-store', signal:controller.signal});
        if (photo.status === 409) return; // New frame arrived: request a matching pair next time.
        if (!photo.ok || photo.headers.get('X-PotatoIoT-Version') !== String(data.version) ||
            photo.headers.get('X-PotatoIoT-Boot') !== String(data.boot_id)) throw new Error('photo version');
        const url = URL.createObjectURL(await photo.blob());
        try {
          const image = new Image(); image.src = url; await image.decode();
          renderResult(data, url);
        } catch (error) { URL.revokeObjectURL(url); throw error; }
        if (photoUrl) URL.revokeObjectURL(photoUrl);
        photoUrl = url; shownVersion = data.version; shownBoot = data.boot_id;
      } else {
        ageBase = data.age_ms; ageStart = Date.now(); updateAge();
      }
    } else if (shownVersion !== 0) {
      // Device restarted: do not keep an old prediction visible as a fresh result.
      if (photoUrl) URL.revokeObjectURL(photoUrl);
      photoUrl = null; shownVersion = 0; shownBoot = null; ageBase = null;
      el('photo').hidden = true; el('empty').hidden = false;
      el('prediction').textContent = 'En attente d’une photo'; el('confidence').textContent = '—';
      el('sequence').textContent = 'En attente'; el('age').textContent = 'Aucune analyse pour le moment';
      el('inference').textContent = '—'; el('count').textContent = '0';
      for (let i=0;i<3;i++) { el('score'+i).textContent='—'; el('bar'+i).style.width='0%'; }
    }
    renderStatus(data);
  } catch (error) {
    countdownOnline = false; updateAge();
    el('connectionLabel').textContent = 'S3 hors ligne';
    el('soilFreshness').textContent = 'Hors ligne · dernière mesure conservée';
    updateControls();
    el('status').textContent = 'Connexion au S3 interrompue. Vérifiez la connexion au réseau local.';
    el('banner').className = 'banner offline';
  } finally {
    clearTimeout(timeout); busy = false; el('refresh').disabled = false;
    pollTimer = setTimeout(poll, 2000);
  }
}
async function calibrateSoil(point) {
  if (!countdownOnline || !soilFresh || calibrating) return;
  calibrating = true; updateSensorControls();
  const controller = new AbortController(), timeout = setTimeout(()=>controller.abort(),6000);
  try {
    const response = await fetch('/api/soil/calibrate?point='+point,{method:'POST',signal:controller.signal});
    const result = await response.json();
    if (!response.ok) throw new Error(result.error || 'Calibration refusée.');
    el('calibrationMessage').textContent = result.saved === false ? 'Référence conservée en mémoire, sauvegarde permanente indisponible.' : point === 'reset' ? 'Références effacées. Recommencez avec le sol sec, puis humide.' : 'Référence '+(point==='dry'?'sèche':'humide')+' enregistrée. Complétez les deux références pour obtenir un indice relatif.';
    await poll();
  } catch(error) { el('calibrationMessage').textContent = 'Enregistrement impossible : '+error.message; }
  finally { clearTimeout(timeout); calibrating=false; updateSensorControls(); }
}
async function jpegForImport(file) {
  if (!file || !['image/jpeg','image/png','image/webp'].includes(file.type)) throw new Error('Choisissez une image JPEG, PNG ou WebP.');
  if (file.size > 8 * 1024 * 1024) throw new Error('L’image doit faire moins de 8 Mo.');
  const bitmap = await createImageBitmap(file, {resizeWidth:320, resizeHeight:240, resizeQuality:'high'});
  try {
    const canvas = document.createElement('canvas'); canvas.width = 320; canvas.height = 240;
    canvas.getContext('2d').drawImage(bitmap, 0, 0, 320, 240);
    const encode = quality => new Promise(resolve => canvas.toBlob(resolve, 'image/jpeg', quality));
    let jpeg = await encode(0.85);
    if (jpeg && jpeg.size > 60 * 1024) jpeg = await encode(0.65);
    if (!jpeg || jpeg.size > 60 * 1024) throw new Error('Impossible de préparer cette image pour le S3.');
    return jpeg;
  } finally { bitmap.close(); }
}
async function submitAction(kind, file) {
  if (actionSending || backendBusy || !countdownOnline || (kind === 'capture' && !cameraReady)) return;
  actionSending = true; updateControls();
  const controller = new AbortController(), timeout = setTimeout(() => controller.abort(), 20000);
  try {
    let body;
    if (kind === 'import') {
      el('actionMessage').textContent = 'Préparation de l’image…';
      body = new FormData(); body.append('image', await jpegForImport(file), 'PotatoIoT_import.jpg');
    }
    el('actionMessage').textContent = kind === 'import' ? 'Envoi de l’image au S3…' : 'Demande de capture…';
    const response = await fetch('/api/' + kind, {method:'POST',body,signal:controller.signal});
    const result = await response.json();
    if (!response.ok) throw new Error(result.error || 'Action refusée par le S3.');
    backendBusy = true;
    el('actionMessage').textContent = kind === 'import' ? 'Image transmise. Le résultat apparaîtra ci-dessous.' : 'Capture demandée. En attente de la photo…';
    await poll();
  } catch(error) {
    el('actionMessage').textContent = error.name === 'AbortError' ? 'Délai dépassé. Vérifiez le résultat avant de réessayer.' : error.message;
  } finally { clearTimeout(timeout); actionSending = false; updateControls(); }
}
el('importButton').addEventListener('click', () => el('imageFile').click());
el('imageFile').addEventListener('change', event => { const file = event.target.files[0]; event.target.value = ''; if (file) submitAction('import',file); });
el('captureButton').addEventListener('click', () => submitAction('capture'));
el('refresh').addEventListener('click', poll);
el('calibrateDry').addEventListener('click',()=>calibrateSoil('dry'));
el('calibrateWet').addEventListener('click',()=>calibrateSoil('wet'));
el('calibrationReset').addEventListener('click',()=>calibrateSoil('reset'));
setInterval(updateAge, 1000);
poll();
