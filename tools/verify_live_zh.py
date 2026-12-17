"""Read-only screen capture helpers and receive-mode UI verification for the bench."""
import json, time, sys
from pathlib import Path
import serial
from PIL import Image
sys.path.insert(0,str(Path(__file__).resolve().parent/'screen'))
from easysa_screen_capture import TinySA

class Bench:
    def __init__(self, output):
        self.output=Path(output);self.serial=serial.Serial('COM19',115200,timeout=3)
    def command(self, text):
        self.serial.reset_input_buffer();self.serial.write(text.encode()+b'\r')
        return self.serial.read_until(b'ch> ').decode(errors='replace')
    def capture(self, name=None):
        self.serial.reset_input_buffer();t=time.perf_counter();self.serial.write(b'capture\r')
        self.serial.read_until(b'\n');data=self.serial.read(1);delay=time.perf_counter()-t
        while len(data)<307200:
            more=self.serial.read(min(8192,307200-len(data)))
            if not more:raise TimeoutError(f'capture only {len(data)} bytes')
            data+=more
        self.serial.read_until(b'ch> ')
        if name:Image.frombytes('RGB',(480,320),TinySA.rgb_of_raw(data)).save(self.output/name)
        return dict(first_pixel_seconds=delay,total_seconds=time.perf_counter()-t,bytes=len(data))
    def touch(self,x,y):
        self.command(f'touch {x} {y}');time.sleep(.05);self.command('release')

if __name__=='__main__':
    b=Bench(sys.argv[1]);log={c:b.command(c) for c in ['version','info','threads']}
    (b.output/'installed-device.json').write_text(json.dumps(log,indent=2),encoding='utf8')
    print(log['version']);print('Initial capture',b.capture('01-main-real.png'))
    results=[]
    for c in ['jog down','jog up','jog down','jog up']:
        b.command(c);results.append(dict(command=c,**b.capture()))
    (b.output/'refresh-benchmark.json').write_text(json.dumps(results,indent=2))
    print('BENCHMARK',results)
    b.command('jog press');print('SIGNAL',b.capture('02-signal-real.png'))
    b.serial.close()
