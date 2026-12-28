// Página que sirve la propia radio por Wi-Fi.
#pragma once
static const char WEB_PAGE[] = R"HTML(<!DOCTYPE html><html lang="es"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>HamOS 25</title>
<style>:root{color-scheme:dark}*{box-sizing:border-box}body{margin:0 auto;max-width:640px;padding:20px 16px;background:#0d1013;color:#fff;font:18px/1.4 system-ui,sans-serif}
h1{font-size:18px;margin:0;color:#8b979f}#f{font-size:clamp(44px,14vw,84px);font-weight:700;line-height:1.1;font-variant-numeric:tabular-nums}#i{color:#8b979f;min-height:26px}
div.r{display:flex;gap:8px;margin:14px 0;flex-wrap:wrap}button,input{font:inherit;min-height:48px;padding:0 16px;border:0;border-radius:6px;background:#262b30;color:#fff;flex:1}
button.on{background:#1e63b0}[hidden]{display:none}input{min-width:0;flex:3;border:1px solid #3a4249}input[type=range]{padding:0;border:0}canvas{width:100%;display:none;margin-top:8px}:focus-visible{outline:3px solid #ff8a1f}</style>
<h1>HamOS 25</h1><div id="f">-</div><div id="i"></div>
<div class="r" id="s"></div><form class="r" id="g"><input id="k" inputmode="decimal" placeholder="kHz" aria-label="Frecuencia en kHz"><button>Ir</button></form>
<div class="r" id="m"></div><div class="r"><input type="range" id="v" min="0" max="63" aria-label="Volumen"></div>
<div class="r"><button id="p">Captura de pantalla</button></div><div class="r"><button id="b">Guardar ajustes y memorias</button><button id="l">Cargarlos</button><input type="file" id="a" accept=".txt" hidden></div><canvas id="c" width="480" height="320"></canvas>
<script>const $=i=>document.getElementById(i),M=['FM','AM','LSB','USB','SYL','SYU','CW'];let S={};
const show=s=>{S=s;$('f').textContent=s.mode==0?(s.hz/1e6).toFixed(2):(s.hz/1e3).toFixed(2);$('i').textContent=[s.mode==0?'MHz':'kHz',s.name,s.rssi+' dBµV',s.snr+' dB','batería '+s.batt+' %'].filter(Boolean).join(' · ');[...$('m').children].forEach((b,i)=>b.className=i==s.mode?'on':'');if(document.activeElement!=$('v'))$('v').value=s.vol};
const set=async o=>{const r=await fetch('/set',{method:'POST',body:new URLSearchParams(o)});r.ok?show(await r.json()):$('i').textContent='La radio no puede ir ahí'};
M.forEach((n,i)=>{const b=document.createElement('button');b.textContent=n;b.onclick=()=>set({mode:i});$('m').append(b)});
[-10,-1,1,10].forEach(d=>{const b=document.createElement('button');b.textContent=(d>0?'+':'−')+Math.abs(d);b.onclick=()=>set({hz:S.hz+d*(S.mode==0?100000:1000)});$('s').append(b)});
$('g').onsubmit=e=>{e.preventDefault();set({hz:Math.round(parseFloat($('k').value.replace(',','.'))*1000)})};$('v').onchange=e=>set({vol:e.target.value});
$('p').onclick=async()=>{const b=new Uint8Array(await(await fetch('/shot')).arrayBuffer()),x=$('c').getContext('2d');let p=0;const w=()=>{p+=2;return b[p-2]|b[p-1]<<8};
while(b[p++]==84){const X=w(),Y=w(),W=w(),H=w(),im=x.createImageData(W,H);let o=0;const put=c=>{im.data.set([(c>>11)*255/31,(c>>5&63)*255/63,(c&31)*255/31,255],o);o+=4};while(o<W*H*4){const n=b[p++];if(n<128)for(let i=0;i<=n;i++)put(w());else{const c=w();for(let i=0;i<n-126;i++)put(c)}}x.putImageData(im,X,Y)}
$('c').style.display='block';$('c').toBlob(u=>{const a=document.createElement('a');a.href=URL.createObjectURL(u);a.download='hamos25-captura.png';a.click()})};
$('b').onclick=()=>location.href='/config';$('l').onclick=()=>$('a').click();
$('a').onchange=async e=>{const f=e.target.files[0];e.target.value='';if(!f||!confirm('Se reemplazan los ajustes y memorias de la radio, y se reinicia.'))return;const r=await fetch('/config',{method:'POST',headers:{'Content-Type':'text/plain'},body:await f.text()});$('i').textContent=r.ok?'Listo, la radio se está reiniciando':await r.text()};
const go=async()=>{try{show(await(await fetch('/state')).json())}catch(e){$('i').textContent='Sin conexión con la radio'}setTimeout(go,1000)};go()</script></html>)HTML";
