# Shadows of the Labyrinth - 8-Bit NES Action RPG

An authentic 8-bit Action RPG / Dungeon Crawler written in **C language** for the original **Nintendo Entertainment System (NES / Famicom)** with the MOS 6502 (Ricoh 2A03) architecture.

```
  ____  _               _                            __   _   _            _      
 / ___|| |__   __ _  __| | _____      _____    ___  / _| | |_| |__   ___  | |    __ _ 
 \___ \| '_ \ / _` |/ _` |/ _ \ \ /\ / / __|  / _ \| |_  | __| '_ \ / _ \ | |   / _` |
  ___) | | | | (_| | (_| | (_) \ V  V /\__ \ | (_) |  _| | |_| | | |  __/ | |__| (_| |
 |____/|_| |_|\__,_|\__,_|\___/ \_/\_/ |___/  \___/|_|    \__|_| |_|\___| |_____\__,_|
                                                                                       
           8 - B I T   N E S   A C T I O N   R P G   I N   C   L A N G U A G E
```

---

## 🗡️ Game Features

- **Hero Knight Mechanics**:
  - 4-directional animated walk cycles and sword slash attacks.
  - Active sword hitbox with sound effects and collision against monsters, breakable pots, and chests.
  - Life Hearts HP system, invulnerability flashing frames, and damage knockback physics.
  - Secondary potion item usage restoring full health.
- **8 Interconnected Dungeon Chambers**:
  - *Chamber 0: Entrance Hall* (tutorial with slimes and breakable pots)
  - *Chamber 1: Ancient Armory* (patrolling skeletons, chest with Golden Key)
  - *Chamber 2: Trap Gauntlet* (timed periodic spike traps and skeleton guards)
  - *Chamber 3: Crypt of Shadows* (dark warlock knight and secret chest)
  - *Chamber 4: Sunken Catacombs* (abyss channels and water hazards)
  - *Chamber 5: Royal Treasure Vault* (locked doors, gems, and multi-chest loot)
  - *Chamber 6: Dragon's Antechamber* (elite guards guarding the boss gateway)
  - *Chamber 7: Lair of the Gorgon Dragon* (multi-phase epic boss battle)
- **Enemy AI & Combat**:
  - **Green Slimes**: Bouncing jelly AI that squishes and leaps towards the player.
  - **Skeleton Warriors**: Corridor patrols with aggressive straight-axis charging.
  - **Dark Knights / Warlocks**: Heavy armor and ranged magic fireball attacks.
  - **Gorgon Dragon Boss**: 32x32 multi-tile boss with 3 combat phases (3-way fireball spread, swoop attacks, enraged mode) and defeat sequence that unlocks the Victory Staircase!
- **Interactive Environment**:
  - Breakable ceramic pots dropping hearts and coins.
  - Locked iron doors requiring keys collected in dungeons.
  - Timed spike traps that alternate every second.
  - Treasure chests containing keys, rubies, and healing potions.
- **Chiptune Audio Engine**:
  - Multi-track background music for Title, Dungeon, Boss Fight, Victory, and Game Over.
  - Hardware APU sound effects for sword swooshes, monster hurt, hero damage, coin jingles, key pickup, and dragon roars.
- **Built-in HTML5 Web Player**:
  - Instant in-browser gameplay with keyboard, USB controller (Gamepad API), and on-screen touch controls.
  - Optional CRT scanline shader filter toggle.

---

## 🕹️ Controls

| Action | Keyboard | Alternative | Gamepad (USB / Retro) |
| :--- | :--- | :--- | :--- |
| **Move Hero** | `▲` `▼` `◀` `▶` | `W` `A` `S` `D` | D-Pad / Left Analog Stick |
| **Sword Slash (A)** | `Z` | `J` | Button A / 0 |
| **Use Potion (B)** | `X` | `K` | Button B / 1 |
| **Start / Pause** | `Enter` | `Enter` | Button Start / 9 |
| **Select** | `Right Shift` | `Left Shift` | Button Select / 8 |

---

## 🛠️ Technical Architecture

| Component | Specification |
| :--- | :--- |
| **Target Platform** | Nintendo Entertainment System (NTSC / PAL) |
| **CPU Architecture** | MOS 6502 (Ricoh 2A03 @ 1.79 MHz) |
| **Cartridge Mapper** | Mapper 0 (NROM-256) |
| **PRG ROM** | 32 KB ($8000 - $FFFF) |
| **CHR ROM** | 8 KB Pattern Tables (512 8x8 Tiles) |
| **Internal RAM** | 2 KB ($0000 - $07FF) |
| **OAM Sprites** | 64 hardware sprites updated via $4014 DMA |
| **PPU Resolution** | 256 x 240 @ 60 Hz NMI |
| **C Compiler** | `cc65` 6502 C compiler + `ca65` assembler + `ld65` linker |

---

## 📁 Project Structure

```
nes-dungeon-crawler/
├── Makefile                # Automated build pipeline for ROM and web runner
├── nes.cfg                 # Linker memory map (NROM-256 32KB PRG / 8KB CHR)
├── crt0.s                  # 6502 assembly startup, NMI VBlank handler, PPU/APU driver
├── include/
│   ├── neslib.h            # NES hardware interface prototypes and constants
│   ├── dungeon.h           # Dungeon layouts, metatiles, and room definitions
│   ├── player.h            # Player hero state, combat, and movement prototypes
│   ├── enemies.h           # Enemy AI, projectiles, items, and boss definitions
│   └── audio.h             # Chiptune music and sound effect declarations
├── src/
│   ├── main.c              # Game state machine (Title, Play, Pause, GameOver, Win)
│   ├── dungeon.c           # Room loader, tile rendering, HUD stats, and interactions
│   ├── player.c            # Hero physics, sword attacks, and tile collisions
│   ├── enemies.c           # Slime, skeleton, knight, projectile, and dragon AI
│   └── audio.c             # APU chiptune driver and melody sequencing
├── tools/
│   └── chr_generator.py    # Generates 8KB graphics.chr ROM with pixel art tiles
├── assets/
│   └── graphics.chr        # Compiled 8KB pattern table binary
├── web/
│   ├── index.html          # Web arcade player with CRT frame and game manual
│   ├── style.css           # Retro styling
│   ├── emulator.js         # Web Audio and JSNES emulator runtime
│   ├── jsnes.min.js        # JavaScript NES emulator library
│   └── server.py           # Local HTTP server
├── dungeon_crawler.nes     # Compiled 40KB NES ROM cartridge binary
└── README.md
```

---

## 🚀 Building and Running

### 1. Build the .NES ROM
Run `make` to compile the CHR graphics, assemble `crt0.s`, compile C sources with `cc65`, and link `dungeon_crawler.nes`:
```bash
make
```

### 2. Play in Web Browser
Start the local web server:
```bash
make run
# or: python3 web/server.py 8000
```
Open **[http://localhost:8000](http://localhost:8000)** in any modern web browser.

### 3. Play in Native Emulators or Real Hardware
You can directly open `dungeon_crawler.nes` in any NES emulator:
- **Mesen**: `mesen dungeon_crawler.nes`
- **FCEUX**: `fceux dungeon_crawler.nes`
- **RetroArch**: Load Core `Nestopia UE` or `FCEUmm` -> open `dungeon_crawler.nes`
- **Flash Carts**: Copy `dungeon_crawler.nes` to an SD card for EverDrive N8 / PowerPak to play on real NES / Famicom hardware!

---

## 📜 License
MIT License. Created with C and 6502 Assembly for the Nintendo Entertainment System.
