"""Makes every sound of the game outside the game, measures it, and says which ones stand out. No Unreal, no files of the game are changed.

    python C:/Games/Gloamdelve/Ahead/Tools/low.py --limit 1500 -- python Tools/sound_lab.py <folder for the results> [families] [part of a name]

families: cue,voice,step,far,murmur,hum,music joined by commas; nothing = all of them.

All sounds are made in code (Rules/GloamSoundBank.cpp, GloamCues5.cpp, GloamCues7.cpp, GloamVoices.cpp); there is nothing to import into Unreal.
This program takes the same code, compiles it alone with a small stand-in for the engine (sound_lab/shim.h), and writes the wav files one can
listen to, table.tsv with all numbers, and a list of what is wrong:

  loud     loudness as the ear weighs it (K weighting of ITU-R BS.1770, the loudest 400 ms, or the whole of a shorter sound) of the sound as it is
           played in the game, with its volume, in LUFS. 0 dB of the volume sliders.
  peak     highest point, with its volume, dB
  start    first sample; end: last sample; a click when it is far from zero
  seam     of loops: the step from the last to the first sample against the largest step within
  alike    of a set of variants: how alike the two closest are (0..1, spectrum over time); above 0.9995 they are the same sound
"""
import ctypes
import csv
import glob
import os
import re
import subprocess
import sys
import wave

import numpy as np
from scipy.signal import lfilter, resample_poly, spectrogram

HERE = os.path.dirname(os.path.abspath(__file__))
SOURCE = os.path.join(os.path.dirname(HERE), "Source", "Gloamdelve")


def read(name):
    with open(os.path.join(SOURCE, name), encoding="utf-8-sig") as handle:
        return handle.read()


def enum_of(text, name):
    body = re.search(r"enum class %s\b[^{]*\{(.*?)\};" % name, text, re.S)[1]
    body = re.sub(r"//[^\n]*", "", body)
    return [w.split("=")[0].split()[0] for w in body.split(",") if w.strip() and not w.strip().startswith("Count")]


def prepare(work):
    types, below = read("GloamTypes.h"), read("Rules/GloamBelowSave.h")
    for folder in ("Rules", "Misc"):
        os.makedirs(os.path.join(work, folder), exist_ok=True)
    enums = "\n".join(m[0] for m in re.finditer(r"^enum class \w+ : uint8\s*\{.*?\};", types + "\n" + below, re.S | re.M))
    write = lambda name, text: open(os.path.join(work, name), "w", encoding="utf-8").write(text)
    write("GloamTypes.h", '#pragma once\n#include "shim.h"\n%s\ntemplate <typename T> constexpr int32 GloamCount() { return static_cast<int32>(T::Count); }\n'
          "template <typename T> constexpr int32 GloamIndex(T V) { return static_cast<int32>(V); }\n" % enums)
    rule = re.search(r"enum class ERule : uint8\s*\{.*?\};", read("Rules/GloamConditions.h"), re.S)[0]
    write("Rules/GloamConditions.h", "#pragma once\n#include \"GloamTypes.h\"\nnamespace GloamConditions { %s }\n" % rule)
    hums = read("Rules/GloamHums.h")
    hums = re.sub(r"\tEGloamHum Find\(.*|\tEGloamPhrase FindPhrase\(.*", "", hums)
    write("Rules/GloamHums.h", hums)
    write("Rules/GloamVoices.h", read("Rules/GloamVoices.h"))
    write("Rules/GloamScore.h", read("Rules/GloamScore.h"))
    # The instrument selector for short phrases follows each port's underlying stone kit.
    # Extract just the two biome IDs, so this sample tool does not need layout and colour APIs.
    ports = re.findall(r'{ B::(\w+), TEXT\("[^"]+"\), B::(\w+),', read("Rules/GloamAtlas.cpp"))
    cases = "".join("case B::%s: return B::%s;\n" % pair for pair in ports)
    write("Rules/GloamAtlas.h", '#pragma once\n#include "GloamTypes.h"\nnamespace GloamAtlas { using B = EGloamBiome; inline constexpr int32 OldRegions = GloamIndex(B::AshQuay); '
          'inline B Stone(B Place) { switch(Place) { %s default: return Place; } } }\n' % cases)
    write("GloamVoices.h", '#pragma once\n#include "Rules/GloamVoices.h"\n')
    write("Misc/AutomationTest.h", "#define WITH_DEV_AUTOMATION_TESTS 0\n")
    # The bank: only what makes samples.
    head = re.search(r"namespace GloamSynth\s*\{.*?\n\}", read("Rules/GloamSoundBank.h"), re.S)[0]
    code = read("Rules/GloamSoundBank.cpp")
    even = re.search(r"\tfloat EvenLevel\(.*?\n\t\}", code, re.S)[0]
    write("GloamSoundBank.cut.h", '#pragma once\n#include "Rules/GloamVoices.h"\nenum class EGloamLoop : uint8 { Title, UpperFloors, LowerFloors, Boss, Count };\n%s\n'
          "float EvenLevel(const TArray<int16>& Samples, int32 Rate);\n" % head)
    write("bank.cpp", '#include "GloamSoundBank.cut.h"\n%s\n%s\n' % (code[code.index("int32 GloamSynth::Variants"):code.index("TArray<int16> GloamSynth::BakeLoop")], even))
    units = ["bank.cpp"]
    for name in ["GloamVoices.cpp", "GloamScore.cpp"] + sorted(os.path.basename(p) for p in glob.glob(os.path.join(SOURCE, "Rules", "GloamCues*.cpp"))):
        write(name, read("Rules/" + name))
        units.append(name)
    # The tunes of a floor hang on tables of GloamHums.cpp, which needs the dice of the game. They are left out here: the test Gloamdelve.Sound.Tunes has them.
    write("rest.cpp", '#include "Rules/GloamVoices.h"\nGloamHums::FTune GloamHums::TuneOf(int32) { return FTune(); }\n')
    units.append("rest.cpp")
    names = lambda label, words: "static const char* %s[] = { %s };\n" % (label, ", ".join('"%s"' % w for w in words))
    voices = read("Rules/GloamVoices.h")
    write("names.inl", names("CueNames", enum_of(types, "EGloamCue")) + names("FoeNames", enum_of(types, "EGloamFoeKind")) + names("VoiceNames", enum_of(types, "EGloamVoice"))
          + names("SurfaceNames", enum_of(types, "EGloamSurface")) + names("FolkNames", enum_of(types, "EGloamFolk")) + names("BiomeNames", enum_of(types, "EGloamBiome"))
          + names("FarNames", enum_of(voices, "EGloamFar")) + names("LayerNames", enum_of(voices, "EGloamLayer")) + names("HumNames", enum_of(hums, "EGloamHum")))
    for name in ("shim.h", "main.cpp"):
        with open(os.path.join(HERE, "sound_lab", name), encoding="utf-8") as handle:
            write(name, handle.read())
    return units + ["main.cpp"]


def compile_all(work, units):
    tools = sorted(glob.glob("C:/Program Files (x86)/Microsoft Visual Studio/2022/BuildTools/VC/Auxiliary/Build/vcvars64.bat") + glob.glob("C:/Program Files/Microsoft Visual Studio/2022/*/VC/Auxiliary/Build/vcvars64.bat"))
    if not tools:
        sys.exit("no Visual Studio compiler found")
    with open(os.path.join(work, "make.bat"), "w") as handle:
        handle.write('@call "%s" >nul\n@cd /d "%s"\n@cl /nologo /std:c++20 /O2 /EHsc /fp:fast /W3 /wd4244 /wd4267 /wd4305 /I. %s /Fe:lab.exe\n' % (tools[0], work, " ".join(units)))
    done = subprocess.run([os.path.join(work, "make.bat")], capture_output=True, text=True, shell=True)
    if done.returncode or not os.path.exists(os.path.join(work, "lab.exe")):
        sys.exit("does not compile:\n" + done.stdout[-6000:] + done.stderr[-2000:])


def weigh(x, rate):
    """K weighting at 48000 a second."""
    if rate != 48000:
        x = resample_poly(x, 48000 // np.gcd(48000, rate), rate // np.gcd(48000, rate), axis=0)
    x = lfilter([1.53512485958697, -2.69169618940638, 1.19839281085285], [1.0, -1.69065929318241, 0.73248077421585], x, axis=0)
    return lfilter([1.0, -2.0, 1.0], [1.0, -1.99004745483398, 0.99007225036621], x, axis=0)


def loudness(x, rate, play):
    k = np.sum(weigh(x, rate) ** 2, axis=1)
    block, hop = 19200, 2400
    if len(k) <= block:
        most = np.sum(k) / max(len(k), 9600)          # a click is not as loud as a tone of the same height
    else:
        total = np.concatenate([[0.0], np.cumsum(k)])
        most = max((total[i + block] - total[i]) / block for i in range(0, len(k) - block + 1, hop))
    return -0.691 + 10 * np.log10(max(most, 1e-12)) + 20 * np.log10(max(play, 1e-6))


def shape_of(x, rate):
    _, _, s = spectrogram(x[:, 0], rate, nperseg=512, noverlap=256)
    s = np.log10(s + 1e-9)
    bands = np.array_split(s[1:], 24)
    return np.array([b.mean(axis=0) for b in bands])


def alike(a, b):
    n = max(a.shape[1], b.shape[1])
    pad = lambda m: np.pad(m, ((0, 0), (0, n - m.shape[1])), constant_values=-9.0)
    a, b = pad(a).ravel(), pad(b).ravel()
    a, b = a - a.mean(), b - b.mean()
    return float(a @ b / (np.linalg.norm(a) * np.linalg.norm(b) + 1e-9))


def main():
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    out = os.path.abspath(sys.argv[1])
    work = os.path.join(out, "work")
    os.makedirs(work, exist_ok=True)
    compile_all(work, prepare(work))
    subprocess.run([os.path.join(work, "lab.exe"), out] + sys.argv[2:4], check=True)
    rows, shapes, bad = [], {}, []
    with open(os.path.join(out, "index.tsv")) as handle:
        for family, name, variant, rate, channels, play, loop, file in csv.reader(handle, delimiter="\t"):
            rate, channels, play = int(rate), int(channels), float(play)
            with wave.open(os.path.join(out, file)) as sound:
                x = np.frombuffer(sound.readframes(sound.getnframes()), dtype="<i2").reshape(-1, channels) / 32768.0
            peak = float(np.abs(x).max())
            row = dict(family=family, name=name, variant=int(variant), seconds=len(x) / rate, loud=loudness(x, rate, play), peak=20 * np.log10(max(peak * play, 1e-6)),
                       start=float(np.abs(x[0]).max()), end=float(np.abs(x[-1]).max()), seam=0.0, alike=0.0)
            if loop == "1":
                steps = np.abs(np.diff(x, axis=0))
                # Against the usual large steps, not the one largest: a single snap somewhere must not hide a click at the seam.
                row["seam"] = float((np.abs(x[0] - x[-1]) / np.maximum(np.percentile(steps, 99.9, axis=0), 1e-5)).max())
            else:
                shapes.setdefault((family, name), []).append(shape_of(x, rate))
            rows.append(row)
    for row in rows:
        group = shapes.get((row["family"], row["name"]), [])
        if len(group) > 1:
            row["alike"] = max(alike(group[a], group[b]) for a in range(len(group)) for b in range(a))
    with open(os.path.join(out, "table.tsv"), "w") as handle:
        handle.write("\t".join(rows[0]) + "\n")
        for row in rows:
            handle.write("\t".join("%.3f" % v if isinstance(v, float) else str(v) for v in row.values()) + "\n")
    print("%d sounds" % len(rows))
    for family in dict.fromkeys(r["family"] for r in rows):
        of = [r for r in rows if r["family"] == family]
        loud = np.array([r["loud"] for r in of])
        print("%-7s %4d  loud %.1f to %.1f, middle %.1f; longest %.1f s" % (family, len(of), loud.min(), loud.max(), np.median(loud), max(r["seconds"] for r in of)))
        for name in dict.fromkeys(r["name"] for r in of):
            some = [r for r in of if r["name"] == name]
            one = [r["loud"] for r in some]
            if max(one) - min(one) > 4.0: bad.append("%s %s: variants are %.1f dB apart" % (family, name, max(one) - min(one)))
            if any(r["start"] > 0.02 or r["end"] > 0.006 for r in some) and not some[0]["seam"]: bad.append("%s %s: starts or ends with a click" % (family, name))
            if any(r["seam"] > 1.0 for r in some): bad.append("%s %s: the loop closes with a click (%.1f)" % (family, name, max(r["seam"] for r in some)))
            if some[0]["alike"] > 0.9995: bad.append("%s %s: two variants sound the same (%.3f)" % (family, name, some[0]["alike"]))
    print("\n".join(bad) if bad else "nothing stands out")


if __name__ == "__main__":
    main()
