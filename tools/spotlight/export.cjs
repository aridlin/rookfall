const {chromium}=require('playwright');
const path=require('node:path');
const {pathToFileURL}=require('node:url');
const {copyFileSync}=require('node:fs');
const folder=path.resolve(process.argv[2]||'build/spotlight');
copyFileSync(path.join(__dirname,'Rookfall.svg'),path.join(folder,'Rookfall.svg'));
const base=pathToFileURL(folder).href;
(async()=>{
 const browser=await chromium.launch({executablePath:process.env.CHROMIUM || undefined,headless:true});
 try {
 const page=await browser.newPage();
 for(const [name,w,h] of [['main',1232,706],['header',920,430],['small',462,174],['vertical',748,896],['share',1200,630],['wordmark',2220,660]]){
 await page.setViewportSize({width:w,height:h});
 if(name==='wordmark')await page.goto(base+'/Rookfall.svg');
 else{
 require('node:fs').writeFileSync(path.join(folder,'composition.html'),`<!doctype html><meta charset="utf-8"><style>
 *{margin:0}body{background:white;overflow:hidden}img,.scrim{position:absolute}
 .art{object-fit:cover;height:100%;width:100%;object-position:90% 15%}
 .logo{width:50.5%;left:2.8%;top:47%;transform:translateY(-56%);}
 .header .logo{width:52%;left:2%}
 .header .art,.small .art{object-fit:fill;width:auto;right:-1%;height:115%;top:0}
 .small .art{height:115%;mask-image:linear-gradient(90deg,transparent 0%,black 21%)}
 .small .scrim,.header .scrim{inset:0;background:linear-gradient(90deg,#fff,#fff0 35%)}
 .small .logo{width:61%;left:1.9%}
 .vertical .art{height:82%;object-position:83% top}
 .vertical .scrim{inset:0;background:linear-gradient(#fff0 55%,#fff 75%)}
 .vertical .logo{top:83%;width:96%;left:2%}
 .share .logo{top:37%;width:52%;left:2.6%}
 .main:after,.header:after,.vertical:after,.small:after,.share:after{content:"";position:absolute;inset:3.3% 2.4%;background:linear-gradient(black,black) top left,linear-gradient(black,black) top left,linear-gradient(white,white) bottom right,linear-gradient(white,white) bottom right;background-size:4vw .52vw,.52vw 4vw,4vw .52vw,.52vw 4vw;background-repeat:no-repeat;pointer-events:none}
 .vertical:after{background-image:linear-gradient(black,black),linear-gradient(black,black),linear-gradient(black,black),linear-gradient(black,black)}
 .share p{position:absolute;left:4.7%;top:52%;font:800 38px/1 'Barlow Condensed';text-transform:uppercase;letter-spacing:1.2px;color:#000}
 .share span{display:inline-block;margin-top:24px;color:white;background:#bc3545;padding:10px 18px;font:700 26px/1 'IBM Plex Mono';text-transform:lowercase;letter-spacing:0}
 </style><body class="${name}"><img class="art" src="${base}/key-art.png"><div class="scrim"></div><img class="logo" src="${base}/Rookfall.svg">${name==='share'?'<p>Your move. Bring a hammer.<br><span>aridlin.pl/rookfall</span></p>':''}</body>`);
 await page.goto(base+'/composition.html');
 await page.evaluate(async()=>{await Promise.all([...document.images].map(x=>x.decode()));await document.fonts.ready});
 }
 await page.screenshot({path:folder+'/'+name+'.png',omitBackground:true});
 }
 }finally{await browser.close()}
})().catch(err=>{console.error(err);process.exit(1)});
