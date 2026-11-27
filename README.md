# AIVector

**A perspective-correct 3D wireframe action game for DOS, built through human and local-AI collaboration.**

AIVector looks like a compact Asteroids-style arcade game. Underneath, it is deliberately overengineered: real 3D asteroid geometry, fixed-point transformations, perspective projection, depth-sorted edge shading, particles, collision systems, sprite animation, sound, and a custom clipped 8-bit line renderer.

The project began with a simple question:

> Can a modest local LLM and an experienced human collaborator build a complete game for an outdated or non-standard platform using period-appropriate techniques, then make it run well on real hardware? I chose MS-DOS and the 486 platform because I have personal development experience with them, putting me in a position to understand, test, and critically judge the code produced by the AI.

The answer turned out to be **yes**.

## Highlights

- Real perspective-correct 3D wireframe asteroids
- 16.16 fixed-point mathematics throughout the hot rendering path
- Depth-based edge sorting and palette shading
- Pre-rotated ship and projectile sprite lookup tables
- Custom Cohen-Sutherland-clipped 8-bit line renderer
- Fixed-size object and particle pools with no gameplay-loop allocation
- Parallax starfield, exhaust, explosions, pickups, UFOs, scoring, and extra lives
- Cached HUD graphics and selectable detail levels
- Sound effects and sprites packaged through an Allegro datafile
- Developed and profiled on real period hardware

## The experiment

AIVector was created collaboratively rather than generated in one pass. The human side supplied the concept, architecture, constraints, testing, profiling, debugging, and final engineering decisions. A locally hosted Qwen-family model helped write and revise much of the C code.

This is not a claim that AI can outperform an expert DOS or demoscene programmer. It is a practical experiment in whether local AI can be a useful programming collaborator when the human remains responsible for understanding, testing, and approving the result.

The game was tested on a real **Intel 486DX2-66** with a VLB graphics card. It runs close to the VGA refresh rate on that machine. The remaining frame-time cost is dominated by line rendering and copying the 64,000-byte back buffer to video memory, not by the 3D transformation code.

## Controls

| Key | Action |
|---|---|
| Left / Right or A / D | Rotate the ship |
| Up or W | Thrust |
| Space or Ctrl | Fire |
| Space | Start the game from the title screen |
| Esc | Return to the title screen or quit |
| F1 | Change detail level |

## Gameplay

Destroy asteroids, survive each wave, collect score orbs and shield pickups, and deal with hostile UFOs. Large asteroids split into smaller fragments, while later waves increase the number of threats.

AIVector is intentionally an arcade game, not a simulation. Its technical excess exists in service of immediate controls, readable visuals, and the particular joy of making a 486 do more work than a sensible Asteroids clone would ever require.

## Repository contents

```text
AIVector.c     Main game source
AIVector.h     Configuration, types, lookup tables, and game state
DATA.DAT       Packed Allegro runtime assets
DATA/          Original PCX graphics and WAV sound effects
```

Compiled executables are distributed separately through GitHub Releases and itch.io so the repository remains focused on source and editable assets.

## Building

AIVector targets:

- DOS
- DJGPP / GNU C89
- Allegro 4.2
- 320x200, 256-colour VGA graphics

The code uses DJGPP/GCC extensions including `long long` and `static inline`, so it should be treated as **GNU89-compatible**, not strictly ISO C89-pedantic source.

A typical build environment requires DJGPP and an Allegro 4.2 installation configured for DJGPP. Exact build commands may depend on how those tools are installed. A Makefile will be added to the repository to make reproducible builds easier.

## Running

The release package contains the compiled DOS executable, packed datafile, and any required DOS extender runtime. It can be run on:

- A real DOS PC with suitable VGA and sound hardware
- DOSBox or DOSBox Staging
- Other sufficiently compatible DOS environments

For the intended experience, try it on an actual 486. Emulation is substantially less judgmental.

## Technical notes

AIVector deliberately retains features that a simpler clone could fake or omit:

- Asteroids are transformed as real 3D meshes.
- Perspective division is performed per projected vertex.
- Edges are sorted and shaded according to depth.
- Wrapped screen copies reuse projected geometry rather than repeating the transform.
- Rendering uses an 8-bit memory back buffer followed by a full-screen VGA blit.
- Performance work was guided by profiling on real hardware rather than by assumptions based on modern systems.

The goal is not theoretical maximum performance. The goal is a complete, understandable, technically ambitious DOS game that runs well on period hardware.

## Project status

AIVector is functionally complete. The current focus is packaging, documentation, release preparation, and preserving the project as a playable technical curiosity.

## Credits

**Design, direction, testing, profiling, debugging, and final engineering decisions:** Martin Nilsson / Wolfbayne77  
**Primary local AI coding collaborator:** Qwen-family model  
**Additional code review and feedback:** Microsoft Copilot

Created with DJGPP and Allegro 4.2 for DOS.

## License

No open-source license has been selected yet. Until a license file is added, the source remains publicly viewable but is not automatically licensed for reuse, modification, or redistribution.

## Links

- GitHub profile: https://github.com/Wolfbayne77
- Project repository: https://github.com/Wolfbayne77/AIVector

---

*Built in 2026 for hardware introduced in 1992, because sensible projects are overrated.*