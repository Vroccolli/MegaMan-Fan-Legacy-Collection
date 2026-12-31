from pathlib import Path
import zlib,struct
from PIL import Image
for i in range(15):
 p=Path(str(i)+'.png')
 im=Image.open(p).convert("RGBA")
 print(p.name,im.size)
 if isinstance(i,int):
  assert im.size==(1280,720)
  print('star',min(y for y in range(260,440) if im.getpixel((293,y))[:3]==(86,133,170)))
 (Path('romfs')/(p.stem+'.bin')).write_bytes(struct.pack('<II',*im.size)+zlib.compress(im.tobytes(),4))
