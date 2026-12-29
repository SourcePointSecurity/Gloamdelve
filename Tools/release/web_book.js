// Export the five Windows manuals as a static, controller-friendly site.
// node Tools/release/web_book.js "<installed game folder>" "<site>/book"
// Supply Playwright with Chromium, or set CHROME_PATH to an installed Chrome.
// --original keeps the release artwork at native resolution for the offline guide.
// --html-only refreshes just the pages after an export.
'use strict';
const fs = require('node:fs');
const path = require('node:path');
const [src, dest, ...opts] = process.argv.slice(2);
if (!src || !dest) throw Error('Specify the installed game and the book output directory');
const input = fs.realpathSync(src);
const output = path.resolve(dest);
if (output === input || path.basename(output) !== 'book') throw Error('Choose a new book folder');
const folders = ['FieldGuide','Encounters','Portraits','Atlas','FirstDescent'];
const pages = ['ATLAS','FIELD_GUIDE','BESTIARY','HOW TO PLAY',"WHAT'S NEW"];
const original = opts.includes('--original');
function link(label) {
  return '<a class="back-home" href="../index.html" aria-label="Gloamdelve home" title="Back to the films and release">'+label+'</a>';
}
function once(s, before, after) {
  if (s.split(before).length!==2) throw Error('Unexpected page markup at '+before);
  return s.replace(before, () => after);
}
function page(title) {
  const file = title+'.html';
  let text = fs.readFileSync(path.join(input,file),'utf8').replaceAll('\r','');
  text = once(text,'</style>', 'a.back-home{color:inherit;text-decoration:none;font:inherit;padding:0;border:0;background:none}a.back-home:hover,a.back-home:focus-visible{color:#ffe0a8;text-decoration:underline}\n</style>');
  if (title==='FIELD_GUIDE') {
    text = once(text,'</svg>GLOAMDELVE</div>','</svg>'+link('GLOAMDELVE')+'</div>');
    // #Hero still opens that class. Existing #Hero/Second/... plans keep their format.
    const select = [
      "const entryTab=savedPlan[1]==='Equipment' || savedPlan[1]==='Reactions' ? savedPlan[1] : 'Classes'",
      "if(entryTab==='Classes' && savedPlan[1]==='Skill'){",
      " const n=db.skills.filter(s=>s.hero===current.id).findIndex(s=>s.id===savedPlan[2])",
      " if(n>=0)selected=n",
      "}",
      "switchTab(entryTab)",
      "if(entryTab==='Equipment' && savedPlan[0]===current.id){",
      " const select=el('wearer'); select.value=current.id; select.dispatchEvent(new Event('change'))",
      "}"
    ].join('\n');
    text = once(text,"\nswitchTab('Classes')\n</script>",'\n'+select+'\n</script>');
  } else if(title==='ATLAS') {
    text = once(text,'<span>GLOAMDELVE</span>','<span>'+link('GLOAMDELVE')+'</span>');
  } else if(title==='HOW TO PLAY') {
    text = once(text,'<h1>Gloamdelve</h1>','<h1>'+link('Gloamdelve')+'</h1>');
  } else {
    text = once(text,'<div class="eyebrow">Gloamdelve &nbsp;','<div class="eyebrow">'+link('Gloamdelve')+' &nbsp;');
  }
  fs.writeFileSync(path.join(output,file),text.replace(/[ \t]+$/gm, ''),'utf8');
}

function includeLoot(){
  const report = path.resolve(__dirname, '../../Docs/LOOT_2_0.html');
  if(!fs.existsSync(report)) return;
  const html = fs.readFileSync(report,'utf8').replaceAll('https://sourcepointsecurity.github.io/Gloamdelve/book/', '');
  fs.writeFileSync(path.join(output,'LOOT.html'),once(html,'GLOAMDELVE &nbsp; 2.0',link('GLOAMDELVE &nbsp; 2.0')),'utf8');
}
async function build(){
  if (opts.includes('--html-only')) {
    if (!fs.existsSync(path.join(output,'FieldGuide','T_Item_Lampstaff.webp'))) throw Error('Export the art first');
    pages.forEach(page);
    includeLoot();
    return;
  }
  fs.mkdirSync(output,{recursive:true});
  if (fs.readdirSync(output).length && !opts.includes('--resume')) throw Error('Use an empty book folder or --resume');
  const items = [];
  for(const folder of folders){
    fs.mkdirSync(path.join(output,folder),{recursive:true});
    for(const doctype of fs.readdirSync(path.join(input,folder),{withFileTypes:true})){
      const name = doctype.name;
      if (!doctype.isFile() || !/^[\w-]+\.(webp|png|wav)$/.test(name)) throw Error('Unexpected guide asset '+name);
      const from = path.join(input,folder,name);
      const to = path.join(output,folder,name);
      if (opts.includes('--resume') && fs.existsSync(to) && fs.statSync(to).size>0) continue;
      if (original || !name.endsWith('.webp')) {
        fs.copyFileSync(from,to,fs.constants.COPYFILE_EXCL);
        continue;
      }
      // Match web previews to their display sizes. The download retains native images.
      const max = folder==='FieldGuide' ? (/^T_(Figure|Action)_/.test(name)?840:
        /^T_Item_/.test(name)?400:256) : folder==='Portraits'?704:1440;
      items.push({from,to,max});
    }
  }
  if(items.length) {
    const {chromium} = require(process.env.GLOAM_BROWSER_DRIVER || 'playwright');
    const browser = await chromium.launch({headless:true,executablePath:process.env.CHROME_PATH||undefined,
      args:['--disable-gpu','--disable-background-networking']});
    try {
      const window = await browser.newPage();
      let total = 0;
      for (let i=0;i<items.length;i+=8) {
        const batch = items.slice(i,i+8);
        const data = batch.map(({from,max})=>({bytes:fs.readFileSync(from).toString('base64'),max}));
        const results = await window.evaluate(async entries=>{
          return Promise.all(entries.map(async ({bytes,max})=>{
            const img = new Image();
            img.src='data:image/webp;base64,'+bytes;
            await img.decode();
            const ratio=Math.min(1,max/Math.max(img.width,img.height));
            if (ratio===1) return bytes;
            const canvas=document.createElement('canvas');
            canvas.width=Math.max(1,Math.round(img.width*ratio));
            canvas.height=Math.max(1,Math.round(img.height*ratio));
            const c=canvas.getContext('2d');
            c.imageSmoothingQuality='high';
            c.drawImage(img,0,0,canvas.width,canvas.height);
            const url=canvas.toDataURL('image/webp',max > 500 ? .87 : .84);
            if (!url.startsWith('data:image/webp;base64,')) throw Error('WebP output unavailable');
            return url.split(',')[1];
          }));
        },data);
        batch.forEach(({to},n)=>{
          const buffer=Buffer.from(results[n],'base64');
          if (buffer.toString('ascii',8,12)!=='WEBP') throw Error('Bad preview '+to);
          fs.writeFileSync(to,buffer,{flag:'wx'});
          total+=buffer.length;
        });
        if (i%400===0) console.log(i,items.length,total);
      }
      console.log('Web previews',items.length,total,'bytes');
    } finally {await browser.close()}
  }
  pages.forEach(page);
  includeLoot();
  console.log('Exported all five guides.');
}
build().catch(err=>{console.error(err);process.exitCode=1});
