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
.logic i.f{background:#1E3563}
main{max-width:880px;margin:auto;padding:0 16px 40px;display:grid;gap:16px}
.card{position:relative;background:linear-gradient(180deg,var(--panel),var(--panel-lo));border:1px solid var(--seam);border-radius:6px;padding:16px 18px;box-shadow:inset 0 1px 0 rgba(255,255,255,.05),0 2px 0 rgba(0,0,0,.35)}
.card::after{content:"";position:absolute;inset:4px;border:1px solid rgba(160,190,240,.05);border-radius:3px;pointer-events:none}
h2{font:700 13px/1.3 var(--mono);letter-spacing:.04em;color:var(--ink);margin:0 0 14px;display:flex;align-items:center;gap:10px}
h2::after{content:"";flex:1;height:1px;background:var(--seam)}
.row>h2{flex:1}
.stats{display:grid;grid-template-columns:repeat(auto-fit,minmax(130px,1fr));gap:12px}
.stat{padding:8px 10px;background:var(--well);border:1px solid var(--seam);border-radius:4px}
.stat .k{font-size:12px;color:var(--muted)}.stat .v{font:600 21px/1.25 var(--mono);font-variant-numeric:tabular-nums}
.nowr{display:grid;grid-template-columns:repeat(auto-fit,minmax(150px,1fr));gap:12px;margin-top:12px}
.nowr>div{min-width:0;height:34px;padding:0 10px;background:var(--well);border:1px solid var(--seam);border-radius:4px;display:flex;gap:8px;align-items:center}
.nowr .k{font-size:12px;color:var(--muted);flex:none}
.nowr .v{font:600 13px var(--mono);white-space:nowrap;overflow:hidden;text-overflow:ellipsis;min-width:0;display:flex;align-items:center;gap:6px}
.nowr .v.on::before{content:"";flex:none;width:6px;height:6px;border-radius:50%;background:var(--ok);box-shadow:0 0 6px var(--ok)}
.nowr .v.on span{min-width:0;white-space:nowrap;overflow:hidden;text-overflow:ellipsis}.nowr .v.idle{color:var(--muted);font-weight:400}
#chips{min-height:24px}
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
#toast{z-index:60}
/* first-run setup */
.wiz{position:fixed;inset:0;z-index:50;background:var(--bay) radial-gradient(rgba(140,170,220,.07) 1px,transparent 1.2px) 0 0/22px 22px;overflow:auto}
.wizIn{max-width:600px;margin:0 auto;padding:18px 16px 28px;display:flex;flex-direction:column;gap:14px;min-height:100%}
.wizTop{display:flex;align-items:center;gap:12px}
.wizDots{display:flex;gap:5px;flex:1}.wizDots i{height:4px;flex:1;max-width:44px;border-radius:2px;background:#1E3563}.wizDots i.on{background:var(--accent);box-shadow:0 0 6px var(--glow)}
.wizSkip{background:none;border:0;box-shadow:none;color:var(--muted);padding:6px 2px;font-weight:400;text-decoration:underline}
.wiz h2{font:700 19px/1.25 var(--mono);margin:4px 0 0}
.wizBody{display:flex;flex-direction:column;gap:12px}
.wizBody p{margin:0}
.wiz .card{background:none;border:0;padding:0;box-shadow:none}.wiz .card>h2{display:none}
.wiz .card::after,.wiz h2::after{display:none}#wzDome .card>p.note{display:none}.wizBox b{white-space:nowrap}
.wizNav{display:flex;gap:10px;margin-top:auto;padding-top:8px}.wizNav .pri{margin-left:auto;min-width:120px}
.choice{display:grid;gap:8px}
.choice button{text-align:left;padding:11px 14px;display:flex;flex-direction:column;gap:3px}
.choice button small{font:400 12.5px/1.4 system-ui,-apple-system,"Segoe UI",Roboto,sans-serif;color:var(--muted)}
.choice button.on small{color:#0D2350}
.wizBox{padding:12px 14px;background:var(--well);border:1px solid var(--seam);border-radius:5px}
.wizBox.warn{border-color:var(--warn)}
.wizList{margin:0;padding:0;list-style:none;display:grid;grid-template-columns:auto 1fr;gap:6px 14px;font-size:14px}
.wizList dt{color:var(--muted)}.wizList dd{margin:0;font-family:var(--mono);min-width:0;overflow-wrap:anywhere}
progress{width:100%;height:10px;accent-color:var(--accent)}
:focus-visible{outline:2px solid #8FB8FF;outline-offset:2px}
@media (prefers-reduced-motion:reduce){*{transition:none!important}}
[hidden]{display:none!important}
.dome2{display:grid;grid-template-columns:minmax(0,2fr) minmax(0,1fr);gap:10px;align-items:stretch}
.dome2 .side{display:flex;flex-direction:column;gap:8px}
.dome2 .side button{flex:1;min-height:46px;padding:8px 6px}
.spinsl{display:flex;flex-direction:column;justify-content:center;gap:2px;min-width:0}
.dpos{position:relative;height:6px;margin:2px 22px 0;border-radius:3px;background:rgba(140,170,220,.10)}
.dpos i{position:absolute;top:-3px;width:3px;height:12px;border-radius:2px;background:var(--ok);transform:translateX(-50%);transition:left .2s linear}
.dpos s{position:absolute;top:-2px;width:1px;height:10px;background:var(--muted);opacity:.6}
.cap{font:12px var(--mono);color:var(--muted);text-align:center;margin-top:2px}
.slab{display:flex;justify-content:space-between;align-items:baseline;font:600 12px var(--mono);color:var(--muted)}
.slab b{color:var(--ink);font-size:13px}.spinsl.on .slab b{color:var(--accent)}
#spinSl{-webkit-appearance:none;appearance:none;width:100%;height:46px;margin:0;background:transparent;touch-action:none;cursor:grab}
#spinSl::-webkit-slider-runnable-track{height:12px;border-radius:6px;border:1px solid var(--seam);background:linear-gradient(90deg,rgba(76,141,255,.35),var(--well) 45%,var(--well) 55%,rgba(76,141,255,.35)),var(--well);box-shadow:inset 0 1px 3px rgba(0,0,0,.5)}
#spinSl::-moz-range-track{height:12px;border-radius:6px;border:1px solid var(--seam);background:linear-gradient(90deg,rgba(76,141,255,.35),var(--well) 45%,var(--well) 55%,rgba(76,141,255,.35)),var(--well)}
#spinSl::-webkit-slider-thumb{-webkit-appearance:none;width:44px;height:44px;margin-top:-17px;border-radius:50%;border:1px solid #86B4FF;background:radial-gradient(circle at 50% 40%,#5C9AFF,#2F62C4);box-shadow:0 2px 6px rgba(0,0,0,.5)}
#spinSl::-moz-range-thumb{width:44px;height:44px;border-radius:50%;border:1px solid #86B4FF;background:radial-gradient(circle at 50% 40%,#5C9AFF,#2F62C4)}
#spinSl:focus-visible{outline:2px solid var(--accent);outline-offset:2px;border-radius:8px}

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
.rtg{font:600 11px var(--mono);padding:4px 9px;min-height:30px;border-radius:15px;border:1px solid #2F6B55;background:rgba(61,220,151,.08);color:var(--ok);cursor:pointer;box-shadow:none}
.rtg.off{border-color:var(--seam-hi);background:none;color:var(--muted)}
span.rtg{cursor:default;display:inline-block;min-height:0;padding:2px 8px}
.tag{font:600 10.5px var(--mono);padding:1px 6px;border-radius:3px;border:1px solid var(--seam-hi);color:#A9C6FF}
.sdrow .acts{display:flex;gap:4px;grid-row:1/3;grid-column:2}.sdrow .acts button{padding:7px 10px}
.sdrow input{font-size:13.5px;padding:6px 8px}
#sdList .fbar{display:flex;justify-content:flex-end;padding:8px 0 4px;border-top:1px dashed rgba(140,170,220,.12)}
#sdList .fbar>button{font-size:12.5px;padding:7px 11px;color:#FF9AA4;border-color:#5A2A36}
#sdList .fbar.conf{display:block;margin:6px 0 4px;padding:12px 14px;border:1px solid #7A3340;border-radius:6px;background:rgba(122,51,64,.14)}
#sdList .fbar.conf p{margin:0 0 10px;font-size:13.5px}#sdList .fbar.conf p.warn{color:var(--warn)}
#sdList .fbar.conf .row{justify-content:flex-start}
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
.picker{position:fixed;left:0;right:0;bottom:0;max-height:72vh;display:flex;flex-direction:column;background:var(--card);border-top:1px solid var(--accent);border-radius:8px 8px 0 0;box-shadow:0 -10px 40px rgba(0,0,0,.6),0 -1px 14px var(--glow);padding:12px 16px;z-index:40}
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
/* animations */
.atiles{display:grid;grid-template-columns:repeat(auto-fill,minmax(150px,1fr));gap:8px}
.atile{text-align:left;display:flex;flex-direction:column;gap:6px;min-height:88px;padding:11px 12px}
.atile b{font-size:14px;overflow-wrap:anywhere}.atile .m{font:500 11.5px var(--mono);color:var(--muted)}.atile.pri .m{color:var(--accent-fg)}
.adots{display:flex;gap:3px;flex-wrap:wrap}.adots i{height:6px;border-radius:1px;display:block}
.apbar{display:block;height:4px;border-radius:2px;background:rgba(6,18,42,.3);overflow:hidden}.apbar i{display:block;height:4px;background:var(--accent-fg)}
.ed{position:fixed;inset:0;z-index:20;background:var(--bay);overflow:auto;display:flex;flex-direction:column}
.edh{position:sticky;top:0;z-index:2;display:flex;align-items:center;gap:10px;padding:10px 14px;background:var(--panel-lo);border-bottom:1px solid var(--seam)}
.edh h2{margin:0;flex:1}.edh h2::after{display:none}
.edm{width:100%;max-width:1120px;margin:0 auto;padding:14px;display:flex;flex-direction:column;gap:14px;flex:1}
.edgrid{display:grid;gap:14px;align-items:start}
.edprev{display:flex;flex-direction:column;gap:10px}
@media (min-width:900px){.edgrid{grid-template-columns:minmax(0,460px) minmax(0,1fr)}.edcol{order:1}.edprev{order:2;position:sticky;top:64px}}
.edf{position:sticky;bottom:0;display:flex;gap:8px;padding:10px 14px 14px;background:var(--panel-lo);border-top:1px solid var(--seam)}
.edf .pri{flex:1}
@media (min-width:900px){.edf{justify-content:flex-end}.edf .pri{flex:0 0 auto}}
.tl{border:1px solid var(--seam);border-radius:6px;background:var(--panel-lo);padding:10px 12px;display:flex;flex-direction:column;gap:6px}
.tlg{display:grid;grid-template-columns:44px 1fr;gap:6px 8px;align-items:center;font:11px var(--mono);color:var(--muted)}
.lane{position:relative;height:14px;background:var(--well);border-radius:2px}.lane.big{height:64px}
.lane i{position:absolute;top:0;bottom:0;border-radius:2px;display:block;overflow:hidden;white-space:nowrap;font:700 10.5px/14px var(--mono);color:var(--accent-fg);padding:0 4px;box-sizing:border-box;min-width:2px}
.lane svg{position:absolute;inset:0;width:100%;height:100%}
.ph{position:absolute;top:-3px;bottom:-3px;width:2px;background:#fff;box-shadow:0 0 6px rgba(255,255,255,.6);pointer-events:none}
.ruler{position:relative;height:13px;font:10.5px var(--mono);color:var(--muted)}.ruler span{position:absolute;transform:translateX(-50%)}
.dial{display:none}
@media (min-width:900px){.dial{display:flex;align-items:center;gap:14px}}
.blks{display:flex;flex-direction:column;gap:8px}
.blk{border:1px solid;border-radius:6px;padding:10px 10px 12px;display:flex;flex-direction:column;gap:10px}
.blk.k-dome{border-color:rgba(76,141,255,.55);background:rgba(76,141,255,.08)}.blk.k-snd{border-color:rgba(61,220,151,.5);background:rgba(61,220,151,.07)}
.blk.k-time{border-color:rgba(255,181,71,.5);background:rgba(255,181,71,.06)}.blk.k-out{border-color:rgba(183,156,255,.55);background:rgba(183,156,255,.08)}
.blk.live{outline:2px solid var(--ink);outline-offset:1px}.blk.bad{outline:2px solid var(--bad);outline-offset:1px}
.bh{display:flex;align-items:center;gap:10px}.bh b{font:700 14px var(--mono);flex:1}
.bico{width:30px;height:30px;border-radius:5px;display:flex;align-items:center;justify-content:center;flex:none;color:var(--accent-fg)}
.k-dome>.bh>.bico{background:#4C8DFF}.k-snd>.bh>.bico{background:#3DDC97}.k-time>.bh>.bico{background:#FFB547}.k-out>.bh>.bico{background:#B79CFF}
.bm{padding:6px 10px}
.bmenu{display:flex;flex-wrap:wrap;gap:6px}.bmenu button{padding:7px 10px;font-size:12px}
.bf{display:grid;grid-template-columns:minmax(0,1fr) auto;gap:8px;align-items:center}
.bf .lbl{font:700 13px var(--mono);min-width:86px;text-align:right}
.bf select,.bf input[type=number]{width:auto;min-width:90px}
.rbody{margin-left:12px;padding-left:12px;border-left:2px dashed rgba(255,181,71,.45);display:flex;flex-direction:column;gap:8px}
.joint{display:flex;justify-content:center;align-items:center;flex-wrap:wrap;margin:-2px 0}
.joint .seg:disabled{opacity:.35;cursor:not-allowed}.jnote{font-size:11.5px;color:var(--muted);flex-basis:100%;text-align:center;margin-top:3px}
.seg{font:600 11.5px var(--mono);padding:7px 10px;border-radius:0;background:var(--panel-lo);color:var(--muted);box-shadow:none;min-height:34px}
.seg:first-child{border-radius:4px 0 0 4px}.seg:nth-child(2){border-radius:0 4px 4px 0;margin-left:-1px}
.seg.on{background:#24427A;color:var(--ink);border-color:#5A7DB8}
.addb{background:transparent;border-style:dashed;box-shadow:none;color:#A9C6FF;width:100%}
.sheet{position:fixed;left:0;right:0;bottom:0;z-index:30;max-height:86vh;overflow:auto;background:linear-gradient(180deg,var(--panel),var(--panel-lo));border-top:1px solid var(--seam-hi);border-radius:12px 12px 0 0;box-shadow:0 -10px 40px rgba(0,0,0,.6);padding:10px 14px 18px}
@media (min-width:700px){.sheet{left:50%;right:auto;width:640px;transform:translateX(-50%)}}
.shade{position:fixed;inset:0;z-index:25;background:rgba(3,8,18,.6)}
.cat{font:700 12px var(--mono);letter-spacing:.04em;color:var(--muted);margin:10px 0 6px;display:flex;align-items:center;gap:8px}
.cat i{width:8px;height:8px;border-radius:2px;display:block}
.opts{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:6px}
.opt{display:flex;align-items:center;gap:10px;text-align:left;min-height:52px;padding:8px 10px}
.opt span{display:flex;flex-direction:column}.opt small{font:400 12px system-ui,sans-serif;color:var(--muted)}
/* diagnostics */
.rst{display:grid;grid-template-columns:auto minmax(0,1fr);gap:2px 12px;padding:8px 0;border-top:1px solid var(--seam);font-size:13.5px}
.rst:first-child{border-top:0}.rst .t{font:12px var(--mono);color:var(--muted);white-space:nowrap}
.rst b.bad{color:var(--bad)}.rst b.warn{color:var(--warn)}.rst .x{grid-column:2;font-size:12.5px;color:var(--muted);overflow-wrap:anywhere}
.rst code{font:11.5px var(--mono);color:var(--ink)}
.fold{border:0}.fold>summary{list-style:none;padding:0;display:flex;flex-direction:column;gap:6px}
.fold>summary::-webkit-details-marker{display:none}.fold>summary h2{margin:0}
.fold>summary h2::before{content:"\25B8";color:var(--accent);width:10px}.fold[open]>summary h2::before{content:"\25BE"}
.fold[open]>summary .mini{display:none}.fold>summary .mini{margin:0;font:400 13px/1.45 system-ui,-apple-system,"Segoe UI",Roboto,sans-serif}.fold>.fb{margin-top:14px}
.dlog{max-height:420px;overflow:auto;white-space:pre-wrap;overflow-wrap:anywhere;font:11.5px/1.45 var(--mono);background:var(--well);padding:10px;border:1px solid var(--seam);border-radius:4px;margin:8px 0 0}
/* check for updates */
.upd{padding:12px;border:1px solid var(--seam);border-radius:5px;background:var(--well);margin-bottom:12px}
.upd .hst+.note{margin-top:4px}
.updnotes{white-space:pre-line;overflow-wrap:anywhere;max-height:220px;overflow:auto;margin:8px 0;padding:8px 10px;border-left:2px solid var(--seam-hi);font-size:13px;color:var(--muted)}
.upd progress{width:100%;margin-top:8px}
@media (prefers-reduced-motion:reduce){.spin{animation:none;border-top-color:var(--seam-hi);background:var(--accent)}}

/* Tablets and opened foldables: menu on the left, one section at a time (phones keep the single page) */
#pers.rest{opacity:.65;cursor:default}
#side,.sgl{display:none}
@media (min-width:640px) and (min-height:500px){
 body.lay{padding-left:88px}
 body.lay #side{display:flex;flex-direction:column;gap:3px;position:fixed;left:0;top:0;bottom:0;width:88px;z-index:10;overflow-y:auto;background:var(--panel-lo);border-right:1px solid var(--seam);padding:12px 8px}
 .ni{display:flex;flex-direction:column;align-items:center;gap:3px;padding:9px 2px;min-height:56px;border-radius:7px;color:#B8C6DD;text-decoration:none;font:600 10.5px/1.2 var(--mono);text-align:center}
 .ni svg{width:22px;height:22px;flex:none}
 .ni:hover{color:#fff;background:rgba(76,141,255,.08)}
 .ni.on{background:#1C3566;color:#fff}
 .ni:focus-visible,#stopAll:focus-visible,.sgb:focus-visible{outline:2px solid var(--accent);outline-offset:1px}
 .ni .lg,.ni .n,.sbs,#stopAll .lg{display:none}
 #stopAll{display:flex;align-items:center;justify-content:center;margin:auto auto 2px;flex:none;width:58px;height:58px;min-height:0;padding:0;border-radius:50%;border-color:#6A2A36;color:#FFB3BA;background:linear-gradient(180deg,#3A1620,#2A1018)}
 #stopAll:hover{border-color:#A04050}
 body.lay main>[data-sec]:not(.son){display:none!important}
 body.lay main{max-width:1200px;margin:0;grid-template-columns:repeat(auto-fit,minmax(420px,1fr));align-items:start;padding:0 20px 40px}
 body.lay header{max-width:none;margin:0;padding:18px 20px 12px}
 body.lay .wide1{grid-column:1/-1}
 body.lay .sgw{display:grid;grid-template-columns:minmax(150px,210px) minmax(0,1fr);gap:18px;align-items:start}
 body.lay .sgl{display:flex;flex-direction:column;gap:2px;position:sticky;top:12px}
 .sgb{justify-content:flex-start;text-align:left;width:100%;background:none;border-color:transparent;box-shadow:none;color:#B8C6DD;font-weight:600}
 .sgb:hover{background:rgba(76,141,255,.08);color:#fff}
 .sgb.on{background:#172744;color:#fff;border-color:transparent;box-shadow:inset 3px 0 0 var(--accent)}
 #settings.md details:not(.cur){display:none}
 #settings.md details{border:0}
 #settings.md summary{display:none}
 body.lay .fold>summary{pointer-events:none;cursor:default}
 body.lay .fold>summary h2::before{display:none}
}
@media (min-width:820px) and (min-height:500px){
 body.lay{padding-left:236px}
 body.lay #side{width:236px;padding:16px 12px;gap:2px}
 #side header{padding:0 4px 12px;margin:0;flex-direction:column;align-items:flex-start;gap:10px}
 #side .title{flex-direction:column;gap:2px}
 #side h1{font-size:16px}
 #side .logic{margin-left:0}
 .sbs{display:grid;grid-template-columns:auto 1fr;gap:2px 10px;margin:0 2px 12px;padding:9px 11px;background:var(--well);border:1px solid var(--seam);border-radius:5px;font:12.5px var(--mono);color:var(--muted)}
 .sbs b{text-align:right;color:var(--ink);overflow:hidden;text-overflow:ellipsis;white-space:nowrap}
 .sbs b.ok{color:var(--ok)}
 .ni{flex-direction:row;gap:11px;font-size:13.5px;padding:10px 12px;min-height:44px;text-align:left}
 .ni.on{box-shadow:inset 3px 0 0 var(--accent)}
 .ni .sh{display:none}
 .ni .lg{display:inline}
 .ni .n{display:inline;margin-left:auto;color:var(--muted);font-weight:500;font-size:12px}
 .ni.on .n{color:#A9C6FF}
 body.lay main{padding-top:20px}
 #stopAll{width:100%;height:auto;min-height:46px;border-radius:6px;margin-top:auto;gap:8px}
 #stopAll .lg{display:inline}
}
</style></head><body>
<header><div class="title"><h1>AstroCore Pro v2</h1><span class="ver" id="ver"></span></div><div class="logic" id="logic" title="Logic display: twinkles in personality mode, pings while watching for motion" aria-hidden="true"></div></header>
<nav id="side" aria-label="Sections">
 <div id="sbBrand"></div>
 <div class="sbs" aria-label="Droid status"><span>Battery</span><b id="sbBat">–</b><span>Mode</span><b id="sbMode">–</b><span>Volume</span><b id="sbVol">–</b><span>Home Wi-Fi</span><b id="sbWifi">–</b></div>
 <a class="ni" href="#remote" data-s="remote" title="Remote"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true"><rect x="2" y="7" width="20" height="12" rx="4"/><path d="M7 11v4M5 13h4M15 12h.01M18 14h.01"/></svg><span class="lg">Remote</span><span class="sh">Remote</span></a>
 <a class="ni" href="#anim" data-s="anim" title="Animations"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true"><rect x="3" y="3" width="7" height="7" rx="1"/><rect x="14" y="3" width="7" height="7" rx="1"/><rect x="3" y="14" width="7" height="7" rx="1"/><path d="M14 17.5h7M17.5 14v7"/></svg><span class="lg">Animations</span><span class="sh">Animate</span><span class="n" id="nA"></span></a>
 <a class="ni" href="#fav" data-s="fav" title="Favorites"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true"><path d="M12 3l2.8 5.7 6.2.9-4.5 4.4 1 6.2L12 17.3 6.5 20.2l1-6.2L3 9.6l6.2-.9z"/></svg><span class="lg">Favorites</span><span class="sh">Favorites</span><span class="n" id="nF"></span></a>
 <a class="ni" href="#sounds" data-s="sounds" title="Sound files"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true"><path d="M9 18V5l12-2v13"/><circle cx="6" cy="18" r="3"/><circle cx="18" cy="16" r="3"/></svg><span class="lg">Sound files</span><span class="sh">Sounds</span><span class="n" id="nS"></span></a>
 <a class="ni" href="#wifi" data-s="wifi" title="Home Wi-Fi"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true"><path d="M2 9a15 15 0 0 1 20 0M5 12.5a10 10 0 0 1 14 0M8.5 16a5 5 0 0 1 7 0M12 19.5h.01"/></svg><span class="lg">Home Wi-Fi</span><span class="sh">Wi-Fi</span></a>
 <a class="ni" href="#settings" data-s="settings" title="Settings"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true"><path d="M4 6h10M18 6h2M4 12h4M12 12h8M4 18h12"/><circle cx="16" cy="6" r="2"/><circle cx="10" cy="12" r="2"/><circle cx="18" cy="18" r="2"/></svg><span class="lg">Settings</span><span class="sh">Settings</span></a>
 <a class="ni" href="#diag" data-s="diag" title="Diagnostics"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true"><path d="M3 12h4l3-8 4 16 3-8h4"/></svg><span class="lg">Diagnostics</span><span class="sh">Diagnose</span></a>
 <a class="ni" href="#fw" data-s="fw" title="Firmware"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true"><rect x="6" y="6" width="12" height="12" rx="1"/><path d="M9 2v4M15 2v4M9 18v4M15 18v4M2 9h4M2 15h4M18 9h4M18 15h4"/></svg><span class="lg">Firmware</span><span class="sh">Firmware</span></a>
 <button id="stopAll" onclick="stopAll()" aria-label="Stop everything" title="Stop sound, animations and the dome, and turn off personality and motion sensor modes"><svg width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true"><rect x="6" y="6" width="12" height="12" rx="1"/></svg><span class="lg">Stop everything</span></button>
</nav>
<main>
<section class="card" data-sec="remote"><h2>Status</h2>
 <div class="stats">
  <div class="stat"><div class="k">Battery</div><div class="v" id="vin">–</div></div>
  <div class="stat"><div class="k">Mode</div><div class="v" id="mode">–</div></div>
  <div class="stat"><div class="k">Dome</div><div class="v" id="dome">–</div></div>
  <div class="stat"><div class="k">Volume</div><div class="v" id="vol">–</div></div>
 </div>
 <div class="nowr">
  <div><span class="k">Sound</span><span class="v idle" id="nowSnd">–</span></div>
  <div><span class="k">Animation</span><span class="v idle" id="nowAnim">–</span></div>
 </div>
 <div class="row" style="margin-top:10px" id="chips"></div>
 <div style="margin-top:12px;display:grid;gap:6px">
  <div class="rc"><span>CH3</span><div class="bar"><i id="b3"></i></div><span id="c3">–</span></div>
  <div class="rc"><span>CH4</span><div class="bar"><i id="b4"></i></div><span id="c4">–</span></div>
  <div class="rc"><span>CH5</span><div class="bar"><i id="b5"></i></div><span id="c5">–</span></div>
 </div>
</section>

<section class="card" data-sec="remote"><h2>Remote</h2>
 <div class="dome2">
  <div class="spinsl">
   <div class="slab" aria-hidden="true"><span>◀ Left</span><b id="spinOut">Stopped</b><span>Right ▶</span></div>
   <input type="range" id="spinSl" min="-100" max="100" step="1" value="0" aria-label="Turn the dome: slide left or right, further is faster. Springs back and stops when you let go" aria-valuetext="Stopped">
   <div class="dpos pos" aria-hidden="true"><s id="dposC"></s><i id="dposI"></i></div>
   <div class="cap pos" id="dposT"></div>
  </div>
  <div class="side">
   <button onclick="cmd('center')" class="pos">Center</button>
   <button onclick="cmd('randmove')" class="rnd" title="Move the dome to a random spot at a random speed">Random move</button>
  </div>
 </div>
 <p class="note pos" style="margin:6px 0 12px">Slide to turn the dome: the further from the middle, the faster. Let go and it stops where it is. <b>Center</b> brings it back to the middle; <b>Random move</b> sends it to a random spot.</p>
 <p class="note cr" style="margin:6px 0 12px" hidden>Slide to spin the dome: the further from the middle, the faster, up to the spin speed in Settings. Let go and it springs back and the dome stops.</p>
 <div class="row">
  <button id="pers" onclick="persTap()">Personality mode</button>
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

<section class="card" id="animCard" data-sec="remote anim">
 <div class="row" style="justify-content:space-between"><h2 style="margin:0">Animations</h2><button id="animEditBtn" onclick="animEditToggle()">Edit</button></div>
 <div id="animTiles" class="atiles" style="margin-top:12px"></div>
 <div class="row" style="margin-top:10px"><button class="pri" style="flex:1" onclick="edOpen(-1)">+ New animation</button></div>
 <p class="note" id="animNote" style="margin:10px 0 0">Tap one to play it on the droid; tap again to stop. Animations marked <b>in personality</b> also play now and then in personality mode.</p>
</section>

<div class="ed" id="ed" hidden role="dialog" aria-label="Edit animation">
 <div class="edh"><button onclick="edBack()" aria-label="Back to animations">‹ Back</button><h2 id="edTitle">Edit animation</h2><span class="note" id="edState" style="margin:0"></span></div>
 <div class="edm">
  <label class="note" style="display:flex;flex-direction:column;gap:6px;margin:0">Name<input id="edName" maxlength="32" oninput="edNameIn(this.value)"></label>
  <div class="edgrid">
   <div class="edprev">
    <div class="tl" id="edTl"></div>
    <div class="row" style="flex-wrap:nowrap"><input type="range" id="edScrub" min="0" max="1000" value="0" aria-label="Preview position" oninput="edScrubIn(this.value)" style="flex:1"><span class="note" id="edScrubT" style="margin:0;min-width:84px;text-align:right">0.0 s</span></div>
    <div class="dial" id="edDial"></div>
    <p class="note" style="margin:0">The timeline is worked out from the blocks: sound lengths are estimated from file sizes, and real moves depend on your servo. Drag the slider to see which blocks are running when.</p>
   </div>
   <div class="edcol">
    <div class="blks" id="edBlocks"></div>
    <button class="addb" style="margin-top:8px" onclick="sheetOpen(0)">+ Add block</button>
    <label class="row" style="flex-wrap:nowrap;margin-top:14px;font-size:14px"><input type="checkbox" id="edPers" onchange="edPersIn(this.checked)">Also play now and then in personality mode</label>
    <button id="edDel" onclick="edDelete()" style="margin-top:12px;color:#FF8A92;border-color:#5A2A36;background:transparent;box-shadow:none">Delete animation</button>
   </div>
  </div>
 </div>
 <div class="edf"><button class="pri" onclick="edPlay()">▶ Play on droid</button><button onclick="edDone()">Done</button></div>
</div>
<div class="shade" id="shade" hidden onclick="sheetClose()"></div>
<div class="sheet" id="sheet" hidden role="dialog" aria-label="Add a block">
 <div class="row" style="justify-content:space-between"><h2 style="margin:0">Add a block</h2><button onclick="sheetClose()">Close</button></div>
 <div id="sheetBody"></div>
</div>

<section class="card" id="favCard" data-sec="remote fav">
 <div class="row" style="justify-content:space-between"><h2 style="margin:0">Favorite sounds</h2><button id="favEditBtn" onclick="favEdit()">Edit</button></div>
 <div id="favView" style="margin-top:10px"></div>
 <div id="favEditor" hidden style="margin-top:6px">
  <p class="note" style="margin:0 0 4px">Name each favorite and choose its sound file. ▶ previews it. The list is saved on the SD card as favorites.txt.</p>
  <div id="favRows"></div>
  <div class="row" style="margin-top:10px"><button onclick="favAdd()">+ Add favorite</button><span style="flex:1"></span><button onclick="favCancel()">Cancel</button><button class="pri" onclick="favSave()">Save favorites</button></div>
 </div>
</section>
<section class="card" id="sdCard" data-sec="sounds">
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
  <p class="note" style="margin:10px 0">Personality mode and <b>Random sound</b> pick from every MP3 here, in any folder. Tap <b>Plays at random</b> on a file to leave it out. <b>Upload a folder</b> keeps its sub-folders, so a whole sound library goes on in one go.</p>
  <input type="search" id="sdQ" placeholder="Search files" oninput="sdRender()" style="margin-bottom:6px">
  <div id="sdList"></div>
 </div>
</section>

<div class="picker" id="picker" hidden role="dialog" aria-label="Choose a sound file">
 <div class="row"><input id="pq" type="search" placeholder="Search sound files" oninput="renderPicker()"><button onclick="closePicker()">Close</button></div>
 <div id="plist"></div>
</div>

<section class="card pos" id="calCard" data-sec="settings"><h2>Dome calibration</h2>
 <p class="note" style="margin:0 0 8px">Drag to move the dome (this turns personality mode off). When it points where you want, save that spot as an endpoint or the center.</p>
 <div class="row"><input type="range" id="deg" min="0" max="360" value="135" oninput="degOut.textContent=this.value+'°';jog(this.value)" style="flex:1;min-width:200px"><b id="degOut" style="width:52px;text-align:right">135°</b></div>
 <div class="row" style="margin-top:10px">
  <button onclick="nudge(-5)">−5°</button><button onclick="nudge(-1)">−1°</button><button onclick="nudge(1)">+1°</button><button onclick="nudge(5)">+5°</button>
 </div>
 <div class="row" style="margin-top:10px">
  <button onclick="setHere('leftEndDeg')">Save as left endpoint</button>
  <button onclick="setHere('centerDeg')">Save as center</button>
  <button onclick="setHere('rightEndDeg')">Save as right endpoint</button>
 </div>
</section>

<section class="card cr" id="crCard" data-sec="settings" hidden><h2>Dome test (continuous rotation)</h2>
 <p class="note" style="margin:0 0 8px">Each spin runs for 2 seconds at the speed below (this turns personality mode off). Use <b>Hold stop pulse</b> to set the stop pulse: adjust it in Settings until the dome doesn't creep.</p>
 <div class="row"><span class="note">Speed</span><input type="range" id="spd" min="5" max="100" value="40" oninput="spdOut.textContent=this.value+'%'" style="flex:1;min-width:160px"><b id="spdOut" style="width:52px;text-align:right">40%</b></div>
 <div class="row" style="margin-top:10px">
  <button onclick="spin(-1)">◀ Spin left</button><button onclick="spin(0)">Stop</button><button onclick="spin(1)">Spin right ▶</button>
  <button onclick="post('/api/cmd',{c:'spin',n:0,ms:10000});toast('Holding stop pulse for 10 s')">Hold stop pulse (10 s)</button>
 </div>
</section>

<section class="card" id="homeCard" data-sec="wifi"><h2>Home Wi-Fi</h2>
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

<section class="card wide1" data-sec="settings"><h2>Settings</h2>
 <p class="note" style="margin:0 0 6px">Changes take effect and are saved as soon as you make them. Wi-Fi name and password changes apply after a restart.</p>
 <div class="sgw"><div class="sgl" id="sgl" aria-label="Setting groups"></div><div id="settings">Loading…</div></div>
 <div class="row" style="margin-top:12px">
  <button onclick="wizOpen()">Run first-run setup</button>
  <a class="btn" href="/settings.txt">Download settings file</a>
  <button onclick="defaults()">Restore defaults</button>
 </div>
</section>

<section class="card" id="diagCard" data-sec="diag"><details class="fold" id="dgDet" ontoggle="dgFold(this.open)">
 <summary><h2>Diagnostics</h2><p class="note mini" id="dgMini">Loading…</p></summary>
 <div class="fb">
 <p class="note" id="dgSum" style="margin:0 0 8px">Loading…</p>
 <div id="dgRst"></div>
 <div class="row" style="margin-top:10px"><button onclick="dgLoad()">Refresh</button><button onclick="dgDownload()">Download log</button><button onclick="dgCopy()">Copy log</button><button onclick="dgClear()">Clear history</button></div>
 <details id="dgLogBox" style="margin-top:10px"><summary>Log</summary><pre class="dlog" id="dgLog"></pre></details>
 <p class="note" style="margin:10px 0 0">The board keeps its log through restarts (but not through switching the power off), so after an unexpected restart the lines before it are still here. Times are worked out from this device's clock. To report a problem, use <b>Download log</b> and send the file.</p>
 </div>
</details></section>

<section class="card" data-sec="fw"><h2>Firmware</h2>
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
<div id="wiz" class="wiz" hidden role="dialog" aria-modal="true" aria-labelledby="wizT">
 <div class="wizIn">
  <div class="wizTop"><div class="wizDots" id="wizDots" aria-hidden="true"></div><span class="note" id="wizN"></span><button class="wizSkip" id="wizSkip" onclick="wizSkip()">Skip setup</button></div>
  <h2 id="wizT" tabindex="-1"></h2>
  <div class="wizBody" id="wizBody"></div>
  <div class="wizNav"><button id="wizBack" onclick="wizGo(-1)">Back</button><button class="pri" id="wizNext" onclick="wizGo(1)">Next</button></div>
 </div>
</div>
<div id="toast" role="status"></div>
<script>
let S={},schema=[],jogT=0;
const $=id=>document.getElementById(id);
function toast(t){const e=$('toast');e.textContent=t;e.classList.add('show');clearTimeout(e._t);e._t=setTimeout(()=>e.classList.remove('show'),1800)}
function confirmBox(t){return window.confirm?confirm(t):true}
async function post(url,data){const r=await fetch(url,{method:'POST',body:new URLSearchParams(data||{})});return r.json().catch(()=>({ok:r.ok}))}
async function cmd(c,n){const r=await post('/api/cmd',{c,n:n==null?0:n});if(!r.ok)toast('Command failed');poll()}
function spin(d){cmd('spin',d*+$('spd').value)}

// Positional servos: a small gauge under the slider shows where the dome is (left to right as you see it)
function domeGauge(s){
 if(s.servoType===2||s.dome==null)return;
 const st=s.servoType,trav=st===0?180:st===3?360:270,ctr=sv('centerDeg',trav/2),rs=sv('rightEndDeg',trav)>=sv('leftEndDeg',0)?1:-1;
 const x=d=>(rs>0?d/trav:1-d/trav)*100;
 $('dposI').style.left=x(s.dome).toFixed(1)+'%';$('dposC').style.left=x(ctr).toFixed(1)+'%';
 $('dposT').textContent='Dome at '+Math.round(s.dome)+'° (0–'+trav+'°)';
 if(!spinPct())spinShow();
}
// ---- the dome slider (every servo type). Speed follows how far it is from the middle; it springs back on release ----
let spinV=0,spinT=0,spinLast=0;
function spinPct(){const v=+$('spinSl').value;return Math.abs(v)<8?0:v}     // a small dead zone around the middle
function spinShow(){const v=spinPct(),o=$('spinOut'),t=v?(v<0?'Left ':'Right ')+Math.abs(v)+'%':'Stopped'+(S.servoType!==2&&S.dome!=null?' · '+Math.round(S.dome)+'°':'');o.textContent=t;$('spinSl').setAttribute('aria-valuetext',t);$('spinSl').parentNode.classList.toggle('on',!!v)}
function spinSend(force){const v=spinPct(),now=Date.now();if(!force&&v===spinV&&now-spinLast<200)return;if(!force&&v!==0&&now-spinLast<80)return;spinV=v;spinLast=now;post('/api/cmd',{c:'spinhold',n:v})}
function spinMove(){spinShow();spinSend(false);if(!spinT)spinT=setInterval(()=>{if(spinPct())spinSend(true)},250)}
function spinEnd(){clearInterval(spinT);spinT=0;const sl=$('spinSl');
 // glide back to the middle so it's clear the dome is stopping
 const from=+sl.value,t0=Date.now();(function step(){const k=Math.min(1,(Date.now()-t0)/160);sl.value=Math.round(from*(1-k));spinShow();if(k<1)requestAnimationFrame(step)})();
 spinV=0;spinLast=Date.now();post('/api/cmd',{c:'spinhold',n:0})}
(function(){const sl=$('spinSl');
 sl.addEventListener('input',spinMove);
 ['pointerup','pointercancel','touchend','touchcancel','mouseup','change','blur'].forEach(t=>sl.addEventListener(t,()=>{if(spinT||spinPct()||spinV)spinEnd()}));
 sl.addEventListener('keyup',e=>{if(e.key==='Escape'||e.key===' '){spinEnd()}});
})();

// switching apps or tabs mid-slide stops the dome straight away
window.addEventListener('blur',()=>{if(spinT||spinV)spinEnd()});
document.addEventListener('visibilitychange',()=>{if(document.hidden&&(spinT||spinV))spinEnd()});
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
let sd=null,sdOpen={},sdDel=null,sdDelT=0,sdRen=null,sdRmd=null;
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
 $('sdTools').hidden=false;navN('nS',sd.files.length);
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
 if(settingVal('motionWakeSound')==1&&settingVal('motionWakeSoundFile').toLowerCase()===p.toLowerCase())t.push('Wake sound');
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
   (fs.length?fs.map(sdRow).join(''):'<p class="note">No MP3 files here yet.</p>')+(d==='/'?'':sdFolderBar(d))+'</details>';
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
  <div class="meta">${fmtB(f.s)}${sdUses(p).map(t=>`<span class="tag">${t}</span>`).join('')}${sdRnd(f)}</div></div>`;
}
// Random play (personality mode, Random sound, CH3 single click) picks from every folder; a file can be left out.
function sdRnd(f){
 const sys=sdUses(f.p).some(t=>t!=='Favorite');
 if(sys)return '<span class="rtg off" title="The startup, mode-change and wake sounds are never played at random">Never random</span>';
 return `<button class="rtg ${f.x?'off':''}" aria-pressed="${!f.x}" data-p="${esc(f.p)}" onclick="sdRandom(this.dataset.p,${f.x?1:0})" title="${f.x?'Left out of personality mode and Random sound. Tap to put it back':'Personality mode and Random sound can pick this. Tap to leave it out'}">${f.x?'Left out of random':'Plays at random'}</button>`;
}
async function sdRandom(p,on){
 const r=await post('/api/sd/random',{path:p,on:on});
 if(!r.ok){toast(r.error||'Could not change it');return}
 const f=sd.files.find(x=>x.p===p);if(f){if(on)delete f.x;else f.x=1}
 toast(on?base(p)+' can play at random again':base(p)+' left out of random play');sdRender();poll();
}
// Deleting a folder: a button at the bottom of the open folder, then a confirmation that says what goes with it
function sdFolderBar(d){
 const ed=esc(d);
 if(sdRmd!==d)return `<div class="fbar"><button data-d="${ed}" onclick="sdRmd=this.dataset.d;sdRender()">Delete folder</button></div>`;
 const pre=d.toLowerCase()+'/',inF=p=>p.toLowerCase().startsWith(pre);
 const n=sd.files.filter(f=>inF(f.p)).length,subs=sd.dirs.filter(x=>inF(x)).length;
 const w=[];
 if(inF(settingVal('startupSoundFile')))w.push('the startup sound');
 if(inF(settingVal('modeSoundFile')))w.push('the mode-change sound');
 if(settingVal('motionWakeSound')==1&&inF(settingVal('motionWakeSoundFile')))w.push('the motion wake sound');
 const fv=favs.filter(f=>inF(f.path)).length;if(fv)w.push(fv+' favorite'+(fv===1?'':'s'));
 if(d.toLowerCase()==='/animations')w.push('your animations');
 const what=(n?n+' MP3 file'+(n===1?'':'s'):'no MP3 files')+(subs?' and '+subs+' folder'+(subs===1?'':'s'):'');
 return `<div class="fbar conf" role="alertdialog" aria-labelledby="rmdT"><p id="rmdT">Delete the folder <b>${esc(dirLabel(d))}</b> and everything in it (${what}, plus any other files)? This can't be undone.</p>`+
  (w.length?`<p class="warn">It holds ${w.join(', ')}. After deleting, ${w.length===1&&!/favorites|animations/.test(w[0])?'that':'those'} will stop working.</p>`:'')+
  `<div class="row"><button class="danger" id="rmdGo" data-d="${ed}" onclick="sdRmdir(this.dataset.d)">Delete folder</button><button onclick="sdRmd=null;sdRender()">Cancel</button></div></div>`;
}
async function sdRmdir(d){
 const b=$('rmdGo');if(b){b.disabled=true;b.textContent='Deleting…'}
 const r=await post('/api/sd/rmdir',{path:d});
 sdRmd=null;
 if(r.ok){toast('Deleted the folder '+dirLabel(d));delete sdOpen[d];if($('upDir').value===d)$('upDir').value='/';sdAfterChange()}else{toast(r.error||'Could not delete the folder');sdAfterChange()}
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
async function loadFavs(){try{favs=await (await fetch('/api/favorites')).json()}catch(e){favs=[]}renderFavs();navN('nF',favs.length);if(sd)sdRender()}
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
// ---- logic display: twinkles in personality mode, pings while watching for motion, steady pattern otherwise ----
// Watching: a pulse starts at the two center lights and ripples out to both edges, then rests with a faint blink.
// When motion wakes the droid, a quick white flash, then the twinkle.
const leds=(()=>{const l=$('logic');l.innerHTML='<i></i>'.repeat(20);return [...l.children]})();
const calm=matchMedia('(prefers-reduced-motion: reduce)').matches;
let lgT=0,lgWatch=false,lgFlash=0;
setInterval(()=>{
 lgT++;
 const on=!!S.personality,alive=!!S.fw&&!S.down,watch=alive&&!on&&!!S.motionInput&&!!S.motionMode;
 if(lgWatch&&on&&S.motionLeft>=0)lgFlash=lgT+5;
 lgWatch=watch;
 if(!watch&&lgT%2&&lgT>lgFlash)return; // twinkle and the steady pattern keep their 180 ms pace
 const c=lgT%22;
 leds.forEach((l,i)=>{const top=i<10,x=i%10,d=x<5?4-x:x-5;let k='';
  if(alive&&on&&lgT<lgFlash&&!calm)k=lgT%2?'w':'b';
  else if(alive&&on){if(calm)k=(i*7)%5<2?(top?'b':'r'):'';else{const r=Math.random();k=r<.24?(top?'b':'r'):r<.38?(top?'w':'b'):''}}
  else if(watch){if(calm)k=d===0?'b':'';else if(c>9)k=d===0&&c%6<3?'f':'';else k=d===c?'b':d===c-1?'d':''}
  else if(alive)k=(i%6===0)?'d':'';
  l.className=k});
},90);
function bar(id,v){const e=$(id);if(v<0){e.style.opacity=.25;e.style.left='50%'}else{e.style.opacity=1;e.style.left=Math.max(0,Math.min(100,(v-1000)/10))+'%'}}
// While the board checks or downloads an update, the page asks for status only every 5 s: each request costs the
// board memory, and the secure connection to GitHub needs all it can get.
var pollFullAt=0;
function updBusy(){return typeof U==='object'&&(U.state==='checking'||U.state==='installing')}
// Sound and animation sit in their own fixed one-line boxes, so the Status card doesn't change height as they start and stop
function nowBox(id,on,txt,tip){const e=$(id);e.className='v '+(on?'on':'idle');e.innerHTML=on?'<span>'+esc(txt)+'</span>':esc(txt);e.title=tip}
async function poll(){
 if(updBusy()&&Date.now()-pollFullAt<5000)return;
 pollFullAt=Date.now();
 try{
  const s=await (await fetch('/api/status')).json();S=s;S.down=false;
  $('ver').textContent='firmware '+s.fw;
  nameShow(s.name);
  $('vin').textContent=s.vin<4.5?'USB':s.vin.toFixed(1)+' V';
  $('mode').textContent=s.personality?(s.motionLeft>=0?'Motion':'Personality'):(s.motionInput&&s.motionMode?'Watching':'Manual');
  domeGauge(s);
  $('dome').textContent=s.servoType===2?(s.spin===0?'Stopped':(s.spin>0?'Right ':'Left ')+Math.abs(s.spin)+'%'):s.dome.toFixed(0)+'°';
  $('vol').textContent=s.muted?'Muted':s.volLevel+' / 10';
  sideStat(s);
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
  c.push(s.sd?`<span class="chip ok">${s.tracks} random sounds</span>`:'<span class="chip bad">No SD card</span>');
  if(s.lowBatt)c.push('<span class="chip bad">Low battery</span>');
  nowBox('nowSnd',s.playing,s.playing?(s.now?s.now.replace(/^.*\//,'').replace(/\.mp3$/i,''):s.lastTrack?'#'+s.lastTrack:'Playing'):'Quiet',s.now||'');
  nowBox('nowAnim',!!s.anim,s.anim||'None',s.anim||'');
  if(favSd!==s.sd){favSd=s.sd;renderFavs()}
  markPlaying(s.now);
  if(s.audioErr)c.push(`<span class="chip warn">${s.audioErr}</span>`);
  c.push(`<span class="chip">${s.clients} connected</span>`);
  if(s.homeState==='connected')c.push(`<span class="chip ok">Home Wi-Fi ${esc(s.homeIp)}</span>`);
  else if(s.homeState==='connecting')c.push(`<span class="chip">Joining ${esc(s.homeSsid)}…</span>`);
  else if(s.homeState==='trying')c.push(`<span class="chip">Trying ${esc(s.trySsid)}…</span>`);
  else if(s.homeState==='failed')c.push(`<span class="chip warn">Home Wi-Fi not found</span>`);
  if(s.quietOn&&s.quiet===1)c.push(`<span class="chip">Quiet hours${s.quietMode?' (low volume)':''} until ${hourLbl(s.quietUntil)}</span>`);
  else if(s.quietOn&&s.quiet===-1)c.push('<span class="chip warn" title="Open this page from a phone, or join home Wi-Fi, so the droid knows the time">Quiet hours: time not known yet</span>');
  if(DG&&DG.restarts&&DG.restarts[0]&&dgBad(DG.restarts[0].code))c.push(`<a class="chip warn" href="#diagCard" onclick="$('dgDet').open=true" style="text-decoration:none">Unexpected restart: ${esc(DG.restarts[0].reason)}</a>`);
  animStatus(s);
  homeBox(s);
  $('chips').innerHTML=c.join('');
  if(!wizAsked&&s.setupDone===false){wizAsked=true;wizOpen()}
  if(W)wizLive(s);
 }catch(e){S.down=true;$('chips').innerHTML='<span class="chip bad">Board not responding</span>'}
}
// ---- animations: blocks on the page, /animations/*.txt on the SD card, played by the board ----
const AK={sound:'snd',random:'snd',stop:'snd',volume:'snd',move:'dome',center:'dome',randommove:'dome',spin:'dome',wait:'time',repeat:'time',out:'out'};
const ACOL={dome:'#4C8DFF',snd:'#3DDC97',time:'#FFB547',out:'#B79CFF'};
const ANAME={sound:'Play sound',random:'Random sound',stop:'Stop sound',volume:'Volume',move:'Move dome',center:'Center dome',randommove:'Random move',spin:'Spin',wait:'Wait',repeat:'Repeat',out:'Move output'};
const SV='<svg width="16" height="16" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2.4" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true">';
const AI={spk:SV+'<path d="M4 9v6h4l5 4V5L8 9H4z"/><path d="M16 9a4 4 0 0 1 0 6"/></svg>',
 shuf:SV+'<path d="M16 3h5v5M4 20 21 3M21 16v5h-5M15 15l6 6M4 4l5 5"/></svg>',
 sq:SV+'<rect x="6" y="6" width="12" height="12" rx="1"/></svg>',
 vol:SV+'<path d="M4 9v6h4l5 4V5L8 9H4z"/><path d="M16 8a6 6 0 0 1 0 8M19 5a10 10 0 0 1 0 14"/></svg>',
 dome:SV+'<path d="M4 16a8 8 0 0 1 16 0"/><path d="M12 16l-4-5"/></svg>',
 ctr:SV+'<path d="M4 16a8 8 0 0 1 16 0"/><path d="M12 16V8"/></svg>',
 spin:SV+'<path d="M21 12a9 9 0 1 1-3-6.7L21 8"/><path d="M21 3v5h-5"/></svg>',
 clk:SV+'<circle cx="12" cy="13" r="8"/><path d="M12 9v4l2 2M10 2h4"/></svg>',
 rep:SV+'<path d="M17 2l3 3-3 3"/><path d="M4 11V9a4 4 0 0 1 4-4h12"/><path d="M7 22l-3-3 3-3"/><path d="M20 13v2a4 4 0 0 1-4 4H4"/></svg>',
 out:SV+'<rect x="4" y="9" width="16" height="10" rx="2"/><path d="M12 9V3M9 6l3-3 3 3"/></svg>'};
const AICO={sound:AI.spk,random:AI.shuf,stop:AI.sq,volume:AI.vol,move:AI.dome,center:AI.ctr,randommove:AI.shuf,spin:AI.spin,wait:AI.clk,repeat:AI.rep,out:AI.out};
let anims=null,animEdit=false,animPlayKey='',ed=null,edSeq=1,edMenuId=0,sheetTo=0,edT=-1;
const fmtS=x=>String(Math.round(x*100)/100);
function sv(k,d){const x=schema.find(e=>e.key===k);return x&&x.value!==undefined&&x.value!==''?+x.value:d}

function animParse(text){
 const a={name:'Animation',pers:false,blocks:[]},stack=[a.blocks];
 String(text).split('\n').forEach(raw=>{
  let l=raw.replace(/\t/g,' ').trim();if(!l||l[0]==='#')return;
  const eq=l.indexOf('=');
  if(eq>0&&stack.length===1&&!a.blocks.length){const k=l.slice(0,eq).trim(),v=l.slice(eq+1).trim();
   if(k==='name'){a.name=v;return}if(k==='personality'){a.pers=v==='1'||v==='yes'||v==='true';return}}
  let w=false;if(l[0]==='&'){w=true;l=l.slice(1).trim()}
  const p=l.split(/ +/),c=p[0].toLowerCase(),b={id:edSeq++,t:c,w:w};
  if(c==='end'){if(stack.length>1)stack.pop();return}
  if(c==='sound')b.path=l.indexOf(' ')>0?l.slice(l.indexOf(' ')+1).trim():'';
  else if(c==='move'){b.deg=+p[1]||0;b.speed=p[2]||'medium'}
  else if(c==='center')b.speed=p[1]||'medium';
  else if(c==='spin'){b.pct=+p[1]||0;b.sec=+p[2]||1}
  else if(c==='wait')b.sec=+p[1]||1;
  else if(c==='volume')b.n=+p[1]||6;
  else if(c==='out'){b.n=+p[1]===3?3:2;b.deg=p[2]!==undefined?+p[2]:90}
  else if(c==='repeat'){b.n=+p[1]||2;b.body=[]}
  else if(['random','stop','randommove'].indexOf(c)<0)return;
  stack[stack.length-1].push(b);if(c==='repeat')stack.push(b.body);
 });
 return a;
}
function animText(a){
 const L=['name = '+a.name.replace(/[\r\n]+/g,' ').trim(),'personality = '+(a.pers?1:0)];
 const put=(bs,ind)=>bs.forEach((b,i)=>{let s=b.t;
  if(b.t==='sound')s+=' '+b.path;else if(b.t==='move')s+=' '+Math.round(b.deg)+' '+b.speed;else if(b.t==='center')s+=' '+b.speed;
  else if(b.t==='spin')s+=' '+Math.round(b.pct)+' '+fmtS(b.sec);else if(b.t==='wait')s+=' '+fmtS(b.sec);else if(b.t==='volume')s+=' '+b.n;
  else if(b.t==='out')s+=' '+b.n+' '+Math.round(b.deg);else if(b.t==='repeat')s+=' '+b.n;
  L.push(ind+(b.w&&i>0?'& ':'')+s);if(b.t==='repeat'){put(b.body,ind+'  ');L.push(ind+'end')}});
 put(a.blocks,'');return L.join('\n')+'\n';
}
function sndLen(p){const f=sd&&sd.files?sd.files.find(x=>x.p===p):null;return f&&f.s?Math.max(.3,Math.min(120,f.s*8/128000)):1.5}
// Works out when each block runs, the way the board plays them.
function animSim(a){
 const st=sv('servoType',1),cont=st===2,trav=st===0?180:st===3?360:270,ctr=sv('centerDeg',trav/2),rs=sv('rightEndDeg',trav)>=sv('leftEndDeg',0)?1:-1;
 const vmax=sv('maxVelDps',60),acc=sv('accelDps2',180),ramp=sv('crRampMs',600)/1000,spd={slow:.35,medium:.65,fast:1};
 const steps=[];const flat=(bs,fw)=>bs.forEach((b,i)=>{const w=(i>0&&b.w)||(i===0&&fw);if(b.t==='repeat'){for(let k=0;k<b.n;k++)flat(b.body,k===0&&w)}else steps.push({b:b,w:w})});
 flat(a.blocks,false);
 {let gd=false;steps.forEach(x=>{const d=DOME_T[x.b.t];if(x.w&&d&&gd)x.w=false;gd=x.w?(gd||d):d})}   // the dome does one move at a time (as the firmware)
 const segs=[{t0:0,t1:0,from:ctr,to:ctr}];
 const angAt=t=>{let g=segs[0];for(const x of segs)if(x.t0<=t)g=x;if(t>=g.t1)return g.to;const u=(t-g.t0)/(g.t1-g.t0),e=u<.5?2*u*u:1-2*(1-u)*(1-u);return g.from+(g.to-g.from)*e};
 const trapT=(d,f)=>{const v=Math.max(5,vmax*f),A=Math.max(20,acc*(0.5+0.6*f));if(d<=0)return 0;return d<v*v/A?2*Math.sqrt(d/A):d/v+v/A};
 const res=[];let ps=0,pe=0,de=0;
 steps.forEach((x,i)=>{const b=x.b;let s=i===0?0:(x.w?ps:pe);if(DOME_T[b.t])s=Math.max(s,de);let d=0;
  if(b.t==='sound')d=b.path?sndLen(b.path):0;else if(b.t==='random')d=1.5;else if(b.t==='wait')d=b.sec;else if(b.t==='out')d=.5;
  else if(b.t==='spin')d=cont?b.sec+ramp*Math.abs(b.pct)/100:0;
  else if(b.t==='move'||b.t==='center'||b.t==='randommove'){
   if(!cont){const from=angAt(s),r=sv('persRangeDeg',55);
    const to=b.t==='center'?ctr:b.t==='move'?Math.max(0,Math.min(trav,ctr+rs*b.deg)):Math.max(0,Math.min(trav,from>ctr?ctr-r*.6:ctr+r*.6));
    d=trapT(Math.abs(to-from),b.t==='randommove'?.7:(spd[b.speed]||.65));segs.push({t0:s,t1:s+d,from:from,to:to})}
   else if(b.t==='randommove')d=1.5+ramp}
  if(DOME_T[b.t])de=s+d;
  res.push({b:b,s:s,e:s+d});ps=s;pe=s+d});
 const end=res.length?res[res.length-1].e:0;
 return {steps:res,end:end,total:Math.max(.5,end,...res.map(r=>r.e)),angAt:angAt,cont:cont,ctr:ctr,trav:trav,rs:rs};
}
function animCount(bs){let n=0;bs.forEach(b=>{n+=b.t==='repeat'?b.n*animCount(b.body):1});return n}
function animBlocks(bs){let n=0;bs.forEach(b=>{n+=1+(b.body?animBlocks(b.body):0)});return n}

// ---- card ----
async function animsLoad(){
 try{const r=await (await fetch('/api/anims')).json();anims=r.map(x=>{const a=animParse(x.t);a.f=x.f;return a})}catch(e){anims=null}
 navN('nA',anims&&anims.length)
 animPlayKey='';animsRender();
}
function animEditToggle(){animEdit=!animEdit;$('animEditBtn').classList.toggle('on',animEdit);$('animEditBtn').textContent=animEdit?'Done':'Edit';animPlayKey='';animsRender()}
function animsRender(){
 const g=$('animTiles'),n=$('animNote');
 if(!S.sd){g.innerHTML='<p class="note" style="margin:0;grid-column:1/-1">Insert an SD card to make animations. They are saved on the card.</p>';return}
 if(!anims){g.innerHTML='<p class="note" style="margin:0;grid-column:1/-1">Loading…</p>';return}
 n.innerHTML=animEdit?'Tap an animation to change it.':'Tap one to play it on the droid; tap again to stop. Animations marked <b>in personality</b> also play now and then in personality mode.';
 if(!anims.length){g.innerHTML='<p class="note" style="margin:0;grid-column:1/-1">No animations yet. Press <b>+ New animation</b> and build one from blocks: dome moves, sounds, waits and outputs.</p>';return}
 g.innerHTML=anims.map((a,i)=>{
  const m=animSim(a),play=!animEdit&&S.anim===a.name,cnt=animBlocks(a.blocks);
  const dots=a.blocks.slice(0,8).map(b=>`<i style="width:${b.t==='repeat'?18:10+Math.min(24,Math.round(((animSim({blocks:[b]}).end)||.3)*8))}px;background:${ACOL[AK[b.t]]}"></i>`).join('');
  return `<button class="atile${play?' pri':''}" data-i="${i}" onclick="animTap(+this.dataset.i)"><b>${esc(a.name)}</b>`+
   (play?`<span class="m" id="apT">${(S.animMs/1000).toFixed(1)} of ${m.end.toFixed(1)} s</span><span class="apbar"><i id="apBar" style="width:${Math.min(100,S.animMs/10/m.end)}%"></i></span><span class="m">Tap to stop</span>`:
   `<span class="m">${animEdit?'Edit':m.end.toFixed(1)+' s · '+cnt+' block'+(cnt===1?'':'s')+(a.pers?' · in personality':'')}</span><span class="adots" aria-hidden="true">${dots}</span>`)+'</button>';
 }).join('');
}
function animStatus(s){
 const key=s.sd+'|'+(animEdit?'':s.anim);
 if(key!==animPlayKey){animPlayKey=key;if(s.sd&&!anims)animsLoad();else animsRender()}
 else if(s.anim&&anims){const a=anims.find(x=>x.name===s.anim);if(a&&$('apBar')){const e=animSim(a).end;$('apBar').style.width=Math.min(100,s.animMs/10/e)+'%';$('apT').textContent=(s.animMs/1000).toFixed(1)+' of '+e.toFixed(1)+' s'}}
 if(ed&&!$('ed').hidden&&!ed.dirty&&s.anim===ed.a.name&&ed.f){edT=s.animMs/1000;edPlayhead(true)}
 else if(ed&&edT>=0&&ed.live){ed.live=false;edT=-1;edPlayhead(false)}
}
async function animTap(i){
 const a=anims[i];if(!a)return;
 if(animEdit){edOpen(i);return}
 const r=S.anim===a.name?await post('/api/anims/stop'):await post('/api/anims/play',{f:a.f});
 if(!r.ok)toast(r.error||'Could not play it');poll();
}

// ---- editor ----
function edOpen(i){
 const src=i>=0?anims[i]:null;
 ed={f:src?src.f:'',a:src?animParse(animText(src)):{name:'New animation',pers:false,blocks:[]},dirty:!src,live:false};
 edMenuId=0;edT=-1;
 $('edTitle').textContent=src?'Edit animation':'New animation';$('edName').value=ed.a.name;$('edPers').checked=ed.a.pers;$('edDel').hidden=!src;
 $('ed').hidden=false;document.body.style.overflow='hidden';
 edRender();edState();$('ed').scrollTop=0;
 if(!src)$('edName').select();
}
function edClose(){$('ed').hidden=true;document.body.style.overflow='';ed=null;sheetClose();closePicker()}
function edState(){$('edState').textContent=!ed?'':ed.saving?'Saving…':ed.dirty?(ed.f?'Not saved':'New'):'Saved';$('edState').style.color=ed&&!ed.dirty?'var(--ok)':''}
function edChanged(){ed.dirty=true;edState();edTimeline()}
function edNameIn(v){ed.a.name=v;edChanged()}
function edPersIn(v){ed.a.pers=v;edChanged()}
function edFind(id,list,parent){list=list||ed.a.blocks;for(let i=0;i<list.length;i++){const b=list[i];if(b.id===id)return {b:b,list:list,i:i,parent:parent||null};if(b.body){const r=edFind(id,b.body,b);if(r)return r}}return null}
function degLbl(d){d=Math.round(d);return d===0?'Center':d<0?(-d)+'° left':d+'° right'}
function spinLbl(p){p=Math.round(p);return p===0?'Stopped':Math.abs(p)+'% '+(p<0?'left':'right')}
function blkBody(b){
 const st=sv('servoType',1),cont=st===2,trav=st===0?180:st===3?360:270,ctr=sv('centerDeg',trav/2),rs=sv('rightEndDeg',trav)>=sv('leftEndDeg',0)?1:-1;
 const id=b.id,spdSel=`<select data-id="${id}" data-f="speed" onchange="edField(this)" aria-label="Speed">${['slow','medium','fast'].map(x=>`<option value="${x}"${b.speed===x?' selected':''}>${x[0].toUpperCase()+x.slice(1)}</option>`).join('')}</select>`;
 const skip=t=>`<p class="note" style="margin:0">${t}</p>`;
 switch(b.t){
  case 'sound':return `<div class="row" style="flex-wrap:nowrap"><button style="flex:1;text-align:left;overflow-wrap:anywhere" data-id="${id}" onclick="edPickSound(+this.dataset.id)">${b.path?esc(base(b.path)):'Choose a sound…'}</button><button aria-label="Preview sound" ${b.path?'':'disabled'} data-p="${esc(b.path||'')}" onclick="preview(this.dataset.p)">▶</button></div>`;
  case 'move':{const lo=rs>0?-ctr:-(trav-ctr),hi=rs>0?trav-ctr:ctr;
   return (cont?skip('Skipped: a continuous servo can\'t go to an angle. Use Spin.'):'')+`<div class="bf"><input type="range" min="${lo}" max="${hi}" value="${b.deg}" data-id="${id}" data-f="deg" oninput="edField(this)" aria-label="Angle from center"><span class="lbl" id="lb${id}">${degLbl(b.deg)}</span></div><div class="bf"><span class="note" style="margin:0">Speed</span>${spdSel}</div>`}
  case 'center':return (cont?skip('Skipped: a continuous servo has no center.'):'')+`<div class="bf"><span class="note" style="margin:0">Speed</span>${spdSel}</div>`;
  case 'randommove':return skip(cont?'One random spin, using the personality spin settings.':'To a random spot in the personality roaming range, at a random speed.');
  case 'spin':return (cont?'':skip('Skipped: only continuous rotation servos spin.'))+`<div class="bf"><input type="range" min="-100" max="100" value="${b.pct}" data-id="${id}" data-f="pct" oninput="edField(this)" aria-label="Spin speed"><span class="lbl" id="lb${id}">${spinLbl(b.pct)}</span></div><div class="bf"><span class="note" style="margin:0">For (seconds)</span><input type="number" min="0.1" max="30" step="0.1" value="${b.sec}" data-id="${id}" data-f="sec" oninput="edField(this)" aria-label="Seconds"></div>`;
  case 'wait':return `<div class="bf"><span class="note" style="margin:0">Seconds</span><input type="number" min="0.05" max="60" step="0.1" value="${b.sec}" data-id="${id}" data-f="sec" oninput="edField(this)" aria-label="Seconds"></div>`;
  case 'volume':return `<div class="bf"><span class="note" style="margin:0">Level for the rest of the animation</span><select data-id="${id}" data-f="n" onchange="edField(this)" aria-label="Volume level">${[1,2,3,4,5,6,7,8,9,10].map(x=>`<option${b.n===x?' selected':''}>${x}</option>`).join('')}</select></div>`;
  case 'out':return `<div class="bf"><span class="note" style="margin:0">Output</span><select data-id="${id}" data-f="n" onchange="edField(this)" aria-label="Output"><option value="2"${b.n===2?' selected':''}>OUT2</option><option value="3"${b.n===3?' selected':''}>OUT3</option></select></div><div class="bf"><input type="range" min="0" max="180" value="${b.deg}" data-id="${id}" data-f="deg" oninput="edField(this)" aria-label="Position"><span class="lbl" id="lb${id}">${Math.round(b.deg)}°</span></div><p class="note" style="margin:0">For whatever is plugged into OUT${b.n}. It goes back to its own setting when the animation ends.</p>`;
  case 'repeat':return `<div class="bf"><span class="note" style="margin:0">Times</span><select data-id="${id}" data-f="n" onchange="edField(this)" aria-label="Times">${Array.from({length:20},(_,k)=>k+1).map(x=>`<option${b.n===x?' selected':''}>${x}</option>`).join('')}</select></div><div class="rbody">${blkList(b.body)}<button class="addb" data-id="${id}" onclick="sheetOpen(+this.dataset.id)">+ Add block inside</button></div>`;
  case 'random':return skip('A random sound from the card, as personality mode picks them.');
  case 'stop':return skip('Stops the sound that\'s playing.');
 }
 return '';
}
// The dome does one move at a time: a dome block can't start together with another dome block.
const DOME_T={move:1,center:1,randommove:1,spin:1};
function domeAtStart(b){if(DOME_T[b.t])return true;if(b.t!=='repeat'||!b.body.length)return false;
 for(let k=0;k<b.body.length;k++){if(k>0&&!b.body[k].w)break;if(domeAtStart(b.body[k]))return true}return false}
function domeClash(list,i){if(!domeAtStart(list[i]))return false;
 for(let j=i-1;j>=0;j--){if(domeAtStart(list[j]))return true;if(!list[j].w)break}return false}
function edNormalize(list){list.forEach((b,i)=>{if(b.t==='repeat')edNormalize(b.body);if(i>0&&b.w&&domeClash(list,i))b.w=false})}
function blkList(list){
 return list.map((b,i)=>{
  const clash=i>0&&domeClash(list,i);
  const j=i>0?`<div class="joint" role="group" aria-label="When ${ANAME[b.t]} starts"><button class="seg${b.w?'':' on'}" aria-pressed="${!b.w}" data-id="${b.id}" onclick="edJoint(+this.dataset.id,false)">Then</button><button class="seg${b.w?' on':''}" aria-pressed="${!!b.w}" data-id="${b.id}" onclick="edJoint(+this.dataset.id,true)"${clash?' disabled title="The dome does one move at a time"':''}>At the same time</button>${clash?'<span class="jnote">The dome does one move at a time</span>':''}</div>`:'';
  const menu=edMenuId===b.id?`<div class="bmenu"><button data-id="${b.id}" onclick="edMove(+this.dataset.id,-1)" ${i===0?'disabled':''}>Move up</button><button data-id="${b.id}" onclick="edMove(+this.dataset.id,1)" ${i===list.length-1?'disabled':''}>Move down</button><button data-id="${b.id}" onclick="edDup(+this.dataset.id)">Duplicate</button><button data-id="${b.id}" onclick="edRemove(+this.dataset.id)" style="color:#FF8A92">Delete</button></div>`:'';
  return j+`<div class="blk k-${AK[b.t]}" id="blk${b.id}"><div class="bh"><span class="bico">${AICO[b.t]}</span><b>${ANAME[b.t]}</b><button class="bm" aria-label="Options for ${ANAME[b.t]}" aria-expanded="${edMenuId===b.id}" data-id="${b.id}" onclick="edMenu(+this.dataset.id)">⋯</button></div>${menu}${blkBody(b)}</div>`;
 }).join('');
}
function edRender(){
 edNormalize(ed.a.blocks);
 const L=$('edBlocks');
 L.innerHTML=ed.a.blocks.length?blkList(ed.a.blocks):'<p class="note" style="margin:0">No blocks yet. Press <b>+ Add block</b> to start: move the dome, play a sound, wait, repeat.</p>';
 edTimeline();
}
function edField(el){
 const r=edFind(+el.dataset.id);if(!r)return;const b=r.b,f=el.dataset.f;
 b[f]=f==='speed'?el.value:+el.value;
 const lb=$('lb'+b.id);if(lb)lb.textContent=b.t==='move'?degLbl(b.deg):b.t==='spin'?spinLbl(b.pct):Math.round(b.deg)+'°';
 if(b.t==='out'&&f==='n')edRender();if(b.t==='repeat')edTimeline();
 edChanged();
}
function edJoint(id,w){const r=edFind(id);if(!r)return;if(w&&domeClash(r.list,r.i))return;r.b.w=w;edMenuId=0;edRender();edChanged()}
function edMenu(id){edMenuId=edMenuId===id?0:id;edRender()}
function edMove(id,d){const r=edFind(id);if(!r)return;const j=r.i+d;if(j<0||j>=r.list.length)return;r.list.splice(r.i,1);r.list.splice(j,0,r.b);edRender();edChanged()}
function reid(b){b.id=edSeq++;if(b.body)b.body.forEach(reid);return b}
function edDup(id){const r=edFind(id);if(!r)return;const c=reid(JSON.parse(JSON.stringify(r.b)));c.w=false;r.list.splice(r.i+1,0,c);edMenuId=0;edRender();edChanged()}
function edRemove(id){const r=edFind(id);if(!r)return;r.list.splice(r.i,1);edMenuId=0;edRender();edChanged()}
async function edPickSound(id){
 if(!S.sd){toast('Insert an SD card first');return}
 if(await ensureFiles())openPicker(-1,p=>{const r=edFind(id);if(r){r.b.path=p;edRender();edChanged()}});
}
function sheetOpen(to){
 sheetTo=to;const cont=sv('servoType',1)===2;
 const o=(t,sub,dis)=>`<button class="opt k-${AK[t]}" ${dis?'disabled':''} data-t="${t}" onclick="edAdd(this.dataset.t)"><span class="bico" style="background:${dis?'#5D6E8C':ACOL[AK[t]]}">${AICO[t]}</span><span><b>${ANAME[t]}</b><small>${sub}</small></span></button>`;
 const cat=(c,t)=>`<p class="cat"><i style="background:${ACOL[c]}"></i>${t}</p>`;
 $('sheetBody').innerHTML=cat('dome','Dome')+'<div class="opts">'+o('move',cont?'Positional servos only':'To an angle, at a speed',cont)+o('center',cont?'Positional servos only':'Back to the front',cont)+o('randommove','Anywhere in range')+o('spin',cont?'At a speed, for a time':'Continuous servos only',!cont)+'</div>'+
  cat('snd','Sound')+'<div class="opts">'+o('sound','Any MP3 on the card')+o('random','Like personality mode')+o('stop','Cut it short')+o('volume','For this animation')+'</div>'+
  cat('time','Timing')+'<div class="opts">'+o('wait','A pause, in seconds')+o('repeat','Blocks inside, N times')+'</div>'+
  cat('out','Outputs')+'<div class="opts">'+o('out','OUT2 or OUT3 to a position')+'</div>';
 $('sheet').hidden=$('shade').hidden=false;
}
function sheetClose(){$('sheet').hidden=$('shade').hidden=true}
function edAdd(t){
 const b={id:edSeq++,t:t,w:false};
 if(t==='sound')b.path='';else if(t==='move'){b.deg=30;b.speed='medium'}else if(t==='center')b.speed='medium';else if(t==='spin'){b.pct=50;b.sec=2}
 else if(t==='wait')b.sec=1;else if(t==='volume')b.n=S.volLevel||6;else if(t==='out'){b.n=2;b.deg=90}else if(t==='repeat'){b.n=2;b.body=[]}
 const r=sheetTo?edFind(sheetTo):null;(r&&r.b.body?r.b.body:ed.a.blocks).push(b);
 sheetClose();edMenuId=0;edRender();edChanged();
 const el=$('blk'+b.id);if(el)el.scrollIntoView({block:'nearest'});
 if(t==='sound')edPickSound(b.id);
}
function edMissingSound(list){for(const b of list){if(b.t==='sound'&&!b.path)return b;if(b.body){const x=edMissingSound(b.body);if(x)return x}}return null}
async function edSave(){
 if(!ed.a.name.trim()){toast('Give it a name');$('edName').focus();return false}
 if(!ed.a.blocks.length){toast('Add at least one block');return false}
 const ms=edMissingSound(ed.a.blocks);if(ms){toast('Choose a sound for every Play sound block');const el=$('blk'+ms.id);if(el){el.classList.add('bad');el.scrollIntoView({block:'center'});setTimeout(()=>el.classList.remove('bad'),2500)}return false}
 if(animCount(ed.a.blocks)>256){toast('Too long: at most 256 blocks once repeats are counted');return false}
 const t=animText(ed.a);
 if(new Blob([t]).size>4096){toast('Too long to save. Remove some blocks.');return false}
 ed.saving=true;edState();
 const r=await post('/api/anims/save',{f:ed.f,t:t}).catch(()=>({ok:false}));
 ed.saving=false;
 if(!r.ok){edState();toast(r.error||'Could not save');return false}
 ed.f=r.f;ed.dirty=false;edState();$('edDel').hidden=false;$('edTitle').textContent='Edit animation';animsLoad();
 return true;
}
async function edDone(){if(ed.dirty&&!(ed.a.blocks.length===0&&!ed.f)){if(!await edSave())return}edClose()}
function edBack(){if(ed.dirty&&ed.a.blocks.length&&!confirmBox('Leave without saving your changes?'))return;edClose()}
async function edPlay(){
 if(ed.dirty&&!await edSave())return;
 const r=await post('/api/anims/play',{f:ed.f}).catch(()=>({ok:false}));
 if(!r.ok){toast(r.error||'Could not play it');return}
 ed.live=true;poll();
}
async function edDelete(){
 if(!ed.f||!confirmBox('Delete "'+ed.a.name+'"? This can\'t be undone.'))return;
 const r=await post('/api/anims/delete',{f:ed.f}).catch(()=>({ok:false}));
 if(!r.ok){toast(r.error||'Could not delete it');return}
 toast('Deleted');edClose();animsLoad();
}
// ---- timeline preview ----
function edTimeline(){
 if(!ed)return;const m=animSim(ed.a),T=m.total,P=t=>(Math.max(0,Math.min(1,t/T))*100).toFixed(2);ed.sim=m;
 const lane=(lbl,inner,cls)=>`<span>${lbl}</span><div class="lane${cls||''}">${inner}<span class="ph" hidden></span></div>`;
 const bar=(r,col,txt)=>`<i style="left:${P(r.s)}%;width:${(Math.max(.4,(r.e-r.s)/T*100)).toFixed(2)}%;background:${col}">${txt||''}</i>`;
 let dome;
 if(!m.cont){
  const N=160;let dev=30;const pts=[];
  for(let k=0;k<=N;k++){const a=m.angAt(T*k/N)-m.ctr;dev=Math.max(dev,Math.abs(a));pts.push(a)}
  const H=64,y=a=>(H/2-(a*m.rs)/dev*(H/2-5)).toFixed(1);
  dome=lane('Dome',`<svg viewBox="0 0 1000 ${H}" preserveAspectRatio="none" aria-hidden="true"><line x1="0" y1="${H/2}" x2="1000" y2="${H/2}" stroke="#253A5E" stroke-dasharray="6 6" vector-effect="non-scaling-stroke"/><polyline points="${pts.map((a,k)=>(k*1000/N).toFixed(1)+','+y(a)).join(' ')}" fill="none" stroke="#4C8DFF" stroke-width="2.5" vector-effect="non-scaling-stroke"/></svg><b style="position:absolute;right:4px;top:1px;font:10px var(--mono);color:#5D7194">right</b><b style="position:absolute;right:4px;bottom:1px;font:10px var(--mono);color:#5D7194">left</b>`,' big');
 }else dome=lane('Dome',m.steps.filter(r=>(r.b.t==='spin'||r.b.t==='randommove')&&r.e>r.s).map(r=>bar(r,'#4C8DFF',r.b.t==='spin'?spinLbl(r.b.pct):'random')).join(''));
 const snd=lane('Sound',m.steps.filter(r=>(r.b.t==='sound'||r.b.t==='random')&&r.e>r.s).map(r=>bar(r,'#3DDC97',r.b.t==='random'?'random':esc(base(r.b.path).replace(/\.mp3$/i,'')))).join(''));
 const outs=[2,3].filter(n=>m.steps.some(r=>r.b.t==='out'&&r.b.n===n)).map(n=>{const os=m.steps.filter(r=>r.b.t==='out'&&r.b.n===n);
  return lane('OUT'+n,os.map((r,k)=>bar({s:r.s,e:k+1<os.length?os[k+1].s:Math.max(r.e,m.end)},'rgba(183,156,255,.75)',Math.round(r.b.deg)+'°')).join(''))}).join('');
 const step=T>30?10:T>12?5:T>5?2:1,ticks=[];for(let t=0;t<=T+1e-6;t+=step)ticks.push(`<span style="left:${P(t)}%">${t}${t===0?' s':''}</span>`);
 $('edTl').innerHTML=`<div class="row" style="justify-content:space-between;font:12px var(--mono);color:var(--muted)"><span>Timeline</span><b style="color:var(--ink)">${m.end.toFixed(1)} s</b></div><div class="tlg"><span></span><div class="ruler">${ticks.join('')}</div>${dome}${snd}${outs}</div>`;
 edPlayhead(edT>=0);
}
function edScrubIn(v){if(!ed||!ed.sim)return;ed.live=false;edT=v/1000*ed.sim.total;edPlayhead(true)}
function edPlayhead(on){
 if(!ed||!ed.sim)return;const m=ed.sim,t=Math.max(0,edT);
 document.querySelectorAll('#edTl .ph').forEach(p=>{p.hidden=!on;p.style.left='calc('+(Math.min(1,t/m.total)*100).toFixed(2)+'% - 1px)'});
 $('edScrubT').textContent=on?t.toFixed(1)+' s':'';
 if(on&&ed.live)$('edScrub').value=Math.round(Math.min(1,t/m.total)*1000);
 const live={};if(on)m.steps.forEach(r=>{if(t>=r.s&&t<Math.max(r.e,r.s+.05))live[r.b.id]=1});
 document.querySelectorAll('#edBlocks .blk').forEach(el=>el.classList.toggle('live',!!live[+el.id.slice(3)]));
 if(!m.cont){const a=m.angAt(on?t:0)-m.ctr,rot=a*m.rs;
  $('edDial').innerHTML=`<svg width="150" height="150" viewBox="-100 -100 200 200" role="img" aria-label="Dome seen from above: ${degLbl(a*m.rs)}"><circle r="92" fill="#091222" stroke="#34507F" stroke-width="2"/><circle r="62" fill="none" stroke="#253A5E"/><line x1="0" y1="-92" x2="0" y2="-100" stroke="#8A9AB5" stroke-width="2"/><g transform="rotate(${rot.toFixed(1)})"><rect x="-13" y="-84" width="26" height="22" rx="4" fill="#4C8DFF" stroke="#86B4FF"/><circle cx="0" cy="-73" r="5" fill="#06122A"/><line x1="0" y1="0" x2="0" y2="-60" stroke="#4C8DFF" stroke-width="2" stroke-dasharray="3 4"/></g><circle r="6" fill="#DCE6F5"/></svg><span class="note" style="margin:0">Dome <b style="color:var(--ink)">${degLbl(a*m.rs)}</b><br>front ▲, seen from above</span>`;
 }else $('edDial').innerHTML='';
}
// ---- diagnostics: restart history and the log kept through restarts ----
let DG=null,dgAt=0;
const dgBad=c=>[4,5,6,7,15].indexOf(c)>=0?'bad':[9,14].indexOf(c)>=0?'warn':'';
function dur(s){s=Math.round(s);if(s<60)return s+' s';const m=Math.floor(s/60);if(m<60)return m+' min '+(s%60)+' s';const h=Math.floor(m/60);if(h<48)return h+' h '+(m%60)+' min';return Math.floor(h/24)+' days '+(h%24)+' h'}
function clock(ms){const d=new Date(ms),p=n=>String(n).padStart(2,'0'),t=p(d.getHours())+':'+p(d.getMinutes())+':'+p(d.getSeconds());return new Date().toDateString()===d.toDateString()?t:(d.getMonth()+1)+'/'+d.getDate()+' '+t}
function dgFold(open){if(document.body.classList.contains('lay'))return;try{localStorage.setItem('dgOpen',open?'1':'')}catch(e){}}   // only the phone layout folds it
try{if(localStorage.getItem('dgOpen'))$('dgDet').open=true}catch(e){}
async function dgLoad(){
 try{DG=await (await fetch('/api/diag',{cache:'no-store'})).json();dgAt=Date.now()}catch(e){$('dgSum').textContent='Could not read the diagnostics.';return}
 const start=dgAt-DG.uptimeMs,r=DG.restarts||[];
 $('dgSum').innerHTML=`Running for <b>${dur(DG.uptimeMs/1000)}</b> (since ${clock(start)}). Free memory ${Math.round(DG.heap/1024)} KB, lowest ${Math.round(DG.heapMin/1024)} KB, largest block ${Math.round(DG.heapBlock/1024)} KB.`;
 let t=start;
 $('dgRst').innerHTML=r.length?r.map((e,i)=>{
  const when=t!==null?clock(t):'earlier';
  if(t!==null)t=e.ranS>=0?t-e.ranS*1000-1500:null;
  return `<div class="rst"><span class="t">${when}</span><span><b class="${dgBad(e.code)}">${esc(e.reason)}</b>${e.why?' ('+esc(e.why)+')':''}</span>`+
   `<span class="x">${i===0?'This start. ':''}${e.ranS>=0?'Had been running for '+dur(e.ranS)+' before it.':e.code===1?'':'How long it had been running is unknown.'}</span>`+
   (e.crash?`<span class="x">Crash details: <code>${esc(e.crash)}</code></span>`:'')+'</div>';
 }).join(''):'<p class="note" style="margin:0">No restarts recorded yet.</p>';
 $('dgLog').textContent=dgText(false);
 const last=r[0],bad=last?dgBad(last.code):'';
 $('dgMini').innerHTML=`Running for ${dur(DG.uptimeMs/1000)}`+(last?` · last restart: <b style="${bad?'color:var(--'+bad+')':''}">${esc(last.reason)}</b>`:'')+'. Tap to see the log and restart history.';
}
// Turns "[  123.4] text" into clock times.
function dgLines(txt,base){return String(txt||'').split('\n').filter(l=>l).map(l=>{const m=/^\[\s*([0-9.]+)\]\s?(.*)$/.exec(l);return m?clock(base+parseFloat(m[1])*1000)+'  '+m[2]:l}).join('\n')}
function dgText(full){
 if(!DG)return '';
 const start=dgAt-DG.uptimeMs,prev=start-DG.prevUptimeMs-1500,o=[];
 if(full){o.push('AstroCore Pro v2 firmware '+(S.fw||'')+(S.fwDate?' (released '+S.fwDate+')':'')+', saved '+new Date(dgAt).toString());o.push('Restarts (newest first): '+JSON.stringify(DG.restarts,null,1));o.push('')}
 if(DG.events&&DG.events.length){o.push('---- Saved events (kept through power-off), newest first ----');DG.events.forEach(e=>o.push(e));o.push('')}
 if(DG.prevLog){o.push('---- Before the last restart ----');o.push(dgLines(DG.prevLog,prev));o.push('')}
 o.push('---- Since this start ----');o.push(dgLines(DG.log,start));
 return o.join('\n');
}
// keep the Diagnostics log current while the card is on screen, so Copy and Download take what the board has now
setInterval(()=>{const c=$('diagCard');if(c&&c.offsetParent!==null&&$('dgDet').open&&!document.hidden&&!updBusy())dgLoad()},5000);
async function dgDownload(){
 await dgLoad();   // the log as it is now, not when the card opened
 if(!DG)return;const d=new Date(dgAt),p=n=>String(n).padStart(2,'0');
 const a=document.createElement('a');a.href=URL.createObjectURL(new Blob([dgText(true)],{type:'text/plain'}));
 a.download='astrocore-log-'+d.getFullYear()+p(d.getMonth()+1)+p(d.getDate())+'-'+p(d.getHours())+p(d.getMinutes())+'.txt';
 document.body.appendChild(a);a.click();setTimeout(()=>{URL.revokeObjectURL(a.href);a.remove()},1000);
}
function dgCopy(){
 if(!DG)return;const t=dgText(true);   // the card refreshes every 5 s while it's on screen (Safari only copies straight from a tap)
 const done=()=>toast('Log copied'),fallback=()=>{const ta=document.createElement('textarea');ta.value=t;ta.style.position='fixed';ta.style.opacity='0';document.body.appendChild(ta);ta.select();
  let ok=false;try{ok=document.execCommand('copy')}catch(e){}ta.remove();ok?done():toast('Copy isn\'t available here. Use Download log.')};
 if(navigator.clipboard&&window.isSecureContext)navigator.clipboard.writeText(t).then(done,fallback);else fallback();
}
async function dgClear(){if(!confirmBox('Clear the restart history? The log itself is kept.'))return;await post('/api/diag/clear');dgLoad()}

function jog(v){clearTimeout(jogT);jogT=setTimeout(()=>cmd('goto',v),120)}
function nudge(d){const r=$('deg');r.value=Math.max(+r.min,Math.min(+r.max,Math.round(S.target!=null?S.target:+r.value)+d));$('degOut').textContent=r.value+'°';cmd('goto',r.value)}
async function setHere(key){const v=Math.round(S.target!=null?S.target:$('deg').value);const r=await post('/api/set',{[key]:v});if(r.ok){toast('Saved '+v+'°');loadSettings()}else toast(r.error)}
// Show only the settings and cards that apply to the selected servo type.
function applyServoType(){
 const t=+(schema.find(d=>d.key==='servoType')||{value:1}).value,bit=1<<t,cr=t===2;
 schema.forEach(d=>{const f=$('f_'+d.key);if(f)f.hidden=!(((d.vis==null)?7:d.vis)&bit)});
 document.querySelectorAll('#settings details').forEach(g=>g.hidden=![...g.querySelectorAll('.field')].some(f=>!f.hidden));
 sgList();
 document.querySelectorAll('.pos').forEach(e=>e.hidden=cr);
 document.querySelectorAll('.cr').forEach(e=>e.hidden=!cr);
 const r=$('deg'),max=t===0?180:t===3?360:270;r.max=max;if(+r.value>max){r.value=max;$('degOut').textContent=max+'°'}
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
 sgList();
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
 if(U.state==='checking'||U.state==='installing'||U.state==='done'){if(!updTimer)updTimer=setInterval(updLoad,1000)}   // small request; the board shows "restarting" for only 2.5 s
 else if(updTimer){clearInterval(updTimer);updTimer=null}
 if(U.state==='done'&&updWas!=='done'){updWas='done';updAwait(U.latest)}else if(U.state!=='done')updWas=U.state}
// "2026-12-21" -> "Dec 21, 2026" in the phone's own language (read as a calendar date, not a time, so it never shifts a day)
function relDate(d){const m=/^(\d{4})-(\d\d)-(\d\d)/.exec(d||'');if(!m)return '';try{return new Date(+m[1],m[2]-1,+m[3]).toLocaleDateString(undefined,{year:'numeric',month:'short',day:'numeric'})}catch(e){return d}}
function updShow(){
 const n=$('updNow'),b=$('updBtn'),cd=relDate(U.currentDate||S.fwDate),ld=relDate(U.latestDate);
 const cur=`This droid runs firmware <b>${esc(U.current||S.fw||'–')}</b>`+(cd?`, released <b>${esc(cd)}</b>`:'');
 let h=`<div class="hst"><span>${cur}</span></div>`;
 const st=U.state;
 if(st==='checking')h=`<div class="hst"><span class="spin" aria-hidden="true"></span><span>Checking for updates…</span></div><p class="note">The droid restarts briefly into update mode, to make room for the secure connection to GitHub, then restarts normally. This page reconnects by itself in about half a minute.</p>`;
 else if(st==='uptodate')h=`<div class="hst ok"><span>Up to date</span></div><p class="note">${cur.replace('This droid runs','You have')}. It's the latest version.</p>`;
 else if(st==='available')h=`<div class="hst ok"><span>Version <b>${esc(U.latest)}</b> is available</span></div><p class="note">${ld?'Released '+esc(ld)+'. ':''}You have ${esc(U.current)}${cd?', released '+esc(cd):''}.${U.size?' Download '+(U.size/1048576).toFixed(1)+' MB.':''}</p>${U.notes?`<div class="updnotes">${esc(U.notes)}</div>`:''}`;
 else if(st==='installing')h=`<div class="hst"><span class="spin" aria-hidden="true"></span><span>Installing version <b>${esc(U.latest)}</b>…</span></div><p class="note">The droid restarts into update mode, downloads the new firmware and restarts on it. That takes about a minute; keep it powered on. This page reconnects and reloads by itself.</p>`;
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
 if(!confirmBox('Install version '+U.latest+'? The droid restarts into update mode, downloads it and restarts on it, which takes about a minute. Your settings are kept.'))return;
 updAct='install';
 const r=await post('/api/fwupdate/install').catch(()=>({ok:false}));
 if(!r.ok){toast(r.error||'Could not start the update');return}
 U.state='installing';U.pct=0;updShow();updLoad();updAwait(U.latest);
}
// After the restart: wait until the board answers with the new version.
function updAwait(want){
 const t0=Date.now();
 const tick=async()=>{
  try{const s=await (await fetch('/api/status',{cache:'no-store'})).json();
   if(s.fw&&s.fw!==U.current){toast('Updated to firmware '+s.fw);setTimeout(()=>location.reload(),1500);return}}catch(e){}
  if(U.state==='failed')return;       // came back on the old version: the update card says why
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
// ---- droid name ----
function nameShow(n){const h=document.querySelector('header h1'),t=n||'AstroCore Pro v2';if(h.textContent!==t){h.textContent=t;document.title=n?n+' · AstroCore':'AstroCore Pro v2'}}
// ---- clock: the board has no clock of its own, so the page sends the phone's time and time zone ----
// The time zone goes as a POSIX rule (what the ESP32 understands), worked out from this year's daylight-saving changes.
function posixTz(){
 const y=new Date().getFullYear(),HR=3600000,f=m=>{const a=Math.abs(m),h=Math.floor(a/60),r=a%60;return (m<0?'-':'')+h+(r?':'+String(r).padStart(2,'0'):'')};
 const t0=Date.UTC(y,0,1),t1=Date.UTC(y+1,0,1),ch=[];let off=new Date(t0).getTimezoneOffset();
 for(let t=t0+HR/2;t<t1;t+=HR/2){const o=new Date(t).getTimezoneOffset();if(o!==off){ch.push({t,from:off,to:o});off=o}}   // half-hour steps: some zones change on the half hour
 if(ch.length!==2)return 'STD'+f(new Date().getTimezoneOffset());
 const std=Math.max(ch[0].from,ch[0].to),dst=Math.min(ch[0].from,ch[0].to);
 const rule=c=>{const d=new Date(c.t-c.from*60000),m=d.getUTCMonth()+1,day=d.getUTCDate(),dim=new Date(Date.UTC(d.getUTCFullYear(),m,0)).getUTCDate();
  const w=day+7>dim?5:Math.ceil(day/7),mins=d.getUTCHours()*60+d.getUTCMinutes();
  return 'M'+m+'.'+w+'.'+d.getUTCDay()+(mins===120?'':'/'+Math.floor(mins/60)+(mins%60?':'+String(mins%60).padStart(2,'0'):''))};
 return 'STD'+f(std)+'DST'+f(dst)+','+rule(ch.find(c=>c.to===dst))+','+rule(ch.find(c=>c.to===std));
}
function sendClock(){let tz='';try{tz=posixTz()}catch(e){}post('/api/clock',{t:Date.now(),tz}).catch(()=>{})}
document.addEventListener('visibilitychange',()=>{if(!document.hidden)sendClock()});
function hourLbl(h){h=+h;return h===0?'12 am':h===12?'12 pm':(h%12)+(h<12?' am':' pm')}
// ---- first-run setup: name, dome, sound, home Wi-Fi, quiet hours ----
// It reuses the page's own cards (dome calibration or test, home Wi-Fi): they move into the setup screen and back.
let W=null,wizAsked=false;
const SERVO_CH=[[0,'180° servo','Turns half a circle. The most common hobby servo.'],[1,'270° servo','Turns three quarters of a circle.'],
 [3,'360° servo (positional)','Goes to any angle in a full circle and holds it, for example the Feetech FT6335M.'],
 [2,'Continuous rotation','Spins at a speed but can\'t hold an angle. Its name often ends in R, like FS5106R.']];
const WIZ=[
 {t:'Welcome! What\'s your droid called?',body:()=>`<p>A couple of minutes and your droid is ready. You can skip any step, and change everything later in Settings.</p>
  <div class="field"><label for="wzName">Droid name</label><input id="wzName" maxlength="32" placeholder="R2-D2" autocomplete="off" value="${esc(sv2('droidName'))}" oninput="wizNameHint()"></div>
  <p class="note" id="wzNameHint"></p>`,
  enter:()=>wizNameHint(),
  leave:async()=>{const v=$('wzName').value.trim();if(v!==sv2('droidName')&&!await wizSet({droidName:v}))return false;return true}},
 {t:'Which dome servo do you have?',body:()=>`<div class="choice" id="wzServo">${SERVO_CH.map(([v,l,d])=>`<button data-v="${v}" onclick="wizServo(${v})" aria-pressed="false">${l}<small>${d}</small></button>`).join('')}</div>
  <div id="wzDome"></div>`,
  enter:()=>{wizServoShow();wizMove('calCard','wzDome');wizMove('crCard','wzDome');wizMoveHint()},
  leave:async()=>{post('/api/cmd',{c:'spin',n:0}).catch(()=>{});return true}},
 {t:'Test the sound',body:()=>`<div id="wzSnd"></div>
  <div class="row"><button class="pri" onclick="cmd('random')">Play a sound</button><button onclick="cmd('stop')">Stop</button></div>
  <div class="row"><span class="note" style="min-width:70px">Volume</span><button onclick="cmd('vol',-1)" aria-label="Volume down">−</button><b id="wzVol" style="font-family:var(--mono);min-width:64px;text-align:center">–</b><button onclick="cmd('vol',1)" aria-label="Volume up">+</button></div>
  <p class="note">Speaker wired to SPEAKER on the board, 4–8 Ω. The volume you leave it at is where it starts next time.</p>`},
 {t:'Join your home Wi-Fi?',opt:true,body:()=>`<p>Optional. On your home Wi-Fi the app opens from any phone or computer in the house, the droid can check for firmware updates, and it keeps its clock right for quiet hours.</p><div id="wzHome"></div>`,
  enter:()=>wizMove('homeCard','wzHome')},
 {t:'Quiet hours?',opt:true,body:()=>`<p>Optional. During quiet hours the droid's own sounds (random sounds and animations in personality mode, the motion wake sound, the startup sound) are left out or played quietly. The dome keeps moving, and anything you play yourself plays as normal.</p>
  <label class="row" style="flex-wrap:nowrap;font-size:15px"><input type="checkbox" id="wzQOn" ${sv2('quietOn')==1?'checked':''}>Turn on quiet hours</label>
  <div class="row" style="flex-wrap:nowrap"><div class="field" style="flex:1"><label for="wzQF">From</label>${hourSel('wzQF',sv2('quietFrom'))}</div><div class="field" style="flex:1"><label for="wzQU">Until</label>${hourSel('wzQU',sv2('quietUntil'))}</div></div>
  <div class="choice" id="wzQM" role="radiogroup" aria-label="The droid's own sounds">${[[0,'No sounds','Personality mode moves the dome in silence.'],[1,'Low volume','The droid still talks, quietly.']].map(([v,l,d])=>`<button role="radio" data-v="${v}" aria-checked="${sv2('quietMode')==v}" class="${sv2('quietMode')==v?'on':''}" onclick="wizQM(${v})">${l}<small>${d}</small></button>`).join('')}</div>
  <div class="row" id="wzQVr" style="flex-wrap:nowrap" ${sv2('quietMode')==1?'':'hidden'}><span class="note" style="min-width:90px">Low volume</span><button onclick="wizQV(-1)" aria-label="Quieter">−</button><b id="wzQV" style="font-family:var(--mono);min-width:64px;text-align:center">${sv2('quietVol')} / 10</b><button onclick="wizQV(1)" aria-label="Louder">+</button><button onclick="wizQVTest()">Test</button></div>
  <p class="note" id="wzClock"></p>`,
  leave:async()=>{const d={quietOn:$('wzQOn').checked?1:0,quietFrom:$('wzQF').value,quietUntil:$('wzQU').value,quietMode:W.qm,quietVol:W.qv};
   if(d.quietOn==sv2('quietOn')&&d.quietFrom==sv2('quietFrom')&&d.quietUntil==sv2('quietUntil')&&d.quietMode==sv2('quietMode')&&d.quietVol==sv2('quietVol'))return true;return wizSet(d)},
  enter:()=>{W.qm=+sv2('quietMode');W.qv=+sv2('quietVol')}},
 {t:'All set',last:true,body:()=>`<dl class="wizList" id="wzSum"></dl><div id="wzAp"></div>
  <p class="note">Change any of this in Settings, where you can also run this setup again. The droid's Wi-Fi turns off 10 minutes after nobody's connected: press BOOT on the board, or triple-click CH3, to turn it back on.</p>`,
  enter:()=>wizSummary()}
];
function wizQM(v){W.qm=v;document.querySelectorAll('#wzQM button').forEach(b=>{const on=+b.dataset.v===v;b.classList.toggle('on',on);b.setAttribute('aria-checked',on)});$('wzQVr').hidden=v!==1}
function wizQV(d){W.qv=Math.max(1,Math.min(10,W.qv+d));$('wzQV').textContent=W.qv+' / 10'}
function wizQVTest(){post('/api/cmd',{c:'quiettest',n:W.qv}).catch(()=>{})}
function sv2(k){const d=schema.find(e=>e.key===k);return d?d.value:''}
function hourSel(id,v){return `<select id="${id}">${Array.from({length:24},(_,h)=>`<option value="${h}" ${h==v?'selected':''}>${hourLbl(h)}</option>`).join('')}</select>`}
async function wizSet(d){const r=await post('/api/set',d);if(!r.ok){toast(r.error||'Not saved');return false}await loadSettings();return true}
function wizMove(id,to){const e=$(id),t=$(to);if(!e||!t)return;if(!W.moved.some(m=>m.e===e))W.moved.push({e,p:e.parentNode,n:e.nextSibling});t.appendChild(e)}
function wizRestore(){if(!W)return;W.moved.reverse().forEach(m=>m.p.insertBefore(m.e,m.n));W.moved=[]}
function wizOpen(){
 if(!schema.length){setTimeout(wizOpen,500);return}
 closePicker();W={i:0,moved:[]};$('wiz').hidden=false;document.body.style.overflow='hidden';wizShow();
}
function wizClose(){wizRestore();W=null;$('wiz').hidden=true;document.body.style.overflow='';applyServoType()}
function wizShow(){
 wizRestore();
 const st=WIZ[W.i];
 $('wizDots').innerHTML=WIZ.map((_,i)=>`<i class="${i<=W.i?'on':''}"></i>`).join('');
 $('wizN').textContent=(W.i+1)+' of '+WIZ.length;
 $('wizT').textContent=st.t;$('wizBody').innerHTML=st.body();
 $('wizBack').hidden=W.i===0;$('wizSkip').hidden=!!st.last;
 $('wizNext').textContent=st.last?'Finish':st.opt?'Next':'Next';
 if(st.enter)st.enter();
 if(S.fw)wizLive(S);
 $('wiz').scrollTop=0;$('wizT').focus({preventScroll:true});
}
async function wizGo(d){
 if(!W||W.busy)return;const st=WIZ[W.i];
 if(d>0&&st.leave){W.busy=true;let ok=false;try{ok=await st.leave()}catch(e){}W.busy=false;if(!ok)return}
 if(d>0&&st.last){await wizFinish();return}
 W.i=Math.max(0,Math.min(WIZ.length-1,W.i+d));wizShow();
}
async function wizFinish(){const r=await post('/api/set',{setupDone:1});if(!r.ok){toast('Could not save');return}await loadSettings();wizClose();toast('Setup finished')}
async function wizSkip(){await post('/api/set',{setupDone:1}).catch(()=>{});await loadSettings();wizClose();toast('Setup skipped. Run it any time from Settings')}
function wizNameHint(){const v=$('wzName').value.trim(),ws=sv2('wifiSsid');$('wzNameHint').textContent=ws?`Shown at the top of the app. The droid's Wi-Fi keeps its own name, ${ws} (set under Settings → Wi-Fi).`:v?`Shown at the top of the app, and the droid's Wi-Fi network will be called ${v}.`:'Shown at the top of the app, and used as the droid\'s Wi-Fi network name. Leave it blank to keep '+(S.apSsid||'AstroCore-XXXX')+'.'}
function wizServoShow(){const t=+sv2('servoType');document.querySelectorAll('#wzServo button').forEach(b=>{const on=+b.dataset.v===t;b.classList.toggle('on',on);b.setAttribute('aria-pressed',on)})}
async function wizServo(v){if(v!==+sv2('servoType')&&!await wizSet({servoType:v}))return;wizServoShow();wizMoveHint()}
function wizMoveHint(){
 const cr=+sv2('servoType')===2,el=$('wzDome');let h=el.querySelector('.wzh');if(!h){h=document.createElement('div');h.className='wzh';el.prepend(h)}
 h.innerHTML=(cr?`<p class="note">Press <b>Hold stop pulse</b> below. If the dome creeps while it holds, nudge the stop pulse until it stands still:</p>
  <div class="row" style="margin:8px 0 12px"><button onclick="wizStop(-5)">−5</button><button onclick="wizStop(-1)">−1</button><b id="wzStop" style="font-family:var(--mono);min-width:80px;text-align:center">${sv2('crStopUs')} µs</b><button onclick="wizStop(1)">+1</button><button onclick="wizStop(5)">+5</button></div>`
  :`<p class="note">Drag the slider to move the dome. Save the spot where it faces forward as the center, then how far it may turn each way as the left and right endpoints.</p>`)+
  `<label class="row" style="flex-wrap:nowrap;margin:0 0 10px"><input type="checkbox" id="wzRev" ${sv2('reverse')==1?'checked':''} onchange="wizSet({reverse:this.checked?1:0})">The dome turns the wrong way (reverse)</label>`;
}
async function wizStop(d){const v=Math.max(1300,Math.min(1700,+sv2('crStopUs')+d));if(await wizSet({crStopUs:v})){$('wzStop').textContent=v+' µs';post('/api/cmd',{c:'spin',n:0,ms:10000})}}
function wizLive(s){
 const e=$('wzSnd');if(e)e.innerHTML=s.sd?`<div class="wizBox">${s.tracks} sounds found on the SD card.</div>`:`<div class="wizBox warn">No SD card found. Push the card that came with the board into the slot until it clicks.</div>`;
 const v=$('wzVol');if(v)v.textContent=s.muted?'Muted':s.volLevel+' / 10';
 const c=$('wzClock');if(c)c.textContent=s.clock?`The droid's clock says ${s.clock}${s.clockFrom?' (from '+s.clockFrom+')':''}.`:'The droid doesn\'t know the time yet.';
}
function wizSummary(){
 const t=+sv2('servoType'),sv=(SERVO_CH.find(x=>x[0]===t)||[0,''])[1];
 const rows=[['Name',sv2('droidName')||'None'],['Dome servo',sv],['Sounds',S.sd?S.tracks+' on the SD card':'No SD card'],
  ['Home Wi-Fi',S.homeState==='connected'?S.homeSsid:S.homeSsid?S.homeSsid+' (not connected)':'Not set up'],
  ['Quiet hours',sv2('quietOn')==1?hourLbl(sv2('quietFrom'))+' to '+hourLbl(sv2('quietUntil'))+(sv2('quietMode')==1?', low volume ('+sv2('quietVol')+'/10)':', no sounds'):'Off']];
 $('wzSum').innerHTML=rows.map(([k,v])=>`<dt>${k}</dt><dd>${esc(v)}</dd>`).join('');
 const ap=$('wzAp');
 if(S.apNext&&S.apSsid&&S.apNext!==S.apSsid)ap.innerHTML=`<div class="wizBox"><p>The droid's Wi-Fi network will be called <b>${esc(S.apNext)}</b> (same password) from its next restart.</p>
  <div class="row" style="margin-top:10px"><button onclick="wizApNow()">Switch now</button></div><p class="note" style="margin-top:8px">Your phone disconnects: join ${esc(S.apNext)} and open the app again.</p></div>`;
 else ap.innerHTML='';
}
async function wizApNow(){await post('/api/set',{setupDone:1}).catch(()=>{});await post('/api/wifi/restart').catch(()=>{});toast('Switching. Join '+S.apNext+' and open the app again')}
loadSettings();loadFavs();sdLoad();poll();setInterval(poll,800);updLoad();dgLoad();sendClock();

// ---- tablets and opened foldables: menu on the left, one section at a time ----
// Personality button: after a tap it rests for 1.5 s, so a double tap can't switch the mode straight back
var persBusy=0;
function persTap(){
 if(persBusy)return;
 const b=$('pers'),want=S.personality?0:1;
 persBusy=1;b.disabled=true;b.classList.add('rest');
 S.personality=!!want;b.classList.toggle('on',!!want);
 cmd('personality',want);
 setTimeout(()=>{persBusy=0;b.disabled=false;b.classList.remove('rest')},1500);
}
var layMQ=matchMedia('(min-width:640px) and (min-height:500px)'),sideMQ=matchMedia('(min-width:820px) and (min-height:500px)');
var SECS=['remote','anim','fav','sounds','wifi','settings','diag','fw'],sec='remote',sgCur='';
function navN(id,n){const e=$(id);if(e)e.textContent=n?n:''}
function sideStat(s){
 $('sbBat').textContent=$('vin').textContent;
 const m=$('sbMode');m.textContent=$('mode').textContent;m.className=s.personality?'ok':'';
 $('sbVol').textContent=s.muted?'Muted':s.volLevel;
 $('sbWifi').textContent=s.homeState==='connected'?s.homeSsid:s.homeSsid?'Not connected':'Off';
}
function showSec(n){
 if(SECS.indexOf(n)<0)n='remote';
 sec=n;
 document.querySelectorAll('main>[data-sec]').forEach(e=>e.classList.toggle('son',e.dataset.sec.split(' ').indexOf(n)>=0));
 document.querySelectorAll('#side .ni').forEach(a=>{const c=a.dataset.s===n;a.classList.toggle('on',c);if(c)a.setAttribute('aria-current','page');else a.removeAttribute('aria-current')});
}
// A link to "#fw" opens that section; a link to a card ("#homeCard") opens the section the card is in
function go(h){
 if(!layMQ.matches||!h)return;
 if(SECS.indexOf(h)>=0){showSec(h);scrollTo(0,0);return}
 const e=document.getElementById(h),c=e&&e.closest('main>[data-sec]');
 if(c){const t=c.dataset.sec.split(' ');showSec(t.indexOf(sec)>=0?sec:t[t.length-1]);e.scrollIntoView({block:'start'})}
}
function lay(){
 const on=layMQ.matches,h=document.querySelector('header'),b=$('sbBrand');
 document.body.classList.toggle('lay',on);
 if(on&&sideMQ.matches){if(h.parentNode!==b)b.appendChild(h)}
 else if(h.parentNode===b)document.body.insertBefore(h,$('side'));
 $('settings').classList.toggle('md',on);
 // Diagnostics has its own screen on tablets, so it's always open there; phones keep their folded/open choice
 const dd=$('dgDet'),ds=dd.querySelector('summary');
 if(on){dd.open=true;ds.tabIndex=-1}else{ds.removeAttribute('tabindex');try{dd.open=!!localStorage.getItem('dgOpen')}catch(e){}}
 showSec(sec);sgList();
}
// Settings on a wide screen: the groups listed on the left, one group's fields on the right
function sgList(){
 const st=$('settings'),L=$('sgl');
 if(!st.classList.contains('md')){L.innerHTML='';return}
 const gs=[...st.querySelectorAll('details')],vis=gs.filter(g=>!g.hidden);
 if(!vis.some(g=>g.dataset.g===sgCur))sgCur=vis.length?vis[0].dataset.g:'';
 gs.forEach(g=>{const c=g.dataset.g===sgCur;g.classList.toggle('cur',c);if(c)g.open=true});
 L.innerHTML=vis.map(g=>{const c=g.dataset.g===sgCur;return `<button type="button" class="sgb${c?' on':''}" aria-pressed="${c}" data-g="${esc(g.dataset.g)}" onclick="sgPick(this.dataset.g)">${esc(g.dataset.g)}</button>`}).join('');
}
function sgPick(g){sgCur=g;sgList()}
async function stopAll(){const r=await post('/api/cmd',{c:'stopall'});toast(r.ok?'Stopped everything':'Could not reach the droid');poll()}
document.addEventListener('click',e=>{const a=e.target.closest&&e.target.closest('a[href^="#"]');if(a)setTimeout(()=>go(a.getAttribute('href').slice(1)),0)});
addEventListener('hashchange',()=>go(location.hash.slice(1)||'remote'));   // Back to the first screen (no #) is Remote
(layMQ.addEventListener?layMQ.addEventListener('change',lay):layMQ.addListener(lay));
(sideMQ.addEventListener?sideMQ.addEventListener('change',lay):sideMQ.addListener(lay));
sec=SECS.indexOf(location.hash.slice(1))>=0?location.hash.slice(1):'remote';
lay();
if(location.hash&&SECS.indexOf(location.hash.slice(1))<0)go(location.hash.slice(1));
</script></body></html>)HTML";
