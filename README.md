# SMB Vanilla

![Badge: Latest build - 0.1.0](https://img.shields.io/badge/Latest_build-0.1.0-orange)

An accurate, human-readable C decompilation + port of the NES games "Super Mario Bros" and "Super Mario Bros 2 Japan" (aka Lost Levels).

This project lives on **[Codeberg](https://codeberg.org/dannysp/SMB-Vanilla)** and **[GitHub](https://github.com/nukep/SMB-Vanilla)**. Bug reports and discussions are welcome on both! Please see [CONTRIBUTING.md](./CONTRIBUTING.md) for details.

<img width="512" src="./docs/screenshot1.png" alt="Screenshot" />

## What makes SMB Vanilla so cool?

- **Structured C**, with named functions and parameters, enums, 16-bit integers, and data structures. This does not implement a 6502 CPU state machine of any kind.
- **Plays nearly-identical to the original games**. This has been thoroughly tested against several TAS runs, including [glitch-heavy ones](https://tasvideos.org/7094S). It reimplements non-gamebreaking glitches, including collision, short-fire Mario, and even the Minus world. The few practical differences are documented in [docs/differences.md](./docs/differences.md).
- **A cross-reference for ethusiasts**. Romhackers who mostly work in assembly can get value from this project, because they can study and compare with a higher-level version of the code.
- **Sensible refactors (work in progress)**. For example, screen coordinates are absolute instead of relative, and high/low byte variables are fused into 16-bit values. More decisions like it are documented in [docs/decisions.md](./docs/decisions.md). Neat!


## Progress made

- [x] Super Mario Bros runs, is beatable
- [x] Super Mario Bros 2J (Lost Levels) runs, is beatable
- [x] Get the core games compiling in C only (to make sure it's portable to older and embedded systems)
- [x] Audio for SMB1 and SMB2J
- [x] Audio for SMB2J ending (uses FDS 2C33 audio chip)
- [x] SMB1 FDS
- [ ] SMB1 PAL
- [ ] Unit and regression tests
- [ ] A decent UI/UX, customizable controls
- [ ] Headless library API


## Running the game

A legally obtained ROM dump is required to play the game. Otherwise, it will not run.

Run the `smbvanilla` executable (or smbvanilla.exe on Windows). On Windows you can also drag the ROM onto the executable.

The game will detect "smb.nes" in the current directory by default, or prompt you for a ROM file. You may also explicitly provide a ROM file in the CLI:

```
./smbvanilla path/to/rom.nes
```

smbvanilla.ini also has options to change key bindings if they're not tasteful for you.

To play a specific level (SMB1 only right now), you can do so from the command line. For example, to play World 8-1:

```
./smbvanilla --level 8-1
```

### Known-to-work SHA1 hashes

**Super Mario Bros. (NES, NTSC)**: ea343f4e445a9050d4b4fbac2c77d0693b1d0922 (.nes)

**Super Mario Bros. (FDS)**: 407cbbacf998dd2a644b1d93aec435555909affd (.fds header), 383ad8e3890a95de9595f0a6087648f51177da13 (.fds headerless), 6e3c157a3997462cac006d353d5d267895b11e3e (.qd)

**Super Mario Bros. 2 Lost Levels (FDS)**: 3b8c8998b4887d6dd676965943d69a320738ab9c (.fds header), 20e50128742162ee47561db9e82b2836399c880c (.fds headerless), 9e730e40fa3178db96201004a9d85841eb8e2c74 (.qd)

Romhacks that modify code or other types of data are not supported.


## Building from source

See [BUILDING.md](./BUILDING.md) for details.


## Special Thanks

Shoutout to doppelganger, for creating the go-to Super Mario Bros disassembly. Their work has been immensely helpful, and the diassembly is the basis for the label names used in this project.

I'd like to thank [HappyLee](https://www.youtube.com/@HappyLeeHL) for providing a decent chunk of the reference TAS movies I used to verify the behavior of the many strange and wonderful glitches in this game.


## Other cool links to check out

- SMB1 disassembly by doppelganger: https://www.romhacking.net/documents/344/
- SMB1 disassembly, with inlined graphics: https://6502disassembly.com/nes-smb/SuperMarioBros.html
- SMB meta-disassembly by Matthew Gilmore: https://gitlab.com/segaloco/smb


## Legal disclaimer

This project has no affiliation with Nintendo. No ROMs are included in this project.

