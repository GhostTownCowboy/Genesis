"""Produce a single offset-zero image for the Genesis dual-slot partition layout."""
from pathlib import Path
from hashlib import sha256
import json, os

def merge(parts):
    image = bytearray()
    for offset, data in parts:
        if not data or offset < len(image):
            raise ValueError("Missing or overlapping segment")
        image.extend(b'\xff' * (offset - len(image)))
        image.extend(data)
    if len(image) > 0x200000:
        raise ValueError("Application exceeds the dual OTA partition")
    return image

def package():
    build = Path(".pio/build/dual")
    core = Path(os.environ.get("PLATFORMIO_CORE_DIR",Path.home()/".platformio"))
    ota = core/"packages/framework-arduinoespressif32/tools/partitions/boot_app0.bin"
    parts = [(0x1000, (build/"bootloader.bin").read_bytes()),
             (0x8000, (build/"partitions.bin").read_bytes()),
             (0xe000, ota.read_bytes()),
             (0x10000, (build/"firmware.bin").read_bytes())]
    for offset, segment in (parts[0],parts[3]):
        if segment[0]!=0xe9 or segment[12:14]!=bytes(2):
            raise ValueError(f"Invalid ESP32 image at {offset:#x}")
    if parts[1][1][:2]!=b'\xaa\x50':
        raise ValueError("Unexpected partition format")
    import struct
    table=parts[1][1]
    for i,sub,addr,size in [(1,0,0xe000,8192),(2,16,65536,0x1f0000),(3,17,0x200000,0x1f0000)]:
        if struct.unpack_from("<HBBII",table,32*i)!=(0x50aa,int(i==1),sub,addr,size):raise ValueError("Wrong OTA layout")
    print("Spare bytes per slot:",0x1f0000-len(parts[3][1]))
    image=merge(parts)
    for offset,segment in parts:
        assert image[offset:offset+len(segment)]==segment
    dest=Path("dist")
    dest.mkdir(exist_ok=True)
    name="Genesis-v0.10.1-factory.bin"
    (dest/name).write_bytes(image)
    digest=sha256((dest/name).read_bytes()).hexdigest()
    (dest/"SHA256SUMS.txt").write_text(f"{digest}  {name}\n")
    entry=dict(name="Genesis",board="ESP32-2432S028 universal",version="0.10.1",
               chip="ESP32",file=name,sha256=digest,notes="Merged 4 MB board factory build. ST7789 or ILI9341. Select normal or inverted with BOOT. Back up saves before flashing.")
    (dest/"catalog.json").write_text(json.dumps([entry],indent=2)+"\n")
    print(name,len(image),digest)
if __name__=="__main__":
    package()
