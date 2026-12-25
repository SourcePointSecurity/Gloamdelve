"""Checks the stories in Content/Stories/*.txt without Unreal, and writes the copy that is built into the game.

    python check_stories.py                 checks, prints numbers, exit code 1 when anything is wrong
    python check_stories.py --write         also writes Rules/GloamStoryTexts.inl and adds new ids to Content/Stories/ids.txt
    python check_stories.py --bad           breaks good stories on purpose, one way at a time; every one must be found
    options: --stories <folder>  --game <Source/Gloamdelve with the mesh lists>

It reads the files by itself and not with the game's reader (Rules/GloamStoryCore.cpp), so a mistake in one shows up in the other:
Core/Crossings compares the two counts. The limits are those of ROUND_6.md: 14 words in a line, 60 in a situation, 12 in an answer.
"""
import collections, pathlib, re, sys

HERE = pathlib.Path(__file__).resolve().parents[1]
FILES = ['crossings_1.txt', 'crossings_2.txt', 'people.txt', 'rumours.txt']
KINDS = ('crossing', 'echo', 'talk', 'rumour')
FORMS = ('letter', 'visitor', 'trader', 'ambush', 'room', 'help', 'price', 'elite', 'gift')
RARITIES = ('Plain', 'Etched', 'Gilded', 'Moonlit')
BOONS = ('Swift', 'Sharp', 'Hale', 'Lucky')
SHOWN = ('secrets', 'chests', 'hatch', 'foes')
CLASSES = ('Wizard', 'Bellwarden', 'Harrier', 'Wickblade', 'Clockwright')
ORIGINS = ('RaftChild', 'Clerk', 'ChoirOrphan', 'TwiceDrowned', 'Smuggler', 'BeastFriend', 'Apprentice', 'LampKeeper',
           'Duelist', 'Cook', 'Debtor', 'Nobody')              # GloamLife's names
TRADES = ('Locks', 'Salvaging', 'Fieldcraft', 'Listening', 'Bargaining', 'Wayfinding')
HABITS = ('BadNeighbour', 'LastSip', 'Packrat', 'LongStare', 'SoftFeet', 'Showman')
POWERS = ('Office', 'Choir', 'Hands')
PEOPLE = 'Hanne Dov Ysmay Corrin Bettany Dunns Weir Ebba Nineteen Mirelle Tam Grist Bo Lune Quince Pallas Sark Jory Nim Osk Thessa Perrin Una Passenger'.split()      # Tables/home_people.txt
LANDS = ('DrownedHalls', 'KelpGardens', 'BoilerDeeps', 'GlassReef', 'StarVault', 'InkArchive', 'FrostedPumps', 'Town', 'Maw')
ORIGIN_ECHOES = ('OldPromise', 'EmptyDesk', 'OldHymn', 'ThirdTime', 'LastCargo', 'OpenCage', 'OldMaster', 'DarkTower', 'Second', 'LostGalley')     # GloamLife::EchoOf
NUMBER_ONLY = ('lens', 'parts', 'tonic', 'xp', 'filings', 'fine', 'gamble', 'shop', 'hush', 'loud', 'dark', 'wake', 'carry', 'trust')
BOUNDS = {'heal': (-25, 100), 'filings': (10, 250), 'fine': (10, 120), 'gamble': (50, 200), 'shop': (55, 100), 'hush': (40, 95), 'loud': (105, 150),
          'dark': (5, 60), 'wake': (800, 2000), 'xp': (3, 15), 'tonic': (1, 3), 'lens': (1, 2), 'parts': (1, 6), 'carry': (1, 3), 'trust': (1, 8)}
MOST_FOES = 8
WORDS_A_MINUTE = 200


def words(text):
    return len(text.split())


class Story:
    def __init__(self, kind, name, where):
        self.kind, self.id, self.where = kind, name, where
        self.f, self.says, self.does, self.answers, self.looks = {}, [], [], [], []


def read(texts):
    """texts: {file name: text}. Gives stories and complaints."""
    stories, bad = [], []
    for file, text in texts.items():
        now = None
        for number, line in enumerate(text.split('\n'), 1):
            line = line.strip()
            if not line or line.startswith('#'):
                continue
            where = f'{file}:{number}'
            if not line.isascii():
                bad.append(f'{where}: letters outside plain ASCII: {line}')
            word, _, rest = line.partition(' ')
            rest = rest.strip()
            if word in KINDS and rest and ' ' not in rest:
                now = Story(word, rest, where)
                stories.append(now)
            elif now is None:
                bad.append(f'{where}: stands before the first story')
            elif word == 'say':
                now.says.append(rest)
            elif word in ('stand', 'prop'):
                now.looks.append((word, rest.split(), where))
            elif word == 'do':
                (now.answers[-1]['do'] if now.answers else now.does).append((rest.split(), where))
            elif word == 'answer':
                part = [p.strip() for p in rest.split('|')]
                if len(part) != 4:
                    bad.append(f'{where}: an answer has four parts')
                    part = (part + [''] * 4)[:4]
                now.answers.append({'id': part[0], 'text': part[1], 'needs': [n.split() for n in part[2].split(',') if n.strip()], 'hint': part[3], 'do': [], 'echo': [], 'reply': '', 'where': where})
            elif word == 'reply' and now.answers:
                now.answers[-1]['reply'] = rest
            elif word == 'echo' and now.answers:
                bits = rest.split()
                now.answers[-1]['echo'].append(list(zip(bits[::2], map(int, bits[1::2]))))
            elif word in ('name', 'wave', 'from', 'land', 'speaker', 'why', 'found', 'put', 'form', 'mood', 'when'):
                now.f[word] = rest
            else:
                bad.append(f'{where}: cannot read "{line}"')
    return stories, bad


def names_of(game):
    meshes = set()
    for one in pathlib.Path(game).glob('*.inl'):
        meshes |= set(re.findall(r'^GLOAM_MESH\((\w+),', one.read_text(encoding='utf-8'), re.M))
    def enum(file, name):
        body = re.search(r'enum class ' + name + r'\s*:\s*uint8\s*\{(.*?)\};', pathlib.Path(game, file).read_text(encoding='utf-8'), re.S)[1]
        return set(re.findall(r'\b([A-Z]\w+)\b', re.sub(r'//.*|UMETA\(\w+\)', '', body))) - {'Count'}
    bodies = {'SK_Wizard', 'SK_Bellwarden', 'SK_Harrier', 'SK_Wickblade', 'SK_Clockwright', 'SK_Diver', 'SK_Cantor', 'SK_Usher', 'SK_Chime', 'SK_Bailiff', 'SK_Priest', 'SK_Runner', 'SK_MadamTally'}
    return meshes, bodies, enum('GloamBody.h', 'EGloamAct'), enum('GloamTypes.h', 'EGloamFoeKind')


def check(stories, bad, game):
    meshes, bodies, acts, foes = names_of(game)
    seen, echoes = {}, {s.id: s for s in stories if s.kind == 'echo'}
    used = collections.Counter()

    def do(bits, where):
        verb, rest = (bits[0], bits[1:]) if bits else ('', [])
        def fault(why='cannot be done'):
            bad.append(f'{where}: do {" ".join(bits)}: {why}')
        try:
            if verb in ('fight', 'ambush'):
                if rest[0] not in foes | {'any', 'people', 'animals'} or len(rest) != 2 or not 1 <= int(rest[1]) <= MOST_FOES:
                    fault('no such foe, or too many')
            elif verb == 'power':
                if rest[0] not in POWERS or not 1 <= abs(int(rest[1])) <= 8:
                    fault('Office, Choir or Hands, at most 8')
            elif verb in ('loot', 'chest'):
                if not 1 <= int(rest[0]) <= 5 or rest[1] not in RARITIES or len(rest) != 2:
                    fault()
            elif verb == 'boon':
                if rest[0] not in BOONS: fault()
            elif verb == 'show':
                if rest[0] not in SHOWN: fault()
            elif verb == 'helper':
                if rest[0] not in bodies and rest[0] not in meshes: fault('no such body')
            elif verb == 'person':
                if rest[0] not in PEOPLE: fault('not one of the 24')
            elif verb == 'elite':
                if not rest or len(' '.join(rest)) > 34: fault('a name of at most 34 letters')
            elif verb == 'open':
                if rest: fault()
            elif verb == 'heal' or verb in NUMBER_ONLY:
                low, high = BOUNDS[verb]
                if len(rest) != 1 or not low <= int(rest[0]) <= high: fault(f'{low} to {high}')
            else:
                fault('no such word')
        except (IndexError, ValueError):
            fault()

    for s in stories:
        def fault(why):
            bad.append(f'{s.where}: {s.kind} {s.id}: {why}')
        if (s.kind, s.id) in seen: fault('is there twice')
        seen[s.kind, s.id] = s
        if not 1 <= len(s.says) <= 4: fault('one to four lines')
        for line in s.says:
            if words(line) > 14: fault(f'{words(line)} words in a line: {line}')
        if sum(map(words, s.says)) > 60: fault('more than 60 words')
        for word, bits, where in s.looks:
            if bits[0] not in meshes and bits[0] not in bodies: bad.append(f'{where}: there is no {bits[0]}')
            if word == 'stand' and bits[0].startswith('SK_') and (len(bits) != 2 or bits[1] not in acts): bad.append(f'{where}: a body needs one act')
            if word == 'prop' and len(bits) not in (1, 4): bad.append(f'{where}: name, longest side, right, back')
        for bits, where in s.does: do(bits, where)
        if s.kind == 'crossing':
            if not s.f.get('name') or not s.f.get('speaker') or not s.looks: fault('needs a name, a speaker and something that stands there')
            if s.f.get('wave') not in ('1', '2'): fault('wave 1 or 2')
            if len(s.says) < 2: fault('two lines at least')
            if not 2 <= len(s.answers) <= 3: fault('two or three answers')
            if not any(not a['needs'] for a in s.answers): fault('no answer is open to everybody')
            if sum(all(n[0] in ('filings', 'tonic', 'health', 'class', 'companion') for n in a['needs']) for a in s.answers) < 2: fault('two answers must work before trades and origins are built')
            for land in s.f.get('land', '').split():
                if land not in LANDS: fault(f'no land {land}')
        if s.kind == 'echo':
            if s.f.get('form') not in FORMS: fault('no such form')
            if s.f.get('mood') not in ('good', 'bad', 'mixed'): fault('good, bad or mixed')
            if not s.f.get('why') or words(s.f['why']) > 14: fault('says in at most 14 words why it comes')
            when = [int(n) for n in s.f.get('when', '0 9').split()]
            if not 1 <= when[0] <= when[1] <= 8: fault('when: 1 to 8')
            if not s.does and not s.answers: fault('does nothing')
            if not s.f.get('speaker'): fault('needs a speaker')
            if s.answers and s.f.get('form') not in ('visitor', 'letter'): fault('only visitors and letters ask')
            if s.f.get('form') in ('visitor', 'trader') and not s.looks: fault('nobody stands there')
        if s.kind == 'rumour':
            if s.f.get('put') not in ('beast', 'piece', 'person', 'ambush', 'gift'): fault('puts what?')
            if not s.f.get('found') or words(s.f['found']) > 14: fault('needs a found line of at most 14 words')
            if '{where}' not in ' '.join(s.says): fault('does not say {where}')
            if not s.does: fault('puts nothing')
        for a in s.answers:
            name = f'answer {a["id"]}'
            if not re.fullmatch(r'[A-Z][A-Za-z]+', a['id']): fault(f'{name}: an id is one word')
            if not 1 <= words(a['text']) <= 12: fault(f'{name}: 1 to 12 words')
            if not a['hint'] or words(a['hint']) > 14: fault(f'{name}: a hint of at most 14 words')
            if not a['reply'] or words(a['reply']) > 14: fault(f'{name}: a reply of at most 14 words')
            if len(a['echo']) > 2: fault(f'{name}: plants more than two')
            if not a['do']: fault(f'{name}: nothing happens')
            for bits, where in a['do']: do(bits, where)
            bites = any(b and (b[0] in ('fight', 'elite', 'fine', 'wake') or (b[0] == 'heal' and b[1:] and b[1].startswith('-'))) for b, _ in a['do'])
            if bites and len(a['hint'].split()) < 3: fault(f'{name}: the hint must warn')
            for need in a['needs']:
                lists = {'trade': TRADES, 'class': CLASSES, 'origin': ORIGINS, 'habit': HABITS, 'power': POWERS}
                if need[0] in lists:
                    if len(need) < 2 or need[1] not in lists[need[0]]: fault(f'{name}: no such {" ".join(need)}')
                    if need[0] in ('trade', 'power') and (len(need) != 3 or not need[2].isdigit()): fault(f'{name}: which grade?')
                    if need[0] == 'trade' and len(need) == 3 and need[2].isdigit() and not 1 <= int(need[2]) <= 3: fault(f'{name}: grades 1 to 3, the other trades stop there')
                elif need[0] not in ('filings', 'tonic', 'health', 'companion') or (need[0] != 'companion' and (len(need) != 2 or not need[1].isdigit())):
                    fault(f'{name}: cannot read the need {" ".join(need)}')
            for group in a['echo']:
                if sum(c for _, c in group) > 100: fault(f'{name}: more than 100 percent')
                for echo, chance in group:
                    if echo not in echoes: fault(f'{name}: there is no echo {echo}')
                    used[echo] += chance
            if len({a['id'] for a in s.answers}) != len(s.answers): fault('two answers with one id')
        spent = (sum(map(words, s.says)) + words(s.f.get('name', '') + ' ' + s.f.get('why', '')) + sum(words(a['text'] + ' ' + a['hint']) for a in s.answers)
                 + max([words(a['reply']) for a in s.answers] or [0]))
        s.seconds = spent * 60 / WORDS_A_MINUTE
        if s.seconds > 50: fault(f'{s.seconds:.0f} seconds of reading')
    core = (HERE / 'Source/Gloamdelve/Rules/GloamStoryCore.cpp').read_text(encoding='utf-8')
    for echo in echoes:
        if not used[echo] and f'"{echo}"' not in core and echo not in ORIGIN_ECHOES: bad.append(f'echo {echo}: nothing plants it')
    bad += [f'there is no echo {one} for its origin' for one in ORIGIN_ECHOES if one not in echoes]
    for kind, least in (('crossing', 60), ('echo', 90), ('rumour', 40)):
        if sum(s.kind == kind for s in stories) < least: bad.append(f'fewer than {least} of kind {kind}')
    if sum(s.kind == 'crossing' and s.f.get('wave') == '1' for s in stories) != 24: bad.append('the first wave has 24 crossings')
    return echoes, used


def balance(stories, echoes):
    """Good and bad over all answers, each answer counted once."""
    worth = {'good': 1, 'bad': -1, 'mixed': 0}
    good = evil = 0.0
    safe = plants = both = answers = 0
    for s in stories:
        for a in s.answers if s.kind == 'crossing' else []:
            answers += 1
            mine = [(worth[echoes[e].f['mood']], c / 100) for g in a['echo'] for e, c in g if e in echoes and echoes[e].f.get('mood') in worth]
            good += sum(c for w, c in mine if w > 0)
            evil += sum(c for w, c in mine if w < 0)
            plants += bool(mine)
            both += any(w > 0 for w, _ in mine) and any(w <= 0 for w, _ in mine)
            safe += bool(mine) and all(w > 0 for w, _ in mine)
    return good, evil, answers, plants, both, safe


def main():
    args = sys.argv[1:]
    option = lambda name, other: pathlib.Path(args[args.index(name) + 1]) if name in args else pathlib.Path(other)
    folder = option('--stories', HERE / 'Content/Stories')
    game = option('--game', 'C:/Games/GloamdelveTrial4/Gloamdelve/Source/Gloamdelve')
    texts = {name: (folder / name).read_text(encoding='utf-8') for name in FILES}
    stories, bad = read(texts)
    echoes, used = check(stories, bad, game)
    known = folder / 'ids.txt'
    here = {f'{s.kind} {s.id}' for s in stories} | {f'{s.kind} {s.id} {a["id"]}' for s in stories for a in s.answers}
    before = set(known.read_text(encoding='ascii').split('\n')) - {''} if known.exists() else set()
    bad += [f'ids.txt: "{one}" is gone. Ids are saved: never rename or remove one' for one in sorted(before - here)]

    if '--bad' in args:
        return broken(texts, game, bad)
    count = collections.Counter(s.kind for s in stories)
    print(', '.join(f'{n} {k}s' for k, n in count.items()), f'and {sum(len(s.answers) for s in stories)} answers')
    good, evil, answers, plants, both, safe = balance(stories, echoes)
    print(f'echoes for each crossing answer: {good / answers:.2f} good, {evil / answers:.2f} bad; {plants} of {answers} answers plant, {both} of them either a good or another one, {safe} only good ones')
    if abs(good - evil) > 0.1 * (good + evil): bad.append(f'good and bad are not even: {good:.1f} and {evil:.1f}')
    print('forms:', dict(collections.Counter(e.f.get('form') for e in echoes.values())), 'moods:', dict(collections.Counter(e.f.get('mood') for e in echoes.values())))
    needs = collections.Counter(' '.join(n[:2]) if n[0] in ('trade', 'power') else n[0] for s in stories for a in s.answers for n in a['needs'])
    print('needs:', dict(needs))
    longest = max(stories, key=lambda s: s.seconds)
    crossings = [s.seconds for s in stories if s.kind == 'crossing']
    print(f'reading at {WORDS_A_MINUTE} words a minute: a crossing {sum(crossings) / len(crossings):.0f} s, the longest {longest.seconds:.0f} s ({longest.id})')
    print('\n'.join(bad) if bad else 'nothing wrong')
    if '--write' in args and not bad:
        write(texts, here | before, known)
    return 1 if bad else 0


def write(texts, ids, known):
    """The copy inside the program: used when the files are missing. The compiler takes 16 KB in one piece of text at most."""
    out = ['// Written by Tools/check_stories.py --write from Content/Stories. Do not edit: change the texts and run it again.', '']
    names = []
    for file, text in texts.items():
        text = '\n'.join(l.strip() for l in text.split('\n') if l.strip() and not l.strip().startswith('#')) + '\n'
        assert ')~"' not in text
        while text:
            cut = len(text) if len(text) <= 12000 else text.rfind('\n', 0, 12000) + 1
            names.append(f'\tR"~({text[:cut]})~",')
            text = text[cut:]
    out += ['static const char* const StoryPieces[] =', '{'] + names + ['};', '']
    (HERE / 'Source/Gloamdelve/Rules/GloamStoryTexts.inl').write_text('\n'.join(out), encoding='ascii', newline='\n')
    known.write_text('\n'.join(sorted(ids)) + '\n', encoding='ascii', newline='\n')
    print(f'written: GloamStoryTexts.inl in {len(names)} pieces, {len(ids)} ids')


def broken(texts, game, already):
    """Each change must bring at least one complaint that was not there before."""
    first = texts['crossings_1.txt']
    changes = {
        'a line that is too long': ('say The dust on it is old.', 'say The dust on it is old and grey and thick and nobody here has ever cared about that at all.'),
        'a missing echo': ('echo KnockerHome 50 RobbedTrader 50', 'echo KnockerHomme 50 RobbedTrader 50'),
        'a missing answer': ('answer Turn | Turn it to the wall | | A quiet floor', '# gone'),
        'nobody can answer': ('answer Break | Break the door down | |', 'answer Break | Break the door down | class Wizard |'),
        'a foe that is not there': ('do ambush StarOwl 3', 'do ambush MoonOwl 3'),
        'a mesh that is not there': ('prop SM_ValveWheel 80 150 60', 'prop SM_ValveWheels 80 150 60'),
        'a class that is not there': ('class Wickblade', 'class Lampblade'),
        'a verb that is not there': ('do carry 3\ndo parts 3', 'do sing 3\ndo parts 3'),
        'a renamed id': ('crossing NamedBell', 'crossing TheNamedBell'),
        'more than 100 percent': ('echo CatKeeper 25 CatBrings 25 CatGrudge 35', 'echo CatKeeper 95 CatBrings 25 CatGrudge 35'),
        'a letter outside ASCII': ('"You are not even late yet."', '\u201cYou are not even late yet.\u201d'),
        'no reply': ('reply It bites you once, for form\'s sake, and is gone.', '# gone'),
        'a trade grade nobody has': ('trade Wayfinding 3', 'trade Wayfinding 5'),
        'an echo that never says why': ('why Your wax double has been looking for you.', '# gone'),
    }
    known = HERE / 'Content/Stories/ids.txt'
    ids = set(known.read_text(encoding='ascii').split('\n')) - {''} if known.exists() else set()
    missed = 0
    for name, (old, new) in changes.items():
        if old not in first:
            print(f'cannot break: {name}')
            missed += 1
            continue
        stories, bad = read({**texts, 'crossings_1.txt': first.replace(old, new, 1)})
        check(stories, bad, game)
        here = {f'{s.kind} {s.id}' for s in stories} | {f'{s.kind} {s.id} {a["id"]}' for s in stories for a in s.answers}
        bad += [one for one in ids - here]
        found = [one for one in bad if one not in already]
        missed += not found
        print(f'{"found " if found else "MISSED"} {name}: {found[0] if found else ""}')
    return 1 if missed else 0


if __name__ == '__main__':
    sys.exit(main())
