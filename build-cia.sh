#!/bin/sh
# Crea tapper-dancer.cia a partir del .elf que genera make.
set -e
ELF=$(find . -name 'tapper-dancer.elf' -not -path './.git/*' | head -n 1)
if [ -z "$ELF" ]; then
  echo "No encuentro tapper-dancer.elf: ejecuta make antes." >&2
  exit 1
fi
echo "ELF: $ELF"
makerom -f cia -o tapper-dancer.cia -rsf template.rsf -target t -exefslogo -elf "$ELF"
