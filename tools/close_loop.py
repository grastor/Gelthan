#!/usr/bin/env python3
"""Reassemble an existing 352x352, 12-frame transparent GIF as a 13-frame closed loop.
Retains all visible pixel colours (no re-drawing, interpolation or scaling).
Usage: python3 tools/close_loop.py input.gif assets/idle.gif --kind idle
"""
import argparse
from pathlib import Path
from PIL import Image

KINDS={'working':140,'done':140,'talking':140,'listening':140,'idle':200,'bored':200}

def pixels(im):
    return im.get_flattened_data() if hasattr(im,'get_flattened_data') else im.getdata()

def indexed(frame):
    colours={}; data=bytearray()
    for r,g,b,a in pixels(frame):
        if a==0: data.append(255); continue
        if a!=255: raise ValueError('GIF needs fully transparent/opaque pixels.')
        rgb=(r,g,b)
        if rgb not in colours:
            if len(colours)>=255: raise ValueError('More than 255 opaque colours in one frame.')
            colours[rgb]=len(colours)
        data.append(colours[rgb])
    palette=[v for rgb in colours for v in rgb]+[0]*((256-len(colours))*3)
    im=Image.frombytes('P',frame.size,bytes(data))
    im.putpalette(palette); im.info['transparency']=255
    return im

def visual_bytes(im):
    b=bytearray(im.convert('RGBA').tobytes())
    for i in range(0,len(b),4):
        if not b[i+3]: b[i:i+3]=b'\0\0\0'
    return bytes(b)

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('input',type=Path);parser.add_argument('output',type=Path)
    parser.add_argument('--kind',choices=KINDS,required=True)
    parser.add_argument('--mode',choices=('full','return'),help='full = all 12 original poses, then first; return = 0..6..0')
    args=parser.parse_args()
    if args.input.resolve()==args.output.resolve():parser.error('Use different input and output paths; keep the original.')
    with Image.open(args.input) as im:
        if im.size!=(352,352) or im.n_frames!=12:parser.error('Expected 352 × 352 px and exactly 12 source frames.')
        original=[]
        for i in range(im.n_frames):
            im.seek(i);original.append(im.convert('RGBA'))
    mode=args.mode or ('full' if args.kind=='working' else 'return')
    order=list(range(12))+[0] if mode=='full' else list(range(7))+list(range(5,-1,-1))
    seq=[original[i] for i in order]
    frames=[indexed(f) for f in seq]
    duration=KINDS[args.kind]
    args.output.parent.mkdir(parents=True,exist_ok=True)
    frames[0].save(args.output,save_all=True,append_images=frames[1:],duration=duration,loop=0,transparency=255,disposal=2,optimize=False,include_color_table=True)
    with Image.open(args.output) as im:
        assert im.n_frames==13, 'GIF encoder merged identical consecutive poses; use distinct intermediate poses.'
        for i,f in enumerate(seq):
            im.seek(i);assert visual_bytes(im)==visual_bytes(f),f'Visible pixel mismatch at {i}'
        im.seek(0);first=im.convert('RGBA').tobytes()
        im.seek(12);assert im.convert('RGBA').tobytes()==first
    print(f'{args.output}: 13 frames, {duration} ms each, exact identical endpoints')

if __name__=='__main__': main()
