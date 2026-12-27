import unittest,os,sys,subprocess,tempfile,http.client,time,json,socket
from pathlib import Path

class EndToEnd(unittest.TestCase):
 def test_public(self):
    with tempfile.TemporaryDirectory() as tmp:
        env=dict(os.environ,GENESIS_DB=tmp+'/db',OPEN_REGISTRATION='true',GENESIS_KEYS='')
        with socket.socket() as sock:
            sock.bind(('127.0.0.1',0))
            port=sock.getsockname()[1]
        code=f'from observatory.server import LimitedServer,Handler;LimitedServer(("127.0.0.1",{port}),Handler).serve_forever()'
        server=subprocess.Popen([sys.executable,'-c',code],env=env)
        try:
            def call(path,body=None,key='a'*64):
                c=http.client.HTTPConnection('127.0.0.1',port,timeout=3)
                c.request('POST' if body else 'GET',path,json.dumps(body) if body else None,{'Authorization':'Bearer '+key})
                r=c.getresponse()
                out=r.read();c.close()
                return r.status,out
            for i in range(50):
                try:
                    self.assertIn(b'Observatory',call('/')[1]);break
                except ConnectionRefusedError:time.sleep(.05)
            world=dict(id='00000003',tick=38130,population=31,peak=31,met=24,peers=['%08X'%i for i in range(10,34)],huts=8,births=19,food=315,wood=4363,ideas=3,keeper='GhostTownCowboy')
            self.assertEqual(call('/api/report',world)[0],200)
            self.assertEqual(json.loads(call('/api/history/00000003')[1]),[[38130,31]])
            self.assertIn(b'Keeper',call('/achievements?world=00000003')[1])
            self.assertEqual(call('/api/achievements/FFFFFFFF')[0],404)
            page=json.loads(call('/api/achievements/00000003')[1])
            self.assertEqual(len(page['items']),250)
            self.assertNotIn('owner',page)
            data=call('/stats.json')[1]
            self.assertNotIn(b'a'*64,data)
            self.assertIn(b'GhostTownCowboy',data)
            extended=dict(world,age=[63,4,9,5,3,3,25,3,1234])
            self.assertLess(len(json.dumps(extended)),769)
            self.assertEqual(call('/api/report',extended)[0],200)
            self.assertEqual(json.loads(call('/stats.json')[1])['worlds'][0]['age'],extended['age'])
            self.assertEqual(call('/api/report',dict(world,age=[255,0,1,9,0,0,0,0,0]))[0],400)
            self.assertEqual(call('/api/report',dict(world,age=[True]*9))[0],400)
            kin=[3,1,4,1,3,4,75,71,3,78,3,10,63,1]
            modern=dict(extended,births=20,kin=kin,age=[63,4,9,5,3,3,40,2,1234])
            self.assertEqual(call('/api/report',modern)[0],200)
            self.assertEqual(json.loads(call('/stats.json')[1])['worlds'][0]['kin'],kin)
            self.assertEqual(json.loads(call('/api/history/00000003?v=2')[1]),[[38130,31,20,1]])
            for malformed in [kin[:-1],kin[:1]+[13]+kin[2:],[True]*14,kin[:-1]+[99]]:
                self.assertEqual(call('/api/report',dict(modern,kin=malformed))[0],400)
            key=subprocess.check_output([sys.executable,'observatory/recover.py','00000003'],input=b'00000003\n',env=env).decode().split()[-1]
            self.assertEqual(call('/api/report',world)[0],409)
            self.assertEqual(call('/api/report',world,key)[0],200)
        finally:server.terminate();server.wait()
