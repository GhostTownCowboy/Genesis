import subprocess,hashlib,struct,unittest,os,tempfile
from unittest.mock import patch
from release import sign,BUILD,VERSION
class Updates(unittest.TestCase):
 def test_sign(self):
    private=subprocess.check_output(['openssl','genrsa','2048'],stderr=subprocess.DEVNULL)
    app=b'\xe9'+bytes(2047)
    wire=sign(private,app)
    self.assertEqual(len(wire),320)
    magic,build,n,version,digest=struct.unpack('<8sII16s32s',wire[:64])
    self.assertEqual((magic,build,n,version.rstrip(b'\0'),digest),(b'GEN3CYD1',BUILD,2048,VERSION.encode(),hashlib.sha256(app).digest()))
    self.assertNotEqual(digest,hashlib.sha256(app+b'!').digest())
    with self.assertRaises(ValueError):sign(private,app+bytes(0x1f0000))
 def test_claim(self):
    with tempfile.TemporaryDirectory() as tmp,patch.dict(os.environ,GENESIS_DB=tmp+'/worlds.db',OPEN_REGISTRATION='true',GENESIS_KEYS=''):
        import importlib,observatory.server as srv
        importlib.reload(srv)
        d=dict(id='11223344',tick=1,population=12,peak=12,met=1,peers=['00000003'],huts=3,births=0,food=120,wood=500,ideas=0,keeper='Keeper')
        self.assertEqual(srv.store('a'*64,d.copy()),200)
        self.assertEqual(srv.store('b'*64,d.copy()),409)
        self.assertEqual(srv.store('a'*64,dict(d,keeper='<html>')),400)
        self.assertEqual(srv.store('a'*64,dict(d,peers=['bad'])),400)
        os.environ['OPEN_REGISTRATION']='false'
        self.assertEqual(srv.store('a'*64,dict(d,tick=2)),200)
        self.assertEqual(srv.store('b'*64,dict(d,id='00000005')),403)
