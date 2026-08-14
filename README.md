<div align="center">

![Shadows of the Labyrinth](web/logo.jpg)

# 🗡️ Shadows of the Labyrinth (v1.0.1)
### Authentic 8-Bit Action RPG written in C for the Nintendo Entertainment System (NES / Famicom)

[![Build & Release NES ROM](https://github.com/subhobhai943/nes-dungeon-crawler/actions/workflows/build-release.yml/badge.svg)](https://github.com/subhobhai943/nes-dungeon-crawler/actions)
[![Latest Release](https://img.shields.io/github/v/release/subhobhai943/nes-dungeon-crawler?color=gold&label=NES%20ROM)](https://github.com/subhobhai943/nes-dungeon-crawler/releases)
[![License: MIT](https://img.shields.io/badge/License-MIT-blue.svg)](LICENSE)

</div>

---

## 📖 Story & Prologue
*The ancient Kingdom of Valoria has fallen into darkness. The Gorgon Shadow Dragon has locked the realm's sacred relics deep within three perilous labyrinths. Brave champion, take up thy blade, venture into the depths, unlock legendary equipment, and vanquish the Shadow Dragon!*

---

## 🌟 What's New in v1.0.1

- 🏰 **3 Multi-Biome Dungeon Floors (18 Chambers Total)**:
  - **Floor 1: The Forsaken Crypts** (Slate Stone Theme) — Slimes, patrolling Skeletons, Bats.
  - **Floor 2: The Magma Catacombs** (Fiery Lava Theme) — Lava streams, Crawling Ghouls, Fire Demons.
  - **Floor 3: Dragon's Sanctum & Citadel** (Obsidian & Royal Gold Theme) — Armored Dark Knights, spike fields, magic gates.
- 👹 **3 Epic Boss Battles**:
  - **Boss 1: The Skeleton King** (Teleports, throws bone scythes, summons skeleton guards).
  - **Boss 2: The Magma Golem** (Earthquake stomps, rolls dual magma boulders).
  - **Boss 3: The Gorgon Shadow Dragon** (Multi-phase boss with 3-way fire breath, swoops, enrage mode).
- ⚔️ **Weapons & Equipment Tiers**:
  - `Iron Sword` (Base Atk: 1)
  - `Silver Blade` (Atk: 2, shoots magical **Sword Beam waves** at full HP!)
  - `Flame Excalibur` (Atk: 3, shoots fiery piercing sword beams on every slash!)
- 🛡️ **Hero Armor & Outfits** (Dynamic Sprite Palette Swapping):
  - `Crimson Recruit Tunic` (Base defense)
  - `Paladin Steel Blue Armor` (Cuts incoming damage, 50% block chance)
  - `Radiant Gold Dragon Armor` (Maximum defense + total immunity to spike traps!)
- 🧲 **Collectible Relics & Tokens**:
  - `Swift Winged Boots` (Doubles hero movement speed!)
  - `Sacred Token of Valor` (Expands maximum life to 4 full hearts / 8 HP!)
  - `Magic Shield` (Deflects frontal projectile fireballs!)
- 📜 **Cinematic Cutscenes & Pause Inventory Screen**:
  - Interactive **Hero Inventory Menu** accessible at any time by pressing **`START` / `Enter`**.
  - Prologue story crawl, Floor transition fanfares, and Victory celebration ending with quest stats!

---

## 🕹️ Controls

| Action | Keyboard | Alternative | Gamepad (USB / Retro) |
| :--- | :--- | :--- | :--- |
| **Move Hero** | `▲` `▼` `◀` `▶` | `W` `A` `S` `D` | D-Pad / Left Analog Stick |
| **Sword Slash (A)** | `Z` / `Space` | `J` | Button A / 0 |
| **Use Potion (B)** | `X` | `K` | Button B / 1 |
| **Inventory / Pause (Start)** | `Enter` | `Enter` | Button Start / 9 |
| **Select** | `Right Shift` | `Left Shift` | Button Select / 8 |

---

## 🛠️ Technical Specifications

| Component | Specification |
| :--- | :--- |
| **Target Platform** | Nintendo Entertainment System (NES / Famicom) |
| **CPU Architecture** | MOS 6502 (Ricoh 2A03 @ 1.79 MHz NTSC) |
| **Cartridge Mapper** | Mapper 0 (NROM-256) |
| **PRG ROM** | 32 KB ($8000 - $FFFF) |
| **CHR ROM** | 8 KB Pattern Tables (512 8x8 Tiles in Assembly) |
| **Internal RAM** | 2 KB ($0000 - $07FF) |
| **OAM Sprites** | 64 hardware sprites updated via $4014 OAM-DMA |
| **PPU Resolution** | 256 x 240 @ 60 Hz NMI Synchronized |
| **C Toolchain** | `cc65` compiler suite (`cc65`, `ca65`, `ld65`) |

---

## 📁 Repository Structure

```
nes-dungeon-crawler/
├── Makefile                    # Automated compilation script for ROM and tools
├── nes.cfg                     # Linker configuration memory layout for NROM-256
├── crt0.s                      # 6502 assembly bootloader, NMI VBlank, PPU & APU drivers
├── include/
│   ├── neslib.h                # Hardware registers and helper macros
│   ├── dungeon.h               # Dungeon layouts, 3 floor maps, metatile definitions
│   ├── player.h                # Player hero physics, sword beam, inventory & armor
│   ├── enemies.h               # Monster AI, 3 bosses, projectiles, item drops
│   └── audio.h                 # APU chiptune track declarations
├── src/
│   ├── main.c                  # Main state machine (Title, Story, Play, Inventory, Win)
│   ├── dungeon.c               # Metatile renderer, HUD stats, chests, pots, door logic
│   ├── player.c                # Hero combat, sword slash hitbox, outfit palettes
│   ├── enemies.c               # Slime, Skeleton, Knight, Bat, 3 Boss engines
│   ├── audio.c                 # Chiptune sound driver and melodic sequencing
│   └── graphics.s              # 8KB CHR-ROM Pattern Tables in 6502 Assembly
├── web/
│   ├── index.html              # HTML5 browser player interface
│   ├── style.css               # Modern dark retro styling & layout
│   ├── emulator.js             # JSNES Web Audio & Web Gamepad bridge
│   ├── server.py               # Local development HTTP server
│   └── logo.jpg                # Official game logo & box art
└── .github/workflows/
    └── build-release.yml       # GitHub Actions automated build & release pipeline
```

---

## 🔨 Building from Source

### Prerequisites:
Install the `cc65` 6502 C compiler suite:

```bash
# Ubuntu / Debian
sudo apt-get update && sudo apt-get install -y build-essential cc65

# Or build cc65 from source:
git clone https://github.com/cc65/cc65.git
cd cc65 && make -j$(nproc) && sudo make install
```

### Build the ROM:
```bash
make clean
make
```
This produces `dungeon_crawler.nes` (an authentic 40,976-byte iNES cartridge ROM).

---

## 🎮 Running Locally in Web Browser

To launch the built-in HTML5 web emulator:

```bash
python3 web/server.py 8080
```
Open **[http://localhost:8080](http://localhost:8080)** in any modern web browser to play!

---

## 📜 License
This project is licensed under the MIT License — see the [LICENSE](LICENSE) file for details.
