// The web page (served by web.cpp). Plain HTML + JS, no libraries.
#include "config.h"
#if WEB_ENABLED
extern const char WEB_PAGE[];
const char WEB_PAGE[] = R"HTML(<!DOCTYPE html>
<html lang="en"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>pH-303</title>
<style>
:root{--bg:#16171a;--panel:#212329;--line:#33363e;--text:#e8e8ea;--dim:#8a8d96;--or:#ff9a1f;--red:#ff3b30;--blue:#2f7dff;--a:#2bd94a;--b:#d040ff}
*{box-sizing:border-box}
body{margin:0;background:var(--bg);color:var(--text);font:14px/1.35 system-ui,sans-serif}
header{position:sticky;top:0;z-index:5;display:flex;flex-wrap:wrap;gap:8px;align-items:center;padding:8px 12px;background:#0e0f11;border-bottom:1px solid var(--line)}
h1{font-size:17px;margin:0 8px 0 0;letter-spacing:.5px}h1 b{color:var(--a)}
h2{font-size:13px;text-transform:uppercase;letter-spacing:1px;color:var(--dim);margin:0 0 8px}
main{display:grid;gap:12px;padding:12px;max-width:1100px;margin:auto}
section{background:var(--panel);border:1px solid var(--line);border-radius:8px;padding:10px 12px}
button,select,input{background:#2c2f37;color:var(--text);border:1px solid var(--line);border-radius:5px;padding:6px 10px;font:inherit}
button{cursor:pointer}button:hover{border-color:#555}button:disabled{opacity:.4;cursor:default}
button.on{background:var(--or);color:#000;border-color:var(--or)}
#play.on{background:var(--red);border-color:var(--red);color:#fff}
.va.on{background:var(--a);border-color:var(--a);color:#000}.vb.on{background:var(--b);border-color:var(--b);color:#000}
#dot{width:9px;height:9px;border-radius:50%;background:#555;margin-left:auto}#dot.ok{background:var(--a)}
.tools{display:flex;flex-wrap:wrap;gap:6px;align-items:center;margin-bottom:8px}
.tools .t{color:var(--dim);margin-left:6px}
.muted{color:var(--dim);font-size:12px}
@keyframes bl{50%{background:#fff;color:#000}}
#songs{max-height:240px;overflow-y:auto;border:1px solid var(--line);border-radius:6px;margin-bottom:8px}
.song{display:flex;gap:10px;padding:5px 8px;cursor:pointer;border-bottom:1px solid #2a2c33}
.song:hover{background:#2a2c33}.song.sel{outline:2px solid #fff;outline-offset:-2px}
.song .n{color:var(--dim);width:28px;text-align:right}
.song.cur{background:var(--or);color:#000}.song.cur .n{color:#000}
.song.q{animation:bl .5s steps(2) infinite}
.song .tag{margin-left:auto;font-size:11px}
.parts{display:grid;grid-template-columns:repeat(8,1fr);gap:4px}
.pb{padding:6px 0;text-align:center}
.pb small{display:block;font-size:10px;color:var(--dim)}
.pb.cur{background:var(--or);color:#000;border-color:var(--or)}.pb.cur small{color:#000}
.pb.edit{outline:2px solid #fff;outline-offset:-2px}
.pb.pend{animation:bl .25s steps(2) infinite}
.pb.empty{opacity:.45}
.bars{display:flex;gap:3px;flex-wrap:wrap}
.bars button{min-width:34px;padding:4px 0}
.bars button.play{box-shadow:inset 0 -3px 0 var(--red)}
#roll{display:grid;grid-template-columns:34px repeat(16,1fr);gap:1px;background:var(--line);border:1px solid var(--line);user-select:none;touch-action:manipulation}
#roll div{background:#1b1c20;height:15px;font-size:10px;color:var(--dim);display:flex;align-items:center;justify-content:center}
#roll .k{justify-content:flex-start;padding-left:3px;background:#24262c}
#roll .bk{background:#17181b}#roll .k.bk{background:#101113}
#roll .c{border-top:1px solid #3a3d46}
#roll .n{background:var(--or)!important}
#roll .n.ac{background:var(--red)!important}
#roll .tie{background:#a65f00!important}
#roll .ph{box-shadow:inset 0 0 0 9px rgba(255,255,255,.14)}
#roll .row{height:22px;cursor:pointer;color:var(--text);font-size:11px}
#roll .row.k{color:var(--dim);font-size:10px}
#roll .row.ya{background:var(--red)!important}#roll .row.ys{background:var(--blue)!important}#roll .row.yt{background:#a65f00!important}
#roll .beat{border-left:1px solid #50535c}
.sl{display:grid;grid-template-columns:repeat(auto-fill,minmax(150px,1fr));gap:8px 16px}
.sl label{display:block;font-size:12px;color:var(--dim)}
.sl label b{float:right;color:var(--text);font-weight:500}
input[type=range]{width:100%;accent-color:var(--or);padding:0}
</style></head><body>
<header>
 <h1>p<b>H</b>-303</h1>
 <button id="play">RUN</button>
 <button class="va" data-v="0">A</button><button class="vb" data-v="1">B</button>
 <span id="status" class="muted"></span>
 <div id="dot" title="connection"></div>
</header>
<main>
<section><h2>Songs <span class="muted" id="sinfo"></span></h2>
 <div id="songs"></div>
 <div class="tools"><button id="sload">Load</button><button id="sren">Rename</button><button id="scopy">Copy</button>
 <button id="sdel">Delete</button><button id="snew">New song</button></div>
 <p class="muted">Pick a song, then Load: while playing it starts when the playing part's loop ends. New, Copy, Delete and Restore write to flash, so they need the pH-303 stopped.</p>
</section>
<section><h2>Parts of <span id="pname"></span></h2>
 <div class="parts" id="parts"></div>
 <p class="muted">Click a part to edit it and play it (while playing it starts when the playing part's loop ends), as the white keys.</p>
</section>
<section>
 <h2>Edit <span id="ename"></span></h2>
 <div class="tools"><span class="t">Length</span><select id="len"></select>
  <span class="t">Bar</span><span class="bars" id="bars"></span>
  <label class="muted"><input type="checkbox" id="follow"> follow</label></div>
 <div class="tools">
  <button id="odn">Oct &minus;</button><button id="oup">Oct +</button>
  <button id="rl">&#9664;</button><button id="rr">&#9654;</button>
  <button id="cpb">Copy bar</button><button id="psb">Paste bar</button><button id="clb">Clear bar</button>
  <button id="cpp">Copy part</button><button id="psp">Paste part</button>
 </div>
 <div id="roll"></div>
 <p class="muted">Click a cell to place a note (again to remove it); A/B at the top picks the voice. TIE holds the note before it; ACC and SLIDE go on notes. Copy part, load another song, Paste part: that copies parts between songs. Edits play at once and are saved on the pH-303 2 s after it stops.</p>
</section>
<section><h2>Sound <span id="sname"></span></h2><div class="sl" id="vsl"></div>
 <h2 style="margin-top:14px">Master</h2><div class="sl" id="gsl"></div>
 <p class="muted">Saved with the song (but VOLUME and A/B MIX are the player's).</p></section>
<section><h2>Backup</h2>
 <div class="tools"><a href="/api/backup" download="pH-303 songs.bin"><button>Download all songs</button></a>
 <button id="rest">Restore from a backup...</button><input type="file" id="rfile" accept=".bin" style="display:none">
 <button id="save">Save now</button><button id="fact">Factory songs 1-8</button></div>
 <p class="muted" id="binfo">The backup is one file with every song (the edited ones as they are now). Restoring replaces all songs on the pH-303 with the backup's.</p>
</section>
<section><h2>Wi-Fi</h2>
 <p id="wstat" class="muted"></p>
 <div class="tools"><button id="wscan">Scan</button><select id="wlist" style="min-width:180px"><option value="">(scan for networks)</option></select></div>
 <div class="tools"><input id="wssid" placeholder="network name" style="min-width:180px">
 <input id="wpass" type="password" placeholder="password" style="min-width:160px">
 <button id="wjoin">Join</button><button id="wforget">Use own network</button></div>
 <p class="muted">If the network can't be joined within 20 s, the pH-303 makes its own network again (pH-303, password acid3030), and this page opens by itself when you join it.</p>
</section>
</main>
<script>
const $=s=>document.querySelector(s),NB=8,NS=16;
const NN=['C','C#','D','D#','E','F','F#','G','G#','A','A#','B'];
const nn=n=>NN[n%12]+(Math.floor(n/12)-1),num2=n=>String(n+1).padStart(2,'0');
let st=null,ev=0,ep=0,eb=0,part=null,base=36,gen=-1,myGen=-1,lg=-1,dirtyP=0,songs=[],sel=-1,clipBar=null,clipPart=null;
async function req(u,body){const r=await fetch(u,body?{method:'POST',body}:{});const t=await r.text();
 if(r.status==409){alert(t);throw t}if(!r.ok)throw t;return t}
const post=(u,o)=>req(u,new URLSearchParams(o));
const cmd=(c,n)=>post('/api/cmd',n==null?{c}:{c,n});

// ---------- songs
function loadSongs(){req('/api/songs').then(t=>{const j=JSON.parse(t);songs=j.songs;lg=j.lg;drawSongs()})}
function drawSongs(){const S=$('#songs');S.innerHTML='';
 songs.forEach(([n,name])=>{const d=document.createElement('div');d.className='song';d.dataset.n=n;
  d.innerHTML='<span class="n">'+num2(n)+'</span><span></span><span class="tag"></span>';d.children[1].textContent=name;
  d.onclick=()=>{sel=n;drawSongState()};d.ondblclick=()=>{sel=n;cmd('load',n)};S.appendChild(d)});
 drawSongState()}
function drawSongState(){if(!st)return;document.querySelectorAll('.song').forEach(d=>{const n=+d.dataset.n;
 d.classList.toggle('cur',n==st.sn);d.classList.toggle('q',n==st.q);d.classList.toggle('sel',n==sel);
 d.querySelector('.tag').textContent=n==st.sn?(st.dirty?'playing, not saved yet':'playing'):n==st.q?'queued':''});
 $('#sinfo').textContent=songs.length+' songs'}
const selName=()=>{const s=songs.find(x=>x[0]==sel);return s?s[1]:''};
$('#sload').onclick=()=>{if(sel>=0)cmd('load',sel)};
$('#sren').onclick=()=>{if(sel<0)return;const s=prompt('Name (up to 16 characters):',selName());if(s&&s.trim())post('/api/name',{n:sel,s:s.trim().slice(0,16)}).then(loadSongs)};
$('#scopy').onclick=()=>{if(sel>=0)cmd('copy',sel).then(n=>{sel=+n;loadSongs()})};
$('#sdel').onclick=()=>{if(sel>=0&&confirm('Delete song '+num2(sel)+' '+selName()+'? This can\'t be undone (unless it is in a backup).'))cmd('del',sel).then(()=>{sel=-1;loadSongs()})};
$('#snew').onclick=()=>cmd('new').then(n=>{sel=+n;loadSongs()});

// ---------- parts
const P=$('#parts');for(let i=0;i<8;i++){const b=document.createElement('button');b.className='pb';b.dataset.p=i;
 b.innerHTML='P'+(i+1)+'<small></small>';b.onclick=()=>{ep=i;eb=0;if(st&&st.bars[i])cmd('part',i);loadPart()};P.appendChild(b)}
function drawParts(){if(!st)return;$('#pname').textContent=num2(st.sn)+' '+st.nm;
 document.querySelectorAll('.pb').forEach(b=>{const p=+b.dataset.p,n=st.bars[p];b.querySelector('small').textContent=n?n+' bar'+(n>1?'s':''):'empty';
  b.classList.toggle('cur',p==st.cp);b.classList.toggle('pend',p==st.pp);b.classList.toggle('edit',p==ep);b.classList.toggle('empty',!n)})}

// ---------- part editor: part.steps[bar][voice][step] = {n, k (0 rest, 1 note, 2 tie), a, s}
function parsePart(t){const [sn,bars,d]=t.trim().split(' ');const steps=[];let o=0;
 for(let b=0;b<NB;b++){steps.push([]);for(let v=0;v<2;v++){const row=[];for(let i=0;i<NS;i++,o+=4){const f=parseInt(d.substr(o+2,2),16);
  row.push({n:parseInt(d.substr(o,2),16),k:f&3,a:(f>>2)&1,s:(f>>3)&1})}steps[b].push(row)}}
 return {sn:+sn,bars:+bars,steps}}
function partData(){const hx=v=>v.toString(16).padStart(2,'0');let d='';
 part.steps.forEach(bar=>bar.forEach(row=>row.forEach(s=>{d+=hx(s.n)+hx(s.k|(s.a<<2)|(s.s<<3))})));return d}
function loadPart(){const p=ep;req('/api/part?p='+p).then(t=>{if(p!=ep)return;part=parsePart(t);dirtyP=0;
 if(eb>=Math.max(1,part.bars))eb=0;fitOctave();drawEditor();drawParts()})}
function fitOctave(){const ns=part.steps[eb][ev].filter(s=>s.k==1).map(s=>s.n);if(ns.length){const lo=Math.min(...ns);base=Math.max(12,Math.min(84,lo-lo%12))}}
function savePart(){dirtyP=1;clearTimeout(savePart.t);savePart.t=setTimeout(()=>{const o={p:ep,b:part.bars,sn:part.sn,d:partData()};
 post('/api/part',o).then(g=>{myGen=+g;dirtyP=0}).catch(()=>{dirtyP=0;loadPart()})},150)}
const L=$('#len');L.add(new Option('empty',0));for(let i=1;i<=NB;i++)L.add(new Option(i+' bar'+(i>1?'s':''),i));
L.onchange=()=>{const old=part.bars,nb=+L.value;
 for(let b=old;b<nb;b++)if(old>0&&part.steps[b].every(r=>r.every(s=>s.k==0)))part.steps[b]=JSON.parse(JSON.stringify(part.steps[b%old]));
 part.bars=nb;if(eb>=Math.max(1,nb))eb=0;drawEditor();savePart()};
function drawBars(){const B=$('#bars');B.innerHTML='';for(let b=0;b<Math.max(1,part.bars);b++){const x=document.createElement('button');
 x.textContent=b+1;x.className=(b==eb?'on':'');x.onclick=()=>{eb=b;fitOctave();drawEditor()};B.appendChild(x)}drawBarPlay()}
function drawBarPlay(){document.querySelectorAll('#bars button').forEach((x,b)=>x.classList.toggle('play',!!(st&&st.pl&&st.cp==ep&&st.br==b)))}
// the note a TIE at (bar, i) holds: back through the loop to the last note (a rest ends it)
function heldNote(b,i){const nb=Math.max(1,part.bars);for(let k=0;k<nb*NS;k++){if(--i<0){i=NS-1;b=(b-1+nb)%nb}
 const s=part.steps[b][ev][i];if(s.k==1)return s.n;if(s.k==0)return null}return null}
const R=$('#roll');
function cell(cls,txt,fn){const d=document.createElement('div');d.className=cls;if(txt!=null)d.textContent=txt;if(fn)d.onclick=fn;R.appendChild(d);return d}
function drawEditor(){if(!part)return;drawBars();L.value=part.bars;drawRoll()}
function drawRoll(){if(!part)return;R.innerHTML='';const row=part.steps[eb][ev];
 $('#ename').textContent='part '+(ep+1)+' · voice '+'AB'[ev]+' · bar '+(eb+1)+(part.bars?'':' (empty part)');
 const ph=st&&st.pl&&st.cp==ep&&st.br==eb?st.st:-1;
 for(let n=base+24;n>=base;n--){const bk=[1,3,6,8,10].includes(n%12);
  cell('k'+(bk?' bk':'')+(n%12==0?' c':''),n%12==0||n==base+24?nn(n):'');
  for(let i=0;i<NS;i++){const s=row[i];let c=(bk?'bk':'')+(n%12==0?' c':'')+(i%4==0?' beat':'');
   if(s.k==1&&s.n==n)c+=' n'+(s.a?' ac':'');
   if(s.k==2&&heldNote(eb,i)==n)c+=' tie';
   if(i==ph)c+=' ph';
   cell(c,null,()=>{if(s.k==1&&s.n==n)s.k=0;else{s.k=1;s.n=n;post('/api/cmd',{c:'prev',n,a:s.a,v:ev}).catch(()=>{})}drawRoll();savePart()})}}
 [['TIE','t'],['ACC','a'],['SLIDE','s']].forEach(([lab,key])=>{cell('row k',lab);
  for(let i=0;i<NS;i++){const s=row[i],on=key=='t'?s.k==2:(s.k==1&&s[key]);
   cell('row'+(i%4==0?' beat':'')+(on?' y'+key:'')+(i==ph?' ph':''),key=='t'?(i+1):'',()=>{
    if(key=='t')s.k=s.k==2?0:2;else if(s.k==1)s[key]^=1;drawRoll();savePart()})}})}
$('#oup').onclick=()=>{base=Math.min(96,base+12);drawRoll()};$('#odn').onclick=()=>{base=Math.max(0,base-12);drawRoll()};
const rot=d=>{const r=part.steps[eb][ev];part.steps[eb][ev]=d>0?[r[15],...r.slice(0,15)]:[...r.slice(1),r[0]];drawRoll();savePart()};
$('#rl').onclick=()=>rot(-1);$('#rr').onclick=()=>rot(1);
$('#cpb').onclick=()=>{clipBar=JSON.stringify(part.steps[eb][ev])};
$('#psb').onclick=()=>{if(clipBar){part.steps[eb][ev]=JSON.parse(clipBar);drawRoll();savePart()}};
$('#clb').onclick=()=>{if(!confirm('Clear bar '+(eb+1)+' of voice '+'AB'[ev]+'?'))return;part.steps[eb][ev].forEach(s=>{s.k=0;s.a=0;s.s=0});drawRoll();savePart()};
$('#cpp').onclick=()=>{clipPart=JSON.stringify({bars:part.bars,steps:part.steps});$('#psp').textContent='Paste part ('+(st?st.nm:'')+' P'+(ep+1)+')'};
$('#psp').onclick=()=>{if(!clipPart)return;if(!confirm('Replace part '+(ep+1)+' (both voices, every bar) with the copied part?'))return;
 const c=JSON.parse(clipPart);part.bars=c.bars;part.steps=c.steps;eb=0;fitOctave();drawEditor();savePart()};

// ---------- sound
const VP=[['Cut off',0],['Resonance',1],['Env mod',2],['Decay',3],['Accent',4],['Tuning',6],['Sub osc',9],['Drive',7],['Delay send',8],['Wave',5]];
const GP=[['Tempo',10],['Volume',11],['A/B mix',12],['Delay time',13],['Feedback',14],['Reverb',15]];
const DT=['1/16','1/8T','1/8','1/8.','1/4','1/4.'];
function fmt(p,x){if(p==10)return Math.round(60+x*140)+' BPM';if(p==13)return DT[Math.min(5,Math.floor(x*6))];
 if(p==5)return x<.5?'saw':'square';if(p==6){const c=Math.round((x-.5)*200);return(c>0?'+':'')+c+' cents'}
 if(p==12)return x<.01?'A':x>.99?'B':Math.abs(x-.5)<.005?'A+B':Math.round(x*127);return Math.round(x*127)}
const sliders={};let busy=null;
function mk(el,[name,p]){const l=document.createElement('label');l.innerHTML=name+' <b></b>';const r=document.createElement('input');
 r.type='range';r.min=0;r.max=1;r.step=p==5?1:p==13?1/6:0.005;l.appendChild(r);el.appendChild(l);sliders[p]={r,b:l.querySelector('b')};
 r.oninput=()=>{let x=+r.value;if(p==13)x=Math.min(5,Math.floor(x*6))/6+1/12;if(p==10)x=(Math.round(60+x*140)-60)/140;
  sliders[p].b.textContent=fmt(p,x);busy=p;sendP(p,x)};r.onchange=()=>{busy=null}}
let pq={},pt=null;
function sendP(p,x){pq[p]=x;if(pt)return;pt=setTimeout(()=>{const e=Object.entries(pq);pq={};pt=null;
 e.forEach(([p,x])=>post('/api/prm',{v:ev,p,x:x.toFixed(4)}).catch(()=>{}))},40)}
VP.forEach(d=>mk($('#vsl'),d));GP.forEach(d=>mk($('#gsl'),d));
function drawSliders(){if(!st)return;$('#sname').textContent='voice '+'AB'[ev];
 for(const p in sliders){if(+p==busy)continue;const x=p<10?st.vp[ev][p]:st.gp[p-10];sliders[p].r.value=x;sliders[p].b.textContent=fmt(+p,x)}}

// ---------- backup
$('#rest').onclick=()=>$('#rfile').click();
$('#rfile').onchange=()=>{const f=$('#rfile').files[0];$('#rfile').value='';if(!f)return;
 if(!confirm('Replace ALL songs on the pH-303 with the ones in "'+f.name+'"?'))return;
 const fd=new FormData();fd.append('f',f,f.name);$('#binfo').textContent='Restoring...';
 req('/api/restore',fd).then(n=>{$('#binfo').textContent='Restored '+n+' songs.';loadSongs();loadPart()}).catch(e=>{$('#binfo').textContent='Restore failed: '+e})};
$('#save').onclick=()=>cmd('save').then(()=>$('#binfo').textContent='Saved.');
$('#fact').onclick=()=>{if(confirm('Write the factory songs 1-8 again? Songs 1-8 as they are now are lost.'))cmd('factory').then(()=>{loadSongs();loadPart()})};

// ---------- header + polling
$('#play').onclick=()=>cmd('play');
document.querySelectorAll('[data-v]').forEach(b=>b.onclick=()=>{ev=+b.dataset.v;cmd('voice',ev);if(part){fitOctave();drawRoll()}drawSliders();drawVoice()});
const drawVoice=()=>document.querySelectorAll('[data-v]').forEach(b=>b.classList.toggle('on',+b.dataset.v==ev));
let first=1,lastPh='';
function poll(){req('/api/state').then(t=>{const old=st;st=JSON.parse(t);$('#dot').className='ok';
 if(first){first=0;ev=st.ev;ep=st.cp;loadPart();loadSongs();sel=st.sn}
 if(st.ev!=ev){ev=st.ev;if(part){fitOctave();drawRoll()}}
 if(part&&st.sn!=part.sn&&!dirtyP){ep=st.cp;eb=0;loadPart()}
 if(st.gen!=gen){if(gen>=0&&st.gen!=myGen&&!dirtyP)loadPart();gen=st.gen}
 if(st.lg!=lg||(old&&old.nm!=st.nm))loadSongs();
 if($('#follow').checked&&st.pl&&part){if(ep!=st.cp){ep=st.cp;loadPart()}else if(eb!=st.br&&st.br>=0){eb=st.br;drawEditor()}}
 $('#play').classList.toggle('on',!!st.pl);$('#play').textContent=st.pl?'STOP':'RUN';drawVoice();
 $('#status').textContent=num2(st.sn)+' '+st.nm+' · P'+(st.cp+1)+(st.pp>=0?' > P'+(st.pp+1):'')+(st.q>=0?' · next song '+num2(st.q):'')+
  ' · '+Math.round(st.bpm)+' BPM'+(st.ext?' (MIDI clock)':'')+(st.fs?'':' · NO FILE SYSTEM: nothing is saved');
 drawParts();drawSongState();drawSliders();
 const ph=st.pl+','+st.cp+','+st.br+','+st.st;if(ph!=lastPh){lastPh=ph;drawBarPlay();if(part)drawRoll()}
}).catch(()=>{$('#dot').className=''}).finally(()=>setTimeout(poll,st&&st.pl?120:400))}
poll();

// ---------- Wi-Fi
const esc=t=>t.replace(/[&<>"]/g,c=>'&#'+c.charCodeAt(0)+';');
function wifiStat(){req('/api/wifi').then(t=>{const w=JSON.parse(t);$('#wstat').innerHTML=
 w.mode=='sta'?'Joined <b>'+esc(w.ssid)+'</b>: open <b>http://'+w.host+'/</b> or http://'+w.ip+'/':
 w.mode=='joining'?'Joining <b>'+esc(w.ssid)+'</b>...':
 'Own network <b>'+esc(w.ap)+'</b> at http://'+w.ip+'/'+(w.ssid?' (could not join <b>'+esc(w.ssid)+'</b>)':'');
 if(!$('#wssid').value&&w.ssid)$('#wssid').value=w.ssid}).catch(()=>{})}
wifiStat();setInterval(wifiStat,5000);
function scan(fresh){req('/api/scan'+(fresh?'?new=1':'')).then(t=>{if(t=='busy'){$('#wscan').textContent='Scanning...';setTimeout(()=>scan(0),1000);return}
 $('#wscan').textContent='Scan';const l=JSON.parse(t).sort((a,b)=>b[1]-a[1]),W=$('#wlist');W.innerHTML='<option value="">'+l.length+' networks</option>';
 l.forEach(([n,r,lk])=>W.add(new Option(n+'  ('+r+' dBm'+(lk?'':', open')+')',n)))})}
$('#wscan').onclick=()=>scan(1);
$('#wlist').onchange=()=>{if($('#wlist').value){$('#wssid').value=$('#wlist').value;$('#wpass').focus()}};
$('#wjoin').onclick=()=>{const s=$('#wssid').value.trim(),p=$('#wpass').value;
 if(!s)return alert('Enter a network name');if(p&&p.length<8)return alert('Wi-Fi passwords are at least 8 characters');
 if(!confirm('Join "'+s+'"? This page will disconnect. If it works, reconnect your device to "'+s+'" and open http://ph303.local/ - otherwise rejoin pH-303.'))return;
 post('/api/wifi',{s,p}).then(()=>{$('#wstat').textContent='Joining '+s+'...'})};
$('#wforget').onclick=()=>{if(!confirm('Forget the saved network and use the pH-303\'s own network?'))return;post('/api/wifi',{s:''})};
</script></body></html>
)HTML";
#endif
