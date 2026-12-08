# Tapper Dancer: `make` genera tapper-dancer.3dsx y tapper-dancer.elf.
# El .cia lo crea build-cia.sh a partir del .elf.
ifeq ($(strip $(DEVKITPRO)),)
$(error "Define DEVKITPRO (usa la imagen devkitpro/devkitarm)")
endif

TARGET   := tapper-dancer
SOURCES  := source
INCLUDES := include
LIBS     := -lcitro2d -lcitro3d -lctru -lm

include $(DEVKITARM)/3ds_rules
