"""Regression tests for the creature cast, live-tour trace reader and icon staging.

Run python Tools/check_foe_trials.py from any directory. These checks deliberately
feed invalid traces to the reader. Real game evidence always comes from
python Tools/pack_tours.py --group all --log <actual game log>.
"""
from contextlib import redirect_stdout
import importlib.util
import io
from pathlib import Path
import re
import struct
import sys
import tempfile
import unittest
from types import SimpleNamespace
from unittest.mock import patch

sys.dont_write_bytecode=True
import gate_tours as gate
import pack_tours as tour
import barrel_tour as barrel
import phase_lab as phase

ROOT = Path(__file__).resolve().parent.parent
SOURCE = ROOT/'Source/Gloamdelve'
ART = ROOT/'Tools/blender'


def read(name):
    return (SOURCE/name).read_text(encoding='utf8')


def sample(name):
    first = 1+2*tour.EARLIER.index(name) if name in tour.EARLIER else 0
    move = tour.FIRST+2*tour.ACTORS.index(name) if name in tour.ACTORS else first
    obj = 1000+tour.ALL.index(name)
    def event(action,time):
        return f'PACK MOVE {name} {obj} {tour.floor(name)} {move} {action} {time} 0.90 0.40 0.60 1.45 2'
    parts = [f'FOE CHECK OK {name}, 1/1 active with required meshes',event('warn',1.0)]
    if name!='BombRunner':
        parts.append(event('strike',1.92))
    else:
        parts.extend([f"PACK FUSE {obj} 1.0000 1.05000 1.05000 0.19000 1.00",
                      f"PACK FUSE {obj} 2.0500 0.01000 0.01000 0.01000 1.00"])
    if name in tour.SOLO:
        parts.extend([f'PACK BURST {name} {obj} 2.05',event('cut',2.05)])
    else:
        parts.append(event('recover',2.33))
    return '\n'.join(parts)


def check(trace,names=None):
    with redirect_stdout(io.StringIO()):
        tour.verify(trace,names or tour.ALL)


class Traces(unittest.TestCase):
    def test_valid(self):
        check('\n'.join(sample(n) for n in tour.ALL))

    def test_bad_samples(self):
        n='SiltSkater'
        valid=sample(n)
        self.assertTrue('strike 1.92' in valid)
        for issue in (
            valid.replace('strike 1.92','strike 1.38'),
            valid.replace('strike 1.92','strike 1.899'),
            valid.replace('warn 1.0','recover 1.0'),
            valid.replace(' 17 warn',' 31 warn'),
            valid.replace('FOE CHECK OK','FOE CHECK FAIL'),
            valid.replace('recover 2.33','recover 2.16'),
            valid.replace('recover 2.33','recover 2.319'),
            valid.replace(' 1.45 2',' 1.45 1',1),
            valid.replace('recover 2.33','cut 2.33'),
            valid+'\n'+valid,
            valid+'\nEnsure condition failed: scripted test',
        ):
            with self.subTest(trace=issue):
                with self.assertRaises(SystemExit):
                    check(issue,[n])

    def test_detonations(self):
        for n in tour.SOLO:
            with self.subTest(actor=n):
                with self.assertRaises(SystemExit):
                    check(sample(n).replace('PACK BURST','CLEANUP'),[n])
        for bad in ("0.01000 -1.00000","0.01000 0.26000","0.10000 0.10000"):
            with self.subTest(mark=bad), self.assertRaises(SystemExit):
                check(sample('BombRunner').replace("0.01000 0.01000",bad,1),['BombRunner'])
        with self.assertRaises(SystemExit):
            check(sample('BombRunner').replace("PACK FUSE","MISSING"),['BombRunner'])
        for end in ('1.31','1.8653','2.025','2.048'):
            with self.subTest(seconds=end), self.assertRaises(SystemExit):
                check(sample('BombRunner').replace(' 2.05',' '+end),['BombRunner'])

    def test_charge_legs(self):
        natural = """BOSS CHECK OK MotherNacre enter, 34 gatekeeper pieces
TOUR > Gloam.BossMove Charge
TOUR > nacre 10
NACRE MARK 315.000 210.000 790.000 210.000 0.020000 1.730000
NACRE MARK 0.000 0.000 315.000 0.000 0.020000 1.230000
NACRE MARK 315.000 0.000 315.000 210.000 0.020000 1.530000
TOUR > shot nacre_01
TOUR > Gloam.BossMove Charge
TOUR > nacre 12
NACRE MARK 450.000 640.000 -1050.000 640.000 0.000000 1.250000
BOSS CHECK OK MotherNacre down, 0 gatekeeper pieces"""
        self.assertEqual(phase.lanes(natural),[(3,1.25,1000.),(1,1.25,1500.)])
        for bad in (natural.replace("1.530000","1.730000"),
                    natural.replace("315.000 210.000 790","318.000 210.000 790"),
                    natural.replace("0.020000 1.73","0.120000 1.73"),
                    natural.replace("nacre 12","exit"),
                    natural.replace("BOSS CHECK OK","BOSS CHECK FAIL")):
            with self.assertRaises(ValueError):
                phase.lanes(bad)

    def test_live_turn(self):
        # Right triangle with a 5:12:13 side. The vertical wall reverses
        # only the x component of the actual projected lane.
        lines=['BOSS CHECK OK MotherNacre enter, 34 gatekeeper pieces']
        for wave in (1,2):
            lines.extend([f'TOUR > nacrebank {wave}','NACRE BANK 1200 500 -1 0',
                          'TOUR > Gloam.BossMove Charge','TOUR > nacre 10',
                          'NACRE MARK 0 0 1200 500 0 1.25',
                          'NACRE MARK 1200 500 -184.615 1076.923 0 2.488095',
                          'TOUR > nacretrack 4'])
            for i in (0,1):
                lines.append(f'NACRE RUN 0 0 2 {1.25-i} {2.488095-i} 1200 500 {0.4 if wave==1 else 1.}')
            for i in range(25):
                left=f'{(1300-52*i)/1050.:.6f}'
                lines.append(f'NACRE RUN {48*i} {20*i} 1 {left} {left} 1200 500 1.00')
            for i in range(31):
                step=50*i/13.
                lines.append(f'NACRE RUN {1200-12*step:.4f} {500+5*step:.4f} 0 0 0 0 0 1.00')
        lines.append('BOSS CHECK OK MotherNacre down, 0 gatekeeper pieces')
        normal='\n'.join(lines)
        live=[]
        self.assertEqual(len(phase.lanes(normal,live)),2)
        self.assertEqual(len(live),2)
        self.assertLess(max(row[1] for row in live),.000001)
        for a,b in (('1200 500 -1 0','1200 500 0 -1'),
                    ('1.238095 1.238095','1.228095 1.228095'),
                    ('0 0 2 1.25','0 0 1 1.25'),
                    ('1200 500 0.4','1200 500 1.0'),
                    ('RUN 1152 480','RUN 990 480'),
                    ('RUN 1200.0000 500','RUN 980.0000 500'),
                    (' 0 0 0 0 0 1.00',' 1 0.1 0.1 1200 500 1.00'),
                    ('NACRE RUN','MISSING'),
                    ('TOUR > nacrebank 2','TOUR > nacrebank 1')):
            with self.subTest(value=a):
                self.assertIn(a,normal)
                with self.assertRaises(ValueError):
                    phase.lanes(normal.replace(a,b))

    def test_guarded_barrel(self):
        def trial():
            lines=[]
            for n,press in enumerate((None,.35,.72)):
                obj=90+n
                lines.extend([
                    f"TOUR > Gloam.Swarm BombRunner 1 180 123 {n*120}",
                    "FOE CHECK OK BombRunner, 1/1 active with required meshes",
                    f"PACK MOVE BombRunner {obj} 180 0 warn 11.0000 1.6500 0.1000 0.1000 1.5000 0",
                    f"PACK FUSE {obj} 11.0000 1.05000 1.05000 0.19000 1.00",
                ])
                left=1.05
                for frame in range(1,251):
                    age=frame*.01
                    pace=.4 if press and press<=age<press+.7 else 1.
                    lines.append(f"PACK FUSE {obj} {11+age:.4f} {left:.5f} {left:.5f} {.01*pace:.5f} {pace:.2f}")
                    left-=.01*pace
                    if left<.00001:
                        lines.append(f"PACK BURST BombRunner {obj} {11+age:.4f}")
                        break
            return "\n".join(lines)
        trace=trial()
        with redirect_stdout(io.StringIO()):
            self.assertEqual(barrel.verify(trace),[])
            for bad in (trace.replace("1.05000 1.05000","1.05000 -1.00000"),
                        trace.replace("1.05000 1.05000","1.05000 0.86000"),
                        trace.replace("1.05000 1.05000","1.05000 1.04425"),
                        trace.replace("0.00400 0.40","0.01000 1.00"),
                        trace.replace("PACK BURST BombRunner 91","CLEANUP 91"),
                        trace.replace("1.05000 1.05000 0.19000","0.86000 0.86000 0.19000")):
                self.assertNotEqual(trace,bad)
                self.assertTrue(barrel.verify(bad))

    def test_coverage(self):
        for tag,actors in tour.GROUPS.items():
            path=tour.TOOLS/'tours'/('aurora_packs.txt' if tag=='ocean' else 'aurora_packs_'+tag+'.txt')
            script=path.read_text(encoding='utf8')
            placed=re.findall(r'^Gloam.Swarm (\w+) 1 (\d+) (\d+) (\d+)$',script,re.M)
            tested=re.findall(r'^Gloam.FoeCheck (\w+)$',script,re.M)
            self.assertCountEqual(actors,tested)
            self.assertEqual(tested,[x[0] for x in placed])
            self.assertTrue(all(int(floor)==tour.floor(name) and 115<=int(gap)<=1250 for name,floor,gap,_ in placed))

    def test_kinds(self):
        text=read('GloamTypes.h').split('enum class EGloamFoeKind')[1].split('Count UMETA')[0]
        names=re.findall(r'\b(\w+)\s*,',re.sub(r'//[^\n]*','',text))
        self.assertEqual(len(names),193)
        self.assertEqual([n for n in names if n in tour.ALL],tour.ALL)
        profiles=re.findall(r'EGloamFoeKind::(\w+), EBeat::(\w+), ([^{}]+) }',read('Foes/GloamFoeMotion.h'))
        self.assertEqual([k for k,_,_ in profiles],names)
        self.assertEqual(len(set((b,key) for _,b,key in profiles)),193)
        self.assertEqual(len(set(b for _,b,_ in profiles)),14)
        gestures=re.findall(r' },  // (\w+)',read('Foes/GloamKeeperMotion.h'))
        self.assertEqual(gestures,[n for n in names[37:] if n not in tour.ALL])

    def test_fight_trace(self):
        roster=gate.split_fights("1")
        boss,script=next(iter(roster.items()))
        mood=re.search(r"^Gloam.BossMood (\w+)",script,re.M)[1]
        move=re.search(r"^Gloam.BossMove (\w+)",script,re.M)[1]
        swarm=re.search(r"^Gloam.Swarm (\w+) (\d+) (\d+)",script,re.M)
        trace="\n".join((
            f"TOUR > Gloam.Boss {boss}",
            f"BOSS FIGHT {boss}, mood {mood}, first third: SpoutRun UndertowDrums Streams Vault WhaleFall Streams | second: Streams Vault SpoutRun WhaleFall Streams UndertowDrums | last: SpoutRun Vault Streams UndertowDrums WhaleFall Vault",
            f"BOSS CHECK OK {boss} enter, 7 gatekeeper pieces",
            f"TOUR > Gloam.BossMove {move}",
            f"GATE STRIKE Gloam{boss}_0 {move}, stage 0, 5 marks",
            f"BOSS CHECK OK {boss} 1, 7 gatekeeper pieces",
            "TOUR > "+swarm[0],
            "Gloam.Swarm: 2/2 placed on clear ground",
            f"FOE CHECK OK {swarm[1]}, 2/2 active with required meshes",
            "Gloam.Awake: 3 of 3 standing foes are awake",
            f"BOSS CHECK OK {boss} 2, 7 gatekeeper pieces",
            f"BOSS CHECK OK {boss} down, 0 gatekeeper pieces",
            "TOUR > Gloam.BossMood None",
        ))
        self.assertEqual(gate.fight_checks(trace,script,boss,True),[])
        for a,b in (("1, 7 gatekeeper","1, 0 gatekeeper"),
                    ("| second:", "| final:"),("GATE STRIKE","Gloam.BossMove <name>"),
                    ("Gloam.Swarm: 2/2","Gloam.Swarm: 1/2"),
                    ("Gloam.Awake: 3","Gloam.Awake: 0"),("5 marks","0 marks"),
                    (boss+"_0",boss+"Extra_0"),("stage 0","stage 1"),
                    ("FOE CHECK OK","TOUR > Gloam.BossMood None\nFOE CHECK OK")):
            with self.subTest(change=b):
                self.assertTrue(gate.fight_checks(trace.replace(a,b),script,boss,True))
        self.assertTrue(gate.fight_checks(trace+"\n"+trace,script,boss,True))

    def test_full_fight_record(self):
        boss='BaleenMonarch'
        section=gate.split_fights('1',True)[boss]
        raw="""TOUR > Gloam.Boss BaleenMonarch
BOSS FIGHT The Baleen Monarch, mood Armoured, first third: SpoutRun UndertowDrums Streams Vault WhaleFall Streams | second: Streams Vault SpoutRun WhaleFall Streams UndertowDrums | last: SpoutRun Vault Streams UndertowDrums WhaleFall Vault
BOSS CHECK OK BaleenMonarch enter, 6 gatekeeper pieces
TOUR > Gloam.BossMove SpoutRun
GATE STRIKE GloamBaleenMonarch_51 SpoutRun, stage 0, 5 marks
TOUR > Gloam.BossStage 1
BOSS CHECK OK BaleenMonarch 1, 6 gatekeeper pieces
TOUR > Gloam.BossMove UndertowDrums
GATE STRIKE GloamBaleenMonarch_51 UndertowDrums, stage 1, 8 marks
TOUR > Gloam.Swarm BonePilot 2 180
Gloam.Swarm: 2/2 placed on clear ground
FOE CHECK OK BonePilot, 2/2 active with required meshes
Gloam.Awake: 3 of 3 standing foes are awake
TOUR > Gloam.BossStage 2
BOSS CHECK OK BaleenMonarch 2, 6 gatekeeper pieces
TOUR > Gloam.BossMove WhaleFall
GATE STRIKE GloamBaleenMonarch_51 WhaleFall, stage 2, 6 marks
TOUR > Gloam.KillAll
BOSS CHECK OK BaleenMonarch down, 0 gatekeeper pieces"""
        self.assertEqual(gate.fight_checks(raw,section,boss,True),[])
        signal='GATE STRIKE GloamBaleenMonarch_51 UndertowDrums, stage 1, 8 marks'
        request='TOUR > Gloam.BossMove UndertowDrums'
        for a,b in (('BonePilot, 2/2','BonePilot, 1/2'),
                    ('GloamBaleenMonarch_51 WhaleFall','GloamBaleenMonarch_77 WhaleFall'),
                    ('Streams Vault WhaleFall Streams','Streams InkSpill WhaleFall Streams'),
                    ('Streams Vault WhaleFall Streams','Streams Streams WhaleFall Vault'),
                    ('first third: SpoutRun UndertowDrums Streams','first third: Streams UndertowDrums SpoutRun'),
                    ('last: SpoutRun Vault Streams UndertowDrums WhaleFall Vault','last: Vault SpoutRun WhaleFall Streams UndertowDrums Streams'),
                    ('stage 2, 6','stage 0, 6'),('stage 2, 6','stage 2, 0'),
                    (request+'\n'+signal,signal+'\n'+request),
                    (signal,'TOUR > Gloam.BossStage 2\n'+signal),
                    (request,''),(signal,'')):
            with self.subTest(original=a,replacement=b):
                self.assertIn(a,raw)
                self.assertTrue(gate.fight_checks(raw.replace(a,b),section,boss,True))

    def test_full_scripts(self):
        commands=[]
        names=set()
        for tag in ("1","2"):
            roster=gate.split_fights(tag,True)
            for i in gate.members(int(tag)):
                _,boss,_,_,_,foe,_,*own=gate.ROSTER[i]
                script=roster[boss]
                self.assertEqual(gate.POOLS[boss][2][:3],own)
                self.assertEqual(re.findall(r'^Gloam.BossMove (\w+)$',script,re.M),own)
                self.assertEqual(re.findall(r'^Gloam.FoeCheck (\w+)$',script,re.M),[foe])
                self.assertEqual(re.findall(r'^Gloam.BossMood (\w+)$',script,re.M),[gate.MOODS[i%8]])
                marks=re.findall(r'^shot (\w+)$',script,re.M)
                self.assertEqual(len(marks),5)
                names.update(marks)
                commands.extend(own)
        self.assertEqual(len(names),240)
        self.assertEqual(len(set(commands)),144)

    def test_four_fight_groups(self):
        all_bosses=[]
        for tag in ("original","deep","1","2"):
            roster=gate.split_fights(tag)
            self.assertEqual(len(roster),24)
            all_bosses.extend(roster)
            section=gate.tour_for(tag,False,list(roster)[::12])
            self.assertEqual(section.count("Gloam.BossCheck "),8)
            self.assertEqual(section.count("Gloam.God"),1)
        self.assertEqual(len(set(all_bosses)),96)
        self.assertFalse(set(all_bosses)&set(tour.ALL))
        profiles=re.findall(r'EGloamFoeKind::(\w+), EBeat::',read('Foes/GloamFoeMotion.h'))
        self.assertCountEqual(profiles,all_bosses+tour.ALL)

    def test_cantor_summons(self):
        prior,caller="Siltling","TideCantor"
        first=sample(prior)
        song=sample(caller).replace(" 720 0 "," 720 1 ")
        risen=first.split("\n",1)[1].replace("1000 180 ","3000 720 ")
        risen=risen.replace("warn 1.0","warn 3.0").replace("strike 1.92","strike 3.92").replace("recover 2.33","recover 4.33")
        active="\n".join(("TOUR > Gloam.Swarm Siltling 1 180 145 0",first,"TOUR > Gloam.KillAll",
                          "TOUR > Gloam.Swarm TideCantor 1 720 414 0",song,risen))
        check(active,[prior,caller])
        extra="\n".join(risen.replace("3000 ",f"{n} ") for n in range(3001,3004))
        for issue in (active.replace("3000 720","3000 360"),
                      active.replace(song,song.replace(" 720 1 "," 720 2 ")),
                      active.replace(first,first.splitlines()[0]),active.replace("strike 3.92","strike 3.12"),
                      active.replace("TOUR > Gloam.KillAll",""),active+"\n"+extra):
            with self.subTest(trace=issue):
                with self.assertRaises(SystemExit):
                    check(issue,[prior,caller])

    def test_dive(self):
        actor="PearlDigger"
        valid=sample(actor).replace(f'{tour.floor(actor)} 0 ',f'{tour.floor(actor)} 2 ')
        valid=valid.replace(' 0.40 ',' 4.05 ').replace('recover 2.33','recover 3.30')
        strike=valid.splitlines()[2]
        rise=strike.replace("strike 1.92","rise 2.30")[:-1]+'1'
        emerge=rise.replace("rise 2.30","emerge 3.27")
        trace=valid.replace(strike,"\n".join([strike,rise,emerge]))
        check(trace,[actor])
        for error in (valid,trace.replace('rise 2.30','rise 2.11'),trace.replace('emerge 3.27','emerge 3.18'),
                      trace.replace(emerge,''),trace.replace('recover 3.30','recover 3.11'),trace.replace(rise,rise[:-1]+'0')):
            with self.subTest(trace=error):
                with self.assertRaises(SystemExit):
                    check(error,[actor])

    def test_animated_parts(self):
        actual=[]
        for fi in ('Foes/GloamGateBodies.cpp','Foes/GloamSeaBodies.inl'):
            for _,body in re.findall(r'void AGloam(\w+)::BuildBody\(\)\s*\{(.*?)\n\}',read(fi),re.S):
                parts=[line for line in body.splitlines() if 'Body.Part(' in line]
                self.assertTrue(all('SM_GK_' in p for p in parts))
                actual.append(sum(1+(', true' in p) for p in parts))
        self.assertEqual(len(actual),156)
        expect=[]
        for key in ('KeepersAndFriends','SeaPieces'):
            block=read('Foes/GloamFoe.cpp').split('constexpr uint8 '+key+'[]')[1].split('};')[0]
            expect+=list(map(int,re.findall(r'\d+',re.sub(r'//[^\n]*','',block))))
        self.assertEqual(expect,actual)


class PreviewSafety(unittest.TestCase):
    def test_native_resolution_survives(self):
        # Load the actual production module with a stand-in for Blender.
        # The test only touches temporary files, never the game art.
        spec=importlib.util.spec_from_file_location("gate_icons_hd",ART/'gate_icons_hd.py')
        icons=importlib.util.module_from_spec(spec)
        with patch.dict(sys.modules,kit_common=SimpleNamespace()):
            spec.loader.exec_module(icons)
        with tempfile.TemporaryDirectory() as out:
            folder=Path(out)
            def marker(size):
                return b'\x89PNG'+b'x'*12+struct.pack('>II',size,size)
            def standin(jobs,stage,*args,**kwargs):
                for k,_ in jobs:
                    (Path(stage)/(k+'.png')).write_bytes(marker(256))
                return []
            (folder/'HD.png').write_bytes(marker(1152))
            with patch.dict(sys.modules,kit_icons=SimpleNamespace(render_icons=standin)):
                with redirect_stdout(io.StringIO()):
                    icons.previews([('HD',0),('Draft',0)],folder,folder,'proof.png',4)
            self.assertEqual((folder/'HD.png').read_bytes(),marker(1152))
            self.assertEqual((folder/'Draft.png').read_bytes(),marker(256))


if __name__=='__main__':
    unittest.main()
