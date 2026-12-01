// PotatoIoT: generated from web/index.html.
#pragma once
#include <Arduino.h>
static const char PotatoIoT_web_page[] PROGMEM = R"PotatoIoTHTML(<!doctype html>
<html lang="fr">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<meta name="theme-color" content="#173d32">
<title>PotatoIoT · Observatoire</title>
<style>:root{color-scheme:light;--green:#254e40;--dark:#173d32;--ink:#263d34;--muted:#7b857f;--line:#e5e9e2;--bg:#f6f7f2;--amber:#b58a54;--red:#ae7360}
*{box-sizing:border-box}html{scroll-behavior:smooth;scroll-padding-top:90px}body{margin:0;background:var(--bg);color:var(--ink);font:14px/1.6 "Segoe UI",system-ui,-apple-system,sans-serif}a{color:inherit;text-decoration:none}button{font:inherit}button:focus-visible,a:focus-visible{outline:3px solid #95bba8;outline-offset:4px}[hidden]{display:none!important}
.sidebar{position:fixed;inset:0 auto 0 0;width:235px;background:#fff;border-right:1px solid var(--line);padding:33px 23px;display:flex;flex-direction:column}.brand{display:flex;align-items:center;gap:12px;font-size:23px;font-weight:700;letter-spacing:-1px}.brand small{display:block;font-size:8px;letter-spacing:1.8px;font-weight:600;color:var(--muted);margin-top:1px}.monogram{display:grid;place-items:center;width:40px;height:45px;background:var(--dark);color:#fff;font-family:Georgia,serif;font-size:32px;border-radius:13px 3px 13px 3px;position:relative}.monogram span{color:#aac4a7;position:absolute;right:6px;bottom:2px}.nav-label{font-size:9px;letter-spacing:1.8px;color:#939a92;font-weight:700;margin:60px 12px 15px}.sidebar nav{display:grid;gap:7px}.sidebar nav a{padding:12px 15px;border-radius:7px;color:#77827a;font-size:13px}.sidebar nav a:hover{background:#f5f7f2}.sidebar nav .active{color:var(--green);background:#ecf2e8;font-weight:650;display:flex;align-items:center;gap:10px}.nav-mark{height:7px;width:7px;background:var(--green);border-radius:2px}.sidebar-note{margin-top:auto;border-top:1px solid var(--line);padding:25px 9px 0}.sidebar-note strong{display:block;font-size:13px;margin:10px 0 5px}.sidebar-note p{font-size:12px;color:var(--muted);margin:0}.live-dot{display:inline-block;width:7px;height:7px;border-radius:50%;background:#8ba887}.device-label{font-size:8px;letter-spacing:1.6px;color:#94a193;margin-top:22px}
.workspace{margin-left:235px}.topbar{height:75px;padding:0 42px;display:flex;align-items:center;justify-content:space-between;border-bottom:1px solid var(--line);background:rgba(255,255,255,.75);font-size:12px}.breadcrumb{color:var(--muted)}.slash{margin:0 14px;color:#b7beb4}.connection{border:1px solid var(--line);padding:6px 12px;border-radius:20px;font-size:11px;color:var(--muted)}main{max-width:1450px;margin:auto;padding:38px 42px 0}.intro{display:flex;justify-content:space-between;align-items:center;gap:20px;margin-bottom:25px}.eyebrow{font-size:9px;font-weight:700;letter-spacing:1.7px;color:#83937b;margin-bottom:9px}h1{font-size:clamp(26px,3vw,36px);letter-spacing:-1.4px;font-weight:600;line-height:1.25;margin:0 0 8px}h1 span{color:#91a584}h2{font-size:19px;font-weight:600;letter-spacing:-.5px;line-height:1.3;margin:0}p{margin:0}.muted{color:var(--muted);font-size:12px}.button{border-radius:6px;padding:10px 15px;font-size:11px;font-weight:650;cursor:pointer;transition:background .2s;border:1px solid #dce4d8;white-space:nowrap}.button.secondary{background:#fff;color:var(--green)}.button.primary{background:var(--green);border-color:var(--green);color:#fff}.button:hover{filter:brightness(.96)}button:disabled{opacity:.45;cursor:not-allowed}.banner{font-size:11px;color:var(--green);display:flex;gap:8px;align-items:center;margin:0 0 22px;min-height:18px}.dot{height:6px;width:6px;flex:none;border-radius:50%;background:#7a9b75}.banner.offline,.banner.warning{color:#9b663f}.offline .dot,.warning .dot{background:#bc8a59}
.kpis{display:grid;grid-template-columns:repeat(4,minmax(0,1fr));gap:17px;margin-bottom:25px}.kpi{padding:21px 22px;background:#fff;border:1px solid var(--line);border-radius:10px;min-height:155px}.kpi.featured{background:var(--dark);color:#f9faf6;border:0;position:relative;overflow:hidden}.featured:after{content:"";position:absolute;width:145px;height:145px;border:1px solid #41604b;border-radius:100%;right:-50px;bottom:-65px;pointer-events:none}.kpi-top{font-size:9px;letter-spacing:1px;color:var(--muted);display:flex;justify-content:space-between;align-items:center;gap:6px}.featured .kpi-top{color:#b0c4af}.tiny-live{font-size:7px;border:1px solid #55715d;padding:2px 5px;border-radius:3px;letter-spacing:.9px}.kpi-index{font:12px Georgia,serif;color:#c9d1c2}.kpi-number{font-size:37px;letter-spacing:-1.5px;font-weight:600;font-variant-numeric:tabular-nums;line-height:1.25;margin:15px 0 5px}.kpi-number.small{font-size:26px;letter-spacing:-1px;margin-top:21px;margin-bottom:12px}.kpi-caption{font-size:10px;color:var(--muted)}.featured .kpi-caption{color:#b3c5b3}.moisture-track{height:3px;background:#41604b;width:100%;margin-top:13px;border-radius:3px}.moisture-track div{height:100%;width:0;background:#c4d6ae;border-radius:3px;transition:width .5s}
.card{border:1px solid var(--line);border-radius:10px;background:#fff;overflow:hidden}.cardhead{padding:22px 24px 16px;display:flex;justify-content:space-between;align-items:center;gap:12px}.cardhead .eyebrow{margin-bottom:6px}.pill{font-size:10px;background:#f4f6f0;padding:4px 9px;border:1px solid #e8ece3;border-radius:5px;color:#7e8c78;white-space:nowrap}.soil-grid{display:grid;grid-template-columns:minmax(0,1.7fr) minmax(265px,1fr);gap:23px;margin-bottom:32px}.chart-summary{display:flex;align-items:baseline;gap:9px;padding:0 24px}.chart-summary>strong{font-size:32px;font-weight:600;letter-spacing:-1px}.chart-freshness{margin-left:auto;font-size:10px;color:var(--muted)}.chart-container{display:flex;gap:14px;padding:15px 24px 0 18px;height:168px}.chart-labels{display:flex;flex-direction:column;justify-content:space-between;padding:0 0 3px;font-size:9px;color:#9ba395;min-width:25px;text-align:right;font-variant-numeric:tabular-nums}#soilChart{width:100%;height:100%;overflow:visible}.chart-timeline{display:flex;justify-content:space-between;font-size:9px;color:#9ba395;padding:10px 24px 19px 58px}.soil-summary{display:grid;grid-template-columns:repeat(4,1fr);padding:15px 24px;background:#fbfcf8;border-top:1px solid #eef0e9;gap:8px}.soil-summary span{display:block;font-size:10px;color:var(--muted)}.soil-summary strong{font-size:15px;font-weight:600;font-variant-numeric:tabular-nums}.calibration{padding:24px}.calibration h2{font-size:22px;max-width:240px;margin-bottom:11px}.calibration>.muted{font-size:11px;margin-bottom:17px;line-height:1.7}.sensor-line{display:flex;justify-content:space-between;border-bottom:1px solid #f0f2ec;padding:8px 0;font-size:10px;color:var(--muted);gap:8px}.sensor-line strong{font-weight:600;color:var(--ink);font-variant-numeric:tabular-nums}.calibration-actions{display:flex;flex-wrap:wrap;gap:7px;margin-top:17px}.calibration-actions .button{padding:8px 9px;font-size:10px}.calibration-message{font-size:10px;color:var(--muted);line-height:1.7;margin-top:10px}.text-button{background:none;border:0;padding:0;color:#87937f;font-size:10px;text-decoration:underline;text-underline-offset:3px;cursor:pointer;margin-top:9px}
.vision-heading{display:flex;justify-content:space-between;align-items:center;gap:15px;margin-bottom:10px}.vision-heading h2{font-size:25px;letter-spacing:-.9px}.actions{display:flex;gap:9px;flex-wrap:wrap}.actionmessage{font-size:10px;color:var(--muted);margin-bottom:17px;min-height:16px}.grid{display:grid;grid-template-columns:minmax(0,1.4fr) minmax(0,1fr);gap:23px;align-items:stretch}.photo-card .cardhead{border-bottom:1px solid var(--line)}.photo{position:relative;aspect-ratio:4/3;max-height:350px;display:grid;place-items:center;background:#eaf0e5;background-image:linear-gradient(135deg,#e7ecdf,#f1f3e9)}.photo img{position:absolute;width:100%;height:100%;object-fit:contain}.empty{text-align:center;padding:20px;color:#8c9e80;font-size:12px}.empty strong{display:block;color:#6c8061;font-weight:600}.empty p{font-size:10px;margin-top:4px}.empty-frame{width:48px;height:35px;border:1px solid #a9b69b;border-radius:5px;margin:0 auto 15px;position:relative}.empty-frame:after{content:"";display:block;border:1px solid #a9b69b;width:14px;height:14px;border-radius:50%;position:absolute;left:15px;top:9px}.caption{display:flex;justify-content:space-between;padding:13px 24px;font-size:10px;color:var(--muted)}.result{padding:10px 24px 23px}.prediction{font-size:29px;font-weight:600;line-height:1.3;letter-spacing:-1px;margin:8px 0}.confidence{display:flex;align-items:baseline;gap:8px;margin-bottom:25px;color:var(--muted);font-size:10px}.confidence strong{font-size:24px;font-weight:500;color:var(--green);letter-spacing:-.6px}.scores{display:grid;gap:17px}.scoreline{display:flex;justify-content:space-between;gap:10px;font-size:11px;margin-bottom:6px}.scoreline span:last-child{font-variant-numeric:tabular-nums;color:var(--muted)}.track{height:5px;border-radius:5px;background:#f0f2ec;overflow:hidden}.bar{height:100%;width:0;border-radius:5px;background:#73946b;transition:width .4s}.bar.early{background:var(--amber)}.bar.late{background:var(--red)}.metrics{display:grid;grid-template-columns:1fr 1fr;border-top:1px solid var(--line);gap:15px;margin-top:25px;padding-top:17px}.metriclabel{font-size:10px;color:var(--muted)}.metricvalue{font-size:18px;font-weight:600;font-variant-numeric:tabular-nums;margin-top:2px}.countdown{padding:14px 18px;margin:14px 0 28px;background:#edf1e8;border:1px solid #e2e8db;border-radius:7px;display:flex;align-items:center;justify-content:space-between;gap:15px;font-size:11px}.countdown small{display:block;color:var(--muted);font-size:9px}.countdown strong{font-size:15px;font-variant-numeric:tabular-nums;color:var(--green)}.bottom-grid{display:grid;grid-template-columns:1.4fr 1fr;gap:23px}.distribution,.system-card{padding:23px 24px}.distribution .muted{font-size:10px;margin:9px 0 17px}.distribution-row{display:grid;grid-template-columns:90px 1fr 32px;gap:14px;align-items:center;margin:14px 0;font-size:11px}.distribution-row strong{text-align:right;font-weight:600;font-variant-numeric:tabular-nums}.system-row{display:flex;justify-content:space-between;gap:12px;padding:11px 0;border-bottom:1px solid #f0f2ec;font-size:10px;color:var(--muted)}.system-row:first-of-type{margin-top:10px}.system-row:last-child{border:0}.system-row strong{color:var(--ink);font-weight:600;font-variant-numeric:tabular-nums}footer{display:flex;align-items:center;justify-content:space-between;gap:15px;padding:30px 0;font-size:9px;color:#96a08f}footer strong{font-size:15px;color:var(--green);letter-spacing:-.5px}footer strong span{color:#96a97f}
@media(min-width:1600px){main{padding-top:44px}.kpi{min-height:167px}.photo{max-height:410px}}
@media(max-width:1200px){.sidebar{width:195px;padding:30px 15px}.workspace{margin-left:195px}main{padding:30px 25px 0}.topbar{padding:0 25px}.kpis{gap:12px}.kpi{padding:18px 15px}.kpi-top{font-size:8px}.soil-grid{gap:16px;grid-template-columns:1.4fr 1fr}.calibration{padding:20px}.grid{gap:16px}.cardhead{padding:19px}.result{padding:8px 19px 20px}.kpi-number.small{font-size:23px}}
@media(max-width:980px){.sidebar{width:73px;padding:25px 14px}.brand>span:last-child,.nav-label,.sidebar-note,.sidebar nav{display:none}.workspace{margin-left:73px}.soil-grid{grid-template-columns:1.5fr 1fr}.kpi-number{font-size:31px}.intro h1{font-size:29px}.topbar{height:65px}.bottom-grid{gap:16px}}
@media(max-width:720px){.sidebar{display:none}.workspace{margin-left:0}.topbar{height:58px;padding:0 18px;font-size:10px}main{padding:25px 18px 0}.intro{align-items:flex-start}.intro .button{padding:9px;font-size:9px}.intro h1{font-size:26px;max-width:235px}.eyebrow{font-size:8px;letter-spacing:1.2px}.intro>.muted{font-size:11px}.kpis{grid-template-columns:1fr 1fr;gap:12px}.kpi{min-height:145px}.soil-grid,.grid,.bottom-grid{grid-template-columns:1fr;gap:16px}.vision-heading{align-items:flex-start;flex-direction:column}.vision-heading h2{font-size:23px}.actions{width:100%}.actions .button{flex:1}.calibration h2{max-width:none}.calibration-actions .button{flex:1}.photo{max-height:none}.chart-summary{flex-wrap:wrap}.chart-freshness{font-size:9px}.chart-container{height:150px}.soil-summary{padding:15px 18px}.soil-summary span{font-size:9px}.countdown{align-items:flex-start}.countdown strong{font-size:12px;text-align:right}footer{flex-wrap:wrap;justify-content:flex-start}footer span:last-child{margin-left:auto}}
@media(prefers-reduced-motion:reduce){html{scroll-behavior:auto}*{transition:none!important}}
</style>
</head>
<body>
<aside class="sidebar">
  <a class="brand" href="#overview" aria-label="PotatoIoT accueil"><span class="monogram">P<span>.</span></span><span>PotatoIoT<small>OBSERVATOIRE CONNECTÉ</small></span></a>
  <div class="nav-label">ESPACE DE CULTURE</div>
  <nav aria-label="Navigation principale"><a class="active" href="#overview"><span class="nav-mark"></span>Vue d’ensemble</a><a href="#soil">Humidité du sol</a><a href="#vision">Analyse des feuilles</a><a href="#system">État du système</a></nav>
  <div class="sidebar-note"><span class="live-dot"></span><strong>Du terrain à la donnée.</strong><p>Une vue commune sur vos feuilles et votre sol.</p><div class="device-label">POTATOIOT-S3 / CAM</div></div>
</aside>
<div class="workspace" id="overview">
<header class="topbar"><div><span class="breadcrumb">Votre espace</span><span class="slash">/</span><strong>Vue d’ensemble</strong></div><span class="connection" id="connectionLabel">Connexion en cours</span></header>
<main>
  <section class="intro"><div><div class="eyebrow">OBSERVER. COMPRENDRE. CULTIVER.</div><h1>Votre culture, en direct<span>.</span></h1><p class="muted">Les feuilles, le sol et les signaux qui comptent.</p></div><button id="refresh" class="button secondary" type="button">Actualiser les données</button></section>
  <div class="banner" id="banner" role="status" aria-live="polite"><span class="dot"></span><span id="status">Connexion au S3…</span></div>
  <section class="kpis" aria-label="Indicateurs en direct">
    <article class="kpi featured"><div class="kpi-top">HUMIDITÉ DU SOL<span class="tiny-live">DIRECT</span></div><div class="kpi-number" id="soilPercent">—</div><div class="kpi-caption" id="soilCaption">En attente du capteur</div><div class="moisture-track"><div id="soilFill"></div></div></article>
    <article class="kpi"><div class="kpi-top">ANALYSES RÉALISÉES<span class="kpi-index">01</span></div><div class="kpi-number" id="totalAnalyses">0</div><div class="kpi-caption">Depuis le démarrage du S3</div></article>
    <article class="kpi"><div class="kpi-top">INFÉRENCE MOYENNE<span class="kpi-index">02</span></div><div class="kpi-number small" id="averageInference">—</div><div class="kpi-caption">Calcul du modèle sur le S3</div></article>
    <article class="kpi"><div class="kpi-top">LIAISON CAMÉRA<span class="kpi-index">03</span></div><div class="kpi-number small" id="cameraState">En attente</div><div class="kpi-caption" id="cameraHint">Dernier contact Wi-Fi</div></article>
  </section>
  <section class="soil-grid" id="soil">
    <article class="card chart-card"><div class="cardhead"><div><div class="eyebrow">LE SOL SOUS OBSERVATION</div><h2>Évolution de l’humidité</h2></div><span class="pill" id="chartUnit">Mesure brute</span></div><div class="chart-summary"><strong id="soilReading">—</strong><span class="muted" id="soilReadingUnit">points ADC · GPIO4</span><span class="chart-freshness" id="soilFreshness">Aucune mesure</span></div><div class="chart-container"><div class="chart-labels"><span id="axisTop">4095</span><span id="axisMid">2048</span><span>0</span></div><svg id="soilChart" viewBox="0 0 600 160" preserveAspectRatio="none" role="img" aria-label="Historique réel de l’humidité du sol"><path d="M0 8H600M0 80H600M0 152H600" stroke="#e6ebe7" stroke-dasharray="3 5" fill="none"/></svg></div><div class="chart-timeline"><span id="historyRange">Historique en cours de constitution</span><span>Maintenant</span></div><div class="soil-summary"><div><span>Minimum</span><strong id="soilMin">—</strong></div><div><span>Moyenne</span><strong id="soilMean">—</strong></div><div><span>Maximum</span><strong id="soilMax">—</strong></div><div><span>Mesures reçues</span><strong id="soilSamples">0</strong></div></div></article>
    <article class="card calibration"><div class="eyebrow">CAPTEUR HW-080</div><h2>Des mesures qui ont du sens.</h2><p class="muted">Enregistrez deux références avec le même sol. Le pourcentage sera un indice relatif à ces références.</p><div class="sensor-line"><span>Sortie analogique</span><strong id="rawValue">—</strong></div><div class="sensor-line"><span>Seuil matériel · GPIO5</span><strong id="digitalValue">—</strong></div><div class="sensor-line"><span>Référence sèche / humide</span><strong id="calibrationValues">— / —</strong></div><div class="calibration-actions"><button id="calibrateDry" class="button secondary" type="button" disabled>Mémoriser sol sec</button><button id="calibrateWet" class="button secondary" type="button" disabled>Mémoriser sol humide</button></div><p class="calibration-message" id="calibrationMessage" role="status" aria-live="polite">Placez la sonde en terre sèche, puis en terre humide, avant chaque enregistrement.</p><button id="calibrationReset" class="text-button" type="button" disabled>Réinitialiser les références</button></article>
  </section>
  <section id="vision" class="vision-heading"><div><div class="eyebrow">VISION EMBARQUÉE</div><h2>Une feuille. Une analyse.</h2></div><div class="actions"><button id="importButton" class="button secondary" type="button" disabled>Importer une image</button><button id="captureButton" class="button primary" type="button" disabled>Capturer maintenant</button><input id="imageFile" type="file" accept="image/jpeg,image/png,image/webp" hidden></div></section>
  <p id="engine" class="muted" hidden>Mode PC : modèle INT8 sur cet ordinateur. Capteur et capture ESP32 indisponibles ici.</p>
  <p id="actionMessage" class="actionmessage" role="status" aria-live="polite">La caméra et le S3 utilisent le même réseau Wi-Fi.</p>
  <div class="grid">
    <section class="card photo-card" aria-labelledby="photoTitle"><div class="cardhead"><h2 id="photoTitle">Dernière observation</h2><span class="pill" id="sequence">En attente</span></div><div class="photo"><div class="empty" id="empty"><div class="empty-frame"></div><strong>La prochaine feuille, ici.</strong><p>Capturez une image ou importez une photo.</p></div><img id="photo" alt="Photo réelle analysée par PotatoIoT" hidden></div><div class="caption"><span id="age">Aucune analyse pour le moment</span><span id="dimensions">Caméra</span></div></section>
    <section class="card" aria-labelledby="resultTitle"><div class="cardhead"><h2 id="resultTitle">Lecture de la feuille</h2><span class="pill">PotatoIoT V2</span></div><div class="result"><div class="eyebrow">CLASSE PRÉDITE</div><div class="prediction" id="prediction">En attente d’une photo</div><p class="confidence"><strong id="confidence">—</strong><span id="scoreDescription">score du modèle</span></p><div class="scores" aria-label="Scores par classe"><div><div class="scoreline"><span id="label0">Feuille saine</span><span id="score0">—</span></div><div class="track"><div class="bar" id="bar0"></div></div></div><div><div class="scoreline"><span id="label1">Alternariose</span><span id="score1">—</span></div><div class="track"><div class="bar early" id="bar1"></div></div></div><div><div class="scoreline"><span id="label2">Mildiou</span><span id="score2">—</span></div><div class="track"><div class="bar late" id="bar2"></div></div></div></div><div class="metrics"><div><div class="metriclabel">Dernière inférence</div><div class="metricvalue" id="inference">—</div></div><div><div class="metriclabel">Photos analysées</div><div class="metricvalue" id="count">0</div></div></div></div></section>
  </div>
  <div class="countdown"><span>Prochaine photo estimée <small>Intervalle automatique d’environ 60 secondes</small></span><strong id="countdown">En attente de la première photo…</strong></div>
  <section class="bottom-grid" id="system"><article class="card distribution"><div class="eyebrow">DEPUIS LE DÉMARRAGE</div><h2>Répartition des prédictions</h2><p class="muted">Caméra et imports. Ces comptes décrivent les sorties du modèle.</p><div class="distribution-row"><span>Feuille saine</span><div class="track"><div id="distribution0" class="bar"></div></div><strong id="classCount0">0</strong></div><div class="distribution-row"><span>Alternariose</span><div class="track"><div id="distribution1" class="bar early"></div></div><strong id="classCount1">0</strong></div><div class="distribution-row"><span>Mildiou</span><div class="track"><div id="distribution2" class="bar late"></div></div><strong id="classCount2">0</strong></div></article><article class="card system-card"><div class="eyebrow">ÉTAT DU SYSTÈME</div><h2>Le terrain reste connecté.</h2><div class="system-row"><span>Wi-Fi · signal reçu</span><strong id="wifiSignal">—</strong></div><div class="system-row"><span>Durée de fonctionnement</span><strong id="uptime">—</strong></div><div class="system-row"><span>Mémoire disponible</span><strong id="freeMemory">—</strong></div><div class="system-row"><span>Photos rejetées</span><strong id="rejectedCount">0</strong></div></article></section>
  <footer><strong>PotatoIoT<span>.</span></strong><span>Mesures locales · Actualisation toutes les 2 secondes</span><span>Observer avant d’agir.</span></footer>
</main></div>
<script>'use strict';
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
</script>
</body>
</html>
)PotatoIoTHTML";
