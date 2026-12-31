import os,tempfile,unittest,http.client,threading,json
from unittest.mock import patch
class TestServer(unittest.TestCase):
 def test_roundtrip(self):
  with tempfile.TemporaryDirectory() as tmp,patch.dict(os.environ,GENESIS_DB=tmp+'/test.db',GENESIS_KEYS='a'*64+','+'b'*64):
   import importlib, observatory.server
   importlib.reload(observatory.server)
   from observatory.server import Handler,ThreadingHTTPServer
   with ThreadingHTTPServer(('127.0.0.1',0),Handler) as server:
    threading.Thread(target=server.serve_forever,daemon=True).start()
    try:
     w=dict(id='00000003',tick=1000,population=13,food=120,wood=30,huts=4,births=1,met=0,peak=13,ideas=1)
     def send(key,code):
      c=http.client.HTTPConnection(*server.server_address)
      c.request('POST','/api/report',json.dumps(w),{'Authorization':'Bearer '+key*64})
      self.assertEqual(c.getresponse().status,code);c.close()
     send('x',401);send('a',200);send('b',409)
     w['tick']=99;send('a',409)
     w['population']=100;send('a',400)
     c=http.client.HTTPConnection(*server.server_address)
     c.request('GET','/stats.json');result=json.load(c.getresponse());c.close()
     self.assertEqual(result['worlds'][0],dict(w,tick=1000,population=13,name='Oakhollow',seen=result['worlds'][0]['seen']))
     w.update(firmware="0.10.1",population=13,tick=1001)
     send("a",200)
     c=http.client.HTTPConnection(*server.server_address)
     c.request("GET","/stats.json");result=json.load(c.getresponse());c.close()
     self.assertEqual(result["worlds"][0]["firmware"],"0.10.1")
    finally:server.shutdown()
