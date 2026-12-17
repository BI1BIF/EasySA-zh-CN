"""Finalize the SD update CRC after linking, without changing calibration storage."""
import struct, zlib, hashlib, sys
from pathlib import Path
p=Path(sys.argv[1]);b=bytearray(p.read_bytes())
assert len(b)<=0x3c000
offset=b.index(b'tinySAFW')
version, header_size, model, address, size=struct.unpack_from('<HHIII',b,offset+8)
assert (version,header_size,model,address,size)==(1,76,4,0x08000000,len(b))
magic,trailer_size,oldcrc=struct.unpack_from('<III',b,len(b)-12)
assert magic==0x444e4546 and trailer_size==len(b)
crc=zlib.crc32(b[:-4])
struct.pack_into('<I',b,len(b)-4,crc)
p.write_bytes(b)
print('Finalized',len(b),'bytes. SHA256',hashlib.sha256(b).hexdigest())
