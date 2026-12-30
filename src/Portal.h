#pragma once
constexpr char portalHTML[] = R"HTML(<!doctype html>
<html lang="es"><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1">
<title>PicoWConnect</title>
<style>
*{box-sizing:border-box}body{margin:0 auto;padding:32px 18px;max-width:570px;background:#eff4f4;color:#142c35;font:16px/1.45 system-ui,sans-serif}
header{display:flex;align-items:center;justify-content:space-between}h1{font-size:25px;letter-spacing:-1px}
h2{font-size:19px;margin:0}p{margin:.5em 0;color:#465e64}strong{background:#d2ede6;color:#095c50;padding:6px 12px;border-radius:20px;font-size:14px}
section,form{padding:20px;margin-top:16px;background:white;border-radius:16px;border:1px solid #d6e0e0}
input,button{display:block;width:100%;margin-top:7px;border-radius:8px;font:inherit;padding:10px;border:1px solid #94abae}
input{margin-bottom:14px}button{border:none;background:#00665d;color:white;cursor:pointer;font-weight:600}
button:disabled{opacity:.5}output{display:block;position:sticky;bottom:15px;margin-top:15px;background:#142c35;color:white;border-radius:10px;padding:14px}
output:empty{display:none}small{color:#465e64}progress{width:100%;accent-color:#00665d}
</style>
<header><h1>PicoWConnect</h1><strong id="state">Conectando…</strong></header>
<section><label>Clave de administración<input id="key" type="password" autocomplete="off"></label>
<small>Usa ADMIN_KEY de DeviceSecrets.h. Accede solo desde una red de confianza.</small></section>
<form hidden id="wifi"><h2>Conectar a una red</h2><p>Wi-Fi de 2,4 GHz con WPA2</p>
<label>Nombre de la red<input id="ssid" required maxlength="32" autocapitalize="none" spellcheck="false"></label>
<label>Contraseña<input id="pass" required type="password" minlength="8" maxlength="63" autocomplete="new-password"></label>
<button>Guardar y reiniciar</button></form>
<form id="ota"><h2>Actualizar firmware</h2><p>Selecciona un archivo .bin.signed y mantén la Pico conectada a la alimentación.</p>
<input aria-label="Firmware firmado" id="file" type="file" accept=".signed" required>
<progress hidden id="bar" max="1"></progress><button>Instalar actualización</button></form>
<output id="result" aria-live="polite"></output>
<script>
const el=id=>document.getElementById(id);
fetch('/status').then(r=>r.text()).then(mode=>{
 el('state').textContent=mode==='AP'?'Punto de acceso':'Wi-Fi';
 el('wifi').hidden=mode!=='AP';
}).catch(()=>el('state').textContent='Sin conexión');
function send(url,body){
 if(!el('key').value){el('key').focus();el('result').textContent='Introduce la clave de administración.';return}
 const busy=b=>document.querySelectorAll('button').forEach(x=>x.disabled=b);
 const req=new XMLHttpRequest();
 req.open('POST',url);
 req.setRequestHeader('X-Pico-Key',el('key').value);
 req.upload.onprogress=e=>{if(e.lengthComputable){el('bar').hidden=url!=='/update';el('bar').value=e.loaded/e.total}};
 req.onload=()=>{el('result').textContent=req.responseText;if(req.status!==200)busy(false)};
 req.onerror=()=>{el('result').textContent='Conexión interrumpida. Comprueba el estado de la Pico.';busy(false)};
 el('result').textContent='Enviando…';busy(true);req.send(body);
}
el('wifi').onsubmit=e=>{e.preventDefault();send('/wifi',el('ssid').value+'\n'+el('pass').value)};
el('ota').onsubmit=e=>{
 e.preventDefault();const f=el('file').files[0];
 if(!f.name.endsWith('.bin.signed')||f.size<4356||f.size>1015808){
  el('result').textContent='Selecciona un .bin.signed válido de hasta 992 KiB.';return
 }
 send('/update',f);
};
</script></html>)HTML";
