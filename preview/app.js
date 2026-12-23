const canvas=document.querySelector('#screen'),ctx=canvas.getContext('2d');
const status=document.querySelector('#status');
const colors={bg:'#131825',panel:'#1b2130',surface:'#242d41',border:'#374054',text:'#eef1fb',muted:'#99a3bd',accent:'#8fa8ff',blue:'#8fa8ff',green:'#16a36a'};
let spec={ActiveX:128,CarouselY:184,ActiveWidth:192,ActiveHeight:128,MiniSize:96,Gap:16,SlideStiffness:1700,SlideDamping:52,SettingsLeft:16,SettingsLeftWidth:192,SettingsRight:224,SettingsRightWidth:400,SettingsTop:48,SettingsHeight:384,SettingsCategoryY:104,SettingsCategoryStep:40,SettingsOptionY:120,SettingsOptionStep:48};
fetch('../src/ui/MotionSpec.hpp').then(r=>r.text()).then(t=>{for(const k in spec){const line=t.split('\n').find(l=>l.includes(k+' ='));if(line)spec[k]=parseFloat(line.split('=')[1]);}
 for(const line of t.split('\n')){let m=line.match(/Color_(\w+) = 0x([\da-f]+)/i);if(m)palette[m[1]]='#'+m[2]}}).catch(()=>{});
const assets={},scaledAssets=new Map();
let needsDraw=true;
function load(key,path){let im=new Image();im.onload=()=>{needsDraw=true};im.src='../assets/'+path;assets[key]=im;}
const emus=[['snes','SNES9x'],['gba','mGBA'],['nds','Nintendo DS'],['ps1','PlayStation'],['psp','PSP'],['n64','Nintendo 64']];
const palette={snes:'#604fc9',gba:'#279cc8',nds:'#4685c8',ps1:'#9c627e',psp:'#516da4',n64:'#bd7853'};
for(const [id] of emus){load(id,'emulators/covers/'+id+'.png');load(id+'bg','emulators/backgrounds/'+id+'.png');}
for(const n of ['home','ports','media','files','settings','profile','emulators'])load(n,'icons/icon_'+n+'.png');
load('wordmark','icons/madora_wordmark_light.png');
for(let i=0;i<6;i++)load('av'+i,'avatars/'+['1F60A','1F60E','1F60D','1F680','1F3AE','1F47E'][i]+'.png');
const baseItems=[...emus.map(([id,title])=>({id,title,kind:'Emulador'})),{id:'ports',title:'PortMaster',kind:'Port'},{id:'media',title:'Multimedia',kind:'App'},{id:'files',title:'Archivos',kind:'App'},{id:'settings',title:'Ajustes',kind:'App'}];
const categories=[
 ['Pantalla y audio',['Tema','Color de acento','Fondo','Brillo','Modo nocturno','Volumen','Música de fondo','Sonidos de interfaz','Contador de FPS']],
 ['Red y Wi-Fi',['Estado de conexión','Buscar redes','Wi-Fi','SSH','Samba']],
 ['Controles',['Orden de jugadores','Atajos','Intercambiar A y B']],
 ['Fondo y personalización',['Pantalla de bloqueo','Distorsión','Color del reloj','Contorno','Tamaño de Continuar','PIN','Foto de perfil','Cambiar icono']],
 ['PortMaster y ports',['Buscar actualizaciones','Nuevos ports','Actualizar biblioteca']],
 ['Emuladores',[]],['Ajustes dArkOS',['Herramientas','Configuración Wi-Fi']],
 ['Sistema y actualizaciones',['Buscar actualización','Notas de la versión','Idioma','Zona horaria','Versión','Copias de seguridad']],
 ['Apagado y avanzados',['Suspender','Reiniciar','Apagar','Cambiar usuario','Restablecer interfaz']],
 ['Más ajustes',['Juegos','Colecciones','Scraper','Cuenta','Favoritos']]];
const setup=['Bienvenido','Foto de perfil','Nombre','Edad','Juegos favoritos','Tema','Idioma','Zona horaria','Internet','Paquetes y actualizaciones','Términos de uso','Uso de juegos y ports','Todo listo'];
fetch('settings.json').then(r=>r.json()).then(groups=>{
 const titles={'display':'Pantalla y audio','network':'Red y Wi-Fi','lockscreen':'Fondo y personalización','portmaster':'PortMaster y ports','tools':'Ajustes dArkOS','system':'Sistema y actualizaciones','quit':'Apagado y avanzados','collections':'Más ajustes'};
 for(const group of groups){let i=['display','network','controllers','lockscreen','portmaster','emulators','tools','system','quit','collections'].indexOf(group.id);if(i>=0&&group.id!=='emulators'){categories[i][0]=titles[group.id]||group.title;categories[i][1]=group.options.map(o=>o.label)}}
}).catch(()=>{});
const keys=['Up','Down','Left','Right','A','B','X','Y','L1','R1','Start','Select','FN','Power','R2'];
const entry=document.querySelector('#entry'),entryText=document.querySelector('#entryText');
let entryPurpose='';
function openEntry(purpose,value=''){
 entryPurpose=purpose;document.querySelector('#entryLabel').textContent=purpose;
 entryText.value=value;entry.showModal();entryText.focus();
}
entry.addEventListener('close',()=>{if(entry.returnValue!=='ok')return;
 const value=entryText.value.trim();if(!value)return;
 if(entryPurpose==='Buscar'){s.search=value;s.tab=0;const n=items().findIndex(i=>i.title.toLowerCase().includes(value.toLowerCase()));if(n>=0){s.idx=n;s.previous=n;s.progress=1;s.screen='home';s.modal=''}else s.notifications.unshift('Sin resultados para '+value)}
 if(entryPurpose==='Nombre')s.name=value;
 if(entryPurpose==='PIN'&&/^\d{6}$/.test(value))s.settings.pinSet=true;
 save();
});
let s;
function reset(){s={screen:'home',tab:1,idx:0,previous:0,direction:1,progress:1,velocity:0,clock:0,cat:0,opt:0,pane:false,modal:'',returnScreen:'home',avatar:0,name:'Jugador',theme:1,settings:{},profile:0,lockCount:0,game:'',suspended:'',notifications:['Madora OS 3 PITAYA está lista'],sleep:false,oobe:0,fn:false,search:'',media:0,files:0,volume:80,brightness:85,enabledFps:true,items:baseItems.map(o=>({...o}))};applyTheme(true);}
reset();
function rr(x,y,w,h,r,fill,stroke){if(w<=0||h<=0)return;ctx.beginPath();ctx.roundRect(x,y,w,h,Math.min(r,w/2,h/2));if(fill){ctx.fillStyle=fill;ctx.fill()}if(stroke){ctx.strokeStyle=stroke;ctx.lineWidth=1.5;ctx.stroke()}}
function txt(t,x,y,size=16,col=colors.text,align='left',weight=400){ctx.fillStyle=col;ctx.font=weight+' '+size+'px Poppins,system-ui,sans-serif';ctx.textAlign=align;ctx.textBaseline='middle';ctx.fillText(String(t),x,y);ctx.textAlign='left'}
function image(id,x,y,w,h,round=0){const im=assets[id];if(!im?.complete||!im.naturalWidth||w<=0||h<=0)return false;
 // Decode and resize large artwork once. Scaling full-size PNGs each frame
 // was particularly expensive in embedded browsers.
 const bg=id.endsWith('bg'),key=id+(bg?'|bg':'|cover');let cached=scaledAssets.get(key);
 if(!cached){cached=document.createElement('canvas');const max=bg?640:224,scale=Math.min(1,max/Math.max(im.naturalWidth,im.naturalHeight));cached.width=Math.max(1,Math.round(im.naturalWidth*scale));cached.height=Math.max(1,Math.round(im.naturalHeight*scale));const c=cached.getContext('2d');c.imageSmoothingQuality='medium';c.drawImage(im,0,0,cached.width,cached.height);scaledAssets.set(key,cached)}
 ctx.save();if(round){ctx.beginPath();ctx.roundRect(x,y,w,h,round);ctx.clip()}ctx.drawImage(cached,x,y,w,h);ctx.restore();return true}
function fitImage(id,x,y,w,h){const im=assets[id];if(!im?.complete||!im.naturalWidth)return false;const z=Math.min(w/im.naturalWidth,h/im.naturalHeight);return image(id,x+(w-im.naturalWidth*z)/2,y+(h-im.naturalHeight*z)/2,im.naturalWidth*z,im.naturalHeight*z)}
function items(){if(s.tab===1)return s.items.filter(i=>i.kind==='Emulador');if(s.tab===2)return s.items.filter(i=>s.settings['fav_'+i.id]);return s.items}
function selected(){let a=items();return a[s.idx]||a[0]}
function panel(x,y,w,h,active=false){rr(x,y,w,h,16,active?colors.surface:colors.panel,active?colors.accent:colors.border)}
function top(){if(!image('wordmark',24,20,104,18))txt('madora',24,30,16,colors.text,'left',700);txt('♧',424,32,17,colors.muted,'center');txt('◉',456,32,17,colors.text,'center');txt('▰',488,32,17,colors.green,'center');txt('68%',524,32,12,colors.muted,'center',600);txt('12:00',568,32,13,colors.text,'center',600);image('av'+s.avatar,592,16,32,32,16)}
function bottom(){rr(0,448,640,32,0,colors.bg);rr(16,452,72,24,12,colors.text);txt('MADORA',52,464,12,colors.bg,'center',600);txt('Menú',96,464,13);txt('FN + X  Buscar     SELECT / B  Ajustes     A  Seleccionar',624,464,13,colors.muted,'right')}
function slot(n){return n===0?spec.ActiveX:n<0?spec.ActiveX+n*(spec.MiniSize+spec.Gap):spec.ActiveX+spec.ActiveWidth+spec.Gap+(n-1)*(spec.MiniSize+spec.Gap)}
// One continuous camera drives both position and size during rapid input.
const homeMotion={pos:0,target:0,velocity:0},systemMotion={pos:0,target:0,velocity:0};
let categoryScroll=0,optionScroll=0,lastCategory=-1,viewFade=1,viewFrom='',viewStarted=0;
function resetMotion(m,index=0){m.pos=m.target=index;m.velocity=0;needsDraw=true}
function advanceMotion(m,dt){
 const e=m.pos-m.target,v=m.velocity,k=spec.SlideStiffness,d=spec.SlideDamping;
 if(Math.abs(e)<.0005&&Math.abs(v)<.01){m.pos=m.target;m.velocity=0;return false}
 const omega=Math.sqrt(Math.max(.01,k-d*d/4)),decay=Math.exp(-d*dt/2),c=Math.cos(omega*dt),sn=Math.sin(omega*dt);
 m.pos=m.target+decay*(e*c+(v+d*e/2)*sn/omega);
 m.velocity=decay*(v*c-(d*v/2+k*e)*sn/omega);
 return true;
}
function wrap(n,count){return ((n%count)+count)%count}
function cards(a,m,system=false){
 if(!a.length)return;
 const base=Math.floor(m.pos),p=m.pos-base;
 ctx.save();ctx.beginPath();ctx.rect(16,spec.CarouselY,608,spec.ActiveHeight);ctx.clip();
 for(const n of (p<.5?[0,1,-1,2,-2,3,4,5,-3]:[1,0,2,-1,3,-2,4,5,-3])){
  const id=wrap(base+n,a.length);
  const x=slot(n)+(slot(n-1)-slot(n))*p;
  const shape=(n===0?1-p:0)+(n===1?p:0);
  const w=spec.MiniSize+(spec.ActiveWidth-spec.MiniSize)*shape,h=spec.MiniSize+(spec.ActiveHeight-spec.MiniSize)*shape;
  const y=spec.CarouselY+(spec.ActiveHeight-h)/2,item=a[id];
  if(x+w<16||x>624)continue;
  const focus=id===(system?s.rom:s.idx);
  rr(x,y,w,h,16,palette[item.id]||colors.panel,focus?colors.accent:colors.border);
  ctx.save();ctx.beginPath();ctx.roundRect(x,y,w,h,16);ctx.clip();
  if(!(system?false:fitImage(item.id,x,y,w,h))){
   if(system)fitImage(s.system.id,x+16,y+12,w-32,h-24);
   else txt(item.title.slice(0,2).toUpperCase(),x+w/2,y+h/2,22,colors.text,'center',600);
  }
  ctx.restore();
  if(!system&&s.suspended===item.id&&shape>.75){rr(x+8,y+8,82,22,11,colors.green);txt('Suspendido',x+49,y+19,12,'white','center')}
 }
 ctx.restore();
}
function carousel(){let it=selected();if(!it)return;
 txt(it.kind,16,124,14,colors.accent);txt(it.title,16,152,27,colors.text,'left',600);rr(528,128,96,32,16,colors.green);txt(s.suspended===it.id?'Seguir':'▶ Jugar',576,144,15,'#102214','center',600);
 cards(items(),homeMotion);
}
function home(){top();txt('‹ L1',160,70,13,colors.muted);['Inicio','Emuladores','Favoritos'].forEach((v,i)=>{let x=[198,272,370][i],w=[68,94,82][i];rr(x,56,w,28,14,s.tab===i?colors.blue:colors.panel,colors.border);txt(v,x+w/2,70,13,colors.text,'center')});txt('R1 ›',476,70,13,colors.muted);
 if(s.tab===2){let fav=s.items.filter(i=>s.settings['fav_'+i.id]);if(!fav.length){txt('Marca un elemento con Y para verlo aquí',320,234,17,colors.muted,'center');bottom();return;}}
 carousel();let dockX=16;['Perfil','Buscar','Multimedia','Mandos','Ajustes'].forEach((v,i)=>{let active=s.dock===i,w=active?112:40;rr(dockX,424,w,40,20,active?colors.surface:colors.panel,active?colors.accent:colors.border);txt(['●','⌕','▣','✥','⚙'][i],dockX+20,444,20,active?colors.accent:colors.muted,'center');if(active)txt(v,dockX+66,444,13,colors.text,'center');dockX+=w+8});txt('A Iniciar   + Opciones',624,444,13,colors.muted,'right');}
function list(title,rows,index,subtitle=''){top();txt(title,24,74,25,colors.text,'left',600);if(subtitle)txt(subtitle,24,100,13,colors.muted);let start=Math.max(0,index-6);ctx.save();ctx.beginPath();ctx.rect(16,116,608,324);ctx.clip();rows.slice(start,start+8).forEach((v,i)=>{let y=120+i*40,sel=start+i===index;rr(20,y,600,36,10,sel?colors.surface:colors.bg,sel?colors.accent:null);txt(v,36,y+18,16,sel?colors.text:colors.muted)});ctx.restore();bottom()}
function settings(){let [title,opts]=categories[s.cat];if(s.cat===5)opts=emus.map(e=>e[1]+' · Emulador');top();
 panel(spec.SettingsLeft,spec.SettingsTop,spec.SettingsLeftWidth,spec.SettingsHeight);txt('Ajustes',32,72,20,colors.text,'left',600);
 ctx.save();ctx.beginPath();ctx.rect(24,96,176,280);ctx.clip();
 categories.forEach(([name],i)=>{let active=i===s.cat,y=spec.SettingsCategoryY+(i-categoryScroll)*spec.SettingsCategoryStep;rr(24,y,176,32,16,active?colors.blue:colors.panel);txt(name,32,y+16,12,active?'white':colors.muted)});ctx.restore();
 panel(spec.SettingsRight,spec.SettingsTop,spec.SettingsRightWidth,spec.SettingsHeight,s.pane);txt(title,240,72,22,colors.text,'left',600);
 txt(s.pane?'B Categorías · A Editar':'A Abrir opciones',240,100,13,colors.muted);
 ctx.save();ctx.beginPath();ctx.rect(232,112,384,296);ctx.clip();
 opts.forEach((v,i)=>{let y=spec.SettingsOptionY+(i-optionScroll)*spec.SettingsOptionStep,sel=s.pane&&i===s.opt;rr(236,y,376,40,12,sel?colors.surface:colors.panel,sel?colors.accent:colors.border);txt(v,248,y+20,15);if(s.settings[v]!==undefined)txt(s.settings[v],600,y+20,12,colors.muted,'right')});ctx.restore();bottom();}
const choices={'Tema':['Claro','Oscuro'],'Color de acento':['Azul cielo','Menta','Coral','Lavanda','Ámbar'],'Fondo':['Cielo','Puro','Menta','Atardecer'],'Idioma':['Español','English'],'Zona horaria':['America/Bogota','America/Mexico_City','Europe/Madrid','UTC'],'Distorsión':['Ninguno','Ondulado','Perspectiva','Prisma'],'Color del reloj':['Grafito','Azul','Lavanda','Menta','Blanco'],'Contorno':['Suave','Fino','Marcado']};
function adjust(v,d){
 if(choices[v]){let a=choices[v],i=a.indexOf(s.settings[v]);s.settings[v]=a[(Math.max(0,i)+d+a.length)%a.length];if(v==='Tema')applyTheme(s.settings[v]==='Oscuro');return true}
 if(['Brillo','Volumen','Tamaño de Continuar'].includes(v)){let n=Number(s.settings[v]??(v==='Tamaño de Continuar'?100:85));s.settings[v]=Math.max(10,Math.min(130,n+d*5))+'%';return true}
 return false;
}
function applyTheme(dark){Object.assign(colors,dark?{bg:'#131825',panel:'#1b2130',surface:'#242d41',border:'#374054',text:'#eef1fb',muted:'#99a3bd',accent:'#8fa8ff',blue:'#8fa8ff',green:'#16a36a'}:{bg:'#faf8ff',panel:'#ffffff',surface:'#ededf8',border:'#c2c6d7',text:'#191b23',muted:'#424654',accent:'#2f6fed',blue:'#2f6fed',green:'#16a34a'});}
const storageKey='madora-virtual-v1';
function save(){try{localStorage.setItem(storageKey,JSON.stringify({settings:s.settings,avatar:s.avatar,name:s.name,suspended:s.suspended}))}catch{}}
try{const saved=JSON.parse(localStorage.getItem(storageKey)||'null');if(saved){Object.assign(s,saved);applyTheme(s.settings.Tema==='Claro'?false:true)}}catch{}
function settingAction(v){
 if(!v)return;
 if(emus.some(e=>e[1]===v||v.startsWith(e[1]+' ·'))){s.modal='Emulador';s.editSystem=v.split(' ·')[0];return}
 if(v==='Buscar y actualizar Madora'||v==='Buscar novedades'||v==='Buscar actualización'||v==='Buscar actualizaciones'){s.modal='Actualización';s.notifications.unshift('Comprobación virtual de actualizaciones');return}
 if(v==='Suspender consola'){s.screen='lock';s.sleep=true;s.lockCount=0;return}
 if(v==='Apagar consola'||v==='Apagar'){s.sleep=true;s.screen='lock';return}
 if(v==='Reiniciar consola'||v==='Reiniciar'){s.screen='lock';s.sleep=false;return}
 if(v==='Bloquear pantalla'){s.screen='lock';s.sleep=false;s.lockCount=0;return}
 if(v==='Configurar PIN'||v==='Cambiar PIN'){openEntry('PIN');return}
 if(v==='Cambiar nombre'){openEntry('Nombre',s.name);return}
 if(choices[v]){adjust(v,1);return}
 if(['Brillo','Volumen','Tamaño de Continuar'].includes(v)){adjust(v,1);return}
 if(v==='Buscar actualización'||v==='Buscar actualizaciones'||v==='Buscar novedades'){s.modal='Actualización';s.notifications.unshift('Comprobación virtual de actualizaciones');return}
 if(v==='Suspender'){s.screen='lock';s.lockCount=0;return}
 if(v==='Cambiar usuario'||v==='Foto de perfil'||v==='Cambiar imagen'){s.screen='profile';return}
 if(v==='Apagar'||v==='Suspender consola'){s.sleep=true;s.screen='lock';return}
 if(v==='Reiniciar'){s.screen='lock';s.sleep=false;return}
 if(v==='Restablecer interfaz'){s.modal='Restablecer interfaz';return}
 if(v==='Buscar redes'||v==='Buscar y conectar'){s.modal='Redes Wi-Fi';return}
 if(v==='Notas de la versión'){s.modal='Notas de la versión';return}
 s.settings[v]=s.settings[v]==='Activado'?'Desactivado':'Activado';
}
function lock(){if(s.sleep){rr(0,0,640,480,0,'#000');return}top();txt('12:00',40,115,56);txt(s.suspended?'En pausa · '+s.suspended:'Madora',40,172,18,colors.muted);rr(180,410,280,36,18,colors.panel,colors.border);txt(s.suspended?'FN Continuar · X Cerrar · B Inicio':s.lockCount?'Pulsa FN otra vez':'Pulsa FN dos veces',320,428,15,colors.text,'center')}
function profile(){top();txt('¿Quién está jugando?',320,90,25,colors.text,'center',600);for(let i=0;i<6;i++){let x=56+i*90;rr(x,154,72,72,36,colors.panel,i===s.avatar?colors.accent:colors.border);image('av'+i,x+6,160,60,60,30);txt(i===s.avatar?s.name:'Perfil '+(i+1),x+36,250,13,colors.muted,'center')}bottom()}
function oobe(){top();let i=s.oobe;txt('Configuración inicial · '+(i+1)+'/13',24,72,16,colors.accent);panel(40,104,560,300);txt(setup[i],72,156,28,colors.text,'left',600);txt(i===1?'Elige tu imagen con izquierda y derecha':i===2?s.name:'A para continuar · B para volver',72,210,16,colors.muted);image('av'+s.avatar,430,154,120,120,60);bottom()}
function game(){rr(0,0,640,480,0,'#182337');txt(s.game||'Juego',320,160,32,colors.text,'center',600);txt('Sesión virtual',320,208,16,colors.muted,'center');txt('FN · Suspender     FN + START · Cerrar',320,420,16,colors.muted,'center')}
function overlay(){if(!s.modal)return;rr(0,0,640,480,0,'#090c16bb');panel(76,108,488,264,true);txt(s.modal,104,144,23,colors.text,'left',600);let lines=s.modal==='Notificaciones'?s.notifications:s.modal==='Buscar'?['Buscar en la biblioteca',s.search||'Usa X para escribir']:s.modal==='Emulador'?[s.editSystem,'Núcleo: '+(s.settings['core_'+s.editSystem]||'Predeterminado'),'Izquierda / derecha para cambiar','B para volver']:s.modal==='PIN'?['Introduce un PIN de prueba','A para confirmar · B para volver']:s.modal==='Cerrar juego'||s.modal==='Cerrar juego anterior'?['La sesión pausada se cerrará.','A para cerrar · B para cancelar']:s.modal==='Sesión suspendida'?['Continuar','Cerrar sesión']:s.modal==='Actualización'?['Comprobación virtual completada','A para volver']:['A para confirmar · B para volver'];
 lines.slice(0,5).forEach((v,i)=>txt(v,104,190+i*30,16,colors.muted));}
function roms(){return [1,2,3].map(n=>({id:s.system.id+'_rom_'+n,title:'Juego de ejemplo '+n,kind:'Juego'}))}
function systemView(){
 top();txt('Emuladores / '+s.system.title,16,76,14,colors.accent);
 txt(s.system.title,16,108,25,colors.text,'left',600);
 txt(roms()[s.rom].title,16,152,22,colors.text,'left',600);
 rr(528,128,96,32,16,colors.green);txt('▶ Jugar',576,144,15,'#102214','center',600);
 cards(roms(),systemMotion,true);
 txt('← → Navegar     A Jugar     B Volver',624,404,14,colors.muted,'right');bottom();
}
let bgId='',oldBg='',bgBlend=1;
function background(){let id=s.screen==='home'?selected()?.id:s.screen==='system'?s.system?.id:'';if(!assets[id+'bg'])id='';if(id!==bgId){oldBg=bgId;bgId=id;bgBlend=0;needsDraw=true}
 function layer(k,a){if(!k||a<=0)return;ctx.save();ctx.globalAlpha=a*.76;image(k+'bg',-24,0,688,480);ctx.restore()}
 layer(oldBg,1-bgBlend);layer(bgId,bgBlend);if(bgBlend>=1)oldBg='';if(bgId||oldBg){ctx.save();ctx.globalAlpha=.45;rr(0,0,640,480,0,colors.bg);ctx.restore()}}
function draw(){rr(0,0,640,480,0,colors.bg);background();if(s.screen==='home')home();else if(s.screen==='settings')settings();else if(s.screen==='lock')lock();else if(s.screen==='profile')profile();else if(s.screen==='oobe')oobe();else if(s.screen==='game')game();else if(s.screen==='system')systemView();else if(s.screen==='files')list('Archivos',['Biblioteca','Imágenes','Música','Vídeos','EASYROMS'],s.files);else if(s.screen==='media')list('Multimedia',['Música','Imágenes','Vídeos','Reproducir','Siguiente pista'],s.media);else if(s.screen==='drawer')list('Biblioteca',s.items.map(i=>i.title),s.idx);overlay();if(s.enabledFps){rr(568,450,68,24,12,colors.panel);txt(Math.round(s.fps||60)+' FPS',602,462,11,colors.muted,'center')}}
function move(d){let a=items();if(!a.length)return;s.idx=wrap(s.idx+d,a.length);homeMotion.target+=d;needsDraw=true}
function back(){if(s.modal){s.modal='';return}if(s.screen==='settings'&&s.pane){s.pane=false;return}if(s.screen==='oobe'&&s.oobe>0){s.oobe--;return}if(s.screen==='game'){s.suspended=s.game;s.screen='lock';return}s.screen='home';s.pane=false;}
function startGame(title){
 if(s.suspended&&s.suspended!==title){s.queuedGame=title;s.modal='Cerrar juego anterior';return}
 s.game=title;s.screen='game';s.suspended='';
}
function launch(){let it=selected();if(!it)return;if(it.id==='settings'){s.screen='settings';s.cat=0;s.pane=false}else if(it.id==='media'){s.screen='media';s.media=0}else if(it.id==='files'){s.screen='files';s.files=0}else if(it.kind==='Emulador'){s.system=it;s.screen='system';s.rom=0;resetMotion(systemMotion)}else startGame(it.title)}
const previousView=document.createElement('canvas');previousView.width=640;previousView.height=480;
const previousCtx=previousView.getContext('2d');
function press(k){
 const oldScreen=s.screen;
 previousCtx.drawImage(canvas,0,0);
 try{handlePress(k)}finally{
  if(oldScreen!==s.screen){viewFade=0;viewFrom=oldScreen}
  needsDraw=true;save()
 }
}
function handlePress(k){if(k==='FN'){s.fn=!s.fn;if(s.screen==='lock'){if(s.suspended){s.game=s.suspended;s.screen='game';s.fn=false}else if(++s.lockCount>=2){s.screen='home';s.lockCount=0;s.fn=false}}else if(s.screen==='game'){s.suspended=s.game;s.screen='lock';s.fn=false}return}
 if(k==='FNStart'||(k==='Start'&&s.fn)){if(s.screen==='game'||s.screen==='lock'){s.screen='home';s.suspended='';s.game=''}s.fn=false;return}
 if(k==='Power'){s.sleep=!s.sleep;if(s.sleep){s.screen='lock';s.lockCount=0}else{s.screen='lock'}return}
 if(k==='FNX'||(k==='X'&&s.fn)){s.fn=false;openEntry('Buscar',s.search);return}
 if(k==='FNR3'){s.fn=false;let a=document.createElement('a');a.download='madora-captura.png';a.href=canvas.toDataURL();a.click();return}
 if(k==='R2'){s.modal='Notificaciones';return}
 if(s.modal==='Cerrar juego'||s.modal==='Cerrar juego anterior'){
  if(k==='A'){const next=s.queuedGame;s.suspended='';s.game='';s.queuedGame='';s.modal='';if(next)startGame(next);else s.screen='home'}
  else if(k==='B'){s.queuedGame='';s.modal=''}return
 }
 if(s.modal){if(s.modal==='Emulador'&&(k==='Left'||k==='Right')){let cores=['Predeterminado','RetroArch','Alternativo'],id='core_'+s.editSystem,n=cores.indexOf(s.settings[id]);s.settings[id]=cores[(Math.max(0,n)+(k==='Right'?1:2))%3];return}
 if(k==='B'||k==='A'){if(s.modal==='Sesión suspendida'&&k==='A'){s.suspended=s.game;s.screen='home'}if(s.modal==='Restablecer interfaz'&&k==='A')reset();s.modal=''}else if(s.modal==='Buscar'&&k==='X'){let q=prompt('Buscar juego o app',s.search);if(q!==null){s.search=q;s.tab=0;let n=items().findIndex(i=>i.title.toLowerCase().includes(q.toLowerCase()));if(n>=0){s.idx=n;s.previous=n;s.progress=1;s.screen='home';s.modal=''}else s.notifications.unshift('No se encontraron resultados para '+q)}}return}
 if(s.screen==='lock'){if(s.suspended&&k==='X')s.modal='Cerrar juego';else if(s.suspended&&k==='B')s.screen='home';else if(s.suspended&&k==='A'){s.game=s.suspended;s.screen='game'}return}
 if(k==='B'){back();return}
 if(s.screen==='lock'){if(k==='A'||k==='Start'){s.screen='home'}return}
 if(s.screen==='oobe'){if(k==='Left'||k==='Right')s.avatar=(s.avatar+(k==='Right'?1:5))%6;else if(k==='A'||k==='Start'){if(s.oobe===12)s.screen='home';else s.oobe++}return}
 if(s.screen==='game'){if(k==='Start'&&s.fn){s.screen='home';s.suspended='';s.fn=false}return}
 if(s.screen==='profile'){if(k==='Left'||k==='Right')s.avatar=(s.avatar+(k==='Right'?1:5))%6;else if(k==='A')s.screen='home';return}
 if(s.screen==='system'){if(k==='Left'||k==='Right'){let d=k==='Right'?1:-1;s.rom=wrap(s.rom+d,3);systemMotion.target+=d}else if(k==='A')startGame(s.system.title+' · '+roms()[s.rom].title);return}
 if(s.screen==='settings'){if(k==='Up'||k==='Down'){let d=k==='Down'?1:-1;if(s.pane)s.opt=Math.max(0,Math.min((s.cat===5?emus.length:categories[s.cat][1].length)-1,s.opt+d));else s.cat=(s.cat+d+categories.length)%categories.length;return}
 if(s.pane&&(k==='Left'||k==='Right')){let v=(s.cat===5?emus.map(e=>e[1]):categories[s.cat][1])[s.opt];if(adjust(v,k==='Right'?1:-1))return;if(k==='Right')return;s.pane=false;return}
 if(k==='Left'&&s.pane){s.pane=false;return}if(k==='Right'||k==='A'){if(!s.pane){s.pane=true;s.opt=0;return}let v=(s.cat===5?emus.map(e=>e[1]):categories[s.cat][1])[s.opt];settingAction(v);return}}
 if(s.screen==='files'||s.screen==='media'){let key=s.screen==='files'?'files':'media',n=5;if(k==='Up'||k==='Down')s[key]=(s[key]+(k==='Down'?1:n-1))%n;else if(k==='A')s.modal='Vista previa';return}
 if(s.screen==='drawer'){if(k==='Up'||k==='Down'){s.idx=(s.idx+(k==='Down'?1:s.items.length-1))%s.items.length}if(k==='A'){s.tab=0;s.screen='home';launch()}return}
 if(s.dock!==undefined&&s.dock!==null){
  if(k==='Up'){s.dock=null;return}
  if(k==='Left'||k==='Right'){s.dock=(s.dock+(k==='Right'?1:4))%5;return}
  if(k==='A'){let d=s.dock;s.dock=null;if(d===0)s.screen='profile';else if(d===1)openEntry('Buscar',s.search);else if(d===2)s.screen='media';else if(d===3){s.screen='settings';s.cat=2;s.pane=false}else{s.screen='settings';s.cat=0;s.pane=false}return}
 }
 if(k==='Left'||k==='Right'){move(k==='Right'?1:-1);return}
 if(k==='L1'||k==='R1'){s.tab=(s.tab+(k==='R1'?1:2))%3;s.idx=0;resetMotion(homeMotion);return}
 if(k==='Select'){s.screen='settings';s.cat=0;s.pane=false;return}
 if(k==='Start'){s.screen='drawer';s.idx=0;return}
 if(k==='Y'){let it=selected();if(it)s.settings['fav_'+it.id]=!s.settings['fav_'+it.id];return}
 if(k==='A'){launch();return}
 if(k==='Down'){s.dock=0;return}
}
let last=performance.now(),avg=16.67,lastStatus=0;
function frame(now){
 pollPads(now);const raw=Math.max(0,now-last);last=now;
 if(raw>0&&raw<250)avg=avg*.94+raw*.06;
 s.fps=1000/avg;
 const dt=Math.min(.05,raw/1000);
 const moving=advanceMotion(homeMotion,dt)|advanceMotion(systemMotion,dt);
 if(bgBlend<1){bgBlend=Math.min(1,bgBlend+dt*12);needsDraw=true}
 if(lastCategory!==s.cat){lastCategory=s.cat;optionScroll=0}
 const k=1-Math.exp(-24*dt),catGoal=Math.max(0,s.cat-6),optGoal=Math.max(0,s.opt-5);
 if(s.screen==='settings'){
  if(Math.abs(categoryScroll-catGoal)>.001||Math.abs(optionScroll-optGoal)>.001){
   categoryScroll+=(catGoal-categoryScroll)*k;optionScroll+=(optGoal-optionScroll)*k;needsDraw=true;
  }
 }
 if(viewFade<1){viewFade=Math.min(1,viewFade+dt*6.25);needsDraw=true}
 if(moving||needsDraw){
  needsDraw=false;draw();
  if(viewFade<1){ctx.save();ctx.globalAlpha=1-(1-Math.pow(1-viewFade,3));ctx.drawImage(previousView,0,0);ctx.restore()}
 }
 if(now-lastStatus>500){const label='Vista virtual · '+Math.round(s.fps)+' FPS';if(status.textContent!==label){status.textContent=label;if(s.enabledFps)needsDraw=true}lastStatus=now}
 requestAnimationFrame(frame);
}
document.addEventListener('visibilitychange',()=>{last=performance.now();needsDraw=true});
const mapping={ArrowUp:'Up',ArrowDown:'Down',ArrowLeft:'Left',ArrowRight:'Right',Enter:'A',Escape:'B',Backspace:'B',a:'A',b:'B',x:'X',y:'Y',f:'FN',p:'Power',q:'L1',e:'R1',Tab:'Select',r:'R2',F12:'FNR3'};
document.addEventListener('keydown',e=>{if(e.target instanceof HTMLInputElement)return;let k=mapping[e.key]||mapping[e.key.toLowerCase()];if(k){e.preventDefault();if(e.repeat&&['FN','Power','A','B'].includes(k))return;if(k==='X'&&s.fn)press('FNX');else press(k)}});
document.querySelectorAll('[data-key]').forEach(b=>b.addEventListener('click',()=>press(b.dataset.key)));
document.querySelector('#reset').onclick=()=>{reset();resetMotion(homeMotion);resetMotion(systemMotion)};document.querySelector('#fps').onchange=e=>{s.enabledFps=e.target.checked;needsDraw=true};
document.querySelector('#setup').onclick=()=>{s.screen='oobe';s.oobe=0;s.modal='';needsDraw=true};
// Standard browser gamepad mapping. Repeat directional input while held.
const padMap={0:'A',1:'B',2:'X',3:'Y',4:'L1',5:'R1',7:'R2',8:'Select',9:'Start',11:'FNR3',12:'Up',13:'Down',14:'Left',15:'Right'};
const padHeld=new Map();
function pollPads(now){for(const pad of (navigator.getGamepads?.()||[])){if(!pad)continue;for(const [i,key] of Object.entries(padMap)){const down=pad.buttons[i]?.pressed, id=pad.index+':'+i, next=padHeld.get(id);if(down&&next===undefined){press(key);padHeld.set(id,now+350)}else if(down&&now>=next&&['Up','Down','Left','Right'].includes(key)){press(key);padHeld.set(id,now+100)}else if(!down)padHeld.delete(id)}}}
requestAnimationFrame(frame);

