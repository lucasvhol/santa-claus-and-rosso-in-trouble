"""Run from repo root after compiling balance.cpp and redirecting stdout to build/silent/rows.js."""
import base64,io,wave,math,array,json
from pathlib import Path
out=Path("build/silent")
style="""<!doctype html><meta charset=utf-8><style>body{background:#102829;color:#fff1d5;font:17px/1.6 system-ui;margin:5% auto;width:92%;max-width:1150px}h1,b,a{color:#ffce86}button,select{font:inherit;padding:7px;background:#fff1d5;border:0;border-radius:5px;margin:5px}button{cursor:pointer}td,th{padding:7px;border-bottom:1px solid #466;text-align:left}section{background:#193936;padding:18px;margin:12px 0;border-radius:12px}canvas{width:95%}</style>"""
names="Pistol SMG Rifle Shotgun Icicle Bauble Star Swing Stab Dry Clip-out Clip-in Slide Bolt Shell Break Draw".split()
banks=[]
for base in [700,800]:
 bank=[]
 for i in range(17):
    raw=Path(f'build/combined/gen/blizzard/asset{base+i}.bin').read_bytes()
    assert int.from_bytes(raw[:4],'little')*2==len(raw)-4
    x=array.array('h',raw[4:])
    rms=math.sqrt(sum(a*a for a in x)/len(x))/32768
    assert rms>0
    buf=io.BytesIO()
    with wave.open(buf,'wb') as w:
        w.setparams((1,2,44100,0,'NONE','NONE'))
        w.writeframes(raw[4:])
    bank.append([base64.b64encode(buf.getvalue()).decode(),rms,max(map(abs,x))/32768,sum(abs(a)>=32767 for a in x)])
 banks.append(bank)
assert all(a!=b for a,b in zip(*banks))
(out/'Sounds.html').write_text(style+"""<title>Blizzard • Listening room</title><h1>Blizzard / Listening room</h1>
<select id=s></select><select id=mode><option>Single</option><option>Burst × 5</option><option>Magazine change</option><option>Knife flourish</option></select>
<label><input type=checkbox id=match checked> Match RMS</label> <label>Pitch <input type=range min=96 max=104 value=100 id=p oninput="v.value=this.value+'%'"><output id=v>100%</output></label>
<p>Switch profiles to restart the same take. Graphs show the isolated sample and its live spectrum. Measurements use unscaled PCM. Start at low volume.</p>
<div id=cards></div><script>
const bank="""+json.dumps(banks)+""",names="""+json.dumps(names)+""";
names.forEach(n=>s.add(new Option(n)))
let ctx,voices=[]
function show(){
 cards.innerHTML=''
 let i=mode.selectedIndex==3?7:mode.selectedIndex==2?10:s.selectedIndex
 bank.forEach((b,j)=>{
 let [data,r,pk,clip]=b[i]
 cards.insertAdjacentHTML('beforeend','<section><button onclick="play('+j+')">▶ '+(j?'Refined':'Current')+'</button> '+(20*Math.log10(r)).toFixed(1)+' dBFS RMS · peak '+(100*pk).toFixed(1)+'% · '+clip+' samples at limit · <a download="'+names[i]+j+'.wav" href="data:audio/wav;base64,'+data+'">WAV</a><br><canvas width=900 height=120></canvas></section>')
 let g=cards.lastChild.querySelector('canvas').getContext('2d'),a=atob(data)
 g.fillStyle=j?'#ffce86':'#8cd7ba'
 for(let k=44;k<a.length;k+=2){let y=(a.charCodeAt(k+1)+128)%256-128;g.fillRect(550*k/a.length,60,1,y*.45)}
 })
}
s.onchange=mode.onchange=show;show()
let serial=0
async function play(j){
 const id=++serial
 ctx??=new AudioContext()
 voices.forEach(x=>x.stop());voices=[]
 await ctx.resume()
 let m=mode.selectedIndex,i=s.selectedIndex,an=ctx.createAnalyser(),g=cards.children[j].querySelector('canvas').getContext('2d')
 an.connect(ctx.destination)
 let seq=m==2?[10,11,12]:m==3?[7]:Array(m==1?5:1).fill(i)
 let buffers=await Promise.all(seq.map(k=>ctx.decodeAudioData(Uint8Array.from(atob(bank[j][k][0]),c=>c.charCodeAt(0)).buffer)))
 if(id!=serial)return
 let t=ctx.currentTime+.02
 seq.forEach((k,n)=>{
 let src=ctx.createBufferSource(),gain=ctx.createGain()
 src.buffer=buffers[n];src.playbackRate.value=m==3?(j?1.04:1.5):p.value/100
 gain.gain.value=(m==3?.35:1)*(match.checked?Math.min(...bank.map(b=>b[k][1]))/bank[j][k][1]:1)
 src.connect(gain).connect(an);src.start(t);voices.push(src)
 t+=m==2?.38:([.38,.075,.16,.95,1.4,.95,1.6][k]||.55)
 })
 function draw(){if(id!=serial||ctx.currentTime>t+1)return
 let a=new Uint8Array(an.frequencyBinCount);an.getByteFrequencyData(a);g.clearRect(560,0,340,120)
 for(let n=0;n<330;n++)g.fillRect(565+n,120,1,-a[n*3]*.44)
 requestAnimationFrame(draw)}
 draw()
}
</script>""",encoding="utf8")
rows=(out/'rows.js').read_text()
assert rows.count('],')==5*4*6*4*(1+5+4+5+3+5+5+5)
(out/'Balance.html').write_text(style+"""<title>Blizzard • Balance</title><h1>Blizzard / Encounter study</h1>
Chapter <select id=ch></select> <select id=lv></select> <select id=role></select> <select id=dist></select> <select id=stance></select>
<p>Shotgun hits <input id=pel type=range min=1 max=8 value=8> <output id=count></output> / 8</p>
<section id=summary></section><table><thead><tr><th>Weapon<th>Damage<th>Shots<th>Ammo<th>Reloads<th>Seconds<th>Trial shots</thead><tbody id=result></tbody></table>
<p>Simulated sustained hits from a full magazine. Reload time is added to firing intervals. No travel time, misses beyond the chosen pellet count or movement. Knife uses slash. Explosives use blast centre. Weapons beyond range are omitted. Incoming damage uses role contact values, excluding special attacks.</p>
<section><b>Trials only · live rules unchanged</b><p id=advice></p>
Two hits landing less than 700 ms apart share protection. At 710 ms the second can hurt again. Test staggering warnings so the second threat is visible before the first impact. Actual attack overlap requires gameplay capture.</section>
<script>const rows=["""+rows+"""]
function add(e,list){list.forEach(x=>e.add(new Option(x)));e.oninput=render}
add(ch,[1,2,3,4,5]);add(lv,['Easy','Normal','Hard','Nightmare']);lv.selectedIndex=1
add(role,['Rusher','Thrower','Leaper','Brute','Roller','Flyer']);add(dist,[2,6,12,24,35].map(x=>x+' m'))
add(stance,['Body','Head','Walking thrower / rolled','Open / brute back'])
pel.oninput=render
function render(){
 count.value=pel.value;result.innerHTML=''
 for(let [c,l,r,i,m,s,h,d,n,a,clip,dt,rt,hit,...survive] of rows){
 if(c!=ch.value||l!=lv.selectedIndex||r!=role.selectedIndex||m!=parseInt(dist.value)||s!=stance.selectedIndex)continue
 let dmg=d*(n==8?+pel.value:1),shots=Math.ceil(h/dmg),reload=clip?Math.floor((shots-1)/clip):0
 let trial=r==5&&l==1?40:h
 summary.innerText=h+' HP · Contact '+hit+' · Hits to defeat player at 100 HP with 0 / 50 / 100 armour = '+survive.join(' / ')
 advice.innerText=['Stagger simultaneous rushes and extend missed strike recovery.','Compare stationary body resistance beyond 10 m with walking resistance.','Lock landing position earlier and allow a dodge before impact.','Keep the double damage back opening. Check late chapter reload pressure.','Make the 1.6 s uncurl opening clearer before reducing shell resistance.','Trial a 40 HP cap on Normal to preserve close pistol kills.'][r]
 result.insertAdjacentHTML('beforeend','<tr>'+[['Knife','Pistol','SMG','Rifle','Shotgun','Icicle','Bauble','Star'][i],dmg,shots,a?shots*a:'Free',reload,((shots-1)*dt+reload*rt).toFixed(2),Math.ceil(trial/dmg)].map(x=>'<td>'+x).join('')+'</tr>')
 }}
render()</script>""",encoding='utf8')
import subprocess
for name in ('Balance','Sounds'):
 script=(out/(name+'.html')).read_text(encoding='utf8').split('<script>')[1].split('</script>')[0]
 subprocess.run(['node','--check'],input=script.encode(),check=True)
for f in (out/'original/carols').glob('*.mid'):
 data=(Path('assets/carols')/f.name).read_bytes()
 assert data.startswith(b'MThd') and data.endswith(b'\xff\x2f\x00'),f
 assert (data!=f.read_bytes()) == (f.name[:9] in ('Winter 16','Winter 19','Winter 20','Winter 21','Winter 22')),f
print('Verified audio banks, scripts, balance matrix and MIDI selection')
