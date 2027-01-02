import secrets
import os,sqlite3,re,json,time,hmac,hashlib
from http.server import BaseHTTPRequestHandler,ThreadingHTTPServer
from pathlib import Path
from urllib.parse import urlsplit
from html import escape
if __package__:from . import factory,awards
else:import factory,awards
keys=list(filter(None,os.getenv('GENESIS_KEYS','').split(',')))
maximum=int(os.getenv('WORLD_LIMIT','500'))
def accepting():
    return os.getenv('OPEN_REGISTRATION','false').lower()=='true'
assert all(re.fullmatch('[a-f0-9]{64}',k) for k in keys)
db=os.getenv('GENESIS_DB','/data/worlds.sqlite')
names='Alderbay Rillhaven Westmere Oakhollow Foxreach Greywater Highfern Dawnmarsh'.split()
# Keep in sync with src/places.h. Order is part of world identity.
roots="Amber Apple Ash Aspen Aster Autumn Badger Barley Bay Bear Beech Bell Birch Black Blue Briar Bright Brook Buck Cedar Cherry Chestnut Cloud Clover Copper Crow Crystal Dapple Deep Deer Drift Eagle East Elder Elm Ember Falcon Fallow Far Fern Finch Fir Flint Fox Frost Gale Glen Gold Granite Green Grey Gull Hazel Hearth Heather Heron High Holly Honey Iron Ivy Jade Juniper Kestrel King Lake Lark Laurel Leaf Light Linden Little Long Maple Meadow Mist Moon Moss North Oak Olive Otter Owl Pearl Pine Plum Pond Quartz Rain Raven Red Reed Ridge River Rose Rowan Ruby Rush Rust Sage Salt Sand Sea Silver Snow South Sparrow Spring Star Steel Stone Storm Summer Sun Swan Swift Thorn Tide Timber Vale Violet West Wheat White Wild Willow Winter Wolf".split()
endings="bay beck borough bourne bridge brook burgh burn bury castle cliff coast corner cove crest crossing dale deep dell den downs fall field ford forest gate glade glen grove hall harbor haven heath hill hold hollow keep landing light marsh meadow mere mill moor pass peak point port reach ridge rock run shore springs stead stone vale view wall watch water well wick wood".split()
def place(seed):
    h=((seed^(seed>>16))*0x7feb352d)&0xffffffff
    h=((h^(h>>15))*0x846ca68b)&0xffffffff
    h^=h>>16
    a,b=roots[h%128],endings[(h>>7)%64]
    word=a+('holt' if a.lower()==b else b)
    return a+'hurst' if word in names else word

def distinguish(data):
    # Decorate only the exported copies. Keep IDs and persisted records intact.
    groups={}
    for row in data:groups.setdefault(row['name'],[]).append(row)
    for group in groups.values():
        if len(group)<2:continue
        for row in group:
            if row['id']=='509EE113':continue
            region=place(int(row['id'],16)^0xb5297a4d)
            row['name']+=' · '+region
    from collections import Counter
    counts=Counter(row['name'] for row in data)
    for row in data:
        if counts[row['name']]>1:row['name']+=' · '+row['id']

limits=dict(tick=4294967295,population=200,wood=65535,food=65535,huts=50,births=4294967295,met=24,peak=200,ideas=3)
with sqlite3.connect(db) as conn:
    conn.execute('CREATE TABLE IF NOT EXISTS worlds(id TEXT PRIMARY KEY,owner TEXT,tick INTEGER,body TEXT)')
    conn.execute("CREATE TABLE IF NOT EXISTS trend(id TEXT,bucket INTEGER,pop INTEGER,tick INTEGER,PRIMARY KEY(id,bucket))")
    conn.execute("CREATE TABLE IF NOT EXISTS vital(id TEXT,bucket INTEGER,births INTEGER,deaths INTEGER,PRIMARY KEY(id,bucket))")
    conn.execute("CREATE TABLE IF NOT EXISTS pioneers(idea INTEGER PRIMARY KEY,id TEXT,seen INTEGER)")
    # Only the earliest retained report can be credited on an older installation.
    for uid,body in conn.execute("SELECT id,body FROM worlds ORDER BY json_extract(body,'$.seen'),id"):
        past=json.loads(body)
        mask=past.get('age',[0])[0]
        for k in range(13):
            if mask>>k&1:conn.execute("INSERT OR IGNORE INTO pioneers VALUES(?,?,?)",(k,uid,past['seen']))
    conn.execute("CREATE TABLE IF NOT EXISTS retired(id TEXT PRIMARY KEY, seen INTEGER)")
    awards.initialize(conn)

def archive(key,data):
    if not isinstance(data,dict) or set(data)!={'id'} or not isinstance(data['id'],str) or not re.fullmatch('[A-F0-9]{8}',data['id']):return 400
    uid=data['id']
    with sqlite3.connect(db) as con:
        con.execute("BEGIN IMMEDIATE")
        row=con.execute("SELECT owner FROM worlds WHERE id=?",(uid,)).fetchone()
        if not row or not hmac.compare_digest(row[0],hashlib.sha256(key.encode()).hexdigest()):return 403
        con.execute("INSERT OR IGNORE INTO retired VALUES(?,?)",(uid,int(time.time())))
    return 200

def store(key,data):
    if not isinstance(data,dict):return 400
    if "firmware" in data and (not isinstance(data["firmware"],str) or
            not re.fullmatch(r"[0-9]{1,3}(?:\.[0-9]{1,3}){2}",data["firmware"])):return 400
    firmware=data.pop("firmware",None)
    edition=data.pop('naming',0)
    if type(edition)!=int or edition not in (0,1):return 400
    museum=data.pop("museum",None)
    beyond=data.pop("beyond",None)
    society=data.pop("society",None)
    lifespan=data.pop("lifespan",None)
    progress=data.pop("progress",None)
    gifts=data.pop("gifts",None)
    age=data.pop("age",None)
    if age is not None:
        if not isinstance(age,list) or len(age)!=9:return 400
        if any(type(v)!=int or v<0 or v>4294967295 for v in age):return 400
        found,storms,trips,wins,hero,deeds,kind,subject,day=age
        if found>8191 or wins>trips or deeds>wins or kind not in (0,*range(6,55)):return 400
        if kind==8 and subject>(99 if progress is not None else 12):return 400
        if (kind==45 and not 1<=subject<=4) or (kind==46 and subject>10):return 400
    lore=data.pop("lore",None)
    voyages=data.pop("voyages",None)
    if voyages is not None and (type(voyages)!=int or not 0<=voyages<=4294967295):return 400
    kin=data.pop("kin",None)
    keeper=data.pop('keeper','')
    peers=data.pop('peers',None)
    if not isinstance(keeper,str) or not re.fullmatch('[A-Za-z0-9_ ]{0,24}',keeper):return 400
    if peers is not None:
        if not isinstance(peers,list) or len(peers)!=data.get('met') or len(peers)>24:return 400
        if any(not isinstance(i,str) or not re.fullmatch('[A-F0-9]{8}',i) for i in peers):return 400
        if len(set(peers))!=len(peers) or data.get('id') in peers:return 400
    if not isinstance(data,dict) or set(data)!=set(limits)|{'id'}:return 400
    uid=data['id']
    if not isinstance(uid,str) or not re.fullmatch('[A-F0-9]{8}',uid):return 400
    for k,m in limits.items():
        if type(data[k])!=int or not 0<=data[k]<=m:return 400
    if data['population']>min(data['peak'],12+data['births']):return 400
    public=dict(data,name=place(int(uid,16)) if edition else names[int(uid,16)%8],seen=int(time.time()))
    if firmware:public["firmware"]=firmware
    if age is not None:
        if day>data['tick']//10 or hero>12+data['births']:return 400
        public['age']=age
    if kin is not None:
        maximum_id=data['births']+12
        losses=maximum_id-data['population']
        caps=(65535,12,200,12,65535,maximum_id,182,182,maximum_id,182,maximum_id,data['tick']//3600,63,losses)
        if not isinstance(kin,list) or len(kin)!=len(caps) or age is None:return 400
        if any(type(v)!=int or not 0<=v<=cap for v,cap in zip(kin,caps)):return 400
        if kin[2]>data['population'] or kin[4]>kin[0] or bool(kin[5])!=bool(data['population']):return 400
        if bool(kin[8])!=bool(kin[13]) or (kind==40 and subject>5):return 400
        public['kin']=kin
    if lore is not None:
        if age is None or peers is None or not isinstance(lore,list) or len(lore)!=len(peers):return 400
        for item in lore:
            if type(item)!=int or not 0<=item<=125 or item%16>13:return 400
            if item%16 and (item<16 or not found&(1<<((item%16)-1))):return 400
        public['lore']=lore
    mask=found if age is not None else 0
    if progress is not None:
        if age is None or not isinstance(progress,list) or len(progress)!=25:return 400
        caps=[4,200,2047,0xffffffff,0xffffffff,0x7fffff]+[data['tick']//10]*4+[100]+[200]*14
        if any(type(x)!=int or not 0<=x<=m for x,m in zip(progress,caps)):return 400
        era,cap,sites,a,b,c=progress[:6]
        if cap not in (50,[50,75,100,150,200][era]) or data['peak']>cap:return 400
        dates=progress[6:10]
        if any(dates[era:]) or any(not d for d in dates[:era]) or dates[:era]!=sorted(dates[:era]):return 400
        if sum(progress[11:])!=data['population']:return 400
        mask|=(a<<13)|(b<<45)|(c<<77)
        public['progress']=progress
    elif data['peak']>50 or (age is not None and kind>=45):return 400
    if society is not None:
        today=data['tick']//10
        caps=[3,data['births']+12,today,3]+[100]*5+[today]*5+[8,4294967295,today]
        if progress is None or not isinstance(society,list) or len(society)!=17:return 400
        if any(type(x)!=int or not 0<=x<=cap for x,cap in zip(society,caps)):return 400
        if kind>=47 and (kind-46!=society[14] or subject!=society[15] or day!=society[16]):return 400
        public['society']=society
    elif age is not None and kind>=47:return 400
    if beyond is not None:
        if society is None or not isinstance(beyond,list) or len(beyond)!=9:return 400
        caps=[today//360+1,today//360+1,today,12,0xffffffff,0xffffffff,5,20,today]
        if any(type(x)!=int or x<0 or x>m for x,m in zip(beyond,caps)):return 400
        aid,harm,last,e,visits,animals,terrain,recent,when=beyond
        if aid+harm>last//360+1 or animals>visits or bool(aid+harm)!=bool(e):return 400
        if (not e and last) or (e and not (aid if e<=6 else harm)):return 400
        if when<last or bool(recent)!=bool(visits+aid+harm) or (not recent and when):return 400
        if recent and (not visits if recent>12 else recent!=e or when!=last):return 400
        public['beyond']=beyond
    if museum is not None:
        if beyond is None or not isinstance(museum,list) or len(museum)>6:return 400
        used=set()
        for entry in museum:
            if not isinstance(entry,list) or len(entry)!=5 or any(type(n)!=int or n<0 for n in entry):return 400
            i,start,finder,end,solver=entry
            if i>=6 or i in used or not 1<=start<=today+1 or max(finder,solver)>data['births']+12:return 400
            if bool(end)!=bool(solver) or (end and (solver==finder or not start+(24+3*i)*360<=end<=today+1)):return 400
            used.add(i)
        public['museum']=museum
    if lifespan is not None:
        if progress is None or type(lifespan)!=int or not 65<=lifespan<=145:return 400
        public['lifespan']=lifespan
    if gifts is not None:
        if progress is None or lore is None or not isinstance(gifts,list) or len(gifts)!=len(lore):return 400
        for g,item in zip(gifts,lore):
            if type(g)!=int or not 0<=g<=100 or (g and (item<16 or not mask>>(g-1)&1)):return 400
            if item%16!=(g if g<=13 else 0):return 400
        public['gifts']=gifts
    if voyages is not None:public['voyages']=voyages
    if keeper.strip():public['keeper']=keeper.strip()
    if peers is not None:public['peers']=peers
    owner=hashlib.sha256(key.encode()).hexdigest()
    with sqlite3.connect(db) as con:
        con.execute("BEGIN IMMEDIATE")
        row=con.execute("SELECT owner,tick,body FROM worlds WHERE id=?",(uid,)).fetchone()
        if row:
            if not hmac.compare_digest(row[0],owner) or row[1]>data['tick']:return 409
            public['name']=json.loads(row[2])['name']
        else:
            if key not in keys and not accepting():return 403
            if con.execute("SELECT count(*) FROM worlds").fetchone()[0]>=maximum:return 503
        for k in range(100):
            if mask>>k&1:con.execute("INSERT OR IGNORE INTO pioneers VALUES(?,?,?)",(k,uid,public['seen']))
        bucket=public['seen']//900
        con.execute("INSERT OR REPLACE INTO trend VALUES(?,?,?,?)",(uid,bucket,data['population'],data['tick']))
        con.execute("DELETE FROM trend WHERE id=? AND bucket<?",(uid,bucket-2879))
        con.execute("INSERT OR REPLACE INTO vital VALUES(?,?,?,?)",(uid,bucket,data['births'],12+data['births']-data['population']))
        con.execute("DELETE FROM vital WHERE id=? AND bucket<?",(uid,bucket-2879))
        cur=con.execute('''INSERT INTO worlds VALUES(?,?,?,?) ON CONFLICT(id) DO UPDATE
          SET tick=excluded.tick,body=excluded.body WHERE worlds.owner=excluded.owner AND excluded.tick>=worlds.tick''',
          (uid,owner,data['tick'],json.dumps(public)))
        if cur.rowcount:
            con.execute("DELETE FROM retired WHERE id=?",(uid,))
            awards.record(con,public)
        return 200 if cur.rowcount else 409
def home_page():
    path=Path(__file__).with_name("index.html")
    if not path.exists():path=Path(__file__).resolve().parents[1]/"docs/index.html"
    text=path.read_text(encoding="utf-8")
    repo=os.getenv("GENESIS_REPO","GhostTownCowboy/Genesis").strip()
    if re.fullmatch(r"[A-Za-z0-9-]+/[A-Za-z0-9_.-]+",repo) and repo.split("/")[1] not in (".",".."):
        text=text.replace("github.com/GhostTownCowboy/Genesis","github.com/"+repo)
    url=os.getenv("CYD_AMAZON_URL","").strip()
    offer=""
    try:
        dest=urlsplit(url)
        if (dest.scheme=="https" and dest.netloc.lower() in ("link.amazon","amzn.to","a.co","amazon.com","www.amazon.com")
                and dest.path.strip("/") and not any(c.isspace() or ord(c)<32 or c==chr(92) for c in url)):
            offer=('<div class="hardware"><a class="shop" target="_blank" rel="sponsored nofollow noopener" href="'
                   +escape(url,quote=True)+'">View CYD on Amazon ↗</a>'
                   '<small>Paid link · As an Amazon Associate I earn from qualifying purchases.</small></div>')
    except ValueError:pass
    text=text.replace("<!--GALLERY-->",'<a href="/screenshots">Screenshots</a>')
    return text.replace("<!--INSTALL-->",'<a class="shop" href="/install">Install Genesis</a>').replace("<!--CYD_OFFER-->",offer).encode("utf-8")

def analytics_id():
    value=os.getenv("GA4_MEASUREMENT_ID","").strip()
    return value if re.fullmatch(r"G-[A-Z0-9]{6,20}",value) else ""

def analytics_page(body,measurement):
    path=Path(__file__).with_name("analytics.html")
    if not path.exists():path=path.resolve().parents[1]/"docs/analytics.html"
    fragment=path.read_bytes().replace(b'__MEASUREMENT__',measurement.encode('ascii'))
    end=b'</body>' if b'</body>' in body else b'</html>'
    return body.replace(end,fragment+end,1)

# Only stable public pages appear in the sitemap. Never trust the HTTP Host header.
PAGES={
 '/':('Genesis Observatory | ESP32 Cheap Yellow Display civilization simulator','Grow a pocket civilization on the ESP32 CYD. Watch live towns, compare discoveries and install the free simulation with an optional desk clock.'),
 '/museum':('Artifact Museum | Genesis Observatory','Trace six mysteries through generations, from the discovery of a brass key to the citizen who finally finds its lock.'),
 '/achievements':('Civilization achievements | Genesis Observatory','Browse 250 Genesis achievements, see what each town has earned and discover its next milestone.'),
 '/guide':('Field guide | Genesis ESP32 CYD','Learn to read the map, set up the desk clock, explore artifacts and choose the correct CYD display profile.'),
 '/screenshots':('Genesis screenshots | ESP32 Cheap Yellow Display','Explore the pixel art, maps and touchscreen menus of Genesis on a virtual 320 by 240 display.'),
 '/install':('Install Genesis | ESP32 CYD web installer','Install Genesis on a supported ESP32-2432S028 using desktop Chrome or Edge and a USB data cable.')}
def origin():
    site=os.getenv("GENESIS_PUBLIC_URL","").rstrip("/")
    return site if re.fullmatch(r'https://[a-zA-Z0-9.-]+(:[0-9]{1,5})?',site) else 'https://observatory.idchq.com'

def metadata(body,route):
    page=route.removesuffix('.html').rstrip('/') or '/'
    if page=='/index':page='/'
    if page not in PAGES:return body
    title,desc=PAGES[page]
    url=origin()+page
    image=origin()+'/genesis-card.png'
    tags=['<title>'+escape(title)+'</title>','<link rel="canonical" href="'+url+'">']
    for k,v in [('description',desc),('og:site_name','Genesis Observatory'),('og:type','website'),('og:url',url),('og:title',title),('og:description',desc),('og:image',image),('og:image:width','1200'),('og:image:height','630'),('og:image:alt','Genesis desk clock and living village on the CYD'),('twitter:card','summary_large_image'),('twitter:title',title),('twitter:description',desc),('twitter:image',image)]:
        tags.append('<meta '+('property' if k.startswith('og:') else 'name')+'="'+k+'" content="'+escape(v,quote=True)+'">')
    data={'@context':'https://schema.org','@type':'WebSite' if page=='/' else 'WebPage','name':title,'description':desc,'url':url,'image':image}
    if page=='/':data['about']={'@type':'VideoGame','name':'Genesis','gamePlatform':'ESP32-2432S028','genre':'Simulation','isAccessibleForFree':True,'url':origin()+'/install'}
    tags.append('<script type="application/ld+json">'+json.dumps(data)+'</script>')
    return re.sub(b'<title>.*?</title>',lambda _:chr(10).join(tags).encode(),body,count=1)
    
def publisher():
    value=os.getenv('ADSENSE_PUBLISHER_ID','').strip()
    return value if re.fullmatch(r'ca-pub-[0-9]{16}',value) else ''

def advertising(body,route):
    client=publisher()
    if not client:return body,None
    if route in ('/','/index.html'):
        tag=f'<meta name="google-adsense-account" content="{client}">'.encode()
        body=body.replace(b'<title>',tag+b'<title>',1)
        name,anchor='LEADERBOARD',b'<dialog id=profile>'
    elif route in ('/guide','/guide/','/guide.html'):
        name,anchor='GUIDE',b'<footer>'
    elif route in ('/screenshots','/screenshots/','/screenshots.html'):
        name,anchor='SCREENSHOTS',b'<footer>'
    else:return body,None
    slot=os.getenv('ADSENSE_SLOT_'+name,'').strip()
    if (os.getenv('ADSENSE_ENABLED','').lower()!='true' or
        not re.fullmatch(r'[0-9]{1,12}',slot) or anchor not in body):
        return body,None
    path=Path(__file__).with_name('adsense.html')
    if not path.exists():path=path.resolve().parents[1]/'docs/adsense.html'
    fragment=path.read_bytes().replace(b'__CLIENT__',client.encode()).replace(b'__SLOT__',slot.encode())
    body=body.replace(anchor,fragment+anchor,1)
    # Templates are trusted. World data is fetched separately as JSON.
    nonce=secrets.token_urlsafe(18)
    body=body.replace(b'<script',f'<script nonce="{nonce}"'.encode())
    policy=("default-src 'self'; object-src 'none'; base-uri 'none'; frame-ancestors 'none'; "
            f"script-src 'nonce-{nonce}' 'strict-dynamic' https:; "
            "frame-src 'self' https:; connect-src 'self' https:; img-src 'self' https: data:; "
            "style-src 'self' 'unsafe-inline' https:; font-src 'self' https: data:")
    return body,policy

class Handler(BaseHTTPRequestHandler):
    def setup(self):
        super().setup()
        self.connection.settimeout(10)
    def reply(self,status,body=b'',mime='application/json'):
        self.send_response(status)
        self.send_header('Content-Type',mime)
        self.send_header('X-Content-Type-Options','nosniff')
        route=self.path.partition('?')[0]
        if status==200 and mime.startswith('text/html'):body=metadata(body,route)
        measurement=analytics_id() if status==200 and mime.startswith('text/html') and route!='/install' else ''
        if measurement:body=analytics_page(body,measurement)
        ad_policy=None
        if status==200 and mime.startswith('text/html'):
            body,ad_policy=advertising(body,route)
        if ad_policy:
            self.send_header('Referrer-Policy','strict-origin')
            self.send_header('Content-Security-Policy',ad_policy)
        elif measurement:
            self.send_header('Referrer-Policy','strict-origin')
            self.send_header('Content-Security-Policy',"default-src 'self'; script-src 'unsafe-inline' https://www.googletagmanager.com; style-src 'unsafe-inline'; connect-src 'self' https://*.google-analytics.com https://*.analytics.google.com https://*.googletagmanager.com; img-src 'self' https://*.google-analytics.com https://*.googletagmanager.com; frame-ancestors 'none'; base-uri 'none'")
        elif route=='/install':
            self.send_header('Content-Security-Policy',"default-src 'self'; script-src 'self' 'unsafe-inline' https://unpkg.com; style-src 'unsafe-inline'; connect-src 'self' blob: https://unpkg.com; worker-src 'self' blob:; img-src 'self' data:; frame-ancestors 'none'; base-uri 'none'")
        else:self.send_header('Content-Security-Policy',"default-src 'self'; script-src 'unsafe-inline'; style-src 'unsafe-inline'; frame-ancestors 'none'; base-uri 'none'")
        self.send_header('Cache-Control','public, max-age=86400' if mime=='image/png' else 'no-store')
        self.send_header('Content-Length',str(len(body)))
        self.end_headers()
        if self.command!='HEAD':
            self.wfile.write(body)
    def do_HEAD(self):
        # Resolve the same resource and headers as GET, including errors.
        self.do_GET()
    def do_GET(self):
        route=self.path.partition('?')[0]
        if route=='/ads.txt':
            client=publisher()
            if not client:return self.reply(404,b'','text/plain')
            line=f'google.com, {client[3:]}, DIRECT, f08c47fec0942fa0\n'
            return self.reply(200,line.encode(),'text/plain; charset=utf-8')
        if route=='/robots.txt':
            return self.reply(200,('User-agent: *\nAllow: /\nSitemap: '+origin()+'/sitemap.xml\n').encode(),'text/plain; charset=utf-8')
        if route=='/sitemap.xml':
            xml='<urlset xmlns="http://www.sitemaps.org/schemas/sitemap/0.9">'+''.join('<url><loc>'+origin()+page+'</loc></url>' for page in PAGES)+'</urlset>'
            return self.reply(200,xml.encode(),'application/xml; charset=utf-8')
        if route in ('/museum','/museum/','/museum.html','/genesis-card.png'):
            image=route.endswith('.png')
            asset='genesis-card.png' if image else 'museum.html'
            path=Path(__file__).with_name(asset)
            if not path.exists():path=path.resolve().parents[1]/'docs'/asset
            return self.reply(200,path.read_bytes(),'image/png' if image else 'text/html; charset=utf-8')
        if route in ('/achievements','/achievements/','/achievements.html'):
            page=Path(__file__).with_name('achievements.html')
            if not page.exists():page=page.resolve().parents[1]/'docs/achievements.html'
            return self.reply(200,page.read_bytes(),'text/html; charset=utf-8')
        match=re.fullmatch('/api/achievements/([0-9A-F]{8})',route)
        if match:
            with sqlite3.connect(db) as con:
                con.execute('BEGIN')
                gallery=awards.gallery(con,match[1])
            if gallery is None:return self.reply(404,b'{}')
            return self.reply(200,json.dumps(gallery).encode())
        if route in ('/guide','/guide/','/guide.html','/guide-icons.png'):
            asset='guide-icons.png' if route.endswith('.png') else 'guide.html'
            path=Path(__file__).with_name(asset)
            if not path.exists():path=Path(__file__).resolve().parents[1]/'docs'/asset
            return self.reply(200,path.read_bytes(),'image/png' if asset.endswith('.png') else 'text/html; charset=utf-8')
        if route in ('/screenshots','/screenshots/','/screenshots.html') or re.fullmatch(r'/screenshots/[0-9]{2}(?:-[A-Za-z-]+)?[.]png',route):
            pages=Path(__file__).resolve().parent
            if not (pages/'screenshots.html').exists():pages=pages.parent/'docs'
            if route.endswith('.png'):
                asset=pages/'screenshots'/route.split('/')[-1]
                if not asset.is_file():return self.reply(404)
                return self.reply(200,asset.read_bytes(),'image/png')
            return self.reply(200,(pages/'screenshots.html').read_bytes(),'text/html; charset=utf-8')
        if route in ('/','/index.html'):
            return self.reply(200,home_page(),'text/html; charset=utf-8')
        if route=='/install':
            path=Path(__file__).with_name('install.html')
            if not path.exists():path=Path(__file__).resolve().parents[1]/'docs/install.html'
            return self.reply(200,path.read_bytes(),'text/html; charset=utf-8')
        match=re.fullmatch('/wide/([0-9a-f]{64})[.]bin',self.path)
        if match or self.path=='/wide.json':
            item=factory.current_wide()
            if not item:return self.reply(503,b'{}')
            version,digest,image=item
            if not match:return self.reply(200,json.dumps(dict(version=version,sha256=digest,chip='ESP32-S3')).encode())
            if match[1]!=digest:return self.reply(404)
            return self.reply(200,image,'application/octet-stream')
        match=re.fullmatch('/factory/([0-9a-f]{64})[.]bin',self.path)
        if match or self.path=='/factory.json':
            item=factory.current()
            if not item:return self.reply(503,b'{}')
            version,digest,image=item
            if not match:return self.reply(200,json.dumps(dict(version=version,sha256=digest,universal=factory.universal(version))).encode())
            if match[1]!=digest:return self.reply(404)
            return self.reply(200,image,'application/octet-stream')
        match=re.fullmatch('/api/history/([A-F0-9]{8})',route)
        if match:
            with sqlite3.connect(db) as con:
                if self.path.endswith('?v=2'):
                    rows=con.execute("SELECT tick,pop,births,deaths FROM trend LEFT JOIN vital USING(id,bucket) WHERE id=? ORDER BY bucket",(match[1],)).fetchall()
                else:rows=con.execute("SELECT tick,pop FROM trend WHERE id=? ORDER BY bucket",(match[1],)).fetchall()
            return self.reply(200,json.dumps(rows).encode())
        if self.path!='/stats.json' :return self.reply(404)
        with sqlite3.connect(db) as con:
            data=[json.loads(r[0]) for r in con.execute('SELECT body FROM worlds ORDER BY tick DESC')]
            distinguish(data)
            retired=dict(con.execute("SELECT id,seen FROM retired"))
            pioneers=dict(con.execute("SELECT idea,id FROM pioneers"))
            for item in data:
                if item['id'] in retired:item['archived']=retired[item['id']]
                if 'age' in item:item['firsts']=[i for i,uid in pioneers.items() if uid==item['id']]
            counts=dict(con.execute('SELECT id,count(*) FROM achievements GROUP BY id'))
        self.reply(200,json.dumps(dict(worlds=data,exported=int(time.time()),earned=counts)).encode())
    def do_POST(self):
        if self.path not in ('/api/report','/api/archive'):return self.reply(404)
        auth=self.headers.get('Authorization','').encode()
        key=next((k for k in keys if hmac.compare_digest(auth,('Bearer '+k).encode())),None)
        if not key:
            if not re.fullmatch(b'Bearer [0-9a-f]{64}',auth):return self.reply(401)
            key=auth[7:].decode()
        try:
            size=int(self.headers.get('Content-Length','0'))
            if not 0<size<=2048:return self.reply(413)
            code=(archive if self.path=='/api/archive' else store)(key,json.loads(self.rfile.read(size)))
        except (ValueError,TypeError,RecursionError):code=400
        self.reply(code)
import threading
class LimitedServer(ThreadingHTTPServer):
    slots=threading.BoundedSemaphore(24)
    def process_request(self,request,address):
        if not self.slots.acquire(blocking=False):
            self.shutdown_request(request)
            return
        try:super().process_request(request,address)
        except Exception:
            self.slots.release()
            raise
    def process_request_thread(self,request,address):
        try:super().process_request_thread(request,address)
        finally:self.slots.release()
if __name__=='__main__':
    LimitedServer(('',8000),Handler).serve_forever()
