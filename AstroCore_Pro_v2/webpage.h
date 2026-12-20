// AstroCore Pro v2 - settings page served by the board (no internet needed)
#pragma once
#include <pgmspace.h>

static const char PAGE_HTML[] PROGMEM = R"HTML(<!doctype html>
<html lang="en"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>AstroCore Pro v2</title>
<style>
/* Astromech service panel: navy bay, seamed panels, R2 blue, logic-display LEDs */
:root{color-scheme:dark;
 --bay:#0B1424;--panel:#14223F;--panel-lo:#101B33;--seam:#253A5E;--seam-hi:#34507F;--well:#091222;
 --ink:#DCE6F5;--muted:#8A9AB5;--accent:#4C8DFF;--accent-fg:#06122A;--glow:rgba(76,141,255,.45);
 --ok:#3DDC97;--warn:#FFB547;--bad:#FF5A64;--chip:#172744;
 --mono:ui-monospace,"SF Mono",SFMono-Regular,Menlo,Consolas,"Roboto Mono","Liberation Mono",monospace;
 --bg:var(--well);--card:var(--panel);--fg:var(--ink);--line:var(--seam)}
*{box-sizing:border-box}
body{margin:0;color:var(--ink);font:15px/1.5 system-ui,-apple-system,"Segoe UI",Roboto,sans-serif;
 background:var(--bay) radial-gradient(rgba(140,170,220,.07) 1px,transparent 1.2px) 0 0/22px 22px}
header{max-width:880px;margin:auto;padding:18px 16px 12px;display:flex;align-items:center;gap:14px}
.title{display:flex;flex-wrap:wrap;align-items:baseline;gap:2px 12px;min-width:0}
h1{font:700 19px/1.2 var(--mono);letter-spacing:.01em;margin:0}
.ver{font:12px var(--mono);color:var(--muted)}
@media (max-width:420px){h1{font-size:17px}.title{flex-direction:column;gap:2px}}
.logic{margin-left:auto;display:grid;grid-template-columns:repeat(10,7px);gap:3px;padding:5px 6px;background:var(--well);border:1px solid var(--seam);border-radius:4px;box-shadow:inset 0 1px 3px rgba(0,0,0,.6)}
.logic i{width:7px;height:7px;border-radius:1.5px;background:#18264A;transition:background .2s,box-shadow .2s}
.logic i.b{background:#4C8DFF;box-shadow:0 0 6px rgba(76,141,255,.8)}
.logic i.w{background:#E6EEFF;box-shadow:0 0 6px rgba(230,238,255,.7)}
.logic i.r{background:#FF4D5A;box-shadow:0 0 6px rgba(255,77,90,.8)}
.logic i.d{background:#24427A}
main{max-width:880px;margin:auto;padding:0 16px 40px;display:grid;gap:16px}
.card{position:relative;background:linear-gradient(180deg,var(--panel),var(--panel-lo));border:1px solid var(--seam);border-radius:6px;padding:16px 18px;box-shadow:inset 0 1px 0 rgba(255,255,255,.05),0 2px 0 rgba(0,0,0,.35)}
.card::after{content:"";position:absolute;inset:4px;border:1px solid rgba(160,190,240,.05);border-radius:3px;pointer-events:none}
h2{font:700 13px/1.3 var(--mono);letter-spacing:.04em;color:var(--ink);margin:0 0 14px;display:flex;align-items:center;gap:10px}
h2::after{content:"";flex:1;height:1px;background:var(--seam)}
.row>h2{flex:1}
.stats{display:grid;grid-template-columns:repeat(auto-fit,minmax(130px,1fr));gap:12px}
.stat{padding:8px 10px;background:var(--well);border:1px solid var(--seam);border-radius:4px}
.stat .k{font-size:12px;color:var(--muted)}.stat .v{font:600 21px/1.25 var(--mono);font-variant-numeric:tabular-nums}
.chip{display:inline-flex;align-items:center;gap:6px;padding:3px 9px;border-radius:3px;background:var(--chip);border:1px solid var(--seam);font:600 11.5px var(--mono)}
.chip.ok,.chip.warn,.chip.bad{color:var(--ok)}.chip.warn{color:var(--warn)}.chip.bad{color:var(--bad)}
.chip.ok::before,.chip.warn::before,.chip.bad::before{content:"";width:6px;height:6px;border-radius:50%;background:currentColor;box-shadow:0 0 6px currentColor}
.rc{display:grid;grid-template-columns:38px 1fr 76px;align-items:center;gap:10px;font:12.5px var(--mono);font-variant-numeric:tabular-nums}
.rc span:last-child{text-align:right;color:var(--muted)}
.bar{height:10px;border-radius:2px;position:relative;overflow:hidden;border:1px solid var(--seam);
 background:var(--well) repeating-linear-gradient(90deg,transparent 0 9px,rgba(140,170,220,.13) 9px 10px)}
.bar i{position:absolute;top:0;bottom:0;width:4px;margin-left:-2px;background:var(--accent);border-radius:1px;left:50%;box-shadow:0 0 8px var(--glow)}
.row{display:flex;flex-wrap:wrap;gap:8px;align-items:center}
button,.btn{font:600 13px/1.3 var(--mono);letter-spacing:.01em;color:var(--ink);background:linear-gradient(180deg,#1C2E52,#152543);border:1px solid var(--seam-hi);border-radius:5px;padding:9px 14px;cursor:pointer;text-decoration:none;display:inline-block;
 box-shadow:inset 0 1px 0 rgba(255,255,255,.07),0 1px 0 rgba(0,0,0,.5)}
button:hover,.btn:hover{border-color:#4D6EA5}
button:active{transform:translateY(1px);box-shadow:inset 0 1px 2px rgba(0,0,0,.5)}
button.pri,button.on{background:linear-gradient(180deg,#5C9AFF,#3B76E4);color:var(--accent-fg);border-color:#86B4FF;box-shadow:0 0 0 1px rgba(76,141,255,.3),0 0 14px var(--glow)}
button:disabled{opacity:.4;cursor:default}
input,select{font:14px var(--mono);color:var(--ink);background:var(--well);border:1px solid var(--seam);border-radius:4px;padding:8px 10px;width:100%;box-shadow:inset 0 1px 3px rgba(0,0,0,.5)}
input::placeholder{color:#5D6E8C}
input[type=range]{padding:0;box-shadow:none;border:0;background:none;accent-color:var(--accent)}
input[type=checkbox]{width:20px;height:20px;accent-color:var(--accent);box-shadow:none}
input[type=file]{font:13px var(--mono);color:var(--muted)}
input[type=file]::file-selector-button{font:600 12.5px var(--mono);color:var(--ink);background:linear-gradient(180deg,#1C2E52,#152543);border:1px solid var(--seam-hi);border-radius:4px;padding:6px 10px;margin-right:10px;cursor:pointer}
#degOut{font-family:var(--mono)}
details{border-top:1px solid var(--seam)}details:first-of-type{border-top:0}
summary{cursor:pointer;padding:11px 0;font:600 14px var(--mono)}
summary::marker{color:var(--accent)}
.field{display:grid;grid-template-columns:1fr 160px;gap:4px 12px;align-items:center;padding:7px 0}
.field label{font-size:14px}.field .help{grid-column:1/-1;font-size:12.5px;color:var(--muted);margin-top:-2px}
.field.dirty label::after{content:" ●";color:var(--warn);font-size:10px;vertical-align:2px}
@media (max-width:480px){.field{grid-template-columns:1fr}}
.note{font-size:13px;color:var(--muted)}
#toast{position:fixed;left:50%;bottom:18px;transform:translateX(-50%);background:var(--well);color:var(--ink);border:1px solid var(--accent);box-shadow:0 0 18px var(--glow);padding:9px 16px;border-radius:5px;font:13px var(--mono);opacity:0;transition:opacity .2s;pointer-events:none;z-index:20}
#toast.show{opacity:1}
progress{width:100%;height:10px;accent-color:var(--accent)}
:focus-visible{outline:2px solid #8FB8FF;outline-offset:2px}
@media (prefers-reduced-motion:reduce){*{transition:none!important}}
[hidden]{display:none!important}
.dpad{display:flex;gap:8px}
.hold{flex:1.25;min-height:58px;font-size:20px;touch-action:none;user-select:none;-webkit-user-select:none;-webkit-touch-callout:none}
.hold.active{background:var(--accent);color:var(--accent-fg);border-color:var(--accent)}
.dpad>button:not(.hold){flex:1;min-height:58px;padding-left:6px;padding-right:6px}
.dpad .rnd{margin-left:10px}
#motionInfo{margin:8px 0 0}
.vol{display:flex;align-items:center;gap:8px;margin-top:12px}
.vol .vb{min-width:52px;font-size:20px;line-height:1;padding:10px 0;display:inline-flex;align-items:center;justify-content:center}
.vol .vb svg{display:block}
.vol .vmeter{flex:1;min-width:90px}
.vol .vmeter .k{font-size:12px;color:var(--muted)}
.vol .vmeter b{font:600 15px var(--mono);font-variant-numeric:tabular-nums}
.vbar{display:flex;gap:3px;margin-top:5px;padding:3px;background:var(--well);border:1px solid var(--seam);border-radius:3px}
.vbar i{flex:1;height:9px;border-radius:1px;background:#18264A}.vbar i.on{background:var(--accent);box-shadow:0 0 6px var(--glow)}
.vol.muted .vbar i.on{background:#3A4C6E;box-shadow:none}
.filef{display:flex;gap:6px}.filef .fpick{flex:1;min-width:0}
/* sound files (SD card manager) */
.uplbox{max-height:240px;overflow:auto}
.sdbar{display:flex;flex-wrap:wrap;gap:8px;align-items:center;margin:10px 0}
.sdbar select{width:auto;min-width:130px;flex:1}
.sdbar label{font-size:13px;color:var(--muted)}
.chk{display:flex;align-items:center;gap:8px;font-size:13px;color:var(--muted)}.chk input{width:18px;height:18px}
#sdList details{border-top:1px solid var(--seam)}#sdList details:first-child{border-top:0}
#sdList summary{display:flex;align-items:center;gap:10px}#sdList summary::-webkit-details-marker{display:none}
#sdList summary::before{content:"▸";color:var(--accent);width:10px}#sdList details[open]>summary::before{content:"▾"}#sdList summary .n{margin-left:auto;font-size:12px;color:var(--muted);font-weight:400}
.sdrow{display:grid;grid-template-columns:1fr auto;gap:4px 10px;align-items:center;padding:7px 0;border-top:1px dashed rgba(140,170,220,.12)}
.sdrow .nm{overflow-wrap:anywhere;font:500 13.5px var(--mono)}
.sdrow .meta{display:flex;flex-wrap:wrap;gap:6px;align-items:center;font-size:12px;color:var(--muted)}
.tag{font:600 10.5px var(--mono);padding:1px 6px;border-radius:3px;border:1px solid var(--seam-hi);color:#A9C6FF}
.sdrow .acts{display:flex;gap:4px;grid-row:1/3;grid-column:2}.sdrow .acts button{padding:7px 10px}
.sdrow input{font-size:13.5px;padding:6px 8px}
button.danger{border-color:#7A3340;background:linear-gradient(180deg,#4A1E28,#3A1720);color:#FFD5DA}
.upl{display:grid;grid-template-columns:1fr 90px;gap:4px 10px;align-items:center;font:12.5px var(--mono);margin-top:6px}
.upl .st{text-align:right;color:var(--muted)}.upl .st.bad{color:var(--bad)}.upl .st.ok{color:var(--ok)}
.upl progress{grid-column:1/-1;height:6px}
.favs{display:grid;grid-template-columns:repeat(auto-fill,minmax(140px,1fr));gap:8px}
.fav{min-height:54px;text-align:left;overflow-wrap:anywhere;display:flex;flex-direction:column;justify-content:center;gap:2px}
.fav small,.pname small{font-weight:400;font-size:11px;color:var(--muted)}
.fav.missing{border-style:dashed;color:var(--muted);background:transparent;box-shadow:none}
.fav.playing{border-color:#86B4FF;box-shadow:0 0 0 1px var(--accent),0 0 14px var(--glow)}
.fav.playing::before{content:"▶ playing";font-size:10.5px;color:var(--accent);font-weight:600}
.fedit{display:grid;grid-template-columns:1fr 1.3fr auto;gap:6px;align-items:center;padding:8px 0;border-top:1px solid var(--line)}
.fedit .tools{display:flex;gap:4px}.fedit .tools button{padding:7px 10px}
.fpick{text-align:left;overflow-wrap:anywhere;font-weight:500}.fpick.empty{color:var(--muted)}.fpick small{font-weight:400;color:var(--muted)}.fpick .miss{color:var(--bad)}
@media (max-width:560px){.fedit{grid-template-columns:1fr}}
.picker{position:fixed;left:0;right:0;bottom:0;max-height:72vh;display:flex;flex-direction:column;background:var(--card);border-top:1px solid var(--accent);border-radius:8px 8px 0 0;box-shadow:0 -10px 40px rgba(0,0,0,.6),0 -1px 14px var(--glow);padding:12px 16px;z-index:10}
.picker .row{flex-wrap:nowrap}
#plist{overflow:auto;margin-top:8px;max-width:880px;width:100%;align-self:center}
.pitem{display:flex;gap:6px;padding:3px 0}.pitem .pname{flex:1;text-align:left;overflow-wrap:anywhere;font-weight:500;display:flex;flex-direction:column}
/* home Wi-Fi */
.hst{font-size:15px;display:flex;flex-wrap:wrap;align-items:center;gap:6px 8px}.hst b{color:var(--ink)}
.hst.ok{color:var(--ok)}.hst.warn{color:var(--warn)}
.hst.ok::before,.hst.warn::before{content:"";width:7px;height:7px;border-radius:50%;background:currentColor;box-shadow:0 0 6px currentColor}
.hst+.note{margin-top:4px}.note a{color:#A9C6FF}
.sig{display:inline-flex;align-items:flex-end;gap:2px;height:15px}.sig i{width:4px;background:#2A3D63;border-radius:1px}.sig i.on{background:var(--accent);box-shadow:0 0 4px var(--glow)}
.nets{display:grid;gap:6px;margin-top:10px}
.net{display:flex;align-items:center;gap:10px;text-align:left;width:100%;font-weight:500}
.net .nn{flex:1;min-width:0;overflow-wrap:anywhere}.net .nn small{display:block;font-weight:400;font-size:11.5px;color:var(--muted)}
.net .lk{color:var(--muted);flex:none}
.hres{margin-top:10px;padding:10px 12px;border:1px solid var(--seam);border-left-width:3px;border-radius:4px;background:var(--well);font-size:14px}
.hres.ok{border-left-color:var(--ok)}.hres.bad{border-left-color:var(--bad)}.hres .row{margin-top:8px}
.joinbox{margin-top:10px;padding:12px;border:1px solid var(--seam-hi);border-radius:5px;background:var(--well);display:grid;gap:8px}
.pw{display:flex;gap:6px}.pw input{flex:1;min-width:0}.pw button{flex:none}
.spin{display:inline-block;width:13px;height:13px;border:2px solid var(--seam-hi);border-top-color:var(--accent);border-radius:50%;animation:sp 1s linear infinite}
@keyframes sp{to{transform:rotate(360deg)}}
/* check for updates */
.upd{padding:12px;border:1px solid var(--seam);border-radius:5px;background:var(--well);margin-bottom:12px}
.upd .hst+.note{margin-top:4px}
.updnotes{white-space:pre-line;overflow-wrap:anywhere;max-height:220px;overflow:auto;margin:8px 0;padding:8px 10px;border-left:2px solid var(--seam-hi);font-size:13px;color:var(--muted)}
.upd progress{width:100%;margin-top:8px}
@media (prefers-reduced-motion:reduce){.spin{animation:none;border-top-color:var(--seam-hi);background:var(--accent)}}
</style></head><body>
<header><div class="title"><h1>AstroCore Pro v2</h1><span class="ver" id="ver"></span></div><div class="logic" id="logic" title="Logic display: twinkles in personality mode" aria-hidden="true"></div></header>
<main>
<section class="card"><h2>Status</h2>
 <div class="stats">
  <div class="stat"><div class="k">Battery</div><div class="v" id="vin">–</div></div>
  <div class="stat"><div class="k">Mode</div><div class="v" id="mode">–</div></div>
  <div class="stat"><div class="k">Dome</div><div class="v" id="dome">–</div></div>
  <div class="stat"><div class="k">Volume</div><div class="v" id="vol">–</div></div>
 </div>
 <div class="row" style="margin-top:10px" id="chips"></div>
 <div style="margin-top:12px;display:grid;gap:6px">
  <div class="rc"><span>CH3</span><div class="bar"><i id="b3"></i></div><span id="c3">–</span></div>
  <div class="rc"><span>CH4</span><div class="bar"><i id="b4"></i></div><span id="c4">–</span></div>
  <div class="rc"><span>CH5</span><div class="bar"><i id="b5"></i></div><span id="c5">–</span></div>
 </div>
</section>

<section class="card"><h2>Remote</h2>
 <div class="dpad">
  <button class="hold" data-d="-1" aria-label="Turn dome left, hold to keep turning">◀</button>
  <button onclick="cmd('center')" class="pos">Center</button>
  <button class="hold" data-d="1" aria-label="Turn dome right, hold to keep turning">▶</button>
  <button onclick="cmd('randmove')" class="rnd" title="Move the dome to a random spot at a random speed">Random move</button>
 </div>
 <p class="note" style="margin:6px 0 12px">Hold ◀ or ▶ to turn the dome, like holding CH5. Random move sends it to a random spot at a random speed.</p>
 <div class="row">
  <button id="pers" onclick="cmd('personality',S.personality?0:1)">Personality mode</button>
  <button id="motionBtn" onclick="cmd('motion',2)" hidden>Motion sensor mode</button>
  <button onclick="cmd('random')">Random sound</button>
  <button onclick="cmd('stop')">Stop sound</button>
 </div>
 <p class="note" id="motionInfo" hidden></p>
 <div class="vol" id="volBox">
  <button class="vb" onclick="cmd('vol',-1)" aria-label="Volume down" title="Volume down"><svg viewBox="0 0 24 24" width="22" height="22" aria-hidden="true" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round"><path d="M3.5 9.5h3.5l5-4.5v14l-5-4.5H3.5z" fill="currentColor"/><path d="M15.5 9.5a3.5 3.5 0 0 1 0 5"/></svg></button>
  <div class="vmeter"><div class="k">Volume</div><b id="volTxt">–</b><div class="vbar" id="vbar" aria-hidden="true"></div></div>
  <button class="vb" onclick="cmd('vol',1)" aria-label="Volume up" title="Volume up"><svg viewBox="0 0 24 24" width="22" height="22" aria-hidden="true" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round"><path d="M3.5 9.5h3.5l5-4.5v14l-5-4.5H3.5z" fill="currentColor"/><path d="M15.5 9.5a3.5 3.5 0 0 1 0 5"/><path d="M18.5 6.5a7.5 7.5 0 0 1 0 11"/></svg></button>
  <button id="muteBtn" class="vb" onclick="cmd('mute',2)" aria-label="Mute" aria-pressed="false" title="Mute"><svg viewBox="0 0 24 24" width="22" height="22" aria-hidden="true" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round"><path d="M3.5 9.5h3.5l5-4.5v14l-5-4.5H3.5z" fill="currentColor"/><path d="M16 9.5l5.5 5M21.5 9.5l-5.5 5"/></svg></button>
 </div>
</section>

<section class="card" id="favCard">
 <div class="row" style="justify-content:space-between"><h2 style="margin:0">Favorite sounds</h2><button id="favEditBtn" onclick="favEdit()">Edit</button></div>
 <div id="favView" style="margin-top:10px"></div>
 <div id="favEditor" hidden style="margin-top:6px">
  <p class="note" style="margin:0 0 4px">Name each favorite and choose its sound file. ▶ previews it. The list is saved on the SD card as favorites.txt.</p>
  <div id="favRows"></div>
  <div class="row" style="margin-top:10px"><button onclick="favAdd()">+ Add favorite</button><span style="flex:1"></span><button onclick="favCancel()">Cancel</button><button class="pri" onclick="favSave()">Save favorites</button></div>
 </div>
</section>
<section class="card" id="sdCard">
 <div class="row"><h2 style="margin:0">Sound files</h2><button onclick="sdLoad()">Refresh</button></div>
 <p class="note" id="sdSpace" style="margin:8px 0 0">Loading…</p>
 <div id="sdTools">
  <div class="sdbar">
   <label for="upDir">Upload to</label><select id="upDir"></select>
   <button class="pri" onclick="$('upFiles').click()">Upload MP3s</button>
   <button onclick="$('upFolder').click()" title="Upload a whole folder. Its sub-folders are kept; its contents go into the main folder">Upload a folder</button>
   <button onclick="sdNewFolder()">New folder</button>
   <input type="file" id="upFiles" accept=".mp3,audio/mpeg" multiple hidden onchange="sdUploadFiles(this.files)">
   <input type="file" id="upFolder" webkitdirectory multiple hidden onchange="sdUploadFolder(this.files)">
  </div>
  <label class="chk"><input type="checkbox" id="upOver"> Replace files that have the same name</label>
  <div id="sdNew" class="sdbar" hidden><input id="sdNewName" maxlength="40" placeholder="Folder name"><button class="pri" onclick="sdMkdir()">Create</button><button onclick="$('sdNew').hidden=true">Cancel</button></div>
  <div id="upProg" class="uplbox"></div>
  <p class="note" style="margin:10px 0">Files in the main folder named with a number, like <b>0131 hello.mp3</b>, join the random and personality sounds. <b>Upload a folder</b> keeps its sub-folders, so a whole sound library goes on in one go.</p>
  <input type="search" id="sdQ" placeholder="Search files" oninput="sdRender()" style="margin-bottom:6px">
  <div id="sdList"></div>
 </div>
</section>

<div class="picker" id="picker" hidden role="dialog" aria-label="Choose a sound file">
 <div class="row"><input id="pq" type="search" placeholder="Search sound files" oninput="renderPicker()"><button onclick="closePicker()">Close</button></div>
 <div id="plist"></div>
</div>

<section class="card pos"><h2>Dome calibration</h2>
 <p class="note" style="margin:0 0 8px">Drag to move the dome (this turns personality mode off). When it points where you want, save that spot as an endpoint or the center.</p>
 <div class="row"><input type="range" id="deg" min="0" max="270" value="135" oninput="degOut.textContent=this.value+'°';jog(this.value)" style="flex:1;min-width:200px"><b id="degOut" style="width:52px;text-align:right">135°</b></div>
 <div class="row" style="margin-top:10px">
  <button onclick="nudge(-5)">−5°</button><button onclick="nudge(-1)">−1°</button><button onclick="nudge(1)">+1°</button><button onclick="nudge(5)">+5°</button>
 </div>
 <div class="row" style="margin-top:10px">
  <button onclick="setHere('leftEndDeg')">Save as left endpoint</button>
  <button onclick="setHere('centerDeg')">Save as center</button>
  <button onclick="setHere('rightEndDeg')">Save as right endpoint</button>
 </div>
</section>

<section class="card cr" hidden><h2>Dome test (continuous rotation)</h2>
 <p class="note" style="margin:0 0 8px">Each spin runs for 2 seconds at the speed below (this turns personality mode off). Use <b>Hold stop pulse</b> to set the stop pulse: adjust it in Settings until the dome doesn't creep.</p>
 <div class="row"><span class="note">Speed</span><input type="range" id="spd" min="5" max="100" value="40" oninput="spdOut.textContent=this.value+'%'" style="flex:1;min-width:160px"><b id="spdOut" style="width:52px;text-align:right">40%</b></div>
 <div class="row" style="margin-top:10px">
  <button onclick="spin(-1)">◀ Spin left</button><button onclick="spin(0)">Stop</button><button onclick="spin(1)">Spin right ▶</button>
  <button onclick="post('/api/cmd',{c:'spin',n:0,ms:10000});toast('Holding stop pulse for 10 s')">Hold stop pulse (10 s)</button>
 </div>
</section>

<section class="card" id="homeCard"><h2>Home Wi-Fi</h2>
 <div id="homeNow">–</div>
 <div id="homeRes" class="hres" hidden></div>
 <div class="row" style="margin-top:12px"><button class="pri" id="scanBtn" onclick="wifiScan()">Find networks</button><button onclick="joinOpen('',true,true)">Hidden network…</button></div>
 <div id="netList" class="nets"></div>
 <div id="joinBox" class="joinbox" hidden>
  <div id="joinName"></div>
  <input id="joinSsid" maxlength="32" placeholder="Network name" aria-label="Network name" autocomplete="off" autocapitalize="none" spellcheck="false" onkeydown="if(event.key==='Enter')wifiJoin()">
  <div class="pw"><input id="joinPass" type="password" maxlength="64" placeholder="Password" aria-label="Password" autocomplete="off" autocapitalize="none" spellcheck="false" onkeydown="if(event.key==='Enter')wifiJoin()"><button id="pwEye" onclick="pwToggle()" aria-pressed="false">Show</button></div>
  <div class="row"><button class="pri" onclick="wifiJoin()">Connect</button><button onclick="joinClose()">Cancel</button></div>
 </div>
 <p class="note" style="margin:12px 0 0">Join your home network as well, so this page opens from any phone or computer on it. Only 2.4 GHz networks show up, because the board can't use 5 GHz. A new network is saved only once the board connects to it. While it joins, your phone may drop off the droid's network for a few seconds and then reconnect by itself.</p>
</section>

<section class="card"><h2>Settings</h2>
 <p class="note" style="margin:0 0 6px">Changes take effect and are saved as soon as you make them. Wi-Fi name and password changes apply after a restart.</p>
 <div id="settings">Loading…</div>
 <div class="row" style="margin-top:12px">
  <a class="btn" href="/settings.txt">Download settings file</a>
  <button onclick="defaults()">Restore defaults</button>
 </div>
</section>

<section class="card"><h2>Firmware</h2>
 <div class="upd" id="upd">
  <div id="updNow"><div class="hst"><span>This droid runs firmware <b id="updCur">–</b></span></div></div>
  <div class="row" style="margin-top:10px"><button class="pri" id="updBtn" onclick="updCheck()">Check for updates</button></div>
 </div>
 <p class="note" style="margin:0 0 8px">Or install a <b>.bin</b> yourself: a <b>firmware.bin</b> from the releases page, or one exported from the Arduino IDE (Sketch → Export Compiled Binary). The board restarts when the update finishes. You can also copy it to the SD card as <b>firmware.bin</b>.</p>
 <p class="note" style="margin:0 0 8px">On a phone, uploads and downloads may not work in the network sign-in pop-up. If nothing happens, open <b>http://192.168.4.1</b> in Safari or Chrome instead.</p>
 <div class="row"><input type="file" id="fw" accept=".bin" style="flex:1;min-width:200px"><button onclick="upload()">Update firmware</button></div>
 <progress id="prog" value="0" max="100" hidden></progress>
 <div class="row" style="margin-top:10px"><button onclick="if(confirmBox('Restart the board?'))cmd('reboot')">Restart board</button><a class="btn" href="/api/log" target="_blank">View log</a></div>
</section>
</main>
<div id="toast" role="status"></div>
<script>
let S={},schema=[],jogT=0;
const $=id=>document.getElementById(id);
function toast(t){const e=$('toast');e.textContent=t;e.classList.add('show');clearTimeout(e._t);e._t=setTimeout(()=>e.classList.remove('show'),1800)}
function confirmBox(t){return window.confirm?confirm(t):true}
async function post(url,data){const r=await fetch(url,{method:'POST',body:new URLSearchParams(data||{})});return r.json().catch(()=>({ok:r.ok}))}
async function cmd(c,n){const r=await post('/api/cmd',{c,n:n==null?0:n});if(!r.ok)toast('Command failed');poll()}
function spin(d){cmd('spin',d*+$('spd').value)}

// ---- dome hold buttons: resend while held; the board releases on its own if these stop ----
let holdD=0,holdT=0,holdBtn=null;
function sendHold(){if(holdD)post('/api/cmd',{c:'hold',n:holdD})}
function holdStart(b){holdEnd();holdD=+b.dataset.d;holdBtn=b;b.classList.add('active');sendHold();holdT=setInterval(sendHold,250)}
function holdEnd(){if(!holdD)return;holdD=0;clearInterval(holdT);if(holdBtn)holdBtn.classList.remove('active');holdBtn=null;post('/api/cmd',{c:'hold',n:0})}
document.querySelectorAll('.hold').forEach(b=>{
 if(window.PointerEvent){
  b.addEventListener('pointerdown',e=>{e.preventDefault();try{b.setPointerCapture(e.pointerId)}catch(_){}holdStart(b)});
  ['pointerup','pointercancel','lostpointercapture'].forEach(t=>b.addEventListener(t,holdEnd));
 }else{                                   // older iPhones (before iOS 13): touch and mouse events
  b.addEventListener('touchstart',e=>{e.preventDefault();holdStart(b)},{passive:false});
  ['touchend','touchcancel'].forEach(t=>b.addEventListener(t,holdEnd));
  b.addEventListener('mousedown',()=>holdStart(b));b.addEventListener('mouseup',holdEnd);b.addEventListener('mouseleave',holdEnd);
 }
 b.addEventListener('contextmenu',e=>e.preventDefault());
 b.addEventListener('keydown',e=>{if((e.key===' '||e.key==='Enter')&&!e.repeat){e.preventDefault();holdStart(b)}});
 b.addEventListener('keyup',e=>{if(e.key===' '||e.key==='Enter')holdEnd()});
 b.addEventListener('blur',holdEnd);
});
window.addEventListener('blur',holdEnd);
document.addEventListener('visibilitychange',()=>{if(document.hidden)holdEnd()});
function esc(t){return String(t).replace(/[&<>"']/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]))}

// ---- sound-file settings (startup / mode change): same picker as favorites ----
const settingVal=k=>(schema.find(d=>d.key===k)||{}).value||'';
async function ensureFiles(){if(files)return true;try{const r=await (await fetch('/api/files')).json();files=r.files;if(r.truncated)toast('Showing the first 1500 sound files');return true}catch(e){toast('Could not read the SD card');return false}}
async function pickSetting(k){if(!S.sd){toast('Insert an SD card first');return}if(await ensureFiles())openPicker(-1,p=>setFileSetting(k,p))}
async function setFileSetting(k,p){
 const r=await post('/api/set',{[k]:p});
 if(!r.ok){toast(r.error||'Not applied');return}
 const d=schema.find(x=>x.key===k);d.value=p;
 const f=$('f_'+k);f.outerHTML=field(d);toast(p?'Saved: '+base(p):'Saved: no sound');
}

// ---- sound files: SD card ----
let sd=null,sdOpen={},sdDel=null,sdDelT=0,sdRen=null;
const fmtB=b=>b>=1e9?(b/1e9).toFixed(1)+' GB':b>=1e6?(b/1e6).toFixed(1)+' MB':Math.max(1,Math.round(b/1e3))+' KB';
const dirLabel=d=>d==='/'?'Main folder':d.slice(1);
// Folder upload: "sounds/02/001.mp3" -> {dir:"/02", name:"001.mp3"}. The chosen folder itself is dropped,
// so its contents land in the main folder. Skips hidden files, non-MP3s and anything deeper than 2 folders.
function folderTarget(rel){
 const parts=String(rel).split('/').filter(Boolean);parts.shift();
 if(!parts.length)return null;
 const name=parts.pop();
 if(parts.length>2||name.charAt(0)==='.'||!/\.mp3$/i.test(name)||parts.some(p=>p.charAt(0)==='.'))return null;
 return {dir:parts.length?'/'+parts.join('/'):'/',name:name};
}
async function sdLoad(){
 try{sd=await (await fetch('/api/sd')).json()}catch(e){$('sdSpace').textContent='Could not read the SD card.';return}
 if(!sd.ok){$('sdSpace').textContent='Insert an SD card to manage sound files.';$('sdTools').hidden=true;$('sdList').innerHTML='';return}
 $('sdTools').hidden=false;
 const sel=$('upDir'),cur=sel.value||'/';
 sel.innerHTML=sd.dirs.map(d=>`<option value="${esc(d)}">${esc(dirLabel(d))}</option>`).join('');sel.value=sd.dirs.includes(cur)?cur:'/';
 $('sdSpace').textContent=`${sd.files.length} MP3 file${sd.files.length===1?'':'s'}${sd.truncated?' (showing the first 1500)':''}. ${fmtB(sd.total-sd.used)} free of ${fmtB(sd.total)}.`;
 sdRender();
}
function sdUses(p){
 const t=[];
 if(favs.some(f=>f.path.toLowerCase()===p.toLowerCase()))t.push('Favorite');
 if(settingVal('startupSoundFile').toLowerCase()===p.toLowerCase())t.push('Startup sound');
 if(settingVal('modeSoundFile').toLowerCase()===p.toLowerCase())t.push('Mode sound');
 return t;
}
function sdRender(){
 if(!sd||!sd.ok)return;
 const q=$('sdQ').value.trim().toLowerCase(),by={};
 sd.dirs.forEach(d=>by[d]=[]);
 sd.files.forEach(f=>{if(!q||f.p.toLowerCase().includes(q))(by[folder(f.p)]=by[folder(f.p)]||[]).push(f)});
 $('sdList').innerHTML=Object.keys(by).filter(d=>!q||by[d].length).map(d=>{
  const fs=by[d].sort((a,b)=>a.p.localeCompare(b.p,undefined,{numeric:true,sensitivity:'base'}));
  const open=q||(d in sdOpen?sdOpen[d]:fs.length<=12);    // big folders start closed
  return `<details data-d="${esc(d)}" ${open?'open':''} ontoggle="sdOpen[this.dataset.d]=this.open"><summary>${esc(dirLabel(d))}<span class="n">${fs.length} file${fs.length===1?'':'s'}</span></summary>`+
   (fs.length?fs.map(sdRow).join(''):'<p class="note">No MP3 files here yet.</p>')+'</details>';
 }).join('')||'<p class="note">No matching files.</p>';
}
function sdRow(f){
 const p=f.p,ep=esc(p);
 if(sdRen===p)return `<div class="sdrow"><input id="sdRenIn" value="${esc(base(p).replace(/\.mp3$/i,''))}" maxlength="96" aria-label="New name" onkeydown="if(event.key==='Enter')sdRenameGo();if(event.key==='Escape'){sdRen=null;sdRender()}">
  <div class="acts"><button class="pri" onclick="sdRenameGo()">Save</button><button onclick="sdRen=null;sdRender()">Cancel</button></div><div class="meta">.mp3 is added for you</div></div>`;
 const del=sdDel===p;
 return `<div class="sdrow"><div class="nm">${esc(base(p))}</div>
  <div class="acts"><button title="Preview" aria-label="Preview ${esc(base(p))}" data-p="${ep}" onclick="preview(this.dataset.p)">▶</button>
  <button data-p="${ep}" onclick="sdRen=this.dataset.p;sdRender();const i=$('sdRenIn');i.focus();i.select()">Rename</button>
  <button class="${del?'danger':''}" data-p="${ep}" onclick="sdDelete(this.dataset.p)">${del?'Confirm':'Delete'}</button></div>
  <div class="meta">${fmtB(f.s)}${sdUses(p).map(t=>`<span class="tag">${t}</span>`).join('')}</div></div>`;
}
async function sdAfterChange(){files=null;await Promise.all([loadFavs(),loadSettings()]);await sdLoad()}
async function sdDelete(p){
 if(sdDel!==p){sdDel=p;clearTimeout(sdDelT);sdDelT=setTimeout(()=>{sdDel=null;sdRender()},4000);sdRender();
  const u=sdUses(p);if(u.length)toast('This is used as: '+u.join(', ')+'. Tap Confirm to delete anyway');return}
 sdDel=null;const r=await post('/api/sd/delete',{path:p});
 if(r.ok){toast('Deleted '+base(p));sdAfterChange()}else{toast(r.error||'Delete failed');sdRender()}
}
async function sdRenameGo(){
 const p=sdRen,n=$('sdRenIn').value.trim();if(!n){toast('Enter a name');return}
 const r=await post('/api/sd/rename',{path:p,name:n});
 if(r.ok){sdRen=null;toast('Renamed to '+base(r.path));sdAfterChange()}else toast(r.error||'Rename failed');
}
function sdNewFolder(){$('sdNew').hidden=false;$('sdNewName').value='';$('sdNewName').focus()}
async function sdMkdir(){
 const n=$('sdNewName').value.trim();if(!n)return;
 const r=await post('/api/sd/mkdir',{name:n});
 if(r.ok){$('sdNew').hidden=true;toast('Folder '+n+' made');sdOpen['/'+n]=true;await sdLoad();$('upDir').value='/'+n}else toast(r.error||'Could not make the folder');
}
function sdSend(it,over,row){
 return new Promise(res=>{
  const x=new XMLHttpRequest(),fd=new FormData();fd.append('f',it.file,it.name);
  x.open('POST','/api/sd/upload?dir='+encodeURIComponent(it.dir)+'&overwrite='+(over?1:0)+'&mk='+(it.mk?1:0));
  x.upload.onprogress=e=>{if(e.lengthComputable){row.querySelector('progress').value=e.loaded/e.total*100;row.querySelector('.st').textContent=Math.round(e.loaded/e.total*100)+'%'}};
  x.onload=()=>{let r={};try{r=JSON.parse(x.responseText)}catch(_){}res(r.ok?{ok:true}:{ok:false,error:r.error||'Upload failed'})};
  x.onerror=()=>res({ok:false,error:'Connection lost'});
  x.send(fd);
 });
}
function sdUploadFiles(list){
 const fl=[...list];$('upFiles').value='';const dir=$('upDir').value||'/';
 sdUpload(fl.map(f=>({file:f,dir:dir,name:f.name,mk:false,bad:/\.mp3$/i.test(f.name)?'':'not an MP3'})),dir);
}
function sdUploadFolder(list){
 const fl=[...list];$('upFolder').value='';
 const items=[];let skipped=0;
 fl.forEach(f=>{const t=folderTarget(f.webkitRelativePath||f.name);if(t)items.push({file:f,dir:t.dir,name:t.name,mk:true,bad:''});else skipped++});
 if(!items.length){toast('No MP3 files found in that folder');return}
 if(skipped)toast(`${skipped} file${skipped===1?'':'s'} skipped (not MP3s, hidden, or more than two folders deep)`);
 sdUpload(items,'/');
}
async function sdUpload(items,openDir){
 if(!items.length)return;
 const over=$('upOver').checked,box=$('upProg');
 box.innerHTML=items.map((it,i)=>`<div class="upl" id="up${i}"><span>${esc((it.dir==='/'?'':it.dir.slice(1)+'/')+it.name)}</span><span class="st">waiting</span><progress max="100" value="0"></progress></div>`).join('');
 let okN=0;
 for(let i=0;i<items.length;i++){
  const it=items[i],row=$('up'+i),st=row.querySelector('.st');
  if(it.bad){st.textContent=it.bad;st.className='st bad';continue}
  if(!over&&sd&&sd.files.some(x=>x.p.toLowerCase()===((it.dir==='/'?'':it.dir)+'/'+it.name).toLowerCase())){st.textContent='already there';st.className='st bad';continue}
  row.scrollIntoView({block:'nearest'});
  const r=await sdSend(it,over,row);
  if(r.ok){okN++;st.textContent='done';st.className='st ok';row.querySelector('progress').value=100}else{st.textContent='failed';st.className='st bad';st.title=r.error;toast(it.name+': '+r.error)}
 }
 toast(okN+' of '+items.length+' uploaded to the SD card');
 sdOpen[openDir]=true;sdAfterChange();
}

// ---- favorite sounds ----
let favs=[],favDraft=null,files=null,pickRow=-1,pickCb=null,favSd;
const base=p=>p.slice(p.lastIndexOf('/')+1);
const folder=p=>p.slice(0,p.lastIndexOf('/'))||'/';
async function loadFavs(){try{favs=await (await fetch('/api/favorites')).json()}catch(e){favs=[]}renderFavs();if(sd)sdRender()}
function renderFavs(){
 const v=$('favView');
 if(favSd===false){v.innerHTML='<p class="note" style="margin:0">Insert an SD card to use favorites.</p>';$('favEditBtn').disabled=true;return}
 $('favEditBtn').disabled=false;
 if(!favs.length){v.innerHTML='<p class="note" style="margin:0">No favorites yet. Press <b>Edit</b> to add one.</p>';return}
 v.innerHTML='<div class="favs">'+favs.map((f,i)=>`<button class="fav${f.ok?'':' missing'}" data-p="${esc(f.path)}" onclick="playFav(${i})">${esc(f.name)}${f.ok?'':'<small>File not on the SD card</small>'}</button>`).join('')+
  '</div><div class="row" style="margin-top:8px"><button onclick="cmd(\'stop\')">Stop sound</button></div>';
 markPlaying(S.now);
}
function playFav(i){if(!favs[i].ok){toast(base(favs[i].path)+' is not on the SD card');return}cmd('fav',i)}
function markPlaying(now){document.querySelectorAll('.fav').forEach(b=>b.classList.toggle('playing',!!now&&S.playing&&base(b.dataset.p)===now))}
async function favEdit(){
 favDraft=favs.map(f=>({name:f.name,path:f.path}));
 if(!await ensureFiles())return;
 $('favView').hidden=true;$('favEditBtn').hidden=true;$('favEditor').hidden=false;
 if(!favDraft.length)favAdd();else renderRows();
}
function renderRows(){
 $('favRows').innerHTML=favDraft.map((f,i)=>`<div class="fedit">
  <input value="${esc(f.name)}" maxlength="32" placeholder="Name" aria-label="Name of favorite ${i+1}" oninput="favDraft[${i}].name=this.value">
  <button class="fpick${f.path?'':' empty'}" onclick="openPicker(${i})">${f.path?esc(base(f.path))+(folder(f.path)!=='/'?' <small>'+esc(folder(f.path))+'</small>':'')+(files.includes(f.path)?'':' <small class="miss">not on the SD card</small>'):'Choose sound file…'}</button>
  <div class="tools"><button title="Preview" aria-label="Preview" onclick="preview(favDraft[${i}].path)" ${f.path?'':'disabled'}>▶</button>
  <button title="Move up" aria-label="Move up" onclick="favMove(${i},-1)" ${i?'':'disabled'}>↑</button>
  <button title="Move down" aria-label="Move down" onclick="favMove(${i},1)" ${i<favDraft.length-1?'':'disabled'}>↓</button>
  <button title="Remove" aria-label="Remove" onclick="favDraft.splice(${i},1);renderRows()">✕</button></div></div>`).join('');
}
function favAdd(){if(favDraft.length>=40){toast('At most 40 favorites');return}favDraft.push({name:'',path:''});renderRows();openPicker(favDraft.length-1)}
function favMove(i,d){const t=favDraft[i];favDraft[i]=favDraft[i+d];favDraft[i+d]=t;renderRows()}
function favCancel(){favDraft=null;closePicker();$('favEditor').hidden=true;$('favView').hidden=false;$('favEditBtn').hidden=false}
async function favSave(){
 const bad=favDraft.findIndex(f=>!f.name.trim()||!f.path);
 if(bad>=0){toast('Favorite '+(bad+1)+' needs a name and a sound file');return}
 const text=favDraft.map(f=>f.name.replace(/[\r\n]+/g,' ').trim()+' = '+f.path).join('\n');
 const r=await (await fetch('/api/favorites',{method:'POST',headers:{'Content-Type':'text/plain'},body:text})).json().catch(()=>({ok:false}));
 if(!r.ok){toast(r.error||'Save failed');return}
 toast('Favorites saved');favCancel();loadFavs();
}
function preview(p){if(p)post('/api/cmd',{c:'playfile',path:p})}
function openPicker(i,cb){pickRow=i;pickCb=cb||null;$('pq').value='';renderPicker();$('picker').hidden=false;$('pq').focus()}
function closePicker(){$('picker').hidden=true;pickRow=-1;pickCb=null}
function renderPicker(){
 const q=$('pq').value.trim().toLowerCase(),m=(files||[]).filter(p=>!q||p.toLowerCase().includes(q)),shown=m.slice(0,200);
 $('plist').innerHTML=(files&&files.length?'':'<p class="note">No MP3 files found.</p>')+
  shown.map(p=>`<div class="pitem"><button title="Preview" aria-label="Preview ${esc(base(p))}" data-p="${esc(p)}" onclick="preview(this.dataset.p)">▶</button><button class="pname" data-p="${esc(p)}" onclick="pick(this.dataset.p)">${esc(base(p))}${folder(p)!=='/'?'<small>'+esc(folder(p))+'</small>':''}</button></div>`).join('')+
  (m.length>shown.length?`<p class="note">${m.length-shown.length} more. Type to narrow the list.</p>`:'');
}
function pick(p){
 if(pickCb){const cb=pickCb;closePicker();cb(p);return}
 const f=favDraft&&favDraft[pickRow];if(!f)return;f.path=p;
 if(!f.name.trim()){const n=base(p).replace(/\.mp3$/i,'');f.name=(n.replace(/^[0-9]+[\s._-]*/,'')||n).slice(0,32)}
 closePicker();renderRows();
}
// ---- logic display: twinkles in personality mode, steady pattern otherwise ----
const leds=(()=>{const l=$('logic');l.innerHTML='<i></i>'.repeat(20);return [...l.children]})();
const calm=matchMedia('(prefers-reduced-motion: reduce)').matches;
setInterval(()=>{
 const on=!!S.personality,alive=!!S.fw&&!S.down;
 leds.forEach((l,i)=>{const top=i<10;let c='';
  if(alive&&on){if(calm)c=(i*7)%5<2?(top?'b':'r'):'';else{const r=Math.random();c=r<.24?(top?'b':'r'):r<.38?(top?'w':'b'):''}}
  else if(alive)c=(i%6===0)?'d':'';
  l.className=c});
},180);
function bar(id,v){const e=$(id);if(v<0){e.style.opacity=.25;e.style.left='50%'}else{e.style.opacity=1;e.style.left=Math.max(0,Math.min(100,(v-1000)/10))+'%'}}
async function poll(){
 try{
  const s=await (await fetch('/api/status')).json();S=s;S.down=false;
  $('ver').textContent='firmware '+s.fw;
  $('vin').textContent=s.vin<4.5?'USB':s.vin.toFixed(1)+' V';
  $('mode').textContent=s.personality?(s.motionLeft>=0?'Motion':'Personality'):(s.motionInput&&s.motionMode?'Watching':'Manual');
  $('dome').textContent=s.servoType===2?(s.spin===0?'Stopped':(s.spin>0?'Right ':'Left ')+Math.abs(s.spin)+'%'):s.dome.toFixed(0)+'°';
  $('vol').textContent=s.muted?'Muted':s.volLevel+' / 10';
  $('volTxt').textContent=s.muted?'Muted ('+s.volLevel+')':s.volLevel+' / 10';
  $('vbar').innerHTML=Array.from({length:10},(_,i)=>`<i class="${i<s.volLevel?'on':''}"></i>`).join('');
  $('volBox').classList.toggle('muted',s.muted);
  const mb2=$('muteBtn');mb2.classList.toggle('on',s.muted);mb2.setAttribute('aria-pressed',s.muted);mb2.setAttribute('aria-label',s.muted?'Unmute':'Mute');mb2.title=s.muted?'Muted. Tap to unmute':'Mute';
  $('pers').classList.toggle('on',s.personality);
  const mb=$('motionBtn'),mi=$('motionInfo'),hasM=s.motionInput>0;
  mb.hidden=mi.hidden=!hasM;mb.classList.toggle('on',s.motionMode);
  if(hasM)mi.textContent=!s.motionMode?'Motion sensor mode is off.':
   s.motionWarming?'Motion sensor warming up. It starts watching 30 seconds after power-up.':
   s.motionLeft>=0?(s.motionNow?'Motion detected.':'No motion.')+' Personality mode continues for '+s.motionLeft+' s'+(s.motionNow?' after the motion stops.':'.'):
   s.personality?'Watching for motion. Personality mode was turned on by hand, so the sensor will not end it.':
   (s.motionNow?'Motion detected.':'Watching for motion.');
  for(const k of [3,4,5]){const v=s['ch'+k],m=s.motionInput===k-2;$('c'+k).textContent=m?(s.motionNow?'motion':'sensor'):v<0?'no signal':v+' µs';bar('b'+k,m?-1:v)}
  const c=[];
  c.push(s.sd?`<span class="chip ok">${s.tracks} sounds on SD card</span>`:'<span class="chip bad">No SD card</span>');
  if(s.lowBatt)c.push('<span class="chip bad">Low battery</span>');
  if(s.playing)c.push(`<span class="chip ok">Playing${s.lastTrack?' #'+s.lastTrack:(s.now?' '+esc(s.now):'')}</span>`);
  if(favSd!==s.sd){favSd=s.sd;renderFavs()}
  markPlaying(s.now);
  if(s.audioErr)c.push(`<span class="chip warn">${s.audioErr}</span>`);
  c.push(`<span class="chip">${s.clients} connected</span>`);
  if(s.homeState==='connected')c.push(`<span class="chip ok">Home Wi-Fi ${esc(s.homeIp)}</span>`);
  else if(s.homeState==='connecting')c.push(`<span class="chip">Joining ${esc(s.homeSsid)}…</span>`);
  else if(s.homeState==='trying')c.push(`<span class="chip">Trying ${esc(s.trySsid)}…</span>`);
  else if(s.homeState==='failed')c.push(`<span class="chip warn">Home Wi-Fi not found</span>`);
  homeBox(s);
  $('chips').innerHTML=c.join('');
 }catch(e){S.down=true;$('chips').innerHTML='<span class="chip bad">Board not responding</span>'}
}
function jog(v){clearTimeout(jogT);jogT=setTimeout(()=>cmd('goto',v),120)}
function nudge(d){const r=$('deg');r.value=Math.max(+r.min,Math.min(+r.max,Math.round(S.target!=null?S.target:+r.value)+d));$('degOut').textContent=r.value+'°';cmd('goto',r.value)}
async function setHere(key){const v=Math.round(S.target!=null?S.target:$('deg').value);const r=await post('/api/set',{[key]:v});if(r.ok){toast('Saved '+v+'°');loadSettings()}else toast(r.error)}
// Show only the settings and cards that apply to the selected servo type.
function applyServoType(){
 const t=+(schema.find(d=>d.key==='servoType')||{value:1}).value,bit=1<<t,cr=t===2;
 schema.forEach(d=>{const f=$('f_'+d.key);if(f)f.hidden=!(((d.vis==null)?7:d.vis)&bit)});
 document.querySelectorAll('#settings details').forEach(g=>g.hidden=![...g.querySelectorAll('.field')].some(f=>!f.hidden));
 document.querySelectorAll('.pos').forEach(e=>e.hidden=cr);
 document.querySelectorAll('.cr').forEach(e=>e.hidden=!cr);
 const r=$('deg'),max=t===0?180:270;r.max=max;if(+r.value>max){r.value=max;$('degOut').textContent=max+'°'}
}
function field(d){
 const id='s_'+d.key;let input;
 if(d.type==='file'){
  input=`<div class="filef"><button class="fpick${d.value?'':' empty'}" id="${id}" onclick="pickSetting('${d.key}')">${d.value?esc(base(d.value))+(folder(d.value)!=='/'?' <small>'+esc(folder(d.value))+'</small>':''):'No sound'}</button>`+
   `<button title="Preview" aria-label="Preview" onclick="preview(settingVal('${d.key}'))" ${d.value?'':'disabled'}>▶</button>`+
   `<button title="No sound" aria-label="No sound" onclick="setFileSetting('${d.key}','')" ${d.value?'':'disabled'}>✕</button></div>`;
  return `<div class="field file" id="f_${d.key}"><label for="${id}">${d.label}</label>${input}${d.help?`<div class="help">${d.help}</div>`:''}</div>`;
 }
 if(d.type==='bool')input=`<input type="checkbox" id="${id}" ${d.value?'checked':''}>`;
 else if(d.type==='enum')input=`<select id="${id}">${d.opts.split('|').map((o,i)=>`<option value="${i}" ${i==d.value?'selected':''}>${o}</option>`).join('')}</select>`;
 else if(d.type==='str'||d.type==='pass')input=`<input id="${id}" type="${d.type==='pass'?'password':'text'}" maxlength="${d.max}" value="${(d.value+'').replace(/"/g,'&quot;')}" ${d.type==='pass'?'placeholder="unchanged"':''}>`;
 else input=`<input id="${id}" type="number" inputmode="decimal" min="${d.min}" max="${d.max}" step="${d.type==='float'?'any':1}" value="${d.value}">`;
 return `<div class="field" id="f_${d.key}"><label for="${id}">${d.label}</label>${input}${d.help?`<div class="help">${d.help}</div>`:''}</div>`;
}
async function loadSettings(){
 schema=await (await fetch('/api/settings')).json();
 const groups={};schema.forEach(d=>{if(d.group!=='Home Wi-Fi')(groups[d.group]=groups[d.group]||[]).push(d)});   // home Wi-Fi has its own card
 const open=[...document.querySelectorAll('#settings details[open]')].map(e=>e.dataset.g);
 $('settings').innerHTML=Object.entries(groups).map(([g,ds])=>`<details data-g="${g}" ${open.includes(g)?'open':''}><summary>${g}</summary>${ds.map(field).join('')}</details>`).join('');
 schema.forEach(d=>{const e=$('s_'+d.key);if(e)e.addEventListener('change',()=>apply(d,e))});
 applyServoType();
 if(sd)sdRender();                 // usage tags depend on the cue-sound settings
}

// ---- home Wi-Fi: find networks, try one (saved only if it connects), forget ----
let nets=null,joinCur=null,scanBusy=false,resHidden=false;
const LOCK='<svg class="lk" viewBox="0 0 24 24" width="15" height="15" role="img" aria-label="Needs a password" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round"><rect x="5" y="11" width="14" height="9" rx="1.5"/><path d="M8 11V8a4 4 0 0 1 8 0v3"/></svg>';
const sigN=r=>r>=-55?4:r>=-65?3:r>=-75?2:1;
function sig(r){const n=sigN(r);return `<span class="sig" role="img" aria-label="Signal ${n} of 4" title="Signal ${n} of 4">${[1,2,3,4].map(i=>`<i class="${i<=n?'on':''}" style="height:${i*3+3}px"></i>`).join('')}</span>`}
const WHY={auth:'The password was wrong.',notfound:"The board couldn't find it. Check that it's in range and is a 2.4 GHz network.",
 weak:'The signal was too weak. Try again with the droid closer to the router.',timeout:"It didn't answer. Check the password and that it's in range."};
function setHtml(e,h){if(e._h!==h){e._h=h;e.innerHTML=h}}     // only redraw on change, so taps aren't lost
function homeBox(s){
 const n=$('homeNow'),R=$('homeRes'),saved=s.homeSsid;
 let h;
 if(s.tryState==='trying')h=`<div class="hst"><span class="spin" aria-hidden="true"></span><span>Connecting to <b>${esc(s.trySsid)}</b>…</span></div><p class="note">This can take up to 25 seconds.</p>`;
 else if(!saved)h=`<div class="hst">Not set up</div><p class="note">Press <b>Find networks</b> and pick your network.</p>`;
 else if(s.homeState==='connected')h=`<div class="hst ok"><span>Connected to <b>${esc(saved)}</b></span>${sig(s.homeRssi)}</div><p class="note">From a phone or computer on ${esc(saved)}, open <a href="http://${esc(s.homeIp)}/">http://${esc(s.homeIp)}</a> or <a href="http://astrocore.local/">http://astrocore.local</a>. Wi-Fi stays on while connected.</p>`;
 else if(s.homeState==='connecting')h=`<div class="hst"><span class="spin" aria-hidden="true"></span><span>Joining <b>${esc(saved)}</b>…</span></div>`;
 else if(s.homeState==='failed')h=`<div class="hst warn"><span>Can't reach <b>${esc(saved)}</b></span></div><p class="note">It's out of range, switched off, or its password changed. The board tries again every few minutes while nobody is connected to it.</p>`;
 else h=`<div class="hst"><span>Saved network: <b>${esc(saved)}</b></span></div>`;
 if(saved&&s.tryState!=='trying')h+=`<div class="row" style="margin-top:8px">${s.homeState==='failed'?'<button onclick="homeConnect()">Try again now</button>':''}<button onclick="wifiForget()">Forget network</button></div>`;
 setHtml(n,h);
 let r='',cls='hres';
 if(!resHidden&&s.tryAge<180&&s.tryState==='failed'){
  cls+=' bad';
  r=`<b>Couldn't join ${esc(s.trySsid)}.</b> ${WHY[s.tryWhy]||WHY.timeout} Nothing was changed${saved&&saved!==s.trySsid?`, and the board went back to <b>${esc(saved)}</b>`:''}.`+
   `<div class="row"><button class="pri" data-s="${esc(s.trySsid)}" onclick="joinOpen(this.dataset.s,true,false)">Try again</button><button onclick="resHidden=true;homeBox(S)">Dismiss</button></div>`;
 }else if(!resHidden&&s.tryAge<180&&s.tryState==='ok'){
  cls+=' ok';
  r=s.tryWhy==='notsaved'?`<b>Connected to ${esc(s.trySsid)}</b>, but saving failed, so it won't be remembered after a restart. Try again.`:
   `<b>Connected and saved.</b> The board rejoins ${esc(s.trySsid)} by itself from now on.`;
  r+=`<div class="row"><button onclick="resHidden=true;homeBox(S)">Dismiss</button></div>`;
 }
 R.className=cls;R.hidden=!r;setHtml(R,r);
 if(nets&&renderNets._s!==saved){renderNets._s=saved;renderNets()}   // keep the Saved tag current
 if(U.state){const on=s.homeState==='connected';if(U.online!==on){U.online=on;updShow()}}   // update button needs home Wi-Fi
}
async function homeConnect(){await post('/api/home/connect');toast('Trying again…');poll()}
async function wifiScan(){
 if(scanBusy)return;scanBusy=true;
 const b=$('scanBtn');b.disabled=true;b.textContent='Searching…';
 try{
  const r=await post('/api/wifi/scan');
  if(!r.ok){toast(r.error||'Could not search');return}
  const t0=Date.now();
  while(Date.now()-t0<20000){
   await new Promise(z=>setTimeout(z,700));
   let s;try{s=await (await fetch('/api/wifi/scan')).json()}catch(e){continue}   // phone may blip off while the board looks around
   if(s.state==='done'){nets=s.nets;renderNets();return}
   if(s.state!=='scanning')break;
  }
  toast('Search failed. Try again');
 }catch(e){toast('Could not search')}
 finally{scanBusy=false;b.disabled=false;b.textContent='Find networks'}
}
function renderNets(){
 const L=$('netList');if(!nets)return;
 L.innerHTML=nets.length?nets.map((n,i)=>`<button class="net" ${n.e?'disabled':''} onclick="joinOpen(nets[${i}].s,!!nets[${i}].l,false)"><span class="nn">${esc(n.s)}${n.s===S.homeSsid?' <span class="tag">Saved</span>':''}${n.e?'<small>Needs a work or school login, which the board can\'t use</small>':''}</span>${n.l?LOCK:''}${sig(n.r)}</button>`).join(''):
  '<p class="note" style="margin:0">No 2.4 GHz networks found. Move the droid closer to the router and try again, or use <b>Hidden network</b>.</p>';
}
function joinOpen(ssid,lock,hidden){
 joinCur={ssid:ssid,lock:lock,hidden:hidden};
 const saved=!hidden&&ssid===S.homeSsid,p=$('joinPass');
 $('joinBox').hidden=false;
 $('joinName').innerHTML=hidden?'<b>Hidden network</b><p class="note" style="margin:2px 0 0">Type its name exactly, including capitals. Leave the password blank if it has none.</p>':`Join <b>${esc(ssid)}</b>`;
 $('joinSsid').hidden=!hidden;$('joinSsid').value=hidden?'':ssid;
 p.hidden=$('pwEye').hidden=!lock;p.value='';p.type='password';$('pwEye').textContent='Show';$('pwEye').setAttribute('aria-pressed','false');
 p.placeholder=saved?'Saved password (leave blank to keep it)':'Password';
 $('joinBox').scrollIntoView({block:'nearest'});
 (hidden?$('joinSsid'):lock?p:$('joinBox').querySelector('.pri')).focus();
}
function joinClose(){$('joinBox').hidden=true;joinCur=null}
function pwToggle(){const p=$('joinPass'),show=p.type==='password';p.type=show?'text':'password';$('pwEye').textContent=show?'Hide':'Show';$('pwEye').setAttribute('aria-pressed',show)}
async function wifiJoin(){
 const c=joinCur;if(!c)return;
 const ssid=c.hidden?$('joinSsid').value:c.ssid,pass=c.lock?$('joinPass').value:'';
 if(!ssid.trim()){toast('Enter the network name');$('joinSsid').focus();return}
 const keep=ssid===S.homeSsid&&!pass;
 if(!keep&&(pass.length&&pass.length<8||c.lock&&!c.hidden&&!pass.length)){toast('Wi-Fi passwords are at least 8 characters');$('joinPass').focus();return}
 const r=await post('/api/wifi/join',{ssid:ssid,pass:pass,keep:keep?1:0}).catch(()=>({ok:false}));
 if(!r.ok){toast(r.error||'Could not start. Try again');return}
 joinClose();resHidden=false;
 S.tryState='trying';S.trySsid=ssid;homeBox(S);
}
async function wifiForget(){
 if(!confirmBox('Forget '+S.homeSsid+'? The board stops joining it.'))return;
 const r=await post('/api/wifi/forget');toast(r.ok?'Network forgotten':'Forgotten, but saving failed');resHidden=true;poll();if(nets)renderNets();
}
async function apply(d,e){
 const v=d.type==='bool'?(e.checked?1:0):e.value;
 const r=await post('/api/set',{[d.key]:v});
 if(r.ok){
  if(d.key==='servoType'){await loadSettings();document.querySelector('details[data-g="Dome servo (OUT1)"]').open=true;toast('Servo type changed and saved. Check the dome settings below')}
  else toast(r.saved===false?'Applied, but saving failed':'Saved')
 }else toast(r.error||'Not applied')
}
async function defaults(){if(!confirmBox('Restore all settings to defaults? This also resets the Wi-Fi name and password.'))return;await post('/api/defaults');toast('Defaults restored');loadSettings()}
// ---- check for updates (the board downloads from GitHub through home Wi-Fi) ----
let U={},updTimer=null,updWas='',updAct='check';
async function updLoad(){try{U=await (await fetch('/api/fwupdate')).json()}catch(e){return}updShow();
 if(U.state==='checking'||U.state==='installing'||U.state==='done'){if(!updTimer)updTimer=setInterval(updLoad,1000)}
 else if(updTimer){clearInterval(updTimer);updTimer=null}
 if(U.state==='done'&&updWas!=='done'){updWas='done';updAwait(U.latest)}else if(U.state!=='done')updWas=U.state}
function updShow(){
 const n=$('updNow'),b=$('updBtn');
 const cur=`This droid runs firmware <b>${esc(U.current||S.fw||'–')}</b>`;
 let h=`<div class="hst"><span>${cur}</span></div>`;
 const st=U.state;
 if(st==='checking')h=`<div class="hst"><span class="spin" aria-hidden="true"></span><span>Checking for updates…</span></div>`;
 else if(st==='uptodate')h=`<div class="hst ok"><span>Up to date</span></div><p class="note">${cur.replace('This droid runs','You have')}, the latest version.</p>`;
 else if(st==='available')h=`<div class="hst ok"><span>Version <b>${esc(U.latest)}</b> is available</span></div><p class="note">You have ${esc(U.current)}.${U.size?' Download '+(U.size/1048576).toFixed(1)+' MB.':''}</p>${U.notes?`<div class="updnotes">${esc(U.notes)}</div>`:''}`;
 else if(st==='installing')h=`<div class="hst"><span class="spin" aria-hidden="true"></span><span>Installing version <b>${esc(U.latest)}</b>… ${U.pct}%</span></div><progress value="${U.pct}" max="100"></progress><p class="note">Keep the droid powered on. It restarts by itself when it's done, in about a minute. The dome and remote keep working until then.</p>`;
 else if(st==='done')h=`<div class="hst ok"><span>Installed. Restarting…</span></div><p class="note">This page reconnects by itself. If your phone was on the droid's own network, rejoin it if it doesn't reconnect.</p>`;
 else if(st==='failed')h=`<div class="hst warn"><span>${updAct==='install'?'Update failed':'Couldn\'t check for updates'}</span></div><p class="note">${esc(U.error)}</p>`;
 if(U.online===false&&st!=='installing'&&st!=='done')h+=`<p class="note">Updates download through your home Wi-Fi. Connect the droid to it in the <a href="#homeCard">Home Wi-Fi</a> card first.</p>`;
 setHtml(n,h);
 const busy=st==='checking'||st==='installing'||st==='done';
 b.hidden=busy;b.disabled=U.online===false;
 b.textContent=st==='available'?'Install version '+U.latest:st==='failed'?'Try again':'Check for updates';
 b.className=st==='available'?'pri':'';b.onclick=st==='available'?updInstall:updCheck;
}
async function updCheck(){
 updAct='check';
 const r=await post('/api/fwupdate/check').catch(()=>({ok:false}));
 if(!r.ok){toast(r.error||'Could not check');return}
 U.state='checking';updShow();updLoad();
}
async function updInstall(){
 if(!confirmBox('Install version '+U.latest+'? The droid downloads it and restarts, which takes about a minute. Your settings are kept.'))return;
 updAct='install';
 const r=await post('/api/fwupdate/install').catch(()=>({ok:false}));
 if(!r.ok){toast(r.error||'Could not start the update');return}
 U.state='installing';U.pct=0;updShow();updLoad();
}
// After the restart: wait until the board answers with the new version.
function updAwait(want){
 const t0=Date.now();
 const tick=async()=>{
  try{const s=await (await fetch('/api/status',{cache:'no-store'})).json();
   if(s.fw&&s.fw!==U.current){toast('Updated to firmware '+s.fw);setTimeout(()=>location.reload(),1500);return}}catch(e){}
  if(Date.now()-t0<180000)setTimeout(tick,2000);else toast('The droid hasn\'t come back yet. Reload the page in a minute.');
 };
 setTimeout(tick,6000);
}

function upload(){
 const f=$('fw').files[0];if(!f){toast('Choose a .bin file first');return}
 const fd=new FormData();fd.append('firmware',f,f.name);
 const x=new XMLHttpRequest(),p=$('prog');p.hidden=false;p.value=0;
 x.upload.onprogress=e=>{if(e.lengthComputable)p.value=e.loaded/e.total*100};
 x.onload=()=>{let r={};try{r=JSON.parse(x.responseText)}catch(e){}
  toast(r.ok?'Update installed — restarting':'Update failed: '+(r.error||x.status));if(r.ok)setTimeout(()=>location.reload(),9000)};
 x.onerror=()=>toast('Upload interrupted');
 x.open('POST','/update');x.send(fd);
}
loadSettings();loadFavs();sdLoad();poll();setInterval(poll,800);updLoad();
</script></body></html>)HTML";
