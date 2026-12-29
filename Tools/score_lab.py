"""Render and measure the game's procedural score without starting the engine.

python Tools/score_lab.py                  # all 72 regions, report and listening copies under Saved/ScoreLab
python Tools/score_lab.py OpalMine --floor 156 --seed 827

This compiles the actual FGloamTrack and arrangement sources, with only the
array and maths primitives from the project's existing offline sound lab.
"""
import argparse
import csv
from pathlib import Path
import re
import shutil
import subprocess
import wave

import numpy as np
from sound_lab import read, enum_of, compile_all


def compile_score(work):
    rules = work / "Rules"
    rules.mkdir(exist_ok=True, parents=True)
    types = read("GloamTypes.h")
    voices = read("Rules/GloamVoices.h")
    body = voices.split("// <synth>\n", 1)[1].split("// </synth>", 1)[0]
    layer = re.search(r"enum class EGloamLayer[^{]+\{[^}]+\};", voices)[0]
    region = re.search(r"enum class EGloamBiome[^{]+\{[^}]+\};", types)[0]
    rate = re.search(r"inline constexpr int32 MusicRate = \d+;", voices)[0]
    header = """#pragma once
#include "shim.h"
%s
%s
template <typename T> constexpr int32 GloamCount() { return static_cast<int32>(T::Count); }
template <typename T> constexpr int32 GloamIndex(T V) { return static_cast<int32>(V); }
namespace GloamSynth { %s inline constexpr int32 TitlePlace = GloamCount<EGloamBiome>(); }
%s""" % (region, layer, rate, body)
    (rules / "GloamVoices.h").write_text(header, encoding="utf-8")
    (rules / "GloamScore.h").write_text(read("Rules/GloamScore.h"), encoding="utf-8")
    (work / "score.cpp").write_text(read("Rules/GloamScore.cpp"), encoding="utf-8")
    shutil.copyfile(Path(__file__).parent / "sound_lab" / "shim.h", work / "shim.h")
    (work / "audit.cpp").write_text("""
#include "Rules/GloamScore.h"
#include <cstdlib>
int main(int argc, char** argv)
{
    if (argc != 4) { return 2; }
    const auto Plan = GloamScore::Write(std::atoi(argv[1]), std::atoi(argv[2]), std::atoi(argv[3]));
    std::printf("%d %d %d %u", GloamSynth::MusicRate, Plan.FramesPerBeat, Plan.Beats, Plan.Pattern);
    for (const auto Mix : {GloamScore::Balance(0.f,false), GloamScore::Balance(1.f,false), GloamScore::Balance(1.f,true)})
    {
        std::printf(" %f %f %f %f", Mix.Bed, Mix.Notes, Mix.Pulse, Mix.Boss);
    }
    for (int32 I = 0; I < GloamCount<EGloamLayer>(); ++I)
    {
        const auto Layer = static_cast<EGloamLayer>(I);
        const auto Samples = GloamScore::Render(Plan, Layer);
        if (Samples.Num() != 2 * Plan.FramesPerBar() * GloamScore::Bars(Layer)) { return 3; }
        FILE* File = nullptr;
        if (fopen_s(&File, ("part" + std::to_string(I) + ".pcm").c_str(), "wb") != 0) { return 4; }
        if (std::fwrite(Samples.V.data(), sizeof(int16), Samples.V.size(), File) != Samples.V.size()) { return 5; }
        std::fclose(File);
    }
    return 0;
}
""", encoding="utf-8")
    compile_all(str(work), ["score.cpp", "audit.cpp"])
    return enum_of(types, "EGloamBiome")


def audition(work, region, floor, seed):
    process = subprocess.run([str(work / "lab.exe"), str(region), str(floor), str(seed)], cwd=work,
                             check=True, capture_output=True, text=True)
    values = process.stdout.split()
    rate, beat, beats, pattern = map(int, values[:4])
    mixes = np.array(values[4:], dtype=np.float32).reshape(3, 4)
    stems = [np.fromfile(work / ("part%d.pcm" % i), dtype=np.int16).reshape(-1, 2).astype(np.float32)/32768 for i in range(4)]
    assert all(len(stem) % (beat*beats*4) == 0 for stem in stems), "incomplete cadence"
    rms = [np.sqrt(np.mean(stem**2)) for stem in stems]
    seams = [np.max(np.abs(stem[0] - stem[-1])) / max(.00001, np.max(np.abs(np.diff(stem, axis=0)))) for stem in stems]
    assert min(rms) > .005 and max(rms) < .20, ("unbalanced stem", rms)
    assert max(seams) <= 1.1, ("bad seam", seams)
    # Follow all three mixes for the full period of the interacting 12/16/8/8 bar loops.
    # The listening copy follows the first eight bars of each mix.
    frames = beats * beat * 8
    peak = 0.
    mix = np.zeros((frames, 2), dtype=np.float32)
    blend = np.arange(frames, dtype=np.float32) / frames
    for block in range(6):
        excerpt = []
        for stem in stems:
            start = block * frames % len(stem)
            excerpt.append(stem[start:start+frames] if start+frames <= len(stem)
                           else np.concatenate((stem[start:], stem[:start+frames-len(stem)])))
        for k in range(3):
            full = sum(part * gain for part, gain in zip(excerpt, mixes[k]))
            peak = max(peak, np.max(np.abs(full)))
            if block == 0:
                # Smoothly move from quiet to danger, then to a boss and back.
                a = np.clip((blend - .18) * 8., 0., 1.)
                b = np.clip((blend - .52) * 8., 0., 1.)
                c = np.clip((blend - .85) * 8., 0., 1.)
                mix += full * (1. - a + c, a - b, b - c)[k][:,None]
    assert peak < .99, ("combined level", peak)
    mix *= np.minimum(1., 32. * np.minimum(blend,1.-blend))[:,None]
    return [floor,seed,pattern,round(60*rate/beat,2),beats,round(float(peak),5),
            round(float(max(seams)),5),*[round(float(v),5) for v in rms]], rate, (mix*32767).astype("<i2")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("region", nargs="?")
    parser.add_argument("--seed", type=int, default=827)
    parser.add_argument("--floor", type=int, default=None)
    parser.add_argument("--folder", type=Path, default=Path(__file__).resolve().parents[1]/"Saved"/"ScoreLab")
    args = parser.parse_args()
    folder = args.folder.resolve()
    work = folder / "work"
    names = compile_score(work)
    if args.region and args.region not in names:
        parser.error("Unknown region " + args.region)
    seen = set()
    with (folder / "mixes.csv").open("w", newline="") as csvfile:
        report = csv.writer(csvfile)
        report.writerow("Region Floor Seed Pattern BPM Meter Peak Seam BedRMS NotesRMS PulseRMS BossRMS".split())
        for idx,name in enumerate(names):
            if args.region and name != args.region:
                continue
            floor = args.floor or idx*5+1
            metrics,rate,mix = audition(work, idx, floor, args.seed)
            assert metrics[2] not in seen, "duplicate arrangement"
            seen.add(metrics[2])
            if idx in (0,11,len(names)-1) or args.region:
                _,_,same = audition(work, idx, floor, args.seed)
                _,_,other = audition(work, idx, floor, args.seed + 1)
                _,_,next_floor = audition(work, idx, floor+1, args.seed)
                assert np.array_equal(same,mix), "non-reproducible"
                assert not np.array_equal(other,mix) and not np.array_equal(next_floor,mix), "no variation"
            with wave.open(str(folder / (name+".wav")), "wb") as output:
                output.setparams((2, 2, rate, 0, "NONE", "none"))
                output.writeframes(mix.tobytes())
            report.writerow([name] + metrics)
            print(name,metrics,flush=True)
    print("Verified %d arrangements." % len(seen))


if __name__ == "__main__":
    main()
