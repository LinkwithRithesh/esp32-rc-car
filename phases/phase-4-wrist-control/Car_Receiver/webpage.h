  #pragma once
  #include <pgmspace.h>

  const char webpage[] PROGMEM = R"rawliteral(
  <!DOCTYPE html>
  <html lang="en">
  <head>
  <meta charset="utf-8">
  <meta name="viewport" content="width=device-width, initial-scale=1, maximum-scale=1, user-scalable=no, viewport-fit=cover">
  <meta name="theme-color" content="#0b0f17">
  <title>ESP32 SMART RC</title>
  <style>
  :root{--bg:#0b0f17;--sf:#121a2a;--sf2:#18233a;--line:#26344f;--txt:#e6edf7;--mut:#8797b0;--cy:#38d5f5;--bl:#3b82f6;--gr:#34d399;--am:#f5b942;--rd:#ef4458}
  *{box-sizing:border-box;-webkit-tap-highlight-color:transparent}
  html,body{margin:0;width:100%;height:100dvh;overflow:hidden;background:var(--bg);color:var(--txt);font:13px system-ui,"Segoe UI",Roboto,sans-serif;touch-action:none;user-select:none;-webkit-user-select:none;font-variant-numeric:tabular-nums}
  button{font:700 12px system-ui,sans-serif;letter-spacing:.06em;color:var(--txt);background:var(--sf2);border:1px solid var(--line);border-radius:10px;cursor:pointer;min-height:38px;padding:0 10px}
  button.on{background:linear-gradient(180deg,#5be0fb,#1fb4dd);border-color:#8ceaff;color:#04202b}
  .app{display:flex;flex-direction:column;height:100dvh;gap:8px;padding:max(8px,env(safe-area-inset-top)) max(8px,env(safe-area-inset-right)) max(8px,env(safe-area-inset-bottom)) max(8px,env(safe-area-inset-left))}
  .top{display:flex;align-items:center;gap:6px;flex-shrink:0;padding:6px 10px}
  .brand{display:flex;align-items:center;gap:8px;font-weight:800;letter-spacing:.1em;margin-right:auto;white-space:nowrap}
  .chip{display:inline-flex;align-items:center;gap:5px;font-size:11px;font-weight:700;color:var(--mut);border:1px solid var(--line);border-radius:20px;padding:4px 9px;white-space:nowrap}
  .dot{width:7px;height:7px;border-radius:50%;background:currentColor}
  .chip.ok,#ping.good{color:var(--gr)}.chip.warn,#ping.mid{color:var(--am)}.chip.bad,#ping.high{color:var(--rd)}
  .top button{min-height:32px;min-width:34px}
  .panel{background:linear-gradient(170deg,var(--sf),#0e1522);border:1px solid var(--line);border-radius:14px;box-shadow:0 6px 18px rgba(0,0,0,.3);min-width:0;min-height:0;padding:10px}
  .lbl{font-size:10px;font-weight:700;letter-spacing:.14em;color:var(--mut);text-transform:uppercase}
  .deck{flex:1;min-height:0;display:grid;gap:8px;grid-template-columns:minmax(0,1fr) minmax(0,1.3fr) minmax(0,1.3fr) minmax(0,1.1fr);grid-template-rows:minmax(0,1.3fr) minmax(0,1fr) auto auto;
  grid-template-areas:"thr veh safe str" "thr veh pow str" "thr mode voice str" "thr stop stop str"}
  #tPad{grid-area:thr}#sPad{grid-area:str}.veh{grid-area:veh}.safe{grid-area:safe}.pow{grid-area:pow}.modes{grid-area:mode}.voice{grid-area:voice}#stopBtn{grid-area:stop}
  .col{display:flex;flex-direction:column;align-items:center;gap:6px}
  .val{font-size:24px;font-weight:800;color:var(--cy)}
  .lever{position:relative;flex:1;width:96px;min-height:50px}
  .segs{display:flex;gap:2px}.segs.v{flex-direction:column;position:absolute;inset:0;padding:0 34px}.segs.h{width:90%;height:8px;flex-shrink:0}
  .seg{flex:1;background:rgba(255,255,255,.07);border-radius:2px}.seg.on{background:var(--c)}.seg.mid{background:var(--mut)}
  .handle{position:absolute;left:50%;top:50%;width:84px;height:34px;transform:translate(-50%,-50%);pointer-events:none;border-radius:9px;border:1px solid #b5efff;background:linear-gradient(180deg,#e8f7ff,#8aa6c4);box-shadow:0 4px 12px rgba(0,0,0,.5)}
  .handle::after{content:"";position:absolute;left:18px;right:18px;top:15px;height:2px;background:#27405c}
  .handle.lk{background:linear-gradient(180deg,#ffe4a8,var(--am));border-color:#ffe4a8}
  .wheelwrap{flex:1;min-height:0;width:100%;display:flex;align-items:center;justify-content:center;position:relative}
  .wheelwrap::before{content:"";position:absolute;top:0;left:calc(50% - 1px);width:2px;height:10px;background:var(--am)}
  #wheel{width:100%;height:100%;max-height:230px}
  .veh{display:flex;flex-direction:column;align-items:center;gap:4px}
  .veh svg{flex:1;min-height:0;width:100%}
  #car .arrow{opacity:0;fill:var(--cy)}#car[data-dir="D"] .up{opacity:1}#car[data-dir="R"] .dn{opacity:1}
  #car .beam{fill:var(--mut);opacity:.15}#car[data-s="clear"] .beam{fill:var(--gr)}#car[data-s="block"] .beam{fill:var(--rd);opacity:.35}
  .row{display:flex;justify-content:space-between;align-items:center;gap:8px}
  .veh .row,.pow .row{width:100%;font-size:11px}.row b{color:var(--cy)}
  .hudbox{display:flex;flex-direction:column;justify-content:center;gap:4px;border:1px solid var(--line);border-radius:14px;background:var(--sf);padding:8px 12px;min-width:0;min-height:0}
  .hudbox.ok{border-color:var(--gr)}.hudbox.alert{border-color:var(--rd);background:#2a1420}.hudbox.stale{border-color:var(--am);background:#2a2214}
  .safe{position:relative}.drive{position:absolute;top:8px;right:10px;display:flex;flex-direction:column;align-items:center;gap:3px;font-size:11px}
  .dist{font-size:clamp(28px,7vh,60px);font-weight:800;line-height:1}.dist small{font-size:13px;color:var(--mut)}
  #obsVal{font-size:14px;font-weight:800;letter-spacing:.06em}.ok #obsVal{color:var(--gr)}.alert #obsVal{color:#ff8b9a}.stale #obsVal{color:var(--am)}
  .pow{display:flex;flex-direction:column;align-items:center;justify-content:space-between;gap:2px}
  .gaugebox{position:relative;flex:1;min-height:0;width:100%}.gaugebox svg{width:100%;height:100%}
  .readout{position:absolute;inset:auto 0 0;text-align:center}.speed{display:inline;font-size:22px;font-weight:800}
  .gear{width:32px;height:32px;display:flex;align-items:center;justify-content:center;border:2px solid var(--cy);border-radius:8px;font-size:18px;font-weight:900;color:var(--cy)}
  .gear.R{color:var(--am);border-color:var(--am)}.gear.N{color:var(--mut);border-color:var(--line)}
  #status{font-weight:800;letter-spacing:.1em}#status.stopped{color:var(--mut)}
  .modes{display:grid;grid-template-columns:repeat(4,minmax(0,1fr));gap:6px;align-content:center}
  .modes button{padding:0 2px;font-size:11px}
  .voice{flex-direction:row;align-items:center;justify-content:flex-start;gap:8px}
  #voiceVal{flex:1;min-width:0;font-size:12px;font-weight:700;overflow:hidden;white-space:nowrap;text-overflow:ellipsis}
  .btn.voice.on{animation:pulse 1.4s infinite}@keyframes pulse{50%{box-shadow:0 0 0 5px rgba(56,213,245,.25)}}
  button.err{border-color:var(--rd);color:#ff8b9a}
  .vask{display:none;gap:4px}.vask.show{display:flex}.vbtn.go{background:var(--gr);color:#042418}
  #stopBtn{min-height:52px;font-size:18px;letter-spacing:.25em;background:linear-gradient(180deg,#f4596b,#b91c34);border-color:#ff9aa8}
  #stopBtn:active{filter:brightness(1.3)}
  .backdrop{position:fixed;inset:0;background:rgba(0,0,0,.65);z-index:60;display:none}.backdrop.open{display:block}
  .drawer{position:fixed;inset:0 0 0 auto;width:min(90vw,340px);z-index:70;background:#0e1522;border-left:1px solid var(--line);padding:16px;display:flex;flex-direction:column;gap:12px;overflow-y:auto;touch-action:pan-y;transform:translateX(100%);visibility:hidden;transition:.2s}
  .drawer.open{transform:none;visibility:visible}
  .drawer input[type=range]{width:140px;accent-color:var(--cy)}
  .note{color:var(--mut);line-height:1.5;font-size:11px;overflow-wrap:anywhere}
  .log{flex:1;min-height:110px;flex-shrink:0;overflow-y:auto;touch-action:pan-y;white-space:pre-wrap;font:11px monospace;background:#080c13;border:1px solid var(--line);border-radius:8px;padding:8px}
  @media (orientation:portrait){
  .deck{grid-template-columns:minmax(0,1fr) minmax(0,1fr);grid-template-rows:auto auto minmax(0,1fr) auto auto;grid-template-areas:"safe safe" "voice voice" "thr str" "mode mode" "stop stop"}
  .veh,.pow{display:none}}
  @media (orientation:landscape) and (max-height:540px){
  .deck{grid-template-columns:minmax(0,1fr) minmax(0,1.6fr) minmax(0,1fr);grid-template-rows:minmax(0,1fr) auto auto auto;grid-template-areas:"thr safe str" "thr mode str" "thr voice str" "thr stop str"}
  .veh,.pow{display:none}.panel{padding:6px}.top{padding:3px 8px}.hudbox{padding:4px 10px;gap:1px}#stopBtn{min-height:44px}.modes button,.voice button{min-height:34px}}
  @media (max-width:600px){.brand span,#wifiChip{display:none}}
  @media (prefers-reduced-motion:reduce){*{animation:none!important;transition:none!important}}
  button:disabled{opacity:.4;cursor:not-allowed;border-style:dashed}
  .auxrow{grid-column:1/-1;display:grid;grid-template-columns:repeat(3,minmax(0,1fr));gap:6px}.auxrow button{min-height:28px;font-size:10px;padding:0 2px}
  .stopmini{flex-shrink:0;background:#c3203a;border-color:#ff9aa8;letter-spacing:.2em}
  #turboBtn.arming{border-color:var(--am);color:var(--am)}#turboBtn.on{background:var(--am);border-color:#ffe4a8;color:#2a1800}
  .lbl{color:#9fb0c9}.panel,.hudbox.safe{box-shadow:inset 0 1px 0 rgba(255,255,255,.05),0 6px 18px rgba(0,0,0,.3)}
  @media (orientation:landscape) and (max-height:540px){.auxrow button{min-height:22px}.modes{gap:4px}.modes>button{min-height:30px}.dist{font-size:26px}}
  .batt{display:flex;align-items:center;gap:6px;border:1px solid var(--line);border-radius:10px;padding:3px 8px;color:var(--mut);white-space:nowrap}
  .cell{position:relative;width:26px;height:13px;border:1.5px solid currentColor;border-radius:3px;padding:1.5px}.cell::after{content:"";position:absolute;right:-4px;top:3px;width:2px;height:4px;background:currentColor}
  .cell i{display:block;height:100%;width:0;background:currentColor;border-radius:1px}
  .btxt{display:flex;flex-direction:column;line-height:1.15;font-size:11px}.btxt b{color:var(--txt)}.btxt small{font-size:9px;font-weight:700;letter-spacing:.08em}
  .batt.normal{color:var(--gr)}.batt.low{color:var(--am);border-color:var(--am);background:#2a2214}
  .batt.critical{color:#ff8b9a;border-color:var(--rd);background:#3a1220;animation:batt 1s infinite}@keyframes batt{50%{box-shadow:0 0 0 3px rgba(239,68,88,.55)}}
  .top.battcrit{border-color:var(--rd)}
  @media (max-width:420px){.brand svg{display:none}.top{padding:6px;gap:4px}.batt{padding:3px 6px;gap:4px}.cell{width:20px}#ping{padding:4px 6px}}
  </style>
  </head>
  <body>
  <div class="backdrop" id="backdrop"></div>
  <aside class="drawer" id="drawer">
    <div class="row"><b>SETTINGS</b><button id="closeD">CLOSE</button></div>
    <button id="drawerStop" class="stopmini">STOP</button>
    <div class="row"><span>MAX POWER <b id="spdVal">180</b></span><input type="range" id="spd" min="100" max="255" value="180"></div>
    <div class="row"><span>START POWER <b id="stVal">135</b></span><input type="range" id="st" min="0" max="220" value="135"></div>
    <div class="row"><span>STEER RANGE <b id="lkVal">90</b>&deg;</span><input type="range" id="lk" min="30" max="360" value="90"></div>
    <div class="note">Settings are saved in this browser.<br>Battery % is an estimate from voltage (LOW below 10.5 V, CRITICAL at 9.6 V).<br>Keys: W/A/S/D or arrows, SPACE stop, SHIFT turbo (hold 0.6 s), C auto lock.<br>Voice: forward, backward, left, right, stop, faster, slower.</div>
    <div class="lbl">Connection</div><div class="note" id="info">--</div>
    <div class="lbl">Activity log</div><div class="log" id="log">Ready...</div>
  </aside>
  <div class="app">
    <header class="top panel">
      <div class="brand"><svg width="26" height="26" viewBox="0 0 24 24" fill="none" stroke="#38d5f5" stroke-width="1.8"><rect x="7" y="3" width="10" height="18" rx="3"/><path d="M3 5v5M21 5v5M3 14v5M21 14v5M9 8h6"/></svg><span>ESP32 SMART RC</span></div>
      <div class="batt" id="batt" title="Battery percentage is an estimate from voltage">
        <span class="cell"><i id="battFill"></i></span>
        <span class="btxt"><b><span id="battV">--.-- V</span> <span id="battPct">--%</span></b><small id="battState">OFFLINE</small></span>
      </div>
      <span class="chip" id="wifiChip"><span class="dot"></span><span id="wifiText">WIFI --</span></span>
      <span class="chip bad" id="conn"><span class="dot"></span><span id="connText">OFFLINE</span></span>
      <span class="chip" id="ping">-- MS</span>
      <button id="wristMode" title="Switch between dashboard and wrist control">DASHBOARD</button>
      <button id="fs" title="Fullscreen">&#x26F6;</button>
      <button id="tab" title="Settings">&#9881;</button>
    </header>
    <main class="deck">
      <section class="panel col" id="tPad">
        <div class="lbl">Throttle &middot; FWD &#9650;</div>
        <div class="lever" id="lever"><div class="segs v" id="tSegs"></div><div class="handle" id="handle"></div></div>
        <div class="lbl">REV &#9660;</div>
        <div><span class="val" id="tVal">0</span> %</div>
      </section>
      <section class="panel veh">
        <div class="lbl">4WD vehicle</div>
        <svg id="car" viewBox="0 0 120 170" data-dir="N">
          <path class="beam" d="M60 40 L22 2 H98 Z"/>
          <g fill="#05080d" stroke="#3b4d6e"><rect x="18" y="50" width="18" height="34" rx="5"/><rect x="84" y="50" width="18" height="34" rx="5"/><rect x="18" y="110" width="18" height="34" rx="5"/><rect x="84" y="110" width="18" height="34" rx="5"/></g>
          <rect x="35" y="38" width="50" height="116" rx="14" fill="#18233a" stroke="#38d5f5"/>
          <rect x="45" y="72" width="30" height="46" rx="6" fill="#0b0f17" stroke="#26344f"/>
          <circle cx="52" cy="46" r="4" fill="#38d5f5"/><circle cx="68" cy="46" r="4" fill="#38d5f5"/>
          <path class="arrow up" d="M60 76 l11 17 h-22z"/><path class="arrow dn" d="M60 114 l11-17 h-22z"/>
        </svg>
        <div class="row"><span>Link</span><b id="vLink">OFFLINE</b></div>
        <div class="row"><span>Steering</span><b id="vSteer">CENTRE</b></div>
        <div class="row"><span>Command</span><b id="motor">IDLE</b></div>
        <div class="row"><span>Mode</span><b id="mode">AUTO LOCK</b></div>
      </section>
      <div class="hudbox safe" id="obsBox">
        <span class="lbl">Ultrasonic safety</span>
        <div class="drive"><div class="gear N" id="gear">N</div><div id="status" class="stopped">STOP</div></div>
        <div class="dist"><span id="dist">--</span> <small>cm</small></div>
        <span id="obsVal">WAITING FOR DATA</span>
        <span class="note" id="fwdState">Forward: unknown</span>
      </div>
      <section class="panel pow">
        <div class="lbl">Commanded power</div>
        <div class="gaugebox"><svg viewBox="0 0 200 124">
          <path d="M20 108 A80 80 0 0 1 180 108" fill="none" stroke="#26344f" stroke-width="10" stroke-linecap="round"/>
          <path id="arc" d="M20 108 A80 80 0 0 1 180 108" fill="none" stroke="#38d5f5" stroke-width="10" stroke-linecap="round" stroke-dasharray="251.33" stroke-dashoffset="251.33"/>
          <g id="ticks" stroke="#3b4d6e"></g></svg>
          <div class="readout"><div class="speed" id="speed">0</div> %</div></div>
        <div class="row"><span>Max PWM <b id="maxNow">180</b></span><span>Turbo <b id="turboNow">OFF</b></span></div>
      </section>
      <section class="panel modes">
        <button id="normBtn">NORMAL</button><button class="btn turbo" id="turboBtn">TURBO</button><button class="on" id="lockBtn">AUTO LOCK</button><button id="gyroBtn">GYRO</button>
        <div class="auxrow"><button id="hornBtn" disabled>HORN &middot; N/A</button><button id="lightBtn" disabled>LIGHTS &middot; N/A</button><button id="customBtn" disabled>AUX &middot; N/A</button></div>
      </section>
      <div class="voicewrap voice" style="display:flex;min-width:0;gap:8px">
        <button class="btn voice" id="voiceBtn">MIC</button>
        <div class="hudbox" id="voiceBox" style="flex:1;flex-direction:row;align-items:center"><span id="voiceVal">TAP MIC</span><div class="vask" id="vAsk"><button class="vbtn go" id="vSend">SEND</button><button class="vbtn" id="vCancel">CANCEL</button></div></div>
      </div>
      <button id="stopBtn">STOP</button>
      <section class="panel col" id="sPad">
        <div class="lbl">Steering &middot; <span id="ang">0&deg;</span></div>
        <div class="wheelwrap"><svg id="wheel" viewBox="0 0 100 100" fill="none">
          <circle cx="50" cy="50" r="42" stroke="#2b3a57" stroke-width="10"/><circle cx="50" cy="50" r="47" stroke="#38d5f5" stroke-width="1"/>
          <path d="M10 48H39M61 48H90M50 61V90" stroke="#8797b0" stroke-width="6"/><circle cx="50" cy="50" r="12" fill="#18233a" stroke="#3b82f6" stroke-width="2"/>
          <rect x="47" y="3" width="6" height="10" rx="2" fill="#f5b942"/></svg></div>
        <div class="segs h" id="sSegs"></div>
        <div><span class="val" id="sVal">0</span> %</div>
      </section>
    </main>
  </div>
  <script>
  const $=id=>document.getElementById(id);
  const clamp=(v,a,b)=>Math.max(a,Math.min(b,v));
  let sock=null,tVal=0,sVal=0,gyroOn=false,maxPwr=180,pingT=0, wristMode=false;
  let lastMsg='',lastSentTime=0,dirty=false;
  const SEND_MIN_MS=20,HEARTBEAT_MS=80;
  let voiceTimer=null,stopGen=0,lastPong=0,blocked=false,waitStart=0;
  const releasers=[]; // each touch control registers how to let go of its pointer
  // Firmware pins are all -1 in config.h. Set true only after wiring a pin AND setting it there.
  const AUX_SUPPORT={H:false,L:false,C:false};
  function cancelVoiceTimer(){clearTimeout(voiceTimer);voiceTimer=null}

  function log(m){const l=$('log');l.textContent=(l.textContent+'\n'+m).slice(-800);l.scrollTop=l.scrollHeight}
  const buzz=n=>{try{navigator.vibrate&&navigator.vibrate(n)}catch(e){}};

  const colorFor=(k,rev)=>rev?'#f5b942':'#38d5f5';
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

  let lastTele=0,retries=0,sockErrors=0,wasOpen=false;
  function showSensor(cls,dist,text,fwdText){
    $('obsBox').className='hudbox safe'+(cls?' '+cls:'');$('dist').textContent=dist;$('obsVal').textContent=text;$('fwdState').textContent=fwdText;
    $('car').dataset.s=cls==='ok'?'clear':cls==='alert'?'block':'';
  }
  function setBlocked(b){
    const was=blocked;blocked=b;
    // drop forward input so it cannot restart the car when the obstacle goes away
    if(b&&!was&&tVal>0){haltMotion();log('Forward input cleared: car reports blocked')}
  }
  function updateObstacle(data){
    const p=data.split(',');if(p.length<4)return;
    lastTele=performance.now();
    const d=parseFloat(p[1]),bad=p[2]!=='1'||!(d>=0),latched=p[3]==='1';
    setBlocked(bad||latched);
    if(bad)showSensor('alert','--','SENSOR INVALID','FORWARD BLOCKED');
    else if(latched)showSensor('alert',d.toFixed(1),'OBSTACLE DETECTED','FORWARD BLOCKED');
    else showSensor('ok',d.toFixed(1),'SENSOR CONNECTED','Path clear, forward permitted');
    render();
  }
  setInterval(()=>{
    const now=performance.now(),open=sock&&sock.readyState===1,age=lastTele?now-lastTele:null;
    if(open){
      if(age===null){
        if(now-waitStart>2000)showSensor('stale','--','SENSOR DATA STALE','Nothing received for '+((now-waitStart)/1000).toFixed(0)+' s');
      }else if(age>600){setBlocked(true);showSensor('stale','--','SENSOR DATA STALE','Last data '+(age/1000).toFixed(1)+' s ago')}
    }
    $('info').textContent='Page: '+location.protocol+'//'+location.host+' | Socket: '+WS_URL+' | Reconnects: '+retries+' | Socket errors: '+sockErrors+' | Sensor data age: '+(age===null?'--':Math.round(age)+' ms');
  },250);
  // HTTPS needs a reverse proxy that forwards /ws to the car's port 81
  const WS_URL=location.protocol==='https:'?'wss://'+location.host+'/ws':'ws://'+location.hostname+':81/';
  // ---- Battery (information only: never changes any control) ----
  const BATT_LOW=10.5,BATT_CRIT=9.6,BATT_HYST=0.3,BATT_STALE_MS=3500; // pack volts
  const BATT_CURVE=[[9.6,0],[10.5,10],[10.8,20],[11.1,40],[11.4,60],[11.85,75],[12.15,90],[12.6,100]];
  let battLevel=0,battNext=0,battCount=0,battWarned=0,lastBatt=0,battWait=0;
  function battPercent(v){
    if(v<=BATT_CURVE[0][0])return 0;
    for(let i=1;i<BATT_CURVE.length;i++){const [a,p]=BATT_CURVE[i-1],[b,q]=BATT_CURVE[i];if(v<=b)return Math.round(p+(q-p)*(v-a)/(b-a))}
    return 100;
  }
  function paintBattery(cls,v,pct,state){
    $('batt').className='batt'+(cls?' '+cls:'');$('battV').textContent=v;$('battPct').textContent=pct;$('battState').textContent=state;
    document.querySelector('.top').classList.toggle('battcrit',cls==='critical');
  }
  function resetBattery(state){lastBatt=0;battCount=0;paintBattery('','--.-- V','--%',state);$('battFill').style.width='0'}
  function updateBattery(data){
    const p=data.split(','),v=parseFloat(p[1]);lastBatt=performance.now();
    if(p[2]!=='1'||!(v>0)){battCount=0;paintBattery('','--.-- V','--%','SENSOR INVALID');$('battFill').style.width='0';return}
    let want=v<=BATT_CRIT?2:v<BATT_LOW?1:0;
    // recovering needs extra margin, so the warning does not flicker
    if(want<battLevel&&v<(battLevel===2?BATT_CRIT:BATT_LOW)+BATT_HYST)want=battLevel;
    // a change must hold for 3 readings, so a short motor-start dip is ignored
    if(want===battLevel)battCount=0;
    else{battCount=want===battNext?battCount+1:1;battNext=want;if(battCount>=3){battLevel=want;battCount=0}}
    if(battLevel>battWarned){buzz(battLevel===2?[200,100,200]:120);log('Battery '+(battLevel===2?'CRITICAL':'LOW')+' at '+v.toFixed(2)+' V')}
    battWarned=battLevel;
    const pct=battPercent(v);
    paintBattery(['normal','low','critical'][battLevel],v.toFixed(2)+' V','~'+pct+'%',['NORMAL','LOW','CRITICAL'][battLevel]);
    $('battFill').style.width=pct+'%';
  }
  setInterval(()=>{
    if(!sock||sock.readyState!==1)return;
    if(performance.now()-(lastBatt||battWait)>BATT_STALE_MS){battCount=0;paintBattery('','--.-- V','--%',lastBatt?'DATA STALE':'NO DATA');$('battFill').style.width='0'}
  },500);

  function connect(){
    updateWifiChip();
    sock=new WebSocket(WS_URL);
    sock.onopen=()=>{haltMotion();resetBattery('WAITING');battWait=performance.now();wasOpen=true;lastPong=waitStart=performance.now();lastTele=0;blocked=false;$('vLink').textContent='ONLINE';
      showSensor('','--','WAITING FOR SENSOR','Forward: unknown');
      if(AUX_SUPPORT.L)send('A,L,'+($('lightBtn').classList.contains('on')?1:0));if(AUX_SUPPORT.C)send('A,C,'+($('customBtn').classList.contains('on')?1:0));$('connText').textContent='ONLINE';$('conn').className='chip ok';updateWifiChip();send('V'+maxPwr);send('S'+$('st').value);send(wristMode?'M,W':'M,D');log('WS connected');flush(true)};
    sock.onclose=()=>{if(wasOpen){wasOpen=false;emergencyStop('LINK LOST')}$('vLink').textContent='OFFLINE';resetBattery('OFFLINE');$('connText').textContent='OFFLINE';$('conn').className='chip bad';$('ping').textContent='-- MS';$('ping').className='chip';lastTele=0;retries++;showSensor('','--','OFFLINE','Forward: unknown');$('connText').textContent='RECONNECTING #'+retries;updateWifiChip();setTimeout(connect,300)};
    sock.onerror=()=>{sockErrors++;if(sockErrors<4)log('WebSocket error');sock.close()};
    sock.onmessage=e=>{
      if(e.data==='P'){lastPong=performance.now();const ms=Math.round(performance.now()-pingT),p=$('ping');
        p.textContent=ms+' MS';p.className='chip '+(ms<40?'good':ms<100?'mid':'high')}
      else if(e.data.startsWith('S,')){updateObstacle(e.data)}
      else if(e.data.startsWith('B,')){updateBattery(e.data)}
      else if(e.data.startsWith('W,')&&wristMode){const w=e.data.split(',');$('wristMode').textContent=w[1]==='1'?'WRIST: LINKED':'WRIST: NO SIGNAL'}
    };
  }
  function send(m){if(sock&&sock.readyState===1){sock.send(m);return true}return false}
  const ctrlMsg=()=>'D,'+tVal+','+sVal;

  function flush(force){
    if(wristMode){dirty=false;return}
    const now=performance.now(),msg=ctrlMsg(),changed=msg!==lastMsg,isStop=(tVal===0&&sVal===0);
    if(force||(changed&&(isStop||now-lastSentTime>=SEND_MIN_MS))){send(msg);lastMsg=msg;lastSentTime=now;dirty=false}
    else if(changed)dirty=true;
  }
  setInterval(()=>{
    const now=performance.now();
    if(dirty)flush(true);
    else if(now-lastSentTime>=HEARTBEAT_MS){send(wristMode?'H':(tVal===0&&sVal===0?'H':ctrlMsg()));lastSentTime=now}
  },SEND_MIN_MS);
  setInterval(()=>{
    if(!sock||sock.readyState!==1)return;
    if(performance.now()-lastPong>3000){ // dead link: don't wait for the browser to notice
      const s=sock,closed=s.onclose;s.onopen=s.onclose=s.onerror=s.onmessage=null;s.close();log('No reply from car');closed();return}
    pingT=performance.now();send('P')},1000);

  let locked=false,lockOn=true,handleT='translate(-50%,-50%)',wheelTouch=false,wAng=0,STEER_LOCK=90;
  function syncHandle(){
    const r=$('lever').getBoundingClientRect();
    const half=Math.max(10,r.height/2-17);
    handleT='translate(-50%,calc(-50% - '+(tVal/100*half)+'px))';
    $('handle').style.transform=handleT;
  }
  $('wristMode').addEventListener('click',()=>{
    haltMotion();
    wristMode=!wristMode;
    send(wristMode?'M,W':'M,D');
    $('wristMode').textContent=wristMode?'WRIST MODE':'DASHBOARD';
    $('wristMode').classList.toggle('on',wristMode);
    log('Control source: '+(wristMode?'WRIST':'DASHBOARD'));
  });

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
    $('ang').textContent=(wAng>0.5?'R ':wAng<-0.5?'L ':'')+Math.round(Math.abs(wAng))+'\u00b0';
    const turbo=$('turboBtn').classList.contains('on');
    $('maxNow').textContent=maxPwr;$('turboNow').textContent=turbo?'ON':'OFF';$('car').dataset.dir=g;
    $('vSteer').textContent=sVal>0?'RIGHT '+sVal+'%':sVal<0?'LEFT '+-sVal+'%':'CENTRE';
    $('motor').textContent=g==='D'?(blocked?'FWD (BLOCKED)':'FORWARD'):g==='R'?'REVERSE':sVal?'PIVOT':'IDLE';
    const modes=[turbo&&'TURBO',lockOn&&'AUTO LOCK',gyroOn&&'GYRO'].filter(Boolean);
    $('mode').textContent=modes.join(' + ')||'NORMAL';$('normBtn').classList.toggle('on',!modes.length);
  }
  function setLock(v){locked=v;$('handle').classList.toggle('lk',v);render()}
  function resetThrottle(){tVal=0;handleT='translate(-50%,-50%)';$('handle').style.transform=handleT;setLock(false)}
  function update(){render();flush(false)}

  // Clears every movement input and sends zero. Does not brake: the motors may coast.
  function haltMotion(){
    cancelVoiceTimer();stopGen++;
    releasers.forEach(f=>f());
    cancelTurbo();releaseHorn();
    if(gyroOn){gyroOn=false;$('gyroBtn').classList.remove('on');removeEventListener('deviceorientation',onOrient)}
    keys.f=keys.b=keys.l=keys.r=false;kT=0;kS=0;kbOwn=false;wheelTouch=false;
    tVal=0;sVal=0;wAng=0;dirty=false;resetThrottle();render();flush(true);
  }
  // STOP: halt everything and switch voice off until the user taps MIC again
  function emergencyStop(src){
    haltMotion();disableVoice('STOPPED - TAP MIC','');buzz(60);
    if(src)log('STOP ('+src+')');
  }

  function bindPad(pad,track,horizontal,onNorm,onEnd){
    let active=false,gen=0,pid=null;
    releasers.push(()=>{active=false;try{if(pid!==null&&pad.hasPointerCapture(pid))pad.releasePointerCapture(pid)}catch(e){}pid=null});
    const move=e=>{
      const r=track.getBoundingClientRect();
      const n=horizontal?((e.clientX-r.left)/r.width)*2-1:-(((e.clientY-r.top)/r.height)*2-1);
      onNorm(clamp(n,-1,1),r);
    };
    pad.addEventListener('pointerdown',e=>{e.preventDefault();if(e.button!==0)return;active=true;pid=e.pointerId;gen=stopGen;cancelVoiceTimer();pad.setPointerCapture(e.pointerId);onEnd(true);move(e)});
    pad.addEventListener('pointermove',e=>{if(active&&gen===stopGen)move(e)});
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
    if(lockOn&&Math.abs(tVal)>=15&&!(blocked&&tVal>0)){setLock(true);buzz([10,20,10]);log('Throttle locked at '+tVal);update()}
    else{resetThrottle();update()}
  });

  (function(){
    const pad=$('sPad'),wheel=$('wheel');let drag=false,last=0,gen=0,pid=null;
    releasers.push(()=>{drag=false;try{if(pid!==null&&pad.hasPointerCapture(pid))pad.releasePointerCapture(pid)}catch(e){}pid=null});
    const angle=e=>{const r=wheel.getBoundingClientRect(),dx=e.clientX-(r.left+r.width/2),dy=e.clientY-(r.top+r.height/2);
      return Math.hypot(dx,dy)<10?null:Math.atan2(dy,dx)*180/Math.PI};
    const apply=()=>{sVal=dz(clamp(wAng/STEER_LOCK,-1,1));update()};
    pad.addEventListener('pointerdown',e=>{if(gyroOn||e.button!==0)return;e.preventDefault();drag=true;pid=e.pointerId;gen=stopGen;cancelVoiceTimer();wheelTouch=true;pad.setPointerCapture(e.pointerId);
      const a=angle(e);last=a===null?0:a;buzz(8)});
    pad.addEventListener('pointermove',e=>{if(!drag||gen!==stopGen)return;const a=angle(e);if(a===null)return;
      let d=a-last;if(d>180)d-=360;if(d<-180)d+=360;last=a;wAng=clamp(wAng+d,-360,360);apply()});
    const end=()=>{if(!drag)return;drag=false;wheelTouch=false;wAng=0;sVal=0;update()};
    ['pointerup','pointercancel','lostpointercapture'].forEach(ev=>pad.addEventListener(ev,end));
  })();

  let gyroArmed=false;
  function onOrient(e){
    if(!gyroOn)return;
    let tilt=innerWidth>innerHeight?e.beta:e.gamma;if(tilt==null)return;
    const ang=(screen.orientation&&screen.orientation.angle)??window.orientation??0;
    if(innerWidth>innerHeight&&(ang===270||ang===-90))tilt=-tilt;
    if(!gyroArmed){if(Math.abs(tilt)>=5)return;gyroArmed=true;log('Gyro ready')}
    const d=5,range=30,n=Math.abs(tilt)<d?0:Math.sign(tilt)*Math.min(1,(Math.abs(tilt)-d)/(range-d));
    sVal=Math.round(n*100);wAng=n*STEER_LOCK;update();
  }
  $('gyroBtn').addEventListener('click',async()=>{
    const asked=stopGen;
    if(!gyroOn&&typeof DeviceOrientationEvent!=='undefined'&&typeof DeviceOrientationEvent.requestPermission==='function'){
      const res=await DeviceOrientationEvent.requestPermission();if(res!=='granted')return log('Gyro denied');
      if(asked!==stopGen)return; // STOP pressed while the prompt was open
    }
    gyroArmed=false;
    cancelVoiceTimer();gyroOn=!gyroOn;$('gyroBtn').classList.toggle('on',gyroOn);
    if(gyroOn)addEventListener('deviceorientation',onOrient);else{removeEventListener('deviceorientation',onOrient);sVal=0;wAng=0;update()}
    buzz(15);log('Gyro '+(gyroOn?'ON':'OFF'));render();
  });

  $('lockBtn').addEventListener('click',()=>{lockOn=!lockOn;$('lockBtn').classList.toggle('on',lockOn);
    if(!lockOn&&locked){resetThrottle();update()}buzz(15);log('Auto lock '+(lockOn?'ON':'OFF'));render()});

  // ---- aux outputs (disabled unless AUX_SUPPORT says the firmware pin exists) ----
  const horn=$('hornBtn');
  function releaseHorn(){if(horn.classList.contains('on')){horn.classList.remove('on');send('A,H,0')}}
  horn.addEventListener('pointerdown',e=>{e.preventDefault();if(horn.disabled)return;horn.classList.add('on');send('A,H,1')});
  ['pointerup','pointercancel','pointerleave'].forEach(v=>horn.addEventListener(v,releaseHorn));
  [['lightBtn','L','LIGHTS'],['customBtn','C','AUX'],['hornBtn','H','HORN']].forEach(([id,key,name])=>{
    const b=$(id);
    if(AUX_SUPPORT[key]){b.disabled=false;b.textContent=name}else b.title='Not configured in config.h';
    if(key!=='H')b.addEventListener('click',()=>{b.classList.toggle('on');send('A,'+key+','+(b.classList.contains('on')?1:0))});
  });

  // ---- turbo: hold for 0.6 s to engage, release to cancel ----
  const turbo=$('turboBtn');let turboTimer=null;
  function startTurbo(){
    if(turboTimer||turbo.classList.contains('on'))return;
    turbo.classList.add('arming');turbo.textContent='HOLD...';
    turboTimer=setTimeout(()=>{turboTimer=null;turbo.classList.remove('arming');turbo.classList.add('on');turbo.textContent='TURBO ON';maxPwr=255;send('V255');buzz([20,30,20]);render()},600);
  }
  function cancelTurbo(){
    clearTimeout(turboTimer);turboTimer=null;turbo.classList.remove('arming');turbo.textContent='TURBO';
    if(turbo.classList.contains('on')){turbo.classList.remove('on');maxPwr=+$('spd').value;send('V'+maxPwr);render()}
  }
  turbo.addEventListener('pointerdown',e=>{e.preventDefault();if(e.button===0)startTurbo()});
  turbo.addEventListener('pointermove',e=>{const r=turbo.getBoundingClientRect();if(e.clientX<r.left||e.clientX>r.right||e.clientY<r.top||e.clientY>r.bottom)cancelTurbo()});
  ['pointerup','pointercancel','pointerleave','lostpointercapture'].forEach(v=>turbo.addEventListener(v,cancelTurbo));

  ['stopBtn','drawerStop'].forEach(id=>{
    $(id).addEventListener('pointerdown',e=>{e.preventDefault();emergencyStop('BTN')});
    $(id).addEventListener('click',e=>{if(e.detail===0)emergencyStop('BTN')}); // keyboard / screen reader
  });

  const dr=$('drawer'),bd=$('backdrop');
  const tg=o=>{dr.classList.toggle('open',o);bd.classList.toggle('open',o)};
  $('tab').addEventListener('click',()=>{haltMotion();tg(true)});$('closeD').addEventListener('click',()=>tg(false));bd.addEventListener('click',()=>tg(false));
  $('spd').addEventListener('input',e=>{maxPwr=+e.target.value;$('spdVal').textContent=maxPwr;send('V'+maxPwr);render()});
  $('st').addEventListener('input',e=>{$('stVal').textContent=e.target.value;send('S'+e.target.value)});
  $('lk').addEventListener('input',e=>{STEER_LOCK=+e.target.value;$('lkVal').textContent=STEER_LOCK});
  $('fs').addEventListener('click',()=>{const d=document.documentElement;
    if(!document.fullscreenElement&&d.requestFullscreen)d.requestFullscreen().then(()=>{try{screen.orientation.lock('landscape')}catch(e){}}).catch(()=>{});
    else if(document.exitFullscreen)document.exitFullscreen()});

  // ---- Voice Control (Web Speech API - confirm before moving) ----
  const SR=window.SpeechRecognition||window.webkitSpeechRecognition;
  let recog=null,voiceOn=false,voiceStarting=false,pendingVoice=null,pendingTimer=null,netFails=0;
  function setVoiceHUD(txt,cls,ask){
    $('voiceVal').textContent=txt;$('voiceVal').title=txt;
    $('voiceBox').className='hudbox'+(cls?' '+cls:'');
    $('vAsk').classList.toggle('show',!!ask);
  }
  function clearPending(){pendingVoice=null;clearTimeout(pendingTimer);$('vAsk').classList.remove('show')}
  const listening=()=>setVoiceHUD('LISTENING...','ok',false);
  function disableVoice(msg,cls){
    const had=voiceOn||pendingVoice,r=recog;
    recog=null;voiceOn=voiceStarting=false;clearPending(); // recog=null makes late events no-ops
    if(r){try{r.abort()}catch(e){}}
    $('voiceBtn').classList.remove('on');$('voiceBtn').textContent='MIC';
    if(had)setVoiceHUD(msg,cls,false);
  }
  function execVoiceCmd(cmd){
    clearPending();
    if(cmd==='STOP'){emergencyStop('VOICE');setVoiceHUD('STOP SENT - TAP MIC','alert',false);return}
    const move=['FORWARD','BACKWARD','LEFT','RIGHT'].includes(cmd);
    if(move){
      if(!sock||sock.readyState!==1){setVoiceHUD('NOT SENT: CAR OFFLINE','alert',false);return}
      if(cmd==='FORWARD'&&blocked){setVoiceHUD('NOT SENT: FORWARD BLOCKED','alert',false);return}
      haltMotion(); // every voice move starts from zero, so no old throttle survives
      if(cmd==='FORWARD')tVal=70;else if(cmd==='BACKWARD')tVal=-70;
      else{sVal=cmd==='LEFT'?-75:75;wAng=sVal/100*STEER_LOCK}
      syncHandle();render();flush(true);
      voiceTimer=setTimeout(()=>{haltMotion();log('Voice move finished')},1500);
    }else{
      maxPwr=clamp(+$('spd').value+(cmd==='FASTER'?25:-25),100,255);
      $('spd').value=maxPwr;$('spd').dispatchEvent(new Event('input'));
    }
    setVoiceHUD('SENT: '+cmd,'ok',false);log('Voice sent -> '+cmd);
  }
  function askVoiceCmd(cmd){
    clearPending();pendingVoice=cmd;
    setVoiceHUD('CONFIRM '+cmd+'?','ok',true);buzz(15);
    pendingTimer=setTimeout(()=>{clearPending();setVoiceHUD('CONFIRMATION EXPIRED','',false)},6000);
  }
  $('vSend').addEventListener('click',()=>{if(pendingVoice)execVoiceCmd(pendingVoice)});
  $('vCancel').addEventListener('click',()=>{clearPending();voiceOn?listening():setVoiceHUD('TAP MIC','',false)});
  function parseVoice(text){
    const t=text.toLowerCase().trim().replace(/[.!?]+$/,'');
    if(/\b(stop|halt|brake|emergency)\b/.test(t))return 'STOP';
    if(/^(yes|send|confirm|ok|okay)$/.test(t))return 'YES';
    if(/^(no|cancel|never ?mind)$/.test(t))return 'NO';
    if(/\b(back|backward|backwards|reverse)\b/.test(t))return 'BACKWARD';
    if(/\bleft\b/.test(t))return 'LEFT';
    if(/\bright\b/.test(t))return 'RIGHT';
    if(/\b(forward|ahead|go)\b/.test(t))return 'FORWARD';
    if(/\b(faster|speed up|boost)\b/.test(t))return 'FASTER';
    if(/\b(slower|slow down)\b/.test(t))return 'SLOWER';
    return null;
  }
  const VOICE_ERR={'not-allowed':'MIC PERMISSION DENIED','service-not-allowed':'SPEECH SERVICE REFUSED','network':'SPEECH NETWORK ERROR','audio-capture':'NO MICROPHONE FOUND','language-not-supported':'LANGUAGE NOT SUPPORTED'};
  function startVoice(){
    if(!SR){$('voiceBtn').classList.add('err');setVoiceHUD('UNSUPPORTED BROWSER','alert',false);log('Speech recognition unsupported');return}
    const r=new SR(),done=new Set();let session=0;
    recog=r;r.lang='en-US';r.continuous=true;r.interimResults=true;
    r.onstart=()=>{if(r!==recog)return;voiceStarting=false;session++;if(!pendingVoice)listening()};
    r.onresult=ev=>{
      for(let i=ev.resultIndex;i<ev.results.length;i++){
        if(r!==recog)return;
        const res=ev.results[i],tr=res[0].transcript.trim(),cmd=parseVoice(tr),id=session+':'+i;
        netFails=0;
        if(cmd==='STOP'){execVoiceCmd('STOP');return}
        if(!res.isFinal){if(!pendingVoice)setVoiceHUD('PROCESSING: '+tr,'',false);continue}
        if(done.has(id))continue;done.add(id);
        if(cmd==='YES'){if(pendingVoice)execVoiceCmd(pendingVoice)}
        else if(cmd==='NO'){clearPending();setVoiceHUD('CANCELLED','',false)}
        else if(cmd)askVoiceCmd(cmd);
        else if(!pendingVoice)setVoiceHUD('NOT RECOGNISED: '+tr,'',false);
      }
    };
    r.onerror=ev=>{
      if(r!==recog||ev.error==='no-speech'||ev.error==='aborted')return;
      const msg=VOICE_ERR[ev.error]||'RECOGNITION SERVICE FAILED';
      log('Voice error: '+ev.error+(ev.error==='not-allowed'?' (check permission; needs HTTPS)':''));
      if(ev.error==='network'&&++netFails<3){setVoiceHUD(msg+' - RETRYING','alert',false);return}
      disableVoice(msg,'alert');$('voiceBtn').classList.add('err');setVoiceHUD(msg,'alert',false);
    };
    r.onend=()=>{if(r===recog&&voiceOn){try{r.start()}catch(e){disableVoice('RECOGNITION SERVICE FAILED','alert')}}};
    try{
      voiceOn=voiceStarting=true;netFails=0;r.start();
      $('voiceBtn').classList.add('on');$('voiceBtn').classList.remove('err');$('voiceBtn').textContent='MIC ON';
      setVoiceHUD('MIC ENABLED - STARTING','',false);log('Voice ON');
    }catch(e){disableVoice('START FAILED','alert');log('Voice start error')}
  }
  $('voiceBtn').addEventListener('click',()=>{
    if(voiceOn){disableVoice('TAP MIC','');log('Voice OFF')}else startVoice();
  });

  // ---- Keyboard control (laptop): WASD / arrows, Space = stop, Shift = turbo ----
  const keys={f:false,b:false,l:false,r:false},KMAP={w:'f',arrowup:'f',s:'b',arrowdown:'b',a:'l',arrowleft:'l',d:'r',arrowright:'r'};
  let kT=0,kS=0,kbOwn=false;
  const fire=(el,t)=>el.dispatchEvent(new PointerEvent(t,{bubbles:true,cancelable:true}));
  addEventListener('keydown',e=>{
    const k=e.key.toLowerCase();
    if(KMAP[k]||k===' ')e.preventDefault();
    if(e.repeat)return;
    if(KMAP[k])keys[KMAP[k]]=true;
    else if(k===' ')emergencyStop('SPACE');
    else if(k==='shift')startTurbo();
    else if(k==='h')fire($('hornBtn'),'pointerdown');
    else if(k==='l')$('lightBtn').click();
    else if(k==='c')$('lockBtn').click();
  });
  addEventListener('keyup',e=>{
    const k=e.key.toLowerCase();
    if(KMAP[k])keys[KMAP[k]]=false;
    else if(k==='shift')cancelTurbo();
    else if(k==='h')releaseHorn();
  });
  const mv=(c,t,up,dn)=>{const r=(t!==0&&(c===0||Math.sign(c)===Math.sign(t)))?up:dn;return c<t?Math.min(c+r,t):Math.max(c-r,t)};
  setInterval(()=>{
    const any=keys.f||keys.b||keys.l||keys.r;
    if(!any&&!kbOwn)return;
    if(any&&!kbOwn){kbOwn=true;cancelVoiceTimer();wheelTouch=true;resetThrottle()}
    kT=mv(kT,(keys.f?100:0)-(keys.b?100:0),10,25);
    kS=mv(kS,(keys.r?100:0)-(keys.l?100:0),14,30);
    tVal=Math.round(kT);sVal=Math.round(kS);wAng=sVal/100*STEER_LOCK;
    syncHandle();
    update();
    if(!any&&kT===0&&kS===0){kbOwn=false;wheelTouch=false;wAng=0;resetThrottle();render()}
  },20);

  function failsafe(){
    if(voiceStarting&&!document.hidden){haltMotion();return} // the mic permission prompt blurs some browsers
    emergencyStop('BLUR');
  }
  addEventListener('blur',failsafe);
  document.addEventListener('visibilitychange',()=>{if(document.hidden)failsafe()});
  document.addEventListener('contextmenu',e=>e.preventDefault());
  $('normBtn').addEventListener('click',()=>{if(gyroOn)$('gyroBtn').click();if(lockOn)$('lockBtn').click();render()});
  // ---- saved settings ----
  ['spd','st','lk'].forEach(id=>{
    const el=$(id);
    try{const v=localStorage.getItem('rc_'+id);if(v!==null){el.value=v;el.dispatchEvent(new Event('input'))}}catch(e){}
    el.addEventListener('input',()=>{try{localStorage.setItem('rc_'+id,el.value)}catch(e){}});
  });
  $('wristMode').textContent='DASHBOARD';render();connect();
  </script>
  </body>
  </html>
  )rawliteral";