// Run the installer with a simulated USB component and fixture release.
const assert=require('node:assert/strict'),fs=require('node:fs'),crypto=require('node:crypto')
const script=fs.readFileSync('docs/install.html','utf8').split('<script type="module">')[1].split('</script>')[0]
const run=new Function('document','location','navigator','isSecureContext','fetch','crypto','load',script.replace("await import(","await load(").replace('\nprepare()','\nreturn prepare()'))
async function test(valid,supported){
 const ids={},el=()=>({hidden:true,setAttribute(k,v){this[k]=v},append(child){this.child=child}})
 const document={getElementById:id=>ids[id]??=el(),createElement:el}
 const bytes=Buffer.from('test factory')
 const sha256=crypto.createHash('sha256').update(bytes).digest('hex')
 const fetch=async path=>path==='/factory.json'?{ok:true,json:async()=>({version:'0.5.0',sha256})}:{ok:path==='/factory/'+sha256+'.bin',arrayBuffer:async()=>valid?bytes:Buffer.from('bad')}
 await run(document,{hostname:'localhost'},{serial:supported},true,fetch,crypto.webcrypto,async()=>{})
 if(!valid||!supported){assert(!ids.mount);return}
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
Promise.all([test(true,true),test(false,true),test(true,false)]).then(()=>console.log('Installer checks passed'))
