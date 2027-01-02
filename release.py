"""Generate build constants and sign the OTA metadata using OpenSSL."""
import os,re,subprocess,struct,hashlib,sys
from pathlib import Path
VERSION='0.11.3'
BUILD=1103
def openssl(args,data):
    return subprocess.check_output(['openssl']+args,input=data)
def prepare(key):
    repo=os.environ.get('GITHUB_REPOSITORY','GhostTownCowboy/Genesis')
    if not re.fullmatch(r'[A-Za-z0-9_.-]+/[A-Za-z0-9_.-]+',repo):raise ValueError('repository')
    pub=openssl(['pkey','-pubout'],key).decode() if key else ''
    if not pub: print('::warning::No GENESIS_SIGNING_KEY configured. USB test build only. OTA disabled.')
    Path('src/release.h').write_text(f'''#pragma once
#define GEN_VERSION "{VERSION}"
#define GEN_BUILD {BUILD}u
#define GEN_FEED "https://github.com/{repo}/releases/latest/download/"
static const char updateKey[]=R"KEY({pub})KEY";
''')
def sign(key,app):
    if not 0<len(app)<=0x1f0000 or app[0]!=0xe9:raise ValueError('invalid application')
    meta=struct.pack('<8sII16s32s',b'GEN3CYD1',BUILD,len(app),VERSION.encode(),hashlib.sha256(app).digest())
    # Use an ephemeral, private directory outside the checkout.
    import tempfile
    with tempfile.TemporaryDirectory() as tmp:
        p=Path(tmp)/'sign.pem'
        p.write_bytes(key)
        sig=openssl(['dgst','-sha256','-sign',str(p)],meta)
        if len(sig)!=256:raise ValueError('Use RSA 2048')
        pub=Path(tmp)/'verify.pem'
        pub.write_bytes(openssl(['pkey','-pubout'],key))
        s=Path(tmp)/'signature'
        s.write_bytes(sig)
        openssl(['dgst','-sha256','-verify',str(pub),'-signature',str(s)],meta)
    return meta+sig
if __name__=='__main__':
    key=os.getenv('GENESIS_SIGNING_KEY','').strip().encode()
    if sys.argv[1]=='prepare':prepare(key)
    elif key:
        app=Path('.pio/build/dual/firmware.bin').read_bytes()
        meta=sign(key,app)
        Path('ota').mkdir(exist_ok=True)
        Path('ota/genesis.meta').write_bytes(meta)
        Path('ota/genesis-ota.bin').write_bytes(app)
