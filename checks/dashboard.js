// Exercise the actual in-page code against a small DOM test double.
const fs=require('fs'),vm=require('vm'),assert=require('assert');
const ctx=new Proxy({},{get:()=>()=>{}})
function element(){return {value:'',children:[],getContext:()=>ctx,append(x){this.children.push(x)},replaceChildren(){this.children=[]},showModal(){this.open=true}}}
const ids={},document={getElementById:id=>ids[id]??=element(),createElement:element}
document.getElementById('filter').value='All worlds'
document.getElementById('sort').value='population'
const w={id:'509EE113',age:[3,2,4,3,2,3,25,2,360],name:'Oakhollow',keeper:'GhostTownCowboy',population:31,peak:31,births:19,tick:38130,seen:3400,met:0,huts:8,food:315,wood:4363,ideas:3}
const sample={exported:3500,worlds:[w,{...w,id:'00000004',name:'Foxreach',keeper:'Else',population:0}]}
const fetch=async path=>({ok:true,json:async()=>path=='stats.json'?sample:[[10,12],[38130,31]]})
vm.runInNewContext(fs.readFileSync('docs/index.html','utf8').split('<script>')[1].split('</script>')[0],{document,fetch,setInterval(){}})
setImmediate(async()=>{
 assert.equal(ids.rows.children.length,2)
 ids.query.value='ghost';ids.query.oninput();assert.equal(ids.rows.children.length,1)
 await ids.rows.children[0].children[1].children[0].onclick()
 assert.equal(ids.name.textContent,'Oakhollow')
 assert(ids.by.textContent.includes('Firmware unreported'))
 w.firmware='0.10.1'
 await ids.rows.children[0].children[1].children[0].onclick()
 assert(ids.by.textContent.includes('Firmware v0.10.1'))
 assert(ids.culture.children[0].textContent.includes('The Industrious'))
 assert(ids.culture.children[0].textContent.includes('Founding Civilization'))
 assert(ids.culture.children.at(-1).textContent.includes('legends'))
 assert(ids.range.textContent.includes('Y11 D214'))
 assert.equal(ids.stats.children[2].children[0].textContent,0)
 w.age=[8191,2,4,3,2,3,39,0,360];w.peers=["00000004"];w.met=1;w.lore=[125];w.voyages=3;
 await ids.rows.children[0].children[1].children[0].onclick()
 assert(ids.culture.children.at(-1).textContent.includes("boot"))
 assert(ids.contacts.children.at(-1).children.at(-1).children.at(-1).textContent.includes("Sailing"))
 w.kin=[3,1,4,1,3,4,75,71,3,78,3,10,63,1];w.age[6]=40;w.age[7]=1;
 await ids.rows.children[0].children[1].children[0].onclick()
 assert(ids.culture.children.some(e=>e.textContent.includes('Oakhand')))
 assert(ids.culture.children.some(e=>e.textContent.includes('In memory of')))
 assert(ids.culture.children.at(-1).textContent.includes('Retirement'))
 ids.query.value='';ids.filter.value='Extinct';ids.filter.oninput()
 assert.equal(ids.rows.children.length,1)
 assert.equal(ids.rows.children[0].children[1].children[0].textContent,'Foxreach')
 console.log('Dashboard checks passed')
})
setImmediate(async()=>{
 w.progress=[4,200,2047,4294967295,4294967295,8388607,30,60,90,120,47,31,...Array(13).fill(0)];
 w.firsts=[0,99];w.gifts=[100];w.age[6]=46;w.age[7]=8;
 ids.filter.value='All worlds';ids.sort.value='research';ids.sort.oninput();
 await ids.rows.children[0].children[1].children[0].onclick()
 assert(ids.culture.children.some(e=>e.textContent.includes('100 of 100')))
 assert(ids.culture.children.some(e=>e.textContent.includes('Kingdom')))
 assert(ids.culture.children.at(-1).textContent.includes('Castle'))
 assert(ids.contacts.children.at(-1).children.at(-1).children.at(-1).textContent.includes('AI lawyers'))
 console.log('Progress dashboard passed')
})
setImmediate(async()=>{
 w.society=[3,1,30,2,70,80,0,5,9,1,0,0,0,0,3,1,30];
 await ids.rows.children[0].children[1].children[0].onclick()
 assert(ids.culture.children.some(e=>e.textContent.includes('Republic')))
 assert(ids.culture.children.some(e=>e.textContent.includes('Elected')))
 console.log('Society profile passed')
})
setImmediate(async()=>{
 w.archived=3600;w.beyond=[1,0,20,1,3,1,4,13,28];
 ids.filter.value='Archived';ids.filter.oninput()
 assert.equal(ids.rows.children.length,1)
 await ids.rows.children[0].children[1].children[0].onclick()
 const trail=ids.culture.children.find(e=>e.className==='trail')
 assert(trail.children[0].textContent.includes('Orchard cove'))
 assert(trail.children[1].textContent.includes('3 sightings'))
 assert(trail.children[2].textContent.includes('bear'))
 console.log('Archived world and Keeper profile passed')
})
