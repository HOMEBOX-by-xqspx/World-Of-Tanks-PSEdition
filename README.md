# World of Tanks Legacy — PlayStation 3

A native PlayStation 3 homebrew project inspired by World of Tanks 0.8.2, with offline battles, controller support, a garage, vehicle research, and an RSX renderer.

This repository contains the game's C++ code, shaders, asset conversion tools, build scripts, localization, and host checks. Original World of Tanks client files, converted game assets, SDKs, and compiled packages are supplied separately.

## Current version

The active build profile is **RSX316**, including the **Memory364** changes dated December 12, 2026. Package title: **World of Tanks Legacy**. Title ID: **WOTL00001**.

- 253 vehicle records across the USSR, Germany, USA, France, UK, and China, based on the 0.8.2 client. This includes archival and premium entries; availability varies by vehicle.
- 1,808 loadouts and 1,670 research nodes, with garage selection, modules, an offline economy, and compatible career saves.
- Six maps: Murovanka, Prokhorovka, Malinovka, Himmelsdorf, Redshire, and Westfield. Manual and random map selection are supported.
- Configurable offline battles from 3 vs. 3 to 10 vs. 10, with mixed bot vehicles, navigation, combat tactics, and spectator controls.
- Russian and English UI, mandatory language selection on first launch, and a saved language preference.
- Native adaptation of original UI elements, battle effects, audio, water rendering, and destructible vegetation and fences.
- Memory364 streams texture reads in 48 KiB chunks, uploads environment geometry in batches, and releases CPU geometry that is no longer needed.

The rendering target is **1280 × 720, 16:9**, with a **30 FPS cap**, within the PS3's 256 MiB XDR and 256 MiB RSX memory budgets. The cap does not establish a sustained 30 FPS on hardware.

## Validation status and limitations

Before this source export, Memory364 passed the recorded host checks and PPU build. The host work included 160 scenarios covering six maps, ten tiers, different team sizes, and memory pressure. A local GNPDRM package was produced successfully.

The latest Memory364 package still requires the owner's PS3 verification. Host checks and compilation are separate from RPCS3 and physical-console testing. Earlier map loading failures must not be described as fixed until new console logs confirm the result.

Collision for complex buildings and arches uses approximations. Full original building destruction, all original visual effects, and exact Scaleform behavior are outside the current implementation. ActionScript is not executed. China's four premium records have no original 0.8.2 tech tree or starter tank.

## Repository layout

| Path | Contents |
| --- | --- |
| `PS3Native/WoTLegacy/Engine/` | Terrain, meshes, resource paths, localization, and language persistence |
| `PS3Native/WoTLegacy/Renderer/` | RSX rendering, gameplay integration, UI, bots, and native host checks |
| `PS3Native/WoTLegacy/` | Additional game, AI, physics, input, and audio source directories |
| `PS3Native/WoTLegacy/Shaders/` | RSX Cg vertex and fragment shader sources |
| `PS3Native/WoTLegacy/BuildSupport14/` | CMake project and package metadata |
| `PS3Native/WoTLegacy/UI/` | Current bilingual bot chat and nickname workbook |
| `Tools/Build14/` | Build orchestration, conversion, localization, and regression scripts |
| `Tools/WoTAssetConverter/` | Original-format readers and runtime asset preparation tools |
| `Tools/Audio28/extract.py` | Audio extraction helper; decoder binaries are external |

**RSX316 is the active profile.** This source distribution omits historical build wrappers, internal reports, and development journals. Build directly with the Python entry point described below.

## Build environment

The provided build workflow runs on Windows. Set up these dependencies separately:

- Python **3.11 or newer** (`hashlib.file_digest` is used by the map tools).
- Python packages `numpy` and `Pillow`.
- CMake **3.20 or newer** and Ninja, available on `PATH`.
- A compatible PS3DK installation at `Tools/PS3DK/`, including `setup.cmd`, PPU/SPU compilers, the CMake integration, and packaging tools.
- The SDK's `rsx-cg-compiler`, supporting `sce_vp_rsx`, `sce_fp_rsx`, and `--emit-container`.
- For audio preparation, `vgmstream-cli.exe` and its runtime dependencies at `Tools/Audio28/vgmstream/`.
- For the provided Windows host checks, Visual Studio or Visual Studio Build Tools with the C++ toolchain and `vswhere`.

Install the Python dependencies from the repository root:

```powershell
python -m pip install -r requirements.txt
```

The SDK and third-party executable tools are not bundled. Existing scripts expect the directory layout above. Initialize the SDK environment in a Windows Command Prompt before building.

## Local game data

Provide your own original 0.8.2 client files locally at:

```text
OriginProject/WorldOfTanks/Client_0.8.2/res/
```

The pipeline uses selective extraction under `OriginProject/WorldOfTanks/Extracted/`, preserving the original paths. Do not edit the source client.

This source snapshot deliberately omits:

- `PS3Native/WoTLegacy/Assets/Runtime/` base runtime assets.
- `PS3Native/WoTLegacy/Build/`, including the prepared RSX316 package resources.
- Conversion reports and caches required by some preparation steps, including `Reports/maps356_conversion.json`.
- Original images, fonts, meshes, audio, package artwork, and client archives.

**A fresh clone is not a one-command playable build.** The current incremental workflow depends on prepared runtime resources. Use the conversion scripts in `Tools/Build14/` and `Tools/WoTAssetConverter/` to prepare your own data, or restore your existing local asset cache and its matching reports.

For the established incremental path, restore the complete prepared RSX316 resource tree to:

```text
PS3Native/WoTLegacy/Build/RSX316/package_assets/USRDIR/
    Model/
    Texture/
    Sound/
    Map/
    Data/
    Shader/
```

Save and Log directories are used at runtime. Map resources use per-map namespaces while shared vehicles, UI, and sound remain shared.

Optional package artwork can be supplied locally in `PKGpng/` as `ICON0.PNG`, `PIC1.PNG`, and `SND0.AT3`. It is not part of this source export. A custom loading-artwork configuration can be based on `Tools/Build14/loading30_sources.example.json`.

## Build commands

Open a Windows Command Prompt (`cmd.exe`) in the repository root. Initialize the SDK, select RSX316, and check the external tools in the same terminal:

```bat
call Tools\PS3DK\setup.cmd
set WOT_STAGE=24
set WOT_PERF=17
set WOT_OBJECT_FLIP_V=0
set WOT_DUAL_BAKE=0
if not exist Reports mkdir Reports
if not exist Temp mkdir Temp
python -u Tools\Build14\build.py check
```

If SDK setup and the tool check succeed, build with a complete, matching RSX316 asset cache in place:

```bat
python -u Tools\Build14\build.py resume > Reports\stage316_resume.log 2>&1
echo Exit code: %ERRORLEVEL%
```

The build log is written to `Reports/stage316_resume.log`. The final package is:

```text
PS3Native/WoTLegacy/Build/RSX316/wot_rsx316.gnpdrm.pkg
```

Back up any package you want to keep before rebuilding: the build workflow replaces the package outputs. On successful final-package validation, RSX316 removes only the newly generated unsigned intermediate package.

The full preparation entry point is:

```bat
python -u Tools\Build14\build.py all
```

Use it only after supplying the required original data and base runtime inputs. It does not replace every historical preparation step or automatically reconstruct the full multi-map cache. The map converter has a separate explicit conversion mode in `Tools/Build14/maps356.py`. Review its inputs before running it. The `pkg` mode in `build.py` also performs asset conversion; it is not a packaging-only shortcut. Avoid `clean` when reusing prepared data.

## Host checks and translation

With the MSVC C++ tools installed, the targeted Memory364 host regression can be run with:

```powershell
New-Item -ItemType Directory -Force Reports, Temp | Out-Null
python Tools/Build14/test_memory364.py
```

Its log is written to `Reports/stage316_memory364_host.log`. Other native checks are included alongside the game sources; their asset and compiler requirements vary.

English translations are maintained in `Tools/Build14/Localization363/en.json`. The `languages363.py` preparation step generates `Engine/LanguageData363.hpp` and checks coverage and formatting placeholders. Add a translation whenever adding a Russian UI string; keep the coverage checks enabled.

## Development notes

Preserve existing vehicle IDs, save migrations, resource namespaces, and the active RSX316 build profile. Keep the white gun-direction aiming point. Treat host timing results separately from console FPS measurements. Include the map, team size, selected vehicle, and relevant runtime log when reporting a loading or gameplay problem.

Do not commit SDKs, original game files, converted assets, saves, logs, build directories, or packages. The included `.gitignore` covers these local inputs and outputs.

## Rights and licensing

World of Tanks and its original content belong to their respective rights holders. This is an unofficial homebrew project with no affiliation or endorsement implied. Original client resources and external tools are not distributed here.

This export does not assign a new license to the source code or grant rights to original game content. No project-wide open-source license has been selected in this snapshot. Any external components you obtain separately retain their own licenses.

## Preparing the GitHub repository

Upload the **contents of this folder** as the repository root, so that this README appears on the main page. Keep large game data and packages outside Git history.

If using Git from this folder, initialize and review the local commit first:

```powershell
git init
git add .
git status --short
git diff --cached --stat
git commit -m "Add RSX316 Memory364 source snapshot"
git branch -M main
```

Create an empty GitHub repository without an initial README, license, or gitignore, then add its actual URL and push:

```powershell
git remote add origin https://github.com/YOUR-USERNAME/YOUR-REPOSITORY.git
git push -u origin main
```

Replace the example URL with your repository URL. This prepared export has not been published or pushed automatically.
