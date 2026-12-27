import hashlib, json, tempfile, os, importlib, unittest
from unittest.mock import patch
from observatory import factory

class FirstContact(unittest.TestCase):
 def test_factory(self):
    image=bytearray(66000)
    image[4096]=image[65536]=233
    image[32768:32770]=b'\xaaP'
    image=bytes(image)
    digest=hashlib.sha256(image).hexdigest()
    row=dict(name='Genesis',chip='ESP32',board='ESP32-2432S028 dual USB',version='0.5.0',file='Genesis-v0.5.0-factory.bin',sha256=digest)
    def attempt(record,binary):
        with patch.object(factory,'download',side_effect=[json.dumps([record]).encode(),binary]):
            return factory.fetch()
    self.assertEqual(attempt(row,image),('0.5.0',digest,image))
    both=dict(row,version='0.8.1',file='Genesis-v0.8.1-factory.bin',board='ESP32-2432S028 universal')
    self.assertEqual(attempt(both,image),('0.8.1',digest,image))
    for mismatch in [dict(both,board=row['board']),dict(row,board=both['board'])]:
        with self.assertRaises(ValueError):attempt(mismatch,image)
    for bad in [dict(row,file='../other.bin'),dict(row,version='0.5.1'),dict(row,chip='ESP8266'),dict(row,sha256='0'*64)]:
        with self.assertRaises(ValueError):attempt(bad,image)
    with self.assertRaises(ValueError):attempt(row,image+b'x')

 def test_lore(self):
    with tempfile.TemporaryDirectory() as tmp,patch.dict(os.environ,GENESIS_DB=tmp+'/worlds.db',OPEN_REGISTRATION='true'):
        import observatory.server as srv
        importlib.reload(srv)
        self.assertIn(b'href="/install"',srv.home_page())
        data=dict(id='509EE113',tick=48700,population=35,food=368,wood=4548,huts=9,births=23,met=24,peak=35,ideas=3,age=[8191,2,3,2,4,2,39,0,4870],peers=['%08X'%i for i in range(1,25)],lore=[125]+[112]*23,voyages=2)
        self.assertEqual(srv.store('a'*64,data.copy()),200)
        for bad in [[126]*24,[14]*24,[True]*24,[1]*24,[]]:
            self.assertEqual(srv.store('a'*64,dict(data,lore=bad)),400)
        self.assertEqual(srv.store('a'*64,dict(data,age=[255,2,3,2,4,2,39,0,4870])),400)
