"""All 72 regional material icons at 1152 px, using the project's two Blender icon rigs.
python Tools/blender_gate.py -- --python-exit-code 1 --python Tools/blender/aurora_parts_hd.py -- --gpu --resume
"""
from pathlib import Path
from functools import partial
import argparse
import re
import sys

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parent))
import vigil_symbols_hd as hd
import vigil_coast as west
import vigil_sconces as east
import aurora_landmarks as outer


def atlas_parts():
    # Match the runtime registry, keeping the original lens and composition.
    source = (hd.ROOT/'Source/Gloamdelve/Rules/GloamParts.cpp').read_text(encoding='utf-8-sig')
    parts = re.findall(r'EGloamPart::(\w+),\s+GloamParts::EGroup::Region,\s+EGloamBiome::\w+', source)
    assert len(parts) == len(set(parts)) == 72
    prefix = 'T_Icon_Part_'
    old = hd.stock('part4')
    jobs = {prefix+key:old[prefix+key] for key in parts[:11]}
    for keys,builder,angles in [
        (west.parts, west.keepsake, (24,16,24)),
        (east.KEEPSAKES, east.keepsake, (24,16,24)),
        ([line.split()[1] for line in outer.PORTS], outer.keepsake, (21,15,18)),
    ]:
        for i,key in enumerate(keys):
            jobs[prefix+key] = (partial(builder,i=i), *angles, 'Brass')
    assert list(jobs) == [prefix+key for key in parts]
    return jobs


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('--gpu', action='store_true')
    cli.add_argument('--resume', action='store_true')
    cli.add_argument('--samples', type=int, default=20)
    cli.add_argument('--only')
    cli.add_argument('--manifest', default='atlas_parts_hd')
    cli.set_defaults(catalog=False, group='atlas_parts', range=None)
    opts = cli.parse_args(sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else [])
    # Register just these jobs with the shared verification, backup and manifest pipeline.
    jobs = atlas_parts()
    hd.stock = lambda group: jobs
    hd.main(opts)
