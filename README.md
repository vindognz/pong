# Pong

A Pong clone written in C with SDL3 made for Hack Club Mipmap. No game engine: rendering, audio, text, and particles are all hand written :)

![Gameplay](images/gameplay.gif)

## Controls

| Key | Action |
|---|---|
| W / S | Left paddle up / down |
| Up / Down | Right paddle up / down |
| P or Space | Pause |
| R or Enter | Restart (after a game ends) |
| Esc | Quit |

First to 7 wins. Where the ball hits the paddle changes the angle of its bounce, and the ball speeds up slightly on every paddle hit.

## Running

**Prebuilt (Linux, x86_64):** grab the archive from [Releases](https://github.com/vindognz/pong/releases), extract it, and run `./pong.elf`. Needs SDL3 installed (`sudo pacman -S sdl3` on Arch). Keep `shaders/` next to the binary.

**From source:** needs `gcc`, `make`, `pkg-config`, and SDL3 dev files.

    make
    ./pong.elf

Only tested on Arch Linux.

The GLAD loader is generated and committed in `glad/`, so nothing else needs installing. The game finds its shaders relative to the executable, so keep `pong.elf` next to the `shaders/` folder. Developed and tested on Arch Linux only.

## File Layout

| File | Purpose |
|---|---|
| `main.c` | Window, GL context, event loop |
| `game.c` | Game state, physics, scoring, rendering of the match |
| `gfx.c` | Shader loading, projection, letterboxed viewport, `draw_rect` |
| `text.c` | 3x5 bitmap font for the score and messages |
| `particles.c` | Smoke puffs |
| `audio.c` | Generated square wave sound effects |
| `shaders/` | GLSL vertex and fragment shaders |