'use strict';
const el = id => document.getElementById(id);
const labels = ['Feuille saine','Alternariose','Mildiou'];
const fmt = (value, digits=0) => Number.isFinite(value) ? value.toLocaleString('fr-FR',{maximumFractionDigits:digits}) : '—';
let payload = null, fetchedAt = 0, polling = false, timer, apiAvailable = false;
let photoIdentity = '', shownPhoto = null, photoLoadedAt = 0;
let actionSending=false, pendingRequest=null;
function deviceOnline() { return !!(apiAvailable && payload && payload.latest && elapsed(cloudNow(),payload.latest.received_at_ms)<20000); }
function updateControls() {
  const latest=payload && payload.latest, remote=latest && latest.remote_action;
  const active=remote && ['queued','running'].includes(remote.state) && cloudNow()/1000-remote.issued_at<60;
  const cooldown=payload && payload.last_request && cloudNow()<payload.last_request.lock_until*1000;
  const disabled=!deviceOnline() || actionSending || !!pendingRequest || active || cooldown;
  el('importButton').disabled=!!disabled;
  el('captureButton').disabled=!!(disabled || !latest || latest.camera_ready!==true);
  el('captureButton').title=!deviceOnline()?'S3 hors ligne : résultats archivés disponibles.':latest.camera_ready!==true?'Caméra indisponible.':'';
}
function updateRequest() {
  if(!pendingRequest || !payload)return;
  const remote=payload.latest && payload.latest.remote_action;
  const photo=payload.photos.find(p=>p.remote_request_id===pendingRequest.request_id);
  if(photo) {
    el('actionMessage').textContent='Analyse terminée et photo enregistrée dans AWS.';pendingRequest=null;
  } else if(remote && remote.request_id===pendingRequest.request_id && remote.state==='error') {
    el('actionMessage').textContent='Action refusée ou interrompue par le S3 : '+(remote.message||'réessayez.');pendingRequest=null;
  } else if(cloudNow()/1000-pendingRequest.issued_at>=65) {
    el('actionMessage').textContent='Délai dépassé. Les résultats archivés restent disponibles. Vérifiez le circuit avant de réessayer.';pendingRequest=null;
  } else if(remote && remote.request_id===pendingRequest.request_id && remote.state==='complete') {
    el('actionMessage').textContent='Analyse terminée sur le S3. Enregistrement de la photo dans AWS…';
  }
}
function elapsed(now, then) { return Math.max(0, now-then); }
function cloudNow() { return payload ? payload.server_time_ms+elapsed(Date.now(),fetchedAt) : Date.now(); }
function updateAges() {
  const latest = payload && payload.latest;
  if (!latest) return;
  const age = elapsed(cloudNow(),latest.received_at_ms), online = age < 20000;
  if (apiAvailable) el('connectionLabel').textContent = online ? 'S3 connecté · AWS IoT' : 'S3 hors ligne · archives AWS';
  el('deviceState').textContent = online ? 'Connecté' : 'Hors ligne';
  el('deviceHint').textContent = 'Dernier message : '+fmt(Math.floor(age/1000))+' s';
  if (apiAvailable) {
    el('banner').className = 'banner'+(online?'':' offline');
    el('status').textContent = online ? 'Données réelles reçues par AWS. Capture et import disponibles quand le circuit est prêt.' : 'Le S3 ne transmet plus. Les dernières observations restent consultables.';
  }
  const soil = latest.soil || {};
  el('soilFreshness').textContent = soil.available ? 'Mesure : '+fmt(Math.floor((age+(soil.age_ms||0))/1000))+' s' : 'Capteur indisponible';
  const photo = shownPhoto;
  if (photo) el('photoAge').textContent = 'Observation du '+new Date(photo.timestamp*1000).toLocaleString('fr-FR');
  const vision = latest.vision || {};
  const cameraAge = vision.source === 'camera' && Number.isFinite(vision.age_ms) ? vision.age_ms+age : null;
  const remaining = cameraAge === null ? null : Math.max(0,Math.ceil((60000-cameraAge)/1000));
  el('countdown').textContent = !online ? 'S3 hors ligne' : remaining === null ? 'En attente de la caméra' : remaining===0 ? 'En attente de la prochaine photo' : '00:'+String(remaining).padStart(2,'0');
  updateRequest();updateControls();
}
function renderChart(history, relative) {
  const samples = history.filter(p=>p.soil && p.soil.available && Number.isFinite(relative?p.soil.percent:p.soil.raw));
  const values = samples.map(p=>relative?p.soil.percent:p.soil.raw), max = relative?100:4095;
  const start = samples.length ? samples[0].received_at_ms : 0;
  const span = samples.length>1 ? Math.max(1,samples.at(-1).received_at_ms-start) : 1;
  const coords = samples.map((p,i)=>[(600*(p.received_at_ms-start)/span).toFixed(1),(152-144*Math.max(0,Math.min(max,values[i]))/max).toFixed(1)]);
  const points = coords.map(p=>p.join(',')).join(' ');
  el('soilChart').innerHTML = '<path d="M0 8H600M0 80H600M0 152H600" stroke="#e6ebe7" stroke-dasharray="3 5" fill="none"/>'+(coords.length>1?'<polygon points="'+coords[0][0]+',152 '+points+' '+coords.at(-1)[0]+',152" fill="#edf3e7"/><polyline points="'+points+'" fill="none" stroke="#73946b" stroke-width="2.5"/>':'');
  for(const [id,fn] of [['soilMin',v=>Math.min(...v)],['soilMean',v=>v.reduce((a,b)=>a+b,0)/v.length],['soilMax',v=>Math.max(...v)]])
    el(id).textContent = values.length ? fmt(fn(values),relative?1:0)+(relative?' %':' ADC') : '—';
  el('soilSamples').textContent=values.length;
  el('historyRange').textContent=samples.length?'Fenêtre AWS : '+fmt(span/60000,1)+' min':'En attente de mesures';
  el('axisTop').textContent=relative?'100 %':'4095';el('axisMid').textContent=relative?'50 %':'2048';
  el('chartUnit').textContent=relative?'Humidité relative · %':'Mesure brute · ADC';
}
function renderTelemetry(data) {
  const latest = data.latest;
  if (!latest) { el('status').textContent='Aucune mesure archivée. Allumez le S3 pour commencer.'; return; }
  const soil=latest.soil||{}, system=latest.system||{}, photos=data.photos;
  const calibrated=soil.calibrated===true && Number.isFinite(soil.percent), available=soil.available===true;
  el('soilPercent').textContent=available&&calibrated?fmt(soil.percent,1)+' %':'—';
  el('soilCaption').textContent=!available?'Capteur indisponible':calibrated?'Indice relatif au sol calibré':'Calibration requise · ADC '+fmt(soil.raw);
  el('soilFill').style.width=available&&calibrated?Math.max(0,Math.min(100,soil.percent))+'%':'0%';
  el('rawValue').textContent=available?fmt(soil.raw)+' / 4095':'—';
  el('digitalValue').textContent=available&&[0,1].includes(soil.digital)?'Niveau '+(soil.digital?'haut':'bas'):'—';
  el('calibrationState').textContent=calibrated?'Enregistrée sur le S3':'À réaliser localement';
  el('soilReading').textContent=available?fmt(calibrated?soil.percent:soil.raw,calibrated?1:0)+(calibrated?' %':''):'—';
  el('soilReadingUnit').textContent=calibrated?'humidité relative calibrée':'points ADC · GPIO4';
  renderChart(data.history,calibrated);
  el('totalAnalyses').textContent=photos.length;
  const timings=photos.map(p=>p.inference_ms).filter(Number.isFinite);
  el('averageInference').textContent=timings.length?fmt(timings.reduce((a,b)=>a+b,0)/timings.length,1)+' ms':'—';
  el('wifiSignal').textContent=Number.isFinite(system.wifi_rssi)?system.wifi_rssi+' dBm':'—';
  const minutes=Math.floor((latest.uptime_ms||0)/60000);
  el('uptime').textContent=Math.floor(minutes/60)+' h '+minutes%60+' min';
  el('freeMemory').textContent=Number.isFinite(system.free_heap)?fmt(system.free_heap/1024)+' Kio':'—';
  el('rejectedCount').textContent=latest.vision ? latest.vision.rejected : '—';
  const counts=[0,0,0];photos.forEach(p=>{if(Number.isInteger(p.predicted_index)&&p.predicted_index>=0&&p.predicted_index<3)counts[p.predicted_index]++;});
  counts.forEach((n,i)=>{el('classCount'+i).textContent=n;el('distribution'+i).style.width=(photos.length?n/photos.length*100:0)+'%';});
  updateAges();
}
function validPhoto(p) {
  return p && typeof p.photo_id==='string' && typeof p.url==='string' && p.url.startsWith('https://') &&
    Number.isInteger(p.predicted_index) && p.predicted_index>=0 && p.predicted_index<3 &&
    Array.isArray(p.probabilities) && p.probabilities.length===3 && p.probabilities.every(v=>Number.isFinite(v)&&v>=0&&v<=1);
}
function showPhoto(p) {
  if (!validPhoto(p)) return;
  // Never display a new result until its matching S3 photo has loaded.
  const image=new Image();
  image.onload=()=>{
    if (!payload || payload.photos[0]?.photo_id!==p.photo_id) return;
    el('photo').src=p.url;el('photo').hidden=false;el('empty').hidden=true;
    photoIdentity=p.photo_id;shownPhoto=p;photoLoadedAt=Date.now();
    el('prediction').textContent=labels[p.predicted_index];
    el('confidence').textContent=fmt(p.probabilities[p.predicted_index]*100,2)+' %';
    p.probabilities.forEach((v,i)=>{el('score'+i).textContent=fmt(v*100,2)+' %';el('bar'+i).style.width=(v*100)+'%';});
    el('inference').textContent=fmt(p.inference_ms,1)+' ms';
    el('sequence').textContent=(p.image_source==='import'?'Image importée n° ':'Photo caméra n° ')+p.sequence;
    el('photoSize').textContent=fmt(p.jpeg_bytes/1024,1)+' Kio · JPEG';
    updateAges();
  };
  image.onerror=()=>{el('status').textContent='Photo indisponible. Nouvelle tentative à la prochaine actualisation.';};
  image.src=p.url;
}
async function poll() {
  if(polling)return;clearTimeout(timer);polling=true;el('refresh').disabled=true;
  const controller=new AbortController(),timeout=setTimeout(()=>controller.abort(),10000);
  try {
    const response=await fetch(window.PotatoIoTConfig.apiUrl,{cache:'no-store',signal:controller.signal});
    if(!response.ok)throw new Error('AWS API '+response.status);
    const data=await response.json();
    if(!Number.isFinite(data.server_time_ms)||!Array.isArray(data.history)||!Array.isArray(data.photos))throw new Error('Invalid response');
    apiAvailable=true;payload=data;fetchedAt=Date.now();renderTelemetry(data);
    const photo=data.photos[0];
    if(validPhoto(photo)&&(photoIdentity!==photo.photo_id||Date.now()-photoLoadedAt>=600000))showPhoto(photo);
  } catch(error) {
    apiAvailable=false;
    el('connectionLabel').textContent='Connexion AWS indisponible';el('banner').className='banner offline';
    el('status').textContent='Impossible de joindre AWS. Les dernières observations affichées sont conservées.';
    updateControls();
  } finally {clearTimeout(timeout);polling=false;el('refresh').disabled=false;timer=setTimeout(poll,5000);}
}
async function jpegForImport(file) {
  if(!file || !['image/jpeg','image/png','image/webp'].includes(file.type))throw new Error('Choisissez une image JPEG, PNG ou WebP.');
  if(file.size>8*1024*1024)throw new Error('L’image doit faire moins de 8 Mo.');
  const bitmap=await createImageBitmap(file,{resizeWidth:320,resizeHeight:240,resizeQuality:'high'});
  try {
    const canvas=document.createElement('canvas');canvas.width=320;canvas.height=240;
    canvas.getContext('2d').drawImage(bitmap,0,0,320,240);
    const encode=q=>new Promise(resolve=>canvas.toBlob(resolve,'image/jpeg',q));
    let jpeg=await encode(0.85);
    if(jpeg && jpeg.size>61440)jpeg=await encode(0.65);
    if(!jpeg || jpeg.size>61440)throw new Error('Impossible de préparer cette image pour le S3.');
    const bytes=new Uint8Array(await jpeg.arrayBuffer());let binary='';
    for(let i=0;i<bytes.length;i+=8192)binary+=String.fromCharCode(...bytes.subarray(i,i+8192));
    return btoa(binary);
  } finally {bitmap.close();}
}
async function submitAction(kind,file) {
  updateControls();
  if(el(kind==='capture'?'captureButton':'importButton').disabled)return;
  actionSending=true;updateControls();
  const controller=new AbortController(),timeout=setTimeout(()=>controller.abort(),20000);
  try {
    el('actionMessage').textContent=kind==='import'?'Préparation et envoi de l’image…':'Demande de capture…';
    const options={method:'POST',signal:controller.signal};
    if(kind==='import') {options.headers={'Content-Type':'application/json'};options.body=JSON.stringify({jpeg_base64:await jpegForImport(file)});}
    const url=new URL(window.PotatoIoTConfig.apiUrl);url.pathname='/api/'+kind;
    const response=await fetch(url,options),result=await response.json();
    if(!response.ok)throw new Error(result.error||'Action refusée.');
    pendingRequest=result;
    el('actionMessage').textContent=kind==='import'?'Image envoyée au S3 via AWS. En attente de l’analyse…':'Demande envoyée à la caméra via AWS. En attente de la photo…';
    await poll();
  } catch(error) {el('actionMessage').textContent=error.name==='AbortError'?'Délai dépassé. Vérifiez le résultat avant de réessayer.':error.message;}
  finally {clearTimeout(timeout);actionSending=false;updateControls();}
}
el('importButton').addEventListener('click',()=>el('imageFile').click());
el('imageFile').addEventListener('change',event=>{const file=event.target.files[0];event.target.value='';if(file)submitAction('import',file);});
el('captureButton').addEventListener('click',()=>submitAction('capture'));
el('refresh').addEventListener('click',poll);
setInterval(updateAges,1000);
poll();
