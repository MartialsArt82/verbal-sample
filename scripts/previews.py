#!/usr/bin/env python3
"""Convert screenshots from the actual native screen callback; no mockup UI."""
from pathlib import Path
from PIL import Image, ImageOps, ImageDraw
root = Path(__file__).resolve().parents[1]
images=[]
names=['input','tracking','scale','key','oscillator-1','oscillator-2','tone-and-tune','envelope','mixer']
for i,name in enumerate(names,1):
    p=root/'preview'/f'page-{i}.ppm'
    im=Image.open(p).convert('RGB')
    im.save(root/'preview'/f'{i:02}-{name}.png')
    images.append(im.resize((640,436),Image.Resampling.NEAREST))
    p.unlink()
canvas=Image.new('RGB',(640*3,466*3),'#25282d')
d=ImageDraw.Draw(canvas)
for i,im in enumerate(images):
    x=(i%3)*640;y=(i//3)*466
    canvas.paste(im,(x,y+24));d.text((x+10,y+6),f'{i+1}. {names[i].upper()}',fill='white')
canvas.save(root/'preview'/'all-pages.png')
