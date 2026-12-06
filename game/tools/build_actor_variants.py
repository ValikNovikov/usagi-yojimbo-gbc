#!/usr/bin/env python3
"""Recover C64 actor graphics set selected by $2738/$3A.

$4A9E reads the actor variant flag; $45A9 adds $7E to the frame ID
and switches the compressed-piece pointer tables from $1800/$1A00 to
$1900/$1B00. Decode the same 207 frame records (126 normal, 81 alternate)
from the supplied original RAM. First validate the existing 126 GBC
frames byte for byte before generating any additional data.
"""
from pathlib import Path
import re
import argparse
from functools import lru_cache

ROOT = Path(__file__).resolve().parent.parent
NORMAL, ALTERNATE = 126, 81
TOTAL = NORMAL + ALTERNATE
PIECE_TABLES = ((0x0F00, 0x0FCF, 0x109E),
                (0x116D, 0x123C, 0x130B),
                (0x13DA, 0x14A9, 0x1578))
# Exact vertical sampling recovered by comparing all 126 existing frames.
# The last row of the 48-line GBC canvas is transparent.
Y_SAMPLE = (0,2,3,4,5,7,8,10,11,12,14,15,16,18,19,20,21,23,24,25,
            27,28,29,31,32,33,35,36,38,39,40,42,43,44,46,47,48,50,
            51,52,54,55,56,58,59,60,62)
RAM = (ROOT / 'reference/original-ram.bin').read_bytes()
assert len(RAM) == 65536

@lru_cache(None)
def piece(variant, ident):
    ptr = RAM[0x1800 + 256*variant + ident] | RAM[0x1A00 + 256*variant + ident] << 8
    data = bytearray()
    while len(data) < 63:
        n = RAM[ptr]; ptr += 1
        assert n and (n & 127), (variant, ident, ptr)
        if n & 128:
            data.extend([RAM[ptr]] * (n & 127)); ptr += 1
        else:
            data.extend(RAM[ptr:ptr+n]); ptr += n
        assert len(data) <= 63, (variant, ident, len(data))
    return tuple((v >> shift) & 3 for v in data for shift in (6,4,2,0))


def source_frame(key, extra=False):
    variant = int(key >= NORMAL)
    cols = 3 if extra else 2
    width = cols*12
    pixels = [[0]*width for _ in range(63)]
    for row, tables in enumerate(PIECE_TABLES):
        for col, table in enumerate(tables[:cols]):
            p = piece(variant, RAM[table + key])
            for y in range(21):
                pixels[row*21+y][col*12:(col+1)*12] = p[y*12:(y+1)*12]
    return pixels


def scale_frame(source):
    width = len(source[0])*4//3
    # Nearest-neighbour horizontal sampling, as in the original GBC assets.
    return [[source[y][(2*x+1)*3//8] for x in range(width)] for y in Y_SAMPLE] + [[0]*width]


def sprite_bytes(pixels):
    width = len(pixels[0]); assert len(pixels)==48 and width%8==0
    out = bytearray()
    for row in range(0,48,16):
        for col in range(0,width,8):
            for y in range(row,row+16):
                low=high=0
                for q in pixels[y][col:col+8]:
                    low=(low<<1)|(q&1); high=(high<<1)|(q>>1)
                out.extend((low,high))
    return bytes(out)


def portrait(key, pixels):
    """Fit the upper silhouette in a 16x24 tile canvas, not a hard crop.
    Dedicated Usagi portraits (normal keys 33..36) use the entire image.
    Other portraits are an adaptation of the existing actor's upper pose.
    CGB palette 1: 0 accent, 1 background, 2 black, 3 white.
    """
    occupied=[(x,y) for y,row in enumerate(pixels) for x,v in enumerate(row) if v]
    if not occupied: return bytes(96),0
    y0=min(y for x,y in occupied); y1=max(y for x,y in occupied)+1
    if not 33<=key<=36:
        # Preserve ears, head, and upper body of standing sprites. Keep
        # short/crouching sprites intact instead of cutting off their heads.
        y1=min(y1,y0+max(19,((y1-y0)*3+3)//4))
    xs=[x for x,y in occupied if y<y1]
    x0,x1=min(xs),max(xs)+1
    w,h=x1-x0,y1-y0
    # Aspect-preserving fit into a 14x22 interior, with a one-pixel margin.
    if w*22>h*14: dw,dh=14,max(1,(h*14+w//2)//w)
    else: dw,dh=max(1,(w*22+h//2)//h),22
    left,top=(16-dw)//2,(24-dh)//2
    canvas=[[1]*16 for _ in range(24)]
    palette=(1,3,0,2) if not 33<=key<=36 else (1,3,1,2)
    for y in range(dh):
        sy=y0+min(h-1,((2*y+1)*h)//(2*dh))
        for x in range(dw):
            sx=x0+min(w-1,((2*x+1)*w)//(2*dw))
            canvas[top+y][left+x]=palette[pixels[sy][sx]]
    out=bytearray()
    for row in range(0,24,8):
        for col in range(0,16,8):
            for y in range(row,row+8):
                low=high=0
                for q in canvas[y][col:col+8]:
                    low=(low<<1)|(q&1);high=(high<<1)|(q>>1)
                out.extend((low,high))
    return bytes(out),1


def read_blob(i):
    s=(ROOT/f'area_banks/graphics_{i}.c').read_text()
    return bytes(map(int,re.findall(r'\d+',s.split('[]={',1)[1].split('}',1)[0])))


def lines(data, width=32):
    return ''.join(','.join(str(v) for v in data[i:i+width])+',\n' for i in range(0,len(data),width))


def write(path,text,check):
    if check:
        assert path.read_text()==text, f'Stale generated file: {path.name}'
    else: path.write_text(text)


def main():
    parser=argparse.ArgumentParser();parser.add_argument('--check',action='store_true');args=parser.parse_args()
    frames=[]; extras=[]; extra_index=[]; portraits=[]; present=[]
    for key in range(TOTAL):
        full=scale_frame(source_frame(key,extra=True))
        main=[row[:32] for row in full]
        frames.append(sprite_bytes(main))
        extension=[row[32:] for row in full]
        if any(any(row) for row in extension):
            extra_index.append(len(extras));extras.append(sprite_bytes(extension))
        else: extra_index.append(255)
        p,ok=portrait(key,full if key>=NORMAL and not any(any(row) for row in main) else main)
        portraits.append(p);present.append(ok)
    old=b''.join(read_blob(i) for i in range(3))
    assert len(old)==NORMAL*384
    for k in range(NORMAL):
        assert frames[k]==old[k*384:(k+1)*384], f'Normal frame {k} does not match existing asset'
    print('126 original normal GBC frames match recovered C64 tables byte for byte')
    for i,bank in [(3,51),(4,52)]:
        data=b''.join(frames[i*42:min(TOTAL,(i+1)*42)])
        write(ROOT/f'area_banks/graphics_{i}.c',f'/* Generated by tools/build_actor_variants.py. */\n#include <stdint.h>\n#ifdef USAGI_GBC\n#pragma bank {bank}\n#endif\nconst uint8_t graphics_blob_{i}[]={{\n'+lines(data)+'};\n',args.check)
    assert len(extras)<=84
    write(ROOT/'area_banks/graphics_extra.c','/* Generated third-column sprite data. */\n#include <stdint.h>\n#ifdef USAGI_GBC\n#pragma bank 55\n#endif\nconst uint8_t graphics_extra_blob[]={\n'+lines(b''.join(extras))+'};\n#include "../sprite_cell_tags.h"\n',args.check)
    write(ROOT/'actor_extra_data.h','/* Generated third-column frame index. */\n#define ACTOR_EXTRA_COUNT '+str(len(extras))+'u\n#ifndef ACTOR_EXTRA_COUNT_ONLY\nstatic const uint8_t actor_extra_index[]={\n'+lines(extra_index)+'};\n#endif\n',args.check)
    # Encode exact cell equivalence at each of the twelve VRAM positions.
    # Zero is transparent and never replaces a resident cell.
    tags = [{bytes(32): 0} for _ in range(12)]
    rows = []
    for frame in frames:
        row = []
        for i, identities in enumerate(tags):
            cell = frame[i*32:(i+1)*32]
            row.append(identities.setdefault(cell, len(identities)))
        rows.append('    {' + ','.join(map(str, row)) + '},\n')
    write(ROOT/'sprite_cell_tags.h',
          '/* Generated exact OBJ cell identities. */\n'
          'const uint8_t sprite_cell_tags[][12]={\n'+''.join(rows)+'};\n',
          args.check)
    for tag,lo,hi in [('normal',0,NORMAL),('alternate',NORMAL,TOTAL)]:
        text='/* Generated speaker portrait tiles (2 x 3). */\nstatic const uint8_t portrait_present[]={\n'+lines(present[lo:hi])+'};\nstatic const uint8_t portrait_tiles[][96]={\n'
        text+=''.join('{\n'+lines(v)+'},\n' for v in portraits[lo:hi])+'};\n'
        write(ROOT/f'portrait_{tag}_data.h',text,args.check)
    # Used by a host differential test executing the original RLE routine.
    records=bytes(v for (variant,ident),p in sorted(piece_records().items()) for v in (variant,ident,*p))
    fixture=ROOT/'reference/actor-variant-pieces.bin'
    if args.check: assert fixture.read_bytes()==records
    else: fixture.write_bytes(records)
    print(f'{ALTERNATE} alternate frames, {len(extras)} nonempty extension frames, {sum(present)} nonempty portraits, {len(records)//65} compressed pieces')


def piece_records():
    records={}
    for key in range(TOTAL):
        variant=int(key>=NORMAL)
        for row in PIECE_TABLES:
            for table in row:
                ident=RAM[table+key]
                p=piece(variant,ident)
                records[variant,ident]=bytes(sum(p[i+j]<<(6-2*j) for j in range(4)) for i in range(0,252,4))
    return records

if __name__=='__main__': main()
