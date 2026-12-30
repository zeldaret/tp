<p align="center">
  <img src="pc/assets/WolfSymbol.png" width="140" alt="Courage Reborn">
</p>

<h1 align="center">Courage Reborn</h1>
<p align="center">
  <sub><b>A PC port of <em>The Legend of Zelda: Twilight Princess</em></b></sub><br>
  <b>By Linifadomra</b><br>
  <sub>With many thanks to the wonderful development team ❤️</sub>
</p>

<p align="center">
  <a href="https://couragereborn.com"><img src="https://img.shields.io/badge/Website-couragereborn.com-2ea44f?style=for-the-badge" alt="Website"></a>
  <a href="https://docs.couragereborn.com"><img src="https://img.shields.io/badge/Docs-docs.couragereborn.com-2ea44f?style=for-the-badge" alt="Documentation"></a>
  <a href="https://discord.gg/pcport"><img src="https://img.shields.io/badge/Discord-pcport-5865F2?style=for-the-badge&logo=discord&logoColor=white" alt="Discord"></a>
</p>

> [!IMPORTANT]
> This repository does **not** contain any game assets. A legally obtained copy of the original game is required. Linifadomra is not affiliated with, endorsed by, or sponsored by Nintendo Co., Ltd. Linifadomra does not distribute Nintendo's original game assets or binaries.

---

## About

Courage Reborn is a native, cross-platform port of *The Legend of Zelda: Twilight Princess*, built on top of the [Twilight Princess decompilation](https://github.com/zeldaret/tp). It runs the decompiled game code, with changes for modern platforms, bug fixes and optional enhancements.

It is built on these parts:

- **[Rainfall](https://github.com/Linifadomra/rainfall)** - GameCube/Wii compatibility layer: rendering (GX), audio, input, saves and video playback
- **[Siphon](https://github.com/Linifadomra/Siphon)** - Reads the disc image
- **[gcesfa](https://github.com/Linifadomra/gcesfa)** - Converts the game's big-endian assets for modern hardware
- **[Petrichor](https://github.com/Linifadomra/Petrichor)** and **[Augment](https://github.com/Linifadomra/Augment)** - Mod loader and runtime hooks
- **[creact](https://github.com/getcreact/Creact)** - The menus

---

## Installation

1. Download the latest version for your platform from [couragereborn.com](https://couragereborn.com/#Download).
2. Start the game and select your own disc image of Twilight Princess.
3. Follow the setup on screen.

Need help? See the [wiki](https://couragereborn.com/wiki) or join our [Discord](https://discord.gg/pcport).

---

## Supported platforms

- **Windows** (32-bit and 64-bit)
- **macOS**
- **Linux**
- **Atmosphère/NX**
- ~~**iOS**~~
- ~~**Android**~~

iOS and Android will be supported in a later update.

---

## Supported game versions

| Version | Game ID |
|---|---|
| GameCube - North America | `GZ2E01` |
| GameCube - Europe/Australia | `GZ2P01` |
| GameCube - Japan | `GZ2J01` |
| ~~Wii - North America~~ (Rev 0 and Rev 2) | `RZDE01` |
| ~~Wii - Europe/Australia~~ | `RZDP01` |
| ~~Wii - Japan~~ | `RZDJ01` |

Supported disc image formats: ISO/GCM, RVZ, WIA, WBFS, CISO and GCZ.

---

## Building

See the [build instructions](https://docs.couragereborn.com/building/).

---

## Modding

Courage Reborn supports mods through [Petrichor](https://github.com/Linifadomra/Petrichor) (mod loader) and [Augment](https://github.com/Linifadomra/Augment) (runtime hooks).

Browse mods on [couragereborn.com](https://couragereborn.com/mods). Guides, the API reference and a searchable hook list are on the **[documentation site](https://docs.couragereborn.com/modding/)**.

Place mods (`.crm` files) in the `mods/` folder next to the game binary (or under your user data directory). See [folders and paths](https://docs.couragereborn.com/modding/mod-system/folders-and-paths/) on the docs site.

---

## Credits

- [zeldaret/tp](https://github.com/zeldaret/tp) - The Twilight Princess decompilation project
- [libogc](https://github.com/devkitPro/libogc) - GX API reference
- [SDL3](https://github.com/libsdl-org/SDL) - Cross-platform windowing, audio, GPU
- [SDL_shadercross](https://github.com/libsdl-org/SDL_shadercross) - Shader cross-compilation
- [stb_image](https://github.com/nothings/stb) - JPEG decoder used by the THP video path (public domain)

### Attributions outside of Linifadomra

- **SkilarBabcock** - Logo creation, and contribution in port name discussions

---

## License

This repository is released under [CC0 1.0 Universal](LICENSE.md), like the [decompilation](https://github.com/zeldaret/tp) it is based on. This does not cover Nintendo's intellectual property.

Submodules and other dependencies keep their own licenses:

| Component | License |
|---|---|
| Rainfall, Siphon, Petrichor, Augment | MIT |
| gcesfa | 0BSD |
| miniaudio | Public domain or MIT-0 |
| creact | PolyForm Noncommercial 1.0.0 |

creact is included in the game by default, so builds that contain it may only be used for noncommercial purposes.
