# Build Gloamdelve 2.0

[Release files](https://github.com/SourcePointSecurity/Gloamdelve/releases/tag/v2.0) · [Install the Windows game](RELEASE_2_0.md#install-the-20-package) · [Player guide](2_0/README.md) · [Films](2_0/Films.md)

To **play**, use the [Windows x64 installer](https://github.com/SourcePointSecurity/Gloamdelve/releases/download/v2.0/Install-Gloamdelve.bat). The steps below are for working on the C++ project. The public source omits Epic’s sample assets and the animation clips derived from them. The Windows release includes the animations.

## Choose your files

Start with the [v2.0 checkout](https://github.com/SourcePointSecurity/Gloamdelve/tree/v2.0). It contains the C++ targets and module, project settings, the starter map, text data, splash, tools and documentation. The large assets are attached to the [same release](https://github.com/SourcePointSecurity/Gloamdelve/releases/tag/v2.0).

| Goal | Files | Download | Extracted |
| --- | --- | ---: | ---: |
| Compile the game module | Source checkout and Unreal Engine 5.9 | — | — |
| Load project content in Unreal | All 12 `Project-art-2.0-01.zip` through `Project-art-2.0-12.zip` | 16.59 GB | 18.73 GB |
| Edit the original models and textures | All 7 `Project-sources-2.0-01.zip` through `Project-sources-2.0-07.zip` | 11.70 GB | 11.78 GB |

The 19 project ZIPs are **independent archives**. Each contains different files. Keep about 59 GB available for both sets of archives and their contents, plus space for Unreal, the checkout, derived data, compiler output and any build you package. The numbered `.zip.001` through `.008` files form the separate playable Windows download.

## Prepare the project

### Automatic asset setup

From a fresh checkout with Python 3.10 or newer, download and install the 12 content archives with this command.

```powershell
python -B Tools/release/get_project.py --cache ../gloamdelve-cache
```

Add `--with-art` to include all seven authoring archives. [The helper](../Tools/release/get_project.py) uses curl over HTTPS for missing archives, resumes interrupted transfers and checks sizes, SHA-256 values and paths against the [pinned inventory](../Tools/release/project-2.0.tsv). Run again after an interruption. It keeps matching files, including text and JSON files that differ only by LF or CRLF line endings. It stops if it finds conflicting local edits. Preserve your changes and use a fresh checkout to resolve a conflict.

- `--verify-only` downloads and checks the selected archives without extracting them.
- `--offline` uses only ZIPs already in the cache.
- `--project PATH` installs into another checkout.

For a playable rebuild, use `--with-art`. Follow steps 2 and 5 below for the engine, build tools and character resources.

### Manual setup

1. Use a short local folder on Windows. Clone the release tag or download its [source ZIP](https://github.com/SourcePointSecurity/Gloamdelve/archive/refs/tags/v2.0.zip) and extract it.
2. Install Unreal Engine 5.9 and its supported Windows C++ toolchain and SDK. The [project file](../Gloamdelve.uproject) enables Enhanced Input, Niagara and the editor’s Python plug-in. Blender 5.3 is used for art authoring.
3. Download the project archives for your task. Compare each file’s SHA-256 with [SHA256SUMS.txt](https://github.com/SourcePointSecurity/Gloamdelve/releases/download/v2.0/SHA256SUMS.txt) before extraction. In PowerShell, run `Get-FileHash -Algorithm SHA256 -Path .\Project-*-2.0-*.zip` in the download folder.
4. Extract **each** project ZIP into the folder containing `Gloamdelve.uproject`. Merge the folders from the archives. Check that `Content/Icons`, `Content/Meshes` and `Content/Textures` sit directly under the project’s `Content`. The optional authoring files go under `Art`. Use a fresh checkout so extraction preserves any art edits in your working copy.
5. For character work, add Epic’s Mannequins from a matching Unreal Third Person template under `Content/Characters/Mannequins`. Keep the skeleton and animation folder layout intact. Read [animation limits](#animation-and-art-limits) before attempting a cook.

## Compile on Windows

Open PowerShell in the project root. Point the prompt at the Unreal installation folder containing the `Engine` directory.

```powershell
$engineHome = Read-Host 'Unreal Engine 5.9 installation folder'
$build = Join-Path $engineHome 'Engine\Build\BatchFiles\Build.bat'
$project = (Resolve-Path -LiteralPath '.\Gloamdelve.uproject').Path
& $build Gloamdelve Win64 Shipping "-Project=$project" -WaitMutex -MaxParallelActions=2
if ($LASTEXITCODE -ne 0) { throw 'Shipping compilation failed' }
```

This compiles the Windows Shipping executable. Cooking content and packaging a standalone game are separate steps. For editor work, use the same variables in that PowerShell session.

```powershell
& $build GloamdelveEditor Win64 Development "-Project=$project" -WaitMutex -MaxParallelActions=2
if ($LASTEXITCODE -ne 0) { throw 'Editor compilation failed' }
```

After a successful editor build, open `Gloamdelve.uproject`. The startup map is `/Game/Maps/L_Delve`. The game creates its floor at runtime, so the map itself looks sparse. The Unreal Automation tests are grouped under `Gloamdelve`. Tests that load excluded assets need those dependencies restored.

## Package a playable Windows build

Use the **19 archives** and the [animation rebuild](ANIMATIONS_2_0.md) for a playable local build. The artwork files supply inputs to the animation tools. If you installed only the 12 Unreal archives, run the helper again with `--with-art`. Complete the editor build, verify the 358 imported clips and close the editor. Keep the engine installation folder in `$engineHome` from the compile step. Run the following commands from the project root in PowerShell 7.3 or newer.

```powershell
& .\Tools\vigil_package.ps1 -Config Shipping -Tag Local2 -GameOnly -EngineHome $engineHome -Workers 2
$game = (Resolve-Path -LiteralPath '.\Saved\VigilStage_Local2\Windows').Path
python -B Tools/check_release.py "$game" --files --stage
```

Start **`Saved\VigilStage_Local2\Windows\Gloamdelve.exe`**. Keep the two subfolders beside the launcher. A normal launch uses your regular Gloamdelve profile. [Back up existing saves](RELEASE_2_0.md#moving-from-10) before opening them in a different build.

For an isolated two-launch test, install Pillow and run the following command. It simulates controller inputs, creates a disposable hero and checks save recovery. Leave `--stage` off when checking the full player download.

```powershell
python -B Tools/check_release.py "$game" --stage --pad --keep --size 1920x1080 --cap 36
```

The packaging log is `Saved\VigilPackage_Local2.log`. Use a fresh tag for each run. The script refuses to overwrite a previous staging folder or log. The `-GameOnly` option builds a playable development copy in Shipping configuration. It skips the production assembly step that adds manuals, pictures and third-party notices. [Download the finished guide and films](https://github.com/SourcePointSecurity/Gloamdelve/releases/download/v2.0/Gloamdelve-2.0-Player-Guide.zip) separately. Keep development builds local.

## Animation and art limits

- **Epic content.** The source archives omit `Content/Characters`, `Content/Bodies/Clips`, `Art/Bodies/Work` and the derived `Art/Bodies/A_*.fbx` animation files. Adding the template supplies the original sample assets. Follow [Rebuilding the 358 animations](ANIMATIONS_2_0.md) to generate the game-specific clips locally. See [the body import script](../Tools/ue_bodies.py) for the expected structure.
- **Art tools.** Use the supplied Unreal assets for existing content. Some older Blender helpers expect inputs from the development workspace under `Ahead/V6`. The two spear meshes required by the alternate grip tool are included. Other historical work folders are absent. The public authoring archives include the exported meshes, textures and manifests. Check source paths before using Unreal’s reimport command.
- **Release tools.** The [packaging script](../Tools/vigil_package.ps1) supports the local build above. The separate [release assembly tool](../Tools/release/make_release.py) expects generated guides, captures and tool settings from the production project. The playable download includes all five finished offline guides.

## What was verified

The Windows download uses the Shipping executable compiled from the public C++ checkout and game data cooked from the complete development project. All 627 Unreal tests passed on the development project.

A separate checkout was tested with the 19 project archives and a local UE 5.9 Third Person template. The editor compiled, Blender generated all 358 clips and Unreal imported them. All 627 tests passed again. Four reported a timeout from the editor’s internet check. The Shipping build cooked with zero errors and six warnings where project graphics settings took precedence over scalability presets. The resulting game launched twice at 1920 × 1080 and passed 24 simulated controller transitions, save loading and recovery. This verifies a playable rebuild. The rebuilt files can differ from the distributed game.

The 12 Unreal content archives hold 19,789 files and the seven authoring archives hold 12,445 files. All 32,234 entries passed a decompression and CRC check. Their sizes and CRCs also matched the originals in a second pass. All 19 archive hashes were recomputed. See [release verification](RELEASE_2_0.md#verification-and-known-limits) for the tested game features.

## Publish a guide from the Windows package

[The website branch](https://github.com/SourcePointSecurity/Gloamdelve/tree/gh-pages) holds the public site. To export its five companion manuals into a fresh folder, use Node.js with Playwright and Chromium available to [the export script](../Tools/release/web_book.js).

```powershell
node Tools/release/web_book.js "D:/Games/Gloamdelve 2.0" "../site/book"
```

Adjust the folder paths to your installation. The output folder must be named `book`. The navigation links expect the site’s `index.html` one directory above it. Add `--original` to keep the packaged high-resolution previews. To resume an interrupted export from the same version, add `--resume`.

To regenerate the searchable reference, install Python dependencies `markdown-it-py` and `beautifulsoup4`, then run `python Tools/release/web_reference.py "../site"`. That command reads the Markdown guide, the site data and the exported field guide. It writes the HTML and search index into the site's `reference` directory.

## Credits and reuse

The project provides source for inspection without an open-source license for the game code and artwork. Ask before reusing them. [LICENSES.txt](../LICENSES.txt) contains the engine attribution and bundled third-party notices. For the earlier edition, use the [1.0 checkout](https://github.com/SourcePointSecurity/Gloamdelve/tree/v1.0) with its [own release files](https://github.com/SourcePointSecurity/Gloamdelve/releases/tag/v1.0).
