# Tapper Dancer: make genera tapper-dancer.3dsx y make cia genera tapper-dancer.cia
ifeq ($(strip $(DEVKITPRO)),)
$(error "Define DEVKITPRO (usa la imagen devkitpro/devkitarm)")
endif

TARGET   := tapper-dancer
SOURCES  := source
INCLUDES := include
LIBS     := -lcitro2d -lcitro3d -lctru -lm

include $(DEVKITARM)/3ds_rules

$(OUTPUT).cia: $(OUTPUT).elf template.rsf
	makerom -f cia -o $@ -rsf template.rsf -target t -exefslogo -elf $(OUTPUT).elf

cia: $(OUTPUT).cia

.PHONY: cia
