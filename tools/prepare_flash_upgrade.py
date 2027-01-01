"""Prepare a range-limited update for a stock Genesis CYD. Never writes to a board."""
from hashlib import sha256
import json
from pathlib import Path
from struct import unpack_from
import sys

def prepare(backup,image,entry):
    if len(backup)!=0x400000 or not 0x10000<len(image)<=0x200000:
        raise ValueError("Expected a full 4 MiB backup and a Genesis factory image")
    if entry.get('chip')!='ESP32' or entry.get('sha256')!=sha256(image).hexdigest():
        raise ValueError("Release catalog and image do not match")
    if backup[0x8000:0x8c00]!=image[0x8000:0x8c00]:
        raise ValueError("Partition tables differ")
    for i,part in enumerate([(1,2,0x9000,0x5000),(1,0,0xe000,8192),(0,16,0x10000,0x1f0000),(0,17,0x200000,0x1f0000)]):
        if unpack_from('<HBBII',image,0x8000+32*i)!=(0x50aa,*part):
            raise ValueError("Unsupported partition layout")
    for blob in (backup,image):
        if blob[0x1000]!=233 or blob[0x10000]!=233 or blob[0x1000+12:0x1000+14]!=bytes(2):
            raise ValueError("Expected stock ESP32 bootloader and application")
        if b'genesis01' not in blob[0x10000:0x200000]:
            raise ValueError("Cannot identify Genesis in application slot 0")
    if len(set(image[0xe000:0x10000]))<2:
        raise ValueError("Missing boot selection data")
    # Only OTA selection data and app0. Never include bootloader, partitions or NVS.
    return image[0xe000:]

if __name__=='__main__':
    if len(sys.argv)!=4:
        sys.exit('Usage: prepare_flash_upgrade.py backup.bin factory.bin catalog.json')
    source,factory,catalog=map(Path,sys.argv[1:])
    entry,=json.loads(catalog.read_text())
    if entry.get('file')!=factory.name:sys.exit('Use the original factory filename.')
    data=prepare(source.read_bytes(),factory.read_bytes(),entry)
    with open('Genesis-at-0xE000.bin','xb') as f:f.write(data)
    print('Ready for the backed-up board only. Write Genesis-at-0xE000.bin at 0xE000 only.')
