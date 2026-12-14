// Engraving and hit targets share coordinates measured on the front reference.
// Run from the checkout root with Node, Inkscape and Nimbus Sans Narrow.
import {writeFileSync,mkdtempSync} from 'node:fs'
import {execFileSync} from 'node:child_process'
import {tmpdir} from 'node:os'
import {join} from 'node:path'
const dir = mkdtempSync(join(tmpdir(),'panel-'))
const repeat = (n, f) => Array.from({length:n}, (_,i)=>f(i)).join('')
let seed = 1648928
const rand = () => (seed=(Math.imul(seed,1664525)+1013904223)>>>0)/4294967296
const fill = c => c.startsWith('#')||c==='none'? c : 'url(#'+c+')'
const rect = (x,y,w,h,r,c,a=1) => `<rect x="${x}" y="${y}" width="${w}" height="${h}" rx="${r}" fill="${fill(c)}" opacity="${a}"/>`
const disc = (r,c,a=1,y=0,x=0) => `<circle cx="${x}" cy="${y}" r="${r}" fill="${fill(c)}" opacity="${a}"/>`
const line = (x,y,X,Y,c,w=1,a=1) => `<path d="M${x} ${y} L${X} ${Y}" fill="none" stroke="${c}" stroke-width="${w}" opacity="${a}"/>`
const group = (x,y,body,rot=0,s=1)=>`<g transform="translate(${x} ${y}) rotate(${rot}) scale(${s})">${body}</g>`
const stops = colors => colors.map((el,i)=> {
  const [c,pos=i/(colors.length-1),alpha=1]=el.split(':')
  return `<stop offset="${pos}" stop-color="#${c}" stop-opacity="${alpha}"/>`
}).join('')
const grad=(id,cols,x=0,y=1)=>`<linearGradient id="${id}" x1="0" y1="0" x2="${x}" y2="${y}">${stops(cols.split(' '))}</linearGradient>`
const radial=(id,cols,cx=.5,cy=.5,r=.5)=>`<radialGradient id="${id}" cx="${cx}" cy="${cy}" r="${r}">${stops(cols.split(' '))}</radialGradient>`
const use=(id,x,y,s=1)=>`<use xlink:href="#${id}" transform="translate(${x} ${y}) scale(${s})"/>`
const def=(id,content)=>`<g id="${id}">${content}</g>`
const materials=[
  grad('edge','fffef3:0:.28 ffffff:.028:.07 ffffff:.24:0 372117:.75:.05 150d08:.992:.15 000000:1:.45'),
  grad('rolled','040303:0:.45 ffffff:.018:.11 ffffff:.08:0 000000:.82:0 000000:.97:.05 030303:1:.5',1,0),
  grad('rail','4a4b4b:0 272829:.06 17181a:.72 111112:1'),
  grad('chrome','37332d e7dbca fffffb 81796c 464443 bfb7aa fffef4 737477 353334',1,.64),
  grad('rim','fffcf5 d5cabe 535353 171716 3c3937 928a80'),
  grad('body','585550:0 343330:.14 171716:.48 0c0c0c:.78 1d1c1b:1'),
  grad('satin','51504e 1c1b1a 141414 090909'),
  radial('halo','070501:0:.95 070401:.56:.78 0b0603:.75:.42 080400:1:0'),
  radial('hole','040402:0 050503:.68 171510:.85 65503d:1',.45,.34,.62),
  radial('switch','fffcdf f2e5c9 c1ad8b 776749',.33,.19,.84),
  grad('polish','fcfaf0:0:.6 fefdf7:.12:.12 ffffff:.38:0 241605:.73:.02 120900:.91:.16 000000:1:.48'),
  grad('piano','4d4541:0 c8beb2:.035 e8e2d5:.09 fffdf6:.55 f4efe4:.93 d2caba:1'),
  grad('ivoryEdge','605e5a:0 ffffff:.04 ffffff:.1:0 000000:.92:0 b0a697:.98 695f55:1',1,0),
  grad('ebony','0a0908:0 363433:.12 141416:.16 121113:.85 080808:.93 030303:1',1,0),
  grad('keyTop','0b0a09:0 29282b:.09 18171a:.73 2a292d:.978 646363:1'),
].join('')

// Machined aluminium cap. Two broad specular fans and fine turning marks.
function cap(){
  const wedge=repeat(360,i=>{
    const a=i*Math.PI/180
    const val=176+66*Math.pow(Math.cos(a+.72),6)+49*Math.pow(Math.sin(a+.72),12)+10*Math.cos(a+.1)
    const v=Math.round(val)
    return group(0,0,`<path d="M0 0 L-.24 -16 L.24 -16Z" fill="rgb(${v+4},${v+2},${v-3})"/>`,i)
  })
  const marks=repeat(29,i=>`<circle r="${.5+.5*i}" stroke="#43392b" opacity="${.04+rand()*.115}" stroke-width=".23" fill="none"/>`)
  return disc(16,'#b6b3a8')+wedge+marks+disc(16,'polish',.24)
}
function dial(){
  const ribs=repeat(48,i=>group(0,0,line(0,-26.9,0,-22.6,'#030303',1.8,.9)+line(.93,-26.9,.93,-23,'#ffffff',.62,.28),i*7.5))
  return disc(40,'halo',.77,6,2.8)+disc(30,'#000000',.42,3,1)+disc(28.7,'#090808')+
    disc(27.8,'body')+ribs+disc(24.4,'#070707')+disc(23.7,'rim',.52)+disc(22.7,'satin')+
    disc(18.4,'#070707')+disc(17.8,'chrome')+disc(16.6,'#696661')+cap()
}
function socket(){
  const nut='<path d="M0 -13.5 L11.7 -6.75 V6.75 L0 13.5 L-11.7 6.75 V-6.75Z" fill="url(#chrome)" stroke="#060606" stroke-width=".7"/>'
  return disc(17,'halo',.79,2,1)+nut+disc(10.7,'#484542')+disc(10.1,'rim')+disc(8.9,'chrome')+
    disc(7.4,'#1c1816')+disc(6.8,'hole')+line(-2.5,5.4,1,5.8,'#d6a370',.75,.8)
}
// Coordinates in the supplied front photograph; crop the white margins.
const width=1712, height=752, left=168, top=258
// Swap the front module row and the 41 px preset strip, preserving the keybed.
const frontShift=44
const layout={width,height,presetStrip:{x:49,y:25},controls:[]}
function target(type,x,y,name,r,extra={}){
 const radius=r+(type==='knob'?4:0)
 const tall=type==='slider'||type==='wheel'
 const panel=extra.panel??(y>=700?'keyboard':'front')
 const occurrence=layout.controls.filter(c=>c.name===name).length+1
 const id=(panel==='rear'?'rear_':'')+(occurrence>1?name+'_'+occurrence:name)
 const parameter=['knob','slider','toggle'].includes(type)||['retrig','ping','sync'].includes(name) ? name :
   type==='jack'&&name.startsWith('-')?'patch_'+name.slice(1):null
 layout.controls.push({type,x:x-left,y:y-top+(panel==='front'?frontShift:0),name,r,id,panel,parameter,z:type==='led'?2:1,
   hitbox:{shape:tall||type==='pad'?'rect':'circle',width:radius*2,height:tall?152:radius*2},
   ...extra})
}
const finish=materials+
 grad('charcoal','45474c:0 38393d:.16 292a2d:.92 242327:1')+
 grad('case','636469:0 232328:.02 141519:.04 333336:.55 1c1c20:.58 121216:.99 35353a:1')+
 grad('end','13151a:0 45464b:.12 36363a:.66 252326:.92 0d0d10:1',1,0)+
 grad('strip','80dfed:0 4ac7de:.15 42c2df:.89 239fbe:1')+
 grad('pad','ffffff:0:.51 ffffff:.18:.06 000000:.61:0 000000:.94:.16 000000:1:.46')+
 grad('white','535359:0 d2cfd5:.039 e3e1e5:.11 fffeff:.87 f2f0f2:.98 d5d3db:1')+
 grad('rib','181819:0 4b555c:.1 f7fff8:.24 f5ffff:.72 bbc4c4:.9 5d696a:1',1,0)+
 def('pot',dial())+def('nut',socket())+
 `<pattern id="grain" width="56" height="56" patternUnits="userSpaceOnUse">${repeat(2800,()=>rect(rand()*56,rand()*56,.75,.7,0,rand()>.5?'#fff':'#000',rand()*.14))}</pattern>`
const dark='#18161a',cream='#fffaf0',blue='#55c9e8',yellow='#faef09',green='#79df52',purple='#c483eb'
let draw='',ink=cream
function text(x,y,word,pt=10,colour=ink,spacing=.12){
 draw+=`<text x="${x}" y="${y}" font-family="Nimbus Sans Narrow" font-weight="bold" font-size="${pt}" letter-spacing="${spacing}" text-anchor="middle" fill="${colour}">${word}</text>`
}
function panel(x,w,colour,title){
 ink=colour==='charcoal'?cream:dark
 draw+=rect(x-1,284,w+2,353,2,colour==='charcoal'?'#dadce0':'#19191b')+rect(x,285,w,351,2,colour)+rect(x,285,w,351,2,'edge',.37)+rect(x,285,w,351,2,'rolled',.34)
 text(x+w/2,301,title,11.4,ink,.46)
}
function jack(x,y,caption,id=''){
 const out=id.startsWith('+')
 draw+=use('nut',x,y,.74)
 if(caption){
 const w=Math.min(ink===cream?51:39,caption.length*3.75+3)
 if(out)draw+=rect(x-w/2,y+10,w,9,0,ink)
 text(x,y+17.6,caption,caption.length>=9?7.05:7.55,out?(ink===cream?dark:cream):ink,0)
 }
 const alternate={'+Pitch':'Wheel','+Velocity':'Pressure','+FilterL':'DelayL','+FilterR':'DelayR'}[id]
 target('jack',x,y,id,12,{caption,alternate})
}
function caption(x,y,word,bg,pt=10){
 if(bg)draw+=rect(x-word.length*2.18-4.5,y-8.8,word.length*4.36+9,10.4,.6,bg)
 text(x,y,word,pt,bg?dark:ink)
}
function knob(x,y,r,word,id,opts={}){
 // Measure rotations clockwise from noon, using the actual symbol centres.
 const angles=opts.symbols?.map(([dx,dy])=>Math.atan2(dx,-dy)*180/Math.PI)
 const n=angles?.length??opts.n??11
 draw+=group(x,y,repeat(n,i=>{
   let angle=angles?.[i]??(i/(n-1)-.5)*(opts.angle??270)
   return group(0,0,line(0,-r-2,0,-r-(angles?4:i%5===0?8:5.5),ink,!angles&&i%5===0?1.45:.9),angle)
 }))
 if(opts.arc)draw+=`<path d="M${x-r-3} ${y} a${r+3} ${r+3} 0 0 1 ${2*r+6} 0" stroke="${ink}" stroke-width=".7" fill="none"/>`
 if(opts.center){
 text(x,y-r-9,'0',8.5);text(x-r-8,y-r*.64,'−',9);text(x+r+8,y-r*.64,'+',9)
 }
 draw+=use('pot',x,y,r/28)
 if(word)caption(x,y+r+(opts.dy??14),word,opts.bg,word.length>13?9:9.6)
 target('knob',x,y,id,r,{caption:word,alt:opts.alt??'',angle:angles?angles.at(-1)-angles[0]:opts.angle??270,angles,symbols:opts.symbols})
}
function toggle(x,y,word,id,legends=''){
 draw+=use('nut',x,y,.64)
 if(legends)text(x,y+16,legends,legends.length>22?7.1:8,ink,.1)
 if(word)text(x,y+(legends?25:19),word,9.3)
 target('toggle',x,y,id,14,{caption:word})
}
function pad(x,y,colour,word,id){
 draw+=rect(x-20,y-20,40,40,5,'#080809')+rect(x-18,y-18,36,36,4,colour)+rect(x-18,y-18,36,36,4,'pad')+
 rect(x-15,y-15,30,30,4,colour,.4)+line(x-14,y-16,x+13,y-16,'#fff',1,.52)
 if(word)text(x+(id==='delayTap'?-5:id==='ping'?5:0),y+31,word,word.length>=9?8.15:9.3)
 target('pad',x,y,id,19,{caption:word})
}
function led(x,y,name){
 draw+=group(x,y,disc(5,'#101012')+disc(3.7,'rim')+disc(3.1,'#50100b'))
 target('led',x,y,name,4)
}
function mult(x,y){
 draw+=line(x,y,x+34,y,ink,1.1)+line(x,y+34,x+34,y+34,ink,1.1)+line(x,y,x,y+34,ink,1.1)+line(x+34,y,x+34,y+34,ink,1.1)
 for(const dx of [0,34])for(const dy of [0,34])jack(x+dx,y+dy,'',(dx||dy?'+':'-')+'Mult'+(x<600?1:2))
 text(x+17,y+52,'MULT',9)
}
function att(x,y,n){
 knob(x,y,20,'ATTENUATOR','atten'+n,{center:true,arc:true})
 jack(x-17,y+46,'INPUT','-AttIn'+n); jack(x+17,y+46,'OUTPUT','+Att'+n)
 jack(x,y+77,'CV IN','-AttCV'+n)
}
const wavePaths={
 sine:'M-5 0 q2.5 -6 5 0 t5 0',
 triangle:'M-4 3.5 l4 -7 4 7',
 rising:'M-4 3.5 l8 -7 v7',
 falling:'M-4 3.5 v-7 l8 7',
 square:'M-5 3.5 v-7 h5 v7 h5',
 pulse:'M-4 3.5 v-7 h2 v7 h6',
 steps:'M-5 3 h3 v-3 h3 v-3 h4',
 sample:'M-5 2 h2 v-5 h3 v6 h2 v-4 h3'
}
const vcoSymbols=[[-24,-30.5,'triangle'],[-8,-34.5,'rising'],[8,-34.5,'square'],[24,-30.5,'pulse']]
const modSymbols=[[-29,-4,'sine'],[-25,-19,'triangle'],[-15,-30,'rising'],[0,-34,'falling'],[15,-30,'square'],[25,-19,'steps'],[29,-4,'sample']]
function waves(x,y,symbols){
 for(const [dx,dy,kind] of symbols)draw+=group(x+dx,y+dy,`<path d="${wavePaths[kind]}" stroke="${ink}" stroke-width="1.25" fill="none"/>`)
}
function numerals(x,y,points,pt){
 for(const [dx,dy,word] of points)text(x+dx,y+dy+pt*.35,word,pt)
}
// Black folded chassis and rear jack collars
for(const x of [1176,1544,1575,1656,1715])draw+=rect(x-17,265,34,10,2,'#131317')+rect(x-11,261,22,6,3,'rail')
for(const x of [1243,1607,1757])draw+=rect(x-5,260,10,15,2,'body')
draw+=rect(187,270,1675,739,22,'case')+rect(201,278,1644,723,9,'#141319')
for(const x of [179,1835])draw+=rect(x,267,36,738,6,'end')+rect(x,267,36,738,6,'edge',.52)+rect(x,267,36,738,6,'grain')
const stripY=top+layout.presetStrip.y+1
draw+=rect(215,stripY,1613,41,2,'strip')+line(218,stripY+2,1826,stripY+2,'#fff',.48,.7)
draw+=`<g transform="translate(0 ${frontShift})">`
panel(216,129,yellow,'ARP/SEQ')
jack(236,316,'RATE / DIV IN','-Clock');jack(323,316,'CV OUT','+Pitch');jack(264,350,'VEL OUT','+Velocity');jack(298,350,'GATE OUT','+Gate')
knob(274,401,21,'RATE / DIV','tempo',{alt:'gate'});led(281,441,'clock')
toggle(244,452,'MODE','mode','ARP    SEQ    REC')
toggle(244,495,'DIRECTION','direction','FWD   F/B   RND')
toggle(244,539,'OCT / BANK','arpOct','1     2     3')
const seqSymbols=Array.from({length:4},(_,i)=>[-23+i*15,-19-Math.sin(i*1.045)*11,''+(i+1)])
knob(317,495,20,'SEQUENCE','sequencer',{symbols:seqSymbols})
numerals(317,495,seqSymbols,8.5)
pad(248,598,'#25dfed','REST','rest');pad(285,598,green,'TIE','tie');pad(322,598,yellow,'RATCHET','ratchet')
panel(351,145,'charcoal','MODULATION')
jack(395,316,'RATE IN','-Rate');jack(449,316,'NOISE OUT','+Noise')
jack(370,350,'SYNC IN','-Sync');jack(423,350,'S / H OUT','+Hold');jack(477,350,'WAVE OUT','+LFO')
knob(421,402,21,'RATE','rate');led(425,442,'lfo')
knob(386,495,20,'WAVEFORM','lfoShape',{symbols:modSymbols});waves(386,495,modSymbols)
knob(458,495,20,'PITCH AMT','vibrato',{bg:blue,alt:'velocity'})
toggle(425,540,'PITCH MOD ASSIGN','pitchAssign','1 &amp; 3    ALL    2 &amp; 4')
knob(386,597,20,'CUTOFF AMT','modDepth',{bg:green,dy:11})
knob(458,597,20,'PULSE WIDTH AMT','pwm',{bg:blue,dy:11})
panel(501,76,'charcoal','UTILITIES')
mult(522,316);att(539,402,1);att(539,538,2)
panel(583,294,blue,'OSCILLATORS')
for(let i=0;i<4;i++){
 const x=619+73.5*i,n=i+1
 if(i)draw+=line(x-36.75,311,x-36.75,455,dark,.65,.7)+line(x-36.75,476,x-36.75,626,dark,.65,.7)
 text(x,313,''+n,10)
 jack(x-17,316,'PITCH IN','-Pitch'+n);jack(x+17,316,'WAVE OUT','+VCO'+n)
 jack(x-17,350,'PWM IN','-PWM'+n);jack(x+17,350,'LIN FM IN','-FM'+n)
 const octSymbols=[32,16,8,4,2].map((feet,j)=>[30*Math.sin((j-2)*.66),-28*Math.cos((j-2)*.66)-2.8,feet+"'"])
 knob(x,402,20,'OCTAVE','oct'+n,{symbols:octSymbols,alt:i?'':'tune1'})
 numerals(x,402,octSymbols,7.9)
 if(!i){pad(x,495,'#fc2828','','sync');text(x,527,'SYNC',9.4);text(x,536,'ENABLE',9.4)}
 else{
  knob(x,495,20,'FREQUENCY','tune'+n,{center:true,arc:true})
  led(x+1,538,'sync'+i)
  text(x-20,541,''+i,9);draw+=line(x-16,538,x-5,538,dark,.9)
 }
 knob(x,597,20,'WAVEFORM','wave'+n,{symbols:vcoSymbols,dy:11});waves(x,597,vcoSymbols)
}
panel(883,138,'charcoal','MIXER')
jack(903,334,'NOISE IN','-Noise');jack(1001,334,'OUTPUT','+Mixer')
knob(951,402,21,'NOISE','noise',{alt:'drive'})
for(let i=0;i<4;i++){
 let x=934+(i%2)*34,y=316+34*(i>>1)
 jack(x,y,'OSC '+(i+1)+' IN','-Mix'+(i+1))
 knob(915+72*(i%2),495+102*(i>>1),20,'OSCILLATOR '+(i+1),'level'+(i+1),{bg:blue,dy:11})
}
panel(1027,201,green,'FILTERS')
jack(1048,316,'VCF 1 IN','-FilterIn');jack(1101,316,'VCF 2 IN','-Filter2')
jack(1154,316,'VCF 1 OUT','+FilterL');jack(1207,316,'VCF 2 OUT','+FilterR')
jack(1074,350,'CUTOFF 1 IN','-Cut1');jack(1127,350,'CUTOFF 2 IN','-Cut2');jack(1181,350,'ENV AMT IN','-EnvAmt')
knob(1127,410,28,'CUTOFF','cutoff',{n:41,dy:15})
for(const [x,y,w] of [[1095,446,'20 Hz'],[1092,382,'200 Hz'],[1160,382,'2 kHz'],[1161,446,'20 kHz']])text(x,y,w,8)
knob(1061,452,21,'RESONANCE 1','res1',{dy:11});knob(1193,452,21,'RESONANCE 2','res2',{dy:11})
toggle(1127,495,'','topology','SERIES    STEREO    PARALLEL')
text(1127,525,'FILTER MODE',9.6)
knob(1061,538,21,'SPACING','spacing',{arc:true,center:true,dy:11})
knob(1193,538,21,'ENVELOPE AMT','contour',{arc:true,center:true,dy:11})
knob(1127,597,21,'KB TRACKING','tracking',{dy:11})
panel(1234,74,'charcoal','UTILITIES')
mult(1254,316);att(1271,402,3)
knob(1271,538,20,'LFO RATE','auxRate',{dy:11})
jack(1254,582,'RATE IN','-AuxRate');jack(1288,582,'TRI OUT','+Aux');jack(1271,613,'SQUARE OUT','+AuxSquare')
panel(1315,282,'charcoal','ENVELOPE GENERATORS')
draw+=line(1456,306,1456,628,cream,.6,.85)
for(let i=0;i<2;i++){
 let x=1347+144*i, f=i?'a':'f'
 text(x+35,311,i?'AMPLITUDE':'FILTER',9.25)
 jack(x,316,'TRIGGER IN',i?'-AGate':'-FGate');jack(x+72,316,'ENV OUT',i?'+AmpEG':'+FilterEG')
 jack(x+36,350,'END ENV OUT',i?'+End2':'+End1')
 knob(x,401,20,'ATTACK',f+'Attack');knob(x,500,20,'DECAY',f+'Decay')
 knob(x,597,20,'RELEASE',f+'Release',{dy:11})
 let X=x+72
 draw+=repeat(41,j=>line(X-(j%5?20:27),423+j*3.24,X+(j%5?20:27),423+j*3.24,cream,j%5?.72:1.35,.95))
 draw+=rect(X-4,414,8,149,2,'#151416')+rect(X-2,414,4,149,2,'#010102')
 target('slider',X,487,f+'Sustain',29,{caption:'SUSTAIN'})
 text(X,583,'SUSTAIN',10)
}
panel(1603,146,purple,'STEREO DELAY')
jack(1627,331,'FB CV','-DelayFB');jack(1660,313,'DELAY 1 IN','-Delay1');jack(1695,313,'DELAY 2 IN','-Delay2');jack(1728,331,'MIX IN','-DelayMix')
jack(1660,348,'TIME 1 IN','-Time1');jack(1695,348,'TIME 2 IN','-Time2')
knob(1677,401,21,'TIME','time');led(1678,442,'delay')
knob(1640,468,20,'SPACING','spread',{arc:true,center:true,dy:11});knob(1713,468,20,'FEEDBACK','feedback',{dy:11})
knob(1677,538,20,'MIX','mix',{dy:11})
pad(1656,597,yellow,'SYNC / TAP','delayTap');pad(1694,597,'#23def3','PING PONG','ping')
panel(1756,73,'charcoal','OUTPUT')
jack(1776,313,'VCA 1 IN','-Vca1');jack(1810,313,'VCA 2 IN','-Vca2')
jack(1776,347,'VCA 1 CV IN','-Amp1');jack(1810,347,'VCA 2 CV IN','-Amp2')
knob(1792,401,21,'MAIN VOLUME','volume',{alt:'quality'})
toggle(1792,469,'VCA MODE','ampMode','AMP ENV   SPLIT   DRONE')
draw+=rect(1760,510,65,56,1,blue)
ink=dark;text(1792,522,'PARAPHONY',10)
toggle(1792,537,'VOICE MODE','voices','1      2      4')
ink=cream;pad(1792,597,'#f83a31','MULTI TRIG','retrig')
draw+=rect(218,287,1609,346,1,'grain',.65)+'</g>'
// Thin keybed lip, profiled white keys and recessed black naturals.
draw+=rect(212,685,1621,318,7,'#151517')+rect(215,690,189,302,5,'charcoal')
draw+=rect(400,694,1428,307,6,'#110f13')
const pitch=1422/29
for(let i=0;i<29;i++){
 let x=402+pitch*i
 draw+=rect(x,702,pitch-1.2,294,4,'#858182')+rect(x,703,pitch-1.3,290,3,'white')+
 rect(x,703,pitch-1.3,290,3,'ivoryEdge',.52)+line(x+1,992,x+pitch-3,992,'#fff',1,.88)
}
for(let i=1;i<29;i++){
 if(i%7===0||i%7===3)continue
 let x=402+i*pitch-14
 draw+=group(x,702,rect(-1,0,32,198,4,'#0c0912',.12)+rect(0,0,30,195,3,'#090909',.27)+
 rect(0,0,28,193,2,'#050507')+rect(.5,0,27,191,2,'ebony')+rect(3,1,22,171,2,'keyTop')+
 '<path d="M3 172H25L27 190H1Z" fill="url(#body)"/>'+line(4,171,23,171,'#666',1)+line(3,4,3,169,'#fff',.6,.4))
}
draw+=rect(403,696,1424,7,0,'#201e20')
knob(247,745,22,'GLIDE','glide',{bg:blue,dy:14})
draw+=rect(282,774,110,10,0,yellow)
ink=dark
for(let i=0;i<3;i++){
 let x=300+36*i
 pad(x,748,[green,'#20dae8',yellow][i],'',['play','hold','tap'][i])
 text(x,782,['PLAY','HOLD','TAP'][i],9.5)
 text(x,723,['[ &lt; ]','[ SHIFT ]','[ &gt; ]'][i],8,cream)
}
// The rollers, rear sockets and cable buttons are drawn at native scale by JUCE.
for(let i=0;i<2;i++){
 const name=i?'mod':'pitch'
 target('wheel',left+112+i*51.8,top+605,name,20,{hitbox:{width:40,height:136,shape:'rect'}})
}
for(const [i,name] of ['rear','hide','clear'].entries()){
 target('action',left+79+i*58,top+713,name,14,{hitbox:{width:55,height:30,shape:'rect'}})
}
// Group order follows the 16-point back-panel diagram. Keep the low-voltage
// virtual jacks separate from physical MIDI, power and headphone connections.
const rear=[
 ['CLOCK', [['+ClockOut','CLOCK'],['-Reset','RESET'],['-Run','ON/OFF'],['-ClockIn','CLOCK']]],
 ['KEYBOARD', [['+KBGate','GATE'],['+Pressure','AFTERTOUCH'],['+KBVelocity','VELOCITY'],['+KBCV','KB CV'],['+Wheel','MOD WHL'],['+Expression','EXP CV']]],
 ['STEREO DELAY', [['-Feedback2','FB 2 CV'],['-DelaySync','SYNC'],['+DelayR','RIGHT'],['+DelayL','LEFT']]],
 ['EURORACK', [['+EuroR','RIGHT'],['+EuroL','LEFT']]]
]
let xx=294
for(const [section,jacks] of rear){
 for(const [name,caption] of jacks){
  target('jack',left+xx,top+563,name,21,{panel:'rear',section,caption})
  xx+=81
 }
 xx+=24
}
draw+=rect(214,691,183,300,3,'grain',.65)
const svg=`<svg xmlns="http://www.w3.org/2000/svg" xmlns:xlink="http://www.w3.org/1999/xlink" viewBox="${left} ${top} ${width} ${height}" width="${width}" height="${height}"><defs>${finish}</defs>${draw}</svg>`
const path=join(dir,'plate.svg')
writeFileSync(path,svg)
execFileSync('inkscape',[path,'-w',String(width*2),'-o','Assets/Graphics/Panel.png'])
writeFileSync('Assets/PanelLayout/panel_layout.json',JSON.stringify(layout,null,2)+'\n')
console.log(path)
