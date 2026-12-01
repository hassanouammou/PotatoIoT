// Exercise the actual embedded frontend without dependencies or a device.
const fs = require('node:fs'), vm = require('node:vm'), assert = require('node:assert/strict');
const path = require('node:path');
const html = fs.readFileSync(path.join(__dirname,'../web/index.html'),'utf8');
const ids = [...html.matchAll(/\bid="([^"]+)"/g)].map(match=>match[1]);
assert.equal(new Set(ids).size,ids.length,'duplicate HTML IDs');
for(const match of html.matchAll(/el\('([^']+)'\)/g)) assert(ids.includes(match[1]),'missing HTML node '+match[1]);
assert(!/\p{Extended_Pictographic}/u.test(html),'dashboard must not contain emojis');
const script = html.match(/<script>([\s\S]*?)<\/script>/)[1].replace(/poll\(\);\s*$/, '');
const nodes = new Map(), queue = [], requests = [], requestOptions = [];
let urls = 0;
const context = vm.createContext({
  document:{getElementById(id){if(!nodes.has(id)) nodes.set(id,{style:{},textContent:'',hidden:true,addEventListener(){}}); return nodes.get(id);}},
  setTimeout(){return 1;},clearTimeout(){},setInterval(){},AbortController,Date,console,
  URL:{createObjectURL(){return 'blob:PotatoIoT-'+(++urls);},revokeObjectURL(){}},
  Image:class{async decode(){}}, FormData,
  async fetch(url,options){requests.push(url); requestOptions.push(options); const next=queue.shift(); if(next instanceof Error) throw next; assert(next,'unexpected request '+url); return next;}
});
vm.runInContext(script, context);
const result = (overrides={}) => ({has_result:true,boot_id:7,version:1,sequence:42,age_ms:1000,status:'ready',classes:['Healthy','Early_Blight','Late_Blight'],probabilities:[255/256,0,0],predicted_index:0,inference_ms:165.2,accepted:1,...overrides});
const status = data => ({ok:true,json:async()=>data});
const photo = (version=1,boot=7) => ({ok:true,status:200,headers:{get:key=>String(key==='X-PotatoIoT-Version'?version:boot)},blob:async()=>({})});
async function poll(...responses){queue.push(...responses); await vm.runInContext('poll()',context); assert.equal(queue.length,0);}
(async()=>{
  const soil = {available:true,raw:2250,digital:1,age_ms:10,samples:10,calibrated:false,dry:-1,wet:-1,saved:true,history:[[10000,3500],[5000,2250],[0,1000]]};
  await poll(status({has_result:false,status:'waiting',soil}));
  assert.equal(nodes.get('soilPercent').textContent,'—');
  assert.match(nodes.get('soilCaption').textContent,/Calibration requise/);
  assert.equal(nodes.get('rawValue').textContent,'2250 / 4095');
  assert.equal(nodes.get('calibrateDry').disabled,false);
  await poll(status({has_result:false,status:'waiting',soil:{...soil,calibrated:true,dry:3500,wet:1000},class_counts:[2,1,1],analysis_count:4,average_inference_ms:165.2}));
  assert.equal(nodes.get('soilPercent').textContent,'50,0 %');
  assert.equal(nodes.get('soilMean').textContent,'50,0 %');
  assert.equal(nodes.get('soilMin').textContent,'0,0 %');
  assert.equal(nodes.get('soilMax').textContent,'100,0 %');
  assert.equal(nodes.get('distribution0').style.width,'50%');
  assert.equal(nodes.get('averageInference').textContent,'165,2 ms');
  assert.match(nodes.get('soilChart').innerHTML,/polyline/);
  await poll(status({has_result:false,status:'waiting',soil:{...soil,age_ms:7000}}));
  assert.equal(nodes.get('calibrateDry').disabled,true);
  await poll(new Error('offline'));
  assert.equal(nodes.get('connectionLabel').textContent,'S3 hors ligne');
  assert.equal(nodes.get('calibrateWet').disabled,true);
  await poll(status({has_result:false,status:'waiting'})); assert.equal(urls,0);
  assert.match(nodes.get('countdown').textContent,/première photo/);
  await poll(status(result()),photo()); assert.equal(nodes.get('prediction').textContent,'Feuille saine');
  assert.equal(nodes.get('countdown').textContent,'00:59');
  await poll(status(result({age_ms:45000}))); assert.equal(nodes.get('countdown').textContent,'00:15');
  await poll(status(result({age_ms:65000}))); assert.match(nodes.get('countdown').textContent,/prochaine photo/);
  const first=nodes.get('photo').src;
  await poll(status(result({version:2})),{status:409}); assert.equal(nodes.get('photo').src,first);
  await poll(new Error('offline')); assert.equal(nodes.get('photo').src,first); assert.match(nodes.get('banner').className,/offline/);
  assert.match(nodes.get('countdown').textContent,/Connexion/);
  await poll(status(result({version:2,probabilities:[NaN,0,0]}))); assert.equal(urls,1);
  await poll(status(result({version:2})),photo(3)); assert.equal(urls,1);
  await poll(status(result({boot_id:8})),photo(1,8)); assert.equal(urls,2); // reboot with same version
  await poll(status({has_result:false,status:'waiting'})); assert.equal(nodes.get('photo').hidden,true);
  assert.equal(nodes.get('confidence').textContent,'—');
  assert.match(nodes.get('countdown').textContent,/première photo/);
  for (const [age,status,online,expected] of [
    [0,'ready',true,'01:00'],[15001,'ready',true,'00:45'],[59999,'ready',true,'00:01'],
    [60000,'ready',true,'En attente de la prochaine photo…'],
    [180000,'ready',true,'En attente de la prochaine photo…'],
    [null,'receiving',true,'Réception de la photo…'],[50000,'analyzing',true,'Analyse en cours…'],
    [20000,'ready',false,'Connexion au S3 en attente…']
  ]) assert.equal(vm.runInContext(`countdownText(${JSON.stringify(age)},${JSON.stringify(status)},${online})`,context),expected);
  assert.equal(vm.runInContext('validateResult('+JSON.stringify(result({predicted_index:3}))+')',context),false);
  assert.match(vm.runInContext('statusMessage('+JSON.stringify(result({age_ms:121000}))+')[0]',context),/ancienne/);
  await poll(status(result({source:'import',camera_ready:false,camera_age_ms:45000})),photo());
  assert.equal(nodes.get('sequence').textContent,'Image importée');
  assert.equal(nodes.get('countdown').textContent,'00:15');
  assert.equal(nodes.get('captureButton').disabled,true);
  assert.equal(nodes.get('importButton').disabled,false);
  await poll(status(result({camera_ready:true,action_busy:false,camera_age_ms:45000})));
  assert.equal(nodes.get('captureButton').disabled,false);
  await poll(status(result({camera_ready:true,action_busy:true})));
  assert.equal(nodes.get('captureButton').disabled,true);
  await poll(status(result({camera_ready:true,action_busy:false})));
  queue.push({ok:false,json:async()=>({error:'Camera indisponible'})});
  await vm.runInContext("submitAction('capture')",context);
  assert.equal(nodes.get('actionMessage').textContent,'Camera indisponible');
  assert.equal(requests.at(-1),'/api/capture');
  queue.push({ok:true,json:async()=>({request_id:5})},status(result({camera_ready:true,action_busy:true,status:'capturing'})));
  await vm.runInContext("submitAction('capture')",context);
  assert.equal(nodes.get('countdown').textContent,'Capture en cours…');
  await assert.rejects(vm.runInContext("jpegForImport({type:'text/plain',size:2})",context),/JPEG/);
  await assert.rejects(vm.runInContext("jpegForImport({type:'image/jpeg',size:9000000})",context),/8 Mo/);
  let bitmapClosed = false;
  context.createImageBitmap = async (_file, options) => {
    assert.equal(options.resizeWidth,320); assert.equal(options.resizeHeight,240);
    return {close(){bitmapClosed=true;}};
  };
  context.document.createElement = name => {
    assert.equal(name,'canvas');
    return {getContext(){return {drawImage(){}};},toBlob(callback,type){callback(new Blob([new Uint8Array([255,216,255,217])],{type}));}};
  };
  await poll(status(result({camera_ready:true,action_busy:false})));
  queue.push({ok:true,json:async()=>({request_id:6})},status(result({source:'import',action_busy:true})));
  await vm.runInContext("submitAction('import',{type:'image/png',size:200})",context);
  const imported = requestOptions[requests.lastIndexOf('/api/import')].body.get('image');
  assert.equal(imported.type,'image/jpeg'); assert.equal(imported.name,'PotatoIoT_import.jpg');
  assert(bitmapClosed);
  console.log('PotatoIoT frontend: PASS (matched photo/result, countdown boundaries, refresh, offline, reboot)');
})().catch(error=>{console.error(error);process.exitCode=1;});
