"use strict";
const zone = "Europe/Kyiv";
const historyKeys = ("grid_v grid_hz grid_present_calc battery_v charge_a discharge_a soc " +
  "charge_w_calc discharge_w_calc charging_calc battery_a_calc load_w load_w_max load_va load_pct " +
  "pv_w pv_v pv_a_calc load_wh charge_wh discharge_wh free_heap min_free_heap heap_fragmentation " +
  "max_free_block rssi uart_errors mqtt_connected reset_code boot_id uptime_s").split(" ");
const trendKeys = ["grid_v","pv_w","battery_a_calc","load_w"];
function savedChartFields() {
  try {
    const items = JSON.parse(localStorage.getItem("powmr.history.fields"));
    if (Array.isArray(items)) return items.filter(k => historyKeys.includes(k));
  } catch {}
  return ["load_w", "battery_v", "soc"];
}
const selectedFields = new Set(savedChartFields());
let clockEpoch=0, clockReceived=0, fallbackAttempt=0, latestClock={};
let range=null, historyResult=null, historyVersion=0;
const dateFormatters=new Map();
function formatDate(epoch, locale=lang) {
  if (!epoch) return "—";
  if (!dateFormatters.has(locale)) dateFormatters.set(locale,new Intl.DateTimeFormat(locale,{
    timeZone:zone,year:"numeric",month:"2-digit",day:"2-digit",hour:"2-digit",minute:"2-digit",
    second:"2-digit",hourCycle:"h23",timeZoneName:"shortOffset"}));
  return dateFormatters.get(locale).format(new Date(epoch*1000));
}
function localInput(epoch) {
  const parts=dateFormatters.get("en") || (formatDate(epoch,"en"),dateFormatters.get("en"));
  const d=Object.fromEntries(parts.formatToParts(new Date(epoch*1000)).map(p=>[p.type,p.value]));
  return d.year+"-"+d.month+"-"+d.day+"T"+d.hour+":"+d.minute;
}
function parseLocal(s) {
  const guess=Date.parse(s+"Z")/1000;
  if(!Number.isFinite(guess)) return NaN;
  // An autumn overlap uses the first occurrence. Spring gaps are invalid.
  return [3,2].map(h=>guess-h*3600).find(v=>localInput(v)===s) ?? NaN;
}
function clockNow(){return clockEpoch?Math.floor(clockEpoch+(performance.now()-clockReceived)/1000):0;}
function showClock(){
  $("esp-time").textContent=formatDate(clockNow());
  $("clock-detail").textContent=t(latestClock.time_source || "unsynced")+" · "+t("lastSync")+" "+formatDate(latestClock.last_sync);
}
function acceptClock(data){
  latestClock=data;clockEpoch=data.unix || 0;clockReceived=performance.now();showClock();
  if(!clockEpoch && performance.now()>=fallbackAttempt){
    fallbackAttempt=performance.now()+60000;
    post("/api/time",{unix:Math.floor(Date.now()/1000)}).then(r=>r.json()).then(acceptClock).catch(fail);
  }
}
function historyRange(){
  const end=clockNow();
  return range || [Math.max(0,end-Number($("period").value || 3600)),end];
}
function fieldLabel(k){
  const base=k.replace(/_(min|max)$/,"");
  return t(base)+(base===k?"":" · "+k.slice(-3));
}
function setRange(a,b){
  if(!Number.isFinite(a)||!Number.isFinite(b)||b<=a){fail(Error(t("custom")));return;}
  range=[Math.floor(a),Math.ceil(b)];
  $("period").value="custom";$("custom-range").hidden=false;
  $("range-from").value=localInput(range[0]);$("range-to").value=localInput(range[1]);
  refreshHistory().catch(fail);
}
function historyLabels(){
  showDaily();
  const preset=$("period").value || "3600";
  $("period").replaceChildren();
  const hours=new Intl.NumberFormat(lang,{style:"unit",unit:"hour",unitDisplay:"short"});
  const days=new Intl.NumberFormat(lang,{style:"unit",unit:"day",unitDisplay:"short"});
  for(const h of [1,2,6,12,24,72,168])el("option",h>24?days.format(h/24):hours.format(h),$("period")).value=h*3600;
  el("option",t("custom"),$("period")).value="custom";$("period").value=preset;
  $("history-fields").replaceChildren();
  for(const k of historyKeys){
    const label=el("label",null,$("history-fields")), box=el("input",null,label);
    box.type="checkbox";box.checked=selectedFields.has(k);el("span",fieldLabel(k),label);
    box.onchange=()=>{
      if(box.checked) selectedFields.add(k); else selectedFields.delete(k);
      localStorage.setItem("powmr.history.fields",JSON.stringify([...selectedFields]));
      ++historyVersion;
      historyUpdatedAt=-Infinity;
    };
  }
  $("period").onchange=()=>{
    if($("period").value==="custom"){const end=clockNow();setRange(end-3600,end);return;}
    range=null;$("custom-range").hidden=true;refreshHistory().catch(fail);
  };
  $("range-go").onclick=()=>setRange(parseLocal($("range-from").value),parseLocal($("range-to").value)+59);
  for(const [id,shift,scale,label] of [["pan-back",-0.5,1,"←"],["pan-next",0.5,1,"→"],["zoom-in",0,0.5,"Zoom +"],["zoom-out",0,2,"Zoom −"]]){
    $(id).setAttribute("aria-label",label);
    $(id).onclick=()=>{let [a,b]=historyRange(),w=b-a,c=(a+b)/2+w*shift;
      w=Math.max(120,Math.min(604800,w*scale));setRange(c-w/2,c+w/2);};
  }
  $("clock-sync").onclick = async () => {
    try {
      const r = await saveChange("/api/time", {unix: Math.floor(Date.now()/1000), sync: 1}, t("syncClock"));
      if (r) acceptClock(await r.json());
    } catch (e) { fail(e); }
  };
  drawHistory();
}
function readSeries(text){
  const [header,...lines]=text.trim().split(/\r?\n/);
  const head=header.split(",");
  return {head,rows:lines.filter(Boolean).map(line=>line.split(",").map(v=>v===""?null:Number(v)))};
}
async function fetchSeries(a,b,fields,resolution,daily=false){
  const q=new URLSearchParams({from:a,to:b,fields:[...fields].join(","),resolution});
  if(daily)q.set("daily","1");
  else q.set("continuous","1");
  const response=await api("/api/history?"+q,{signal:AbortSignal.timeout(45000)});
  const text=await response.text();
  if(!text.startsWith("unix_timestamp,minutes,") || !text.endsWith("\n"))throw Error(t("err"));
  return readSeries(text);
}

const dailyKeys=["load_wh","charge_wh","discharge_wh","pv_w"];
let dailyAt=-Infinity, dailyBusy=false, days=[], dailyData=null;
function showDaily(){
  const body=$("totals");
  if(!dailyData){body.textContent=t("wait");return;}
  body.replaceChildren();
  const table=el("table",null,body);
  const header=el("tr",null,table);
  for(const key of ["","load","charge","discharge","pv"])el("th",key?t(key)+(key==="pv"?" ≈":""):"",header);
  const number=new Intl.NumberFormat(lang,{maximumFractionDigits:3});
  const week=$("week").getAttribute("aria-pressed")==="true";
  const counts=[];
  for(const [j,date] of days.slice(0,week?7:2).entries()){
    const row=dailyData.rows.find(r=>localInput(r[0]).startsWith(date));
    const tr=el("tr",null,table);
    const title=j<2?t(j?"yesterday":"today"):date.slice(5).split("-").reverse().join(".");
    el("th",title,tr);
    counts.push(row?.[1]??0);
    for(const key of dailyKeys){
      const i=dailyData.head.indexOf(key+"_sum");
      const v=i>0 && row?.[i+3]>0 ? row[i] : null;
      const cell=el("td",v==null?"—":number.format(v/(key==="pv_w"?60000:1000)),tr);
      if(v!=null)cell.title=t("recorded")+": "+row[i+3];
    }
  }
  el("small",t("recorded")+": "+counts.join(" / ")+" · "+t("solarEstimate"),body);
}
async function refreshDaily(){
  const now=clockNow();
  if(!now || dailyBusy)return;
  if(days[0]===localInput(now).slice(0,10) && performance.now()-dailyAt<300000)return;
  if(!days.length && performance.now()-dailyAt<300000)return;
  dailyBusy=true;
  const length=$("week").getAttribute("aria-pressed")==="true"?7:2;
  const today=Date.parse(localInput(now).slice(0,10)+"T00:00Z");
  const dates=Array.from({length},(_,j)=>new Date(today-j*86400000).toISOString().slice(0,10));
  try{
    if(!dailyData)showDaily();
    const result=await fetchSeries(parseLocal(dates.at(-1)+"T00:00")+1,now,dailyKeys,1,true);
    if(!result.head.includes("load_wh_sum"))throw Error(t("err"));
    days=dates;
    dailyData=result;
    dailyAt=performance.now();
    showDaily();
  }catch(e){
    dailyAt=performance.now()-270000;
    $("totals").textContent=t("err")+" · "+e.message;
  }finally{
    dailyBusy=false;
    if(length===2 && $("week").getAttribute("aria-pressed")==="true"){
      dailyAt=-Infinity;
      refreshDaily();
    }
  }
}
document.getElementById("week").onclick=()=>{
  const week=$("week").getAttribute("aria-pressed")!=="true";
  $("week").setAttribute("aria-pressed",week);
  showDaily();
  if(week && days.length<7){dailyAt=-Infinity;refreshDaily();}
};

let trendAt=-Infinity, historyBusy=false;
async function refreshHistory(){
  const version=++historyVersion,end=clockNow();
  if(!end || historyBusy)return;
  historyBusy=true;
  const [a,b]=historyRange();
  $("csv-range").href="/history.csv?from="+a+"&to="+b;
  $("range-label").textContent=formatDate(a)+" — "+formatDate(b);
  $("charts").setAttribute("aria-busy","true");
  try{
    const trendsDue=performance.now()-trendAt>=59000;
    const combined=trendsDue && !range && b-a===3600;
    const keys=new Set(selectedFields);
    if(combined)trendKeys.forEach(k=>keys.add(k));
    const series=keys.size?await fetchSeries(a,b,keys,240):{rows:[],head:[]};
    if(version!==historyVersion)return;
    historyResult={...series,a,b};drawHistory();
    if(trendsDue){
      const recent=combined?series:await fetchSeries(end-3600,end,trendKeys,120);
      prepareTrends(recent.head,recent.rows.map(r=>r.map(v=>v==null?"":String(v))));
      $("flow").querySelectorAll(".trend").forEach(drawTrend);
      trendAt=performance.now();
    }
    historyUpdatedAt=performance.now();
  }catch(e){
    historyUpdatedAt=performance.now()-48000;
    $("range-label").textContent=t("err")+" · "+e.message;
    throw e;
  }finally{
    historyBusy=false;
    $("charts").removeAttribute("aria-busy");
    if(version!==historyVersion){
      historyUpdatedAt=-Infinity;
      if(tab==="overview")refreshHistory().catch(fail);
    }else if(tab==="overview" && !$("daily").hidden)refreshDaily();
  }
}
function seriesColor(key) {
  const dark = document.documentElement.classList.contains("dark");
  const colors = dark
    ? ["#73bf69", "#5794f2", "#ffb357", "#b590fa", "#56d1b7"]
    : ["#287e3a", "#2366bd", "#ae5800", "#7951bb", "#04796e"];
  const index = { load_w: 0, grid_v: 1, pv_w: 2, battery_a_calc: 3, battery_v: 1, soc: 4 };
  return colors[index[key] ?? historyKeys.indexOf(key) % colors.length];
}
function drawHistory(){
  if(!historyResult)return;
  const {a,b,head,rows}=historyResult;
  const lastColumn=head.indexOf("last_timestamp");
  const endOf=r=>lastColumn<0?r[0]:r[lastColumn];
  const panels=[];
  let position=rows.length-1;
  const sync=(...args)=>panels.forEach(show=>show(...args));
  // Only the final unpaired card spans both columns. Settle the grid before measuring.
  const cards=new Map([...selectedFields].map(k=>[k,el("article")]));
  $("charts").replaceChildren(...cards.values());
  for(const [k,card] of cards){
    const i=head.indexOf(k);
    el("h2",fieldLabel(k),card);
    const valid=rows.filter(r=>i>0 && r[i]!=null && r[i+3]>0);
    if(!valid.length){el("p",t("noSamples"),card).className="chart-empty";continue;}
    const low=Math.min(...valid.map(r=>r[i+1])), high=Math.max(...valid.map(r=>r[i+2]));
    const count=valid.reduce((n,r)=>n+r[i+3],0);
    const avg=valid.reduce((n,r)=>n+r[i]*r[i+3],0)/count;
    const base=k.replace(/_(min|max)$/,"");
    const unit=base.endsWith("_wh")?"Wh":value(base,1).slice(1).trim();
    const number=new Intl.NumberFormat(lang,{maximumFractionDigits:3});
    const fmt=v=>k==="reset_code" ? resetLabel(v) : number.format(v);
    const plot=el("div",null,card);plot.className="time-plot";
    const canvas=el("canvas",null,plot);
    canvas.tabIndex=0;canvas.setAttribute("aria-label",fieldLabel(k));
    const cursor=el("div",null,plot);cursor.className="chart-cursor";cursor.hidden=true;
    const tip=el("output",null,plot);tip.className="chart-tip";tip.hidden=true;
    const footer=el("small",null,card);footer.className="chart-stats";
    const stats=["reset_code","boot_id"].includes(k)
      ? [[t("lastValue"),valid.at(-1)[i]]] : [["min",low],["Ø",avg],["max",high]];
    for(const [name,v] of stats) {
      const cell=el("span",name+" ",footer);el("strong",fmt(v)+(unit?" "+unit:""),cell);
    }

    const w=canvas.clientWidth, h=canvas.clientHeight;
    if(!w || !h) continue;
    const ratio=Math.min(window.devicePixelRatio||1,3);
    canvas.width=Math.round(w*ratio);canvas.height=Math.round(h*ratio);
    const ctx=canvas.getContext("2d");ctx.scale(ratio,ratio);
    const style=getComputedStyle(card);
    const color = seriesColor(base);
    card.style.setProperty("--series", color);
    const pad=high===low?Math.max(Math.abs(high)*0.05,1):(high-low)*0.08;
    const bottom=low-pad, top=high+pad;
    const ticks=Array.from({length:4},(_,j)=>top-(top-bottom)*j/3);
    const axisFmt=new Intl.NumberFormat(lang,{maximumFractionDigits:2});
    const left=Math.ceil(Math.max(...ticks.map(v=>ctx.measureText(axisFmt.format(v)).width)))+9;
    const right=w-6, floor=h-24, roof=10;
    const x=time=>left+(right-left)*(time-a)/(b-a);
    const y=v=>floor-(floor-roof)*(v-bottom)/(top-bottom);
    ctx.lineWidth=1;ctx.strokeStyle=style.getPropertyValue("--line");ctx.fillStyle=style.getPropertyValue("--mute");
    ctx.textAlign="right";
    for(const v of ticks){
      ctx.fillText(axisFmt.format(v),left-6,y(v));
      ctx.beginPath();ctx.moveTo(left,y(v));ctx.lineTo(right,y(v));ctx.stroke();
    }
    const timeFmt = new Intl.DateTimeFormat(lang, {
      timeZone: zone,
      ...(b-a > 86400 ? {day:"2-digit",month:"2-digit"} : {hour:"2-digit",minute:"2-digit"}),
    });
    const steps = Math.min(6, Math.max(2, Math.floor((right-left)/82)));
    for (let j=0; j<=steps; j++) {
      const time = a + (b-a)*j/steps;
      const px = x(time);
      ctx.beginPath();
      ctx.moveTo(px, roof);
      ctx.lineTo(px, floor);
      ctx.stroke();
      ctx.textAlign = j===0 ? "left" : j===steps ? "right" : "center";
      ctx.fillText(timeFmt.format(time*1000), px, h-9);
    }

    const bucket=Math.max(60,60*Math.ceil((b-a+1)/(240*60)));
    const gradient=ctx.createLinearGradient(0,roof,0,floor);
    gradient.addColorStop(0,color+"50");gradient.addColorStop(1,color+"05");
    let segment=[];
    function paintSegment(){
      if(!segment.length)return;
      ctx.beginPath();
      for(const [j,r] of segment.entries()) j?ctx.lineTo(x(r[0]),y(r[i])):ctx.moveTo(x(r[0]),y(r[i]));
      const first=segment[0],last=segment[segment.length-1];
      if(endOf(last)>last[0])ctx.lineTo(x(endOf(last)),y(last[i]));
      ctx.strokeStyle=color;ctx.lineWidth=2;ctx.stroke();
      ctx.lineTo(x(endOf(last)),floor);ctx.lineTo(x(first[0]),floor);ctx.closePath();ctx.fillStyle=gradient;ctx.fill();
      if(segment.length===1){ctx.fillStyle=color;ctx.fillRect(x(first[0])-1.5,y(first[i])-1.5,3,3);}
      segment=[];
    }
    for(const r of valid){
      const prev=segment[segment.length-1];
      if(prev && (lastColumn>=0 ? r[0]-endOf(prev)>61 :
        r[0]-prev[0]>bucket+1 || prev[i+3]*60<bucket || r[i+3]*60<bucket))paintSegment();
      segment.push(r);
      ctx.fillStyle=color+"80";ctx.fillRect(x(r[0]),y(r[i+2]),1,Math.max(1,y(r[i+1])-y(r[i+2])));
    }
    paintSegment();
    const band=el("div",null,plot);
    band.className="zoom-band";band.hidden=true;
    panels.push((time,row,anchor)=>{
      if(time==null){band.hidden=cursor.hidden=tip.hidden=true;return;}
      const px=x(time);
      band.hidden=anchor==null;
      if(anchor!=null){
        band.style.left=Math.min(x(anchor),px)+"px";
        band.style.width=Math.abs(x(anchor)-px)+"px";
      }
      cursor.style.left=px+"px";cursor.hidden=false;
      const grouped=row?.[i+3]>1 && !["reset_code","boot_id"].includes(k);
      const reading=row?.[i]!=null && row[i+3]>0
        ? (grouped?"Ø ":"")+fmt(row[i])+(unit?" "+unit:"")+
          (grouped?" · min "+fmt(row[i+1])+" / max "+fmt(row[i+2]):"")
        : "—";
      tip.textContent=formatDate(time)+" · "+reading;
      tip.hidden=false;tip.style.left=Math.max(0,Math.min(w-tip.offsetWidth,px+8))+"px";
    });
    const timeAt=e=>Math.round(a+(b-a)*Math.min(1,Math.max(0,
      (e.clientX-canvas.getBoundingClientRect().left-left)/(right-left))));
    let anchor=null;
    function point(event){
      const time=timeAt(event);
      const distance=r=>Math.max(0,r[0]-time,time-endOf(r));
      position=rows.reduce((best,r,j)=>distance(r)<distance(rows[best])?j:best,0);
      const row=rows[position];
      if(anchor!=null)sync(time,null,anchor);
      else if(distance(row)<=(lastColumn>=0?30:bucket/2))sync(row[0],row);
      else sync(time);
    }
    canvas.onpointermove=point;
    canvas.onpointerdown=e=>{
      if(!e.isPrimary || e.button!==0)return;
      point(e);
      if(e.pointerType==="mouse"){anchor=timeAt(e);canvas.setPointerCapture(e.pointerId);}
    };
    canvas.onpointerup=e=>{
      if(anchor==null)return;
      const start=anchor, end=timeAt(e);
      anchor=null;
      if(Math.abs(start-end)>=120 && Math.abs(x(start)-x(end))>6){
        sync();setRange(Math.min(start,end),Math.max(start,end));
      }else point(e);
    };
    canvas.onpointercancel=canvas.onblur=()=>{anchor=null;sync();};
    canvas.onpointerleave=e=>{if(anchor==null && e.pointerType!=="touch")sync();};
    canvas.onkeydown=e=>{
      if(e.key==="Escape"){anchor=null;sync();return;}
      if(!["ArrowLeft","ArrowRight"].includes(e.key))return;
      e.preventDefault();
      position=Math.max(0,Math.min(rows.length-1,position+(e.key==="ArrowLeft"?-1:1)));
      sync(rows[position][0],rows[position]);
    };
  }
}
setInterval(()=>{if(document.getElementById("esp-time"))showClock();},1000);

let chartWidth=0;
new ResizeObserver(([entry])=>{
  const width=entry.contentRect.width;
  if(width!==chartWidth){chartWidth=width;if(width)requestAnimationFrame(drawHistory);}
}).observe(document.getElementById("charts"));
