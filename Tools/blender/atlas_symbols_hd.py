"""Native Cycles portraits for the Life, Story, Food, Trade, Core and Young menus.

python Tools/blender_gate.py -- --python-exit-code 1 --python Tools/blender/atlas_symbols_hd.py -- --gpu --resume
Keep Ahead/V6/{forge-trade-icons,life-icons}/Tools with the Blender kit when rebuilding.
"""
import argparse
from collections import Counter
from importlib import import_module
import os
from pathlib import Path
import sys

sys.dont_write_bytecode = True
HERE = Path(__file__).resolve().parent
os.environ['GLOAM_ICON_KIT'] = str(HERE)
sys.path.insert(0, str(HERE))
import vigil_symbols_hd as hd

EXPECTED = {'Core':7, 'Story':20, 'Trade':6, 'Food':24, 'Friend':1, 'Life':113}


def atlas_symbols():
    # Load the original hand-modelled scenes. The forge module clears the icon
    # registry on import so its scenes have to be defined before the Life set.
    root = hd.ROOT / 'Ahead' / 'V6'
    for source, books in (
        ('forge-trade-icons', ('icons6_forge', 'icons6_food')),
        ('life-icons', ('life_tales', 'life_habits', 'life_marks', 'life_scars', 'life_vows')),
    ):
        path = root / source / 'Tools'
        if not path.is_dir():
            raise FileNotFoundError(path)
        sys.path.insert(0, str(path))
        for book in books:
            import_module(book)

    # CoreIcon() routes these two through their regional drops (aurora_parts_hd).
    # Journal friends have their own earlier rig. The Young collar is the only
    # Friend icon from this set. Keep camera, pose and material recipes intact.
    shots = {}
    for name, recipe in hd.C.ICONS.items():
        family = name.partition('_')[0]
        if family not in EXPECTED or name in ('Core_StairSalt', 'Core_Heartroot'):
            continue
        if family == 'Friend' and name != 'Friend_Young':
            continue
        shots['T_Icon_' + name] = recipe
    counts = Counter(name.split('_', 3)[2] for name in shots)
    assert counts == EXPECTED, counts
    registry = hd.ROOT / 'Content' / 'Icons'
    active = {path.stem for family in EXPECTED if family != 'Friend'
              for path in registry.glob(f'T_Icon_{family}_*.uasset')}
    if active:
        active.add('T_Icon_Friend_Young')
        assert set(shots) == active, sorted(set(shots) ^ active)
    print('ATLAS SYMBOLS', dict(counts), flush=True)
    hd.C.ICONS.clear()
    hd.C.ICONS.update(shots)
    return dict.fromkeys(shots)


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('--gpu', action='store_true')
    cli.add_argument('--resume', action='store_true')
    cli.add_argument('--samples', type=int, default=20)
    cli.add_argument('--only')
    cli.add_argument('--range', type=int, nargs=2)
    cli.add_argument('--manifest', default='atlas_symbols_hd')
    cli.set_defaults(catalog=False, group='atlas_symbols')
    opts = cli.parse_args(sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else [])
    jobs = atlas_symbols()
    hd.stock = lambda group: jobs
    hd.main(opts)
