// FoolCards-n v2 visual prototype generator.
// Run with Node.js and the sharp package available in NODE_PATH.
// This file produces local SVG masters and deterministic PNG review exports.
const fs = require('node:fs');
const path = require('node:path');
const sharp = require('sharp');

const ROOT = __dirname;
const OUT = path.join(ROOT, 'screens');
const CARDS = path.join(ROOT, 'cards');
const SRC_MANIFEST = path.resolve(ROOT, '..', 'cards_manifest.json');
const manifest = JSON.parse(fs.readFileSync(SRC_MANIFEST, 'utf8'));
fs.mkdirSync(OUT, { recursive: true });
fs.mkdirSync(CARDS, { recursive: true });

const W = 1920, H = 1080;
const C = {
  ink: '#07151F', deep: '#0A202A', table: '#0E3A3B', table2: '#12494A',
  gold: '#D8B875', goldBright: '#F2D99C', cream: '#F5F1E7', muted: '#9CAFAC',
  line: '#315653', teal: '#76DBCC', pink: '#D98D8B', paper: '#F4F0E7',
  raised: '#17363A', navy: '#0D252E', pale: '#E6E2D6', red: '#E7847F',
};
const SUITS = {
  swords: { cn: '宝剑', mark: '✦', color: '#5E9BE5', bright: '#94C8FF', dark: '#173B67', motif: '剑', word: '锋芒' },
  cups:   { cn: '奖杯', mark: '❧', color: '#D87986', bright: '#F5A2A3', dark: '#67303D', motif: '杯', word: '涌泉' },
  wands:  { cn: '权杖', mark: '✳', color: '#5BAF91', bright: '#92DEC0', dark: '#1F594A', motif: '芽', word: '新生' },
  stars:  { cn: '星星', mark: '✧', color: '#C99C57', bright: '#F0D293', dark: '#684A26', motif: '星', word: '微光' },
};
const esc = s => String(s ?? '').replace(/[&<>"']/g, c => ({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&apos;'}[c]));
const num = n => Number(n.toFixed(2));
const q = s => String(s).replace(/'/g, '&apos;');
function t(x,y,label,size=20,fill=C.cream,weight=500,anchor='start',family="'Microsoft YaHei UI','Microsoft YaHei',sans-serif",extra='') {
  return `<text x="${x}" y="${y}" font-family="${family}" font-size="${size}" font-weight="${weight}" fill="${fill}" text-anchor="${anchor}" ${extra}>${esc(label)}</text>`;
}
function r(x,y,w,h,fill,rad=14,stroke='none',sw=1,extra='') { return `<rect x="${x}" y="${y}" width="${w}" height="${h}" rx="${rad}" fill="${fill}" stroke="${stroke}" stroke-width="${sw}" ${extra}/>`; }
function ln(x1,y1,x2,y2,color=C.line,sw=1,extra='') { return `<path d="M${x1} ${y1}L${x2} ${y2}" fill="none" stroke="${color}" stroke-width="${sw}" ${extra}/>`; }
function circle(x,y,rad,fill,stroke='none',sw=1,extra='') {return `<circle cx="${x}" cy="${y}" r="${rad}" fill="${fill}" stroke="${stroke}" stroke-width="${sw}" ${extra}/>`;}
function button(x,y,w,h,label,primary=false,small=false) {
  const fill=primary?'url(#gold)':'#102B32', stroke=primary?C.goldBright:'#496B66', col=primary?C.ink:C.cream;
  return `${r(x,y,w,h,fill,small?10:15,stroke,1.4,primary?'filter="url(#softShadow)"':'')}${t(x+w/2,y+h/2+(small?5:7),label,small?14:17,col,700,'middle')}`;
}
function background(title,step='UI PROTOTYPE  /  FOOLCARDS N') {
 return `<defs>
  <linearGradient id="bg" x1="0" y1="0" x2="1" y2="1"><stop stop-color="#081923"/><stop offset=".58" stop-color="#0B252D"/><stop offset="1" stop-color="#07131D"/></linearGradient>
  <radialGradient id="tableGlow"><stop stop-color="#19514A" stop-opacity=".8"/><stop offset="1" stop-color="#0B2229" stop-opacity="0"/></radialGradient>
  <linearGradient id="gold" x1="0" y1="0" x2="1" y2="1"><stop stop-color="#F4DCA1"/><stop offset=".5" stop-color="#D5AD63"/><stop offset="1" stop-color="#B57C36"/></linearGradient>
  <linearGradient id="panel" x1="0" y1="0" x2="0" y2="1"><stop stop-color="#17373A"/><stop offset="1" stop-color="#0B222A"/></linearGradient>
  <linearGradient id="mutedPanel" x1="0" y1="0" x2="1" y2="1"><stop stop-color="#183336"/><stop offset="1" stop-color="#10282E"/></linearGradient>
  <filter id="softShadow" x="-30%" y="-30%" width="160%" height="180%"><feDropShadow dx="0" dy="11" stdDeviation="13" flood-color="#000" flood-opacity=".32"/></filter>
  <filter id="cardShadow" x="-25%" y="-25%" width="150%" height="160%"><feDropShadow dx="0" dy="7" stdDeviation="7" flood-color="#000" flood-opacity=".34"/></filter>
  <pattern id="grain" width="52" height="52" patternUnits="userSpaceOnUse"><circle cx="2" cy="8" r=".8" fill="#D4C393" opacity=".12"/><circle cx="31" cy="41" r=".7" fill="#B2D0BA" opacity=".12"/></pattern>
  <pattern id="guilloche" width="44" height="44" patternUnits="userSpaceOnUse"><path d="M0 22Q11 0 22 22T44 22M0 22Q11 44 22 22T44 22" fill="none" stroke="#D1B36C" stroke-opacity=".22" stroke-width=".7"/></pattern>
 </defs>
 <rect width="${W}" height="${H}" fill="url(#bg)"/><rect width="${W}" height="${H}" fill="url(#grain)"/>
 <ellipse cx="950" cy="540" rx="750" ry="580" fill="url(#tableGlow)"/>
 <circle cx="960" cy="540" r="470" fill="none" stroke="#8FC6A7" stroke-opacity=".055" stroke-width="1"/>
 <circle cx="960" cy="540" r="445" fill="none" stroke="#D0AF66" stroke-opacity=".08" stroke-width="1" stroke-dasharray="2 10"/>
 <path d="M64 124H1856" stroke="#C7AA6D" stroke-opacity=".28"/><path d="M64 1000H1856" stroke="#C7AA6D" stroke-opacity=".18"/>
 ${t(70,57,step,11,C.teal,700,'start',"'Microsoft YaHei UI',sans-serif",'letter-spacing="2.5"')}
 ${t(70,96,title,27,C.cream,700)}
 ${t(1850,1024,'FOOLCARDS-N  /  VISUAL REVIEW  /  示例画面',11,'#90A29D',500,'end',"'Microsoft YaHei UI',sans-serif",'letter-spacing="1"')}`;
}
function shell(title, step) {return `<svg xmlns="http://www.w3.org/2000/svg" width="${W}" height="${H}" viewBox="0 0 ${W} ${H}" role="img" aria-labelledby="screen-title"><title id="screen-title">${esc(title)}</title>${background(title,step)}`;}
function arenaPanel(x,y,w,h,index,name,effect,scoreL,scoreR,accent='#73D4C1') {
  let s=`<g>${r(x,y,w,h,'url(#panel)',19,'#496A62',1.2,'filter="url(#softShadow)"')}${r(x+1,y+1,w,h,'url(#guilloche)',18,'none',0,'opacity=".34"')}`;
  s+=t(x+24,y+36,`0${index}`,12,C.goldBright,700)+t(x+64,y+38,name,22,C.cream,700);
  s+=t(x+w-24,y+35,'场地效果',11,C.muted,500,'end')+t(x+24,y+66,effect,14,'#C2CCC1',500);
  s+=ln(x+20,y+81,x+w-20,y+81,'#698276',.7);
  s+=t(x+24,y+110,'场地当前比分',11,C.muted,500)+t(x+w-22,y+110,'竞逐中',11,accent,700,'end');
  s+=t(x+30,y+147,String(scoreL),25,C.cream,700)+t(x+w-30,y+147,String(scoreR),25,'#BCC5C1',700,'end');
  s+=r(x+90,y+129,w-180,6,'#294246',3)+r(x+90,y+129,(w-180)*Math.max(.2,Math.min(.82,.46+(scoreL-scoreR)/180)),6,accent,3);
  s+=t(x+24,y+160,'玩家',10,C.teal,600)+t(x+w-22,y+160,'AI 对手',10,'#C9C3AF',600,'end');
  s+=ln(x+20,y+179,x+w-20,y+179,'#698276',.7);
  return s+`</g>`;
}
function miniatureCard(x,y,rank,suitId,scale=1,selected=false) {
 const st=SUITS[suitId]||SUITS.stars; const w=84*scale,h=120*scale;
 return `<g transform="translate(${x} ${y}) scale(${scale})">${r(0,0,84,120,'#F3EFE3',8,selected?C.goldBright:'#B7AA8F',selected?3:1.2,'filter="url(#cardShadow)"')}${r(5,5,74,110,'none',6,st.color,1)}${t(13,23,rank,16,st.color,700)}${t(13,39,st.mark,13,st.color,700)}${circle(42,66,19,st.dark,'#D9BF82',1)}${t(42,72,st.mark,20,st.bright,700,'middle')}${t(42,104,st.cn,9,'#5C564B',600,'middle')}${selected?`<path d="M42 1L48 8H36Z" fill="${C.goldBright}"/>`:''}</g>`;
}
function miniatureBack(x,y,scale=1) {
 return `<g transform="translate(${x} ${y}) scale(${scale})">${r(0,0,84,120,'#10262C',8,'#B99A59',1.2,'filter="url(#cardShadow)"')}${r(5,5,74,110,'url(#guilloche)',6,'#91A38D',.7)}${circle(42,59,25,'#162D32','#D6B875',1)}${circle(42,59,20,'none','#8DA98D',.7,'stroke-dasharray="1.5 3"')}${t(42,67,'✧',22,C.goldBright,700,'middle')}${t(42,101,'FOOLCARDS',8,'#D5CCAE',500,'middle',"'Microsoft YaHei UI',sans-serif",'letter-spacing="1"')}</g>`;
}
function handRow(items,x,y,scale=1,selectedIndex=-1) {
 return items.map((d,i)=>miniatureCard(x+i*(90*scale),y+(i===selectedIndex?-9:0),d[0],d[1],scale,i===selectedIndex)).join('');
}
function pill(x,y,w,label,dot=C.teal) { return `${r(x,y,w,27,'#102A30',13,'#3E615B',1)}${circle(x+13,y+13.5,3,dot)}${t(x+25,y+18,label,11,'#CAD2C9',600)}`; }

function screenHome() {
 let s=shell('01 主菜单','01  /  MAIN MENU');
 s+=`<path d="M1170 200C1440 40 1800 210 1810 535C1820 820 1510 950 1270 855C1050 770 1060 360 1170 200Z" fill="#0D3538" stroke="#B99555" stroke-opacity=".45"/>
 <path d="M1190 247C1400 115 1714 246 1741 524C1762 733 1534 867 1333 788C1151 716 1090 397 1190 247Z" fill="url(#guilloche)" opacity=".7"/>`;
 s+=t(124,274,'牌局，在星辰之间展开',14,C.teal,700,'start',"'Microsoft YaHei UI',sans-serif",'letter-spacing="3"');
 s+=t(119,374,'FOOL',98,C.cream,700,'start',"Georgia,'Times New Roman',serif",'letter-spacing="3"')+t(125,427,'CARDS  /  N EDITION',23,C.goldBright,600,'start',"Georgia,'Times New Roman',serif",'letter-spacing="5"');
 s+=ln(126,466,556,466,C.gold,1.3)+t(126,515,'三路牌桌 · 星象博弈',26,C.cream,600)+t(126,553,'在公开场地与有限手牌之间，',16,'#BBC8C0')+t(126,583,'为下一张牌留下余地。',16,'#BBC8C0');
 s+=button(126,630,330,65,'开始新对局',true)+t(474,671,'→',23,C.ink,700,'middle');
 const menu=[['01','继续对局','从本地对局继续'],['02','牌型图鉴','查看牌面与组合说明'],['03','牌组一览','浏览本局已见卡牌'],['04','设置','画面与声音偏好']];
 menu.forEach((a,i)=>{let y=725+i*61;s+=r(126,y,432,51,'#10262B',10,'#35524D',1)+t(148,y+32,a[0],11,C.gold,700)+t(188,y+32,a[1],16,C.cream,600)+t(526,y+31,'›',21,C.muted,400,'middle')});
 s+=`<g filter="url(#softShadow)"><g transform="translate(1210 250) rotate(-13 145 225)">${cardMiniArtwork('joker_small',155,222)}</g><g transform="translate(1353 225) rotate(1 145 225)">${cardMiniArtwork('swords_K',155,222)}</g><g transform="translate(1511 267) rotate(15 145 225)">${cardMiniArtwork('stars_A',155,222)}</g></g>`;
 s+=pill(1248,780,142,'54 张标准牌',C.teal)+pill(1404,780,142,'4 类星象花色',C.goldBright)+pill(1560,780,142,'3 处争夺场地','#8AD0AF');
 s+=t(124,972,'N EDITION  /  视觉原型',11,'#80928C',500,'start',"'Microsoft YaHei UI',sans-serif",'letter-spacing="2"');
 return s+'</svg>';
}
function cardMiniArtwork(id,w,h) {
 const e=manifest.find(a=>a.id===id); if(!e)return r(0,0,w,h,'#15282B',10,C.gold,1);
 const inner=cardSVG(e).replace(/^<svg[^>]*>/,'').replace(/<\/svg>\s*$/,'');
 return `<svg x="0" y="0" width="${w}" height="${h}" viewBox="0 0 360 520">${inner}</svg>`;
}
function screenBoard(interaction=false) {
 let s=shell(interaction?'03 出牌与目标选择':'02 对局主界面',interaction?'03  /  SELECT & PLACE':'02  /  MATCH HUD');
 s+=`${r(675,34,570,58,'#0B2028',15,C.gold,1.2)}${t(709,71,'回合',13,C.muted,600)}${t(758,74,'02',26,C.goldBright,700)}${t(792,70,'/',14,C.muted)}${t(813,74,'04',26,C.cream,700)}${ln(864,48,864,79,'#45655D',1)}${t(887,70,'本局进度',12,C.muted,600)}${r(965,56,205,7,'#263F40',3)}${r(965,56,104,7,C.teal,3)}${t(1170,71,'2 / 4',12,C.cream,700,'end')}
  ${t(1686,70,'對手  ·  AI',12,C.muted,600)}${t(1814,73,'⟡',23,C.goldBright,700,'middle')}`;
 s+=arenaPanel(92,157,540,241,1,'琥珀港','每张星辰牌触发条件待揭晓',84,76,'#E5C47F');
 s+=arenaPanel(690,157,540,241,2,'雾林之径','已公开效果 · 演示示例',95,62,'#80D7B8');
 s+=arenaPanel(1288,157,540,241,3,'长夜圣所','效果说明可随时展开',71,88,'#9AC1F0');
 const boardCards=[['swords_9','cups_4','stars_K','wands_7','cups_J','swords_3'],['wands_A','stars_6','swords_Q','cups_9','stars_K','wands_4'],['cups_K','wands_3','stars_10','swords_2','wands_Q','cups_5']];
 for(let a=0;a<3;a++){
  let x=119+a*598;
  const cols=[x+20,x+180,x+340], tags=['公共牌','玩家暂存','对手手牌'];
  cols.forEach((cx,i)=>s+=t(cx+63,435,tags[i],11,i===1?C.teal:i===2?'#C5B794':C.muted,600,'middle'));
  for(let side=0;side<2;side++){let id=boardCards[a][side], c=manifest.find(m=>m.id===id);s+=miniatureCard(cols[0]+side*66,451,c.rank,c.suit,.73,false);}
  for(let side=0;side<2;side++){let id=boardCards[a][2+side], c=manifest.find(m=>m.id===id);s+=miniatureCard(cols[1]+side*66,451,c.rank,c.suit,.73,interaction&&a===1&&side===0);}
  s+=miniatureBack(cols[2],451,.73)+miniatureBack(cols[2]+66,451,.73);
  s+=t(cols[0]+4,572,'场地公开信息',10,'#90A19A',500)+t(cols[1]+4,572,'当前投入',10,C.teal,600)+t(cols[2]+4,572,'牌面信息隐藏',10,'#90A19A',500);
  s+=ln(x-20,600,x+435,600,'#516D61',.8);
  if(interaction&&a===1){s+=r(x-24,415,488,203,'none',16,C.teal,2,'stroke-dasharray="7 6"')+t(x+227,618,'目标场地预览',10,C.teal,600,'middle');}
 }
 s+=`${r(92,658,1236,274,'url(#mutedPanel)',21,'#3B5C55',1.2,'filter="url(#softShadow)"')}${t(122,698,'玩家手牌',19,C.cream,700)}${t(1300,698,'07 张 · 演示',12,C.muted,600,'end')}`;
 let hand=['swords_4','cups_A','wands_8','stars_5','swords_J','cups_10','joker_big'];
 const items=hand.map(id=>{let c=manifest.find(m=>m.id===id);return[c.rank,c.suit]});
 s+=handRow(items,126,731,1.18,interaction?4:-1);
 s+=`${t(1391,694,'本回合',12,C.muted,600)}${t(1388,735,'已出',12,C.muted,500)}${t(1800,735,'0  /  2',23,C.cream,700,'end')}${ln(1375,758,1802,758,'#557065',1)}
 ${t(1388,797,'换牌次数',12,C.muted,500)}${t(1800,797,'05',20,C.goldBright,700,'end')}${t(1388,837,'对局计时',12,C.muted,500)}${t(1800,837,'00:44',20,C.cream,700,'end')}
 ${button(1380,868,184,45,'撤回上一步',false,true)}${button(1579,868,225,45,'结束回合',true,true)}
 ${pill(1392,934,118,'空格 结束回合',C.gold)}${pill(1521,934,111,'R  撤回','#7EC7B7')}${pill(1643,934,162,'Esc  暂停','#DDA77D')}`;
 if(interaction){
   s+=`${r(92,642,1236,310,'#0C191F',16,'#D8B875',1.1,'opacity=".96" filter="url(#softShadow)"')}${t(120,681,'已选中 · 宝剑 J',20,C.goldBright,700)}${t(120,712,'点击目标场地放置，或按 Esc 取消。提交前可撤回。',13,'#CAD0C4')}`;
   s+=miniatureCard(122,743,'J','swords',1.23,true)+t(260,782,'当前手牌',12,C.muted)+t(260,818,'牌面 · 宝剑 J',18,C.cream,600)+t(260,848,'预估变化以演示数值显示',12,'#D2C39D');
   s+=`${ln(502,720,502,923,'#526861',1)}${t(535,758,'选择目标',12,C.muted,600)}${t(535,798,'雾林之径',21,C.teal,700)}${t(535,833,'当前分数差',12,C.muted)}${t(535,872,'+ 12',25,C.cream,700)}${t(535,904,'确认后进入待提交区',11,'#C2CDC4')}`;
   s+=button(930,860,339,56,'放置到雾林之径',true);
   s+=t(1780,968,'交互状态示意  /  规则结算待实现',11,'#90A29D',500,'end');
 }
 return s+'</svg>';
}
function screenEffects() {
 let s=shell('04 场地效果说明','04  /  EFFECT DETAIL');
 s+=arenaPanel(126,205,522,231,1,'琥珀港','星辰花色 · 演示条件',88,78,'#E5C47F')+arenaPanel(698,205,522,231,2,'雾林之径','等待效果揭晓',95,62,'#80D7B8')+arenaPanel(1270,205,522,231,3,'长夜圣所','宝剑花色 · 演示条件',71,88,'#9AC1F0');
 s+=r(459,360,1002,514,'#08161E',25,'#A88951',1.7,'filter="url(#softShadow)"')+r(470,371,980,492,'url(#panel)',18,'#526D5F',.8);
 s+=t(510,422,'場  地  札  記',12,C.goldBright,700,'start',"'Microsoft YaHei UI',sans-serif",'letter-spacing="4"')+t(510,472,'雾林之径',37,C.cream,700)+pill(1196,423,208,'公开效果 · 示例状态',C.teal);
 s+=ln(510,495,1406,495,'#537267',1)+t(510,548,'聚星回响',20,C.teal,700)+t(510,587,'本局中已出现的效果说明放在这里，内容按规则决议更新。',15,'#D1D4C8')+t(510,616,'当前画面展示 UI 信息层级，不承诺牌型判定、倍率或触发时点。',12,'#A4B1A8');
 s+=`${r(510,656,858,132,'#0A2128',13,'#38594F',1)}${t(535,688,'效果信息',11,C.muted,600)}${t(535,726,'对象',12,'#D8DED4')}${t(696,726,'本场地牌面',13,C.cream,600)}${t(925,726,'状态',12,'#D8DED4')}${t(1062,726,'公开  ·  未确认计算规则',12,C.goldBright,600)}${t(535,759,'查阅说明时牌局输入暂停。关闭后返回当前选择状态。',11,'#9DAC9F')}`;
 s+=button(1134,806,230,43,'返回牌桌',true,true)+t(1339,842,'×',18,C.cream,500,'middle');
 s+=t(510,824,'按 Esc 或点击遮罩外区域关闭',11,C.muted);
 return s+'</svg>';
}
function screenRules() {
 let s=shell('05 牌型图鉴','05  /  HAND REFERENCE');
 s+=`${r(125,176,1670,736,'#0A1C24',25,'#9C7F4B',1.2,'filter="url(#softShadow)"')}${t(166,226,'牌型图鉴',30,C.cream,700)}${t(166,255,'查看卡牌组合与示例 · 排序及分值随规则冻结调整',13,C.muted)}${pill(1506,205,217,'规则候选 · 评审中',C.goldBright)}`;
 const rows=[['完美同色序列','同一花色连续五张'],['完美序列','连续五张高位序列'],['同色序列','连续点数且同一花色'],['四骑士','同点数的四张牌'],['满座','三张同点加一对'],['同色','五张同一花色'],['序列','连续点数组合'],['三贤者','三张同点数'],['双偶星','两组不同对子'],['偶星','一组相同点数']];
 rows.forEach((it,i)=>{let col=i%2,row=Math.floor(i/2),x=166+col*800,y=288+row*112;
   s+=`${r(x,y,756,92,'url(#mutedPanel)',12,'#3A5951',1)}${r(x+13,y+15,36,58,'#0B1C23',8,'#9B865C',.8)}${t(x+31,y+42,String(i+1).padStart(2,'0'),11,C.goldBright,700,'middle')}${t(x+68,y+35,it[0],17,C.cream,700)}${t(x+68,y+62,it[1],12,C.muted,500)}${t(x+723,y+49,'示例',10,C.teal,600,'end')}`;
   const demoIds=i<3?['stars_9','stars_10','stars_J']:i===3?['swords_7','cups_7','stars_7']:['wands_A','cups_6','swords_K'];
   demoIds.forEach((id,j)=>{let card=manifest.find(c=>c.id===id);s+=miniatureCard(x+564+j*48,y+17,card.rank,card.suit,.46)});
 });
 s+=t(166,878,'牌型文本取自重构候选规则，牌型边界、先后顺序与奖励仍须通过 G0。',11,'#A8B3AA');
 s+=button(1536,851,188,43,'回到牌桌',true,true);
 return s+'</svg>';
}
function screenDeck() {
 let s=shell('06 牌组一览','06  /  DECK INVENTORY');
 s+=`${r(106,168,1708,776,'#0B1B23',24,'#9D8150',1.2,'filter="url(#softShadow)"')}${t(150,222,'牌组一览',29,C.cream,700)}${t(150,251,'当前对局可见卡牌与牌库状态',13,C.muted)}${pill(1530,195,225,'示例：已见 21 / 54',C.teal)}
 ${r(148,282,1624,52,'#10282E',10,'#36574F',1)}${t(174,315,'按花色查看',12,C.muted,600)}${pill(303,294,106,'宝剑',SUITS.swords.color)}${pill(424,294,106,'圣杯',SUITS.cups.color)}${pill(545,294,106,'权杖',SUITS.wands.color)}${pill(666,294,106,'星辰',SUITS.stars.color)}${t(1739,315,'显示隐藏牌身份：关闭',11,C.muted,500,'end')}`;
 for(let row=0;row<4;row++){
  let y=370+row*128, sid=['swords','cups','wands','stars'][row], st=SUITS[sid];
  s+=`${r(148,y,1624,108,'#0E252A',12,'#35554E',.9)}${r(164,y+16,45,58,st.dark,9,st.color,1)}${t(186,y+52,st.mark,22,st.bright,700,'middle')}${t(224,y+43,st.cn,15,C.cream,700)}${t(224,y+67,'13 张',10,C.muted,500)}`;
  let ranks=manifest.filter(c=>c.suit===sid).map(c=>c.rank);
  ranks.forEach((rk,j)=>{
   let xx=332+j*101;const visible=(j+(row*3))%4!==1;const chosen=visible&&j===(row*2+2)%13;
   if(!visible){s+=`${r(xx,y+17,74,74,'#11262A',7,'#2B4944',.8)}${t(xx+37,y+62,'•••',12,'#779086',600,'middle')}${t(xx+37,y+83,'未知',9,'#63776E',500,'middle')}`;return;}
   s+=`${r(xx,y+13,77,80,'#F3F0E8',7,chosen?C.goldBright:'#BEB298',chosen?2.5:1)}${t(xx+13,y+38,rk,15,st.color,700)}${t(xx+37,y+60,st.mark,21,st.color,700,'middle')}${circle(xx+66,y+27,3,chosen?C.gold:'#7A9D7D')}${t(xx+38,y+84,chosen?'已揭示':'已公开',8,chosen?C.goldBright:'#94A498',500,'middle')}`;
  });
 }
 s+=`${ln(150,901,1765,901,'#344F47',1)}${t(154,925,'暗格表示尚未在对局中公开，牌组视图不会显示对手隐藏手牌。',11,C.muted)}${t(1760,925,'牌库剩余数量按演示样例展示。',11,C.goldBright,500,'end')}`;
 return s+'</svg>';
}
function screenTurnResult() {
 let s=shell('07 回合结算','07  /  TURN SUMMARY');
 s+=`${r(109,167,1702,760,'#0A1920',24,'#A88951',1.3,'filter="url(#softShadow)"')}${t(151,223,'回合结算',30,C.cream,700)}${t(151,255,'揭牌记录与得分变化',13,C.muted)}${pill(1521,194,222,'演示数据 · 非冻结规则',C.goldBright)}`;
 s+=`${r(153,293,1067,142,'url(#mutedPanel)',15,'#47635A',1)}${t(186,332,'琥珀港',17,C.cream,700)}${t(186,362,'玩家揭示',11,C.muted)}${t(186,398,'暂领先',13,C.teal,700)}${handRow([['A','stars'],['10','cups'],['K','swords']],389,318,.72)}${t(696,376,'VS',12,C.gold,700,'middle')}${handRow([['J','wands'],['7','swords'],['6','cups']],765,318,.72)}${t(1043,360,'当前对手',11,C.muted)}${t(1043,396,'回合待结算',12,C.cream,600)}`;
 s+=`${r(1255,293,510,142,'#11282F',15,'#45665A',1)}${t(1290,328,'演示得分',12,C.muted)}${t(1290,389,'104',48,C.cream,700)}${t(1432,385,'—',20,C.muted,600)}${t(1510,389,'86',36,'#B7C2BA',700)}${t(1699,330,'玩家领先',12,C.teal,700,'end')}`;
 s+=`${t(153,482,'得分拆分（示例）',16,C.cream,700)}${t(1760,482,'来源卡牌 / 规则标识',11,C.muted,500,'end')}`;
 const rows=[['牌面基础分','示例输入 · 以实际规则结果为准','+ 52'],['组合奖励','规则未冻结 · 暂仅展示层级','+ 30'],['场地效果','触发条件待决议','+ 22']];
 rows.forEach((a,i)=>{let y=513+i*86;s+=`${r(153,y,1612,70,'#10272D',11,'#304E48',.8)}${circle(184,y+35,13,'#183D3C','#5C8A73',1)}${t(184,y+40,String(i+1),11,C.teal,700,'middle')}${t(214,y+34,a[0],15,C.cream,650)}${t(214,y+53,a[1],10,C.muted,500)}${t(1728,y+43,a[2],17,C.goldBright,700,'end')}`});
 s+=button(1512,819,250,54,'继续下一回合',true)+t(1716,859,'→',20,C.ink,700,'middle');
 s+=t(153,886,'牌型奖励、计分公式、先后手和场地胜负口径需在 G0 确认。',11,'#B5C0B5');
 return s+'</svg>';
}
function screenMatchResult() {
 let s=shell('08 对局结算','08  /  MATCH RESULT');
 s+=`${t(960,203,'THE MATCH  /  RESULT',12,C.goldBright,700,'middle',"Georgia,serif",'letter-spacing="4"')}${t(960,266,'对局结束',40,C.cream,700,'middle')}${t(960,301,'本页比分与结果为视觉样例',13,C.muted,500,'middle')}
 ${r(707,329,506,80,'#142F32',13,'#687A55',1)}${t(960,360,'比赛状态',11,C.muted,600,'middle')}${t(960,390,'结果展示位置',21,C.goldBright,700,'middle')}`;
 const vals=[['01','琥珀港','104','86','玩家侧示例领先'],['02','雾林之径','61','95','对手侧示例领先'],['03','长夜圣所','88','72','玩家侧示例领先']];
 vals.forEach((a,i)=>{let x=139+i*557,y=454;s+=`${r(x,y,512,323,'url(#panel)',18,'#45625A',1,'filter="url(#softShadow)"')}${t(x+25,y+42,a[0],12,C.gold,700)}${t(x+25,y+80,a[1],22,C.cream,700)}${pill(x+331,y+25,151,'示例比分',i===1?'#B18B6C':C.teal)}${t(x+36,y+143,a[2],44,i===1?'#AEB8AF':C.teal,700)}${t(x+256,y+140,'—',19,C.muted,500,'middle')}${t(x+461,y+143,a[3],38,'#C0C6BA',700,'end')}${ln(x+29,y+165,x+482,y+165,'#456258',.9)}${t(x+36,y+201,'玩家',11,C.muted)}${t(x+461,y+201,'对手',11,C.muted,500,'end')}${t(x+31,y+260,a[4],12,i===1?'#D1B89A':C.goldBright,600)}${t(x+480,y+297,'计分来源可展开',10,C.muted,500,'end')}`;});
 s+=`${button(700,822,234,55,'再开一局',true)}${button(957,822,263,55,'返回主菜单',false)}${t(960,911,'结算动画收束后，玩家可查看各场地牌型与计分明细。',12,'#AAB8AB',500,'middle')}`;
 return s+'</svg>';
}
function screenPause() {
 let s=shell('09 暂停与设置','09  /  PAUSE & SETTINGS');
 s+=`<rect width="1920" height="1080" fill="#02080D" opacity=".64"/>`;
 s+=`${r(382,166,1156,751,'#0A181F',24,'#AF8D55',1.6,'filter="url(#softShadow)"')}${r(393,177,1134,729,'url(#panel)',17,'#354F48',.8)}${t(448,233,'暂停',32,C.cream,700)}${t(448,264,'对局已暂停 · 继续时恢复原状态',13,C.muted)}${t(1465,232,'Ⅱ',20,C.goldBright,700,'end')}${ln(448,287,1472,287,'#49645B',1)}`;
 s+=`${r(448,317,320,55,'url(#gold)',11,C.goldBright,1)}${t(608,351,'继续对局',17,C.ink,700,'middle')}${r(448,390,320,52,'#10292F',10,'#426157',1)}${t(608,423,'牌型图鉴',15,C.cream,600,'middle')}${r(448,458,320,52,'#10292F',10,'#426157',1)}${t(608,491,'查看牌组',15,C.cream,600,'middle')}${r(448,526,320,52,'#392426',10,'#8A5750',1)}${t(608,559,'返回主菜单',15,'#F0C9B9',600,'middle')}`;
 s+=`${t(826,333,'设置',15,C.teal,700)}${t(826,379,'界面',12,C.muted)}${t(1450,379,'简体中文   ⌄',13,C.cream,500,'end')}${ln(826,394,1450,394,'#3E5850',.8)}${t(826,428,'画面模式',12,C.muted)}${t(1450,428,'全屏窗口   ⌄',13,C.cream,500,'end')}${ln(826,443,1450,443,'#3E5850',.8)}`;
 const sliders=[['主音量',.75],['音乐',.52],['音效',.68],['界面动画',.8]];
 sliders.forEach((a,i)=>{let y=495+i*61;s+=`${t(826,y,a[0],13,C.cream,500)}${r(1055,y-8,340,5,'#294441',2)}${r(1055,y-8,340*a[1],5,C.teal,2)}${circle(1055+340*a[1],y-5.5,7,C.goldBright,'#0B1A20',2)}${t(1449,y,a[1]===.8?'开启':Math.round(a[1]*100)+'%',11,C.muted,500,'end')}`});
 s+=`${t(826,766,'操作提示',12,C.muted,600)}${t(826,797,'点击选择 · 拖拽可选 · Esc 返回',12,C.cream,500)}${r(1420,784,31,16,'#236E5F',8,'#75C4A7',1)}${circle(1442,792,6,C.cream)}`;
 s+=`${ln(448,826,1472,826,'#466056',1)}${t(448,863,'声音、动画和显示选项在本机保存。',11,C.muted)}${button(1269,840,203,46,'应用并继续',true,true)}`;
 return s+'</svg>';
}

function suitSymbol(type,cx,cy,scale,color) {
 const p={
 swords:`<path d="M0 -47L9 -13L25 1L7 9L12 34L0 25L-12 34L-7 9L-25 1L-9 -13Z" fill="${color}"/><path d="M0 -31V17M-14 0H14" stroke="#FFF7DA" stroke-width="3" opacity=".88"/><circle cy="-42" r="3" fill="#FFF4D8"/>`,
 cups:`<path d="M-20 -17H20V1C20 14 12 23 0 24C-12 23-20 14-20 1Z" fill="${color}"/><path d="M-18 -9H-29C-31 6-23 12-13 12M18 -9H29C31 6 23 12 13 12M0 24V37M-14 39H14" fill="none" stroke="${color}" stroke-width="5" stroke-linecap="round"/><path d="M-11 -10Q0 -19 11 -10" fill="none" stroke="#FFF7DA" stroke-width="2"/>`,
 wands:`<path d="M-7 27L-2 -24M4 26L9 -18M-11 6L-4 10M-2 -8L7 -4M3 -18L12 -13" stroke="${color}" stroke-width="5" stroke-linecap="round"/><path d="M0 -35Q-12 -35-11 -48Q-2 -46 0 -57Q8 -44 16 -47Q14 -35 4 -32" fill="${color}"/><circle cx="-2" cy="0" r="3" fill="#FFF7DA"/>`,
 stars:`<path d="M0 -42L9 -12L40 -12L15 6L25 35L0 18L-25 35L-15 6L-40 -12L-9 -12Z" fill="${color}" stroke="#FFF3CF" stroke-width="2"/><circle r="5" fill="#FFF7DA"/>`,
 };
 return `<g transform="translate(${cx} ${cy}) scale(${scale})">${p[type]||p.stars}</g>`;
}
function cardSVG(e) {
 const sid=SUITS[e.suit]?e.suit:null, rank=e.rank, id=e.id.replace(/[^a-zA-Z0-9]/g,'_');
 const st=SUITS[sid];
 if(e.id==='card_back') return cardBack(id);
 if(e.id.startsWith('joker')) return jokerCard(e);
 const isCourt=['J','Q','K'].includes(rank), isAce=rank==='A';
 const ink=st.color, inner=st.bright, dark=st.dark;
 let svg=`<svg xmlns="http://www.w3.org/2000/svg" width="360" height="520" viewBox="0 0 360 520" role="img" aria-labelledby="title-${id}"><title id="title-${id}">${esc(e.title||`${st.cn} ${rank}`)}</title>
 <defs><linearGradient id="iv-${id}" x1="0" y1="0" x2=".8" y2="1"><stop stop-color="#FFFDF8"/><stop offset=".6" stop-color="#F3EFE5"/><stop offset="1" stop-color="#E7E0D2"/></linearGradient><linearGradient id="ac-${id}" x2="1" y2="1"><stop stop-color="${inner}"/><stop offset="1" stop-color="${ink}"/></linearGradient><radialGradient id="halo-${id}"><stop stop-color="${ink}" stop-opacity=".2"/><stop offset="1" stop-color="${ink}" stop-opacity="0"/></radialGradient><pattern id="line-${id}" width="30" height="30" patternUnits="userSpaceOnUse"><path d="M0 15Q7.5 0 15 15T30 15M0 15Q7.5 30 15 15T30 15" fill="none" stroke="${ink}" stroke-opacity=".095" stroke-width=".65"/></pattern><filter id="sh-${id}" x="-25%" y="-20%" width="150%" height="150%"><feDropShadow dx="0" dy="3" stdDeviation="3" flood-color="#090E12" flood-opacity=".18"/></filter><clipPath id="cl-${id}"><rect x="4" y="4" width="352" height="512" rx="20"/></clipPath></defs>
 <g clip-path="url(#cl-${id})"><rect width="360" height="520" rx="20" fill="url(#iv-${id})"/><rect width="360" height="520" fill="url(#line-${id})"/><rect x="11" y="11" width="338" height="498" rx="15" fill="none" stroke="#BA9A5D" stroke-width="1.7"/><rect x="17" y="17" width="326" height="486" rx="12" fill="none" stroke="${ink}" stroke-opacity=".42" stroke-width=".7"/><path d="M24 24h36M24 24v36M336 24h-36M336 24v36M24 496h36M24 496v-36M336 496h-36M336 496v-36" fill="none" stroke="#AF8A49" stroke-width="2.2"/>
 <rect x="27" y="27" width="54" height="68" rx="8" fill="#FCFAF5" stroke="${ink}" stroke-opacity=".42" stroke-width=".8"/>${txtSvg(54,76,rank,37,ink,700,'middle')}${suitSymbol(sid,54,91,.26,ink)}
 <circle cx="180" cy="258" r="153" fill="url(#halo-${id})"/><circle cx="180" cy="258" r="132" fill="none" stroke="#B9985D" stroke-opacity=".68" stroke-width="1.3"/><circle cx="180" cy="258" r="122" fill="none" stroke="${ink}" stroke-opacity=".4" stroke-width=".8" stroke-dasharray="1 6"/>
 <path d="M180 116Q315 175 303 322Q292 407 180 428Q68 407 57 322Q45 175 180 116Z" fill="#FFFFFF" fill-opacity=".18" stroke="${ink}" stroke-opacity=".18" stroke-width=".8"/>`;
 if(isCourt) svg+=courtArt(sid,rank,id);
 else if(isAce) svg+=`${suitSymbol(sid,180,258,1.38,ink)}<path d="M180 142V374M64 258H296" stroke="#B9965D" stroke-opacity=".35" stroke-width=".9"/><circle cx="180" cy="258" r="90" fill="none" stroke="${ink}" stroke-width="1.1" opacity=".5"/>`;
 else svg+=pipField(sid,Number(rank),ink,inner);
 svg+=`<path d="M119 441Q180 422 241 441V479H119Z" fill="#11272A"/><path d="M123 442Q180 425 237 442" fill="none" stroke="#D9B870" stroke-width="1.3"/><text x="180" y="463" text-anchor="middle" font-family="'Microsoft YaHei UI','Microsoft YaHei',sans-serif" font-size="15" font-weight="650" letter-spacing="1.5" fill="#F2E7CC">${esc(cardTitleShort(e))}</text><text x="180" y="497" text-anchor="middle" font-family="'Microsoft YaHei UI',sans-serif" font-size="8" fill="#766A56" letter-spacing="1">${esc(st.cn)}  ·  FOOLCARDS N</text>
 </g><rect x="4" y="4" width="352" height="512" rx="20" fill="none" stroke="#B59558" stroke-width="2"/></svg>`;
 return svg;
}
function txtSvg(x,y,str,size,fill,weight=600,anchor='start') {return `<text x="${x}" y="${y}" text-anchor="${anchor}" font-family="Georgia,'Times New Roman','Microsoft YaHei UI',sans-serif" font-size="${size}" font-weight="${weight}" fill="${fill}">${esc(str)}</text>`;}
function cardTitleShort(e) {
 if(e.id.startsWith('joker'))return e.id==='joker_big'?'大愚者 · 炽金':'小愚者 · 银月';
 const map={swords:{A:'苍穹断刃',J:'逐风侍者',Q:'星镜女王',K:'北境君王'},cups:{A:'涌泉圣杯',J:'潮汐侍者',Q:'月湾女王',K:'深海君王'},wands:{A:'初生权杖',J:'森语侍者',Q:'翡翠女王',K:'古树君王'},stars:{A:'星辰核心',J:'晨星侍者',Q:'星轨女王',K:'日耀君王'}};
 return map[e.suit]?.[e.rank]||`${SUITS[e.suit].cn} · ${e.rank}`;
}
function pipField(sid,n,ink,bright) {
 const pos={2:[[-50,-77],[50,77]],3:[[-52,-77],[0,0],[52,77]],4:[[-52,-76],[52,-76],[-52,76],[52,76]],5:[[-52,-76],[52,-76],[0,0],[-52,76],[52,76]],6:[[-52,-80],[52,-80],[-52,0],[52,0],[-52,80],[52,80]],7:[[-52,-83],[52,-83],[-52,-27],[52,-27],[0,0],[-52,83],[52,83]],8:[[-52,-84],[52,-84],[-52,-28],[52,-28],[-52,28],[52,28],[-52,84],[52,84]],9:[[-52,-90],[52,-90],[-52,-43],[52,-43],[0,0],[-52,43],[52,43],[-52,90],[52,90]],10:[[-52,-91],[52,-91],[-52,-46],[52,-46],[-52,0],[52,0],[-52,46],[52,46],[-52,91],[52,91]]};
 let d=pos[n]||[]; let out=`<g opacity=".96">`;
 for(let i=0;i<d.length;i++){let [x,y]=d[i]; const scale=n>7?.29:.34; out+=`<g transform="translate(${180+x} ${258+y})">${suitSymbol(sid,0,0,scale,ink)}${circle(0,0,2.6,bright)}</g>`;}
 out+=`</g><path d="M180 143v230" stroke="#B6955C" stroke-opacity=".28" stroke-width=".7"/>`;return out;
}
function courtArt(sid,rank,id) {
 const st=SUITS[sid], ink=st.color, b=st.bright;
 const variant=rank==='J'?0:rank==='Q'?1:2;
 const gender=variant===1?'女王':variant===0?'侍者':'君王';
 const crown=variant===0?`<path d="M137 184l10-31 20 22 14-34 14 34 20-22 10 31Z" fill="${b}" stroke="#F4E0A8" stroke-width="2"/><circle cx="180" cy="154" r="4" fill="#FFF5D8"/>`:variant===1?`<path d="M135 183l11-42 21 30 13-43 16 43 22-30 11 42Z" fill="${b}" stroke="#F4E0A8" stroke-width="2"/><circle cx="180" cy="139" r="4" fill="#FFF5D8"/>`:`<path d="M132 184l9-50 29 36 10-53 20 53 29-36 9 50Z" fill="${b}" stroke="#F4E0A8" stroke-width="2"/><circle cx="180" cy="132" r="5" fill="#FFF5D8"/>`;
 const mask=rank==='Q'?`M145 206Q180 189 215 206L211 249Q180 275 149 249Z`:`<path d="M145 203Q180 188 215 203L211 253Q180 274 149 253Z"/>`;
 return `<g filter="url(#sh-${id})"><circle cx="180" cy="243" r="95" fill="${ink}" fill-opacity=".13"/><path d="M83 371Q93 298 139 282L154 267H206L221 282Q267 298 277 371L239 393H121Z" fill="${st.dark}" stroke="#D2B46D" stroke-width="2"/><path d="M121 381L146 287L180 321L215 287L239 381Z" fill="url(#ac-${id})"/><path d="M148 300L180 321L212 300L194 381H166Z" fill="#F4F0E7" fill-opacity=".19"/><ellipse cx="180" cy="225" rx="46" ry="57" fill="${st.dark}" stroke="#E4CA8A" stroke-width="2.4"/><path d="M134 217Q180 161 226 217Q225 186 208 174Q180 157 152 174Q135 189 134 217Z" fill="#0D2025" stroke="${b}" stroke-width="1"/>${crown}<path d="M150 220Q165 209 176 221Q165 234 150 220Z" fill="#F1E7C8"/><path d="M184 221Q197 209 210 220Q197 234 184 221Z" fill="#F1E7C8"/><circle cx="164" cy="221" r="4.2" fill="#182127"/><circle cx="196" cy="221" r="4.2" fill="#182127"/><path d="M177 228L170 242L185 244Z" fill="#C6A464"/><path d="M164 252Q180 264 196 252" fill="none" stroke="#A47E52" stroke-width="2"/><path d="M100 339Q117 311 138 311L146 366H105ZM260 339Q243 311 222 311L214 366H255Z" fill="${ink}" fill-opacity=".8"/><path d="M164 321L180 310L196 321L180 351Z" fill="${b}" stroke="#EBDDAB" stroke-width="1.5"/><circle cx="180" cy="330" r="5" fill="#F7EED2"/></g><text x="180" y="405" font-family="'Microsoft YaHei UI',sans-serif" text-anchor="middle" font-size="10" fill="#F3E1B8" letter-spacing="2">${gender}  /  ${esc(st.word)}</text><path d="M66 285L81 270L96 285L81 300Z M264 285L279 270L294 285L279 300Z" fill="${ink}" fill-opacity=".35" stroke="${b}" stroke-opacity=".6" stroke-width="1"/>`;
}
function jokerCard(e) {
 const big=e.id==='joker_big', id=e.id, ink=big?'#D9AE62':'#87A8C7', b=big?'#F4D996':'#CADDEC', title=big?'愚者 · 太阳':'愚者 · 月影';
 const sigil=big?'#D7AC5E':'#8BA7C3';
 return `<svg xmlns="http://www.w3.org/2000/svg" width="360" height="520" viewBox="0 0 360 520" role="img" aria-labelledby="title-${id}"><title id="title-${id}">${esc(e.title||title)}</title><defs><linearGradient id="jbg-${id}" x1="0" y1="0" x2="1" y2="1"><stop stop-color="${big?'#3A2738':'#162C43'}"/><stop offset="1" stop-color="${big?'#131D28':'#101B28'}"/></linearGradient><radialGradient id="jgl-${id}"><stop stop-color="${sigil}" stop-opacity=".42"/><stop offset="1" stop-color="${sigil}" stop-opacity="0"/></radialGradient><filter id="js-${id}"><feDropShadow dx="0" dy="4" stdDeviation="3" flood-color="#000" flood-opacity=".4"/></filter></defs><rect x="4" y="4" width="352" height="512" rx="20" fill="url(#jbg-${id})"/><rect x="12" y="12" width="336" height="496" rx="15" fill="url(#jgl-${id})"/><rect x="16" y="16" width="328" height="488" rx="14" fill="none" stroke="${sigil}" stroke-width="2.2"/><rect x="24" y="24" width="312" height="472" rx="10" fill="none" stroke="#E9D59D" stroke-opacity=".55" stroke-width=".8" stroke-dasharray="2 5"/><path d="M180 58L286 107V229C286 309 227 356 180 380C133 356 74 309 74 229V107Z" fill="${big?'#271D30':'#19283B'}" stroke="${sigil}" stroke-width="3" filter="url(#js-${id})"/><circle cx="180" cy="197" r="80" fill="none" stroke="${b}" stroke-opacity=".7" stroke-width="1.3"/><circle cx="180" cy="197" r="66" fill="none" stroke="${sigil}" stroke-dasharray="2 6" stroke-width="2"/><path d="M180 128L194 166L231 166L201 189L213 225L180 202L147 225L159 189L129 166L166 166Z" fill="${sigil}"/><path d="M180 143V240M145 173L215 221M215 173L145 221" stroke="#F5EDD3" stroke-opacity=".66" stroke-width="2"/><path d="M146 250Q180 226 214 250L206 278L180 295L154 278Z" fill="${big?'#D4AA61':'#6E88A5'}" stroke="#EEE0B9" stroke-width="1.6"/><path d="M135 328Q142 286 165 282L180 299L195 282Q218 286 225 328L202 341L180 316L158 341Z" fill="${sigil}"/><text x="180" y="397" text-anchor="middle" font-family="Georgia,'Times New Roman',serif" font-size="13" fill="${b}" letter-spacing="3">${big?'THE FOOL  /  SOL':'THE FOOL  /  LUNA'}</text><text x="180" y="453" text-anchor="middle" font-family="'Microsoft YaHei UI',sans-serif" font-size="18" font-weight="700" fill="#F3EAD0">${title}</text><text x="180" y="482" text-anchor="middle" font-family="'Microsoft YaHei UI',sans-serif" font-size="9" fill="#C1B99F" letter-spacing="1">愚者牌 · 特殊牌规则待确认</text><rect x="4" y="4" width="352" height="512" rx="20" fill="none" stroke="#D3B26E" stroke-width="2"/></svg>`;
}
function cardBack(id='card_back') {
 return `<svg xmlns="http://www.w3.org/2000/svg" width="360" height="520" viewBox="0 0 360 520" role="img" aria-labelledby="title-${id}"><title id="title-${id}">命运星轮 · 通用卡背</title><defs><linearGradient id="bkbg" x2="0.9" y2="1"><stop stop-color="#16343A"/><stop offset=".55" stop-color="#0A2028"/><stop offset="1" stop-color="#1A2D36"/></linearGradient><radialGradient id="bkh"><stop stop-color="#C9A55E" stop-opacity=".32"/><stop offset="1" stop-color="#C9A55E" stop-opacity="0"/></radialGradient><pattern id="bkpat" width="32" height="32" patternUnits="userSpaceOnUse"><path d="M16 2Q22 10 30 16Q22 22 16 30Q10 22 2 16Q10 10 16 2Z" fill="none" stroke="#D8BC7F" stroke-opacity=".18" stroke-width=".7"/></pattern></defs><rect x="4" y="4" width="352" height="512" rx="20" fill="url(#bkbg)"/><rect x="14" y="14" width="332" height="492" rx="14" fill="url(#bkpat)"/><rect x="20" y="20" width="320" height="480" rx="12" fill="none" stroke="#D2B46E" stroke-width="2"/><rect x="28" y="28" width="304" height="464" rx="9" fill="none" stroke="#B7C6AC" stroke-opacity=".48" stroke-width=".8"/><circle cx="180" cy="259" r="153" fill="url(#bkh)"/><circle cx="180" cy="259" r="118" fill="none" stroke="#DFC47D" stroke-width="1.3"/><circle cx="180" cy="259" r="104" fill="none" stroke="#DCCB9A" stroke-opacity=".8" stroke-dasharray="2 7" stroke-width="1.5"/><path d="M180 144L203 224L284 239L211 276L230 360L180 306L130 360L149 276L76 239L157 224Z" fill="#B99656" stroke="#F0DDAA" stroke-width="2"/><path d="M180 166L195 231L255 243L200 267L210 323L180 290L150 323L160 267L105 243L165 231Z" fill="#173238" stroke="#E7D49B" stroke-width="1.4"/><circle cx="180" cy="259" r="28" fill="#D7B36C"/><path d="M180 238L187 254L204 254L191 265L196 282L180 272L164 282L169 265L156 254L173 254Z" fill="#153039"/><path d="M58 104Q89 73 119 104Q89 135 58 104ZM302 104Q271 73 241 104Q271 135 302 104ZM58 416Q89 385 119 416Q89 447 58 416ZM302 416Q271 385 241 416Q271 447 302 416Z" fill="none" stroke="#D4B975" stroke-width="1.2"/><path d="M180 99V145M180 373V419M62 259H108M252 259H298" stroke="#C5A766" stroke-opacity=".6"/><text x="180" y="469" text-anchor="middle" font-family="'Microsoft YaHei UI',sans-serif" font-size="10" fill="#E8DDBD" letter-spacing="2">FOOLCARDS  /  THE WHEEL</text><rect x="4" y="4" width="352" height="512" rx="20" fill="none" stroke="#CDAE6D" stroke-width="2"/></svg>`;
}

async function render(svg,file,width) {
 await sharp(Buffer.from(svg)).resize({width,withoutEnlargement:false}).png({compressionLevel:9,palette:false}).toFile(file);
}
function atlasSVG(cards) {
 const cols=9, cw=172, ch=248, gapX=18, gapY=26, sx=74, top=220, bottom=100;
 const width=sx*2+cols*cw+(cols-1)*gapX, rows=Math.ceil(cards.length/cols), height=top+rows*ch+(rows-1)*gapY+bottom;
 let s=`<svg xmlns="http://www.w3.org/2000/svg" width="${width}" height="${height}" viewBox="0 0 ${width} ${height}"><defs><linearGradient id="bg" x2="1" y2="1"><stop stop-color="#071923"/><stop offset=".55" stop-color="#0C2A31"/><stop offset="1" stop-color="#06131D"/></linearGradient><linearGradient id="gold" x2="1" y2="0"><stop stop-color="#F0D899"/><stop offset="1" stop-color="#B78343"/></linearGradient></defs><rect width="100%" height="100%" fill="url(#bg)"/><text x="${sx}" y="74" font-family="'Microsoft YaHei UI','Microsoft YaHei',sans-serif" font-size="13" font-weight="700" letter-spacing="4" fill="#9DD8C1">FOOLCARDS N  /  CARD LIBRARY  /  01</text><text x="${sx}" y="140" font-family="'Microsoft YaHei UI','Microsoft YaHei',sans-serif" font-size="37" font-weight="700" fill="#F4F0E7">全套卡牌 · 视觉参考</text><text x="${sx}" y="174" font-family="'Microsoft YaHei UI','Microsoft YaHei',sans-serif" font-size="13" fill="#B6C2B8">54 张牌面 + 1 张通用牌背  /  独立 SVG 原稿与高清 PNG</text><path d="M${sx} 197H${width-sx}" stroke="url(#gold)" stroke-opacity=".6"/>`;
 cards.forEach((e,i)=>{
  const x=sx+(i%cols)*(cw+gapX), y=top+Math.floor(i/cols)*(ch+gapY); const id=e.id;
  const body=cardSVG(e).replace(/^<svg[^>]*>/,'').replace(/<\/svg>\s*$/,'');
  s+=`<svg x="${x}" y="${y}" width="${cw}" height="${ch}" viewBox="0 0 360 520">${body}</svg>`;
  s+=`<text x="${x+cw/2}" y="${y+ch+17}" text-anchor="middle" font-family="'Microsoft YaHei UI',sans-serif" font-size="10" fill="#E3E0D1">${esc(id==='card_back'?'通用卡背':`${SUITS[e.suit]?.cn||''} ${e.rank}`)}</text>`;
 });
 return s+`<text x="${width/2}" y="${height-35}" text-anchor="middle" font-family="'Microsoft YaHei UI',sans-serif" font-size="11" fill="#9EADA0">每张牌单独设计 · 卡面原型只表达花色与牌面身份，不固化未确认的玩法数值</text></svg>`;
}
function htmlDoc() {
 const screens=screenFiles.map(a=>`<figure class="screen"><a href="screens/${a.file}.svg" target="_blank"><img loading="lazy" src="screens/${a.file}.png" alt="${esc(a.title)}"></a><figcaption><b>${a.num} · ${esc(a.title)}</b><span>${esc(a.subtitle)}</span><a href="screens/${a.file}.svg" download>SVG 原稿</a></figcaption></figure>`).join('\n');
 const cards=manifest.map(e=>`<a class="card" href="cards/${e.id}.svg" target="_blank" title="${esc(e.title||e.id)}"><img loading="lazy" src="cards/${e.id}.png" alt="${esc(e.title||e.id)}"><span>${esc(e.title||e.id)}</span><small>${SUITS[e.suit]?esc(SUITS[e.suit].cn)+' · ':e.id==='card_back'?'通用牌背 · ':'愚者牌 · '}${esc(e.rank||'牌背')}</small></a>`).join('\n');
 return `<!doctype html><html lang="zh-CN"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>FoolCards-n · 视觉原型 v2</title><style>
 :root{color-scheme:dark;--bg:#07151f;--panel:#10282d;--line:#345650;--gold:#d8b875;--cream:#f5f1e7;--muted:#a4b1a6;--teal:#76dbcc}*{box-sizing:border-box}body{margin:0;background:radial-gradient(ellipse at 50% 0,#123c3d 0,#081822 58%,#06121b 100%);color:var(--cream);font:16px/1.55 'Microsoft YaHei UI','Microsoft YaHei',sans-serif}a{color:inherit}header{max-width:1240px;margin:0 auto;padding:58px 26px 35px}header .eyebrow{color:var(--teal);letter-spacing:.23em;font-size:11px}h1{font:700 clamp(34px,6vw,60px)/1.08 Georgia,'Microsoft YaHei UI',serif;margin:15px 0 12px}header p{color:#bdc9bf;max-width:800px}nav{display:flex;gap:10px;flex-wrap:wrap;margin:28px 0 0}nav a,.download{display:inline-block;border:1px solid var(--line);border-radius:999px;padding:7px 14px;text-decoration:none;color:#e6e2d6;background:#10282f}section{max-width:1240px;margin:0 auto;padding:26px}h2{font-size:25px;margin:15px 0 5px}section>p{margin:0 0 22px;color:var(--muted)}.screens{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:17px}.screen{margin:0;background:rgba(16,40,45,.8);border:1px solid #365750;border-radius:15px;overflow:hidden}.screen img{display:block;width:100%;height:auto;transition:transform .25s}.screen a:first-child{display:block;overflow:hidden}.screen:hover img{transform:scale(1.015)}figcaption{display:grid;grid-template-columns:1fr auto;gap:3px 15px;padding:13px 16px}figcaption span{grid-column:1;color:var(--muted);font-size:12px}figcaption>a{grid-column:2;grid-row:1/3;align-self:center;color:var(--gold);font-size:12px}.bar{height:1px;background:linear-gradient(90deg,transparent,var(--gold),transparent);margin:36px 0}.cards{display:grid;grid-template-columns:repeat(7,minmax(0,1fr));gap:12px}.card{border:1px solid #34554e;border-radius:12px;overflow:hidden;text-decoration:none;background:#10272c;display:flex;flex-direction:column;transition:transform .15s,border-color .15s}.card:hover{transform:translateY(-4px);border-color:var(--gold)}.card img{display:block;width:100%;height:auto}.card span{font-size:11px;padding:8px 9px 2px}.card small{color:var(--muted);padding:0 9px 10px;font-size:10px}footer{max-width:1240px;margin:25px auto 60px;padding:20px 26px;color:var(--muted);border-top:1px solid var(--line);font-size:12px}.badge{border:1px solid #947d4f;color:#f0d899;border-radius:999px;padding:3px 9px;white-space:nowrap;font-size:11px}@media(max-width:800px){.screens{grid-template-columns:1fr}.cards{grid-template-columns:repeat(4,minmax(0,1fr))}}@media(max-width:460px){.cards{grid-template-columns:repeat(3,minmax(0,1fr))}section{padding:16px}header{padding:36px 16px}}
 </style></head><body><header><div class="eyebrow">VISUAL SYSTEM  /  REVIEW EDITION 02</div><h1>FOOLCARDS-N</h1><p>以星象牌桌、旧式印刷与深色织物为视觉线索。界面和 55 张卡牌共用同一套花色、金属细线与纸面质感。这里用于 UI 走查，玩法规则与画面示例数值保持分离。</p><nav><a href="#screens">九组界面状态</a><a href="#cards">55 张独立卡牌</a><a href="FoolCards-n-全套卡牌图鉴.svg">下载卡牌总览 SVG</a><a href="FoolCards-n-全套卡牌图鉴.png">下载卡牌总览 PNG</a><a href="../FoolCards-n-原型图总览.html">查看旧版走查稿</a></nav></header><section id="screens"><h2>完整界面原型</h2><p>桌面横屏 1920 × 1080。选择牌与场地、查看效果、牌型说明、牌组、回合结算、比赛结算及暂停设置都提供独立画面。</p><div class="screens">${screens}</div></section><div class="bar"></div><section id="cards"><h2>逐张卡牌原型 <span class="badge">55 项 · 每张独立 SVG / PNG</span></h2><p>4 种花色共 52 张牌，加大小愚者两张特殊牌与一张共用牌背。图像身份与表现已区分。王牌参与规则仍以规则决议记录为准。</p><div class="cards">${cards}</div></section><footer>视觉稿 / 0.3 · 图像生成模型尚未调用 · 全部原稿由 SVG 设计 · PNG 仅用于走查预览<br>演示分数、手牌、状态、AI 头像与桌面文案都不构成游戏规则审批。</footer></body></html>`;
}
const screenFiles=[
 {num:'01',file:'01-主菜单',title:'主菜单',subtitle:'品牌入口、开局、牌型图鉴、牌组和设置。'},
 {num:'02',file:'02-对局主界面',title:'对局主界面',subtitle:'三场地比分、公开信息、玩家手牌与回合操作。'},
 {num:'03',file:'03-出牌与场地选择',title:'选牌与目标场地',subtitle:'牌面选中反馈、候选场地状态与确认放置路径。'},
 {num:'04',file:'04-场地效果说明',title:'场地效果说明',subtitle:'聚焦解释当前场地公开效果，并保留牌桌上下文。'},
 {num:'05',file:'05-牌型图鉴',title:'牌型图鉴',subtitle:'通过组合示例展示候选牌型，不冻结评分规则。'},
 {num:'06',file:'06-牌组一览',title:'牌组一览',subtitle:'花色分组、公开状态与隐藏身份表现。'},
 {num:'07',file:'07-回合结算',title:'回合结算',subtitle:'公开牌、分项变化、来源说明和继续操作。'},
 {num:'08',file:'08-对局结算',title:'对局结算',subtitle:'逐场地结果摘要、比分样例与下一局入口。'},
 {num:'09',file:'09-暂停与设置',title:'暂停与设置',subtitle:'继续对局、常用入口与本地显示选项。'},
];
const docs={
 '01-主菜单':screenHome(), '02-对局主界面':screenBoard(false), '03-出牌与场地选择':screenBoard(true),
 '04-场地效果说明':screenEffects(), '05-牌型图鉴':screenRules(), '06-牌组一览':screenDeck(),
 '07-回合结算':screenTurnResult(), '08-对局结算':screenMatchResult(), '09-暂停与设置':screenPause(),
};

async function main() {
 const cardMeta=[];
 for(const e of manifest) {
  const svg=cardSVG(e), stem=e.id, sid=SUITS[e.suit]?e.suit:null;
  const svgPath=path.join(CARDS,`${stem}.svg`), pngPath=path.join(CARDS,`${stem}.png`);
  fs.writeFileSync(svgPath,svg,'utf8'); await render(svg,pngPath,720);
  cardMeta.push({id:e.id,suit:sid,suit_cn:e.suit_cn??(sid?SUITS[sid].cn:e.id==='card_back'?'通用牌背':'愚者牌'),rank:e.rank??null,title:e.title??(e.id==='card_back'?'命运星轮 · 通用卡背':e.id),svg:`cards/${stem}.svg`,png:`cards/${stem}.png`,size:'360x520 SVG / 720x1040 PNG',rulesStatus:'视觉身份参考，不冻结牌型、替代或计分规则'});
  if((cardMeta.length%11)===0) console.log(`卡牌渲染 ${cardMeta.length}/${manifest.length}`);
 }
 for(let i=0;i<screenFiles.length;i++) {
  const f=screenFiles[i], svg=docs[f.file], base=path.join(OUT,f.file);
  fs.writeFileSync(`${base}.svg`,svg,'utf8'); await render(svg,`${base}.png`,W);
  console.log(`界面导出 ${i+1}/${screenFiles.length} · ${f.title}`);
 }
 const all=atlasSVG(manifest); fs.writeFileSync(path.join(ROOT,'FoolCards-n-全套卡牌图鉴.svg'),all,'utf8');
 await render(all,path.join(ROOT,'FoolCards-n-全套卡牌图鉴.png'),2400);
 fs.writeFileSync(path.join(ROOT,'cards_manifest.json'),JSON.stringify(cardMeta,null,2)+'\n','utf8');
 fs.writeFileSync(path.join(ROOT,'index.html'),htmlDoc(),'utf8');
 console.log(`完成：${screenFiles.length} 个界面；${cardMeta.length} 张独立卡牌；1 份卡牌总览。`);
}
main().catch(err=>{console.error(err.stack||String(err));process.exitCode=1;});
