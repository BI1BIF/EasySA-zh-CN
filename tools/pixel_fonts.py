"""Rasterize dedicated header/button fonts at their actual LCD pixel sizes."""
from pathlib import Path
import re, json, os
from PIL import Image, ImageDraw, ImageFont
ROOT=Path(__file__).resolve().parents[1]
ui=(ROOT/'ez/ez_ui.c').read_text(encoding='utf8')
screen=(ROOT/'ez/ez_screens.c').read_text(encoding='utf8')
literal=re.compile(r'"(?:\\.|[^"\\])*"')
def strings(source):
    out=[]
    for m in literal.finditer(source):
        try:out.append(json.loads(m.group()))
        except ValueError:pass
    return ''.join(out)
bar='存图存表自定义未接衰减器外接衰减参考测量中已归一化方波正弦波峰值保持橙色蓝色夜间日间荧光欧洲非洲美洲亚洲太平洋五点校准开启关闭再次按下通过失败'
bar+='起始终止频率日期时间谐波详情功率单位说明'
for m in re.finditer(r'M\.(?:title|chip\[[^]]+\])\s*=\s*([^;]+);',ui):bar+=strings(m[1])
for m in re.finditer(r'show_now\(\s*("(?:\\.|[^"\\])*")',ui):bar+=strings(m[1])
key='旋转屏幕删除取消确定开始停止参考测量菜单频率跨度上移下移打开返回修改选择关闭完成重置实时保持检测列表瀑布图衰减限值停止测试选项步进重测安装'
key+='主题分区频段范围日期与时间模式以上自检触摸校准开机问候卡连接电脑从安装固件更新自定义使用此范围起始终止业余短波广播设备移动通信调频航空'
for m in re.finditer(r'M\.keys\[[^]]+\]\s*=\s*([^;]+);',ui):key+=strings(m[1])
micro=''.join(p.read_text(encoding='utf8') for p in (ROOT/'ez').glob('*.c'))
micro+=(ROOT/'ez/zh_external.h').read_text(encoding='utf8')
sections=[]
for name,size,line,baseline,text in [('bar',14,20,15,bar),('key',16,22,17,key),('micro',13,17,13,micro)]:
    font_dir=Path(os.environ.get('EZ_FONT_DIR',ROOT/'tools/fonts'))
    font=ImageFont.truetype(str(font_dir/'SourceHanSansSC-Medium.otf'),size)
    codes=sorted(set(range(32,132))|{ord(c) for c in text+'、，：？！（）°µμΩ−±×≤≥' if ord(c)>131})
    bits=[];glyphs=[]
    for code in codes:
        ch={127:'Ω',128:'°',129:'−',130:'µ',131:'Δ'}.get(code,chr(code))
        bbox=font.getbbox(ch,anchor='ls')
        x0,y0,x1,y1=bbox
        width,height=max(0,x1-x0),max(0,y1-y0)
        advance=int(font.getlength(ch)+.5)+(1 if code>255 else 0)
        if ch==' ':width=height=0
        im=Image.new('L',(max(1,width),max(1,height)))
        ImageDraw.Draw(im).text((-x0,-y0),ch,font=font,fill=255,anchor='ls')
        pixels=[(p*15+127)//255 for p in list(im.getdata())[:width*height]]
        glyphs.append((len(bits),width,height,x0,baseline+y0,advance))
        for i in range(0,len(pixels),2):bits.append((pixels[i]<<4)|(pixels[i+1] if i+1<len(pixels) else 0))
        assert 0<=baseline+y0 and baseline+y1<=line,(name,ch,bbox)
    sections.append(f'static const uint16_t pixel_{name}_codes[] = {{'+','.join(map(str,codes))+'};')
    sections.append(f'static const dt_glyph_t pixel_{name}_g[] = {{'+','.join('{'+','.join(map(str,g))+'}' for g in glyphs)+'};')
    sections.append(f'static const uint8_t pixel_{name}_bits[] = {{'+','.join(map(str,bits))+'};')
    sections.append(f'const dt_font_t dt_font_{name} = {{pixel_{name}_g,pixel_{name}_bits,0,0,{line},{baseline},0,pixel_{name}_codes,{len(codes)}}};')
    print(name,'pixels',size,'glyphs',len(codes),'bitmap bytes',len(bits))
(ROOT/'ez/pixel_fonts.inc').write_text('/* Source Han Sans SC subset, SIL OFL 1.1, native pixel coverage. */\n'+'\n'.join(sections)+'\n',encoding='utf8')
