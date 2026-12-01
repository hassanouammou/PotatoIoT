// PotatoIoT: generated from web/index.html.
#pragma once
#include <Arduino.h>
static const char PotatoIoT_web_page[] PROGMEM = R"PotatoIoTHTML(<!doctype html>
<html lang="fr">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<meta name="theme-color" content="#126b46">
<title>PotatoIoT · Suivi des feuilles</title>
<style>
:root{color-scheme:light;--green:#126b46;--ink:#16392a;--muted:#5d7165;--line:#dce7df;--bg:#f3f7f4}
*{box-sizing:border-box}body{margin:0;background:var(--bg);color:var(--ink);font:16px/1.5 system-ui,-apple-system,"Segoe UI",sans-serif}button{font:inherit}header{background:#fff;border-bottom:1px solid var(--line)}.wrap{max-width:1120px;margin:auto;padding:0 24px}.top{min-height:88px;display:flex;align-items:center;justify-content:space-between;gap:16px}.brand{display:flex;align-items:center;gap:12px;font-size:24px;font-weight:750;letter-spacing:-.7px}.logo{width:44px;height:44px;background:var(--green);border-radius:14px;display:grid;place-items:center;color:#fff}.network{font-size:14px;color:var(--green);background:#eaf5ee;padding:7px 12px;border-radius:30px;font-weight:600}main{padding-top:36px!important;padding-bottom:32px!important}.intro{display:flex;justify-content:space-between;align-items:flex-start;gap:20px;margin-bottom:24px}h1{font-size:clamp(28px,4vw,38px);line-height:1.2;letter-spacing:-1px;margin:0 0 8px}p{margin:0}.muted{color:var(--muted)}button{border:1px solid #c6d8cb;background:#fff;border-radius:11px;color:var(--green);padding:10px 16px;font-weight:650;cursor:pointer;white-space:nowrap}button:hover{background:#eaf5ee}button:focus-visible{outline:3px solid #91c8a7;outline-offset:3px}button:disabled{opacity:.55;cursor:wait}.banner{display:flex;align-items:center;gap:12px;border:1px solid #cee1d3;background:#eaf5ee;border-radius:12px;padding:13px 16px;margin-bottom:24px}.dot{width:10px;height:10px;border-radius:50%;background:var(--green);flex:none}.banner.warning{background:#fff6df;border-color:#e9d9af}.warning .dot{background:#a77411}.banner.offline{background:#fbeeea;border-color:#e9cfc5}.offline .dot{background:#b24c31}.grid{display:grid;grid-template-columns:minmax(0,1.35fr) minmax(0,1fr);gap:24px;align-items:start}.card{background:#fff;border:1px solid var(--line);border-radius:18px;overflow:hidden}.cardhead{display:flex;align-items:center;justify-content:space-between;gap:12px;padding:19px 22px;border-bottom:1px solid var(--line)}h2{font-size:17px;margin:0;font-weight:650}.tag{font-size:14px;color:var(--muted)}.photo{aspect-ratio:4/3;position:relative;background:#e8efea;display:grid;place-items:center}.photo img{width:100%;height:100%;object-fit:contain;position:absolute}.empty{text-align:center;color:var(--muted);padding:24px}.empty svg{display:block;margin:0 auto 14px;color:#80a28c}.caption{padding:15px 22px;display:flex;justify-content:space-between;gap:12px;color:var(--muted);font-size:14px}.result{padding:24px}.eyebrow{font-size:14px;font-weight:650;color:var(--muted);margin-bottom:10px}.prediction{font-size:30px;line-height:1.15;font-weight:750;letter-spacing:-.7px;overflow-wrap:anywhere}.confidence{margin:10px 0 26px;font-size:17px;color:var(--muted)}.confidence strong{font-size:25px;color:var(--green);font-weight:750}.scores{display:grid;gap:17px}.scoreline{display:flex;justify-content:space-between;gap:10px;margin-bottom:6px;font-size:15px}.scoreline span:last-child{font-variant-numeric:tabular-nums;font-weight:650}.track{height:9px;background:#edf1ee;border-radius:10px;overflow:hidden}.bar{height:100%;width:0;background:var(--green);border-radius:10px;transition:width .35s ease}.bar.early{background:#b9882d}.bar.late{background:#bd6653}.metrics{border-top:1px solid var(--line);margin-top:25px;padding-top:20px;display:grid;grid-template-columns:1fr 1fr;gap:16px}.metriclabel{font-size:14px;color:var(--muted)}.metricvalue{font-size:21px;font-weight:700;font-variant-numeric:tabular-nums;margin-top:3px}.note{font-size:14px;color:var(--muted);margin-top:24px;max-width:780px}.footer{display:flex;justify-content:space-between;gap:16px;margin-top:28px;padding-top:20px;border-top:1px solid var(--line);font-size:14px;color:var(--muted)}[hidden]{display:none!important}@media(max-width:760px){.wrap{padding-left:16px;padding-right:16px}.top{min-height:74px}.brand{font-size:22px}.network{font-size:13px;padding:6px 10px}.grid{grid-template-columns:1fr;gap:18px}.intro{align-items:center}.intro .muted{font-size:15px}.intro button{padding:9px 12px;font-size:14px}main{padding-top:25px!important}.cardhead,.caption{padding-left:18px;padding-right:18px}.footer{flex-direction:column;gap:4px}.result{padding:21px}}@media(prefers-reduced-motion:reduce){.bar{transition:none}}
.countdown{display:flex;flex-wrap:wrap;align-items:center;justify-content:space-between;gap:8px 20px;margin:-8px 0 24px;padding:14px 18px;background:#fff;border:1px solid var(--line);border-radius:12px}.countdown strong{color:var(--green);font-variant-numeric:tabular-nums}.countdown small{display:block;color:var(--muted)}
</style>
<style>.actions{display:flex;flex-wrap:wrap;gap:10px;margin-bottom:8px}.actions .primary{background:var(--green);color:white}.actionmessage{min-height:24px;margin-bottom:20px;font-size:14px;color:var(--muted)}</style>
</head>
<body>
<header><div class="wrap top"><div class="brand"><span class="logo" aria-hidden="true"><svg width="28" height="28" viewBox="0 0 32 32" fill="none"><path d="M25 6C12 5 6 11 8 20c8 4 18-1 17-14Z" stroke="currentColor" stroke-width="2"/><path d="m7 26 12-13M12 21l-1-7m5 3 6-1" stroke="currentColor" stroke-width="2" stroke-linecap="round"/></svg></span>PotatoIoT</div><span class="network">Wi-Fi local · PotatoIoT</span></div></header>
<main class="wrap">
<div class="intro"><div><h1>Un regard sur vos feuilles.</h1><p class="muted">La dernière photo de votre caméra et son analyse.</p></div><button id="refresh" type="button">Actualiser</button></div>
<div class="banner" id="banner" role="status" aria-live="polite"><span class="dot" aria-hidden="true"></span><span id="status">Connexion au S3…</span></div>
<div class="actions"><button id="importButton" type="button" disabled>Importer une image</button><button id="captureButton" type="button" class="primary" disabled>Capturer maintenant</button><input id="imageFile" type="file" accept="image/jpeg,image/png,image/webp" hidden></div>
<p id="engine" class="muted" hidden>Mode PC : analyse avec le modèle INT8 sur cet ordinateur. Capture ESP32 indisponible ici.</p>
<p id="actionMessage" class="actionmessage" role="status" aria-live="polite">L’import fonctionne sans caméra. Pour capturer, connecter la caméra et le S3 au même réseau Wi-Fi.</p>
<div class="countdown"><div><span>Prochaine photo estimée</span><small>Environ 60 secondes après la dernière analyse reçue.</small></div><strong id="countdown">En attente de la première photo…</strong></div>
<div class="grid">
<section class="card" aria-labelledby="photoTitle"><div class="cardhead"><h2 id="photoTitle">Dernière photo analysée</h2><span class="tag" id="sequence">En attente</span></div><div class="photo"><div class="empty" id="empty"><svg width="58" height="58" viewBox="0 0 64 64" fill="none" aria-hidden="true"><rect x="7" y="15" width="50" height="37" rx="7" stroke="currentColor" stroke-width="2"/><path d="m20 15 4-6h16l4 6" stroke="currentColor" stroke-width="2"/><circle cx="32" cy="33" r="11" stroke="currentColor" stroke-width="2"/></svg><strong>Aucune photo reçue</strong><p>La prochaine capture apparaîtra ici.</p></div><img id="photo" alt="Dernière feuille photographiée et analysée par PotatoIoT" hidden></div><div class="caption"><span id="age">Aucune analyse pour le moment</span><span id="dimensions">Caméra</span></div></section>
<section class="card" aria-labelledby="resultTitle"><div class="cardhead"><h2 id="resultTitle">Résultat de l’analyse</h2><span class="tag">PotatoIoT V2</span></div><div class="result"><div class="eyebrow">Classe prédite</div><div class="prediction" id="prediction">En attente d’une photo</div><p class="confidence"><strong id="confidence">—</strong> <span id="scoreDescription">score du modèle</span></p><div class="scores" aria-label="Scores par classe"><div><div class="scoreline"><span id="label0">Feuille saine</span><span id="score0">—</span></div><div class="track"><div class="bar" id="bar0"></div></div></div><div><div class="scoreline"><span id="label1">Alternariose</span><span id="score1">—</span></div><div class="track"><div class="bar early" id="bar1"></div></div></div><div><div class="scoreline"><span id="label2">Mildiou</span><span id="score2">—</span></div><div class="track"><div class="bar late" id="bar2"></div></div></div></div><div class="metrics"><div><div class="metriclabel">Temps d’inférence</div><div class="metricvalue" id="inference">—</div></div><div><div class="metriclabel">Photos analysées</div><div class="metricvalue" id="count">0</div></div></div></div></section>
</div><p class="note">La caméra prend une photo environ chaque minute. Cette page se met à jour automatiquement. Les scores correspondent uniquement à la photo affichée.</p><div class="footer"><span>PotatoIoT · Suivi des feuilles de pomme de terre</span><span>Connexion locale, sans Internet</span></div>
</main>
<script>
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
function updateControls() {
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
    updateControls();
    el('status').textContent = 'Connexion au S3 interrompue. Vérifiez la connexion au réseau local.';
    el('banner').className = 'banner offline';
  } finally {
    clearTimeout(timeout); busy = false; el('refresh').disabled = false;
    pollTimer = setTimeout(poll, 2000);
  }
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
setInterval(updateAge, 1000);
poll();
</script>
</body></html>
)PotatoIoTHTML";
