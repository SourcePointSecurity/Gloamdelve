"""Check the Atlas exports, imported content, optional lab renders and in-game tours.
Run from the project root. This only reads files. For example

python Tools/atlas_review.py --mixes Saved/ScoreLab/mixes.csv
python Tools/atlas_review.py --arrivals Saved/VigilRegions.log Saved/AuroraRegions.log --music Saved/AtlasMusic.log --stations Saved/AtlasStations.log
"""
from __future__ import annotations

from collections import defaultdict
from pathlib import Path
from argparse import ArgumentParser
import csv
import json
import math
import re
import struct


ROOT = Path(__file__).resolve().parents[1]
SRC = ROOT / 'Source' / 'Gloamdelve'


def text(path: Path) -> str:
    return path.read_text(encoding='utf-8-sig', errors='replace')


def require(ok: bool, why: str):
    if not ok:
        raise ValueError(why)


def regions() -> list[str]:
    table = text(SRC / 'GloamTypes.h').split('enum class EGloamBiome : uint8', 1)[1]
    body = table.split('{', 1)[1].split('Count UMETA', 1)[0]
    codes = [s.strip() for s in re.sub(r'//.*', '', body).split(',') if s.strip()]
    require(len(codes) == len(set(codes)) == 72, 'Region enum does not have 72 distinct entries')
    book = text(SRC / 'Rules' / 'GloamFieldBookTexts.cpp')
    signs = re.findall(r'GLOAM_REGION\((\w+),\s*\w+,\s*"([^"]+)"',book)
    require({code for code,_ in signs}==set(codes) and len({mark for _,mark in signs})==72, 'Missing or repeated regional signs')
    for table,label in [('World/GloamWaystations.cpp','tools'),('Rules/GloamHums.cpp','ambient loops')]:
        pairs = re.findall(r'\{\s*B::(\w+),\s+[UH]::(\w+),\s+[UH]::(\w+) \}',text(SRC/table))
        require([item[0] for item in pairs]==codes, f'Unexpected order of regional {label}')
        require(len({tuple(sorted((a,b))) for _,a,b in pairs if a!=b})==72, f'Duplicated regional pair of {label}')
        if label=='tools':
            from collections import Counter
            freq = Counter(item for _,a,b in pairs for item in (a,b))
            require(len(freq)==18 and set(freq.values())=={8},'Uneven placement of customary tools')
    stops = []
    for tour in ('vigil_regions', 'aurora_regions'):
        script = text(ROOT / 'Tools' / 'tours' / f'{tour}.txt')
        destinations = re.findall(r'^Gloam.Regions.Go (\w+) (\d+)$', script, flags=re.MULTILINE)
        checks = re.findall(r'^Gloam\.Regions\.Report (\w+) (\d+)$',script,flags=re.MULTILINE)
        require(destinations==checks, f'{tour} misses a destination check')
        stops.extend((code, int(level)) for code, level in destinations)
    require(stops == [(code, i*5+3) for i, code in enumerate(codes)], 'Arrival tours omit or reorder a port')
    return codes


def material_icons(codes):
    table = text(SRC / 'Rules' / 'GloamParts.cpp')
    parts = {port: item for item,port in re.findall(r'EGloamPart::(\w+),\s+GloamParts::EGroup::Region,\s+EGloamBiome::(\w+)', table)}
    icons = ['T_Icon_Part_'+parts[port] for port in codes]
    require(len(set(icons))==len(codes), 'Duplicated regional material')
    return icons


def inventory(codes: list[str]):
    meshes = text(SRC / 'GloamMeshListVigils.inl')
    pattern = r'GLOAM_MESH\((SM_\w+), (\d+), (\d+), (\d+), Base, Tube, \w+, Off\)'
    limits = {name: (int(x),int(y),int(z)) for name,x,y,z in re.findall(pattern,meshes)}
    stations = set(re.findall(r'TEXT\("(SM_Station_\w+)"\)', text(SRC / 'World' / 'GloamWaystations.cpp')))
    require(len(stations)==18, 'The tool interaction table is incomplete')
    extra = codes[codes.index('AshQuay'):]
    expected = {f'SM_{role}_{name}' for name in extra for role in ('Sconce','Vigil')} | stations
    require(expected == set(limits), f'Unexpected entries in mesh registry {sorted(expected ^ set(limits))}')
    icons = set(material_icons(codes))
    return limits, icons


def assets(limits, icons):
    missing = []
    for mesh in limits:
        for path in (ROOT/'Art'/'Export'/(mesh+'.fbx'), ROOT/'Content'/'Meshes'/(mesh+'.uasset')):
            if not path.is_file() or path.stat().st_size < 1024:
                missing.append(str(path.relative_to(ROOT)))
    for icon in icons:
        for path in (ROOT/'Art'/'Export'/(icon+'.png'), ROOT/'Content'/'Icons'/(icon+'.uasset')):
            if not path.is_file() or path.stat().st_size < 1024:
                missing.append(str(path.relative_to(ROOT)))
                continue
            if path.suffix=='.png':
                with path.open('rb') as stream:
                    head = stream.read(26)
                require(head.startswith(b'\x89PNG') and struct.unpack('>2I',head[16:24]) == (1152,1152)
                        and head[25]==6, f'Expected a native 1152 px RGBA material icon at {path}')
    require(not missing, 'Missing or empty assets\n'+'\n'.join(missing))
    print(f'{len(limits)} sculptures and instruments plus {len(icons)} material icons present in art and game')



def symbols(path, parts):
    """Check actual alpha coverage, colour and uniqueness after the Blender run."""
    from PIL import Image
    import hashlib
    import numpy as np
    counts = dict(Life=113, Story=20, Trade=6, Food=24, Core=7)
    game = ROOT / 'Content' / 'Icons'
    expected = {'T_Icon_Friend_Young'}
    for group, count in counts.items():
        names = {p.stem for p in game.glob(f'T_Icon_{group}_*.uasset')}
        require(len(names)==count, f'Expected {count} {group} entries in the game')
        expected.update(names)
    supplied = text(path).splitlines()
    require(expected==set(supplied) and len(supplied)==len(expected), 'Wrong Life/food/forge manifest')
    fingerprints = {}
    darkest = 1.
    margin = 1152
    least_aa = 1152 * 1152
    for name in sorted(parts | expected):
        with Image.open(ROOT / 'Art' / 'Export' / (name+'.png')) as pic:
            require(pic.size==(1152,1152) and pic.mode=='RGBA', 'Incorrect RGBA master '+name)
            data = np.asarray(pic)
            alpha = data[:,:,3]
            y,x = np.where(alpha>32)
            require(len(y)>0.08*alpha.size and len(y)<0.9*alpha.size, 'Unexpected picture coverage '+name)
            edge = int(min(y.min(), x.min(), 1151-x.max(), 1151-y.max()))
            margin = min(margin,edge)
            require(edge>=10, 'Near or beyond frame '+name)
            partial = np.count_nonzero((alpha>2)&(alpha<253))
            least_aa = min(least_aa,partial)
            require(partial>1000, 'Too few antialiased edge samples '+name)
            rgb = data[alpha>127,:3]
            light = sum(float(b)*w for b,w in zip(rgb.mean(axis=0),(.21,.72,.07))) / 255.
            darkest = min(darkest,light)
            require(.18 < light < .95, f'Review light on {name}, mean {light:.3f}')
            signature = hashlib.sha256(rgb.tobytes()).digest()
            require(signature not in fingerprints, f'{name} duplicates {fingerprints.get(signature)}')
            fingerprints[signature] = name
    print(f'{len(fingerprints)} distinct 1152px scenes, min. margin {margin}px, min. {least_aa} partially covered pixels, min. brightness {darkest:.3f}')
    return expected


def registry(icons, path):
    # Read ue_vigil_textures.py's asset registry, never trust source PNG sizes alone.
    entries = json.loads(text(path))
    bad = []
    for icon in sorted(icons):
        row = entries.get('/Game/Icons/'+icon, {})
        target = (row.get('width'),row.get('height'))
        cap = int(row.get('MaxTextureSize') or 0)
        if target != (1152,1152) or (cap and cap < 1152) or int(row.get('LODBias') or 0)>0:
            bad.append(f'{icon} is {target} with cap {cap} and bias {row.get("LODBias",0)}')
            continue
        for key, value in [('Filter','TF_Trilinear'),('MipGenSettings','TMGS_SimpleAverage'),('LODGroup','TEXTUREGROUP_UI')]:
            if str(row.get(key,'')).upper().replace('_','') != value.upper().replace('_',''):
                bad.append(f'{icon} {key} {row.get(key)}')
    require(not bad, 'Regional textures with missing or incompatible settings\n'+'\n'.join(bad))
    print(f'{len(icons)} installed UI icons at 1152 px with trilinear sampling and mipmaps')

    for stem in ('Macro','Grain','Soil','Marks','Crack_M','Crack_N'):
        name = 'T_Gloam'+stem
        source = ROOT / 'Art' / ('Export4/Shards' if 'Crack' in name else 'Textures2K') / (name+'.png')
        with source.open('rb') as stream:
            head = stream.read(26)
        require(head.startswith(b'\x89PNG') and struct.unpack('>II',head[16:24])==(2048,2048) and
                head[25]==(2 if 'Crack' in name else 6), f'Invalid 2K original {name}')
        row = entries.get('/Game/Textures/'+name,{})
        require((row.get('width'),row.get('height'))==(2048,2048), 'Missing or undersized surface '+name)
        require(str(row.get('SRGB','False')).lower()=='false', 'Incorrect gamma for '+name)
        require(int(row.get('LODBias') or 0)<=0 and int(row.get('MaxTextureSize') or 0) in (0,2048),
                'Resolution limited on '+name)
        for key,value in [('CompressionSettings','TC_Normalmap' if stem.endswith('_N') else 'TC_BC7'),
                          ('LODGroup','TEXTUREGROUP_WorldNormalMap' if stem.endswith('_N') else 'TEXTUREGROUP_World'),
                          ('MipGenSettings','TMGS_FromTextureGroup')]:
            require(str(row.get(key,'')).upper().replace('_','')==value.upper().replace('_',''),f'{name} {key} {row.get(key)}')
    print('Six shared 2K surface maps with the correct game texture groups and compression')



def dimensions(limits, logs: list[Path]):
    measured = {}
    pattern = r'VIGIL (SM_\w+) .*?\{x: ([0-9.]+), y: ([0-9.]+), z: ([0-9.]+)\}'
    for path in logs:
        seen = 0
        for name,x,y,z in re.findall(pattern,text(path)):
            if name not in limits:
                continue
            seen += 1
            values = (float(x),float(y),float(z))
            require(all(0 < v <= bound+0.02 for v,bound in zip(values,limits[name])),
                    f'{name} measured {values}, exceeds {limits[name]} cm')
            measured[name] = values
        require(seen > 0, f'No Atlas mesh sizes in {path}')
    print(f'{len(measured)} imported meshes fit their in-game envelopes')


def mixes(codes: list[str], paths: list[Path]):
    for path in paths:
        with path.open(encoding='utf-8-sig', newline='') as stream:
            rows = list(csv.DictReader(stream))
        require([r['Region'] for r in rows] == codes, f'Expected one row per region in {path}')
        require(len({r['Pattern'] for r in rows}) == len(rows), f'Repeated score in {path}')
        for row in rows:
            region = row['Region']
            for col in ('BedRMS','NotesRMS','PulseRMS','BossRMS'):
                rms = float(row[col])
                require(math.isfinite(rms) and rms > 0.001, f'{region} {col} silent or invalid')
            require(0.0 < float(row['Peak']) < 1.0 and float(row['Seam']) <= 1.0, f'Clipping or loop seam in {region}')
        print(f'{len(rows)} arrangements in {path}, peak {max(float(r["Peak"]) for r in rows):.4f}, max seam ratio {max(float(r["Seam"]) for r in rows):.4f}')
        # The full 48-bar mix is checked by score_lab. If the stereo listening
        # copies are also present, confirm the delivered sound survives a mono fold.
        if any(path.parent.glob('*.wav')):
            import wave
            import numpy as np
            patterns = set()
            width = []
            for code in codes:
                with wave.open(str(path.with_name(code+'.wav')),'rb') as f:
                    require(f.getnchannels()==2 and f.getsampwidth()==2, 'Not a 16-bit stereo mix at '+code)
                    data = f.readframes(f.getnframes())
                    require(len(data)==4*f.getnframes() and len(data)>16000, 'Truncated stereo mix at '+code)
                    patterns.add(data[4096:12288])
                    pcm = np.frombuffer(data,'<i2').reshape(-1,2).astype(np.float32)/32768.
                    energy = np.mean(pcm**2)
                    require(energy>.000001 and np.abs(pcm).max()<.9999, 'Clipped or silent mix at '+code)
                    side = float(np.sqrt(np.mean((pcm[:,1]-pcm[:,0])**2)/(4*energy)))
                    require(.01<side<.85, f'Missing stereo or a weak mono signal in {code} ({side:.3f})')
                    width.append(side)
            require(len(patterns)==len(codes), 'Repeated stereo intro')
            print(f'{len(patterns)} distinct stereo files, side-to-total RMS {min(width):.3f} to {max(width):.3f}')


def voices(path: Path):
    with path.open(encoding='utf-8-sig', newline='') as stream:
        rows = [r for r in csv.DictReader(stream,delimiter='\t') if r['family']=='voice']
    ids = defaultdict(set)
    for row in rows:
        name, action = row['name'].rsplit('_',1)
        ids[name].add((action, int(row['variant'])))
        require(0 < float(row['seconds']) and -75.0 < float(row['loud']) < 0 and float(row['peak']) < 0, row['name']+' silence or clipping')
        require(float(row['start']) == float(row['end']) == 0, row['name']+' truncated')
    require(len(ids)==193 and all(len(values)==20 for values in ids.values()), 'Need 193 voice banks with 20 takes each')
    print(f'{len(ids)} voices, {len(rows)} takes with clean endpoints')


def arrivals(codes, paths, live=False):
    """Check each visit separately. Ignore GloamAuto's warm-up plan before the first Regions.Go."""
    progress = {}
    plans = {}
    pieces = []
    pattern = r'Plan of floor (\d+), seed (-?\d+): [^\n]*?biome (\d+), [^\n]*?cells ([0-9a-fA-F]+),'
    for path in paths:
        source=text(path)
        error=re.search(r'Atlas mismatch[^\n]*|LogGloam: Error: [^\n]+|(?:Fatal error|Assertion failed): [^\n]+',source)
        require(not error, error.group() if error else '')
        start=list(re.finditer(r'TOUR > Gloam\.Regions\.Go (\w+) (\d+)(?: (-?\d+))?',source))
        end='TOUR ends with 0' in source
        require(end or (live and 'TOUR ends' not in source), f'Incomplete or failed tour {path}. Use --live for an active process.')
        if live and not start and not end:
            print(f'{path.name} warming up')
            continue
        require(start and start[0][1] in (codes[0],codes[36]), f'Unexpected first visit in {path}')
        offset = codes.index(start[0][1])
        require(len(start)<=36 and (not end or len(start)==36),f'{path} reached only {len(start)} regions')
        reached=0
        for i,hop in enumerate(start):
            index=i+offset
            port,floor=codes[index],str(index*5+3)
            require(hop.groups()[:2]==(port,floor), f'{path.name} expected {port} floor {floor}, found {hop[1]} {hop[2]}')
            block=source[hop.start():(start[i+1].start() if i+1<len(start) else len(source))]
            # End-of-file may fall between any two UE log statements.
            last=live and not end and i==len(start)-1
            plan=re.search(pattern,block)
            if plan:
                if hop[3] and hop[3]!='0':
                    require(hop[3]==plan[2], f'{port} expected seed {hop[3]}, reached {plan[2]}')
                require(plan[1]==floor and int(plan[3])==index, f'{port} expected biome {index} at {floor}, reached {plan[3]} at {plan[1]}')
            if last and f'_{index+1:02d}_{port}' not in block:
                print(f'{path.name} in progress at {port} floor {floor}, '+('building scenery' if plan else 'awaiting layout'))
                continue
            require(plan, f'No layout for {port} in {path}')
            require(f'Regions: floor {floor},' in block,f'Missing arrival report for {port} floor {floor}')
            if f'TOUR > Gloam.Regions.Report {port}' in block:
                require(f'Atlas checked {port} floor {floor} seed {plan[2]}' in block, f'Unconfirmed floor or asset check at {port}')
            require(f'_{index+1:02d}_{port}' in block,f'Missing shot command for {port}')
            require(port not in progress, 'Duplicate visit '+port)
            progress[port]=path.name
            plans[floor]=(plan[2],plan[4])
            pieces.append(block)
            reached+=1
        print(f'{path.name} {reached}/36 checked')
    if live and not pieces:
        return
    require(len(paths)<2 or live or len(progress)==len(codes),'Together both tours must cover all 72 regions')
    body='\n'.join(pieces)
    expected=set(codes[11:]) & set(progress)
    for role in ('Vigil','Sconce'):
        hits = set(re.findall(r'SM_'+role+r'_(\w+) loaded', body))
        require(expected == hits, f'{role} not confirmed at {sorted(expected ^ hits)}')
    absent = sorted(set(re.findall(r'(SM_\w+) (?:is )?missing',body)))
    require(not absent, 'Mesh fallback in tour '+', '.join(absent))
    print(f'{len(progress)} arrivals reported, including {len(expected)} Atlas monuments and lamps')
    rolls=len({a for a,_ in plans.values()})
    shapes=len({b for _,b in plans.values()})
    print(f'{rolls} distinct seeds and {shapes} distinct walkable grids')
    if rolls<3 and len(progress)>=3:
        print('The forced-seed tour reuses layouts. Run with -GloamSeed=0 for ordinary rolling.')
    else:
        require(shapes>=len(progress)-2, f'Unexpectedly many duplicate grids, only {shapes} distinct')
    visits = re.findall(r'Atlas vigil SM_Vigil_(\w+) floor (\d+) path ([1-6]) lit 0',body)
    if visits:
        print(f'{len(visits)} optional vigils found, {len(set(v[2] for v in visits))} movement patterns')
        for key in ('1','2','6'):
            candidates = [f'{region} {floor} seed {plans.get(floor,(None,None))[0]}' for region,floor,route in visits if key==route]
            if candidates:
                print(f'Candidates for a held-centre vigil test, path {key}: '+', '.join(candidates[:3]))
    framing = re.findall(r'Atlas framing SM_(Vigil|Sconce)_(\w+) placed (\d+) projected (\d+) centre (-?\d+) (-?\d+) height (\d+) of (\d+)', body)
    if framing:
        placed,framed = set(), set()
        for role,region,total,count,_,y,height,viewport in framing:
            if int(total)>0:
                placed.add(region)
            if int(count)>0 and int(height)>.05*int(viewport) and .02*int(viewport)<int(y)-int(height)/2 and int(y)+int(height)/2<.98*int(viewport):
                framed.add(region)
        print(f'{len(placed)} ports with placed sculpture instances, {len(framed)} with a projected piece tall enough to inspect')
        if expected-framed:
            print('Visually review arrival framing at '+', '.join(sorted(expected-framed)))


def compare_arrivals(baseline, repeat, live=False):
    """Compare the exact rolled floor and signal for arrival retests."""
    def collect(log):
        body=text(log)
        signature={}
        found={}
        for block in body.split('TOUR > Gloam.Regions.Go ')[1:]:
            title=block.splitlines()[0].split()
            complete=re.search(r'Atlas checked (\w+) floor (\d+) seed (-?\d+)',block)
            plan=re.search(r'Plan of floor (\d+), seed (-?\d+): ([^\r\n]+)',block)
            if not (complete and plan):
                require(live and log==repeat and 'TOUR ends' not in body,'Incomplete comparison at '+str(title))
                continue
            port=complete[1]
            require(port not in signature,'Repeated comparison visit at '+port)
            signature[port]=plan.groups()
            point=re.search(r'Atlas framing SM_Vigil_\w+ placed \d+ projected (\d+) centre (-?\d+) (-?\d+) height (\d+) of (\d+)',block)
            if point and int(point[1])>0:
                found[port]=tuple(map(int,point.groups()[1:]))
        return signature,found,body.count('Warning: Invalid material')
    expected,before,first=collect(baseline)
    actual,after,last=collect(repeat)
    require(len(expected)==36,'Baseline needs a complete half of the chart')
    require(live or expected.keys()==actual.keys(),'Repeat does not cover the same ports')
    changed=[name for name,signature in actual.items() if expected.get(name)!=signature]
    require(not changed,'Floor seed, cells or layout contents changed at '+', '.join(changed))
    print(f'{len(actual)} matching seeded plans. Invalid material warnings {first} -> {last}')
    shifts=[]
    for port,(x,y,height,screen) in after.items():
        if port not in before:
            continue
        x0,y0,_,size=before[port]
        if abs(x/screen-x0/size)>.04 or abs(y/screen-y0/size)>.04:
            shifts.append(f'{port} {x0},{y0} -> {x},{y}')
    if shifts:
        print('Moved arrival sculptures: '+'; '.join(shifts))
    if not live:
        require(last==0,'Invalid material warning in the repeated tour')


def framing(frame, projections):
    # Rank the clearest visible sculpture in this region. This is a shortlist
    # for a human review. The projected rectangle can include light from an
    # adjacent torch, silhouettes, falling particles and occlusion by a wall.
    import numpy as np
    h,w=frame.shape[:2]
    views=[]
    for role,count,x,y,height,viewport in projections:
        if count<=0 or height<=0 or viewport<=0:
            continue
        scale=h/viewport
        x,y,v=x*scale,y*scale,height*scale
        sample=frame[max(0,round(y-.45*v)):round(y+.45*v),max(0,round(x-.36*v)):round(x+.36*v),:3]
        if not sample.size:
            continue
        luma=sample[:,:,0]*.2126+sample[:,:,1]*.7152+sample[:,:,2]*.0722
        low,mid,high=np.percentile(luma,(10,50,95))
        edge=y-.5*v<.025*h or y+.5*v>.975*h or x-.3*v<.02*w or x+.3*v>.98*w
        # Health, title, map, actions and experience at the standard HUD scale.
        # Estimate coverage around the projected silhouette, not its centre only.
        boxes=((.02,.71,.22,.96),(.793,.024,.99,.225),(.831,.222,.983,.502),
               (.744,.696,.989,.956),(.35,.919,.65,.978))
        overlap=0.
        for left,top,right,bottom in boxes:
            across=max(0.,min(x+.3*v,right*w)-max(x-.3*v,left*w))
            down=max(0.,min(y+.5*v,bottom*h)-max(y-.5*v,top*h))
            overlap=max(overlap,across*down/(.6*v*v))
        ui=overlap>.2
        score=min(1.4,10*v/h)*min(1.,(high-low)/45)*min(1.,mid/30)
        score*=(.4 if edge else 1)*(.45 if ui else 1)
        note=(' edge' if edge else '')+(' HUD' if ui else '')
        views.append((score,f'{role} {v:.0f}px, mid {mid:.0f}, span {high-low:.0f}{note}'))
    return max(views,default=(0.,'outside viewport'))


def screenshots(codes: list[str], folders: list[Path], logs=(), live=False):
    # Read only the rendered frame. Ignore the main HUD bars along its edges.
    from PIL import Image
    import numpy as np
    projections=defaultdict(list)
    for log in logs or ():
        pattern=r'Atlas framing SM_(Vigil|Sconce)_(\w+) placed \d+ projected (\d+) centre (-?\d+) (-?\d+) height (\d+) of (\d+)'
        for role,region,*dimensions in re.findall(pattern,text(log)):
            projections[region].append((role,*map(int,dimensions)))
    landmarks = {}
    readings = {}
    captures = {}
    sizes = set()
    for folder in folders:
        if live and not folder.is_dir():
            continue
        require(folder.is_dir(), f'Not a screenshot directory: {folder}')
        for path in folder.rglob('*.png'):
            shot = re.fullmatch(r'(?:vigil|aurora)_region_(\d+)_(\w+)',path.stem)
            if not shot:
                continue
            i, port = int(shot.group(1))-1, shot.group(2)
            require(0 <= i < len(codes) and codes[i]==port, 'Unexpected tour frame '+path.name)
            try:
                with Image.open(path) as im:
                    w,h=im.size
                    frame=np.asarray(im)
            except OSError:
                if not live:
                    raise
                print('Frame still being written: '+path.name)
                continue
            if port in projections:
                landmarks[port]=framing(frame,projections[port])
            sizes.add((w,h))
            # An in-memory sample on the unaltered colour channels.
            rgb=frame[h//5:4*h//5:5,w//6:5*w//6:5,:3]
            key=rgb.tobytes()
            if key in captures and captures[key]!=port:
                raise ValueError(f'Identical gameplay panels in {captures[key]} and {port}')
            captures[key]=port
            luma=rgb[:,:,0]*.2126+rgb[:,:,1]*.7152+rgb[:,:,2]*.0722
            p10,p50,p95=np.percentile(luma,(10,50,95))
            readings[port]=(p10,p50,p95)
            require(p95-p10>4.0,f'Empty or obscured panel at {port}')
    needed=set(codes)
    if len(folders)==1 and readings:
        if set(readings)<=set(codes[:36]):
            needed=set(codes[:36])
        elif set(readings)<=set(codes[36:]):
            needed=set(codes[36:])
    absent=sorted(needed-set(readings))
    if not live:
        require(not absent,'Missing region screens: '+', '.join(absent))
    if not readings:
        print('Waiting for the first frame')
        return
    ranked=sorted(readings, key=lambda p: readings[p][1])
    print(f'{len(readings)} distinct gameplay frames at {sorted(sizes)}')
    for name,ports in [('Darkest',ranked[:4]),('Brightest',ranked[-4:])]:
        print(name+' median luma: '+', '.join(f'{p} {readings[p][1]:.1f}' for p in ports))

    if landmarks:
        ordinary=sum(rank>=.65 for rank,_ in landmarks.values())
        print(f'{ordinary}/{len(landmarks)} projected sculptures clear of the usual contrast and position concerns')
        review=sorted((rank,region,label) for region,(rank,label) in landmarks.items() if rank<.65)
        for _,region,label in review[:10]:
            print(f'Inspect {region}: {label}')


def music(path):
    pattern = r'place (\d+), danger [\d.]+; score (\d+) floor (\d+), ([\d.]+) bpm, (\d+) beats, (\d+) layers'
    body = text(path)
    require('TOUR ends with 0' in body,'Music tour is incomplete or failed')
    require('FAudioDevice initialized with ID' in body, 'No active Unreal audio device')
    require(not re.search(r'LogAudio\w*: (?:Warning|Error):',body),'Audio device or mixer issued a warning')
    windows=re.findall(r'Game mix score_(\w+) samples (\d+) channels (\d+) rate (\d+) peak ([\d.]+) rms ([\d.]+) overs (\d+) invalid (\d+)',body)
    if windows or 'TOUR > Gloam.Sound.Peak' in body:
        require([w[0] for w in windows]==['357','358','359','360','keeper','victory','361','362'],
                'Missing main game mix readings at the gate or the start of the next circuit')
        for label,count,width,rate,high,rms,overs,errors in windows:
            require(int(count) >= int(width)*int(rate) > 0 and 0. < float(rms) <= float(high) < 1. and int(overs)==int(errors)==0,
                    f'Check the {label} submix. Silent offscreen windows need -NonRealtimeAudio')
        print(f'Game mix: {len(windows)} audible windows, maximum {20*math.log10(max(float(w[4]) for w in windows)):.2f} dBFS')
    elif 'muted by the application volume' in body:
        print('Offscreen application muted. These checks cover scheduling and layer gains only.')
    ready = set()
    places = {}
    for asked, playing, floor, tempo, beats, layers in re.findall(pattern,body):
        if asked==playing and float(tempo)>0 and int(beats) in (3,4,5) and int(layers)==4:
            ready.add(int(floor))
            places[int(floor)] = (int(playing),float(tempo),int(beats))
    require(any(n==total and int(n)>0 for n,total in re.findall(r'sound: (\d+) of (\d+) sounds ready',body)),
            'Not all sound assets finished preparing')
    missing = set(range(357,363))-ready
    require(not missing, f'No active four-layer score confirmed on {sorted(missing)}. Check that the audio device was enabled.')
    if '-GloamSeed=1234' in body:
        require(len({places[k][0] for k in range(357,361)})==1, 'Fixed-seed score fixture changed regions too soon')
        require(places[360][0]!=places[361][0], 'No move to the next region on floor 361')
        require(len({places[k][1] for k in range(357,361)})>1, 'Fixed seed prevented all tempo changes')
    gains = re.findall(r'floor 360, [^\n;]+ 4 layers; boss (awake|quiet), pulse ([\d.]+), keeper ([\d.]+)',text(path))
    quiet = [i for i,(mode,_,level) in enumerate(gains) if mode=='quiet' and float(level)<.001]
    live = [i for i,(mode,pulse,level) in enumerate(gains) if mode=='awake' and float(level)>float(pulse)>.001]
    require(quiet and live and min(quiet)<min(live)<max(quiet), f'No rise and fall of the keeper part on floor 360. Measured {gains}')
    print('Four in-game layers from 357 through 362. Keeper part rises above percussion at the last gate and fades on victory.')
    print('Tempos by floor 357-362: '+', '.join(str(places[k][1]) for k in range(357,363)))


def pad(path):
    pattern = r'Atlas pad (open|focus|choose|return) region (\d+) page (\d+) offer (\d+)'
    actions = []
    for action,region,page,road in re.findall(pattern,text(path)):
        place = int(region)
        require(int(page)==1+(place-1)//36, f'Wrong Atlas page {page} for region {region}')
        if action=='focus' and actions and actions[-1][1] == place:
            continue
        actions.append((action,place,int(road)))
    expected = [1,37,43,49,55,61,62,63,64,65,71,72,1]
    require([a[1] for a in actions[:len(expected)]]==expected,
            f'Unexpected sequence of Atlas selections. Measured {actions}')
    require([a[0] for a in actions]==['open']+['focus']*(len(expected)-1)+['return','open','choose','return'],
            f'Incorrect Back or Accept action on the Atlas. Measured {actions}')
    require(len({a[1:] for a in actions[-3:]})==1 and actions[-1][2] > 0,
            f'Accept failed to focus the offered road. Measured {actions[-3:]}')
    toggles = [(action,int(region)) for action,region in re.findall(r'Atlas pad (notes|conditions) region (\d+)',text(path))]
    expected_notes = [(show,region) for region in (1,37,72) for show in ('notes','conditions')]
    expected_notes.append(('notes',actions[-1][1]))
    require(toggles==expected_notes, f'X did not toggle the expected field notes. Measured {toggles}')
    print('LB, Y, X, D-pad, RB, B and A reached regions 64, 65 and 72, read field notes, and focused the offered road')


def materials(path):
    require('TOUR ends with 0' in text(path), 'Incomplete material tour')
    pattern = r'Atlas materials (focus|choose|cancel) region (\d+) pattern (\d+) stock (\d+) need (\d+) filings (\d+)'
    rows = []
    for what,*fields in re.findall(pattern,text(path)):
        row=(what,*map(int,fields))
        if not rows or rows[-1]!=row:
            rows.append(row)
    before = [('focus',i,1) for i in (1,37,31,36,72)] + [('choose',72,72)]
    before += [('focus',i,72) for i in (72,1,72,71)] + [('cancel',71,72)]
    after = [('focus',i,72) for i in (72,1,71)] + [('cancel',71,72)]
    require([row[:3] for row in rows]==before+after,
            f'Material chooser or shoulder wrap differed. Measured {rows}')
    require(all(row[3:] == (4,4,200000) for row in rows[:len(before)]),
            f'Preview, held X inside the chooser, or Cancel changed the bill. Measured {rows}')
    spent = rows[len(before):]
    require([row[3] for row in spent] == [0,4,4,4] and all(row[4]==4 for row in spent),
            f'Wrong stack depleted. Measured {spent}')
    require(all(row[-1] == 200000 - 88 for row in spent),
            f'Wrong payment for the level 12 Etched pattern. Measured {spent}')
    print('Region 72 selected, preview and cancel preserved all funds, X made one item '
          f'for {200000-spent[0][-1]} filings and LB skipped the empty stack')


def material_frames(folder):
    """Read the two 6x6 pages, stock markers and focus outlines from the actual captured frame."""
    from PIL import Image
    import numpy as np
    expected = {'01_first': (1,36), '01a_ready': (1,36), '02_second': (1,36), '02a_ready': (1,36),
                '03_last': (36,36), '07_empty': (36,35), '08_skipped': (35,35)}
    other = ['00_prompt', '04_applied', '05_cancelled', '06_crafted']
    masters=material_icons(regions())
    scores = []
    def compare(icon,x0,y0,side):
        # Query the original RGBA at viewport pixel centres. Check both the visible silhouette and
        # the colour of opaque faces. This catches swapped item IDs, blank cells and loading symbols.
        x=np.arange(round(x0*w/1920),round((x0+side)*w/1920))
        y=np.arange(round(y0*h/1080),round((y0+side)*h/1080))
        with Image.open(ROOT/'Art'/'Export'/(icon+'.png')) as ref:
            xx=(((x+.5)*1920/w-x0)*ref.width/side).astype(int).clip(0,ref.width-1)
            yy=(((y+.5)*1080/h-y0)*ref.height/side).astype(int).clip(0,ref.height-1)
            sample=np.asarray(ref)[np.ix_(yy,xx)]
        pic=rgb[np.ix_(y,x)]
        matte=np.median(pic[sample[:,:,3]==0],axis=0)
        seen=np.max(np.abs(pic-matte),axis=-1)>18
        wanted=sample[:,:,3]>114
        overlap=np.sum(wanted&seen)/np.sum(wanted|seen)
        centre=sample[:,:,3]>=249
        error=np.mean(np.abs(sample[:,:,:3].astype(np.float32)-pic)[centre])
        require(overlap>.55 and error<32.,f'{icon} mismatch, overlap {overlap:.3f}, mean channel error {error:.1f}')
        return overlap,error

    for name in [*other,*expected]:
        path = folder / f'materials_{name}.png'
        require(path.is_file(),'Missing '+str(path))
        with Image.open(path) as frame:
            w,h = frame.size
            require(16*h==9*w, f'Use a 16:9 capture for the geometry test. Saw {w}x{h}')
            rgb = np.asarray(frame)[:,:,:3].astype(np.float32)

        def box(x,y,dx,dy):
            return rgb[round(y*h/1080):round((y+dy)*h/1080), round(x*w/1920):round((x+dx)*w/1920)]

        require((box(40,1006,1400,58)>170).mean()>.009,'No button prompts on '+name)
        if name not in expected:
            continue
        focus = []
        ready = 0
        for i in range(36):
            x = 66 + (i%6)*192
            y = 130 + (i//6)*(718/6)
            pic = box(x+32,y+7,71,71)
            require(np.std(pic.mean(axis=2))>7.,f'Blank material at {name} cell {i+1}')
            if name.endswith('a_ready'):
                index = i if name.startswith('01') else i+36
                scores.append(compare(masters[index],x+32,y+7,71))
            r,g,b=box(x+12,y,168,8).T
            focus.append(((r>155)&(r>g*1.1)&(g>b*1.17)).mean())
            r,g,b=box(x+155,y+60,16,19).T
            ready+=int(((g>142)&(r<g*.8)&(b>124)).mean()>.08)
        measured=int(np.argmax(focus))+1, ready
        require(measured==expected[name] and max(focus)>.2,
                f'Wrong focus or ready count on {name}. Measured {measured}, expected {expected[name]}')
    require(len(scores)==72,'Incomplete thumbnail pass')
    print(f'All 72 materials matched their own master art. Lowest silhouette overlap {min(a for a,b in scores):.3f}, '
          f'worst mean colour error {max(b for a,b in scores):.2f} / 255')
    print(f'{len(other)+len(expected)} frames at {w}x{h} with 72 distinct thumbnails, correct focus, prompts and stock markers')


def vigils(path):
    body = text(path)
    require('TOUR ends with 0' in body, 'Incomplete or failed vigil tour')
    require(not re.search(r'Atlas mismatch|Vigil visit blocked|There is no vigil|LogGloam: Error:',body),
            'A selected vigil did not load or was unreachable')
    events = defaultdict(list)
    pattern = r'Atlas vigil SM_Vigil_(\w+) floor (\d+) path (\d+) lit (\d) held ([\d.]+) gold ([\d.]+) waves (\d+) stock (\d+)'
    for region,floor,route,lit,held,gold,waves,stock in re.findall(pattern,body):
        events[(region,int(floor),int(route))].append((int(lit),float(held),float(gold),int(waves),int(stock)))
    require(bool(events), 'No live vigil data found')
    visits = re.findall(r'TOUR > Gloam\.Regions\.Go (\w+) (\d+)',body)
    require({key[:2] for key in events}=={(region,int(floor)) for region,floor in visits},'Missing a planned visit')
    if 'TOUR > axis Gamepad_LeftY 1' in body:
        first = next(iter(events.values()))
        require(len(first)>=7 and first[2]==first[3] and 1 < first[2][1] < 8.9,
                f'A vigil kept advancing outside the ring. First readings {first}')
        print(f'Leaving the ring with the left stick paused the clock at {first[2][1]:.2f}s')
    for key, states in events.items():
        require(len(states)>=4 and states[0][:4]==(0,0,0,0), f'Missing pre-use record in {key}')
        for before, after in zip(states,states[1:]):
            lit,held,gold,waves,stock = after
            require(lit and before[1] <= held <= 9 and before[2] <= gold <= min(5.,held),
                    f'Bad active clocks at {key}: {after}')
            if held not in (1.,5.):
                require(waves==(int(held>=1.)+int(held>=5.)),f'Bad wave timing at {key}: {after}')
            if held < 9.:
                require(stock==states[0][4], f'Early reward at {key}: {after}')
        require(any(lit and 1.<=held<5. and waves==1 for lit,held,_,waves,_ in states), f'No first wave in {key}')
        require(any(lit and 5.<=held<9. and waves==2 for lit,held,_,waves,_ in states), f'No second wave in {key}')
        require(states[-2][:4]==(1,9,5,2), f'No completed gold vigil in {key}: {states}')
        require(states[-2][4]==states[0][4]+3, f'Incorrect local materials awarded in {key}: {states}')
        require(states[-2]==states[-1], f'Vigil paid more than once at {key}')
    print(f'{len(events)} gold vigils completed with two waves, three local parts and no repeat payout')


def prompt_at_1080(frame):
    """Check the amber octagonal A badge and visible words, not the fixed skill panel."""
    import numpy as np
    require(frame.shape[:2] == (1080, 1920), 'Use 1920x1080 for prompt checks')
    # The badge slides left to centre the complete sentence. Test the inner
    # A and its negative space separately from the octagon surrounding it.
    section = frame[958:1000, 530:945, :3].astype(np.int16)
    red, green, blue = np.moveaxis(section, 2, 0)
    gold = (red >= 180) & (red-green > 22) & (green-blue > 15)
    centres = np.arange(550, 902)
    score = np.zeros(centres.size, dtype=np.int16)
    strokes = [(966, [-11,11]), (973, [-17,17]), (980, [-17,17]), (985, [-17,17]),
               (990, [-13,13]), (996, [-3,2]), (970, [0]), (973, [0]), (975, [-3,2]),
               (977, [-4,3]), (980, [-4,4]), (982, [-5,-2,0,2,5]), (985, [-7,6])]
    for y, offsets in strokes:
        strip = gold[y-959:y-956]
        for dx in offsets:
            # One pixel of sub-pixel positioning or antialiasing variation.
            score += np.maximum.reduce([strip[:, centres-530+dx+shift].any(axis=0) for shift in (-1,0,1)])
    spaces = [(968, [-5,5]), (972, [-8,8]), (977, [-10,10]), (978, [0]),
              (984, [-11,11]), (989, [-4,4])]
    for y, offsets in spaces:
        for dx in offsets:
            score -= gold[y-958, centres-530+dx].astype(np.int16)
    x = centres[score.argmax()]
    ink = frame[964:994, x+31:1918-x, :3]
    white = np.sum((ink[:, :, 0] > 175) & (ink[:, :, 1] > 170) & (ink[:, :, 2] > 150))
    return int(score.max()), int(white)


def prompt_frames(log, folder):
    import numpy as np
    from PIL import Image
    checked = 0
    weakest = 27
    for block in text(log).split('TOUR > Gloam.Regions.Go ')[1:]:
        station = re.search(r'Station floor \d+ seed -?\d+ SM_Station_(\w+) loaded near ready', block)
        if station:
            shot = re.search(r'TOUR > shot (instrument_(\w+?)_\w+)', block)
            require(shot and shot[2] == station[1], 'No matching screenshot for ' + station[1])
        elif 'Atlas vigil SM_Vigil_' in block:
            shot = re.search(r'TOUR > shot (vigil_\w+?_unlit)', block)
            require(shot, 'No pre-use vigil shot')
        else:
            continue
        with Image.open(folder / (shot[1] + '.png')) as photo:
            score, words = prompt_at_1080(np.asarray(photo))
        require(score >= 24 and words >= 400, f'Check A prompt on {shot[1]}: badge {score}/27, text {words} px')
        weakest = min(weakest, score)
        checked += 1
    require(checked > 0, 'No eligible prompt frames')
    print(f'{checked} rendered A badges with visible action text, weakest glyph match {weakest}/27')


def stations(path, codes, live=False):
    body = text(path)
    complete='TOUR ends with 0' in body
    require(complete or (live and 'TOUR ends' not in body),'Station tour incomplete or failed')
    require('LogGloam: Error:' not in body,'One or more Gloam errors in the instrument tour')
    visits=list(re.finditer(r'TOUR > Gloam\.Regions\.Go (\w+) (\d+)(?: (-?\d+))?',body))
    seeds,layouts,models,asked=set(),set(),set(),set()
    if live and not complete:
        if not visits:
            print(path.name+' warming up')
            return
        last=visits[-1]
        print(f'{path.name} in progress at {last[1]} floor {last[2]}')
        body=body[:last.start()]
        visits.pop()
    for i,hit in enumerate(visits):
        block=body[hit.start():(visits[i+1].start() if i+1<len(visits) else len(body))]
        region,floor,replay=hit.groups()
        plan=re.search(r'Plan of floor (\d+), seed (-?\d+): [^\n]*?biome (\d+), [^\n]*?cells ([0-9a-fA-F]+),',block)
        require(plan and plan[1]==floor and int(plan[3])==codes.index(region),f'Wrong station location at {region} {floor}')
        require(not replay or replay==plan[2],f'Expected seed {replay}, got {plan[2]} at {region} {floor}')
        seeds.add(plan[2])
        layouts.add(plan[4])
        traces=re.findall(r'Station floor (\d+) seed (-?\d+) (\w+)',block)
        require(len(traces)==2 and traces[0]==traces[1] and traces[0][:2]==(floor,plan[2]),
                f'Incorrect before and after pointers on {region} floor {floor}')
        require('TOUR > tap Gamepad_FaceButton_Bottom' in block,'Missing normal A press')
        desired=re.search(r'TOUR > shot instrument_(\w+?)_',block)
        if desired:
            asked.add(desired[1])
        if traces[0][2]!='absent':
            models.add(traces[0][2].removeprefix('SM_Station_'))
    print(f'{len(visits)} visits, {len(seeds)} seeds, {len(layouts)} layouts, {len(models)} distinct tool types')
    if asked-models:
        print('Targeted but not rolled: '+', '.join(sorted(asked-models)))
    if live and not complete and not models:
        return
    if complete:
        require(visits, 'No in-world visit traces')
        if asked:
            require(len(asked)==18,'Seeded field trial omitted a tool')
        if '-GloamSeed=0' in body and not asked:
            require(len(layouts)>=len(visits)-1 and len(seeds)==len(visits),'Reused too many seeds or layouts with rolling enabled')
    pattern = r'Station floor (\d+) seed (-?\d+) (SM_Station_\w+) (\w+) (\w+) (\w+)'
    tried = defaultdict(list)
    tones = {}
    for tone, tools in [
            ('Clockwork 0.43','Sextant TreasureChart SoundingLead'),
            ('Drips 0.43','DressingCase Condenser TonicStill WardBell'),
            ('Hiss 0.43','FrostWheel NetDrum SignalMirror SmokeBellows'),
            ('Glass 0.43','OrePress PrismTray SpecimenCase SalvageWinch TradeCasket'),
            ('Crackle 0.61','ReefGong SignalFlare')]:
        for tool in tools.split():
            tones['SM_Station_'+tool] = tone
    if 'muted by the application volume' in body:
        print('Unfocused offscreen window. Station checks cover spatial source activity only.')
    ready = heard = 0
    pending = None
    for line in body.splitlines():
        found = re.search(pattern,line)
        if found:
            floor,seed,model,asset,visit,state = found.groups()
            require(asset=='loaded' and visit!='blocked', f'{model} on floor {floor} is {asset}, {visit}')
            require(not pending,'No audio observation after '+str(pending))
            pending = (floor,model,state)
            tried[(floor,seed,model)].append((visit,state))
        elif pending and 'Gloam.Sound.Report:' in line and '; with a place:' in line:
            floor,model,state = pending
            sources = line.partition('; with a place:')[2].partition('; music:')[0]
            tone = tones[model]
            require((tone in sources)==(state=='ready'),f'{model} on {floor} {state}: local sources {sources!r}')
            ready += int(state=='ready')
            heard += int(tone+' heard' in sources)
            pending = None
    require(not pending,'Last station missing audio observation')
    print(f'{ready} active spatial cues, {heard} on mixer voices')
    require(bool(tried), 'The station tour did not roll a tool')
    spent = 0
    for (floor,seed,model), checks in tried.items():
        require(checks[0]==('near','ready') and checks[-1][0]=='inspect', f'No before/after pair at {model} floor {floor}')
        used = checks[-1][1]=='spent'
        if model.split('_')[-1] in {'Sextant','TreasureChart','SoundingLead','TonicStill','OrePress','PrismTray','SalvageWinch'}:
            require(used, 'No activation at '+model)
        spent += int(used)
    require(spent>0 or (live and not complete),'No one-press interaction succeeded')
    print(f'{spent} successful one-use interactions across {len(tried)} tools rolled')


def main():
    parser = ArgumentParser(description=__doc__)
    parser.add_argument('--dimensions', type=Path, nargs='+', help='UE import logs')
    parser.add_argument('--mixes', type=Path, nargs='+', help='score_lab.py mixes.csv files')
    parser.add_argument('--voices', type=Path, help='sound_lab.py table.tsv')
    parser.add_argument('--arrivals', type=Path, nargs='+', help='vigil_regions and aurora_regions logs')
    parser.add_argument('--baseline', type=Path, help='Original log for a repeat of the same 36 seeds')
    parser.add_argument('--live', action='store_true', help='Check completed regions or instruments during a live tour')
    parser.add_argument('--vigils', type=Path, help='live vigil reward and repeat-use test log')
    parser.add_argument('--stations', type=Path, help='atlas_stations log')
    parser.add_argument('--prompt-shots', type=Path, help='1080p tour frames for --stations or --vigils')
    parser.add_argument('--shots', type=Path, nargs='+', help='Screenshot folders from the two region tours, requires Pillow and NumPy')
    parser.add_argument('--symbols', type=Path, help='atlas_symbols_hd.txt, verify the art alongside regional drops')
    parser.add_argument('--registry', type=Path, help='ue_vigil_textures.py registry JSON after import')
    parser.add_argument('--material-shots', type=Path, help='16:9 atlas_materials capture folder')
    parser.add_argument('--materials', type=Path, help='atlas_materials log')
    parser.add_argument('--pad', type=Path, help='atlas_pad log')
    parser.add_argument('--music', type=Path, help='atlas_music log')
    args = parser.parse_args()
    codes = regions()
    limits, icons = inventory(codes)
    print('Two tours cover the full chart in order')
    extra = symbols(args.symbols,icons) if args.symbols else set()
    if args.registry:
        registry(icons | extra,args.registry)
    if args.material_shots:
        material_frames(args.material_shots)
    if args.materials:
        materials(args.materials)
    if args.pad:
        pad(args.pad)
    if args.dimensions:
        dimensions(limits,args.dimensions)
    if args.mixes:
        mixes(codes,args.mixes)
    if args.voices:
        voices(args.voices)
    if args.arrivals:
        arrivals(codes,args.arrivals,args.live)
    if args.baseline:
        require(args.arrivals and len(args.arrivals)==1,'Use one --arrivals log with --baseline')
        compare_arrivals(args.baseline,args.arrivals[0],args.live)
    if args.shots:
        screenshots(codes,args.shots,args.arrivals,args.live)
    if args.vigils:
        vigils(args.vigils)
    if args.stations:
        stations(args.stations,codes,args.live)
    if args.prompt_shots:
        require(bool(args.stations) != bool(args.vigils), 'Use --stations or --vigils for the matching tour')
        prompt_frames(args.stations or args.vigils, args.prompt_shots)
    if args.music:
        music(args.music)
    assets(limits,icons)


if __name__ == '__main__':
    main()
