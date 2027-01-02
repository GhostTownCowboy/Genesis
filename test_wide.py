import hashlib,json,os,subprocess,tempfile,unittest
from pathlib import Path
from unittest.mock import patch
from observatory import factory
import package_wide

class Wide(unittest.TestCase):
 def test_input(self):
    with tempfile.TemporaryDirectory() as tmp:
        subprocess.run(['g++','-std=c++11','checks/wide.cpp','-o',tmp+'/wide'],check=True)
        subprocess.run([tmp+'/wide'],check=True)
 def test_pack_and_channel(self):
    with tempfile.TemporaryDirectory() as tmp,patch.dict(os.environ,PLATFORMIO_CORE_DIR=tmp):
        old=os.getcwd()
        try:
            os.chdir(tmp)
            folder=Path('.pio/build/wide')
            folder.mkdir(parents=True)
            ota=Path(tmp)/'packages/framework-arduinoespressif32/tools/partitions/boot_app0.bin'
            ota.parent.mkdir(parents=True)
            ota.write_bytes(bytes(8192))
            header=b'\xe9'+bytes(11)+b'\x09'+bytes(300)
            for name in ['bootloader','firmware']:(folder/(name+'.bin')).write_bytes(header)
            (folder/'partitions.bin').write_bytes(b'\xaaP')
            package_wide.package()
            meta=json.loads(Path('wide-release/wide.json').read_text())
            data=Path('wide-release/Genesis-wide.bin').read_bytes()
            def download(url,limit):
                self.assertIn('/releases/download/v0.11.3-wide.1/',url)
                return json.dumps(meta).encode() if url.endswith('wide.json') else data
            with patch.object(factory,'download',download):
                self.assertEqual(factory.fetch_wide()[2],data)
                meta['sha256']='0'*64
                with self.assertRaises(ValueError):factory.fetch_wide()
                for offset in (12,65548):
                    bad=bytearray(Path('wide-release/Genesis-wide.bin').read_bytes())
                    bad[offset]=0
                    data=bytes(bad)
                    meta['sha256']=hashlib.sha256(data).hexdigest()
                    with self.assertRaises(ValueError):factory.fetch_wide()
            (folder/'firmware.bin').write_bytes(bytes(500))
            with self.assertRaises(ValueError):package_wide.package()
        finally:os.chdir(old)
 def test_http(self):
    import threading,http.client
    import importlib.util
    # server.py opens SQLite at import. Use a private module and database
    # regardless of whether other tests already imported observatory.server.
    tmp=tempfile.TemporaryDirectory()
    self.addCleanup(tmp.cleanup)
    spec=importlib.util.spec_from_file_location('observatory._wide_server',Path(factory.__file__).with_name('server.py'))
    srv=importlib.util.module_from_spec(spec)
    with patch.dict(os.environ,GENESIS_DB=str(Path(tmp.name)/'worlds.sqlite'),GENESIS_KEYS=''):
        spec.loader.exec_module(srv)
    self.addCleanup(srv.conn.close)
    with srv.ThreadingHTTPServer(('127.0.0.1',0),srv.Handler) as server:
        threading.Thread(target=server.serve_forever,daemon=True).start()
        def get(path):
            c=http.client.HTTPConnection(*server.server_address)
            c.request('GET',path)
            r=c.getresponse()
            body=r.read()
            c.close()
            return r.status,body
        try:
            with patch.object(factory,'current',side_effect=AssertionError('stable fallback')),patch.object(factory,'current_wide') as item:
                item.return_value=None
                self.assertEqual(get('/wide.json')[0],503)
                item.return_value=(factory.WIDE,'a'*64,b'wide')
                self.assertEqual(json.loads(get('/wide.json')[1])['chip'],'ESP32-S3')
                self.assertEqual(get('/wide/'+'a'*64+'.bin'),(200,b'wide'))
                self.assertEqual(get('/wide/'+'b'*64+'.bin')[0],404)
                self.assertIn(b'ESP32-S3-Touch-LCD-7',get('/install')[1])
        finally:server.shutdown()
