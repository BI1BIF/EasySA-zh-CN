"""Move accepted bitmap bytes to a version-pinned SD resource without quantization."""
from pathlib import Path
import re,struct,zlib,hashlib,argparse
ROOT=Path(__file__).resolve().parents[1]
parser=argparse.ArgumentParser(description=__doc__)
parser.add_argument('--output-dir',type=Path,default=ROOT/'build-zh')
args=parser.parse_args()
OUT=args.output_dir;OUT.mkdir(parents=True,exist_ok=True)
source=(ROOT/'ez/dt_fonts_full.inc').read_text(encoding='utf8')
pixel=(ROOT/'ez/pixel_fonts.inc').read_text(encoding='utf8')
def nums(s):return [int(x,0) for x in re.findall(r'0x[0-9a-fA-F]+|(?<![\w])\d+',s)]
def array(src,name):return re.search(r'\b'+name+r'\[[^]]*\]\s*=\s*\{(.*?)\};',src,re.S).group(1)
pack=bytearray(32);output=['/* Generated metadata. Accepted bitmap bytes are in EZH3.FNT. */']
for src,names in [(source,['huge','title','big','body','bodyb','small','smallb','star16','star24']),(pixel,['bar','key','micro'])]:
 for name in names:
  native=name in ['bar','key','micro'];prefix='pixel_'+name if native else 'dt_font_'+name
  gs=[list(map(int,g.split(','))) for g in re.findall(r'\{([^{}]+)\}',array(src,prefix+'_g'))]
  bits=bytes(nums(array(src,prefix+('_bits' if native else '_b'))))
  decl=re.search(r'const dt_font_t dt_font_'+name+r'\s*=\s*\{([^}]+)\}',src).group(1).split(',')
  first,last,height,ascent,rle=map(lambda s:int(s.strip(),0),decl[2:7])
  codes=nums(array(src,prefix+'_codes')) if native else []
  spans=[]
  for off,w,h,*_ in gs:
   if not w*h:spans.append(0);continue
   if not rle:spans.append((w*h+1)//2)
   else:
    end=off;pixels=0
    while pixels<w*h:pixels+=(bits[end]&15)+1;end+=1
    spans.append(end-off)
  disk=len(pack);pack.extend(bits)
  output.append(f'static const dt_glyph_t {prefix}_g[]={{'+','.join('{'+','.join(map(str,g))+'}' for g in gs)+'};')
  output.append(f'static const uint16_t {prefix}_span[]={{'+','.join(map(str,spans))+'};')
  if native:output.append(f'static const uint16_t {prefix}_codes[]={{'+','.join(map(str,codes))+'};')
  resident=''
  if native:
   assert codes[:95]==list(range(32,127))
   end=gs[94][0]+spans[94]
   output.append(f'static const uint8_t {prefix}_resident[]={{'+','.join(map(str,bits[:end]))+'};')
   resident=f',.bits={prefix}_resident,.resident=95'
  output.append(f'const dt_font_t dt_font_{name}={{.g={prefix}_g,.first={first},.last={last},.height={height},.ascent={ascent},.rle={rle},.codes='+ (prefix+'_codes' if native else '0')+f',.count={len(codes)},.spans={prefix}_span,.disk={disk}'+resident+'};')
  if name=='micro':
   output.append('const dt_font_t dt_font_fallback={.g=pixel_micro_g,.bits=pixel_micro_resident,.first=32,.last=126,.height=17,.ascent=13};')
zh=(ROOT/'ez/zh_font.inc').read_text()
zout=[]
for n in ['zh_code','zh_large']:
 typ='uint16_t' if n=='zh_code' else 'int16_t'
 zout.append(f'static const {typ} {n}[]={{'+array(zh,n)+'};')
zout.append('#define ZH_COUNT '+str(len(nums(array(zh,'zh_code')))))
for size in (12,20):
 offsets=nums(array(zh,'zh_offset_'+str(size)));counts=nums(array(zh,'zh_counts_'+str(size)))
 syms=nums(array(zh,'zh_symbols_'+str(size)));raw=bytes(nums(array(zh,'zh_bits_'+str(size))))
 disk=len(pack);stride=size*size//4
 for start in offsets:
  pos=start*8;glyph=bytearray()
  for _ in range(stride):
   code=first=symbol=0
   for length in range(1,16):
    code=(code<<1)|((raw[pos//8]>>(7-pos%8))&1);pos+=1
    count=counts[length]
    if 0<=code-first<count:glyph.append(syms[symbol+code-first]);break
    symbol+=count;first=(first+count)<<1
   else:raise ValueError('invalid Huffman glyph')
  pack.extend(glyph)
 zout.append(f'#define ZH_DISK_{size} {disk}u')
crc=zlib.crc32(pack[32:]);pack[:32]=struct.pack('<8sIIIIII',b'EASYFNT3',3,len(pack),crc,len(pack)-32,0,0)
(OUT/'EZH3.FNT').write_bytes(pack)
(ROOT/'ez/font_pack.inc').write_text('\n'.join(output)+'\n')
(ROOT/'ez/zh_font_pack.inc').write_text('\n'.join(zout)+'\n')
(ROOT/'ez/font_pack_id.h').write_text(f'#define FONT_PACK_SIZE {len(pack)}u\n#define FONT_PACK_CRC 0x{crc:08x}u\n')
print('Lossless font pack',len(pack),'CRC32',f'{crc:08x}','SHA256',hashlib.sha256(pack).hexdigest())
