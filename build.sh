#!/bin/bash
# Build script for lily58 frogger firmware
#
#   ./build.sh                Build the default theme (blue_lou)
#   ./build.sh <theme>        Build one theme, such as blue_lou
#   ./build.sh all            Build every theme
#   ./build.sh <keymap>       Build another keymap, such as default
#
# UF2 files are copied to the local .build folder

set -e

THEMED_KEYMAP=frogger_rgb_via
DEFAULT_THEME=blue_lou

PROJECT_DIR="$(cd "$(dirname "$0")" && pwd)"
KEYMAPS_DIR="$PROJECT_DIR/lily58_pro/keymaps"
THEMES_DIR="$KEYMAPS_DIR/$THEMED_KEYMAP/themes"
# Newer QMK CLIs add where the setting came from, as in "/path (config)"
QMK_HOME="${QMK_HOME:-$(qmk config user.qmk_home | cut -d'=' -f2 | sed 's/ ([^)]*)$//')}"
export QMK_HOME

# build <keymap> <output name> [extra qmk compile arguments]
build() {
    local keymap=$1 name=$2
    shift 2
    local built="$QMK_HOME/lily58_frogger_${keymap}_rp2040_ce.uf2"

    echo "🔧 Compiling $name..."
    rm -f "$built"
    qmk compile -kb lily58/frogger -km "$keymap" -e CONVERT_TO=rp2040_ce "$@"
    if [ ! -f "$built" ]; then
        echo "❌ UF2 file not found: $built"
        exit 1
    fi
    mkdir -p "$PROJECT_DIR/.build"
    cp "$built" "$PROJECT_DIR/.build/$name.uf2"
    BUILT_FILES+=("$name.uf2")
}

build_theme() {
    build "$THEMED_KEYMAP" "$1" -e THEME="$1"
}

themes() {
    local theme
    for theme in "$THEMES_DIR"/*/theme.c; do
        basename "$(dirname "$theme")"
    done
}

TARGET=${1:-$DEFAULT_THEME}
[ "$TARGET" = "$THEMED_KEYMAP" ] && TARGET=$DEFAULT_THEME
BUILT_FILES=()

if [ "$TARGET" != all ] && [ ! -f "$THEMES_DIR/$TARGET/theme.c" ] && [ ! -f "$KEYMAPS_DIR/$TARGET/keymap.c" ]; then
    echo "❌ No theme or keymap called '$TARGET'"
    echo "Themes:"
    themes | sed 's/^/  - /'
    echo "Keymaps:"
    ls -1 "$KEYMAPS_DIR" | sed 's/^/  - /'
    exit 1
fi

# Ensure setup has been run
if [ ! -L "$QMK_HOME/keyboards/lily58/frogger" ]; then
    echo "⚠️  Symlink not found. Running setup first..."
    "$PROJECT_DIR/setup.sh"
fi

if [ "$TARGET" = all ]; then
    for theme in $(themes); do
        build_theme "$theme"
    done
elif [ -f "$THEMES_DIR/$TARGET/theme.c" ]; then
    build_theme "$TARGET"
else
    build "$TARGET" "$TARGET"
fi

echo "✓ Build complete! In $PROJECT_DIR/.build:"
printf '  %s\n' "${BUILT_FILES[@]}"
echo ""
echo "🔌 To flash:"
echo "  1. Put keyboard in bootloader mode"
echo "  2. Drag & drop one UF2 file to the RPI-RP2 drive"
