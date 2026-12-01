"""Build the offline pin-assignment page for the B-R2 hardware handoff.

Usage:
    python -B hardware/handoff/b-r2/build_pin_page.py <output.html> [--pdf <output.pdf> --browser <msedge.exe>]

Reads pins.csv and pin-slots.csv next to this script and writes one self-contained
HTML file (no external resources). The page lets the engineer assign each signal to
an eligible pin; choices persist in the browser and can be exported. With --pdf, a
Chromium-based browser prints the blank (unassigned) page.
"""
import argparse
import csv
import json
import subprocess
from pathlib import Path

HERE = Path(__file__).resolve().parent


def read_csv(name):
    with open(HERE / name, encoding='utf-8-sig', newline='') as f:
        return list(csv.DictReader(f))


def check(pins, slots):
    by_pa = {p['PA']: p for p in pins if p['PA']}
    by_num = {p['脚号']: p for p in pins}
    used = {}
    for s in slots:
        rule = s['规则']
        if rule.startswith('fixed:'):
            key = rule[6:]
            pin = by_pa.get(key) or by_num.get(key)
            assert pin, f'{s["id"]}: unknown fixed pin {key}'
            assert pin['类别'] == '固定功能', f'{s["id"]}: {key} is {pin["类别"]}'
            assert key not in used, f'{s["id"]}: {key} already used by {used[key]}'
            used[key] = s['id']
        else:
            assert rule in ('free', 'hib'), f'{s["id"]}: bad rule {rule}'
        for pa in s['推荐'].split():
            assert by_pa[pa]['类别'] == '自由', f'{s["id"]}: preferred {pa} not free'
    fixed_pins = {p['PA'] or p['脚号'] for p in pins if p['类别'] == '固定功能'}
    missing = fixed_pins - set(used)
    assert not missing, f'fixed pins without a slot: {sorted(missing)}'


def build(out: Path):
    pins = read_csv('pins.csv')
    slots = read_csv('pin-slots.csv')
    check(pins, slots)
    html = TEMPLATE.replace('/*PINS*/[]', json.dumps(pins, ensure_ascii=False)) \
                   .replace('/*SLOTS*/[]', json.dumps(slots, ensure_ascii=False))
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_text(html, encoding='utf-8')
    free = sum(p['类别'] == '自由' for p in pins)
    todo = sum(not s['规则'].startswith('fixed:') for s in slots)
    print(f'{out}: {len(pins)} pins ({free} free), {len(slots)} signals ({todo} to assign)')


def pdf(html: Path, out: Path, browser: str):
    subprocess.run([browser, '--headless', '--disable-gpu', '--no-pdf-header-footer',
                    f'--print-to-pdf={out}', html.resolve().as_uri()], check=True, timeout=120)
    print(out, out.stat().st_size, 'bytes')


TEMPLATE = r'''<!doctype html>
<html lang="zh-CN">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>B-R2 模组选脚</title>
<style>
:root{
  --bg:#f7f7f5; --surface:#ffffff; --ink:#1d1f21; --muted:#5f6368; --line:#d9dad6;
  --free:#1f8a5b; --free-bg:#e3f3ea; --fixed:#2f5fb3; --fixed-bg:#e4ecf9;
  --none:#b04a3a; --none-bg:#f6e3df; --gnd:#8a8d91; --gnd-bg:#ececeb;
  --asg:#7446c4; --asg-bg:#eee6fb; --elig:#d68a00; --elig-bg:#fff1d6;
  --module:#fbfbfa; --antenna:#f1ead8;
}
@media (prefers-color-scheme: dark){
  :root:not([data-theme="light"]){
    --bg:#161718; --surface:#1f2123; --ink:#e8e9ea; --muted:#a4a8ad; --line:#3a3d40;
    --free:#4cc38a; --free-bg:#1d3a2c; --fixed:#7aa2f0; --fixed-bg:#1f2c45;
    --none:#e48876; --none-bg:#45231d; --gnd:#8f9398; --gnd-bg:#2b2d30;
    --asg:#b597f0; --asg-bg:#33284a; --elig:#f0b545; --elig-bg:#44361a;
    --module:#232527; --antenna:#3a3324;
  }
}
:root[data-theme="dark"]{
  --bg:#161718; --surface:#1f2123; --ink:#e8e9ea; --muted:#a4a8ad; --line:#3a3d40;
  --free:#4cc38a; --free-bg:#1d3a2c; --fixed:#7aa2f0; --fixed-bg:#1f2c45;
  --none:#e48876; --none-bg:#45231d; --gnd:#8f9398; --gnd-bg:#2b2d30;
  --asg:#b597f0; --asg-bg:#33284a; --elig:#f0b545; --elig-bg:#44361a;
  --module:#232527; --antenna:#3a3324;
}
*{box-sizing:border-box}
body{margin:0;background:var(--bg);color:var(--ink);
  font:14px/1.55 "Microsoft YaHei","PingFang SC","Noto Sans CJK SC",system-ui,sans-serif}
main{max-width:1320px;margin:0 auto;padding:20px 16px 48px}
h1{font-size:22px;margin:0 0 4px}
h2{font-size:17px;margin:28px 0 8px}
p{margin:4px 0}
.lead{color:var(--muted);max-width:900px}
button{font:inherit;color:inherit}
.status{position:sticky;top:0;z-index:5;background:var(--bg);padding:10px 0 8px;border-bottom:1px solid var(--line);margin:12px 0}
.progress{display:flex;flex-wrap:wrap;align-items:baseline;gap:6px 16px}
.progress .big{font-size:20px;font-weight:700}
.bar{height:6px;background:var(--line);border-radius:3px;margin:6px 0 8px;overflow:hidden}
.bar i{display:block;height:100%;background:var(--asg);width:0}
.types{display:flex;flex-wrap:wrap;gap:6px}
.type{border:1px solid var(--line);background:var(--surface);border-radius:6px;padding:3px 10px;font-size:13px}
.type b{font-variant-numeric:tabular-nums}
.type.done{border-color:var(--asg);color:var(--asg)}
.tools{display:flex;flex-wrap:wrap;gap:6px;margin-top:8px}
.btn{border:1px solid var(--line);background:var(--surface);border-radius:6px;padding:3px 10px;cursor:pointer;font-size:13px}
.btn:hover{border-color:var(--ink)}
.btn.primary{border-color:var(--asg);color:var(--asg)}
.layout{display:grid;grid-template-columns:360px minmax(0,1fr);gap:16px;align-items:start}
.panel{background:var(--surface);border:1px solid var(--line);border-radius:8px}
.list{max-height:calc(100vh - 210px);overflow:auto;position:sticky;top:170px}
.grp{padding:6px 12px 2px;font-weight:700;color:var(--muted);font-size:12px;border-top:1px solid var(--line)}
.grp:first-child{border-top:none}
.slot{display:grid;grid-template-columns:1fr auto;gap:2px 8px;padding:6px 12px;border-left:3px solid transparent}
.slot.active{border-left-color:var(--elig);background:var(--elig-bg)}
.slot.skipped .name{text-decoration:line-through;color:var(--muted)}
.slot .name{font-weight:600;font-family:Consolas,"Cascadia Mono",monospace;font-size:13px}
.slot .meta{grid-column:1/-1;color:var(--muted);font-size:12px}
.slot .act{display:flex;gap:4px;align-items:center;justify-content:flex-end}
.tag{font-size:11px;border-radius:4px;padding:0 5px;border:1px solid var(--line);color:var(--muted);margin-left:4px;font-family:inherit;font-weight:400}
.pinbox{font-family:Consolas,monospace;font-weight:700;color:var(--asg)}
.x{border:none;background:none;cursor:pointer;color:var(--muted);font-size:15px;padding:0 4px}
.x:hover{color:var(--none)}
.fixedlist{padding:8px 12px;font-size:12px;color:var(--muted)}
.fixedlist summary{cursor:pointer;font-weight:700}
.map{padding:8px;overflow:hidden}
.map svg{width:100%;height:auto;display:block}
.maphint{padding:8px 12px 0;min-height:2.2em;color:var(--muted)}
.maphint b{color:var(--elig)}
.legend{display:flex;flex-wrap:wrap;gap:12px;font-size:12px;color:var(--muted);padding:4px 12px}
.sw{display:inline-block;width:11px;height:11px;border-radius:3px;vertical-align:-1px;margin-right:4px;border:1.5px solid}
.sw.free{background:var(--free-bg);border-color:var(--free)} .sw.fixed{background:var(--fixed-bg);border-color:var(--fixed)}
.sw.asg{background:var(--asg-bg);border-color:var(--asg)} .sw.none{background:var(--none-bg);border-color:var(--none)}
.sw.gnd{background:var(--gnd-bg);border-color:var(--gnd)} .sw.elig{background:var(--elig-bg);border-color:var(--elig)}
.pad{cursor:pointer}
.pad rect{stroke-width:1.5}
.pad.free rect{fill:var(--free-bg);stroke:var(--free)}
.pad.fixed rect{fill:var(--fixed-bg);stroke:var(--fixed)}
.pad.asg rect{fill:var(--asg-bg);stroke:var(--asg)}
.pad.none rect{fill:var(--none-bg);stroke:var(--none)}
.pad.gnd rect{fill:var(--gnd-bg);stroke:var(--gnd)}
.pad.elig rect{fill:var(--elig-bg);stroke:var(--elig);stroke-width:3}
.pad.dim{opacity:.25}
.pad.sel rect{stroke-width:3.5}
.pad text{fill:var(--ink);font-size:11px}
.pad text.fn{font-weight:700;font-family:Consolas,"Cascadia Mono",monospace;font-size:10.5px}
.pad.fixed text.fn{fill:var(--fixed)} .pad.asg text.fn{fill:var(--asg)} .pad.none text.fn{fill:var(--none)}
.pad text.num{fill:var(--muted);font-size:9px}
.pad text.star{fill:var(--elig);font-size:13px}
.outline{fill:var(--module);stroke:var(--line);stroke-width:1.5}
.ant{fill:var(--antenna);stroke:var(--line);stroke-dasharray:4 3}
.note{fill:var(--muted);font-size:11px}
.detail{padding:12px;margin-top:12px}
.detail h3{margin:0 0 6px;font-size:16px}
.detail dl{margin:0;display:grid;grid-template-columns:88px 1fr;gap:3px 8px;font-size:13px}
.detail dt{color:var(--muted)} .detail dd{margin:0}
.tablewrap{overflow-x:auto}
table{border-collapse:collapse;width:100%;font-size:12.5px}
th,td{text-align:left;vertical-align:top;padding:5px 8px;border-bottom:1px solid var(--line)}
th{background:var(--bg);white-space:nowrap}
td.mono{font-family:Consolas,monospace;white-space:nowrap}
td.st-asg{color:var(--asg);font-weight:700} td.st-fixed{color:var(--fixed);font-weight:700}
td.st-todo{color:var(--elig);font-weight:700} td.st-skip{color:var(--muted)}
.foot{color:var(--muted);font-size:12px;margin-top:24px}
@media (max-width:900px){.layout{grid-template-columns:1fr}.list{position:static;max-height:none}.status{position:static}}
@media print{
  :root{--bg:#fff;--surface:#fff}
  body{font-size:10.5px}
  main{max-width:none;padding:0}
  .tools,.maphint,.detail,.list,.x{display:none}
  .status{position:static;border:none}
  .layout{grid-template-columns:1fr}
  .panel{border:none}
  .pad.dim{opacity:1}
  h2{page-break-after:avoid} tr{page-break-inside:avoid}
  @page{size:A4;margin:10mm}
}
</style>
</head>
<body>
<main>
<h1>SF32LB52-MOD-1 选脚</h1>
<p class="lead">左边是软件需要的信号。点“分配”，图上会高亮所有能用的脚，再点其中一个就锁定。蓝色是已经固定、不能动的脚；紫色是你已分配的脚。选择会保存在本机浏览器里，下次打开还在；完成后请“导出 CSV”交回，软件按表适配。</p>

<section class="status" aria-live="polite">
  <div class="progress"><span class="big" id="p-big">—</span><span id="p-sub"></span></div>
  <div class="bar"><i id="p-bar"></i></div>
  <div class="types" id="types"></div>
  <div class="tools">
    <button class="btn primary" id="next">分配下一个</button>
    <button class="btn" id="exp-csv">导出 CSV</button>
    <button class="btn" id="exp-json">导出 JSON</button>
    <button class="btn" id="imp-json">导入 JSON</button>
    <button class="btn" id="orient">切换为手册方向</button>
    <button class="btn" id="reset">清空全部选择</button>
    <input type="file" id="imp-file" accept=".json,application/json" hidden>
  </div>
</section>

<div class="layout">
  <div>
    <div class="panel list" id="list"></div>
    <div class="panel detail" id="detail"><h3>脚的详情</h3><p class="lead">点图上任一焊盘查看。</p></div>
  </div>
  <div class="panel">
    <p class="maphint" id="maphint">点左边信号的“分配”开始。</p>
    <div class="legend">
      <span><i class="sw fixed"></i>已固定</span><span><i class="sw asg"></i>已分配</span>
      <span><i class="sw free"></i>可用</span><span><i class="sw elig"></i>当前信号可选</span>
      <span><i class="sw none"></i>模组内部占用</span><span><i class="sw gnd"></i>地</span>
    </div>
    <div class="map"><svg id="svg" role="img" aria-label="模组焊盘图"></svg></div>
  </div>
</div>

<h2>信号清单</h2>
<div class="panel tablewrap"><table id="t-slots"></table></div>

<h2>全部 68 脚</h2>
<div class="panel tablewrap"><table id="t-pins"></table></div>

<p class="foot">依据：思澈《DS5203-SF32LB52-MOD-1 V0.2》表 3-1 等（页码为正文页码），锁定版 SiFli-SDK 的引脚复用矩阵 <code>bf0_pin_const.c</code> 与唤醒定义 <code>bf0_hal_hpaon.c</code>、<code>pmuc.h</code>。I2C1–4、USART1–3、GPTIM1/2、ATIM1 可映射到任意自由脚；可从 Hibernate 唤醒的脚为 PA24–27、PA34–44，PMU 同时最多 2 个引脚唤醒槽。以上为资料和源码核对结论：实测过的只有黄山派上 PA39/40 作 I2C3。坐标为 B-R2 装配坐标（从屏侧看主板 F 面，X 向东、Y 向北）；模组相对手册顶视图旋转 180°，天线朝 −Y。选择只存在本浏览器，换电脑或清缓存会丢，请及时导出。</p>
</main>
<script>
const PINS=/*PINS*/[];
const SLOTS=/*SLOTS*/[];
const KEY='wristflow.b-r2.pinmap.v1';
const CAT={'自由':'free','固定功能':'fixed','不可外用':'none','地':'gnd'};
const INTERNAL={PA12:'FLASH',PA13:'FLASH',PA14:'FLASH',PA15:'FLASH',PA16:'FLASH',PA17:'FLASH',PA22:'XTAL32K',PA23:'XTAL32K'};
const GROUPS=['显示','传感器','电源','输入','输出','音频','调试'];
const S=24, MX=150, MT=130, MB=30, ANT=5;
const byNum=Object.fromEntries(PINS.map(p=>[p['脚号'],p]));
const byPA=Object.fromEntries(PINS.filter(p=>p['PA']).map(p=>[p['PA'],p]));
const FIXED={};              // pin number -> slot
for(const s of SLOTS) if(s['规则'].startsWith('fixed:')){const k=s['规则'].slice(6);FIXED[(byPA[k]||byNum[k])['脚号']]=s;}
const TODO=SLOTS.filter(s=>!s['规则'].startsWith('fixed:'));
let state={assign:{},skip:{}}, active=null, sel=null, manual=false;

function load(){
  try{const raw=localStorage.getItem(KEY); if(raw) apply(JSON.parse(raw));}catch(e){}
}
function save(){ try{localStorage.setItem(KEY,JSON.stringify(state));}catch(e){} }
function apply(obj){
  const next={assign:{},skip:{}}, taken=new Set();
  for(const s of TODO){
    const id=s.id;
    if(obj.skip&&obj.skip[id]&&s['可省略']!=='否'){next.skip[id]=true;continue;}
    const n=obj.assign&&obj.assign[id];
    if(n&&eligible(s,byNum[n],taken)){next.assign[id]=n;taken.add(n);}
  }
  state=next;
}
function owner(num){
  if(FIXED[num]) return FIXED[num];
  for(const s of TODO) if(state.assign[s.id]===num) return s;
  return null;
}
function eligible(s,p,taken){
  if(!p||p['类别']!=='自由') return false;
  if(s['规则']==='hib'&&p['Hibernate唤醒']!=='是') return false;
  if(taken) return !taken.has(p['脚号']);
  const o=owner(p['脚号']); return !o||o.id===s.id;
}
function slotById(id){return SLOTS.find(s=>s.id===id);}
function esc(v){return String(v??'').replace(/[&<>"]/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;'}[c]));}
function skipLabel(s){return s['可省略'].startsWith('可并入')?'并入传感器总线':'不需要';}

function summary(){
  const need=TODO.filter(s=>!state.skip[s.id]);
  const done=need.filter(s=>state.assign[s.id]);
  const free=PINS.filter(p=>p['类别']==='自由').length;
  document.getElementById('p-big').textContent=need.length-done.length?`待分配 ${need.length-done.length} 个信号`:'全部已分配';
  document.getElementById('p-sub').textContent=`已分配 ${done.length} / ${need.length}；占用 ${done.length} / ${free} 个自由脚；另有 ${SLOTS.length-TODO.length} 个固定脚已标在图上`;
  document.getElementById('p-bar').style.width=(need.length?done.length/need.length*100:100)+'%';
  const groups=[
    ['I2C',s=>s['类型']==='I2C'],['中断输入',s=>s['类型']==='中断输入'],['GPIO 输出',s=>s['类型']==='GPIO 输出'],
    ['PWM',s=>s['类型']==='PWM'],['需 Hibernate 唤醒',s=>s['规则']==='hib']];
  let h='';
  for(const [name,f] of groups){
    const all=need.filter(f), d=all.filter(s=>state.assign[s.id]);
    if(!all.length) continue;
    let extra='';
    if(name==='I2C'){const buses=new Set(all.map(s=>s.id.split('_')[0]));extra=`（${buses.size} 路总线，每路 SCL+SDA；最多 4 组）`;}
    h+=`<span class="type${d.length===all.length?' done':''}">${name} <b>${d.length}/${all.length}</b> 脚${extra}</span>`;
  }
  const opt=TODO.filter(s=>s['可省略']!=='否'&&!state.skip[s.id]&&!state.assign[s.id]).length;
  if(opt) h+=`<span class="type">其中 ${opt} 个可省略或可合并</span>`;
  document.getElementById('types').innerHTML=h;
}

function renderList(){
  let h='';
  for(const g of GROUPS){
    const items=TODO.filter(s=>s['分组']===g); if(!items.length) continue;
    h+=`<div class="grp">${g}</div>`;
    for(const s of items){
      const n=state.assign[s.id], sk=state.skip[s.id];
      const tags=[s['类型'],s['规则']==='hib'?'Hibernate 唤醒':'',s['可省略']==='可省略'?'可省略':'',s['可省略'].startsWith('可并入')?'可并入':''].filter(Boolean).map(t=>`<span class="tag">${t}</span>`).join('');
      let act='';
      if(sk) act=`<span class="tag">${skipLabel(s)}</span><button class="x" data-unskip="${s.id}" title="恢复">↺</button>`;
      else if(n) act=`<span class="pinbox">${byNum[n]['PA']}</span><button class="x" data-clear="${s.id}" title="删除这个分配">×</button>`;
      else act=`<button class="btn${active===s.id?' primary':''}" data-pick="${s.id}">${active===s.id?'选择中…':'分配'}</button>`+
               (s['可省略']!=='否'?`<button class="btn" data-skip="${s.id}" title="${skipLabel(s)}">${s['可省略'].startsWith('可并入')?'并入':'不需要'}</button>`:'');
      h+=`<div class="slot${active===s.id?' active':''}${sk?' skipped':''}"><span class="name">${s['信号名']}${tags}</span><span class="act">${act}</span><span class="meta">${esc(s['功能'])}${s['说明']?' · '+esc(s['说明']):''}</span></div>`;
    }
  }
  h+=`<details class="fixedlist"><summary>已固定的 ${SLOTS.length-TODO.length} 个信号（不可改）</summary>${SLOTS.filter(s=>!TODO.includes(s)).map(s=>{const k=s['规则'].slice(6);const p=byPA[k]||byNum[k];return `<div><b>${s['信号名']}</b> → ${p['PA']||p['脚号']+' 脚'}　${esc(s['说明'])}</div>`;}).join('')}</details>`;
  const list=document.getElementById('list'); const top=list.scrollTop; list.innerHTML=h; list.scrollTop=top;
}

function tf(x,y,b){ if(manual){x=b.cx*2-x;y=b.cy*2-y;} return [(x-b.minX)*S+MX,(b.maxY-y)*S+MT]; }
function side(p){let s={'东':'E','西':'W','北':'N'}[p['所在边']]||'I'; return manual?{E:'W',W:'E',N:'S',I:'I'}[s]:s;}
function fnLabel(p){
  const o=owner(p['脚号']); if(o) return o['信号名'];
  if(p['PA']&&INTERNAL[p['PA']]) return INTERNAL[p['PA']];
  return '';
}
function renderMap(){
  const xs=PINS.map(p=>+p['装配X_mm']), ys=PINS.map(p=>+p['装配Y_mm']);
  const b={minX:Math.min(...xs)-1,maxX:Math.max(...xs)+1,minY:Math.min(...ys)-1-ANT,maxY:Math.max(...ys)+1};
  b.cx=(b.minX+b.maxX)/2; b.cy=(b.minY+b.maxY)/2;
  const W=(b.maxX-b.minX)*S+2*MX, H=(b.maxY-b.minY)*S+MT+MB;
  const svg=document.getElementById('svg'); svg.setAttribute('viewBox',`0 0 ${W} ${H}`);
  const [ox1,oy1]=tf(b.minX,b.maxY,b), [ox2,oy2]=tf(b.maxX,b.minY,b);
  let g=`<rect class="outline" x="${Math.min(ox1,ox2)}" y="${Math.min(oy1,oy2)}" width="${Math.abs(ox2-ox1)}" height="${Math.abs(oy2-oy1)}" rx="6"/>`;
  const [ax1,ay1]=tf(b.minX,b.minY+ANT,b), [ax2,ay2]=tf(b.maxX,b.minY,b), ay=Math.min(ay1,ay2), ah=Math.abs(ay2-ay1);
  g+=`<rect class="ant" x="${Math.min(ax1,ax2)}" y="${ay}" width="${Math.abs(ax2-ax1)}" height="${ah}"/>`;
  g+=`<text class="note" x="${W/2}" y="${ay+ah/2+4}" text-anchor="middle">天线区（无焊盘，示意，尺寸以模组手册为准）${manual?'':'· 朝 −Y 板边'}</text>`;
  const [tx,ty]=tf(b.cx,b.cy+3.5,b);
  g+=`<text class="note" x="${tx}" y="${ty}" text-anchor="middle">${manual?'手册顶视图方向（天线朝上）':'B-R2 装配方向（从屏侧看 F 面）'}</text>`;
  const cur=active?slotById(active):null;
  const pref=cur?new Set(cur['推荐'].split(' ').filter(Boolean)):new Set();
  for(const p of PINS){
    const num=p['脚号'], o=owner(num), s=side(p), [x,y]=tf(+p['装配X_mm'],+p['装配Y_mm'],b);
    let c=CAT[p['类别']]; if(o&&c==='free') c='asg';
    const el=cur&&eligible(cur,p);
    const cls=`pad ${el?'elig':c}${cur&&!el&&!(o&&o.id===cur.id)?' dim':''}${sel===num?' sel':''}`;
    const horiz=(s==='E'||s==='W'), inner=(s==='I');
    const w=inner?(p['名称']==='GND'?1.0:0.9)*S:(horiz?1.6:0.7)*S, h=inner?w:(horiz?0.7:1.6)*S;
    const name=p['PA']||({AU_DAC1P_OUT:'DAC1P',AU_DAC1N_OUT:'DAC1N'}[p['名称']]||p['名称']);
    const fn=fnLabel(p); const showFn=fn&&fn!==name;
    const star=el&&pref.has(p['PA'])?'★':'';
    const lab=(anchor)=>`<tspan>${name}</tspan>${showFn?`<tspan class="fn" dx="6">${fn}</tspan>`:''}${star?`<tspan class="star" dx="4">${star}</tspan>`:''}`;
    let t='';
    if(s==='E') t=`<text x="${x+w/2+5}" y="${y+4}">${lab()}</text><text class="num" x="${x-w/2-4}" y="${y+3}" text-anchor="end">${num}</text>`;
    else if(s==='W') t=`<text x="${x-w/2-5}" y="${y+4}" text-anchor="end">${lab()}</text><text class="num" x="${x+w/2+4}" y="${y+3}">${num}</text>`;
    else if(s==='N') t=`<text transform="translate(${x+4},${y-h/2-5}) rotate(-90)">${lab()}</text><text class="num" x="${x}" y="${y+h/2+11}" text-anchor="middle">${num}</text>`;
    else if(s==='S') t=`<text transform="translate(${x-4},${y+h/2+5}) rotate(90)">${lab()}</text><text class="num" x="${x}" y="${y-h/2-4}" text-anchor="middle">${num}</text>`;
    else if(p['名称']!=='GND'){
      const west=(+p['装配X_mm']<-5.98)!==manual;
      t=west?`<text x="${x-w/2-4}" y="${y+4}" text-anchor="end">${lab()}</text>`:`<text x="${x+w/2+4}" y="${y+4}">${lab()}</text>`;
    }
    g+=`<g class="${cls}" data-pin="${num}" tabindex="0"><title>${num} ${esc(name)}${fn?' · '+esc(fn):''}：${esc(p['给工程师的说明'])}</title><rect x="${x-w/2}" y="${y-h/2}" width="${w}" height="${h}" rx="2"/>${t}</g>`;
  }
  svg.innerHTML=g;
  svg.querySelectorAll('.pad').forEach(el=>{
    el.addEventListener('click',()=>onPin(el.dataset.pin));
    el.addEventListener('keydown',e=>{if(e.key==='Enter'||e.key===' '){e.preventDefault();onPin(el.dataset.pin);}});
  });
  const hint=document.getElementById('maphint');
  if(cur){
    const n=PINS.filter(p=>eligible(cur,p)).length;
    hint.innerHTML=`正在分配 <b>${cur['信号名']}</b>（${esc(cur['功能'])}）：可选 ${n} 个脚，已用橙色高亮${pref.size?'，★ 为手册推荐':''}。点脚锁定，按 Esc 取消。${cur['规则']==='hib'?'该信号只能放在可从 Hibernate 唤醒的脚。':''}`;
  } else hint.textContent='点左边信号的“分配”开始；也可以点“分配下一个”。';
}

function renderDetail(){
  const p=byNum[sel]; if(!p) return;
  const o=owner(sel);
  const rows=[['类别',p['类别']],['当前用途',o?`${o['信号名']}（${o['功能']}）${FIXED[sel]?'，固定':''}`:(INTERNAL[p['PA']]?'模组内部占用':'')],
    ['说明',p['给工程师的说明']],['可映射串行',p['可映射串行']],['可映射 PWM',p['可映射PWM']],
    ['固定位置复用',p['固定位置复用']],['模拟输入',p['模拟输入']],['Hibernate 唤醒',p['Hibernate唤醒']],
    ['旧参考稿用途',p['旧参考稿用途（仅参考）']],['手册页',p['手册页']]].filter(r=>r[1]);
  const clear=o&&!FIXED[sel]?`<p style="margin-top:8px"><button class="btn" data-clear="${o.id}">删除这个分配</button></p>`:'';
  document.getElementById('detail').innerHTML=`<h3>${esc(p['PA']||p['名称'])} · ${esc(sel)} 脚</h3><dl>${rows.map(r=>`<dt>${esc(r[0])}</dt><dd>${esc(r[1])}</dd>`).join('')}</dl>${clear}`;
}

function renderTables(){
  const st=s=>{
    if(!TODO.includes(s)){const k=s['规则'].slice(6);const p=byPA[k]||byNum[k];return ['固定','st-fixed',p['PA']||'',p['脚号']];}
    if(state.skip[s.id]) return [skipLabel(s),'st-skip','',''];
    const n=state.assign[s.id]; return n?['已分配','st-asg',byNum[n]['PA'],n]:['待分配','st-todo','',''];
  };
  let h='<thead><tr><th>信号</th><th>功能</th><th>类型</th><th>状态</th><th>PA</th><th>模组脚</th><th>唤醒</th><th>说明</th><th>旧参考稿（仅参考）</th></tr></thead><tbody>';
  for(const g of GROUPS) for(const s of SLOTS.filter(x=>x['分组']===g)){
    const [t,c,pa,n]=st(s);
    h+=`<tr><td class="mono">${s['信号名']}</td><td>${esc(s['功能'])}</td><td>${esc(s['类型'])}</td><td class="${c}">${t}</td><td class="mono">${pa}</td><td class="mono">${n}</td><td>${esc(s['唤醒'])}</td><td>${esc(s['说明'])}</td><td class="mono">${esc(s['旧参考稿用脚'])}</td></tr>`;
  }
  document.getElementById('t-slots').innerHTML=h+'</tbody>';
  let q='<thead><tr><th>脚</th><th>名称</th><th>类别</th><th>当前用途</th><th>说明</th><th>模拟</th><th>Hibernate</th><th>固定位置复用</th><th>手册页</th></tr></thead><tbody>';
  for(const p of PINS){const o=owner(p['脚号']);q+=`<tr><td class="mono">${p['脚号']}</td><td class="mono">${esc(p['PA']||p['名称'])}</td><td>${esc(p['类别'])}</td><td class="mono">${o?o['信号名']:(INTERNAL[p['PA']]||'')}</td><td>${esc(p['给工程师的说明'])}</td><td>${esc(p['模拟输入'])}</td><td>${esc(p['Hibernate唤醒'])}</td><td>${esc(p['固定位置复用'])}</td><td>${esc(p['手册页'])}</td></tr>`;}
  document.getElementById('t-pins').innerHTML=q+'</tbody>';
}

function render(){summary();renderList();renderMap();renderTables();if(sel)renderDetail();}
function onPin(num){
  const cur=active?slotById(active):null;
  if(cur&&eligible(cur,byNum[num])){
    state.assign[cur.id]=num; delete state.skip[cur.id]; save(); active=null; sel=num; render(); return;
  }
  sel=num; render();
}
document.addEventListener('click',e=>{
  const t=e.target.closest('[data-pick],[data-clear],[data-skip],[data-unskip]'); if(!t) return;
  if(t.dataset.pick){active=active===t.dataset.pick?null:t.dataset.pick;}
  if(t.dataset.clear){delete state.assign[t.dataset.clear];save();}
  if(t.dataset.skip){state.skip[t.dataset.skip]=true;delete state.assign[t.dataset.skip];if(active===t.dataset.skip)active=null;save();}
  if(t.dataset.unskip){delete state.skip[t.dataset.unskip];save();}
  render();
});
document.addEventListener('keydown',e=>{if(e.key==='Escape'&&active){active=null;render();}});
document.getElementById('next').addEventListener('click',()=>{
  const s=TODO.find(x=>!state.assign[x.id]&&!state.skip[x.id]); active=s?s.id:null; render();
  if(s) document.querySelector(`[data-pick="${s.id}"]`)?.scrollIntoView({block:'nearest'});
});
document.getElementById('orient').addEventListener('click',e=>{
  manual=!manual; e.currentTarget.textContent=manual?'切换为 B-R2 装配方向':'切换为手册方向'; renderMap();
});
document.getElementById('reset').addEventListener('click',()=>{
  if(confirm('清空全部分配和“不需要／并入”标记？固定脚不受影响。')){state={assign:{},skip:{}};active=null;save();render();}
});
function download(name,text,type){
  const a=document.createElement('a'); a.href=URL.createObjectURL(new Blob([text],{type}));
  a.download=name; document.body.appendChild(a); a.click(); a.remove(); setTimeout(()=>URL.revokeObjectURL(a.href),1000);
}
const stamp=()=>new Date().toISOString().slice(0,10);
document.getElementById('exp-csv').addEventListener('click',()=>{
  const rows=[['信号','功能','类型','状态','PA','模组脚','唤醒','说明']];
  for(const s of SLOTS){
    let st,pa='',n='';
    if(!TODO.includes(s)){const k=s['规则'].slice(6);const p=byPA[k]||byNum[k];st='固定';pa=p['PA'];n=p['脚号'];}
    else if(state.skip[s.id]) st=skipLabel(s);
    else if(state.assign[s.id]){st='已分配';n=state.assign[s.id];pa=byNum[n]['PA'];}
    else st='待分配';
    rows.push([s['信号名'],s['功能'],s['类型'],st,pa,n,s['唤醒'],s['说明']]);
  }
  const csv='﻿'+rows.map(r=>r.map(v=>/[",\n]/.test(v)?`"${String(v).replace(/"/g,'""')}"`:v).join(',')).join('\r\n');
  download(`B-R2-选脚-${stamp()}.csv`,csv,'text/csv;charset=utf-8');
});
document.getElementById('exp-json').addEventListener('click',()=>{
  download(`B-R2-选脚-${stamp()}.json`,JSON.stringify({format:KEY,saved:new Date().toISOString(),...state},null,2),'application/json');
});
document.getElementById('imp-json').addEventListener('click',()=>document.getElementById('imp-file').click());
document.getElementById('imp-file').addEventListener('change',async e=>{
  const f=e.target.files[0]; if(!f) return;
  try{apply(JSON.parse(await f.text()));save();active=null;render();}catch(err){alert('导入失败：不是本页导出的 JSON。');}
  e.target.value='';
});
load();
{const m=location.hash.match(/^#pick=(\w+)$/); if(m&&TODO.some(s=>s.id===m[1])) active=m[1];}
render();
</script>
</body>
</html>
'''

if __name__ == '__main__':
    ap = argparse.ArgumentParser()
    ap.add_argument('html', type=Path)
    ap.add_argument('--pdf', type=Path)
    ap.add_argument('--browser')
    a = ap.parse_args()
    build(a.html)
    if a.pdf:
        if not a.browser:
            ap.error('--pdf requires --browser')
        pdf(a.html, a.pdf, a.browser)
