#pragma once
constexpr char portalHTML[] = R"HTML(<!doctype html>
<html lang="es"><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1">
<title>PicoWConnect</title>
<style>
*{box-sizing:border-box}body{margin:0 auto;padding:24px 18px;max-width:530px;background:#eff4f4;color:#142c35;font:16px/1.45 system-ui,sans-serif}
header{display:flex;align-items:center;justify-content:space-between}h1{font-size:23px;letter-spacing:-1px}
h2{font-size:21px;margin:0}p{margin:.5em 0 1em;color:#465e64}strong{background:#d2ede6;color:#095c50;padding:6px 12px;border-radius:20px;font-size:14px}
details,#wifi,#rename{padding:20px;margin-top:16px;background:white;border-radius:16px;border:1px solid #d6e0e0}
summary{font-weight:600;cursor:pointer}input,button,select{display:block;width:100%;margin-top:7px;border-radius:8px;font:inherit;padding:10px;border:1px solid #94abae}
input,select{margin-bottom:14px;background:white;color:inherit}button{border:none;background:#00665d;color:white;cursor:pointer;font-weight:600}
button:disabled{opacity:.5}output{display:block;position:sticky;bottom:15px;margin-top:15px;background:#142c35;color:white;border-radius:10px;padding:14px}
#next{display:block;color:#a6f4df;overflow-wrap:anywhere}#preview{overflow-wrap:anywhere;color:#00665d;font-weight:600}
output:empty,[hidden]{display:none}small{display:block;color:#465e64;margin-top:12px}progress{width:100%;accent-color:#00665d}
</style>
<header><h1>PicoWConnect</h1><strong id="state">Conectando…</strong></header>
<p id="info" role="status"></p>
<form hidden id="wifi"><h2>Conecta tu Pico al Wi-Fi</h2><p>Elige una red WPA2 de 2,4 GHz.</p>
<label hidden id="nearby">Redes cercanas<select id="networks"></select></label>
<label id="manual">Nombre de la red<input id="ssid" required maxlength="32" autocapitalize="none" spellcheck="false"></label>
<label>Contraseña de tu Wi-Fi<input id="pass" required type="password" minlength="8" maxlength="63" autocomplete="off"></label>
<button>Guardar y conectar</button>
<small>La red de configuración es abierta. La contraseña viaja sin cifrar. Usa este panel en un lugar de confianza.</small></form>
<form hidden id="rename">
<h2>Nombre del dispositivo</h2>
<p>Se usa en el router, en la dirección local y en el punto de acceso.</p>
<label>Nombre de la Pico<input id="device" required maxlength="24" autocomplete="off" autocapitalize="none" spellcheck="false" placeholder="pico-salon"></label>
<small>De 1 a 24 letras sin tildes, números o guiones. Evita los guiones al principio y al final.</small>
<p id="preview" aria-live="polite"></p>
<button id="saveName" disabled>Guardar nombre y reiniciar</button>
</form>
<details id="advanced"><summary>Actualizar firmware</summary>
<form id="ota"><p>Selecciona un archivo .bin.signed y mantén la Pico conectada a la alimentación.</p>
<input aria-label="Firmware firmado" id="file" type="file" accept=".signed" required>
<progress hidden id="bar" max="1"></progress><button>Instalar actualización</button></form></details>
<small id="version"></small>
<output id="result" aria-live="polite"></output>
<script>
const el=id=>document.getElementById(id);
const list=el('networks');
let currentName='', accessPoint=false;
const validName=name=>/^[a-zA-Z0-9][a-zA-Z0-9-]{0,23}$/.test(name)&&!name.endsWith('-');
const address=name=>'http://'+name.toLowerCase()+'.local'+(location.port?':'+location.port:'')+'/';
function preview(){
 const name=el('device').value;
 const valid=validName(name);
 el('saveName').disabled=!valid||name===currentName;
 el('preview').textContent=valid?address(name):'Escribe un nombre válido sin espacios ni .local';
}
el('device').oninput=preview;
async function read(path){
 const response=await fetch(path);
 if(!response.ok)throw Error('HTTP '+response.status);
 return response.text();
}
async function load(){
 const mode=await read('/status');
 accessPoint=mode==='AP';
 el('state').textContent=mode==='AP'?'Configurar':'Wi-Fi';
 el('wifi').hidden=mode!=='AP';
 el('advanced').open=mode==='STA';
 currentName=await read('/name');
 document.title=currentName+' · PicoWConnect';
 el('device').value=currentName;
 el('rename').hidden=false;
 preview();
 el('info').textContent=await read('/info');
 el('version').textContent='PicoWConnect '+await read('/version');
 if(accessPoint){
  const data=await read('/networks');
  const names=[...new Set(data.split('\n').filter(Boolean))].sort();
  if(!names.length)return;
  list.add(new Option('Selecciona tu Wi-Fi','',true,true));
  list.options[0].disabled=true;
  names.forEach(name=>list.add(new Option(name,name)));
  list.add(new Option('Otra red…',''));
  list.required=true;
  list.onchange=()=>{
   const manual=list.selectedIndex===list.length-1;
   list.required=!manual;
   el('manual').hidden=!manual;
   el('ssid').disabled=!manual;
  };
  el('nearby').hidden=false;
  list.onchange();
 }
}
load().catch(()=>el('state').textContent='Sin conexión');
function send(url,body){
 const busy=b=>{
  document.querySelectorAll('button,input,select').forEach(x=>x.disabled=b);
  if(!b){preview();if(list.onchange)list.onchange()}
 };
 const req=new XMLHttpRequest();
 req.open('POST',url);
 req.setRequestHeader('Content-Type','application/octet-stream');
 req.upload.onprogress=e=>{if(e.lengthComputable){el('bar').hidden=url!=='/update';el('bar').value=e.loaded/e.total}};
 req.onload=()=>{
  const result=el('result');
  result.textContent=req.responseText;
  if(req.status!==200){busy(false);return}
  if(url==='/name'){
   const name=el('device').value;
   if(accessPoint)result.append(' Si sigue en modo AP, conéctate a '+name+' y vuelve a abrir el panel.');
   else{
    const link=document.createElement('a');
    link.id='next';link.href=address(name);link.textContent=link.href;
    result.append(' Tras el reinicio abre ',link);
   }
  }
 };
 req.onerror=()=>{el('result').textContent='Conexión interrumpida. Comprueba el estado de la Pico.';busy(false)};
 el('result').textContent='Enviando…';busy(true);req.send(body);
}
el('rename').onsubmit=e=>{
 e.preventDefault();
 const name=el('device').value;
 if(validName(name)&&name!==currentName)send('/name',new TextEncoder().encode(name));
};
el('wifi').onsubmit=e=>{
 e.preventDefault();
 const name=list.value||el('ssid').value;
 send('/wifi',new TextEncoder().encode(name+'\n'+el('pass').value));
};
el('ota').onsubmit=e=>{
 e.preventDefault();const f=el('file').files[0];
 if(!f.name.endsWith('.bin.signed')||f.size<4356||f.size>1015808){
  el('result').textContent='Selecciona un .bin.signed válido de hasta 992 KiB.';return
 }
 send('/update',f);
};
</script></html>)HTML";
