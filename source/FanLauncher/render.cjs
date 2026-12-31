const {chromium}=require('playwright'), path=require('path'),fs=require('fs');
(async()=>{
 const b=await chromium.launch({executablePath:'C:/Program Files (x86)/Microsoft/Edge/Application/msedge.exe',headless:true});
 try {
 const p=await b.newPage({viewport:{width:1280,height:720}});
 await p.goto(require('url').pathToFileURL(path.resolve(__dirname,'Collection.html')).href);
 await p.addStyleTag({content:'header nav{font-size:18px}#star{font-size:30px}#hero{right:-2vw;width:67%}footer{font-size:16px}article{padding-top:3.6vw}h1{max-width:49vw}dialog{position:fixed;inset:0;margin:auto;width:620px} dialog p{width:auto}'});
 await p.evaluate(()=>{document.querySelector('footer').innerHTML='<span>◀　Previous</span><span><kbd>−</kbd> Notes　　 <kbd>X</kbd> Favorite　　 <kbd>A</kbd> Play　　 <kbd>+</kbd> Exit</span><span>Next　▶</span>'; document.querySelector('#all').textContent='15 Games'});
 await p.evaluate(src=>{icons.MegaMet=src},'data:image/jpeg;base64,'+fs.readFileSync('../MegamixNX/launchers/MegaMet/icon.jpg').toString('base64')); await p.evaluate(async src=>{
  const logo=new Image(68,68);
  logo.src=src;
  logo.alt='MegaMan Fan Legacy Collection';
  logo.style.cssText='display:block;border-radius:8px;margin-right:16px;box-shadow:0 0 0 1px #28425a';
  document.querySelector('header .row').prepend(logo);
  await logo.decode();
  const r=logo.getBoundingClientRect();
  if(r.top<0||r.bottom>82||r.width!==68)throw Error('header bounds');
 },'data:image/jpeg;base64,'+fs.readFileSync('icon.jpg').toString('base64'));
 const asset=(file,type)=>'data:image/'+type+';base64,'+fs.readFileSync('../MegamixNX/launchers/SFXMM/'+file).toString('base64');
await p.evaluate(([icon,hero])=>{
 games.push(['SFXMM','Street Fighter X Mega Man','Crossover','Take on eight Street Fighter champions and use their signature moves against the next challenger.']);
 icons.SFXMM=icon;icons.SFXMMHero=hero;
},[asset('icon.jpg','jpeg'),'data:image/png;base64,'+fs.readFileSync('art/SFXMM-Title.png').toString('base64')]);
await p.evaluate(([icon,hero])=>{
 games.push(['MMForce','Mega Man Literal Force','Action platformer','Robots have turned hostile. Track down the mysterious artifact behind the chaos in Hisydum’s adventure.']);
 icons.MMForce=icon;icons.MMForceHero=hero;
},['lf.jpg','art/frame_1.png'].map(f=>'data:image/'+(f.endsWith('jpg')?'jpeg':'png')+';base64,'+fs.readFileSync(f).toString('base64')));
await p.evaluate(src=>{
 if(!/rock.*roll/i.test(games[4][1]))throw Error(games[4][1]);
 icons[games[4][0]]=src;
},'data:image/png;base64,'+fs.readFileSync('art/RockNRoll.png').toString('base64'));
const art8=f=>'data:image/png;base64,'+fs.readFileSync('art/'+f+'.png').toString('base64');
const badge=await p.evaluate(async ([face,title,sheet])=>{
 const sprites=await Promise.all([face,sheet].map(async src=>{const img=new Image();img.src=src;await img.decode();return img}));
 const canvas=document.createElement('canvas');canvas.width=canvas.height=256;
 const ctx=canvas.getContext('2d');ctx.imageSmoothingEnabled=false;
 ctx.fillStyle='#112037';ctx.fillRect(0,0,256,256);ctx.drawImage(sprites[0],0,0,256,256);
 // User-supplied Mega Man 8 PS1 title sheet, ripped by MaGma MK-II.
 const glyph=document.createElement('canvas');glyph.width=85;glyph.height=100;
 const g=glyph.getContext('2d');g.drawImage(sprites[1],235,4,85,100,0,0,85,100);
 const outline=document.createElement('canvas');outline.width=glyph.width;outline.height=glyph.height;
 const o=outline.getContext('2d');o.drawImage(glyph,0,0);o.globalCompositeOperation='source-in';o.fillStyle='black';o.fillRect(0,0,outline.width,outline.height);
 const x=canvas.width-glyph.width-10,y=10;
 const radius=6;
 for(let i=-radius;i<=radius;i++)for(let j=-radius;j<=radius;j++)if(i*i+j*j<=radius*radius)ctx.drawImage(outline,x+i,y+j);
 ctx.drawImage(glyph,x,y);
 games.push(['Rockman8FC','Mega Man 8 FC','8-bit demake','Follow the meteorite’s trail and take on eight Robot Masters in this 8-bit retelling of Mega Man 8.']);
 icons.Rockman8FC=canvas.toDataURL(); icons.Rockman8FCHero=title;
 return [icons.Rockman8FC,canvas.toDataURL('image/jpeg',0.99)];
},[art8('R8Windows'),art8('R8Title'),art8('PS1Sheet')]);
for(const [i,name] of ['Rockman8FC.png','Rockman8FC.jpg'].entries())fs.writeFileSync(name,Buffer.from(badge[i].split(',')[1],'base64'));
for(let j=0;j<15;j++){
 const key=await p.evaluate(async j=>{
 $("#hero").removeAttribute("style");show(j);if(j===13){$("#hero").style.cssText="width:360%;height:auto;left:-130%;top:50%;transform:translateY(-50%);image-rendering:pixelated";} $('#fav').textContent='Ⓨ  Next favorite';await Promise.all([...document.images].map(x=>x.decode()));
 if($('#play').getBoundingClientRect().bottom>465)throw Error('overflow '+j);
 if($('#desc').getBoundingClientRect().bottom>355)throw Error('description overflow '+j);return games[j][0]},j);
 console.log(j,key);
 await p.screenshot({path:__dirname+'/'+j+'.png'});
 }
 } finally {await b.close()} })()
