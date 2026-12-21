# Ediciones FULL / LITE y mapper SSF (bank switch)

> **(07/12) LITE ya NO tiene el mismo contenido que FULL.** Es el juego en MEGA MODE solo y sin voice over, para que entre en 4 MB:
> sin voice over (35 WAV -> una muestra de silencio), sin la intro cantada (la intro suena con el vgm "Opening Demo"), sin las hojas
> COMICS de las tortugas (COLOR MODE = NORMAL / MIRAGE), sin el selector MEGA / ARCADE, sin el tema de The Sewers del Arcade (ni la
> eleccion de tema en la pausa), sin la cutscene de la ciudad (tras la nieve), sin el credito de SanSenpai35, sin los perfiles (el
> atracto va directo a la tabla de puntajes), sin la pantalla de iniciales (los puntajes entran con LEO / MIK / DON / RAF) y con 5 SFX
> unificados (src/audio.h). Los recursos los saca `tools/gen_lite_res.py` (lo corren los .bat de LITE; deja los .res como estaban al
> terminar) y el codigo lo acompana con `#if TMNT_LITE` / `#if TMNT_FULL`. **Un `make` pelado ya no sirve para LITE** (falta
> `music_intro_arcade`): hay que usar `build_rom_plain.bat`, `build_rom_lang.bat <idioma> lite` o `build_rom_tester.bat lite`.
> (07/12) Tambien sin los niveles 3-1 (Central Park con nieve) y 5-2 (el dojo): el recorrido de LITE va 2-2 -> 3-2 (garage) y 5-1 -> Splinter -> Technodrome
> (`gameModeSkip`; ese codigo y sus .res quedan fuera). Y los jefes, explosiones grandes, capsulas y sprites de un nivel usan compresion APLIB en
> lugar de FAST (~76 KB menos; descomprime mas lento: si en consola un jefe se ve lento al cambiar de cuadro, `set TMNT_LITE_APLIB=0` antes de
> compilar lo desactiva). Jugadores y foot soldiers siguen en FAST.

> **(12/12) Edicion MEGA5** (`tools\mapper\build_rom_mega5.bat [es|pt] [tester]`): CON mapper SSF (cabecera `SEGA SSF`) pero con tope de 5 MB.
> Es FULL sin el modo ARCADE (ni selector MEGA / ARCADE, ni la fila COLOR MODE de OPCIONES: siempre Mega Mode), sin las paletas COMICS y MIRAGE (ni
> las hojas COMICS), sin la intro cantada (suena el vgm), sin la cutscene de la ciudad, sin los perfiles y con los SFX parecidos unificados;
> jefes y sprites de nivel en APLIB. Conserva voice over, nieve, dojo, skate, credito de SanSenpai35 e iniciales. Recursos: `tools/gen_lite_res.py mega5`
> (lo corre el .bat y deja los .res como estaban); codigo: `#if TMNT_MEGA5` y `#if TMNT_SLIM` (= LITE o MEGA5, src/build_config.h).
> `check_edition.py mega5` falla si la ROM pasa de 5 MB y deja `_mega5.bin` y `_mega5_pad5mb.bin`. Ver DEVLOG 398.

**Una sola base de codigo (rama `main`), dos ediciones** (01/11; antes eran dos ramas, `main` y `mapper`):

| Edicion | Script | Cabecera | Para quien |
| --- | --- | --- | --- |
| **LITE** (sin mapper, hasta 4 MB) | `tools\mapper\build_rom_plain.bat` | `SEGA MEGA DRIVE`, fin 0x3FFFFF | flash carts viejos (Everdrive MD v2.6 y anteriores, chinos de 4 MB), cartuchos sin mapper, y cualquier emulador. **Descarga recomendada mientras entre en 4 MB.** |
| **FULL** (mapper SSF, puede pasar de 4 MB) | `tools\mapper\build_rom_ssf.bat` | `SEGA SSF`, fin 0x7FFFFF | emuladores con SSF, Mega EverDrive PRO y similares |

La edicion sale del flag de SGDK `ENABLE_BANK_SWITCH` (los scripts lo ponen) y `src/build_config.h` la
expone al codigo como `TMNT_FULL` / `TMNT_LITE` (y `TMNT_EDITION`). Hoy el contenido es el mismo en las
dos. Cuando la ROM pase de 4 MB, lo "extra" que no entre se envuelve en `#if TMNT_FULL ... #endif` y sus
recursos van en `.res` propios que LITE no incluye. LITE muestra `LITE` en el menu de titulo (para los
reportes de bugs). Cada script termina con `check_edition.py`, que comprueba la cabecera (y que LITE
entre en 4 MB) y deja `out\tmnt_megadrive_port_<version>_full_pad5mb.bin` (FULL rellena a 5 MB: la que se publica; tambien deja `_full.bin` sin relleno) / `_lite.bin`.

## Mapper SSF (bank switch)

Para que la ROM pueda pasar de 4 MB se usa el mapper oficial de Sega (el de
Super Street Fighter II) que trae SGDK (`ENABLE_BANK_SWITCH`).

## Como reparte la ROM SGDK

- Los primeros **3 MB** (0x000000-0x2FFFFF) se ven siempre igual: ahi van el
  codigo y todo lo que se lee DIRECTO de la ROM.
- Las regiones 6 y 7 (0x300000-0x3FFFFF) son las **ventanas** que SGDK cambia
  para leer los datos "FAR" (todo lo que este despues de los 3 MB). Las
  funciones de SGDK (motor de sprites, `VDP_loadTileSet`, `VDP_drawImageEx`,
  `VDP_setTileMapEx`...) lo hacen solas con `FAR_SAFE`.

Lo que NO puede ir mas alla de los 3 MB (va en archivos `.res` con `NEAR`):

- **Audio** (`audio.res`): el Z80 lee la musica y los samples de la ROM
  mientras suenan; si SGDK cambia una ventana en el medio, se escucha basura.
- **Lo que el codigo lee crudo**: fondos streameados (`stage_bg`), tiles que
  se suben cuadro por cuadro (fuego, humo, barra de vida, Splinter, secciones
  del 2-1, capsulas, chispas), mapas leidos celda por celda (2-1, intro,
  ascensor, sala final).
- **Sprites sin comprimir que se suben con DMA en cola**: la cola se ejecuta
  en el VBlank y para entonces la ventana puede apuntar a otro banco. Por eso
  en los archivos FAR todos los sprites van comprimidos (`FAST`): se
  descomprimen en RAM en el momento.

| Archivo | Reparto | Por que |
| --- | --- | --- |
| audio, level1, level2, level2_1, level3_1, level4_1, level5_1, level6_1, level7_1, level8_1, level9_1, level_snow, level_dojo, props_2_1, intro_tmnt, roof_april, cut_kiss_near, cut_city | NEAR | lectura directa / Z80 |
| chars, enemies, final_bosses, granitor_res, traag_res, baxter_res, profiles, intro, menus, credits, cutscenes, idle_missile_res, roof_april_far, level_snow_far, level_dojo_far, level4_1_far, level5_1_far, level6_1_far, level7_1_far, level8_1_far, props_2_1_far, cut_city_far | FAR | solo funciones de SGDK, sprites comprimidos; (30/11) los tiles de fondo streameados (`*_tiles` de stage_bg) tambien: stage_bg los lee con FAR_SAFE |

Sprites que quedan SIN comprimir a proposito (el codigo sube sus tiles a mano
o con `DMA_QUEUE`): `factory_capsule`, `taladro_capsula`, `sparks`,
`spark_ascensor`, `fw_moto`, `sk_cop_body`, `sk_cop_rotor`, `snow_flake_spr`.

## Reglas para lo nuevo

- Un recurso que el codigo lea por puntero (`->tiles`, `->tilemap->tilemap`,
  un `BIN`) o que suene → a un `.res` NEAR.
- Un sprite o una imagen que solo se cargan con funciones de SGDK → puede ir
  a un `.res` FAR (por ejemplo `levelX_far.res`, como `roof_april_far.res`).
  Si es un sprite, comprimido (`FAST`).
- Nada de `VDP_loadTileSet(..., DMA_QUEUE)` con datos FAR sin comprimir.
- Lo NEAR tiene que entrar en 3 MB: `check_mapper.py` lo controla en cada
  build.

## Cuadros de sprite SIN comprimir en FAR: patch de DMA (11/11)

rescomp deja SIN comprimir los cuadros chicos aunque el sprite diga `FAST` (si el LZ4W no achica,
queda `compression = 0`). Medido en la 0.5.0: 70 tilesets sin comprimir pasados el 0x300000 (proyectiles
y efectos: `shredder_fx`, `frosty_missile`, `tnt_sprite`, `foot_gun_fx`, `techno_tube`, `krang_zap`,
`boomerang_sprite`, 1 cuadro del `foot_soldier`, etc.). El motor de sprites los sube con
`DMA_queueDma(FAR_SAFE(...))`: el DMA sale en el VBlank y, si en el medio otro `FAR_SAFE` cambio la
ventana de banco, lee OTROS bytes: tiles rotos aleatorios en consola real (el reporte de hardware de la 0.5.0).

Arreglo: `tools\mapper\sgdk_sprite_far_dma.patch` (parche a `C:\SGDK\src\sprite_eng.c`, funcion `loadTiles`):
si el cuadro esta en >= 0x300000 se copia a la RAM del DMA (`DMA_copyAndQueueDma`) mientras el banco esta
mapeado. Aplicarlo (a mano son 6 lineas) y correr `build_sgdk_lib_ssf.bat`; `check_mapper.py` avisa si falta.

### Subidas de tiles que se perdian (11/11b, 0.5.2)

`loadTiles` de SGDK ignoraba el resultado de la cola DMA (80 entradas) y del buffer temporal (8 KB): si estaban
llenos, la subida se perdia y el sprite quedaba con los tiles viejos para siempre (en las puertas/huecos del Dojo,
que tienen el cuadro quieto, eso se ve como graficos rotos hasta que cambian de cuadro). Con muchos sprites a la
vez (Dojo corriendo a la derecha) pasa en consola real y no en emulador.
Arreglo: `tools\mapper\sgdk_sprite_upload_retry.patch` (`C:\SGDK\src\sprite_eng.c`): `loadTiles` devuelve si pudo
encolar y `SPR_update` conserva `NEED_TILES_UPLOAD` para reintentar en el proximo cuadro. Despues de aplicarlo,
`build_sgdk_lib_ssf.bat`; `check_mapper.py` avisa si falta.

## Compilar

(LITE: solo `tools\mapper\build_rom_plain.bat`, no necesita nada mas.)

1. Una vez (FULL) (y cada vez que se actualice SGDK): `tools\mapper\build_sgdk_lib_ssf.bat`
   arma `C:\SGDK\lib_ssf\libmd.a`. La libreria normal no se toca.
   Necesita que `C:\SGDK\inc\config.h` acepte el flag desde afuera:
   ```c
   #ifndef ENABLE_BANK_SWITCH
   #define ENABLE_BANK_SWITCH      0
   #endif
   ```
   (cambio hecho el 23/10; sin el flag queda en 0 como siempre).
2. La ROM: `tools\mapper\build_rom_ssf.bat` (hace `clean`, compila con
   `-DENABLE_BANK_SWITCH=1` y corre `check_mapper.py`). La cabecera sale como
   `SEGA SSF` (src/boot/rom_head.c).
3. Para cambiar de edicion no hace falta cambiar de rama: los dos scripts hacen `clean`
   antes (los objetos de `out\` de una edicion no sirven en la otra).

## Donde corre

Emuladores que soporten el mapper SSF con la cabecera "SEGA SSF" (por ejemplo
Genesis Plus GX y BlastEm; Gens viejo probablemente no) y la Mega EverDrive.
Un cartucho fisico necesita una placa con mapper.

**Ojo (01/11, reporte de la comunidad con la 0.4.0):** la idea de que "mientras
la ROM no pase de 4 MB, la ROM con mapper corre igual en cualquier lado" NO se
cumplio en hardware real:

| Flash cart | Con mapper (`build_rom_ssf.bat`) | Sin mapper (`build_rom_plain.bat`) |
| --- | --- | --- |
| Mega EverDrive PRO (firmware ultimo) | arranca | arranca |
| Everdrive MD v2.6 | arranca SOLO con `SSF_BANKS_6_7_ONLY` (ver abajo); con SYS_resetBanks de SGDK sin tocar, NO | arranca |
| Everdrive chino antiguo (solo hasta 4 MB), MD1 PAL | NO arranca | (esperado: arranca, sin confirmar) |

El v2.6 dice soportar SSF2 pero en la practica es parcial (la cabecera
`SEGA SSF` y/o las escrituras a 0xA130F1-FF al arrancar). Como la ROM mide menos
de 4 MB (3,87 MB), el mapper no hace falta: **mientras entre en 4 MB, publicar
la ROM sin mapper** (`tools\mapper\build_rom_plain.bat`, cabecera `SEGA MEGA
DRIVE`, fin de ROM 0x3FFFFF) como descarga principal. El mapper solo vale la
pena si la ROM pasa de 4 MB, y ahi habra que ver como lo resolvio Mr. Todd X
(un Shinobi beta de 5 MB que si anda con SSF2 en el Everdrive MD viejo).

## Prueba para el Everdrive MD v2.6 (01/11) -- CONFIRMADA

Hipotesis (sin confirmar): `SYS_resetBanks` de SGDK escribe en los bancos 1-7 al arrancar, pero el SSF2
original solo usa el 6 y el 7; los carts tempranos "no soportan la especificacion completa del mapper"
(Chilly Willy, SpritesMind). Se edito `C:\SGDK\src\mapper.c` (original en `mapper.c.orig`): con
`-DSSF_BANKS_6_7_ONLY=1` reinicia solo 6 y 7. Pasos:

1. `tools\mapper\build_sgdk_lib_ssf.bat` (recompila `lib_ssf` con el flag nuevo).
2. `tools\mapper\build_rom_ssf.bat` -> `out\tmnt_megadrive_port_<version>_full.bin`.
3. `python tools\mapper\pad_rom_test.py` -> `..._full_pad5mb.bin` (el v2.6 solo activa el mapper con ROMs > 4 MB).
4. Pedir a quien tiene el v2.6 que pruebe, en este orden: la `_full` (3,9 MB) y la `_full_pad5mb`.

Si arranca: la edicion FULL anda tambien en el v2.6 y se puede publicar (LITE queda de respaldo).
Si no: queda el encabezado (preguntar a Mr. Todd X como hizo el Shinobi de 5 MB).

**Resultado (01/11, tester del v2.6):** el arreglo funciono: la edicion FULL con `SSF_BANKS_6_7_ONLY`
arranca y anda con el mapper en el Everdrive MD v2.6 (el mismo cart que ya corre el SSF2 y el
Shinobi de Mr. Todd X). Era la hipotesis: `SYS_resetBanks` escribia en los bancos 1-5, que el
SSF2 no usa. Reporto "algunos pixeles que parpadean", sin detalle: puede ser del arte original
o de la lectura FAR a traves del mapper (ver arriba: DMA en cola con datos FAR sin comprimir).
Pendiente: pedir cuando/donde aparecen (captura o escena) y descartar un bug del reparto NEAR/FAR.
**Desde ahora `build_sgdk_lib_ssf.bat` SIEMPRE compila con `-DSSF_BANKS_6_7_ONLY=1`** (ya viene asi).

## Graficos corruptos pasados los 4 MB: LZ4W_LOOKBACK (05/11)

**Sintoma:** con la ROM > 4 MB, los globos del intro del 1-1 ("Fire!", "Hang on April!") salian
con rayas negras. Pasaba en el 23/10 y el 28/10 y se "arreglaba" achicando la ROM.

**Causa (reproducida en Genesis Plus GX con la `_full.bin` real):** el descompresor LZ4W de SGDK
(`.lm_rom` en `src/tools_a.s`) puede copiar bytes **de la ROM** con un offset de 16 bits *con
signo*: hasta ~32 KB **antes** del stream (rescomp deduplica contra recursos anteriores). Con la
ROM plana eso funciona, pero con bank switch lo que hay debajo del inicio de la ventana NO es lo
que hay antes en la ROM. `roof_baloon` queda en 0x40211C (pagina 8, a 8 KB del inicio); SGDK la
mapeo en la region 6 (0x300000) y la copia leyo de la region 5 (pagina 5) en vez de la 7. Solo
afecta datos en los primeros 64 KB de una pagina >= 6 (con la ROM < 4 MB las paginas 6 y 7
quedan con su vecina de abajo mapeada, por eso nunca se vio).

**Arreglo:** `C:\SGDK\src\mapper.c` (parche `tools\mapper\sgdk_mapper_lz4w_lookback.patch`): si el dato
esta en los primeros 64 KB de la pagina N, se mapea N-1 en la region 6 y N en la 7 y se devuelve
la ventana alta (0x380000). Costo: a lo sumo 1 escritura de mas por acceso. Limite: dos punteros
FAR vivos a la vez solo se garantizan si el segundo NO esta cerca del inicio de otra pagina.

Para aplicarlo: copiar/aplicar el parche en `C:\SGDK\src\mapper.c` y correr
`tools\mapper\build_sgdk_lib_ssf.bat` (recompila `lib_ssf`). `check_mapper.py` falla si la ROM pasa
de 4 MB y el parche no esta aplicado o `lib_ssf` es mas vieja que `mapper.c`.
Verificado en emulador *modelando* el mapeo (no se recompilo SGDK ahi): con la region 5 viendo la
pagina anterior los tiles del globo salen identicos a los de una ROM que anda.
