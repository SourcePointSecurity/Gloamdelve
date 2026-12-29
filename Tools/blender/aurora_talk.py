"""Native Cycles renders of the dialogue plates. Use the existing V6 sculpts,
lamps, poses, colour grade and clipped corners, with the local project files.

python Tools/blender_gate.py --limit 3600 -- --python-exit-code 7 -P Tools/blender/aurora_talk.py -- --gpu --resume
python Tools/blender/aurora_talk.py --finish
Both commands accept --only Orla,Village for a subset. No write into Ahead.
"""
import argparse
import hashlib
import json
import os
from pathlib import Path
import shutil
import struct
import sys
import time

sys.dont_write_bytecode = True
HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
KIT = ROOT/'Ahead/V6/portraits/Tools'
OUT = ROOT/'Art/Export'
SAVE = ROOT/'Saved'
WORK = SAVE/'SymbolStage/aurora_talk'
OLD = SAVE/'BeforeVigil/SmallIcons'
SIZE = (1152, 1536)
sys.path[:0] = [str(HERE),str(KIT)]


def complete(p):
    if not p.is_file() or p.stat().st_size < 100000:
        return False
    with p.open('rb') as f:
        b = f.read(33)
        if not (b.startswith(b'\x89PNG') and struct.unpack('>II',b[16:24]) == SIZE):
            return False
        f.seek(-8,2)
        return f.read(4) == b'IEND'


def render(names, opt):
    import bpy
    import kit_people as people
    import aurora_render as stage
    import portraits_shoot as rig
    import portraits_table as table
    import art4b_harbour_core as harbour
    import art4b_harbour_things as things
    import random
    import zlib

    rig.GAME = str(ROOT)
    rig.EXPORT = str(OUT)
    rig.FRIENDS = str(ROOT/'Art/Export5/Companions')
    rig.PICTURES = str(ROOT/'Art/Textures2K')
    people.WORK = str(ROOT/'Art/Bodies/Work')
    source_model = rig.thing

    def thing(name,*args,**kwargs):
        if name == 'SM_Harbour_Plant_Tideleaf':
            # Rebuild the original rich leaves, lit glands and seed heads
            # directly. The runtime's baked lightweight FBX is unnecessary.
            key = 'Plant_Tideleaf'
            draw, slot, pivot, _, look = things.PIECES[key]
            model = harbour.Piece(name+'_HD',slot,True,pivot)
            model.fine = look.get('fine',0.7)
            model.name = name
            seed = zlib.crc32(key.encode())
            model.rng,model.k.rng = random.Random(seed),random.Random(seed)
            draw(model)
            model.name = model.row['name']
            obj = model.done(14)
            for i,m in enumerate(obj.data.materials):
                obj.data.materials[i] = rig.thing_material(m.name.split('.')[0].split('_')[0])
            return obj
        model = source_model(name,*args,**kwargs)
        if model is None:
            raise FileNotFoundError(name)
        return model

    rig.thing = thing
    assert set(names) <= set(table.SHOTS)
    start = time.perf_counter()
    for i,name in enumerate(names):
        p = WORK/f'T_Talk_{name}.png'
        if opt.resume and complete(p):
            continue
        began = time.perf_counter()
        table.make(name,rig,SIZE,opt.samples)
        stage.configure(opt.gpu)
        scene = bpy.context.scene
        scene.render.image_settings.color_mode = 'RGB'
        scene.render.image_settings.compression = 18
        assert scene.render.resolution_x == SIZE[0] and scene.render.resolution_y == SIZE[1]
        target = WORK/f'raw_{name}.png'
        stage.shoot(rig,target)
        if not complete(target):
            raise RuntimeError(f'Incomplete portrait of {name}')
        os.replace(target,p)
        print('TALK',i+1,len(names),name,'seconds',round(time.perf_counter()-began,2),'total',round(time.perf_counter()-start,2),flush=True)


def finish(names):
    # Same finish as the original dialogue kit. Keep the native plate size.
    from PIL import Image, ImageStat, ImageFont, ImageDraw
    import portraits_finish as finish_v6

    OLD.mkdir(exist_ok=True,parents=True)
    card = Image.new('RGB',(8*218,((len(names)+7)//8)*307),(11,16,26))
    pen = ImageDraw.Draw(card)
    font = ImageFont.truetype('georgiab.ttf',12)
    corners = finish_v6.cut(*SIZE)
    report = {}
    digests = set()
    for i,name in enumerate(names):
        key = 'T_Talk_'+name
        p = WORK/(key+'.png')
        if not complete(p):
            raise RuntimeError(f'Missing render {p}')
        plate = finish_v6.graded(finish_v6.open8(p))
        assert plate.size == SIZE
        lum = ImageStat.Stat(plate.convert('L'))
        if lum.stddev[0] < 12 or not 18 < lum.mean[0] < 240:
            raise RuntimeError(f'Inspect exposure of {key}')
        plate.putalpha(corners)
        tmp = WORK/('plate_'+name+'.png')
        plate.save(tmp,compress_level=3)
        assert complete(tmp)
        signature = hashlib.sha256(tmp.read_bytes()).hexdigest()
        assert signature not in digests, key
        digests.add(signature)
        report[key] = dict(size=plate.size, mean=round(lum.mean[0],2), contrast=round(lum.stddev[0],2), sha256=signature)
        x,y = 4+(i%8)*218,4+(i//8)*307
        tile = plate.resize((210,280),Image.Resampling.LANCZOS)
        card.paste(tile,(x,y),tile)
        pen.text((x+2,y+283),name,font=font,fill=(244,220,168))
    tag = 'aurora_talk' if len(names) == 40 else 'aurora_talk_subset'
    card.save(SAVE/(tag+'.png'))
    for key in report:
        dest = OUT/(key+'.png')
        if dest.exists() and not (OLD/dest.name).exists():
            shutil.copy2(dest,OLD/dest.name)
        os.replace(WORK/('plate_'+key[7:]+'.png'),dest)
    (SAVE/(tag+'.json')).write_text(json.dumps(report,indent=2))
    (SAVE/(tag+'.txt')).write_text('\n'.join(report)+'\n')
    print('TALK PLATES',len(report),SIZE,str(SAVE/(tag+'.txt')))


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('--finish',action='store_true')
    cli.add_argument('--gpu',action='store_true')
    cli.add_argument('--resume',action='store_true')
    cli.add_argument('--samples',type=int,default=56)
    cli.add_argument('--only')
    opts = cli.parse_args(sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else sys.argv[1:])
    all_names = sorted(p.stem[7:] for p in (ROOT/'Content/Icons').glob('T_Talk_*.uasset'))
    assert len(all_names)==40
    requested = opts.only.split(',') if opts.only else all_names
    assert set(requested) <= set(all_names)
    WORK.mkdir(exist_ok=True,parents=True)
    if opts.finish:
        finish(requested)
    else:
        # Exercise every type of scene before the longer batch of faces.
        early = ['Harbour_Plant_Tideleaf','Orla','Letter','Village','CritterCat','TraderFolk']
        render([s for s in early if s in requested]+[s for s in requested if s not in early],opts)
