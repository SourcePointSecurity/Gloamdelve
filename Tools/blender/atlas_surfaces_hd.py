"""Author six shared ground, weather and fracture maps from the game's analytic generators.

Run python Tools/blender/atlas_surfaces_hd.py from the project root with NumPy.
The four-channel maps are linear shader inputs. Crack normals use Unreal's +V down.
No source textures, Blender installation, paint tool or UE process are needed.
"""
from pathlib import Path
import json
import shutil
import sys
import time
import numpy as np

sys.dont_write_bytecode = True
import kit_textures as kit
from kit_cracks import crack_maps

ROOT = Path(__file__).resolve().parents[2]
ART = ROOT / 'Art'
SAVE = ROOT / 'Saved'
SIZE = 2048
STAGE = SAVE / 'SurfaceStage'
ARCHIVE = SAVE / 'BeforeVigil' / 'SmallSurfaces'
KEY = 'atlas_surfaces_hd'


def tile_check(data, across, channels, limit):
    size = SIZE // across
    tiles = data[...,list(channels)].reshape(across,size,across,size,len(channels)).transpose(0,2,1,3,4)
    border = max(np.max(tiles[:,:,[0,-1]]),np.max(tiles[:,:,:,[0,-1]]))
    coverage = np.mean(tiles.max(axis=4) > .03,axis=(2,3))
    if border > limit or coverage.min() < .001:
        raise ValueError(f'Bad tile edge {border} or blank tile {coverage}')
    return {'tiles':across**2, 'edge':float(border), 'coverage':np.round(coverage,5).tolist()}


def check(name, pixels):
    expected = 3 if 'Crack' in name else 4
    if pixels.shape != (SIZE, SIZE, expected) or not np.isfinite(pixels).all():
        raise ValueError(f'Bad output {name} {pixels.shape}')
    if pixels.min() < -1e-5 or pixels.max() > 1.00001:
        raise ValueError(f'{name} channel out of range {pixels.min()}..{pixels.max()}')
    report = {'dimensions':list(pixels.shape),'mean':[round(float(pixels[...,i].mean()),6) for i in range(expected)]}
    if name.endswith('Marks'):
        report.update(tile_check(pixels,4,(0,1,2,3),.02))
    elif name.endswith('Crack_M'):
        report.update(tile_check(pixels,2,(0,2),.001))
    elif name.endswith('Crack_N'):
        normals = pixels * 2 - 1
        error = float(np.abs((normals**2).sum(axis=-1)-1).max())
        if error > 1e-5 or normals[...,2].min() <= 0 or np.abs(normals[...,0]).max() < .2:
            raise ValueError(f'Fracture normals invalid {error}')
        report['max_squared_length_error'] = error
    else:
        # A periodic edge should vary by approximately the same amount as any other step.
        seam = []
        for axis in (0,1):
            jump = np.abs(np.take(pixels,0,axis=axis)-np.take(pixels,-1,axis=axis)).mean()
            typical = np.abs(np.diff(pixels,axis=axis)).mean()
            seam.append(round(float(jump / max(typical,1e-7)),4))
        report['seam_to_typical_step'] = seam
        if max(seam)>4 or min(float(pixels[...,i].std()) for i in range(4)) < .003:
            raise ValueError(f'{name} seam or missing channel {report}')
        if not name.endswith('Macro'):
            if np.max(np.sum((pixels[...,:2]*2-1)**2,axis=-1)) > 1.00001:
                raise ValueError(f'Inconsistent tangent normal {name}')
    return report


def main():
    STAGE.mkdir(parents=True,exist_ok=True)
    ARCHIVE.mkdir(parents=True,exist_ok=True)
    results = {}
    start = time.perf_counter()
    def save(name,values):
        output = ART / ('Export4/Shards' if 'Crack' in name else 'Textures2K') / (name+'.png')
        result = check(name,values)
        result['source'] = output.relative_to(ROOT).as_posix()
        kit.write_png(str(STAGE / output.name),values)
        results[name] = result
        print('ATLAS SURFACE',name,round(time.perf_counter()-start,1),'s',result,flush=True)

    # The 2K Fourier synthesis keeps the low frequencies of the original set.
    # The 96 and 60 cm relief samples are differentiated at 2K in world units.
    kit.N = SIZE
    for name,proc in [('Macro',kit.macro),('Soil',kit.soil),('Grain',kit.grain)]:
        save('T_Gloam'+name,proc())

    # Marks include narrow strokes. Integrate 4 analytic samples per pixel in
    # linear mask space, independent of Unreal's later mipmap filtering.
    kit.N = SIZE * 2
    marks = kit.marks().reshape(SIZE,2,SIZE,2,4).mean(axis=(1,3))
    kit.N = SIZE
    save('T_GloamMarks',marks)
    del marks

    masks,normals = crack_maps(SIZE)
    save('T_GloamCrack_M',masks[...,:3])
    save('T_GloamCrack_N',normals[...,:3])

    # Publish only when the entire set passes numerical checks.
    for name,row in results.items():
        output = ROOT / row['source']
        output.parent.mkdir(parents=True,exist_ok=True)
        if output.exists() and not (ARCHIVE / output.name).exists():
            shutil.copy2(output,ARCHIVE / output.name)
        (STAGE / output.name).replace(output)
    (SAVE / (KEY+'.json')).write_text(json.dumps(results,indent=2),encoding='utf-8')
    (SAVE / (KEY+'.txt')).write_text('\n'.join(results)+'\n',encoding='utf-8')
    print('ATLAS SURFACES READY',len(results),round(time.perf_counter()-start,1),'s',flush=True)


if __name__ == '__main__':
    main()
