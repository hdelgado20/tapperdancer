# Tapper Dancer

Rhythm game for Nintendo 3DS built with libctru, citro2d and NDSP. The build produces `tapper-dancer.3dsx` and `tapper-dancer.cia`.

## English

**Build on GitHub:** upload this folder to a repository, open the **Actions** tab, run the **build** workflow and download the `tapper-dancer` artifact. Local build with devkitPro: `make`, then `sh build-cia.sh`.

**Install:** copy `tapper-dancer.cia` to the `cias/` folder on the SD card and install it with FBI.

**Songs:** one folder per song on the SD card:

```
sdmc:/tapper-dancer/MY_SONG/chart.json   <- exported from the web editor
sdmc:/tapper-dancer/MY_SONG/song.wav     <- PCM 16-bit WAV
```

Convert audio with: `ffmpeg -i song.mp3 -ac 2 -ar 32000 -c:a pcm_s16le song.wav`

**Controls:** the D-pad or arrow keys hit the four lanes, and the lower touch screen does the same. Menu: up/down to choose, A or right to play. START pauses, B returns to the menu.

**Limitations:** the 3DS build draws no text yet, so songs are listed by number. The English/Spanish switch currently applies to the web version and to this README. The build has not been tested on GitHub yet; if makerom rejects `template.rsf`, check the job log.

## Español

**Compilar en GitHub:** sube esta carpeta a un repositorio, abre la pestaña **Actions**, ejecuta el workflow **build** y descarga el artefacto `tapper-dancer`. Compilación local con devkitPro: `make` y después `sh build-cia.sh`.

**Instalar:** copia `tapper-dancer.cia` a la carpeta `cias/` de la SD y instálalo con FBI.

**Canciones:** una carpeta por canción en la SD:

```
sdmc:/tapper-dancer/MI_CANCION/chart.json   <- exportado desde el editor web
sdmc:/tapper-dancer/MI_CANCION/song.wav     <- WAV PCM 16 bits
```

Convierte el audio con: `ffmpeg -i cancion.mp3 -ac 2 -ar 32000 -c:a pcm_s16le song.wav`

**Controles:** la cruceta o las flechas pulsan los cuatro carriles, y la pantalla táctil inferior hace lo mismo. Menú: arriba/abajo para elegir, A o derecha para jugar. START pausa, B vuelve al menú.

**Limitaciones:** la versión 3DS todavía no dibuja texto, así que las canciones aparecen numeradas. El cambio de idioma inglés/español afecta por ahora a la versión web y a este README. El build aún no se ha probado en GitHub; si makerom rechaza `template.rsf`, revisa el log del job.
