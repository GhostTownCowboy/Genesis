const assert=require('node:assert/strict'),fs=require('node:fs'),crypto=require('node:crypto')
const src=fs.readFileSync('docs/install.html','utf8').split('<script type="module">')[2].split('</script>')[0]
const run=new Function('document','navigator','isSecureContext','fetch','crypto','load',src.replace('await import(','await load('))
async function test(){
 const ids={},el=()=>({hidden:true,setAttribute(k,v){this[k]=v},append(c){this.child=c},replaceChildren(){delete this.child}})
 const doc={getElementById:id=>ids[id]??=el(),createElement:el}
 const bytes=Buffer.alloc(70000)
 for(const i of [0,65536]){bytes[i]=233;bytes[i+12]=9}
 let corrupt=false,hold=null
 const fetch=async path=>{
  const sha256=corrupt?'0'.repeat(64):crypto.createHash('sha256').update(bytes).digest('hex')
  if(path==='/wide.json')return {ok:true,json:async()=>({chip:'ESP32-S3',version:'0.11.2-wide.1',sha256})}
  assert.equal(path,'/wide/'+sha256+'.bin')
  if(hold)await hold
  return {ok:true,arrayBuffer:async()=>bytes}
 }
 run(doc,{serial:true},true,fetch,crypto.webcrypto,async()=>{})
 for(const value of ['43','5','7']){
  ids.model.value=value;await ids.model.onchange()
  assert.equal(ids.wideConsent.hidden,false)
  assert.equal(ids.wideMount.hidden,true)
  ids.wideAgree.checked=true;ids.wideAgree.onchange()
  assert.equal(ids.wideMount.hidden,false)
  const m=await (await global.fetch(ids.wideMount.child.manifest)).json()
  assert.equal(m.builds.length,1);assert.equal(m.builds[0].chipFamily,'ESP32-S3')
  assert.equal(m.builds[0].parts[0].offset,0)
 }
 bytes[12]=0;await ids.model.onchange();assert(ids.wideConsent.hidden)
 bytes[12]=9;corrupt=true;await ids.model.onchange();assert(ids.wideConsent.hidden)
 corrupt=false;let release;hold=new Promise(r=>release=r)
 const old=ids.model.onchange()
 ids.model.value='';await ids.model.onchange();release();await old
 assert(ids.wideConsent.hidden&&!ids.wideMount.child)
 console.log('Wide installer checks passed')
}
test().catch(e=>{console.error(e);process.exitCode=1})
