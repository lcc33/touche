# Touche Asset Manifest

This file tracks which downloaded assets are ready to use, which need cleanup, and which still need license/source confirmation.

## Ready For Prototype

| Asset | Path | Status | Notes |
| --- | --- | --- | --- |
| Tractor / mower placeholder | `assets/models/Tractor.glb` | Ready | Valid glTF 2.0 binary. Contains 1 scene, 1 node, 1 mesh, 1 material, 1 embedded image, and no animations. Good as the first mower/vehicle placeholder. |
| Grass texture | `assets/textures/Grass001_1K-JPG_Color.jpg` | Ready | 1024x1024 color texture. Use for garden ground. |
| Dirt / ground texture | `assets/textures/Ground082S_1K-JPG_Color.jpg` | Ready | 1024x1024 color texture. Use for soil or bare ground. |
| Alternate ground texture | `assets/textures/Ground103_1K-JPG_Color.jpg` | Ready | 1024x1024 color texture. Use as another ground variation. |
| Paving stones texture | `assets/textures/PavingStones148_1K-JPG_Color.jpg` | Ready | 1024x1024 color texture. Use for garden path. |
| Wood texture | `assets/textures/WoodFloor007_1K-JPG_Color.jpg` | Ready | 1024x1024 color texture. Use for fence/shed placeholder material. |
| Kenney prototype textures | `assets/textures/PNG/` | Ready | 85 PNG files across color variants. Good for placeholder UI/material tests. |
| Lawn mower loop | `assets/audio/440589__ursenfuns__electric-lawn-mower-loop.wav` | Ready | WAV, stereo, 48 kHz, 16-bit, about 4.57 seconds. Good first mower loop. |
| Short grass footsteps | `assets/audio/464609__d001447733__grass_footsteps.wav` | Ready | WAV, stereo, 44.1 kHz, 16-bit, about 1.34 seconds. Best first footstep test sound. |
| Summer ambience | `assets/audio/370976__waweee__summer-ambience.wav` | Ready | WAV, stereo, 48 kHz, 24-bit, about 60.52 seconds. Good ambience candidate. |

## Usable, But Review First

| Asset | Path | Status | Notes |
| --- | --- | --- | --- |
| Long garden ambience | `assets/audio/441961__emile99__ambience-outdoors-garden.wav` | Usable with cleanup | WAV, stereo, 48 kHz, 24-bit, about 312.4 seconds, 85.84 MB. Probably too large for first builds. Trim or replace later. |
| Walking on grass/leaves | `assets/audio/445616__cllari__owi_walking-on-grass-or-leaves.wav` | Usable with cleanup | WAV, stereo, 44.1 kHz, 24-bit, about 30.7 seconds. Could be cut into individual steps. |
| Wind ambience | `assets/audio/850414__newlocknew__wind_winterevening-in-the-yardwind-in-the-treesbushesfencegusts.wav` | Usable with cleanup | WAV, stereo, 48 kHz, 16-bit, about 170.19 seconds, 31.16 MB. Good for resting/sky mood, but long. |
| Unknown `mr` audio | `assets/audio/857655__audiomirage__mr.wav` | Needs audition | WAV, stereo, 44.1 kHz, 16-bit, about 35.09 seconds. Filename does not explain content. Listen before using. |
| Freesound walking MP3 | `assets/audio/freesound_community-walking-on-grass-70519.mp3` | Usable with verification | Has a valid MPEG audio frame header. Keep as backup footstep audio, but prefer WAV for the first prototype. |

## License / Attribution State

| Source | Local Evidence | Status |
| --- | --- | --- |
| Kenney prototype textures | `assets/licenses/License.txt` | Confirmed CC0. |
| ambientCG-style PBR materials | No local license file found for these materials. | Add source/license notes before release. |
| Freesound audio | File IDs are present in filenames, but no per-file license notes are present. | Add source/license notes before release. |
| Tractor model | No source/license note found. | Add source/license notes before release. |

## Missing Before Art Pass

- Character model.
- Character idle animation.
- Character walking animation.
- Character resting or lying-down animation.
- Garden props such as trees, bushes, flowers, fence pieces, shed, rocks, and tools.
- Skybox or sky texture.

## Recommended First Runtime Assets

Use only these in the first C++ prototype:

- `assets/models/Tractor.glb`
- `assets/textures/Grass001_1K-JPG_Color.jpg`
- `assets/textures/PavingStones148_1K-JPG_Color.jpg`
- `assets/textures/WoodFloor007_1K-JPG_Color.jpg`
- `assets/audio/440589__ursenfuns__electric-lawn-mower-loop.wav`
- `assets/audio/464609__d001447733__grass_footsteps.wav`
- `assets/audio/370976__waweee__summer-ambience.wav`

Keep the larger ambience files out of the first build until we decide how audio streaming will work.
