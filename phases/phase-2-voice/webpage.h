#pragma once
#include <pgmspace.h>

const char webpage[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1, maximum-scale=1, user-scalable=no, viewport-fit=cover">
<meta name="theme-color" content="#04060d">
<title>ESP32 RC COCKPIT</title>
<style>
  :root{
    --bg:#04060d; --cy:#00f0ff; --mg:#ff2bd6; --am:#ffb300; --rd:#ff2a55; --gr:#22ff9a;
    --line:rgba(0,240,255,.28); --dim:rgba(255,255,255,.06); --txt:#e8f6ff; --mut:#6f86a3;
    --font:"Orbitron","Bahnschrift","Rajdhani","Arial Narrow",Impact,system-ui,sans-serif;
  }
  *{box-sizing:border-box;-webkit-tap-highlight-color:transparent}
  html,body{margin:0;width:100%;height:100dvh;overflow:hidden;background:var(--bg);color:var(--txt);
    font-family:var(--font);touch-action:none;user-select:none;-webkit-user-select:none}
  body::before{content:"";position:fixed;inset:0;z-index:0;
    background:radial-gradient(ellipse at 50% -10%,rgba(0,240,255,.18),transparent 55%),
               radial-gradient(ellipse at 100% 100%,rgba(255,43,214,.14),transparent 50%)}
  .grid{position:fixed;left:-60%;right:-60%;bottom:0;height:48%;z-index:0;pointer-events:none;
    background-image:linear-gradient(rgba(0,240,255,.16) 1px,transparent 1px),linear-gradient(90deg,rgba(0,240,255,.16) 1px,transparent 1px);
    background-size:46px 46px;transform:perspective(320px) rotateX(62deg);transform-origin:bottom;
    animation:gm 1.4s linear infinite;-webkit-mask-image:linear-gradient(transparent,#000);mask-image:linear-gradient(transparent,#000)}
  @keyframes gm{to{background-position:0 46px}}
  .scan{position:fixed;inset:0;z-index:50;pointer-events:none;opacity:.3;
    background:repeating-linear-gradient(0deg,rgba(0,0,0,.35) 0 1px,transparent 1px 3px)}

  .app{position:relative;z-index:1;display:flex;flex-direction:column;height:100dvh;
    padding:max(8px,env(safe-area-inset-top)) max(10px,env(safe-area-inset-right)) max(8px,env(safe-area-inset-bottom)) max(10px,env(safe-area-inset-left));gap:8px}
  .chamfer{clip-path:polygon(14px 0,100% 0,100% calc(100% - 14px),calc(100% - 14px) 100%,0 100%,0 14px)}
  .panel{position:relative;background:linear-gradient(160deg,rgba(12,20,40,.92),rgba(5,8,18,.95));
    border:1px solid var(--line);box-shadow:inset 0 0 28px rgba(0,240,255,.08)}
  .panel::after{content:"";position:absolute;left:0;top:0;width:34px;height:2px;background:var(--cy);box-shadow:0 0 10px var(--cy)}

  .top{display:flex;align-items:center;justify-content:space-between;padding:6px 12px;flex-shrink:0;gap:8px;flex-wrap:wrap}
  .brand{font-weight:900;font-style:italic;letter-spacing:.2em;font-size:13px;color:var(--cy);text-shadow:0 0 12px var(--cy)}
  .brand b{color:var(--mg);text-shadow:0 0 12px var(--mg)}
  .chips{display:flex;gap:6px;align-items:center;flex-wrap:wrap}
  .chip{font-size:10px;font-weight:800;letter-spacing:.08em;padding:4px 8px;border:1px solid var(--line);
    background:rgba(0,240,255,.06);color:var(--cy);display:inline-flex;gap:5px;align-items:center}
  .chip .dot{width:7px;height:7px;border-radius:50%;background:var(--rd);box-shadow:0 0 9px var(--rd)}
  .chip.ok{color:var(--gr);border-color:rgba(34,255,154,.4)} .chip.ok .dot{background:var(--gr);box-shadow:0 0 10px var(--gr)}
  .chip.warn{color:var(--am);border-color:rgba(255,179,0,.45)} .chip.warn .dot{background:var(--am);box-shadow:0 0 9px var(--am)}
  .chip.bad{color:#ff8aa3;border-color:rgba(255,42,85,.4)}
  #ping.good{color:var(--gr)} #ping.mid{color:var(--am)} #ping.high{color:var(--rd)}
  .iconbtn{width:30px;height:26px;border:1px solid var(--line);background:rgba(0,240,255,.06);color:var(--cy);font:800 13px var(--font);cursor:pointer}

  .deck{flex:1;min-height:0;display:grid;gap:10px;
    grid-template-columns:1fr 1.4fr 1fr;grid-template-areas:"throttle center steer"}
  @media (orientation:portrait){
    .deck{grid-template-columns:1fr 1fr;grid-template-rows:auto 1fr;grid-template-areas:"center center" "throttle steer"}
  }
  .throttle{grid-area:throttle} .center{grid-area:center} .steer{grid-area:steer}
  .col{display:flex;flex-direction:column;align-items:center;min-height:0;padding:10px 8px}
  .lbl{font-size:9px;font-weight:800;letter-spacing:.22em;color:var(--mut);text-transform:uppercase;align-self:flex-start;margin:0 0 4px 6px}
  .val{font-size:22px;font-weight:900;font-style:italic;color:var(--cy);text-shadow:0 0 12px var(--cy);min-height:28px}

  .segs{display:flex;gap:3px}
  .segs.v{flex-direction:column;position:absolute;inset:0;padding:4px 20px}
  .segs.h{flex-direction:row;width:92%;height:16px}
  .seg{flex:1;background:var(--dim);border-radius:2px;transition:background .05s,box-shadow .05s}
  .seg.on{background:var(--c);box-shadow:0 0 10px var(--c)}
  .seg.mid{background:rgba(255,255,255,.18)}

  .lever{position:relative;flex:1;width:88px;min-height:60px;margin:2px 0 6px}
  .handle{position:absolute;left:50%;top:50%;width:78px;height:34px;transform:translate(-50%,-50%);
    background:linear-gradient(180deg,#9ff6ff,#00c8e0 55%,#007c90);pointer-events:none;
    clip-path:polygon(8px 0,calc(100% - 8px) 0,100% 50%,calc(100% - 8px) 100%,8px 100%,0 50%);will-change:transform}
  .handle::after{content:"";position:absolute;left:14px;right:14px;top:50%;height:2px;background:rgba(0,40,60,.55)}

  .center{display:flex;flex-direction:column;align-items:center;justify-content:space-between;padding:8px 10px;min-height:0;gap:4px}
  .gaugebox{position:relative;width:100%;flex:1;min-height:86px;display:flex;align-items:center;justify-content:center}
  .gaugebox svg{width:100%;max-height:100%}
  .readout{position:absolute;left:0;right:0;bottom:6%;text-align:center;pointer-events:none}
  .speed{font-size:clamp(30px,8vh,58px);font-weight:900;font-style:italic;line-height:1;color:#fff;text-shadow:0 0 18px var(--cy)}
  .unit{font-size:9px;letter-spacing:.3em;color:var(--mut)}
  .gearrow{display:flex;gap:10px;align-items:center;justify-content:center;margin:2px 0}
  .gear{width:36px;height:36px;display:flex;align-items:center;justify-content:center;font-size:20px;font-weight:900;font-style:italic;
    border:2px solid var(--cy);color:var(--cy);text-shadow:0 0 10px var(--cy);box-shadow:0 0 14px rgba(0,240,255,.35),inset 0 0 10px rgba(0,240,255,.2)}
  .gear.R{border-color:var(--mg);color:var(--mg);text-shadow:0 0 10px var(--mg);box-shadow:0 0 14px rgba(255,43,214,.4),inset 0 0 10px rgba(255,43,214,.2)}
  .gear.N{border-color:var(--mut);color:var(--mut);text-shadow:none;box-shadow:none}
  #status{font-size:12px;font-weight:900;letter-spacing:.18em;color:var(--cy);min-width:110px;text-align:center}
  #status.stopped{color:var(--rd);text-shadow:0 0 10px var(--rd)}

  .hudgrid{display:grid;grid-template-columns:1fr 1fr;gap:6px;width:100%}
  .hudbox{border:1px solid var(--line);background:rgba(0,240,255,.04);padding:5px 8px;display:flex;flex-direction:column;gap:2px}
  .hudbox.alert{border-color:rgba(255,42,85,.75);background:rgba(255,42,85,.12);box-shadow:inset 0 0 14px rgba(255,42,85,.2)}
  .hudbox.ok{border-color:rgba(34,255,154,.45)}
  .hudk{font-size:8px;letter-spacing:.16em;color:var(--mut)}
  .hudv{font-size:11px;font-weight:800;letter-spacing:.08em;color:var(--cy);white-space:nowrap;overflow:hidden;text-overflow:ellipsis}
  .hudbox.alert .hudv{color:#ff8aa3}
  .hudbox.ok .hudv{color:var(--gr)}
  .vask{display:none;gap:4px;margin-top:3px;align-items:center}
  .vask.show{display:flex}
  .vbtn{flex:1;height:22px;border:1px solid var(--line);background:#0c1830;color:var(--cy);font:800 9px var(--font);letter-spacing:.1em;cursor:pointer}
  .vbtn.go{background:linear-gradient(180deg,#6bffb8,#00c878);color:#002414;border-color:#b8ffe0}
  .vbtn.no{background:rgba(255,42,85,.18);color:#ff8aa3;border-color:rgba(255,42,85,.5)}

  .aux{display:flex;flex-wrap:wrap;gap:5px;justify-content:center;width:100%;margin-top:2px}
  .btn{height:36px;padding:0 10px;min-width:58px;font:800 10px var(--font);letter-spacing:.12em;color:var(--txt);cursor:pointer;
    border:1px solid var(--line);background:linear-gradient(180deg,#14223d,#0a1224);
    clip-path:polygon(8px 0,100% 0,100% calc(100% - 8px),calc(100% - 8px) 100%,0 100%,0 8px);transition:transform .05s,filter .05s}
  .btn:active{transform:scale(.94);filter:brightness(1.4)}
  .btn.on{color:#001418;background:linear-gradient(180deg,#7ff6ff,#00c8e0);border-color:#e8fdff}
  .handle.lk{background:linear-gradient(180deg,#ffe29a,#ffb300 55%,#b36b00)}
  .btn.turbo.on{background:linear-gradient(180deg,#ffd36b,#ff8a00);color:#2a1400}
  .btn.voice.on{background:linear-gradient(180deg,#6bffb8,#00c878);color:#002414;border-color:#b8ffe0}
  .btn.voice.err{border-color:rgba(255,42,85,.6);color:#ff8aa3}
  .btn.stop{color:#fff;background:linear-gradient(180deg,#ff2a55,#a3103a);border-color:#ffb0c0;flex-basis:100%}
  @media (min-width:760px) and (orientation:landscape){.btn.stop{flex-basis:auto}}

  .wheelwrap{flex:1;min-height:0;width:100%;display:flex;align-items:center;justify-content:center}
  #wheel{height:100%;max-height:210px;max-width:100%;aspect-ratio:1/1;will-change:transform;filter:drop-shadow(0 0 10px rgba(0,240,255,.5))}
  .sarrows{display:flex;justify-content:space-between;width:92%;font-size:10px;color:var(--mut);letter-spacing:.2em;margin:2px 0 4px}

  .tab{position:fixed;left:0;top:50%;transform:translateY(-50%);z-index:30;width:22px;height:60px;
    border:1px solid var(--line);border-left:none;background:#0a1224;color:var(--cy);font:900 14px var(--font);cursor:pointer}
  .backdrop{position:fixed;inset:0;background:rgba(0,0,0,.7);z-index:60;display:none}
  .backdrop.open{display:block}
  .drawer{position:fixed;inset:0 auto 0 0;width:min(86vw,320px);z-index:70;background:#060a15;border-right:1px solid var(--line);
    transform:translateX(-100%);transition:transform .2s ease;padding:16px;display:flex;flex-direction:column;gap:12px}
  .drawer.open{transform:none}
  .drawer h3{margin:0;font-size:12px;letter-spacing:.2em;color:var(--cy)}
  .row{display:flex;justify-content:space-between;align-items:center;font-size:11px;gap:8px;letter-spacing:.08em}
  .log{flex:1;min-height:100px;background:#02040a;border:1px solid var(--line);padding:8px;font:11px monospace;color:var(--cy);overflow-y:auto;white-space:pre-wrap}
  input[type=range]{accent-color:var(--cy)}
</style>
</head>
<body>
<div class="grid"></div><div class="scan"></div>
<button class="tab" id="tab">&gt;</button>
<div class="backdrop" id="backdrop"></div>
<aside class="drawer" id="drawer">
  <div class="row"><h3>SETTINGS</h3><button class="btn" id="closeD" style="height:28px;min-width:40px">X</button></div>
  <div class="row"><span>MAX POWER <b id="spdVal">180</b></span><input type="range" id="spd" min="100" max="255" value="180" style="width:130px"></div>
  <div class="row"><span>START POWER <b id="stVal">135</b></span><input type="range" id="st" min="0" max="220" value="135" style="width:130px"></div>
  <div class="row"><span>STEER RANGE <b id="lkVal">90</b>&deg;</span><input type="range" id="lk" min="30" max="360" value="90" style="width:130px"></div>
  <div class="row" style="line-height:1.5;color:var(--mut)">KEYS: W/S throttle, A/D steer, SPACE stop, SHIFT turbo, H horn, L lights, C auto lock</div>
  <div class="row" style="line-height:1.5;color:var(--mut)">VOICE: Forward, Backward, Left, Right, Stop, Faster, Slower</div>
  <h3>LOG</h3><div class="log" id="log">Ready...</div>
</aside>

<div class="app">
  <div class="top panel chamfer">
    <div class="brand">ESP32<b>//</b>RC</div>
    <div class="chips">
      <span class="chip" id="wifiChip"><span class="dot"></span><span id="wifiText">WIFI --</span></span>
      <span class="chip" id="ping">-- MS</span>
      <span class="chip bad" id="conn"><span class="dot"></span><span id="connText">OFFLINE</span></span>
      <button class="iconbtn" id="fs" title="Fullscreen">[ ]</button>
    </div>
  </div>

  <div class="deck">
    <section class="panel chamfer col throttle" id="tPad">
      <div class="lbl">Throttle</div>
      <div class="lever" id="lever"><div class="segs v" id="tSegs"></div><div class="handle" id="handle"></div></div>
      <div class="val" id="tVal">0</div>
    </section>

    <section class="panel chamfer center">
      <div class="gaugebox">
        <svg viewBox="0 0 200 124" id="gauge">
          <defs><linearGradient id="gg" x1="0" x2="1"><stop offset="0" stop-color="#00f0ff"/><stop offset=".6" stop-color="#ffb300"/><stop offset="1" stop-color="#ff2a55"/></linearGradient></defs>
          <path d="M20 108 A80 80 0 0 1 180 108" fill="none" stroke="rgba(255,255,255,.07)" stroke-width="12" stroke-linecap="round"/>
          <path id="arc" d="M20 108 A80 80 0 0 1 180 108" fill="none" stroke="url(#gg)" stroke-width="12" stroke-linecap="round"
                stroke-dasharray="251.33" stroke-dashoffset="251.33"/>
          <g id="ticks" stroke="rgba(0,240,255,.5)"></g>
        </svg>
        <div class="readout"><div class="speed" id="speed">0</div><div class="unit">POWER %</div></div>
      </div>
      <div class="gearrow"><div class="gear N" id="gear">N</div><div id="status" class="stopped">STOP</div></div>
      <div class="hudgrid">
        <div class="hudbox" id="obsBox"><span class="hudk">ULTRASONIC</span><span class="hudv" id="obsVal">-- CM | WAIT</span></div>
        <div class="hudbox" id="voiceBox"><span class="hudk">VOICE CHAT</span><span class="hudv" id="voiceVal">TAP MIC</span><div class="vask" id="vAsk"><button class="vbtn go" id="vSend">SEND</button><button class="vbtn no" id="vCancel">NO</button></div></div>
      </div>
      <div class="aux">
        <button class="btn on" id="lockBtn">AUTO LOCK</button>
        <button class="btn turbo" id="turboBtn">TURBO</button>
        <button class="btn" id="gyroBtn">GYRO</button>
        <button class="btn voice" id="voiceBtn">MIC</button>
        <button class="btn" id="hornBtn">HORN</button>
        <button class="btn" id="lightBtn">LIGHTS</button>
        <button class="btn" id="customBtn">AUX</button>
        <button class="btn stop" id="stopBtn">STOP</button>
      </div>
    </section>

    <section class="panel chamfer col steer" id="sPad">
      <div class="lbl">Steering</div>
      <div class="wheelwrap">
        <svg id="wheel" viewBox="0 0 100 100">
          <circle cx="50" cy="50" r="42" fill="none" stroke="#0b1a30" stroke-width="11"/>
          <circle cx="50" cy="50" r="42" fill="none" stroke="#00f0ff" stroke-width="3"/>
          <circle cx="50" cy="50" r="36.5" fill="none" stroke="rgba(0,240,255,.35)" stroke-width="1"/>
          <line x1="8" y1="50" x2="92" y2="50" stroke="#0b1a30" stroke-width="9"/><line x1="8" y1="50" x2="92" y2="50" stroke="#00f0ff" stroke-width="2"/>
          <line x1="50" y1="50" x2="50" y2="92" stroke="#0b1a30" stroke-width="9"/><line x1="50" y1="50" x2="50" y2="92" stroke="#00f0ff" stroke-width="2"/>
          <circle cx="50" cy="50" r="11" fill="#07101f" stroke="#ff2bd6" stroke-width="2.5"/>
          <rect x="46.5" y="3" width="7" height="12" fill="#ffb300"/>
        </svg>
      </div>
      <div class="sarrows"><span>&lt; L</span><span>360&deg;</span><span>R &gt;</span></div>
      <div class="segs h" id="sSegs"></div>
      <div class="val" id="sVal">0</div>
    </section>
  </div>
</div>

<script>
const $=id=>document.getElementById(id);
const clamp=(v,a,b)=>Math.max(a,Math.min(b,v));
let sock=null,tVal=0,sVal=0,gyroOn=false,maxPwr=180,pingT=0;
let lastMsg='',lastSentTime=0,dirty=false;
const SEND_MIN_MS=20,HEARTBEAT_MS=80;
let voiceTimer=null;

function log(m){const l=$('log');l.textContent=(l.textContent+'\n'+m).slice(-800);l.scrollTop=l.scrollHeight}
const buzz=n=>{try{navigator.vibrate&&navigator.vibrate(n)}catch(e){}};

const colorFor=(k,rev)=>rev?(k<6?'#ff2bd6':'#ff2a55'):(k<5?'#00f0ff':k<8?'#ffb300':'#ff2a55');
function seg(parent,c,mid){const d=document.createElement('div');d.className='seg'+(mid?' mid':'');if(c)d.style.setProperty('--c',c);parent.appendChild(d);return d}
const fwd=[],rev=[],left=[],right=[];
(function(){
  const t=$('tSegs');
  const top=[];for(let k=9;k>=0;k--)top.push(seg(t,colorFor(k,false)));
  seg(t,null,true);
  const bot=[];for(let k=0;k<10;k++)bot.push(seg(t,colorFor(k,true)));
  top.reverse().forEach(e=>fwd.push(e)); bot.forEach(e=>rev.push(e));
  const s=$('sSegs');
  const l=[];for(let k=9;k>=0;k--)l.push(seg(s,colorFor(k,true)));
  seg(s,null,true);
  const r=[];for(let k=0;k<10;k++)r.push(seg(s,colorFor(k,false)));
  l.reverse().forEach(e=>left.push(e)); r.forEach(e=>right.push(e));
  const g=$('ticks'),NS='http://www.w3.org/2000/svg';
  for(let i=0;i<=20;i++){
    const a=Math.PI-i/20*Math.PI,long=i%5===0,r1=long?60:64,r2=70;
    const ln=document.createElementNS(NS,'line');
    ln.setAttribute('x1',100+r1*Math.cos(a));ln.setAttribute('y1',108-r1*Math.sin(a));
    ln.setAttribute('x2',100+r2*Math.cos(a));ln.setAttribute('y2',108-r2*Math.sin(a));
    ln.setAttribute('stroke-width',long?2:1);g.appendChild(ln);
  }
})();
const setSegs=(arr,v)=>arr.forEach((e,k)=>e.classList.toggle('on',v>k*10+3));

function updateWifiChip(){
  const netOn=navigator.onLine!==false,wsOn=sock&&sock.readyState===1;
  const wc=$('wifiChip'),wt=$('wifiText');
  if(!netOn){wc.className='chip bad';wt.textContent='WIFI DOWN'}
  else if(wsOn){wc.className='chip ok';wt.textContent='WIFI LINKED'}
  else{wc.className='chip warn';wt.textContent='WIFI READY'}
}
addEventListener('online',updateWifiChip);
addEventListener('offline',updateWifiChip);

function updateObstacle(data){
  const parts=data.split(',');
  if(parts.length<4)return;
  const dist=parseFloat(parts[1]),valid=parts[2]==='1',latched=parts[3]==='1';
  const box=$('obsBox'),val=$('obsVal');
  if(!valid||dist<0){
    box.className='hudbox alert';
    val.textContent='INVALID | FWD BLOCKED';
  }else if(latched){
    box.className='hudbox alert';
    val.textContent=dist.toFixed(1)+' CM | BRAKE LATCHED';
  }else{
    box.className='hudbox ok';
    val.textContent=dist.toFixed(1)+' CM | CLEAR';
  }
}

function connect(){
  updateWifiChip();
  sock=new WebSocket('ws://'+location.hostname+':81/');
  sock.onopen=()=>{$('connText').textContent='ONLINE';$('conn').className='chip ok';updateWifiChip();send('V'+maxPwr);send('S'+$('st').value);log('WS connected');flush(true)};
  sock.onclose=()=>{$('connText').textContent='OFFLINE';$('conn').className='chip bad';$('ping').textContent='-- MS';$('ping').className='chip';$('obsBox').className='hudbox';$('obsVal').textContent='-- CM | OFFLINE';updateWifiChip();setTimeout(connect,300)};
  sock.onerror=()=>sock.close();
  sock.onmessage=e=>{
    if(e.data==='P'){const ms=Math.round(performance.now()-pingT),p=$('ping');
      p.textContent=ms+' MS';p.className='chip '+(ms<40?'good':ms<100?'mid':'high')}
    else if(e.data.startsWith('S,')){updateObstacle(e.data)}
  };
}
function send(m){if(sock&&sock.readyState===1){sock.send(m);return true}return false}
const ctrlMsg=()=>'D,'+tVal+','+sVal;

function flush(force){
  const now=performance.now(),msg=ctrlMsg(),changed=msg!==lastMsg,isStop=(tVal===0&&sVal===0);
  if(force||(changed&&(isStop||now-lastSentTime>=SEND_MIN_MS))){send(msg);lastMsg=msg;lastSentTime=now;dirty=false}
  else if(changed)dirty=true;
}
setInterval(()=>{
  const now=performance.now();
  if(dirty)flush(true);
  else if(now-lastSentTime>=HEARTBEAT_MS){send(tVal===0&&sVal===0?'H':ctrlMsg());lastSentTime=now}
},SEND_MIN_MS);
setInterval(()=>{pingT=performance.now();send('P')},1000);

let locked=false,lockOn=true,handleT='translate(-50%,-50%)',wheelTouch=false,wAng=0,STEER_LOCK=90;
function syncHandle(){
  const r=$('lever').getBoundingClientRect();
  const half=Math.max(10,r.height/2-17);
  handleT='translate(-50%,calc(-50% - '+(tVal/100*half)+'px))';
  $('handle').style.transform=handleT;
}
function render(){
  setSegs(fwd,tVal);setSegs(rev,-tVal);setSegs(right,sVal);setSegs(left,-sVal);
  $('tVal').textContent=(tVal>0?'+':'')+tVal;
  $('sVal').textContent=(sVal>0?'R ':sVal<0?'L ':'')+Math.abs(sVal);
  const mag=Math.max(Math.abs(tVal),Math.abs(sVal)*.7)/100,pct=Math.round(mag*maxPwr/255*100);
  $('speed').textContent=pct;
  $('arc').style.strokeDashoffset=251.33*(1-pct/100);
  const gr=$('gear'),g=tVal>0?'D':tVal<0?'R':'N';gr.textContent=g;gr.className='gear '+g;
  let label='STOP';
  if(tVal||sVal){const t=tVal>20?'FWD':tVal<-20?'REV':'',s=sVal>20?'RIGHT':sVal<-20?'LEFT':'';label=(t&&s)?t+'-'+s:(t||s||'MOVE')}
  const st=$('status');st.textContent=locked?label+' [LOCK]':label;st.className=label==='STOP'?'stopped':'';
  const w=$('wheel');w.style.transition=(wheelTouch||gyroOn)?'none':'transform .3s cubic-bezier(.2,.8,.2,1)';
  w.style.transform='rotate('+wAng+'deg)';
}
function setLock(v){locked=v;$('handle').classList.toggle('lk',v);render()}
function resetThrottle(){tVal=0;handleT='translate(-50%,-50%)';$('handle').style.transform=handleT;setLock(false)}
function update(){render();flush(false)}

function emergencyStop(src){
  if(voiceTimer){clearTimeout(voiceTimer);voiceTimer=null}
  pendingVoice=null;if($('vAsk'))$('vAsk').classList.remove('show');
  keys.f=keys.b=keys.l=keys.r=false;kT=0;kS=0;kbOwn=false;wheelTouch=false;
  tVal=0;sVal=0;wAng=0;resetThrottle();render();flush(true);buzz(60);
  if(src)log('EMERGENCY STOP ('+src+')');
}

function bindPad(pad,track,horizontal,onNorm,onEnd){
  let active=false;
  const move=e=>{
    const r=track.getBoundingClientRect();
    const n=horizontal?((e.clientX-r.left)/r.width)*2-1:-(((e.clientY-r.top)/r.height)*2-1);
    onNorm(clamp(n,-1,1),r);
  };
  pad.addEventListener('pointerdown',e=>{e.preventDefault();active=true;pad.setPointerCapture(e.pointerId);onEnd(true);move(e)});
  pad.addEventListener('pointermove',e=>{if(active)move(e)});
  const end=()=>{if(!active)return;active=false;onEnd(false)};
  ['pointerup','pointercancel','lostpointercapture'].forEach(ev=>pad.addEventListener(ev,end));
}
const dz=n=>{const d=.08;return Math.abs(n)<d?0:Math.round(Math.sign(n)*(Math.abs(n)-d)/(1-d)*100)};

bindPad($('tPad'),$('lever'),false,(n,r)=>{
  const half=r.height/2-17;
  handleT='translate(-50%,calc(-50% - '+(n*half)+'px))';$('handle').style.transform=handleT;
  tVal=dz(n);update();
},down=>{
  if(down){setLock(false);return}
  if(lockOn&&Math.abs(tVal)>=15){setLock(true);buzz([10,20,10]);log('Throttle locked at '+tVal);update()}
  else{resetThrottle();update()}
});

(function(){
  const pad=$('sPad'),wheel=$('wheel');let drag=false,last=0;
  const angle=e=>{const r=wheel.getBoundingClientRect(),dx=e.clientX-(r.left+r.width/2),dy=e.clientY-(r.top+r.height/2);
    return Math.hypot(dx,dy)<10?null:Math.atan2(dy,dx)*180/Math.PI};
  const apply=()=>{sVal=dz(clamp(wAng/STEER_LOCK,-1,1));update()};
  pad.addEventListener('pointerdown',e=>{if(gyroOn)return;e.preventDefault();drag=true;wheelTouch=true;pad.setPointerCapture(e.pointerId);
    const a=angle(e);last=a===null?0:a;buzz(8)});
  pad.addEventListener('pointermove',e=>{if(!drag)return;const a=angle(e);if(a===null)return;
    let d=a-last;if(d>180)d-=360;if(d<-180)d+=360;last=a;wAng=clamp(wAng+d,-360,360);apply()});
  const end=()=>{if(!drag)return;drag=false;wheelTouch=false;wAng=0;sVal=0;update()};
  ['pointerup','pointercancel','lostpointercapture'].forEach(ev=>pad.addEventListener(ev,end));
})();

function onOrient(e){
  if(!gyroOn)return;
  const tilt=innerWidth>innerHeight?e.beta:e.gamma;if(tilt==null)return;
  const d=5,range=30,n=Math.abs(tilt)<d?0:Math.sign(tilt)*Math.min(1,(Math.abs(tilt)-d)/(range-d));
  sVal=Math.round(n*100);wAng=n*STEER_LOCK;update();
}
$('gyroBtn').addEventListener('click',async()=>{
  if(!gyroOn&&typeof DeviceOrientationEvent!=='undefined'&&typeof DeviceOrientationEvent.requestPermission==='function'){
    const res=await DeviceOrientationEvent.requestPermission();if(res!=='granted')return log('Gyro denied');
  }
  gyroOn=!gyroOn;$('gyroBtn').classList.toggle('on',gyroOn);
  if(gyroOn)addEventListener('deviceorientation',onOrient);else{removeEventListener('deviceorientation',onOrient);sVal=0;wAng=0;update()}
  buzz(15);log('Gyro '+(gyroOn?'ON':'OFF'));
});

const horn=$('hornBtn');
horn.addEventListener('pointerdown',e=>{e.preventDefault();horn.classList.add('on');send('A,H,1');buzz(30)});
['pointerup','pointercancel','pointerleave'].forEach(ev=>horn.addEventListener(ev,()=>{if(horn.classList.contains('on')){horn.classList.remove('on');send('A,H,0')}}));
function toggle(id,key){const b=$(id);b.addEventListener('click',()=>{b.classList.toggle('on');send('A,'+key+','+(b.classList.contains('on')?1:0));buzz(15)})}
toggle('lightBtn','L');toggle('customBtn','C');

$('lockBtn').addEventListener('click',()=>{lockOn=!lockOn;$('lockBtn').classList.toggle('on',lockOn);
  if(!lockOn&&locked){resetThrottle();update()}buzz(15);log('Auto lock '+(lockOn?'ON':'OFF'))});
const turbo=$('turboBtn');
turbo.addEventListener('pointerdown',e=>{e.preventDefault();turbo.classList.add('on');maxPwr=255;send('V255');buzz([20,30,20]);render()});
['pointerup','pointercancel','pointerleave'].forEach(ev=>turbo.addEventListener(ev,()=>{
  if(turbo.classList.contains('on')){turbo.classList.remove('on');maxPwr=+$('spd').value;send('V'+maxPwr);render()}}));

$('stopBtn').addEventListener('pointerdown',e=>{e.preventDefault();emergencyStop('BTN')});

const dr=$('drawer'),bd=$('backdrop');
const tg=o=>{dr.classList.toggle('open',o);bd.classList.toggle('open',o)};
$('tab').addEventListener('click',()=>tg(true));$('closeD').addEventListener('click',()=>tg(false));bd.addEventListener('click',()=>tg(false));
$('spd').addEventListener('input',e=>{maxPwr=+e.target.value;$('spdVal').textContent=maxPwr;send('V'+maxPwr);render()});
$('st').addEventListener('input',e=>{$('stVal').textContent=e.target.value;send('S'+e.target.value)});
$('lk').addEventListener('input',e=>{STEER_LOCK=+e.target.value;$('lkVal').textContent=STEER_LOCK});
$('fs').addEventListener('click',()=>{const d=document.documentElement;
  if(!document.fullscreenElement&&d.requestFullscreen)d.requestFullscreen().then(()=>{try{screen.orientation.lock('landscape')}catch(e){}}).catch(()=>{});
  else if(document.exitFullscreen)document.exitFullscreen()});

// ---- Voice Control (Web Speech API - Chat & Confirm) ----
const SR=window.SpeechRecognition||window.webkitSpeechRecognition;
let recog=null,voiceOn=false,pendingVoice=null;
function setVoiceHUD(txt,cls,ask){
  $('voiceVal').textContent=txt;
  $('voiceBox').className='hudbox'+(cls?' '+cls:'');
  $('vAsk').classList.toggle('show',!!ask);
}
function execVoiceCmd(cmd){
  pendingVoice=null;
  if(cmd==='STOP'){emergencyStop('VOICE');setVoiceHUD('SENT: STOP','alert',false);return}
  if(cmd==='FORWARD'){tVal=70;sVal=0;wAng=0}
  else if(cmd==='BACKWARD'){tVal=-70;sVal=0;wAng=0}
  else if(cmd==='LEFT'){sVal=-75;wAng=-0.75*STEER_LOCK}
  else if(cmd==='RIGHT'){sVal=75;wAng=0.75*STEER_LOCK}
  else if(cmd==='FASTER'){maxPwr=clamp(maxPwr+25,100,255);$('spd').value=maxPwr;$('spdVal').textContent=maxPwr;send('V'+maxPwr)}
  else if(cmd==='SLOWER'){maxPwr=clamp(maxPwr-25,100,255);$('spd').value=maxPwr;$('spdVal').textContent=maxPwr;send('V'+maxPwr)}
  syncHandle();render();flush(true);
  setVoiceHUD('SENT: '+cmd,'ok',false);
  log('Voice sent -> '+cmd);
}
function askVoiceCmd(cmd){
  if(cmd==='STOP'){execVoiceCmd('STOP');return}
  pendingVoice=cmd;
  setVoiceHUD('SEND "'+cmd+'"?','ok',true);
  buzz(15);
}
$('vSend').addEventListener('click',()=>{if(pendingVoice)execVoiceCmd(pendingVoice)});
$('vCancel').addEventListener('click',()=>{pendingVoice=null;setVoiceHUD(voiceOn?'LISTENING...':'TAP MIC',voiceOn?'ok':'',false)});
function parseVoice(text){
  const t=text.toLowerCase();
  if(/\b(stop|halt|brake|emergency)\b/.test(t))return 'STOP';
  if(/\b(yes|send|confirm|ok|okay)\b/.test(t))return 'YES';
  if(/\b(no|cancel|nevermind)\b/.test(t))return 'NO';
  if(/\b(forward|ahead|go)\b/.test(t))return 'FORWARD';
  if(/\b(back|backward|reverse)\b/.test(t))return 'BACKWARD';
  if(/\bleft\b/.test(t))return 'LEFT';
  if(/\bright\b/.test(t))return 'RIGHT';
  if(/\b(faster|speed up|boost)\b/.test(t))return 'FASTER';
  if(/\b(slower|slow down)\b/.test(t))return 'SLOWER';
  return null;
}
$('voiceBtn').addEventListener('click',()=>{
  if(!SR){$('voiceBtn').classList.add('err');setVoiceHUD('UNAVAILABLE','alert',false);log('Voice API unsupported in this browser');return}
  if(voiceOn){voiceOn=false;pendingVoice=null;$('voiceBtn').classList.remove('on');$('voiceBtn').textContent='MIC';try{recog&&recog.stop()}catch(e){}setVoiceHUD('TAP MIC','',false);log('Voice OFF');return}
  if(!recog){
    recog=new SR();recog.lang='en-US';recog.continuous=true;recog.interimResults=true;
    recog.onresult=ev=>{
      const res=ev.results[ev.results.length-1];
      const tr=res[0].transcript.trim();
      const cmd=parseVoice(tr);
      if(cmd==='STOP'){execVoiceCmd('STOP');return}
      if(res.isFinal&&cmd){
        if(cmd==='YES'&&pendingVoice){execVoiceCmd(pendingVoice)}
        else if(cmd==='NO'&&pendingVoice){pendingVoice=null;setVoiceHUD('CANCELLED','',false)}
        else if(cmd!=='YES'&&cmd!=='NO'){askVoiceCmd(cmd)}
      }else if(tr&&!pendingVoice){setVoiceHUD('YOU: '+tr.toUpperCase(),'',false)}
    };
    recog.onerror=ev=>{
      if(ev.error==='not-allowed'||ev.error==='service-not-allowed'){
        voiceOn=false;$('voiceBtn').classList.remove('on');$('voiceBtn').classList.add('err');$('voiceBtn').textContent='MIC';
        setVoiceHUD('MIC BLOCKED (HTTP)','alert',false);log('Voice blocked: '+ev.error+' (requires HTTPS or browser flag)');
      }else if(ev.error!=='no-speech'){log('Voice err: '+ev.error)}
    };
    recog.onend=()=>{if(voiceOn){try{recog.start()}catch(e){}}};
  }
  try{recog.start();voiceOn=true;$('voiceBtn').classList.add('on');$('voiceBtn').classList.remove('err');$('voiceBtn').textContent='MIC ON';setVoiceHUD('LISTENING...','ok',false);log('Voice ON')}
  catch(e){setVoiceHUD('START FAILED','alert',false);log('Voice start error')}
});

// ---- Keyboard control (laptop): WASD / arrows, Space = stop, Shift = turbo, H = horn, L = lights ----
const keys={f:false,b:false,l:false,r:false},KMAP={w:'f',arrowup:'f',s:'b',arrowdown:'b',a:'l',arrowleft:'l',d:'r',arrowright:'r'};
let kT=0,kS=0,kbOwn=false;
const fire=(el,t)=>el.dispatchEvent(new PointerEvent(t,{bubbles:true,cancelable:true}));
addEventListener('keydown',e=>{
  const k=e.key.toLowerCase();
  if(KMAP[k]||k===' ')e.preventDefault();
  if(e.repeat)return;
  if(KMAP[k])keys[KMAP[k]]=true;
  else if(k===' ')emergencyStop('SPACE');
  else if(k==='shift')fire($('turboBtn'),'pointerdown');
  else if(k==='h')fire($('hornBtn'),'pointerdown');
  else if(k==='l')$('lightBtn').click();
  else if(k==='c')$('lockBtn').click();
});
addEventListener('keyup',e=>{
  const k=e.key.toLowerCase();
  if(KMAP[k])keys[KMAP[k]]=false;
  else if(k==='shift')fire($('turboBtn'),'pointerup');
  else if(k==='h')fire($('hornBtn'),'pointerup');
});
const mv=(c,t,up,dn)=>{const r=(t!==0&&(c===0||Math.sign(c)===Math.sign(t)))?up:dn;return c<t?Math.min(c+r,t):Math.max(c-r,t)};
setInterval(()=>{
  const any=keys.f||keys.b||keys.l||keys.r;
  if(!any&&!kbOwn)return;
  if(any&&!kbOwn){kbOwn=true;wheelTouch=true;resetThrottle()}
  kT=mv(kT,(keys.f?100:0)-(keys.b?100:0),10,25);
  kS=mv(kS,(keys.r?100:0)-(keys.l?100:0),14,30);
  tVal=Math.round(kT);sVal=Math.round(kS);wAng=sVal/100*STEER_LOCK;
  syncHandle();
  update();
  if(!any&&kT===0&&kS===0){kbOwn=false;wheelTouch=false;wAng=0;resetThrottle();render()}
},20);

function failsafe(){emergencyStop('BLUR')}
addEventListener('blur',failsafe);
document.addEventListener('visibilitychange',()=>{if(document.hidden)failsafe()});
document.addEventListener('contextmenu',e=>e.preventDefault());
render();connect();
</script>
</body>
</html>
)rawliteral";
