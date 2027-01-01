import unittest,struct,hashlib
from tools.prepare_flash_upgrade import prepare

class Upgrade(unittest.TestCase):
 def test_preserve(self):
    image=bytearray(0x11000)
    for i,part in enumerate([(1,2,0x9000,0x5000),(1,0,0xe000,8192),(0,16,0x10000,0x1f0000),(0,17,0x200000,0x1f0000)]):
        struct.pack_into('<HBBII',image,0x8000+i*32,0x50aa,*part)
    image[4096]=image[65536]=233
    image[0xe000]=1
    image[-9:]=b'genesis01'
    entry=dict(chip='ESP32',sha256=hashlib.sha256(image).hexdigest())
    backup=bytearray(0x400000);backup[:len(image)]=image
    backup[0x9000:0xe000]=b'A'*0x5000
    patch=prepare(backup,image,entry)
    self.assertEqual(patch,image[0xe000:])
    self.assertNotIn(b'A'*32,patch)
    backup[0x8000]^=1
    with self.assertRaises(ValueError):prepare(backup,image,entry)
    with self.assertRaises(ValueError):prepare(backup[:100],image,entry)
