"""Package every rendered UI page as native PNGs and a self-contained review gallery."""
from pathlib import Path
import base64,json,hashlib,zipfile,html,os,argparse
from PIL import Image,ImageDraw,ImageFont
ROOT=Path(__file__).resolve().parents[1]
parser=argparse.ArgumentParser(description=__doc__)
parser.add_argument('--output-dir',type=Path,default=ROOT/'build-zh-tests/preview')
args=parser.parse_args();OUT=args.output_dir
for name in ['png','work']: (OUT/name).mkdir(parents=True,exist_ok=True)
LABELS={
'00-greeting':('主菜单','开机问候'),
'01-main-menu':('主菜单','主菜单'),
'01b-main-menu-transmitter':('主菜单','主菜单—发射检测说明'),
'01c-turn-display':('主菜单','旋转屏幕确认'),
'02-signal-check':('信号检测','信号检测'),
'02b-signal-weak':('信号检测','弱信号'),
'02c-signal-none':('信号检测','无信号'),
'03-keypad':('输入','频率输入键盘'),
'04-band-scan':('频段扫描','频段扫描'),
'04b-band-scan-power-info':('频段扫描','功率单位说明'),
'04c-waterfall':('频段扫描','瀑布图'),
'05-band-groups':('频段扫描','频段类别'),
'06-band-list':('频段扫描','频段列表'),
'06b-band-list-region2':('频段扫描','IARU 第二区频段'),
'06c-devices-region2':('频段扫描','第二区广播与设备'),
'06d-devices-region1':('频段扫描','第一区广播与设备'),
'06e-cellular':('频段扫描','移动通信频段'),
'06f-custom-range':('频段扫描','自定义频率范围'),
'07-transmitter-check':('发射检测','发射检测'),
'07b-transmitter-check-held':('发射检测','发射停止后的保持状态'),
'07c-harmonics':('发射检测','谐波详情'),
'07d-att-test-running':('发射检测','衰减测试进行中'),
'07e-att-test-ok':('发射检测','衰减测试通过'),
'07f-att-test-fail':('发射检测','仪器自身谐波提示'),
'08-transmitter-check-too-strong':('发射检测','输入过强提示'),
'09-signal-generator':('信号发生器','信号发生器—输出开启'),
'09b-signal-generator-off':('信号发生器','信号发生器—输出关闭'),
'10-filter-reference':('滤波器测试','参考信号测量'),
'11-filter-test':('滤波器测试','带通滤波器'),
'11b-filter-lowpass':('滤波器测试','低通滤波器'),
'11c-filter-highpass':('滤波器测试','高通滤波器'),
'11d-filter-flat':('滤波器测试','平坦响应'),
'12-settings':('设置','设置—全部11项'),
'12b-date':('输入','日期输入'),
'12f-time':('输入','时间输入'),
'12g-touch-calibration':('设置','触摸校准—左上角'),
'12h-touch-calibration-center':('设置','触摸校准—中央'),
'12c-usb-disk':('设置','SD 卡连接电脑'),
'12d-firmware-files':('设置','固件文件列表'),
'12e-firmware-ask':('设置','安装固件确认'),
'12i-firmware-progress':('设置','固件更新进度'),
'13-self-test-start':('自检与连接','自检接线说明'),
'14-self-test-running':('自检与连接','自检进行中'),
'15-self-test-no-cable':('自检与连接','自检—检查连接线'),
'16-self-test-done':('自检与连接','自检全部通过'),
'16b-remote':('自检与连接','电脑远程控制提示'),
'17-small-type-specimen':('字体检视','最小号数字、英文、单位和标点'),
}
font_path=Path(os.environ.get('EZ_FONT_DIR',ROOT/'tools/fonts'))/'SourceHanSansSC-Medium.otf'
font=ImageFont.truetype(str(font_path),18)
small=ImageFont.truetype(str(font_path),16)
pages=[]
for path in sorted((OUT/'raw').glob('*.ppm')):
    assert path.stem in LABELS,path.name
    image=Image.open(path).convert('RGB');assert image.size==(480,320)
    png=OUT/'png'/f'{path.stem}.png';image.save(png)
    group,title=LABELS[path.stem];blob=png.read_bytes()
    pages.append(dict(id=path.stem,title=title,group=group,path='png/'+png.name,sha256=hashlib.sha256(blob).hexdigest(),src='data:image/png;base64,'+base64.b64encode(blob).decode()))
assert len(pages)==len(LABELS)==47
(OUT/'manifest.json').write_text(json.dumps([{k:v for k,v in p.items() if k!='src'} for p in pages],ensure_ascii=False,indent=2),encoding='utf8')
selected=['02-signal-check','04-band-scan','07-transmitter-check','09-signal-generator','11-filter-test','12-settings']
overview=Image.new('RGB',(960,1056),(13,13,13))
for i,key in enumerate(selected):
    x=i%2*480;y=i//2*352
    ImageDraw.Draw(overview).text((x+12,y+5),LABELS[key][1],font=font,fill=(255,160,0))
    overview.paste(Image.open(OUT/'png'/f'{key}.png'),(x,y+32))
overview.save(OUT/'主要功能预览.png')
overview=Image.new('RGB',(960,((len(pages)+2)//3)*240),(13,13,13))
for i,p in enumerate(pages):
    x=i%3*320;y=i//3*240
    ImageDraw.Draw(overview).text((x+8,y+3),p['title'],font=small,fill=(255,160,0))
    overview.paste(Image.open(OUT/p['path']).resize((320,213),Image.Resampling.LANCZOS),(x,y+26))
overview.save(OUT/'全部界面缩略总览.png')
sample=Image.open(OUT/'png/17-small-type-specimen.png')
detail=Image.new('RGB',(1440,660),(13,13,13));ImageDraw.Draw(detail).text((12,8),'最小号字原生 13px · 下方为实际像素的最近邻 3 倍放大',font=font,fill=(255,160,0))
detail.paste(sample.crop((0,35,480,220)).resize((1440,555),Image.Resampling.NEAREST),(0,48))
detail.save(OUT/'最小字号像素放大.png')
template=r'''<!doctype html><html lang="zh-CN"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>EasySA 中文界面预览 · 47页</title>
<style>
*{box-sizing:border-box}body{margin:0;background:#111214;color:#eee;font:15px/1.6 system-ui,"Microsoft YaHei",sans-serif}header{padding:26px max(20px,calc((100vw - 1480px)/2));background:#1b1b1d;border-bottom:1px solid #444}h1{font-size:25px;margin:0 0 10px}p{margin:8px 0;color:#c5c5c7}.accent{color:#ffa000}.toolbar{position:sticky;top:0;z-index:2;background:#111214ed;padding:12px 18px;border-bottom:1px solid #444;display:flex;gap:7px;flex-wrap:wrap}button,input,a.action{font:inherit;color:inherit;background:#292a2d;border:1px solid #555;border-radius:6px;padding:7px 12px;cursor:pointer;text-decoration:none}button.active{background:#ffa000;color:black;border-color:#ffa000}input{min-width:200px;flex:1}#counter{padding:12px 20px;color:#aaa}main{max-width:1500px;margin:auto;display:grid;grid-template-columns:repeat(auto-fit,minmax(min(480px,100%),480px));justify-content:center;gap:18px;padding:0 10px 35px}article{width:480px;max-width:100%;background:#202124;border:1px solid #444;border-radius:8px;overflow:hidden}article h2{font-size:16px;margin:9px 12px}article .meta{font-size:12px;color:#aaa;margin:0 12px 9px}article img{display:block;width:480px;height:auto;max-width:100%;cursor:zoom-in}#viewer{display:none;position:fixed;inset:0;z-index:10;background:#080808f5;padding:16px;flex-direction:column;gap:12px}#viewer.open{display:flex}.controls{display:flex;align-items:center;gap:8px;flex-wrap:wrap}#vtitle{font-size:18px;flex:1;margin-right:12px}.viewport{flex:1;overflow:auto;display:grid;place-items:start center;border:1px solid #555;background:#000}.viewport img{max-width:none;display:block;flex-shrink:0}.hint{font-size:13px;color:#aaa}footer{text-align:center;padding:24px;color:#aaa}
</style><header><h1>EasySA 中文界面预览 <span class="accent">47 页</span></h1><p>最小号 13px，顶栏 14px，按钮 16px。中文、数字、英文和标点按目标字号原生栅格化，采用灰度抗锯齿。</p><p>每张原图为 480×320，由固件同一套绘制代码生成。测量数值和曲线为模拟数据，候选显示方案尚未刷入；字库容量和真机刷新验证仍待完成。</p><p>点击任意图片查看 1× / 2× / 4×。放大使用最近邻，便于看清每个像素。硬件 DFU 引导程序不属于应用界面，未伪造其画面。</p></header><div class="toolbar" id="filters"><input id="search" placeholder="搜索页面名称或类别" aria-label="搜索页面"></div><div id="counter"></div><main id="grid"></main><footer>全部原图均内嵌，可离线查看。缩略图可能因浏览器缩放而改变观感，请以查看器中的原图和像素放大为准。</footer><div id="viewer" role="dialog" aria-modal="true" aria-label="界面原图"><div class="controls"><strong id="vtitle"></strong><button id="prev">上一张</button><button id="next">下一张</button><button data-zoom="1">1×</button><button data-zoom="2">2×</button><button data-zoom="4">4×</button><a class="action" id="save">保存原图</a><button id="close">关闭</button></div><div class="hint">Esc 关闭，左右方向键切换。图像尺寸按目标屏幕 480×320 计算。</div><div class="viewport"><img id="full" alt=""></div></div>
<script>const pages=__PAGES__;let category='全部',shown=pages.map((_,i)=>i),current=0,zoom=1;const grid=document.getElementById('grid'),viewer=document.getElementById('viewer');const groups=['全部',...new Set(pages.map(p=>p.group))];for(const g of groups){const b=document.createElement('button');b.textContent=g;b.classList.toggle('active',g===category);b.onclick=()=>{category=g;document.querySelectorAll('#filters button').forEach(x=>x.classList.toggle('active',x===b));render()};document.getElementById('filters').append(b)}function render(){const q=document.getElementById('search').value.trim().toLowerCase();shown=pages.map((p,i)=>i).filter(i=>(category==='全部'||pages[i].group===category)&&(!q||(pages[i].title+pages[i].group+pages[i].id).toLowerCase().includes(q)));grid.replaceChildren();for(const i of shown){const p=pages[i],card=document.createElement('article'),h=document.createElement('h2'),m=document.createElement('div'),img=document.createElement('img');h.textContent=p.title;m.className='meta';m.textContent=p.group+' · 480×320 · '+p.id;img.src=p.src;img.alt=p.title;img.loading='lazy';img.onclick=()=>openPage(i);card.append(h,m,img);grid.append(card)}document.getElementById('counter').textContent='当前显示 '+shown.length+' / '+pages.length+' 张'}function openPage(i){current=i;const p=pages[i],im=document.getElementById('full');im.src=p.src;im.alt=p.title;document.getElementById('vtitle').textContent=p.title;const a=document.getElementById('save');a.href=p.src;a.download=p.id+'.png';viewer.classList.add('open');setZoom(zoom)}function setZoom(n){zoom=n;const im=document.getElementById('full');im.style.width=480*n+'px';im.style.height=320*n+'px';im.style.imageRendering=n===1?'auto':'pixelated';document.querySelectorAll('[data-zoom]').forEach(x=>x.classList.toggle('active',+x.dataset.zoom===n))}function move(d){const j=shown.indexOf(current);openPage(shown[(j+d+shown.length)%shown.length])}document.getElementById('search').oninput=render;document.getElementById('prev').onclick=()=>move(-1);document.getElementById('next').onclick=()=>move(1);document.getElementById('close').onclick=()=>viewer.classList.remove('open');document.querySelectorAll('[data-zoom]').forEach(b=>b.onclick=()=>setZoom(+b.dataset.zoom));document.addEventListener('keydown',e=>{if(!viewer.classList.contains('open'))return;if(e.key==='Escape')viewer.classList.remove('open');if(e.key==='ArrowLeft')move(-1);if(e.key==='ArrowRight')move(1)});render();</script></html>'''
data=json.dumps(pages,ensure_ascii=False,separators=(',',':'))
(OUT/'全部界面预览.html').write_text(template.replace('__PAGES__',data),encoding='utf8')
(OUT/'work/gallery-script.js').write_text(template.split('<script>')[1].split('</script>')[0].replace('__PAGES__',data),encoding='utf8')
readme='EasySA 中文界面预览，共47张。\n打开“全部界面预览.html”可离线筛选、放大并保存原图。png目录保留480×320原始图片。\n数值与曲线均为模拟数据。ZH4已在ZS406 V0.4.6实机验证；预览本身不代表射频精度验证。\n字体为Source Han Sans SC，SIL OFL 1.1，原许可证随附。\n'
(OUT/'说明.txt').write_text(readme,encoding='utf8')
with zipfile.ZipFile(OUT/'EasySA-中文界面预览-47页.zip','w',zipfile.ZIP_DEFLATED) as z:
    for name in ['全部界面预览.html','主要功能预览.png','全部界面缩略总览.png','最小字号像素放大.png','说明.txt','manifest.json']:
        z.write(OUT/name,name)
    for p in pages:z.write(OUT/p['path'],p['path'])
    z.write(ROOT/'ez/SourceHanSans-LICENSE.txt','SourceHanSans-LICENSE.txt')
print('Created',len(pages),'native PNGs, self-contained gallery and ZIP.')
