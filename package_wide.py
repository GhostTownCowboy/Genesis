"""Package the separate S3 USB image. Never generate stable OTA metadata."""
import hashlib,json,os
from pathlib import Path
from package_image import merge

def package():
    build=Path('.pio/build/wide')
    core=Path(os.getenv('PLATFORMIO_CORE_DIR',Path.home()/'.platformio'))
    boot=(build/'bootloader.bin').read_bytes()
    app=(build/'firmware.bin').read_bytes()
    for segment in (boot,app):
        if segment[:1]!=b'\xe9' or segment[12:14]!=b'\x09\0':raise ValueError('Expected ESP32-S3')
    table=(build/'partitions.bin').read_bytes()
    if table[:2]!=b'\xaaP':raise ValueError('Partition table')
    ota=(core/'packages/framework-arduinoespressif32/tools/partitions/boot_app0.bin').read_bytes()
    data=merge([(0,boot),(0x8000,table),(0xe000,ota),(0x10000,app)])
    out=Path('wide-release')
    out.mkdir(exist_ok=True)
    name='Genesis-wide.bin'
    (out/name).write_bytes(data)
    (out/'wide.json').write_text(json.dumps(dict(version='0.11.2-wide.1',board='waveshare-800x480-touch',chip='ESP32-S3',file=name,sha256=hashlib.sha256(data).hexdigest())))

if __name__=='__main__':package()
