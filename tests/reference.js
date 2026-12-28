// Plays scripted games with the browser prototype and prints the state every week.
// The C++ port must print exactly the same (tests/parity.cpp).
const fs=require('fs'),dir=process.argv[2];global.MAPA=JSON.parse(fs.readFileSync(dir+'/mapa.json'));const L=require(dir+'/logica.js');
const KZ=Object.keys(MAPA.z),f=x=>(Math.round(x*1e4)/1e4).toFixed(4),GO=['hie','qui','gra','ace','mun','viv','rec','fus','ame','can','car'];
function jugar(){const G=L.G,l=G.l,s=G.s[G.b];const P=L.prevision(),B=L.balance(P);
 const Z=KZ.filter(z=>L.prop(z,G.b)&&!L.frente(z));
 while(s.inv.length<1+G.sem%2){const t=Object.keys(L.TEC).find(t=>L.abierta(G.b,t)&&!s.inv.includes(t));if(!t)break;s.inv.push(t)}
 for(const e of l.ed.filter(e=>e.rota&&L.prop(e.z,G.b)))L.reparar(e);
 const a=Object.entries(P.ata).sort((x,y)=>y[1]-x[1]||(x[0]<y[0]?-1:1))[0];if(a&&a[1]>4&&l.ob.length<5)L.tender(...a[0].split('|'));
 const o=['pana','gran','muni','fund','mina','quim','depo','arma','cuar'],k=o[(G.sem*3+l.ob.length)%o.length],c=Z.filter(z=>L.puede(k,z)===true);if(c.length&&l.ob.length<4)L.construir(k,c[G.sem%c.length]);
 const me=l.ed.filter(e=>e.n<3&&L.vivo(e)&&e.k!=='lleg');if(me.length&&l.ob.length<6)L.mejorar(me[G.sem%me.length]);
 const ar=l.ed.find(e=>e.k==='arma'&&L.vivo(e));if(ar)ar.r=['fus','ame','fus','can'][G.sem%4];
 if(G.sem===5)l.pri=['div','frente','ind'];if(G.sem===12)l.pri=['ind','frente','div'];
 const i=l.ed.find(e=>e.k==='inst'&&L.vivo(e));if(i&&l.ped.length<2)L.pedir(s.pl[G.sem%3],i.z);
 if(G.sem%2)L.iaMil(G.b);else{const M=()=>G.u.filter(u=>u.b===G.b);
 for(const u of M().filter(u=>u.act&&!L.frente(u.z)&&u.mor>50)){const z=Object.keys(L.alcance(u)).filter(z=>L.frente(z)).sort((a,b)=>L.en(a).length-L.en(b).length)[0];if(z)L.mover(u,z)}
 for(const z of KZ){if(G.fin)break;if(L.prop(z,G.b))continue;const C=M().filter(u=>u.act&&z in L.VEC[u.z]&&u.mun>40&&u.mor>50).slice(0,5);if(C.length&&L.prever(C,z).p>.75)L.ataco(C,z,true)}}
 return GO.map(g=>f(B[g].hay)+'/'+f(B[g].mas)+'/'+f(B[g].men)).join(' ')}
for(const b of'RN')for(const d of[0,1,2])for(let i=0;i<+process.argv[3];i++){L.crear(b,d,i*811+3);let n=0;while(!L.G.fin){const x=jugar();if(!L.G.fin)L.semana();const G=L.G,l=G.l;
 console.log(`${b}${d}${i} w${G.sem} rng${G.rng>>>0} ${KZ.map(z=>G.z[z].o+G.z[z].t).join('')} L${G.z.mad.l}`);
 console.log(G.u.map(u=>[u.id,KZ.indexOf(u.z),f(u.f),f(u.mun),f(u.viv),f(u.mor),f(u.xp)].join(',')).join(' '));
 console.log(KZ.map((z,j)=>GO.map(g=>f(L.hay(z,g))).join(',')).join(' '));console.log(l.ed.map(e=>KZ.indexOf(e.z)+e.k+e.n+(e.rota?'x':'')).join(' ')+' | '+l.ob.map(o=>o.n+o.q).join(' ')+' | '+l.ped.map(p=>p.n+(p.q===null?p.q:Math.max(0,p.q))).join(' '));console.log(x)}
 console.log('END',L.G.fin.g,L.puntos('R'),L.puntos('N'))}
