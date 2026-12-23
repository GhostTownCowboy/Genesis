import os,sqlite3,re,json,time,hmac,hashlib
from http.server import BaseHTTPRequestHandler,ThreadingHTTPServer
from pathlib import Path
keys=os.environ['GENESIS_KEYS'].split(',')
assert all(re.fullmatch('[a-f0-9]{64}',k) for k in keys)
db=os.getenv('GENESIS_DB','/data/worlds.sqlite')
names='Alderbay Rillhaven Westmere Oakhollow Foxreach Greywater Highfern Dawnmarsh'.split()
limits=dict(tick=4294967295,population=50,wood=65535,food=65535,huts=50,births=4294967295,met=24,peak=50,ideas=3)
with sqlite3.connect(db) as conn:
    conn.execute('CREATE TABLE IF NOT EXISTS worlds(id TEXT PRIMARY KEY,owner TEXT,tick INTEGER,body TEXT)')
def store(key,data):
    if not isinstance(data,dict) or set(data)!=set(limits)|{'id'}:return 400
    uid=data['id']
    if not isinstance(uid,str) or not re.fullmatch('[A-F0-9]{8}',uid):return 400
    for k,m in limits.items():
        if type(data[k])!=int or not 0<=data[k]<=m:return 400
    if data['population']>min(data['peak'],12+data['births']):return 400
    public=dict(data,name=names[int(uid,16)%8],seen=int(time.time()))
    owner=hashlib.sha256(key.encode()).hexdigest()
    with sqlite3.connect(db) as con:
        cur=con.execute('''INSERT INTO worlds VALUES(?,?,?,?) ON CONFLICT(id) DO UPDATE
          SET tick=excluded.tick,body=excluded.body WHERE worlds.owner=excluded.owner AND excluded.tick>=worlds.tick''',
          (uid,owner,data['tick'],json.dumps(public)))
        return 200 if cur.rowcount else 409
class Handler(BaseHTTPRequestHandler):
    def reply(self,status,body=b'',mime='application/json'):
        self.send_response(status)
        self.send_header('Content-Type',mime)
        self.send_header('Cache-Control','no-store')
        self.send_header('Content-Length',str(len(body)))
        self.end_headers()
        self.wfile.write(body)
    def do_GET(self):
        if self.path in ('/','/index.html'):
            return self.reply(200,Path('index.html').read_bytes(),'text/html; charset=utf-8')
        if self.path!='/stats.json':return self.reply(404)
        with sqlite3.connect(db) as con:
            data=[json.loads(r[0]) for r in con.execute('SELECT body FROM worlds ORDER BY tick DESC')]
        self.reply(200,json.dumps(dict(worlds=data,exported=int(time.time()))).encode())
    def do_POST(self):
        if self.path!='/api/report':return self.reply(404)
        auth=self.headers.get('Authorization','').encode()
        key=next((k for k in keys if hmac.compare_digest(auth,('Bearer '+k).encode())),None)
        if not key:return self.reply(401)
        try:
            size=int(self.headers.get('Content-Length','0'))
            if not 0<size<=512:return self.reply(413)
            code=store(key,json.loads(self.rfile.read(size)))
        except (ValueError,TypeError,RecursionError):code=400
        self.reply(code)
if __name__=='__main__':ThreadingHTTPServer(('',8000),Handler).serve_forever()
