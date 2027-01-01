# Lily58 Frogger Firmware

A clean, standalone QMK firmware project for the Lily58 split keyboard with custom "frogger" variant featuring RGB matrix support and VIA compatibility.

## Features

- **Custom Lily58 Pro Variant**: Enhanced lily58 configuration with full RGB matrix support
- **7-Layer Layout**: One-handed Frogger letters, symbols, numbers and media, with a spare layer
- **RP2040 Support**: Optimized for RP2040-based controllers with UF2 drag-and-drop flashing
- **VIA Compatible**: frogger_rgb_via keymap supports real-time key remapping via VIA software
- **RGB Matrix**: 74 RGB LEDs with customizable animations and effects
- **OLED Support**: A character shows the active layer, modifiers and typing speed
- **Themes**: Swap the character, splash screen and layer colours with one build option
- **Encoder Support**: Rotary encoder functionality built-in

## Available Keymaps

- **`frogger_rgb_via`**: VIA-compatible 7-layer keymap with RGB matrix support (default)
- **`default`**: Standard QMK keymap for basic functionality

## Quick Start

### Prerequisites
- QMK CLI installed (`brew install qmk/qmk/qmk`)
- RP2040-compatible Lily58 keyboard

### Setup & Build

1. **Clone and setup:**
   ```bash
   git clone https://github.com/ddubyah/qmk_lily58_frogger_firmware.git
   cd qmk_lily58_frogger_firmware
   ./setup.sh
   ```

2. **Build firmware:**
   ```bash
   ./build.sh                     # Blue Lou 58 (default theme)
   ./build.sh blue_lou            # One theme by name
   ./build.sh all                 # Every theme
   ./build.sh default             # Standard keymap, no themes
   ```

3. **Flash firmware:**
   - Put keyboard in bootloader mode (double-tap reset or bridge boot pins)
   - Drag & drop the `.uf2` file from `.build/` to the RPI-RP2 drive that appears
   - Firmware will install automatically

## Project Structure

```
qmk_lily_frogger_firmware/
├── lily58_pro/              # Custom keyboard definition
│   ├── keymaps/
│   │   ├── frogger_rgb_via/ # VIA-compatible keymap
│   │   │   └── themes/      # One folder per character
│   │   └── default/         # Standard keymap
│   ├── keyboard.json        # Hardware configuration
│   ├── pro.c               # Board-specific code
│   └── ...
├── scripts/                 # Build scripts (future)
├── .build/                  # Compiled firmware files
├── setup.sh                 # Setup symlinks script
├── build.sh                 # Build firmware script
├── clean.sh                 # Cleanup script
└── README.md               # This file
```

## Hardware Configuration

### Supported Controllers
- RP2040-based boards (Raspberry Pi Pico, compatible controllers)
- Pro Micro form factor with RP2040

### Key Features
- **Matrix**: 5x6 split (58 keys total)
- **RGB Matrix**: 74 individually addressable LEDs (37 per side)
- **Encoder**: Single rotary encoder support
- **OLED**: 128x32 display support (configurable)
- **Communication**: Serial communication between halves

### Pin Configuration
- **Matrix Rows**: C6, D7, E6, B4, B5
- **Matrix Cols**: F6, F7, B1, B3, B2, B6
- **RGB Data**: D3 (WS2812 compatible)
- **Serial**: D2 (split communication)
- **Encoder**: F5 (A), F4 (B)

## Build System

The project uses a clean separation between your custom firmware and the QMK source code:

- **QMK Installation**: Fresh QMK firmware installed at `~/qmk_firmware/`
- **Symlink**: `~/qmk_firmware/keyboards/lily58/frogger` → your project folder
- **Build Output**: Compiled `.uf2` files automatically copied to `.build/`

### Scripts

- **`./setup.sh`**: Creates symlink from QMK to your project directory
- **`./build.sh [theme|all|keymap]`**: Compiles one theme, every theme, or another keymap (defaults to the `blue_lou` theme)
- **`./clean.sh`**: Removes symlinks and build artifacts

## Layer Layout (frogger_rgb_via)

The built-in keymap and macros match `via-keymaps/lily58.frogger.layout.json`. The left half carries everything for one-handed use:

| Layer | Name on the display | What it holds | Key |
|-------|---------------------|---------------|-----|
| 0 | ABC | Letters | |
| 1 | XYZ | The other letters | Hold Space |
| 2 | SYM | Symbols and page keys | TT(2) |
| 3 | SY+ | The other symbols | TT(3) |
| 4 | NUM | Number pad and arrows | TT(4) |
| 5 | FN | F-keys and media | MO(5) on layer 1 |
| 6 | L6 | Spare | |

### Display
The left display shows the theme's character above the layer name. The layer's symbols appear in the lenses, and a strip shows HOLD, LOCK or CAPS. After 20 seconds idle the character takes over the whole screen, and the display turns off after two minutes. The timings are in `keymap.c` and `config.h`.

### Themes
Every theme shares the same keys, macros and layer information. A theme changes only the character, splash screen, idle scene and layer colours, and lives in `lily58_pro/keymaps/frogger_rgb_via/themes/`.

| Theme | Character |
|-------|-----------|
| `blue_lou` | Blue Lou 58, a blues cat in a hat and dark glasses. He nods while you type, sings on Shift, plays harmonica on Caps Lock, and takes the stage when idle. |

To add one:

1. Copy `themes/blue_lou/` to `themes/your_theme/`
2. Edit `theme.c`. The art is rows of text, where `#` is a lit pixel, and `theme.h` lists the functions a theme provides
3. Run `./build.sh your_theme` and flash `.build/your_theme.uf2`

### Layer Colours
The LEDs change colour with the active layer, while the effect you chose in VIA keeps running:

| Layer | Colour |
|-------|--------|
| 0 | Blue |
| 1 | Teal |
| 2 | Amber |
| 3 | Red |
| 4 | Green |
| 5 | Purple |
| 6 | White |

Rainbow effects are narrowed to shades of the layer's colour. Digital Rain (always green) and Flower Blooming (partly) use fixed colours, so they don't show the layer reliably. A colour picked in VIA lasts until the next layer change. The colours belong to the theme. To change them, edit `theme_layer_colours` in its `theme.c`.

## VIA Support

The `frogger_rgb_via` keymap is fully compatible with [VIA](https://www.caniusevia.com/):

1. Flash the `frogger_rgb_via` firmware
2. Open VIA software
3. Load the keyboard (should auto-detect)
4. Customize keys in real-time without reflashing

**Note**: Keys and macros changed in VIA are kept when you flash another theme or a newer build. They are replaced by the built-in ones only when `KEYMAP_VERSION` in `config.h` changes, or when coming from firmware older than the themes, so save your layout in VIA first in those cases.

## RGB Matrix

74 individually addressable RGB LEDs providing:
- Per-key backlighting
- Underglow effects
- Multiple animation modes
- VIA-compatible real-time control
- Max brightness: 120 (to manage power consumption)

## Development

### Adding New Keymaps
1. Create new folder: `lily58_pro/keymaps/your_keymap/`
2. Add `keymap.c`, `rules.mk`, and optional `config.h`
3. Build with: `./build.sh your_keymap`

### Customizing RGB
Edit the RGB matrix configuration in `keyboard.json` or keymap-specific `config.h`.

### Hardware Modifications
Update pin assignments and features in `keyboard.json`.

## Troubleshooting

### Build Issues
- Ensure QMK CLI is installed: `qmk --version`
- Run setup if symlink missing: `./setup.sh`
- Check QMK installation: `qmk config user.qmk_home`

### Flashing Issues
- Verify RP2040 bootloader mode (RPI-RP2 drive appears)
- Try different USB cable/port
- Check file permissions on .uf2 file

### VIA Issues
- Use `frogger_rgb_via` keymap specifically
- Restart VIA if keyboard not detected
- Check VIA compatibility version

## License

This project follows QMK's GPL-2.0 license terms.

## Contributing

1. Fork the repository
2. Create feature branch
3. Test changes thoroughly
4. Submit pull request

For issues or questions, please open a GitHub issue.

---

**Built for RP2040 • Optimized for VIA • RGB Matrix Ready**
