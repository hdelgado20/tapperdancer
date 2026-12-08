#!/bin/sh
# Crea tapper-dancer.cia a partir del .elf que genera make.
set -e
D="${DEVKITPRO:-/opt/devkitpro}"
MAKEROM=$(command -v makefile || find "$D" -name makerom -type f | head -n 1)
if [ -z "$MAKEROM" ]; then
  echo "No encuentro makerom (instala el paquete 3dstools de devkitPro)." >&2
  exit 1
fi
ELF=$(find . -name 'tapper-dancer.elf' -not -path './.git/*' | head -n 1)
if [ -z "$ELF" ]; then
  echo "No encuentro tapper-dancer.elf: ejecuta make antes." >&2
  exit 1
fi
echo "makerom: $MAKEROM"
echo "ELF: $ELF"
"$MAKEROM" -f cia -o tapper-dancer.cia -rsf template.rsf -target t -exefslogo -elf "$ELF"
