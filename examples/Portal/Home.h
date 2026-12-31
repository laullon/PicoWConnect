#pragma once
// Application-owned Home. Replace this entire document to build your own UI.
constexpr char appHome[] = R"HTML(<!doctype html>
<html lang="es"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>PicoWConnect · Home</title>
<style>
*{box-sizing:border-box}body{margin:0;color:#142d32;background:#f2f5f4;font:16px/1.5 system-ui,sans-serif}
main{width:min(900px,92%);margin:0 auto}header,nav,.line{display:flex;align-items:center;justify-content:space-between;gap:14px}
header{height:86px;border-bottom:1px solid #d5dfdc}b{letter-spacing:-.6px;font-size:19px}b:before{content:"";display:inline-block;width:11px;height:15px;border:3px solid #00836c;border-radius:4px;vertical-align:-3px;margin-right:8px}
a{color:#17665b;text-decoration:none;font-weight:600}nav a{font-size:14px;padding:8px 12px;border-radius:8px}nav{gap:2px}nav [aria-current]{background:#dcece6;color:#105347}
h1{font-size:clamp(28px,5vw,46px);margin:0;letter-spacing:-1.6px;overflow-wrap:anywhere;line-height:1.2}
.intro{margin:42px 0 30px}.eyebrow{font-size:12px;letter-spacing:1.8px;font-weight:700;color:#577474;margin-bottom:8px}
section{padding:clamp(18px,4vw,36px);background:#102e33;border-radius:22px;color:#effaf8}
small{color:#b4d2cc;font-size:14px}#value{font-size:42px;font-weight:600;letter-spacing:-1.6px;font-variant-numeric:tabular-nums}
#state{color:#87eed3;font-size:14px}svg{width:100%;height:160px;margin:12px 0 6px;display:block}
footer{padding:18px 2px;color:#52686a;font-size:14px}.line{flex-wrap:wrap}a:hover{text-decoration:underline}
@media(max-width:480px){nav a{padding:7px}b{font-size:16px}.intro{margin:28px 0 20px}header{height:72px}}
</style></head>
<body><main>
<header><b>PicoWConnect</b><nav><a href="/" aria-current="page">Home</a><a href="/setup">Setup</a></nav></header>
<div class="intro"><div class="eyebrow">MONITOR DE SEÑAL</div><h1 id="name">Pico W</h1></div>
<section>
<div class="line"><small id="network">Wi-Fi</small><span id="state" role="status">Conectando…</span></div>
<div id="value">—</div>
<svg viewBox="0 0 600 160" preserveAspectRatio="none" role="img" aria-label="Historial local de señal Wi-Fi de los últimos dos minutos">
<defs><linearGradient id="fade" x2="0" y2="1"><stop stop-color="#4fdfc0" stop-opacity=".35"/><stop offset="1" stop-color="#4fdfc0" stop-opacity=".01"/></linearGradient></defs>
<path d="M0 10H600 M0 55H600 M0 100H600 M0 145H600" fill="none" stroke="#345158" stroke-dasharray="4 5"/>
<path id="area" fill="url(#fade)"/><polyline id="trace" fill="none" stroke="#60efd2" stroke-width="3" vector-effect="non-scaling-stroke"/>
<circle id="point" r="5" cx="595" cy="-10" fill="#9ffce7"/>
</svg>
<div class="line"><small>Hace 2 min</small><small>Ahora</small></div>
</section>
<footer class="line"><span id="detail">Leyendo la placa…</span><a href="/setup">Configurar la Pico →</a></footer>
</main><script>
const el=id=>document.getElementById(id);
let samples=[];
async function refresh(){
 try{
  const res=await fetch('/stats',{cache:'no-store'});
  if(!res.ok)throw Error();
  const s=await res.json(), now=Date.now();
  el('name').textContent=s.name;
  el('network').textContent=s.mode==='AP'?'Punto de acceso':s.ssid||'Wi-Fi';
  el('state').textContent=s.mode==='AP'?'En configuración':'En línea';
  el('detail').textContent=s.mode==='AP'?'Abre Setup para conectar al router.':s.ip+' · Versión '+s.version;
  el('value').textContent=s.rssi===null?'Sin señal del router':s.rssi+' dBm';
  samples=samples.filter(p=>now-p.t<=120000);
  if(s.rssi!==null)samples.push({t:now,y:10+Math.min(135,Math.max(0,(-s.rssi-25)*1.8))});
  else samples=[];
  const points=samples.map(p=>(595-(now-p.t)*590/120000).toFixed(1)+','+p.y);
  el('trace').setAttribute('points',points.join(' '));
  el('area').setAttribute('d',points.length?'M'+points.join(' L')+' L595 160 L'+points[0].split(',')[0]+' 160 Z':'');
  el('point').setAttribute('cy',samples.length?samples[samples.length-1].y:-10);
 }catch(e){el('state').textContent='Sin conexión';el('detail').textContent='Reintentando…'}
}
async function tick(){if(!document.hidden)await refresh();setTimeout(tick,4000)}
tick();
</script></body></html>)HTML";
