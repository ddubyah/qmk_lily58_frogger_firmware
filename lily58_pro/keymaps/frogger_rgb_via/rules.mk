ENCODER_MAP_ENABLE = yes
VIA_ENABLE = yes
CONSOLE_ENABLE = yes

# The character and colours to build in, from themes/. Set by ./build.sh <theme>
THEME ?= blue_lou
ifeq ($(wildcard $(KEYMAP_PATH)/themes/$(THEME)/theme.c),)
    $(error Theme '$(THEME)' not found in $(KEYMAP_PATH)/themes)
endif

SRC += display.c themes/$(THEME)/theme.c
