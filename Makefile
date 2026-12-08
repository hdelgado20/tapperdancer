# Tapper Dancer: compila directamente con devkitARM, sin depender de 3ds_rules.
# make -> tapper-dancer.elf y tapper-dancer.3dsx ; sh build-cia.sh -> tapper-dancer.cia
ifeq ($(strip $(DEVKITPRO)),)
$(error "Define DEVKITPRO (usa la imagen devkitpro/devkitarm)")
endif

TARGET  := tapper-dancer
DEVKITARM ?= $(DEVKITPRO)/devkitARM
CC      := $(DEVKITARM)/bin/arm-none-eabi-gcc
SRC     := $(wildcard source/*.c)
OBJ     := $(SRC:.c=.o)
ARCH    := -march=armv6k -mtune=mpcore -mfloat-abi=hard -mtp=soft
CFLAGS  := -g -Wall -O2 -mword-relocations -ffunction-sections $(ARCH) -DARM11 -D_3DS -I$(DEVKITPRO)/libctru/include
LDFLAGS := -specs=3dsx.specs -g $(ARCH) -L$(DEVKITPRO)/libctru/lib
LIBS    := -lcitro2d -lcitro3d -lctru -lm

all: $(TARGET).3dsx

$(TARGET).elf: $(OBJ)
	$(CC) $(OBJ) $(LDFLAGS) $(LIBS) -o $@

$(TARGET).3dsx: $(TARGET).elf
	3dsxtool $< $@

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJ) $(TARGET).elf $(TARGET).3dsx

.PHONY: all clean
