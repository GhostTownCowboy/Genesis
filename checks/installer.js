// Run the installer with a simulated USB component and fixture release.
const assert=require('node:assert/strict'),fs=require('node:fs'),crypto=require('node:crypto')
const script=fs.readFileSync('docs/install.html','utf8').split('<script type="module">')[1].split('</script>')[0]
const run=new Function('document','location','navigator','isSecureContext','fetch','crypto','load',script.replace("await import(","await load(").replace('\nprepare()','\nreturn prepare()'))
async function test(valid,supported,universal=true){
 const ids={},el=()=>({hidden:true,setAttribute(k,v){this[k]=v},append(child){this.child=child}})
 const document={getElementById:id=>ids[id]??=el(),createElement:el}
 const bytes=Buffer.from('test factory')
 const sha256=crypto.createHash('sha256').update(bytes).digest('hex')
 const fetch=async path=>path==='/factory.json'?{ok:true,json:async()=>({version:universal?'0.8.1':'0.8.0',universal,sha256})}:{ok:path==='/factory/'+sha256+'.bin',arrayBuffer:async()=>valid?bytes:Buffer.from('bad')}
 await run(document,{hostname:'localhost'},{serial:supported},true,fetch,crypto.webcrypto,async()=>{})
 if(!valid||!supported){assert(!ids.mount);return}
 assert.equal(ids.confirm.hidden,true)
 ids.board.value='micro';ids.board.onchange()
 assert.equal(ids.confirm.hidden,!universal)
 assert.equal(ids.preview.hidden,!universal)
 if(universal){
  assert.match(ids.tips.textContent,/ILI9341 inverted/)
  ids.agree.checked=true;ids.agree.onchange()
  assert.equal(ids.mount.hidden,false)
 }
 ids.board.value='dual';ids.board.onchange()
 assert.equal(ids.agree.checked,false)
 assert.equal(ids.confirm.hidden,false)
 assert.equal(ids.mount.hidden,true)
 ids.agree.checked=true;ids.agree.onchange()
 assert.equal(ids.mount.hidden,false)
 const manifest=await (await global.fetch(ids.mount.child.manifest)).json()
 assert.equal(manifest.builds[0].chipFamily,'ESP32')
 const part=manifest.builds[0].parts[0]
 assert.equal(part.offset,0)
 assert.equal(await (await global.fetch(part.path)).text(),'test factory')
}
Promise.all([test(true,true),test(false,true),test(true,false),test(true,true,false)]).then(()=>console.log('Installer checks passed'))
