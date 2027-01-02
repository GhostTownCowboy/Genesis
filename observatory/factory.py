"""Serve one bounded, checksum-matched factory release from the configured repo."""
import hashlib,json,os,re,threading,time,urllib.request
from urllib.parse import urlsplit

def download(url,limit):
    request=urllib.request.Request(url,headers={'User-Agent':'Genesis-Observatory/0.3'})
    with urllib.request.urlopen(request,timeout=12) as response:
        if urlsplit(response.url).scheme!='https':raise ValueError('HTTPS required')
        body=response.read(limit+1)
        if len(body)>limit:raise ValueError('oversize')
        return body

def universal(version):
    return tuple(map(int,version.split('.'))) >= (0,8,1)

def fetch():
    repo=os.getenv('GENESIS_REPO','GhostTownCowboy/Genesis').strip()
    if not re.fullmatch(r'[A-Za-z0-9-]+/[A-Za-z0-9_.-]+',repo) or repo.split('/')[-1] in ('.','..'):
        raise ValueError('repository')
    base='https://github.com/'+repo+'/releases/latest/download/'
    rows=json.loads(download(base+'catalog.json',8192))
    if not isinstance(rows,list) or len(rows)!=1 or not isinstance(rows[0],dict):raise ValueError('catalog')
    entry=rows[0]
    v=entry.get('version')
    if not isinstance(v,str) or not re.fullmatch(r'[0-9]{1,5}\.[0-9]{1,5}\.[0-9]{1,5}',v):raise ValueError('version')
    name='Genesis-v'+v+'-factory.bin'
    board='ESP32-2432S028 universal' if universal(v) else 'ESP32-2432S028 dual USB'
    if (entry.get('file'),entry.get('name'),entry.get('chip'),entry.get('board'))!=(name,'Genesis','ESP32',board):
        raise ValueError('board')
    image=download(base+name,0x200000)
    digest=hashlib.sha256(image).hexdigest()
    if (digest!=entry.get('sha256') or len(image)<0x10100 or image[4096]!=233 or
        image[65536]!=233 or image[32768:32770]!=b'\xaaP'):raise ValueError('factory mismatch')
    return v,digest,image

_lock=threading.Lock()
_current=None
_until=0
def current():
    global _current,_until
    if time.monotonic()<_until:return _current
    if not _lock.acquire(False):return None
    try:
        if time.monotonic()>=_until:
            try:_current=fetch()
            except Exception as e:
                print('Factory unavailable',type(e).__name__)
                _current=None
            _until=time.monotonic()+(300 if _current else 30)
        return _current
    finally:_lock.release()

# Pin this channel independently of GitHub's latest stable release.
WIDE='0.11.3-wide.1'
def fetch_wide():
    repo=os.getenv('GENESIS_REPO','GhostTownCowboy/Genesis').strip()
    if not re.fullmatch(r'[A-Za-z0-9-]+/[A-Za-z0-9_.-]+',repo) or repo.split('/')[-1] in ('.','..'):
        raise ValueError('repository')
    import urllib.error
    version=WIDE
    base='https://github.com/'+repo+'/releases/download/v'+version+'/'
    try:entry=json.loads(download(base+'wide.json',8192))
    except urllib.error.HTTPError as exc:
        if exc.code!=404:raise
        version='0.11.2-wide.1'
        base='https://github.com/'+repo+'/releases/download/v'+version+'/'
        entry=json.loads(download(base+'wide.json',8192))
    if (entry.get('version'),entry.get('chip'),entry.get('board'),entry.get('file'))!=(
            version,'ESP32-S3','waveshare-800x480-touch','Genesis-wide.bin'):
        raise ValueError('beta catalog')
    image=download(base+'Genesis-wide.bin',0x200000)
    digest=hashlib.sha256(image).hexdigest()
    if (digest!=entry.get('sha256') or len(image)<0x10100 or image[32768:32770]!=b'\xaaP'
        or any(image[i]!=233 or image[i+12:i+14]!=b'\x09\0' for i in (0,65536))):
        raise ValueError('S3 image mismatch')
    return version,digest,image

_wide_lock=threading.Lock()
_wide=None
_wide_until=0
def current_wide():
    global _wide,_wide_until
    if time.monotonic()<_wide_until:return _wide
    if not _wide_lock.acquire(False):return None
    try:
        if time.monotonic()>=_wide_until:
            try:_wide=fetch_wide()
            except Exception as exc:
                print('Wide beta unavailable',type(exc).__name__)
                _wide=None
            _wide_until=time.monotonic()+(300 if _wide else 30)
        return _wide
    finally:_wide_lock.release()
