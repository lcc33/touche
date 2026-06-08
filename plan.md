# Touche - Development Plan

## Game Idea

Touche is a small, gentle 3D lawn mowing game. The player controls a character in a garden, mows patches of grass, manages tiredness, and rests by lying on the grass while looking up at the sky.

The first version should be tiny, playable, and complete:

- Walk around a small garden.
- Push or ride a lawn mower.
- Grass changes from long to cut when mowed.
- Stamina drops while mowing or sprinting.
- When tired, the character rests on the grass.
- Resting shifts the camera toward the sky and slowly restores stamina.
- Support keyboard and mouse.
- Support controller.

## Recommended Tech Stack

Because this is your first C++ project, start with a lightweight game library instead of a full engine.

Recommended:

- C++17 or C++20
- raylib for windowing, rendering, input, audio, models, textures, and simple 3D
- CMake for building
- vcpkg or manual raylib install for dependencies
- Blender for checking and editing 3D models
- Audacity for trimming sound effects

Why raylib:

- It is beginner-friendly.
- It supports 3D.
- It has keyboard, mouse, and gamepad APIs.
- It keeps the code close to C++, so you learn the language instead of only learning editor tooling.

Useful raylib references:

- https://www.raylib.com/
- https://www.raylib.com/examples.html
- https://www.raylib.com/examples/core/loader.html?name=core_input_gamepad

## Project Folder Structure

Start with this structure:

```text
touche/
  CMakeLists.txt
  README.md
  plan.md
  src/
    main.cpp
    Game.h
    Game.cpp
    Player.h
    Player.cpp
    Input.h
    Input.cpp
    Garden.h
    Garden.cpp
    Assets.h
    Assets.cpp
  assets/
    models/
      player/
      mower/
      garden/
      props/
    textures/
      grass/
      sky/
      ui/
    audio/
      sfx/
      ambience/
      music/
    licenses/
  docs/
    asset-list.md
```

Keep every downloaded asset's license or attribution notes in `assets/licenses/`.

## Core Systems

### 1. Window and Game Loop

Goal:

- Open a window.
- Run update and draw every frame.
- Close cleanly.

Features:

- Fixed target FPS.
- Basic `Game` class with `Init`, `Update`, `Draw`, and `Shutdown`.
- Placeholder ground plane and camera.

Done when:

- A window opens with a simple 3D garden floor.

### 2. Camera

Goal:

- Third-person camera follows the player.
- Resting camera looks upward at the sky.

Features:

- Normal camera behind and above the character.
- Mouse right-stick / mouse movement rotates view.
- Rest camera lerps from character view to sky view.
- Camera avoids feeling too fast or twitchy.

Done when:

- The camera follows movement and smoothly changes when resting.

### 3. Input

Goal:

- One input layer supports keyboard, mouse, and controller.

Keyboard and mouse:

- `WASD`: move
- Mouse: camera look
- `Shift`: sprint
- `E` or left mouse: mow / interact
- `R`: rest
- `Esc`: pause

Controller:

- Left stick: move
- Right stick: camera look
- Right trigger or `A`: mow / interact
- Left stick click or right bumper: sprint
- `Y`: rest
- Start/Menu: pause

Implementation idea:

- Create an `InputState` struct.
- Convert all device inputs into the same actions:
  - move direction
  - look direction
  - mow pressed/held
  - sprint held
  - rest pressed
  - pause pressed

Done when:

- Player movement works with both keyboard/mouse and controller.

### 4. Player Movement

Goal:

- The character moves around the garden.

Features:

- Walk speed.
- Sprint speed.
- Rotation toward movement direction.
- Simple collision with garden boundaries.
- State machine:
  - Idle
  - Walking
  - Mowing
  - Tired
  - Resting

Done when:

- The player can move, mow, get tired, and rest.

### 5. Lawn Mowing

Goal:

- Make mowing readable and satisfying.

Simple first implementation:

- Divide the garden into a grid of grass tiles.
- Each tile has `cutAmount` from `0.0` to `1.0`.
- When the mower overlaps a tile, increase `cutAmount`.
- Draw long grass as taller green patches.
- Draw cut grass as shorter, darker or lighter patches.

Possible visual approaches:

- Beginner version: use simple colored cubes or planes.
- Better version: use small grass clumps/planes that shrink or hide when cut.
- Later version: use instanced grass or shader-based grass.

Done when:

- You can clearly see which grass has been mowed.
- The game can calculate percentage mowed.

### 6. Stamina and Rest

Goal:

- Give the game a peaceful rhythm.

Rules:

- Stamina starts at 100.
- Walking drains stamina slowly.
- Mowing drains stamina faster.
- Sprinting drains stamina fastest.
- At 0 stamina, player enters `Tired`.
- Tired player cannot mow.
- Resting restores stamina.
- Resting plays sky camera, breathing audio, and ambient garden sounds.

Done when:

- The player naturally alternates between mowing and resting.

### 7. Garden

Goal:

- Build a small, cozy 3D garden.

First map:

- Square garden.
- Fence around edges.
- One tree.
- A few flower beds.
- Garden path.
- Shed or small house wall as background.
- Cloudy/blue skybox.

Done when:

- The space feels like a place, even with simple placeholder art.

### 8. UI

Goal:

- Show only what the player needs.

UI elements:

- Stamina bar.
- Mowed percentage.
- Small input hint when tired: `Rest`.
- Pause menu.
- Controller connected indicator in debug view only.

Done when:

- The player understands stamina and mowing progress without reading instructions.

### 9. Audio

Goal:

- Make mowing and resting feel alive.

Needed sounds:

- Lawn mower loop.
- Grass cutting texture sound.
- Footsteps on grass.
- Tired breathing.
- Resting breathing.
- Wind or garden ambience.
- Birds or distant outdoor ambience.
- Soft UI click.

Done when:

- Mowing, walking, and resting all have distinct audio moods.

## Development Milestones

### Milestone 0 - Setup

- Install compiler.
- Install CMake.
- Install raylib.
- Create a minimal window.
- Create `assets/` folders.

### Milestone 1 - Prototype Movement

- Add player capsule/cube placeholder.
- Add third-person camera.
- Add keyboard/mouse movement.
- Add controller movement.

### Milestone 2 - Mowing Prototype

- Add grass grid.
- Add mower placeholder.
- Detect mower overlap with grass cells.
- Change grass visuals when cut.
- Show mowed percentage.

### Milestone 3 - Stamina and Resting

- Add stamina drain.
- Add tired state.
- Add rest input.
- Add sky camera.
- Restore stamina while resting.

### Milestone 4 - First Art Pass

- Replace placeholders with simple models.
- Add garden props.
- Add grass texture.
- Add skybox.
- Add basic animations if available.

### Milestone 5 - Audio Pass

- Add mower loop.
- Add footstep sounds.
- Add ambient loop.
- Add rest/breathing audio.

### Milestone 6 - Polish

- Smooth camera.
- Tune movement and stamina.
- Add pause menu.
- Add simple start screen.
- Add credits/license screen.
- Package a playable build.

## Asset List

### Must-Have Assets

Player:

- Low-poly human character
- Idle animation
- Walk animation
- Push/mow animation if possible
- Lie down or resting animation if possible

Lawn mower:

- Push mower model or small ride-on mower model
- Optional wheel rotation animation

Garden:

- Grass texture
- Cut grass texture or color variant
- Fence pieces
- Tree model
- Bushes
- Flowers
- Rocks
- Path stones
- Shed or small house prop

Sky:

- Skybox or HDRI
- Optional clouds

Audio:

- Lawn mower loop
- Grass cutting sound
- Footsteps on grass
- Wind ambience
- Bird ambience
- Breathing/rest sound
- UI sounds

UI:

- Simple clean font
- Button prompts for keyboard and controller
- Stamina bar art, or draw it in code

### Nice-to-Have Assets Later

- Butterflies or drifting leaves
- Different grass heights
- Multiple gardens
- Day/night lighting
- Character clothing variants
- Small garden objects to avoid while mowing
- More rest animations

## Where To Get Assets

Good free/low-cost sources:

- Kenney: https://kenney.nl/assets and https://kenney.itch.io/kenney-game-assets
- Quaternius: https://quaternius.com/
- Poly Pizza: https://poly.pizza/
- OpenGameArt: https://opengameart.org/
- ambientCG: https://ambientcg.com/
- Freesound: https://freesound.org/
- Pixabay sound effects: https://pixabay.com/sound-effects/
- Mixamo: https://www.mixamo.com/

Recommended first downloads:

- From Kenney: nature kit, prototype textures, UI pack, input prompts if available.
- From Quaternius: low-poly nature props, character pack, garden/house props.
- From Poly Pizza: lawn mower, garden tools, trees, flowers, rocks, small outdoor props.
- From ambientCG: grass, soil, stone path, wood fence textures, and sky/HDRI options.
- From Freesound or Pixabay: mower loop, grass footsteps, birds, wind, breathing.
- From Mixamo: idle, walk, tired, and lying/resting character animations.

License rules:

- Prefer CC0/public-domain assets while learning.
- If an asset requires attribution, write it down immediately in `assets/licenses/credits.md`.
- Avoid `NonCommercial` assets if you may ever release or sell the game.
- Keep original download links.
- Do not mix licenses casually; future you will be grateful.

## Beginner C++ Learning Path For This Game

Learn only what the game needs at each step.

First:

- Variables
- Functions
- `struct`
- `class`
- Header/source file split
- `std::vector`
- Basic math with vectors
- `enum class` for player states

Then:

- Pointers and references
- Resource loading/unloading
- Simple ownership rules
- Basic collision detection
- Simple state machines

Avoid at first:

- Templates beyond using standard containers
- Complex inheritance
- Custom memory allocators
- Entity-component systems
- Advanced physics engines
- Networking

## Suggested First Code Order

1. Create the window.
2. Draw a ground plane.
3. Add a camera.
4. Add a cube as the player.
5. Move the cube with keyboard.
6. Move the cube with controller.
7. Add a mower cube in front of the player.
8. Add grass grid.
9. Cut grass cells when mower overlaps them.
10. Add stamina.
11. Add resting state.
12. Replace cubes with models.

## Design Notes

The game should feel calm, tactile, and slightly funny. The main loop is not about winning fast. It is about doing a small chore, getting tired, and taking a peaceful break in the grass.

Keep the first version small. A tiny garden that feels complete is better than a huge garden that never becomes playable.

## Immediate Next Steps

1. Pick the build setup: raylib installed manually, raylib through vcpkg, or raylib as a CMake dependency.
2. Create `CMakeLists.txt`.
3. Create `src/main.cpp`.
4. Open a window and draw a green ground plane.
5. Add keyboard and controller input.
6. Make the first mowing prototype using placeholder cubes.
