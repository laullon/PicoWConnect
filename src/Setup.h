#pragma once
constexpr char setupHTML[] = R"HTML(<!doctype html>
<html lang="es"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>PicoWConnect · Setup</title>
<style>
*{box-sizing:border-box}body{margin:0;color:#142d32;background:#f2f5f4;font:16px/1.5 system-ui,sans-serif}
main{width:min(900px,92%);margin:0 auto 55px}header,nav,.line{display:flex;align-items:center;justify-content:space-between;gap:14px}
header{height:86px;border-bottom:1px solid #d5dfdc}b{letter-spacing:-.6px;font-size:19px}b:before{content:"";display:inline-block;width:11px;height:15px;border:3px solid #00836c;border-radius:4px;vertical-align:-3px;margin-right:8px}
a{color:#17665b;text-decoration:none;font-weight:600}nav a{font-size:14px;padding:8px 12px;border-radius:8px}nav{gap:2px}nav [aria-current]{background:#dcece6;color:#105347}
h1{font-size:clamp(28px,5vw,40px);margin:0;letter-spacing:-1.3px;line-height:1.2}
.intro{margin:32px 0 24px}.line{flex-wrap:wrap}#state{color:#166251;background:#d9eee8;font-size:13px;font-weight:650;border-radius:30px;padding:6px 12px}
h2{font-size:19px;margin:0 0 12px;letter-spacing:-.4px}p,small,dt,footer{color:#50696a;font-size:14px}
p{margin:8px 0 15px}small{display:block;margin:7px 0}dl{margin:0}dd{margin:0;overflow-wrap:anywhere;font-weight:600}
.columns,.metrics{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:16px}
.stack{display:flex;flex-direction:column;gap:16px;min-width:0}section{border:1px solid #dae4e1;background:white;border-radius:16px;padding:22px}
.metrics{background:#102e33;border-radius:16px;color:white;grid-template-columns:repeat(4,minmax(0,1fr));padding:20px 24px;margin-bottom:16px;gap:18px}
.metrics dt{color:#b4d2cc;font-size:13px}.metrics dd{font-size:clamp(17px,2.4vw,23px);font-variant-numeric:tabular-nums;letter-spacing:-.6px}
.details>div{display:flex;justify-content:space-between;align-items:baseline;gap:10px;padding:5px 0}.details dd{text-align:right;font-size:15px}
label{display:block;margin:12px 0 0;font-weight:600;font-size:14px}
input,select,button{display:block;width:100%;margin-top:5px;border:1px solid #9db5b2;border-radius:9px;padding:10px 12px;font:400 16px/1.4 system-ui,sans-serif;color:inherit;background:white}
button{color:white;background:#026958;font-weight:600;cursor:pointer;margin-top:16px;border-color:transparent;font-size:15px}
button.alt{color:#006452;background:#e6f4f0}button:hover{filter:brightness(.93)}button:disabled{opacity:.5;cursor:default}
button.remove{background:white;color:#973d26;border:1px solid #e6cdc5;margin-top:10px}
input:focus,select:focus,button:focus-visible{outline:3px solid #78dac9;outline-offset:1px}
#preview{overflow-wrap:anywhere;color:#00665d}#file{font-size:14px;padding:12px;border-style:dashed}
#result{display:block;position:sticky;bottom:15px;padding:15px 20px;margin-top:14px;color:white;background:#133239;border-radius:12px;box-shadow:0 8px 26px #17353722;overflow-wrap:anywhere}
#result.error{background:#882f25}#result a{color:#8df4df}#result:empty,[hidden]{display:none!important}
progress{width:100%;accent-color:#00836c}footer{margin-top:16px}a:hover{text-decoration:underline}
@media(max-width:680px){.columns{display:flex;flex-direction:column}.metrics{grid-template-columns:1fr 1fr}.intro{margin:23px 0 18px}header{height:72px}nav a{padding:7px}b{font-size:16px}section{padding:18px}body.ap .metrics{order:3}body.ap .intro{margin-bottom:14px}}
</style></head>
<body><main>
<header><b>PicoWConnect</b><nav><a href="/">Home</a><a href="/setup" aria-current="page">Setup</a></nav></header>
<div class="intro line"><h1>Configuración</h1><span id="state" role="status">Conectando…</span></div>
<dl class="metrics" aria-label="Estadísticas de la Pico">
<div><dt>Tiempo encendida</dt><dd id="uptime">—</dd></div>
<div><dt>Frecuencia CPU</dt><dd id="cpu">—</dd></div>
<div><dt>Heap libre</dt><dd id="heap">—</dd></div>
<div><dt>LittleFS libre</dt><dd id="fs">—</dd></div>
</dl>
<div class="columns"><div class="stack">
<section>
<h2>Wi-Fi</h2>
<dl class="details">
<div><dt id="netLabel">Red</dt><dd id="net">—</dd></div>
<div><dt>Dirección IP</dt><dd id="ip">—</dd></div>
<div id="signalRow"><dt>Señal</dt><dd id="rssi">—</dd></div>
</dl>
<p id="info"></p>
<button class="alt" id="change" hidden>Cambiar de red</button>
<form hidden id="wifi">
<label hidden id="nearby">Redes cercanas<select id="networks"></select></label>
<label id="manual">Nombre de la red<input id="ssid" required maxlength="32" autocapitalize="none" spellcheck="false"></label>
<label>Contraseña de la red<input id="pass" required type="password" minlength="8" maxlength="63" autocomplete="off"></label>
<small>Usa una red WPA2 de 2,4 GHz. El AP es abierto y envía la contraseña sin cifrar. Configúralo en un lugar de confianza.</small>
<button>Guardar y conectar</button></form>
</section>
<section>
<h2>Nombre DNS local</h2>
<form id="rename">
<label>Nombre del dispositivo<input id="device" required maxlength="24" autocomplete="off" autocapitalize="none" spellcheck="false" placeholder="pico-salon"></label>
<small>También identifica la Pico en el router y da nombre a su punto de acceso.</small>
<p id="preview" aria-live="polite"></p>
<button id="saveName" disabled>Guardar nombre y reiniciar</button>
</form>
</section>
</div><div class="stack">
<section>
<h2>Actualización OTA</h2>
<p id="version"></p>
<form id="ota">
<label>Firmware firmado<input id="file" type="file" accept=".signed" required></label>
<label hidden id="auth">Contraseña OTA<input id="otaKey" type="password" maxlength="64" autocomplete="off"></label>
<small>Elige un archivo .bin.signed. Mantén la placa alimentada hasta que termine el reinicio.</small>
<progress hidden id="bar" max="1"></progress><button>Instalar actualización</button>
</form></section>
<section>
<h2>Contraseña OTA</h2>
<p id="protection"></p>
<form id="password">
<label hidden id="oldLabel">Contraseña actual<input id="old" type="password" maxlength="64" autocomplete="off"></label>
<label>Nueva contraseña<input id="new" type="password" minlength="8" maxlength="64" required autocomplete="new-password"></label>
<label>Confirmar contraseña<input id="confirm" type="password" minlength="8" maxlength="64" required autocomplete="new-password"></label>
<small>De 8 a 64 caracteres ASCII sin espacios. Usa una clave exclusiva en una red de confianza. El panel usa HTTP sin cifrar.</small>
<button class="alt" id="saveKey">Activar contraseña</button>
<button type="button" class="remove" hidden id="remove">Desactivar contraseña</button>
</form></section>
</div></div>
<footer class="line"><span>Raspberry Pi Pico W · RP2040</span><span id="stamp"></span></footer>
<output id="result" aria-live="polite"></output>
</main><script>
const el=id=>document.getElementById(id);
const text=(id,value)=>{el(id).textContent=value};
const list=el('networks'),encode=value=>new TextEncoder().encode(value);
const validKey=value=>/^[!-~]{8,64}$/.test(value);
const validName=name=>/^[a-zA-Z0-9][a-zA-Z0-9-]{0,23}$/.test(name)&&!name.endsWith('-');
const address=name=>'http://'+name.toLowerCase()+'.local'+(location.port?':'+location.port:'')+'/setup';
const kib=n=>Math.floor(n/1024)+' KiB';
let state=null,busy=false,pending=false;
function duration(s){
 const mins=Math.floor(s/60),h=Math.floor(mins/60),d=Math.floor(h/24);
 return d?d+' d '+h%24+' h':h?h+' h '+mins%60+' min':mins?mins+' min '+s%60+' s':s+' s';
}
function preview(){
 const name=el('device').value,valid=validName(name);
 el('saveName').disabled=busy||!state||!valid||name===state.name;
 text('preview',valid?address(name):'Usa de 1 a 24 letras sin tildes, números o guiones interiores.');
}
function notice(msg,error=false){text('result',msg);el('result').classList.toggle('error',error)}
function lock(value){
 busy=value;
 document.querySelectorAll('button').forEach(button=>button.disabled=value);
 document.querySelectorAll('input,select').forEach(field=>field.disabled=value);
 if(!value){preview();if(list.onchange)list.onchange()}
}
function protection(on){
 el('oldLabel').hidden=el('auth').hidden=el('remove').hidden=!on;
 el('old').required=el('otaKey').required=on;
 text('saveKey',on?'Cambiar contraseña':'Activar contraseña');
 text('protection',on?'Activa. Se exige para instalar firmware y modificar esta clave.':'Opcional. La firma del firmware se comprueba siempre.');
}
async function networks(){
 const r=await fetch('/networks');
 if(!r.ok)return;
 const names=[...new Set((await r.text()).split('\n').filter(Boolean))].sort();
 if(!names.length||el('ssid').value)return;
 list.options.length=0;
 list.add(new Option('Selecciona tu Wi-Fi','',true,true));
 list.options[0].disabled=true;
 names.forEach(name=>list.add(new Option(name,name)));
 list.add(new Option('Otra red…',''));
 list.onchange=()=>{
  const manual=list.selectedIndex===list.length-1;
  list.required=!manual;
  el('manual').hidden=!manual;
  el('ssid').disabled=!manual;
 };
 el('nearby').hidden=false;
 list.onchange();
}
async function refresh(){
 if(busy||pending||document.hidden)return;
 pending=true;
 try{
  const response=await fetch('/stats',{cache:'no-store'});
  if(!response.ok)throw Error();
  const s=await response.json(),ap=s.mode==='AP',first=!state||s.mode!==state.mode;
  if(busy)return;
  if(first||state.name!==s.name)el('device').value=s.name;
  state=s;
  document.title=s.name+' · Setup';
  document.body.classList.toggle('ap',ap);
  text('state',ap?'Punto de acceso':'Wi-Fi conectado');
  text('uptime',duration(s.uptime));text('cpu',s.cpuMHz+' MHz');
  text('heap',kib(s.heapFree));text('fs',kib(s.fsTotal-s.fsUsed));
  text('netLabel',ap?'Red de la Pico':'Red');text('net',ap?s.name:s.ssid);
  text('ip',s.ip);text('rssi',s.rssi+' dBm');el('signalRow').hidden=s.rssi===null;
  text('info',s.info);text('version','PicoWConnect '+s.version+' instalado');
  text('stamp','Actualizado a las '+new Date().toLocaleTimeString('es'));
  el('wifi').hidden=!ap;el('change').hidden=ap||!s.autoMode;
  preview();protection(s.otaProtected);
  if(first){lock(false);if(ap)await networks().catch(()=>{})}
 }catch(e){text('state','Sin conexión');text('stamp','Reintentando…')}
 finally{pending=false}
}
function send(path,data,key='',done=null){
 if(busy||!state)return;
 if(key&&!validKey(key)){notice('Revisa el formato de la contraseña OTA.',true);return}
 const req=new XMLHttpRequest();
 req.open('POST',path);
 req.setRequestHeader('Content-Type','application/octet-stream');
 if(key)req.setRequestHeader('X-OTA-Password',key);
 req.timeout=180000;
 req.upload.onprogress=e=>{
  if(e.lengthComputable&&path==='/update'){el('bar').hidden=false;el('bar').value=e.loaded/e.total}
 };
 req.onload=()=>{
  const ok=req.status===200;
  notice(req.responseText,!ok);
  if(!ok){lock(false);el('bar').hidden=true;return}
  if(done)done();
 };
 req.onerror=req.ontimeout=()=>{notice('Conexión interrumpida. Comprueba el estado de la Pico.',true);el('bar').hidden=true;lock(false)};
 notice('Enviando…');lock(true);req.send(data);
}
el('device').oninput=preview;
el('rename').onsubmit=e=>{
 e.preventDefault();
 const name=el('device').value;
 if(validName(name)&&name!==state.name)send('/name',encode(name),'',()=>{
  if(state.mode==='AP')el('result').append(' En modo AP, conéctate a '+name+' y vuelve a abrir Setup.');
  else{
   const link=document.createElement('a');
   link.href=address(name);link.textContent=link.href;
   el('result').append(' Tras el reinicio abre ',link);
  }
 });
};
el('wifi').onsubmit=e=>{
 e.preventDefault();send('/wifi',encode((list.value||el('ssid').value)+'\n'+el('pass').value));
};
el('change').onclick=()=>{
 if(confirm('La Pico saldrá del router y abrirá la red '+state.name+' sin contraseña. ¿Continuar?'))
  send('/setup-ap',new Uint8Array(0),'',()=>notice('Conéctate a '+state.name+' y abre http://192.168.4.1/setup. Reinicia la placa para volver a la red guardada.'));
};
el('ota').onsubmit=e=>{
 e.preventDefault();const f=el('file').files[0];
 if(!f.name.endsWith('.bin.signed')||f.size<4356||f.size>1015808){notice('Elige un .bin.signed válido de hasta 992 KiB.',true);return}
 send('/update',f,state.otaProtected?el('otaKey').value:'',()=>setTimeout(()=>location.reload(),15000));
};
function changePassword(remove){
 const next=el('new').value,current=state.otaProtected?el('old').value:'';
 if(state.otaProtected&&!current){notice('Introduce la contraseña actual.',true);return}
 if(!remove&&(!validKey(next)||next!==el('confirm').value)){notice('Revisa el formato y confirma la misma contraseña.',true);return}
 if(remove&&!confirm('¿Desactivar la contraseña OTA? La firma seguirá siendo obligatoria.'))return;
 send('/ota-password',encode(remove?'-':next),current,()=>{
  state.otaProtected=!remove;
  el('password').reset();el('otaKey').value='';protection(!remove);lock(false);
 });
}
el('password').onsubmit=e=>{e.preventDefault();changePassword(false)};
el('remove').onclick=()=>changePassword(true);
document.querySelectorAll('button').forEach(button=>button.disabled=true);
refresh();setInterval(refresh,10000);
</script></body></html>)HTML";
