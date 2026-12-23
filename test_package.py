from package_image import merge
import unittest

class TestImage(unittest.TestCase):
    def test_offsets(self):
        b=merge([(0x1000,b'BOOT'),(0x8000,b'PART'),(0xe000,b'OTA'),(0x10000,b'APP')])
        self.assertEqual(b[:4096],b'\xff'*4096)
        self.assertEqual(b[4096:4100],b'BOOT')
        self.assertEqual(b[32768:32772],b'PART')
        self.assertEqual(b[57344:57347],b'OTA')
        self.assertEqual(b[65536:],b'APP')
    def test_invalid(self):
        for parts in [[(1,b'')],[(0,b'123'),(2,b'4')],[(0x310000,b'x')]]:
            with self.assertRaises(ValueError):
                merge(parts)

class TestBundle(unittest.TestCase):
    def test_factory_and_release(self):
        import os,sys,subprocess,tempfile,struct,shutil
        from pathlib import Path
        with tempfile.TemporaryDirectory() as tmp:
            root=Path(tmp)
            for name in ('package_image.py','release.py'):
                shutil.copy(name,root)
            (root/'src').mkdir()
            build=root/'.pio/build/dual'
            build.mkdir(parents=True)
            env=dict(os.environ,PLATFORMIO_CORE_DIR=tmp,GENESIS_SIGNING_KEY=subprocess.check_output(['openssl','genrsa','2048'],stderr=subprocess.DEVNULL).decode())
            ota=root/'packages/framework-arduinoespressif32/tools/partitions'
            ota.mkdir(parents=True)
            (ota/'boot_app0.bin').write_bytes(bytes(8192))
            image=b'\xe9'+bytes(511)
            for file in ('firmware.bin','bootloader.bin'):(build/file).write_bytes(image)
            entries=[(1,2,0x9000,0x5000),(1,0,0xe000,8192),(0,16,65536,0x1f0000),(0,17,0x200000,0x1f0000)]
            (build/'partitions.bin').write_bytes(b''.join(struct.pack('<HBBII20x',0x50aa,*e) for e in entries))
            for args in (['release.py','prepare'],['package_image.py'],['release.py','sign']):
                subprocess.check_output([sys.executable]+args,cwd=tmp,env=env)
            self.assertEqual(next((root/'dist').glob('*.bin')).read_bytes()[65536:],image)
            self.assertEqual((root/'ota/genesis-ota.bin').read_bytes(),image)
            self.assertIn('BEGIN PUBLIC KEY',(root/'src/release.h').read_text())
            self.assertNotIn('PRIVATE KEY',(root/'src/release.h').read_text())
