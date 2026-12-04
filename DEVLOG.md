# Diario de desarrollo — TMNT: The Arcade Game (port para Sega Mega Drive)

**Desarrollo:** Gustavo Valenzuela · **Herramientas:** SGDK (C), Aseprite, VS Code + Genesis Code, emuladores Gens/BlastEm · **Sprites:** ripeos del arcade original por Napalm

> Este diario fue reconstruido retroactivamente el 19/07/2026 a partir del
> historial de git, las fechas de los assets del repositorio y las notas de
> las sesiones de trabajo. A partir de acá, la idea es mantenerlo al día
> agregando una entrada por sesión de trabajo.

---

## Febrero 2025 — Los primeros experimentos

Antes de que existiera el repo, el proyecto arrancó como una serie de
prototipos sueltos en SGDK. De esta época sobreviven los assets más viejos:
el logo de TMNT y la pantalla de selección de personaje (retratos en escala
de grises que se "encienden" al seleccionar, el cursor con forma de
tortuga, la sheet de caras del HUD), la música de selección convertida a
VGM desde el arcade, y las primeras pruebas de concepto del nivel 1:
`bg_test.png` y `firetest.png` — ya desde el principio la idea fue que la
Escena 1 (el departamento en llamas donde está atrapada April) tuviera el
fuego animado en primer plano como protagonista.

## Abril–Mayo 2026 — Se retoma: intro y arquitectura de escenas

Después de una pausa larga, el proyecto se retomó con dos frentes:

- **Intro estilo arcade:** el logo de SEGA no podía ser un logo estático —
  Rocksteady entra corriendo y lo choca (sprites de abril de 2026), con
  efecto de sonido de golpe y música de intro en VGM.
- **Máquina de estados de escenas** (`scenes.h`, mayo 2026): cada pantalla
  del juego es una función `showXxx()` que devuelve el `SceneId` siguiente,
  y `main.c` es un simple switch que va encadenando escenas. Esta decisión
  temprana resultó clave: agregar pantallas nuevas después fue siempre
  trivial.

También de esta época: la música del nivel 1 (`fire_v3.vgm`) y la
configuración del emulador Gens para probar.

## 25 de junio de 2026 — Nace el repositorio

Primer commit y README. El proyecto se formaliza: estructura estándar de
SGDK (`src/`, `res/`, `out/`), licencia de proyecto fan no comercial, y
créditos a Konami, a Stéphane Dallongeville (SGDK) y a la comunidad de
preservación.

## 26–27 de junio — Selección de personaje y módulo del jugador

- La selección de personaje pasa de ser una maqueta a funcionar de verdad:
  el sprite de la tortuga elegida se muestra en pantalla (commit del 26/06).
- **Refactor importante** (27/06): el código del jugador se separa en un
  módulo propio (`player.c/h`) con máquina de estados para las animaciones
  (IDLE, WALKING, ATTACKING, JUMPING, HURT, GRABBED). El diseño es
  multi-instancia desde el día uno — todas las funciones reciben un
  `Player*` — pensando en el modo de 2 jugadores.

## 30 de junio — Los assets definitivos

Día grande de arte: las cuatro tortugas quedan en spritesheets de grilla
13×13 tiles (frames de 104×104 px, 18 animaciones cada una: idle, patada,
combo de 3 golpes, salto, patada en salto, caminatas, especial, hits de
frente y de espalda, levantarse, agarrado) y el fondo completo del nivel 1
queda armado: **1376×224 px**, más ancho que cualquier plano que la Mega
Drive pueda dibujar. Ese ancho forzó una de las técnicas centrales del
proyecto (ver 15/07).

## 15 de julio — Fuente arcade y streaming del fondo

- **Fuente del arcade** ripeada y adaptada (ASCII 32..126) para el título
  del nivel: "SCENE 1 — FIRE! WE GOTTA GET APRIL OUT!!" apareciendo letra
  por letra (efecto typewriter con skip por START). Lección aprendida: la
  fuente se exporta con `TILESET ... NONE NONE` porque la deduplicación de
  rescomp rompe el mapeo 1:1 entre caracter ASCII y tile.
- **Streaming de columnas del fondo:** como el nivel (1376 px) no entra en
  ningún plano, el tileset completo (~495 tiles únicos) se carga una sola
  vez a VRAM y el plano BG_B funciona como ventana circular de 64 columnas:
  a medida que la cámara avanza se dibujan columnas nuevas por el borde
  derecho pisando las que ya salieron por el izquierdo. Como el beat-em-up
  nunca retrocede, solo hay que revelar hacia adelante. El tilemap va sin
  comprimir (`NONE`) para poder indexarlo directo desde ROM.

Además: selección de 1 o 2 jugadores, cámara con dead-zone, XGM2 como
driver de audio (permite control de volumen — la música del nivel saturaba
y se bajó al 40%).

## 16–17 de julio — Primeros enemigos

Primer foot soldier (sheet provisional de 7×8 tiles, solo idle y caminata)
con IA básica de patrulla/persecución/ataque, spawns por trigger de cámara
y el **flash blanco al recibir golpe**: en vez de parpadear la visibilidad
(que se notaba poco), el sprite cambia su atributo de paleta a una línea
PAL3 cargada toda en blanco — cero DMA por golpe. También se fijó el mapa
de paletas del nivel: PAL0 fondo, PAL1 tortugas (las 4 comparten paleta
unificada), PAL2 enemigos, PAL3 flash.

## 18 de julio — El fuego, el sheet nuevo del foot soldier y la VRAM

Sesión intensa. Entra el spritesheet definitivo del foot soldier (grilla
5×5 de 104×104, la misma que las tortugas: idle, walk, kick con salto,
uppercut, walk_up) y el fuego del primer plano. Tres batallas técnicas:

1. **El fuego por scroll no entraba en VRAM.** El plan original era el
   truco clásico: dibujar la tira de 8 frames (512 px = ancho exacto del
   plano circular) y correr el scroll de BG_A de a -64 px para animar sin
   costo. Pero al medir el asset real: ~400 tiles únicos de fuego + ~495
   del fondo + ~540 de sprites (2 tortugas + 4 foot soldiers de 104×104)
   = ~1550 tiles sobre ~1400 disponibles. No entraba ni en modo 1 jugador.
   **Solución final: animación por streaming de tiles** — un solo frame
   (64 tiles) vive en VRAM, el tilemap lo repite a lo ancho de la pantalla,
   y cada 8 frames de juego se pisa con el frame siguiente vía cola DMA
   (2 KB por paso, nada para el presupuesto de vblank). Bonus: todas las
   celdas de fuego quedan en fase y el scroll de BG_A queda libre para el
   HUD. La tira se reorganizó en vertical (`fire_strip.png`, 64×512) para
   que los 64 tiles de cada frame queden contiguos en ROM.
2. **El build que "no cambiaba nada":** los fuentes nuevos no estaban donde
   el makefile los tomaba y el emulador relanzaba la ROM vieja. Y al
   arreglarlo apareció un bug fantasma: rescomp (Java) lee los `.res` con
   charset Cp1252, y una "Í" mayúscula en un comentario UTF-8 (byte 0x8D,
   indefinido en Cp1252) tiraba `Input length = 1`. **Regla desde entonces:
   comentarios de los `.res` siempre en ASCII.**
3. **Presupuesto de sprites:** el default de `SPR_init()` (420 tiles) no
   alcanza para 2 tortugas + 4 foot soldiers grandes → `SPR_initEx(600)`.
   De acá salió también el tope de diseño: máximo 4 foot soldiers
   simultáneos en pantalla.

Con el sheet nuevo, la IA se completó: movimiento vertical para alinearse
en profundidad con el jugador, ataques kick (con lunge de ~30 px) y
uppercut elegidos al azar, walk_up cuando sube, flip según dirección real.

## 18–19 de julio — De demo técnica a juego jugable

Tanda grande de game feel, en fases:

- **Daño enemigo → tortuga (Fase 1):** hasta acá los enemigos "atacaban"
  sin colisión. Se implementó hitbox activa solo durante la ventana real
  del golpe (el lunge del kick, el tramo medio del uppercut), un golpe por
  swing, y la reacción del jugador: animación correcta según de dónde vino
  (HIT_1/HIT_2 alternados de frente, HIT_BEHIND por la espalda), knockback
  de ~20 px, 45 frames de invulnerabilidad con parpadeo, y esquive aéreo
  (saltando no te pegan).
- **Agresividad (Fase 2):** los enemigos se encimaban y atacaban sin pausa.
  Ahora cada uno tiene cooldown personal entre ataques (60-91 frames, con
  azar para que no sean un metrónomo), hay cupo global de 2 atacantes
  simultáneos (el resto rodea a distancia en un "anillo de espera" de
  ~72 px, el circling clásico del género), distancia de frenado de 36 px y
  separación de a pares para que no se apilen entre ellos.
- **Targeting en 2P (Fase 3):** el bug de que "ignoran al player 2" venía
  de elegir al jugador más cercano cada frame — el target oscilaba y en la
  práctica quedaban clavados en P1. Ahora cada enemigo tiene un target
  asignado al spawnear (al jugador con menos enemigos encima) y re-evalúa
  cada 32 frames con histéresis de 48 px.
- **Hitbox de las tortugas y combos:** pegarle a los enemigos era casi
  imposible por dos bugs: la ventana de golpe se medía desde el borde del
  frame (pegaba "arriba" del personaje, no adelante, justo donde los
  enemigos ya no se paran) y el combo B-B-B solo encadenaba si apretabas B
  en el frame exacto de fin de animación (ventana de 1/60 s). Solución:
  hitbox medida desde el centro con 64 px de alcance frontal (más que el
  rango de ataque enemigo: le pegás antes de que te pegue) y tolerancia
  simétrica en profundidad; y para el combo, buffer de input durante todo
  el swing + ventana de enlace de 20 frames. De paso apareció un regalo:
  la patada en salto no golpeaba (nunca se chequeaba) — ahora sí.
- **Cámara:** el scroll ahora arranca cuando el personaje pasa apenas la
  mitad de la pantalla (dead-zone 120), y en 2P la cámara —que la mueve el
  jugador más adelantado— se topea antes de dejar al rezagado fuera de
  pantalla; el adelantado choca contra el borde visible en vez de salirse.
- **Spawner por oleadas:** en vez de un enemigo por trigger, cada punto
  del nivel manda una oleada: 3 en el primero (2 de frente + 1 por la
  espalda) y 4 en el resto (2 y 2), con lanes de profundidad variadas para
  que no entren en fila india. Nacen fuera de pantalla por ambos flancos,
  ya persiguiendo. Si no hay cupo, quedan pendientes y gotean a medida que
  el jugador libera lugar. Total del nivel: 23 foot soldiers.
- **Pantalla de créditos SGDK:** se habilitó la escena reservada, bilingüe
  ES/EN con la fuente arcade: el juego fue creado con SGDK (obra de
  Stéphane Dallongeville), gracias a Napalm por el ripeo de los sprites,
  desarrollo de Gustavo Valenzuela.
- **Marcos del HUD:** `hud_1p`/`hud_2p` (72×32) en la franja superior de
  32 px que el fondo deja libre, dibujados en BG_A con prioridad alta (por
  encima de la acción, estilo arcade) y compartiendo la paleta de las
  tortugas para no gastar línea. Falta llenarlos: vidas, puntos y barra.

## 19 de julio (tarde) — Recalibración del salto y el especial

Sesión de game feel sobre el control de las tortugas:

- **Salto por fases:** la animación del salto ya no corre sola — se apaga la
  auto-animación del sprite (`SPR_setAutoAnimation`) y los frames se
  eligen a mano según la física: frame 0 durante la subida, loop del frame
  1 al anteúltimo en el ápice y la caída, y el último frame aparece recién
  ~2 frames antes de tocar el suelo (predicho con la velocidad actual).
- **Jump kick con dos variantes:** golpe solo = frame 0, vuelo normal;
  golpe + dirección en X = frame 1 y la tortuga viaja sola con ímpetu a
  4 px/frame (el doble del control aéreo normal) con la trayectoria
  comprometida — llega bastante más lejos.
- **Botón A remapeado al ESPECIAL:** antes disparaba ANIM_KICK (que queda
  reservada); ahora A y B+C ejecutan el especial, que mata foot soldiers
  de un solo golpe (aplica el HP completo como daño). Pendiente: cuando
  exista el sistema de HP, usar el especial debe restar vida al jugador,
  como en el arcade.
- **Saltito visual del especial:** el arte del ESPECIAL ya se lee como un
  salto en el lugar, así que mientras dura la animación el sprite se
  dibuja `PLAYER_SPECIAL_LIFT` (8 px, constante ajustable en `player.h`)
  más arriba en pantalla. Es un offset puramente de RENDER: se aplica solo
  en el `SPR_setPosition` final de `updatePlayer()`, la `p->y` lógica
  (lane de profundidad, hitbox, Y-sorting) no se toca para nada.

## 19 de julio (noche) — Movilidad en el aire y piso más amplio

Ajuste fino de fidelidad al arcade, a partir de revisar el original:

- **Salto con movimiento en Y:** en el arcade, saltando la tortuga se puede
  seguir reposicionando también en profundidad (arriba/abajo), no solo en
  X. Antes acá el salto solo dejaba mover X porque la física del salto
  usaba directamente `p->y` para simular el arco vertical (crecía/decrecía
  con `jumpVel`+gravedad), y tocarlo con input hubiera roto esa cuenta.
  **Refactor:** se separó la altura del salto a un campo nuevo, `jumpZ`
  (offset puramente VISUAL que se resta al dibujar), dejando `p->y` libre
  para representar siempre la lane real de profundidad — igual en el aire
  que caminando. Efecto colateral bueno: el Y-sorting (`SPR_setDepth`) y el
  alcance del jump kick (`playerAttackHits`) quedaron más simples y más
  correctos, porque ya no hace falta ningún caso especial para el estado
  de salto (antes usaban `groundY` como parche).
- **Piso más ancho:** los límites de la lane (`BOUND_LANE_TOP/BOTTOM`,
  antes 150/192) se ampliaron 1 tile (8px) en cada extremo → 142/200.
  Se replicó el mismo ajuste en `ENEMY_LANE_TOP/BOTTOM` (`enemy.h`) para
  no dejar franjas de la vereda sin cobertura de la IA enemiga.

## 19 de julio (noche, cont.) — Pared diagonal del final del nivel

Comparando contra el arcade original apareció un bug de colisión: al final
del nivel hay un hueco de escalera/fire escape dibujado en el fondo en
PERSPECTIVA (diagonal), pero el límite de movimiento era una línea vertical
recta. Resultado: en las lanes de atrás (más cerca del fondo) el personaje
podía caminar "sobre" la pared dibujada, quedando visualmente parado en el
aire encima de la estructura diagonal.

**Solución:** se midió el borde sólido real directamente sobre
`bg01_completa.png` (script en Python, detectando dónde el color de piso
deja de ser piso) — dio un punto de referencia en cada extremo de la lane:
X≈1308 en la lane del fondo (Y=142) y X≈1352 en la lane del frente (Y=200).
Con esos dos puntos se interpola linealmente (`levelEndWallX` en
`player.c`, `enemyMaxX` en `enemy.c`) para obtener el tope de X real según
la profundidad de cada personaje, en vez de un límite fijo. Se aplicó
tanto al jugador (reemplaza el límite derecho en los clamps de caminar,
patada en salto y knockback) como a los foot soldiers (persecución,
lunge del kick y separación de grupo) — nadie puede ya cruzar la pared,
en ninguna lane.

## 21 de julio de 2026 — Contenido del HUD: barra de vida, vidas y puntaje

Se llenó el marco del HUD con sus tres indicadores, estilo arcade, sin
tocar el tamaño del marco: todo entra en el `hud_1p.png`/`hud_2p.png`
original (72x32), en las 2 filas de tiles de interior útil:

- **Distribución compacta (como el arcade):** fila superior = "1UP" (pintado
  en el arte) + PUNTAJE alineado a la derecha; fila inferior = VIDAS a la
  izquierda + BARRA a la derecha. Nada pisa el fondo del nivel: todo queda
  en la franja negra superior. (Un primer intento agrandó el marco a 72x48,
  pero quedó demasiado alto; se volvió al 72x32 achicando la barra.)
- **Barra de vida (`hp_bar.png`, 11 frames de 32x8):** frame 0 = 10 barras,
  frame 10 = 0 barras. El arte original era 32x16; se recortó por script a
  32x8 (una fila de tiles) aprovechando que los segmentos son columnas
  uniformes, para que quepa junto al puntaje en las 2 filas del marco.
  Comparte la paleta de las tortugas (PAL1). Se dibuja como **TILES en BG_A**
  (prioridad alta, igual que el marco), NO como sprite: no gasta presupuesto
  de `SPR_initEx` ni pelea con el layering sprite/plano. Un frame (4x1 = 4
  tiles) vive en VRAM por jugador y, al recibir un golpe, se pisa con el
  frame siguiente vía DMA — la misma técnica de streaming que el fuego. En
  `.res` va `NONE NONE` para indexar cada frame directo desde ROM
  (`frame N -> tile N*4`).
- **Vida / vidas / puntaje en el jugador:** `Player` ganó `health` (0..10,
  arranca lleno), `lives` (arranca en 3) y `score`. Cada golpe de un foot
  soldier resta una barra (`damagePlayer`); al vaciarse se pierde una vida y
  la barra se recarga. Matar un foot soldier suma 1 al puntaje del jugador
  que lo remató (se detecta la transición a `ENEMY_STATE_DEAD` en el bucle
  de colisiones de `scenes.c`).
- **Vidas y puntaje como TEXTO** (fuente por defecto, `VDP_drawText`) sobre
  BG_A. Se dibujan en **PAL3** aprovechando que la paleta "flash" es blanco
  puro en todos sus índices → texto blanco sin gastar una línea propia. El
  HUD cachea lo último dibujado y solo reescribe VRAM cuando algo cambia.
- **Knockout al perder una vida:** cuando se agota la barra, la tortuga entra
  en `STATE_KO` y muestra el último frame de `ANIM_HIT_BEHIND_2` (la pose
  tirada) durante `PLAYER_KO_FRAMES` (~1.2s) antes de revivir. Al revivir se
  recarga la barra y arranca la invulnerabilidad de respawn.
- **Parpadeo sólo al revivir:** se separó la invulnerabilidad "lógica"
  (`invincible`, sin efecto visual) del parpadeo (`blinkTimer`). Un golpe
  normal ya NO hace parpadear al sprite (queda visible durante sus i-frames);
  el parpadeo clásico quedó reservado para el respawn tras perder una vida.
- **Game over:** al llegar a 0 vidas se muestra la pose de knockeado y recién
  ahí se corta el nivel (`isPlayerGameOver` devuelve el flag `gameOver`, que
  se activa al final del KO).

## 21 de julio (cont.) — Ajustes del KO, escena de Game Over y bug de scroll

Tres correcciones tras probar el HUD y la muerte:

- **Frame exacto del KO:** la pose de tortuga tirada es el frame 11 (la "12a")
  de `ANIM_HIT_BEHIND_2`. Antes se reproducía la animación entera (loop off) y,
  como los 12 frames a FAST 7 tardan ~84 frames pero el KO dura 70, la tortuga
  revivía ANTES de llegar a la pose. Ahora se salta DIRECTO al frame 11 con la
  auto-animación apagada (`SPR_setAutoAnimation(FALSE)` + `SPR_setAnimAndFrame`)
  y se congela ahí; al revivir se reactiva la auto-animación.
- **Escena de Game Over:** nueva `SCENE_GAME_OVER` (`showGameOver` en
  `scenes.c`, caso en `main.c`). Muestra "GAME OVER" en blanco sobre negro
  (fuente por defecto, blanco puesto en el índice 15 de PAL0), espera ~4s o
  START, y reinicia desde el logo de SEGA. El nivel ahora sale a esta escena
  en vez de ir directo a SEGA.
- **Bug de scroll heredado:** al reiniciar tras un game over, el logo TMNT del
  menú aparecía corrido a la derecha. Causa: `clearScene()` limpiaba los planos
  pero NO reseteaba el scroll, y el nivel deja BG_B en `-cameraX`. Se agregó el
  reset de scroll H/V de ambos planos en `clearScene()`.

## 22 de julio — Voz de arranque, globo de diálogo y puertas que escupen enemigos

Sesión larga con tres frentes: darle voz al inicio del nivel, y convertir las
puertas del fondo en puntos de spawn.

**Voice over + globo "Attack!!" al arrancar el nivel.**

- El grito va como sample **PCM del driver XGM2**: recurso `WAV attack_vo` en
  `audio.res` (rescomp lo resamplea a 13.3 kHz y lo alinea a 256 bytes), disparado
  con `XGM2_playPCMEx` en el canal PCM 2 con prioridad 15 — así suena por encima
  de la música del nivel (canal 1) sin que ésta lo pise.
- **Lección a los golpes:** al principio no se escuchaba nada. No era el canal ni
  el código: el WAV venía grabado bajísimo (pico al 22%, RMS ~4.5% de la escala).
  En el DAC de 8 bits y con la música arriba, un sample flojo es lisa y llanamente
  inaudible. Se normalizó con compresión + makeup a ~24% RMS y apareció. **Regla
  nueva:** preparar los WAV (normalizar/comprimir) antes de meterlos, y verificar
  la AMPLITUD, no sólo el formato.
- El **globo de diálogo** (`attack_bubble`, 64x32) comparte la paleta de las
  tortugas (PAL1): el PNG ya venía indexado sobre ella, así que se dibuja con
  `TILE_ATTR(PAL1,...)` sin gastar una línea de paleta (mismo truco que el HUD y
  la barra de vida). Va en posición FIJA de pantalla, independiente del jugador y
  la cámara, con ciclo aparecer → fijo → parpadeo → desaparecer, todo por tiempo.
- Se dispara TODO apenas arranca el nivel (sin esperar). De paso: el jugador ahora
  nace a 5 tiles del borde izquierdo y el primer foot soldier ya queda spawneado y
  visible pegado al borde derecho, entrando hacia el player.

**Sheet ampliado del foot soldier + muerte con explosión.**

- El spritesheet pasó de 5 a **8 animaciones** (grilla 5x8, frames 104x104):
  además de idle/walk/patada/uppercut/walk-up, ahora hay **explosión** (5),
  **golpe de frente / directo** (6) y **rotura de puerta** (7). rescomp detecta
  las filas solo: no hubo que tocar `enemies.res` (el grid ya era `13 13`).
- **Muerte con explosión:** al morir, el foot soldier reproduce `ANIM_EXPLODE`
  (una vez, sin loop) en vez de quedarse en idle; se saltea el flash blanco en el
  golpe fatal para que se vean los colores de la explosión. Tacha un ítem viejo
  del backlog.
- El **directo** se sumó a la rotación de ataques: al atacar, el enemigo elige al
  azar entre uppercut, patada con salto y directo (misma duración/hitbox que el
  uppercut).

**Puertas como spawn points.**

- `door_lvl_1` (40x80) se dibuja sobre cada uno de los 3 huecos de puerta abierta
  del fondo (centros de mundo **429, 718, 846**, medidos sobre `bg01_completa.png`;
  los otros dos huecos, más anchos, son los ascensores). Comparte la paleta del
  **FONDO** (PAL0) reindexada — mismo truco de siempre, cero líneas de paleta.
- **Trigger por cercanía:** cuando el player pasa cerca, la puerta queda "armada"
  (aunque después se aleje); en cuanto hay cupo de activos (respeta
  `MAX_ACTIVE_ENEMIES`), se remueve el sprite de la puerta y aparece un foot
  soldier que la ROMPE con `ANIM_BREAK_DOOR` arrancando desde el 2do frame (el 1ro
  es la puerta cerrada, que ya mostraba el sprite). Al terminar la animación pasa a
  ser un enemigo normal. Cada puerta dispara una sola vez.
- Nuevo estado `ENEMY_STATE_SPAWNING`: sin IA ni colisión mientras rompe la puerta.
- **VRAM:** los sprites de puerta se crean/sueltan según visibilidad (no gastar
  tiles con puertas fuera de pantalla). Peor caso en 2 jugadores medido en ~544 de
  600 tiles de sprite: entra sin tocar el presupuesto de `SPR_initEx`.

## Estado al 22/07/2026 y próximos pasos

**Jugable hoy:** intro SEGA → créditos SGDK → selección de jugadores y de
tortuga → título de la Escena 1 → nivel 1 completo con scroll, fuego
animado, voice over + globo de diálogo al arrancar, oleadas de foot soldiers
con IA de grupo (que además ahora entran rompiendo las puertas del nivel y
explotan al morir), daño bidireccional, combos, HUD con vida/vidas/puntaje y
modo 2 jugadores cooperativo.

**Backlog:** alcance y poder de ataque por tortuga · el ESPECIAL debería
restar vida al usarlo (como en el arcade) · animación de muerte de la
tortuga · agarre (`STATE_GRABBED`) · afinar a ojo en emulador la posición del
globo y el calce del frame de rotura de puerta con el hueco · PAL3 va a
reasignarse (el flash de golpe y también el texto del HUD deberán mudarse o
reemplazarse).

**Reglas de la casa aprendidas a los golpes:**

- Comentarios de `.res` en ASCII puro (Cp1252 en rescomp).
- Medir tiles únicos ANTES de elegir técnica gráfica: la VRAM (~1400
  tiles) se agota entre fondo, efectos y sprites grandes mucho antes de lo
  que parece.
- La fuente arcade solo cubre ASCII: textos de pantalla sin acentos.
- Tilemaps que se indexan desde ROM: compresión `NONE`; tiles que se
  streamean: además sin dedup (`NONE NONE`).

## 26 de julio — Scroll del fuego, la bola de hierro y ajustes del robot

Sesión de pulido sobre el nivel 1: hacer que el fuego por fin scrollee, un
obstáculo nuevo (la esfera de metal que baja por la escalera) y dos arreglos al
robot del látigo. (Entre medio de esta entrada y la anterior el proyecto ya
sumó el **robot del látigo** como mini-jefe del final —máquina de estados propia
con patrulla, láser a distancia y agarre con electrocución— y la **cutscene
final** `SCENE_ENDING`; quedan mencionados acá al pasar, su desarrollo no está
documentado en detalle en este diario.)

**El fuego ahora scrollea con el mundo (parallax por tile).**

- Hasta acá el fuego estaba clavado a la pantalla: `BG_A` tenía el scroll H fijo
  en 0. En el arcade el fuego es parte del mundo y se desplaza al avanzar. Pero
  `BG_A` también lleva el HUD (franja superior), así que no se puede scrollear el
  plano entero sin arrastrar el HUD.
- **Solución:** scroll horizontal **por tile** (`VDP_setScrollingMode(HSCROLL_TILE,
  VSCROLL_PLANE)`). Las filas del HUD (0-3) quedan en scroll 0 y las 8 filas de la
  banda del fuego se desplazan solas. Como el modo de scroll H es **global a los
  dos planos**, `bgUpdate()` ahora también alimenta la tabla completa de `BG_B`
  (28 filas al mismo `-cameraX`) en vez de un solo `VDP_setHorizontalScroll`.
- La celda del fuego (64px) se repite en todo el plano circular (512px = 8×64),
  así que el scroll envuelve sin costura. Parallax tuneable con `FIRE_SCROLL_NUM/
  DEN` (1/2 = deriva suave, 1/1 = anclado al mundo). `clearScene()` vuelve a
  `HSCROLL_PLANE` para no romper el scroll de las otras escenas.

**Bola de hierro: obstáculo que baja rebotando por la escalera.**

- Sprite nuevo `iron_ball` (32×32, 2 frames girando) que aparece cada ~6s en lo
  alto de la escalera del nivel y baja rebotando en diagonal hasta salir por
  abajo. Si toca a una tortuga le resta 1 barra (vía `damagePlayer`, con sus
  i-frames → un solo golpe por pasada); si toca a un foot soldier, lo aplasta.
- **Coordenadas** como el resto del motor: `x` de mundo (anclada al mundo,
  scrollea con la cámara), `y` = línea de contacto (misma escala que la lane/
  pies) que desciende, y `z` = altura del rebote (offset visual sobre un
  "escalón" en z=0, mismo concepto que el `jumpZ` del jugador). Colisión por
  profundidad (`|feetY - y|`) + X, ignorando `z`. Profundidad del Y-sorting = `y`.
- **La paleta fue el detalle fino.** El PNG venía indexado en grises genéricos
  (índices 11-15), pero en la paleta REAL de las tortugas (PAL1) esos slots son
  lavanda/rojo/magenta → la bola habría salido de colores. PAL1 sí tiene grises,
  pero en los índices 1/4/10/13. Se re-indexó el PNG a esos slots por cercanía de
  brillo (quedan 4 tonos en vez de 5) y se le puso la paleta de las tortugas.
- **Primera versión spawneaba en X random**; comparando contra el GIF del arcade
  se corrigió: la bola SIEMPRE baja por la escalera. Se midió sobre
  `bg01_completa.png` que la escalera ocupa mundo X ≈ 508-620, y trackeando la
  esfera en el GIF cuadro a cuadro se confirmó que nace arriba y rueda en
  **diagonal a la derecha**. Ahora spawnea en X de mundo fija (`IRON_BALL_STAIRS_X`),
  con deriva diagonal (`IRON_BALL_ROLL`) y sólo cuando el alto de la escalera está
  en pantalla. Cadencia por `IRON_BALL_PERIOD`.
- Toda la lógica vive en `scenes.c` (funciones `ironBall*` estáticas, misma casa
  que el fuego y el HUD). `SPR_initEx` subió a 620 por los 16 tiles de la bola.

**Robot del látigo: frame de electrocución por distancia + más velocidad.**

- **Bug del frame congelado:** al atrapar a la tortuga, el látigo electrificado no
  quedaba a la longitud correcta. El cálculo escalaba con la cantidad de frames
  del *throw* pero lo aplicaba a la anim de *electro* (otra cantidad de frames →
  índice fuera de rango) y medía la distancia con el borde del sprite en vez del
  centro. Se reemplazó por un helper `robotElectroFrame()` que usa el `throwFrame`
  con el que **realmente enganchó** (= la distancia exacta robot→player en ese
  instante) escalado al `numFrame` REAL de la anim de electro, y se recalcula en
  cada alternancia A↔B por si difieren.
- **Más velocidad:** movimiento `ROBOT_SPEED` 2→3 (patrulla + alineado en Y);
  animaciones auto (aparición, giro, caminata, windup, láser) bajando el `time`
  del sprite `robot_whip` de 8 a 6; látigo (lanzar/recoger, a mano)
  `ROBOT_THROW_TICKS` 5→3; y `ROBOT_LASER_FIRE_DELAY` 12→8 para que el rayo salga
  antes y calce dentro de la anim ya acelerada.

**Regla nueva de la casa:** un sprite que "comparte la paleta de X" (PAL1/PAL2/…)
tiene que estar indexado sobre los índices REALES de esa paleta, no sobre una
paleta de grises cualquiera. Antes de dibujarlo con `TILE_ATTR(PALx,...)` hay que
verificar los slots contra la paleta destino — no alcanza con que "sean grises".
## 31 de julio de 2026 - Phase A: foot soldier morado rediseñado (64x80), hojas de tortuga nuevas y sistema de agarre

- **Foot soldier morado rediseñado:** nueva hoja `foot_soldier_16colors.png` de
  448x1280 (7x16 celdas de 64x80). Nueva fila por animación, documentada en el
  `.res`: 0 idle (1f), 1 caminar (5f), 2 patada (4f), 3 uppercut (2f), 4
  caminar de frente (4f), 5 explosión (6f), 6 golpe frontal (2f), 7 romper
  puerta (4f), 8-10 golpe recibido 1-3 (1f cada una), 11 giro (2f, flip-aware),
  12 guardia (3f), 13 stance / postura de espera (3f), 14 GRAB (celdas
  transparentes, hay que animarla), 15 voltereta (7f). La fila 12 de la hoja
  vieja (shuriken) quedó descartada: el naranja sigue usando su hoja 104x104.
- **Hojas de tortuga nuevas (Leo/Mike):** 1248x2184 = 12x21 celdas (Raph/Don
  quedan con la hoja vieja 12x19 "corrida": se decidió NO compensarles offset
  por personaje). El enum `PlayerAnim` se reordenó para el layout nuevo:
  `IDLE2` (1) entra después de ~5s parado (`PLAYER_IDLE_ANIM_DELAY`), se
  reproduce una vez y vuelve a IDLE; `ANIM_HELD` (18) ahora tiene 4 frames
  (0-2 = loop del agarre, 3 = frame de recibir golpe mientras lo sostienen) y
  `ANIM_KO` (20) 4 frames. Para no romper las hojas viejas de Raph/Don,
  `setHeldFrame()` ajusta el frame al `numFrame` real de la anim.
- **Geometría por tipo de enemigo:** el `Enemy` ahora carga su ancho, alto y
  offset de pies en runtime (`w`/`h`/`footOffset`, morado 64/80/80, naranja
  104/104/96) en `initEnemySpawn()`. Todas las referencias viejas a
  `ENEMY_SPRITE_W` / `ENEMY_FOOT_OFFSET` (centros, X máx, Y de sprite,
  shurikens, hitbox) pasaron a `e->w` / `e->footOffset`, y el clamp de mundo
  izquierdo a `-(s16)e->w`.
- **Estados nuevos:** `ENEMY_STATE_TURN` (el giro de 16 ticks al cambiar de
  dirección mientras persigue, anim 11) y `ENEMY_STATE_GRAB` (agarra a la
  tortuga por la espalda). En idle el morado alterna IDLE/stance
  (`ENEMY_STANCE_SWITCH`) y si ya hay atacantes activos se pone en guardia
  (anim 12). Las oleadas que entran "por la espalda" spawnean con voltereta
  (anim 15, `initEnemySomersaultSpawn`, 56 ticks) en vez de caminando; las de
  puertas/ascensor no.
- **Sistema de agarre:** `playerFootGrab()` (agarre a mano del morado) y
  `playerWhipGrab()` (eléctrico del robot) comparten la liberación
  `playerReleaseGrab()` (idle + invencibilidad de hurt). El agarrado queda en
  `STATE_GRABBED` con loop manual de frames (0-1-2) y el morado se pega a su
  espalda con `ENEMY_GRAB_BACK_OFFSET`. Se rompe si la tortuga golpea el
  mashing, si golpean al soldado, o por timeout de `ENEMY_GRAB_MAX_TIME` (240).
  Decisiones de diseño: **el agarrado SÍ puede recibir daño** (el jugador 2 lo
  libera pegándole al soldado) pero el **doble agarre está bloqueado**
  (`playerIsGrabbed`), y Raph/Don solo reciben daño, nunca se les muestra el
  loop de agarre.
- **Build verde:** `make` completo con la hoja 8x10 del morado (0 warnings de
  enemigos, solo el warning benigno de `lto-wrapper`). `out/rom.bin` generado y
  checksumeado (786432 bytes).

**Siguiente paso (Phase B):** portar el comportamiento fiel del arcade desde
`arcade_reverse_eng/` y pasar el HUD de P1/P2 a spritesheets (4 anims de 1
frame, índice = personaje elegido).

## 31 de julio de 2026 - Phase B (1/2): HUD de P1/P2 como spritesheet (un frame por tortuga)

- **HUD a sprites:** se reemplazó el HUD dibujado como imagen de fondo por
  sprites de 72x32 por jugador. `hud_1p.png`/`hud_2p.png` = 72x128 (4 frames
  de 72x32 apilados), reordenados a **orden de personaje** (0=Leo, 1=Mike,
  2=Don, 3=Raph) con permutación [0,3,2,1] para que `SPR_setAnim(sprite,
  personajeSeleccionado)` funcione directo. En `level1.res`:
  `SPRITE hud_1p "/images/hud/hud_1p.png" 9 4 NONE 0` (9x4 tiles = 72x32 px,
  `NONE NONE` para que rescomp no reordene ni comprima — indexing directo).
  Paleta = PAL1 (la de las tortugas, verificada idéntica), prioridad alta.
- **scenes.c:** `#define HUD_TILE_W 9`, P1 en X=0 y P2 en
  `SCREEN_PIXEL_WIDTH - (HUD_TILE_W * 8)` = 248. `hudInit()` agrega los
  sprites con `SPR_addSprite` en Y=0 y el `SPR_setAnim` según
  `personajeSeleccionado`/`personaje2Seleccionado` (P2 solo si
  `cantidadJugadores == 2`). El VRAM de tiles libres (`hudVramFree`) ahora
  arranca justo después de los tiles del fuego (antes lo consumía el HUD de
  fondo); la base de tiles de P2 es `40 - HUD_TILE_W`. Se quitaron las
  referencias al HUD viejo por imagen.
- **main.c:** `SPR_initEx(620)` → `SPR_initEx(720)` (los 2 HUD suman 70 tiles
  al presupuesto de sprites; el viejo 620 no alcanzaba).
- **Build verde:** `hud_1p`/`hud_2p` rescompilan en 4 anims x 1 frame x 3
  VDP sprites / 35 tiles c/u (4736 B raw) y las paletas deduplican a
  `hud_1p_palette`. `out/rom.bin` = 786432 bytes. Commits: `a00c395`.

## 31 de julio de 2026 - Phase B (2/2): combos de 2-3 golpes del foot soldier morado (fiel al arcade)

- **Combos (fiel al arcade ATTACK S0/S1/S2):** el foot soldier morado ya no
  pega un solo golpe: al atacar entra a `ENEMY_STATE_ATTACK` con un COMBO de
  pasos (`comboLen`/`comboStep` nuevos en `Enemy`), cada uno con su propia
  animación, duración, alcance y ventana de hitbox (`ComboStep` + tablas
  `purpleComboPunch/Kick/Front` en `enemy.c`). Combos:
  - `purpleComboPunch` (arcade S0, elegido pegado): directo → directo →
    uppercut (3 golpes).
  - `purpleComboKick` (arcade S1/S2, elegido a media distancia): directo →
    patada con salto (lunge de 16 ticks, 3px/frame).
  - `purpleComboFront` (variante corta): doble directo.
  Al expirar el timer de un paso avanza al siguiente reseteando `attackHit`
  (cada golpe conecta UNA vez), y al terminar el combo vuelve a CHASE con el
  cooldown de siempre. El timer del estado es el del paso actual; los
  i-frames del jugador (45) hacen que una cadena completa rara vez conecte
  entera — como el knockback del arcade, el golpe 1 suele sacarte del
  alcance de los siguientes. El naranja no usa combos (`comboLen` = 0 → el
  camino simple de siempre queda intacto).
- **Fix del clamp de la pared diagonal (bug latente de Phase A):** todas las
  llamadas `enemyMaxX()` pasaban el valor `e->y` (o `gy`/`list[i].y`) donde la
  función espera un `const Enemy*` — el compilador avisaba
  `-Wint-conversion` y el bound del clamp se computaba leyendo basura de una
  dirección baja de ROM. Resultado: la pared diagonal del final (fire escape)
  NO limitaba a los enemigos, que podían caminar a través de ella. Se corrigió
  en las 8 llamadas (`enemyMaxX(e)`, `enemyMaxX(&list[i])`) y en el agarre se
  reordenó para setear `e->y = gy` antes de calcular el bound. Los warnings
  de `enemy.c` desaparecieron (quedan solo los `-Wchar-subscripts` de
  `scenes.c`).
- **Build verde:** `make` completo, `out/rom.bin` = 786432 bytes. Commit:
  `dda832c`.

## 31 de julio de 2026 - Fix del foot soldier naranja: no se retira del nivel y el shuriken nace más cerca

- **Bug reportado:** el kiter naranja siempre se alejaba del jugador para
  tirar shurikens → podía retirarse hasta X negativa, fuera del nivel e
  inalcanzable (el jugador no pasa del borde izquierdo de la cámara:
  `boundLeft = cameraX`), y por tanto imposible de matar.
- **Fix (retirada):** nueva cota `enemyMinX(e)` en `enemy.c` (gemela de
  `enemyMaxX`): durante `ENEMY_STATE_SPAWNING` devuelve `-w` (las volteretas
  de entrada siguen pudiendo nacer desde fuera de pantalla); para el naranja
  devuelve `e->cameraOffsetX` (el borde visible de la cámara, setteado cada
  frame por `setEnemyCamera` antes de `updateEnemy`); el morado conserva `-w`
  (nace por la espalda con la voltereta). Se aplicó en TODAS las llamadas de
  clamp X (7 en `updateEnemy` + 2 en `separateEnemies`). Además, en CHASE la
  retirada por `dist < ORANGE_KITE_MIN` ahora se bloquea si `e->x` ya está
  pegado al borde (`e->x > e->cameraOffsetX`): en vez de caminar en el lugar
  contra el clamp, el naranja se queda quieto y el jugador puede cerrar
  distancia. Como el clamp sigue a la cámara, si el jugador avanza a la
  izquierda el naranja continúa retrocediendo sin salir de pantalla.
- **Fix (spawn del shuriken):** antes nacía a `centro + dir * (w/2)` (52px
  para el frame 104px, pegado a la punta del frame, lejos del cuerpo). Ahora
  `ORANGE_SHURIKEN_NEAR_OFFSET = 16` (2 tiles de 8px) → nace a 36px del
  centro, cerca de la mano que lo lanza.
- **Build verde:** `make` completo, `out/rom.bin` = 786432 bytes (sin
  warnings nuevos).

## 31 de julio de 2026 - Rediseño del naranja (sin kiting) + el ataque del jugador rompe shurikens

- **Comportamiento nuevo (reemplaza al kite):** el naranja YA NO se aleja del
  jugador. En CHASE solo se acerca caminando si el jugador está FUERA del
  rango del shuriken (`ORANGE_SHURIKEN_RANGE_MAX = 180`); dentro del rango se
  queda quieto lanzando shurikens. Si el jugador se acerca (≤ `ORANGE_KICK_RANGE`
  = 56) responde con ataques MELEE: a corta distancia alterna patada y directo
  (usa `ORANGE_ANIM_PUNCH_FRONT`, que hoy no se veía) y más lejos la patada con
  salto (que se desplaza 48px y alcanza). Se eliminaron `ORANGE_KITE_MIN/MAX` y
  el bloque de retirada. El clamp `enemyMinX` (borde de cámara) queda solo como
  red de seguridad.
- **El ataque del jugador rompe los shurikens:** nueva `shurikenBreakByPlayerAttack(Player*)`
  en `enemy.c`: usa la MISMA geometría del golpe contra enemigos
  (`playerAttackHits`: centro de la tortuga + alcance frontal + tolerancia de
  lane de 20px) contra el centro de cada shuriken activo → el proyectil
  desaparece sin dañar al jugador. Se llama en `scenes.c` por cada jugador
  ANTES de `shurikenCheckHitPlayer` (un shuriken roto este frame ya no pega),
  con SFX `hit_turtles`. Funciona también con el especial y la patada en salto.
- **Build verde:** `make` completo, `out/rom.bin` = 786432 bytes (solo los
  warnings conocidos de `scenes.c`). Commit: `184f18b`.

**Siguiente paso (Phase B, resto):** con los combos hechos, evaluar con la
captura arcade (`arcade_reverse_eng/footsoldier_capture.txt`) si el morado
debe también tirar shurikens (`PROJ S0`, DMG=32) — hoy solo lo hace el
naranja — y el ritmo de estados del arcade (ciclo por timer de 24 frames).

## 31 de julio de 2026 - Sin retroceso al golpear + agarre revisado (indices [14]/[18])

- **Se eliminó el "retroceso" en X al golpear:** `ENEMY_STATE_HURT` ya no hace
  `e->x += (e->dir * -1) * 3` — el enemigo queda CLAVADO en el lugar mientras
  muestra la anim de daño. También se quitó el empuje de la muerte
  (`ENEMY_DEATH_KNOCK_FRAMES`/`ENEMY_DEATH_KNOCK_SPEED` y el bloque que
  desplazaba en X durante los primeros 10 frames del `ENEMY_STATE_DEAD`): el
  soldier muere EN EL LUGAR, igual que se golpea. Así el player puede encadenar
  golpes sin arrastrar al enemigo fuera del alcance.
- **Agarre por la espalda revisado:** se confirmó que el código ya muestra
  exactamente lo pedido — el soldier usa la anim **índice [14]** (`ENEMY_ANIM_GRAB`,
  seteada con `enemyRestartAnim` al entrar en `ENEMY_STATE_GRAB`) y la tortuga la
  anim **índice [18]** (`ANIM_HELD`) con los frames 0→1→2 mientras está agarrada
  (loop manual de `updatePlayer`) y el **frame 3** durante los
  `PLAYER_HELD_HIT_FRAMES = 8` ticks en que le pegan (lo dispara `damagePlayer`).
  Solo se actualizaron comentarios que decían "frame VACIO" (el usuario redibujó
  la pose de la fila 14 en `foot_soldier_16colors.png`, que ahora SÍ se ve).
- **Nota de build:** rescomp siempre se re-ejecuta (el `.rs` intermedio se
  borra solo al terminar `make`), así que una modificación a cualquier PNG de
  una sheet se refleja en el ROM sin pasos extra.
- **Build verde:** `make` completo, `out/rom.bin` = 786432 bytes (solo los
  warnings conocidos de `scenes.c`).

## 31 de julio de 2026 - BUG REAL: la fila 14 vacía rompía los indices [14] y [15]

- **Síntoma:** al agarrar, el foot soldier (en vez de quedar en la pose de
  agarre) "ejecutaba toda la animación [15]" (la voltereta), y en la entrada
  con voltereta el sprite mostraba BASURA.
- **Causa raíz (confirmada leyendo el código fuente de rescomp):** la fila 14
  (grab) del morado estaba 100% transparente. `rescomp` ELIMINA las filas de
  animación totalmente transparentes (`Sprite.java`, `if (!animation.isEmpty())`)
  y ademas RECORTA los frames transparentes del final de cada fila
  (`SpriteAnimation.java`, `numFrame = f + 1`). Con la fila 14 vacía el índice
  14 quedaba apuntando a la VOLTERETA (fila 15) y el índice 15 quedaba FUERA
  DE RANGO (tabla de 15 animaciones) → puntero basura → arte corrupto.
- **Fix:** un punto placeholder de 4px en la celda 0 de la fila 14. Verificado
  en el ROM: `numAnimation` = 16 (0x0010) y la tabla de punteros de animación
  tiene 16 entradas contiguas → el índice 14 vuelve a ser el grab y el 15 la
  voltereta. Ambos bugs desaparecen.
- **Pendiente (arte):** dibujar la pose real de agarre en la fila 14. Basta con
  ponerla en la celda 0 (si solo hay arte en la celda 0, `numFrame` = 1 y el
  soldier la mantiene clavada todo el agarre; si se ponen celdas vacías delante
  del arte, esas se reproducen primero por `frameDuration`).
- **Auditoría:** se verificaron las otras sheets (naranja, Leo/Mike/Raph/Don,
  robot) — ninguna tiene filas vacías. Se agregó la regla a AGENTS.md.
- **Build verde:** `make` completo, `out/rom.bin` = 786432 bytes.

## 31 de julio de 2026 - Golpe de las tortugas: menos "trabado" (frame time de 7-10 a 5)

- **Diagnóstico del golpe lento:** NO era el sistema de "esperar el botón para
  encadenar" — el press de B ya se bufferea durante todo el swing y encadena al
  instante al terminar la anim (`player.c` STATE_ATTACKING). El problema era la
  DURACIÓN de cada swing: las filas de ataque tienen 4-10 frames (A1/A2/A3) y
  corrían a 7-10 ticks/frame. Combo total medido: Leo 2.33s (FAST 10),
  Mike/Raph 2.22s, Don 2.57s — el arcade hace el combo de 3 en ~0.8-1.0s.
  Además `SPR_isAnimationDone` exige la última tick del último frame para
  considerar el swing terminado: no hay cancel.
- **Fix (solo res):** `chars.res` pasa las 4 sheets a `FAST 5` (Leo estaba en
  FAST 10 por un cambio sin commit, el resto en 7). Combo total resultante:
  Leo 1.17s, Mike/Raph 0.95s, Don 1.10s. Walk sigue OK (8 frames x 5 = 0.67s
  el ciclo); salto y agarre son manuales, no se ven afectados.
- **Palancas que quedaron afuera (decisión):** recortar frames de ataque en las
  sheets (arte, lo más fiel al arcade) y/o encadenado sin esperar la última
  tick + `COMBO_LINK_WINDOW` menor. Si todavía se siente lento, son los pasos
  siguientes.
- **Build verde:** `make` completo, `out/rom.bin` = 786432 bytes (solo los
  warnings conocidos).

## 1 de agosto de 2026 - Nivel 2: pasillo en llamas, 2da parte (sala cerrada)

- **Cadena de niveles nueva:** la victoria del nivel 1 ya no va a la cutscene
  de Shredder: `showLevel1` (outro: cruzar la puerta + fade) ahora devuelve
  `SCENE_LEVEL2`. El nivel 2 completo termina devolviendo `SCENE_ENDING`
  (Shredder se lleva a April) y de ahí el logo de SEGA, como antes.
- **Escena nueva** (`showLevel2()` en `scenes.c`): el fondo `bg_test.png`
  (440x192, 55x24 tiles, 467 tiles únicos) se dibuja COMPLETO una sola vez
  (`bgInit2`) y solo se scrollea (`bgUpdate2`) — a diferencia del nivel 1, sus
  55 columnas entran en el plano circular de 64, así que no hace falta
  streaming. Cámara BIDIRECCIONAL (la sala se recorre de ida y vuelta,
  topeada en 0..120): se agregó la rama de scroll a la izquierda que el nivel 1
  no tenía (beat-em-up clásico de un solo sentido).
- **Humo del techo** (`smoke_lvl1.png`, tira vertical 64x512 = 8 frames de
  64x64): mismo streaming que el fuego (`smokeInit`/`smokeUpdate`), banda de
  64px justo debajo del HUD (filas 4-11), parallax 1/2 y comparte PAL1
  (tortugas). A pedido: PRIORIDAD BAJA (tile attr priority FALSE) → el humo
  queda DETRÁS de los sprites; el fuego del suelo sigue en primer plano.
  VRAM de usuario: fondo → humo (64) → fuego (64) → barra HUD.
- **Oleadas:** fase 0 = 2 morados entrando de frente (lanes 160/186) con la
  cámara bloqueada en 0 (no se sale de la primera pantalla). Al caer →
  desbloqueo. Fase 1 = sala libre; al llegar a cameraX=120 → cámara bloqueada
  y oleada B: 2 naranjas (PAL3) de frente (lanes 158/186) + 1 morado que entra
  por la espalda con voltereta (`initEnemySomersaultSpawn`). Al caer →
  victoria → `SCENE_ENDING`. Game over → `SCENE_GAME_OVER`.
- **Recursos:** `level2.res` nuevo (IMAGE `bg_test` NONE + TILESET
  `smoke_tiles` NONE NONE); el makefile lo toma solo (glob de `res/*.res`).
- **Build verde:** `make` completo, `out/rom.bin` = 786432 bytes (solo los
  warnings conocidos).

## 2 de agosto de 2026 - Cutscene de victoria del nivel 2: Shredder rapta a April

- **Disparo de la cutscene:** al morir Rocksteady (`ROCKSTEADY_GONE`, la anim
  [4] libera el sprite solo) la variable `cutScene` pasa a 1. Las tortugas vivas
  dejan de leer input y se congelan en el frame de "caminar hacia arriba"
  (`playerCutsceneWatch()`, nueva en `player.c`: auto-anim OFF + `ANIM_WALK_BACK`
  frame 1); las caídas (game over) se quedan tiradas como estaban. El chequeo de
  game over se bloquea durante la cutscene (`cutScene == 0`) para que un jugador
  caído antes de matar al jefe no la interrumpa.
- **Máquina de estados** (4d en `showLevel2`, ~250 líneas): 1 = Shredder
  aparece en la puerta de la cápsula (sprite `shredder_lvl1`, 72x80, paleta
  PROPIA cargada en PAL3 con PAL3[1] blanco para el HUD; Idle [0] con
  `SPR_setHFlip(TRUE)` porque el arte mira a la derecha). 2 = camina (Walk [1],
  auto-anim a ~10 fps) por el lane de April (148) hacia la izquierda hasta
  `SHREDDER_GRAB_X` (mundo 216, pantalla 96). 3 = Rapto [2] frames 0-1 (April
  INCLUIDA en el sprite → se libera el sprite propio de April y suena
  `scream_april`), 12 ticks cada uno. 4 = frame 2 (pose de salto) CONGELADO con
  auto-anim OFF mientras vuela en arco. 5 = salió → `win` → fade → `SCENE_ENDING`.
- **OJO auto-animación:** `SPR_setAnimAndFrame` NO apaga la auto-anim; si no se
  hace `SPR_setAutoAnimation(FALSE)` antes de los frames manuales del Rapto, el
  motor los avanza solo cada 6 ticks y pisa el timing manual y el frame 2
  congelado. Se apaga en 1/3/4 y se vuelve a encender solo para el walk (case 2).
- **Corrección de coordenadas:** la nota anterior decía "x 216→268 (cámara 120 →
  pantalla 336..388)" — eso era mundo+CÁMARA (mal). El código usa
  pantalla = mundo − cámara (como `APRIL_WORLD_X - cameraX`), así que 216..268
  mundo = pantalla 96..148 (no llega ni a la ventana ni al borde). El salto se
  corrigió a mundo 216→456 (pantalla 96→336: FUERA por la derecha, cruzando el
  hueco abierto de abajo, mundo 56..440 y 128..186, que es el "cielo" del fondo)
  con Y de ancla 68→70 (pies 148→150, en la banda del cielo) y ápice del arco
  +24 px (sube a ~25). Verificable/ajustable en emulador (`SHREDDER_JUMP_*`).
- **Sonido `boss_hit`:** `audio.res` nuevo WAV `boss_hit`; se reproduce
  (`XGM2_playPCMEx`, canal 3) en cada golpe al jefe junto a `rocksteadyDamage`,
  antes del hit del jump-kick y del score de muerte (scenes.c 6-boss).
- **Prioridad del humo (fix, iniciado en la sesión anterior):** en `smokeInit`
  el humo se escribía por bloques con `VDP_fillTileMapRectInc` (8 columnas de
  PRIORIDAD BAJA). Ahora se escribe columna a columna con `TILE_ATTR_FULL`:
  `front = TRUE` solo en las columnas 35..49 del plano (la zona de la cápsula
  del taladro con la cámara bloqueada en 120) y FALSE en el resto. Así el humo
  TAPA la cápsula (que es un sprite y no puede quedar detrás de un BG normal)
  en su banda, pero sigue detrás de los sprites fuera de ella. La cápsula queda
  visible solo en el resto de la pantalla y su base la tapa la banda de fuego.
- **VRAM de sprites:** no hubo problema de presupuesto: el motor de sprites de
  SGDK hace STREAMING por frame (`maxNumTile` = tiles únicos del frame más caro,
  no la unión de la hoja; el sprite se re-uploada al cambiar de frame). Medido:
  Shredder = 51 tiles máx (fila Rapto frame 1, con April incluida), Rocksteady
  ≈ 59, cápsula ≈ 156 — el pool de 820 sobra en la cutscene.
- **Recursos:** `level2.res`: `SPRITE shredder_lvl1 "sprites/shredder_lvl1.png"
  9 10 FAST 6` (grilla 6x3 de celdas 72x80; [0] Idle 1f, [1] Walk 6f, [2] Rapto
  3f; 15 colores, sin índice 1). `audio.res`: `WAV boss_hit "audio/boss_hit.wav"
  XGM2`. `april.png` retocado para que su cabeza coincida con el Rapto.
- **Build verde:** `make` completo, `out/rom.bin` = 1048576 bytes (los .h
  borrados del refactor pendiente — level2/resources/menus/sprites — se
  regeneraron; solo los warnings conocidos de `showCharSelect`).

## 9 de agosto de 2026 - Intro arcade de TMNT (SCENE_INTRO_ARCADE implementada)

Reemplazo del stub `showArcadeIntro()` en `scenes.c` por la secuencia de
título completa, sin tocar `main.c` ni `scenes.h` (el enganche
`SCENE_INTRO_ARCADE` → `SCENE_PLAYER_SELECT` ya existía).

- **Recursos** (`intro_tmnt.res` nuevo, 4 IMAGE + 2 SPRITE): `fondo_1`
  (streets, 320x384, 267 tiles), `fondo_a` (304x512, 372), `fondo_b`
  (tira de rayas 304x64, 32), `fondo_2` (304x512, 428), `nube_chica`
  (88x32, 36) y `nube_grande` (208x40, 92). IMAGE con `BEST ALL`
  (compresión BEST + dedup ALL: son imágenes de uso único); los SPRITE con
  `NONE` (frames únicos, sin anim).
- **Cinco fases** (constantes `INTRO_*` ajustables): **P1** `fondo_1`
  estático en BG_B con dos nubes (sprites) derivando en bucle ~2 s. **P2**
  `fondo_a` BARRE sobre `fondo_1`: scroll vertical de BG_A de 512→340 px
  (pausa a los 3/4, `INTRO_WIPE_MID`, con fondo_1 visible abajo). **P3**
  rayas (`fondo_b` repetido 8 veces para las 64 filas del plano → scroll
  con wrap sin costura) que caen acelerando (4→16 px/frame); de paso se
  reubica `fondo_a` en BG_B EVICTANDO `fondo_1` de VRAM. **P4** `fondo_a`
  retoma el descenso 340→198 (`INTRO_WIPE_END`, llena la pantalla). **P5**
  paneo a `fondo_2`: los DOS planos bajan juntos (scroll2 288→0, scrollB
  198→-90) — `fondo_a` sale por abajo mientras `fondo_2` se revela de
  arriba abajo — y título quieto ~2 s.
- **Presupuesto VRAM verificado con rescomp real:** la intro necesita más
  tiles de usuario que el juego, así que al entrar hace `SPR_initEx(420)`
  (libera 332 tiles de sprites) + `VDP_setPlaneSize(64,64,TRUE)` (tilemaps
  de 8KB → `maps_addr=0xA800`, userTileMaxIndex≈828). Los fondos entran de
  a pares: 639 (P1/P2), 404 (P3), **800 (P4/P5)**. Las nubes (36+92=128)
  viven en la región de sprites (420). Al salir restaura
  `SPR_initEx(752)` y el plano 32x32 por defecto.
- **Transparencia y paletas:** el índice 0 de PAL1 es transparente en
  `fondo_a` (18.3% transm, arte opaco en filas 198..511) y `fondo_2`
  (1.8%, franja inferior), `fondo_1` y `fondo_b` son opacos → el orden
  BG_A sobre BG_B produce el efecto "barre sobre". Fades en negro
  (`PAL_fadeOutAll`/`PAL_fadeIn` con índices 0-15 PAL0 y 16-31 PAL1) entre
  fases. **Sin música** (decisión del usuario): silencio + fade de paleta.
- **START adelanta cualquier fase** (flag `skipped`); al final se espera a
  que se SUELTE el botón para que el mismo press no saltee también la
  selección de jugadores.
- **Build verde:** `make` completo, `out/rom.bin` = 1048576 bytes (solo los
  warnings conocidos de `showCharSelect`). Pendiente: validación visual en
  emulador y ajuste fino de velocidades/pausas si hace falta.
## 27 de agosto de 2026 - La intro arcade, reformulada desde el analisis frame a frame

La intro que habia (cielo -> edificios -> lineas de velocidad -> calle, con
`sky/buildings/speed_lines/street.png`) no se parecia a la del arcade: era un
descenso generico. Se reescribio entera a partir de un analisis frame a frame
de la intro original y de los assets nuevos de `res/images/intro_tmnt/assets/`.

- **Modulo propio:** `showArcadeIntro()` salio de `scenes.c` (que ya venia con
  189 KB) a **`src/intro_arcade.c`**. `main.c` y `scenes.h` no se tocaron; el
  makefile de SGDK compila todo `src/` solo.

- **El tiempo del arcade, 1 a 1.** El video fuente se extrajo a ~60.12 fps, a
  0.3% de los 59.92 Hz de NTSC: cada frame del analisis vale un tick de la
  consola. Las constantes `INTRO_T_*` son literalmente los tiempos del original.
  Siete escenas, 940 ticks (~15.6 s): skyline 200, dolly 256, flash 5, salto de
  las tortugas 87, cuadrantes 152, banner 122, logo 118.

- **Streaming VERTICAL de la tira del dolly.** El hallazgo de la sesion fue que
  `intro.png` (304x1496) ya era la toma completa del descenso: skyline, techos
  cerrandose, lluvia y callejon con la alcantarilla, todo continuo. Recortado a
  256 de ancho da 32x187 tiles = **1001 tiles unicos**, que no entran en ningun
  plano (el maximo es 64x64). Se resolvio con la misma tecnica que el fondo del
  nivel 1 pero girada 90 grados: los 1001 tiles van a VRAM una sola vez, BG_B es
  una ventana circular de 32 filas (256 px) y se dibujan FILAS nuevas por el
  borde inferior pisando las que ya salieron por arriba. Como la camara nunca
  sube, solo hay que revelar hacia abajo. Quedan 4 filas de colchon (256-224) y
  se escribe siempre 2 filas por debajo del borde visible. El movimiento es un
  smoothstep sobre los 1272 px: arranca despacio, crucea a ~7 px/tick y frena
  al llegar al pozo.

- **Pantalla de 256 px.** Todo el arte esta hecho a esa medida: la tira mide 304
  (se recorta a 256 centrado en el pozo), el logo `TURTLES` mide exactamente 256
  de ancho y los 4 retratos son 124x110 -> 2x2 = 248x220 ~= 256x224. Con
  `VDP_setScreenWidth256` el encuadre queda igual al arcade y de paso el plano
  64x32 deja **userTileMaxIndex ~1612** (contra ~1228 con planos de 64x64), que
  es lo que hace entrar los 1001 tiles.

- **El haz de luz no gasta VRAM.** `luz.png` resulto ser una columna cuyas filas
  0..24 son IDENTICAS (el cuerpo) y 25..27 son la base redondeada: **11 tiles
  unicos**. Vive en BG_A con prioridad baja (arriba del fondo, debajo de los
  sprites) y "crecer" es solo dibujar mas filas de cuerpo hacia arriba.

- **Salto de las 4 tortugas con hoja reducida.** Las hojas del juego son de
  104x104 = 169 tiles por frame; cuatro tortugas serian 676 tiles y no conviven
  con la tira. `tools/gen_intro_assets.py` recorta la fila 6 (ANIM_JUMP) frames
  1..9 de las cuatro hojas al bbox comun (72x80 = 9x10 tiles = **90 por frame**)
  y arma `intro_turtles.png` de 4 filas (0=Leo 1=Mike 2=Don 3=Raph). Los frames
  0..7 son el vuelo y el 8 la pose de aterrizaje. El arco es balistico calculado
  en C (interpolacion lineal en X + parabola en Y), con arranques escalonados
  para que salgan apiladas del pozo y se abran en el aire; Leo va al frente
  (`SPR_setDepth`). Presupuesto: 4x90 + 32 de la tapa = 392 -> `SPR_initEx(416)`.

- **Cuadrantes de la escena D sin escalado.** La MegaDrive no escala sprites: el
  rectangulo de color que crece desde cada esquina se rellena con el tile SOLIDO
  que la propia imagen ya tiene en esa esquina (se lee del tilemap en runtime) y
  al completarse se vuelca el cuadro real encima.

- **Paletas compartidas a proposito.** El generador fuerza UNA paleta de 16 por
  bloque: A/B/C (tira + haz + tapa) entra justo en 16, los 4 retratos de la
  escena D entran justo en 16, y banner + logo + copyright de E/F usan 14. Las
  tortugas reusan la PAL1 unificada del juego. El celeste de E/F es el color de
  *backdrop* del VDP, o sea que cuesta cero tiles.

- **Bug del indice 0 (vale como regla de la casa).** La primera version del
  generador reservaba el indice 0 para transparencia pero dejaba que el NEGRO
  del arte cayera ahi tambien. Resultado: los contornos negros del logo, del
  banner y de la tapa se volvian agujeros (mostraban el backdrop celeste). El
  indice 0 es SIEMPRE transparencia en la MegaDrive: ningun pixel opaco puede
  mapear ahi, aunque el color coincida. El generador ahora reserva la entrada 0
  y manda el negro del arte a un indice >= 1.

- **Herramientas nuevas** (`tools/`): `gen_intro_assets.py` (genera todos los PNG
  de la intro con las paletas compartidas), `preview_intro.py` (renderiza la
  intro completa offline con las MISMAS constantes que el C, a
  `_tmp_intro/preview_intro.png` — sirve para validar encuadres y tiempos sin
  compilar) y `count_tiles.py` (cuenta tiles unicos con dedup por flips, igual
  que rescomp; sus numeros coinciden con los que reporto rescomp en su momento
  para fondo_1/fondo_a/fondo_b/fondo_2).

- **Sin musica** (decision de Gustavo): la intro corre en silencio, con fades de
  paleta y el flash blanco como unicos golpes de efecto. START saltea todo y a
  la salida se espera a que se SUELTE el boton para no saltear tambien la
  seleccion de jugadores.

- **Pendiente:** compilar y validar en emulador/hardware (esta sesion no tenia
  acceso a SGDK, solo se verifico sintaxis con gcc y el render offline).

### 27/08 (misma sesion) - Ajustes sobre la intro nueva

- **Fondo de Raph**: Gustavo recoloreo `raph_image.png` (ahora rojo/naranja,
  0x0027, antes compartia el magenta de Don). Regenerado: la paleta de la
  escena D sigue entrando justa en 16 colores y los 4 cuadrantes ahora se leen
  como 4 colores distintos.
- **El banner CAE.** "TEENAGE MUTANT NINJA" ya no aparece de golpe: entra desde
  arriba de la pantalla con caida acelerada (el desplazamiento va con el
  cuadrado del tiempo) y un rebote corto de 5 px al tocar su lugar. Se dibuja en
  BG_A y baja con el SCROLL VERTICAL del plano, que es pixel a pixel — redibujar
  el tilemap solo permitiria saltos de 8 px. Al aterrizar se vuelca a BG_B en su
  fila definitiva y BG_A queda limpio para el wipe del logo. La escena E se
  reparte 15 (celeste) + 25 (caida, con 8 de rebote) + 82 (fijo) = los mismos
  122 ticks de antes.
- **Fundido final mas marcado**: `PAL_fadeOutAll(60)` (~1 s, antes 20) mas 24
  ticks de negro pleno antes de la escena siguiente (`INTRO_T_FADE_OUT` /
  `INTRO_T_BLACK_HOLD`).
- **OJO - `logo_screen.png` quedo liso.** El archivo de `assets/` ahora es un
  celeste uniforme: perdio el renglon "KONAMI (c) KONAMI 1989" que era la unica
  fuente de ese recorte. `intro_konami.png` sale vacio (1 tile invisible) y la
  escena F queda sin copyright. No rompe el build ni el codigo; en cuanto vuelva
  el renglon a `logo_screen.png` (o llegue como PNG aparte), re-correr
  `tools/gen_intro_assets.py` lo recupera solo. El generador ahora avisa por
  consola cuando el recorte sale vacio.

### 27/08 (cont.) - Banda de lluvia estirable sin perder velocidad

Gustavo pidio alargar el tramo en el que "pasa" `fondo_b` (la lluvia) para
estirar la transicion al callejon, pero sin perder la sensacion de velocidad.

Bajar la velocidad de scroll estaba descartado por definicion. Midiendo la tira
aparecio la solucion: entre las filas de tile **87 y 126** hay un bloque de 8
filas (64 px) **perfectamente tileable** — es `fondo_b` horneado adentro de
`intro.png`, repetido 4 veces y media. Verificado tile a tile: las filas 95..102,
103..110 y 111..118 son IDENTICAS a las 87..94, la 86 y la 126 no.

Entonces el tramo se alarga **repitiendo el bloque**, no frenando la camara:

- `dollyMapRow()` traduce fila VIRTUAL -> fila REAL de la tira: antes del punto
  de insercion son la misma, adentro del tramo insertado cicla el bloque de
  lluvia, y despues descuenta lo insertado y sigue normal. La fila VIRTUAL manda
  en la posicion dentro del plano circular (asi el scroll vertical sigue siendo
  simplemente scrollY) y el CONTENIDO sale de la fila real.
- El punto de insercion (fila 95) esta EN FASE con el bloque (87 mod 8), asi que
  no hay costura visible.
- `INTRO_T_DOLLY` se recalcula solo (`INTRO_DOLLY_END * 256 / 1272`) para
  mantener exactamente los mismos px/tick que los 256 ticks originales sobre
  1272 px. Medido: 4.98 px/tick promedio contra 4.97 de antes, mismo pico.
- **Cero tiles extra en VRAM** (son los mismos 8 tiles de siempre, dibujados mas
  veces) y una sola constante para regular el efecto: `RAIN_EXTRA_LOOPS`.

Con `RAIN_EXTRA_LOOPS = 4` (el valor elegido): la lluvia pasa de 320 px / 0.72 s
a 576 px / 1.29 s, el dolly de 256 a 307 ticks y la intro completa de 940 a ~991
ticks (~16.5 s). Con `RAIN_EXTRA_LOOPS = 0` vuelve exactamente al timing del
arcade.

## 27 de agosto de 2026 (tarde) - Modo atracto: perfiles de las tortugas

Escena nueva (`SCENE_PROFILES`, `src/scene_profiles.c`): si el jugador deja
quieta la pantalla de seleccion de cantidad de jugadores 30 segundos, entra sola
la pantalla de "character profiles" del arcade con una tortuga al azar.

- **Enganche**: `showPlayerSelect` lleva un contador de inactividad que se
  resetea con cualquier boton de CUALQUIERA de los dos joysticks
  (`PLAYER_SELECT_IDLE_SECS` = 30). Al agotarse devuelve `SCENE_PROFILES`, que a
  su vez vuelve a `SCENE_PLAYER_SELECT` -> cada timeout saca otra tortuga (nunca
  la misma dos veces seguidas). Cualquier boton corta la escena en cualquier
  momento.
- **El retrato es un SPRITE, no un IMAGE**: entra deslizandose desde el borde
  derecho, cruza el medio de la pantalla y frena a la izquierda con ease-out
  cuadratica. Un sprite se mueve pixel a pixel sin tocar el tilemap; con un
  IMAGE habria que scrollear un plano entero o redibujar de a 8 px.
- **Paletas**: cada retrato (64x128, 103-114 tiles unicos) trae la suya, porque
  los 4 no entran juntos en 16 colores. Como en pantalla hay uno solo por vez,
  se carga la del sorteado en PAL0 y la fuente arcade en PAL2. El indice 0 esta
  declarado transparente en los 4 PNG y el arte no lo usa -> sin agujeros.
- **Los textos son TEXTO, no imagenes.** Gustavo paso los datos y las
  descripciones como PNG (`res/images/profiles/*_data.png` y
  `*_profile info.png`) pero pidio dibujarlos con la fuente del proyecto. Se
  transcribieron con una herramienta nueva, `tools/ocr_arcade_font.py`, que
  compara cada celda de 8x8 contra los 95 glifos de `title_font` y solo acepta
  coincidencias del 100%. **Hizo falta**: la W y la M de esta fuente son casi
  identicas a ojo y la primera lectura decia "MILD BOY OF THE BUNCH" y "RAM
  ENERGY" en vez de "WILD" y "RAW". La comparacion pixel a pixel dio 100% con W
  y 89% con M. De paso quedo confirmado que esos PNG estan escritos con la misma
  `title_font`, glifo por glifo.
- **Layout** (320x224): retrato en x=40, y=16 (cruza el medio y frena a la
  izquierda); datos en la columna 14, filas 4/6/8/10/12; descripcion en la
  columna 2, filas 20/22/24/26. La linea mas larga es la de Mike (36 chars) y
  entra justa.
- **Musica**: `music_profiles` ("02 - Character Profiles.vgm"), que ya estaba
  importado en `audio.res` desde antes.
- `playMusicVol()` dejo de ser `static` en `scenes.c` y se declaro en
  `scenes.h`: es el primer helper compartido que necesita un modulo de escena
  suelto.
- **Herramienta nueva**: `tools/preview_profiles.py` renderiza la escena offline
  con las mismas constantes y la misma fuente que el C.

## 28 de agosto de 2026 - Cinematica del rescate de April (SCENE_CINEMATIC_FIRE)

Faltaba la cinematica que en el arcade va **entre la seleccion de personaje y
el titulo del nivel 1**: las tortugas se enteran de que el edificio de April
esta en llamas y salen a rescatarla. El hueco ya estaba previsto en la maquina
de estados (`SCENE_CINEMATIC_FIRE` + `showFireCinematic()` como stub de una
linea desde hacia meses); ahora esta implementada a partir del analisis frame a
frame del clip original (`res/images/roof_april_scene/ANALISIS_INTRO_SGDK.md`,
323 frames a 30 fps) y del arte de `res/images/roof_april_scene/Assets/`.

- **Modulo propio:** `src/cinematic_fire.c`. Salio el stub de `scenes.c` y
  `showCharSelect()` ahora devuelve `SCENE_CINEMATIC_FIRE` en sus DOS salidas
  (1P y 2P) en vez de `SCENE_LEVEL1_TITLE`; `main.c` sumo el case.

- **30 fps efectivos, no 60.** A diferencia de la intro arcade (extraida a
  ~60.12 fps, 1 frame = 1 tick), este clip esta a 30 fps REALES. Correrla a 60
  obligaria a reinterpolar todo, asi que `roofTick()` hace **dos**
  `SYS_doVBlankProcess()` por frame de cinematica. Gracias a eso las constantes
  `T_*` del modulo son literalmente los numeros de frame del documento de
  analisis, sin conversion.

- **"Zoom" sin escalado, en tres escalones.** La MegaDrive no escala sprites, y
  el arcade tampoco: sustituye el sprite. El arte suelto (`*_scale.png`) trae la
  misma pose a DOS tamanos, pero con dos escalones la tortuga entra enorme en el
  punto de fuga del tunel de techos. `tools/gen_roof_assets.py` genera un tercer
  tamano reduciendo el mediano a 2/3 por vecino mas cercano, y la cadena queda
  `roof_tiny` (48x64, 42 tiles) -> `roof_far` (72x88, 99) -> `roof_near`
  (104x120, 195). El generador **centra las tres celdas por la caja de su
  contenido**, asi que el swap se hace dibujando las tres en el mismo centro de
  pantalla y no pega un salto. La escena C usa la misma cadena al reves: caen en
  primer plano y se achican mientras se alejan hacia el vano.
  El mismo problema aparecio en la escena A (el grupo trepando la fachada
  quedaba de cinco pisos de alto sobre un edificio lejano): se agrego
  `roof_climb_far`, la celda entera de `roof_climb` a 2/3, y el cambio cae justo
  en un aterrizaje, asi que se lee como perspectiva y no como un parpadeo.

- **El wipe diagonal NO necesita el plano Window.** El analisis lo describe como
  un iris que crece desde la esquina superior izquierda. Como los tiles del
  fondo ya estan en VRAM antes del corte, "revelar" es simplemente ir volcando
  al tilemap el sub-rectangulo que ya entro (`VDP_setTileMapEx` sobre una parte
  del mapa); lo que todavia no se dibujo son tiles 0 = backdrop = negro. Por eso
  los fondos van `NONE` en el `.res`: el mapa tiene que estar sin comprimir. En
  cada paso se dibuja solo lo NUEVO (las columnas y filas que se sumaron), asi
  el DMA por frame queda chico.

- **Cambio de ancho de pantalla en el medio.** Los fondos de A y B son de 256 px
  y el de C de 320. `VDP_setScreenWidth320()` se llama durante el negro de la
  segunda transicion: es un registro, y con la pantalla apagada no se nota.

- **Paletas.** Escena A: fondo PAL0, las 4 tortugas chicas PAL1 (union exacta de
  **15 colores**: los 4 sets comparten piel y caparazon y solo difieren en el
  antifaz), Splinter PAL2, globos PAL3. Escenas B y C: fondo PAL0 y los tres
  tamanos en PAL1 (salen del mismo PNG, misma paleta). Ninguna escena necesita
  mas de las 4 lineas.
  Detalle del arte ripeado: en estas hojas el antifaz de Mike es rojo y el de
  Don magenta, no naranja/violeta. Es asi en el original; la paleta unificada no
  perdio un solo color.

- **VRAM** (plano 64x32, userTileMaxIndex ~1612): el fondo mas caro es el de la
  escena A con 754 tiles unicos; `SPR_initEx(704)` cubre el pico de sprites de
  las tres escenas (A: 4 tortugas grandes + 4 chicas + Splinter + globo = 424;
  B: los tres tamanos vivos = 336; C: 1 grande + 2 medianas + 1 chica = 435).
  754 + 704 = 1458, con ~140 tiles de aire.

- **Herramientas nuevas**: `tools/gen_roof_assets.py` (genera los PNG de
  `images/roof_april_scene/genesis/` con las paletas compartidas) y
  `tools/preview_roof.py`, que renderiza los cuadros clave offline a
  `_tmp_intro/preview_roof.png`. Este ultimo **lee las constantes del propio
  `cinematic_fire.c`** (los `#define` numericos y las tablas `static const
  s16`) en vez de copiarlas, asi que no se desincroniza cuando se ajusta una
  posicion. Fue lo que hizo aparecer los dos problemas de escala de arriba antes
  de compilar nada.

- **Sin musica** (misma decision que la intro arcade). START saltea la
  cinematica completa desde cualquiera de los dos joysticks, y a la salida se
  espera a que lo suelten para que el mismo pulso no saltee tambien el titulo
  del nivel.

- **Pendiente**: compilar y validar en emulador (esta sesion no tuvo acceso a
  SGDK; se verifico la sintaxis con gcc `-Wall -Wextra -Wshadow` contra headers
  stub y el resto con el render offline).

### Correccion del mismo dia: la escena C pasa a los sprites del JUEGO

La primera version de la escena C reusaba el arte ripeado de la cinematica
(`roof_near`/`roof_far`/`roof_tiny`, sacados de los `*_scale.png`). Gustavo pidio
cambiarlo: **es la escena que empalma con el gameplay, asi que las tortugas
tienen que verse como en el nivel**. Ahora dibuja con `chars.res` (104x104, las
21 filas de `PlayerAnim`), anclando por los pies igual que el nivel
(`PLAYER_SPRITE_W` / `PLAYER_FOOT_OFFSET`) y con `leo_player.palette` en PAL1
(las 4 hojas comparten paleta).

Secuencia de cada llegada:

1. **Cae** mostrando el **ultimo frame de `ANIM_JUMP`** (frame 9 de 10).
2. Apenas toca el piso arranca **`ANIM_WALK_BACK`** (de espaldas, alejandose de
   camara) hasta cruzar el vano, y ahi se suelta el sprite.

Orden de llegada: **Leo, Don, Raph, Mike**. Las cuatro caen en el MISMO punto
(128, 208) y caminan al umbral (238, 156). Estan escaladas de a 20 frames, asi
que cuando una toca el piso la anterior ya va por dos tercios del camino y las
caminatas no se pisan; ademas cada recorrido lleva una curva lateral propia
(`arriveBow`) que vale 0 en las dos puntas.

La excepcion es a proposito: **Raph demora un poco mas y Mike aterriza 4 frames
despues que ella, encima suyo**. Mike queda tirado con el **ultimo frame de
`ANIM_HIT_BEHIND_2`** (frame 11, el mismo que el nivel usa como `PLAYER_KO_FRAME`),
se levanta con **`ANIM_GET_UP_2`** y recien despues camina. Raph amortigua el
golpe y sigue de largo. La profundidad se calcula por altura en pantalla
(`ROOF_SCREEN_H - pies`), lo que deja a Mike, que cae mas abajo, justo por
delante de Raph.

Detalles que salieron de mirar las hojas antes de escribir nada:

- **Las 4 sheets ya estan alineadas.** El comentario de `player.h` y el de
  `chars.res` todavia dicen que Raph y Don tienen sheets viejas de 19-20 filas y
  quedan "corridas". **Ya no**: los cuatro PNG son 1248x2184, 21 filas, y las
  filas que usa esta escena tienen la misma cantidad de frames en las cuatro
  (JUMP 10, WALK_BACK 8, HIT_BEHIND_2 12, GET_UP_2 2). Conviene actualizar esos
  dos comentarios.
- **La animacion se maneja a mano.** Las hojas vienen con `time 5` (12 fps a
  60 Hz); como la cinematica corre a 30, dejarla en automatico la caminaria a la
  mitad de velocidad. Se fija el frame por codigo con `C_WALK_ANIM_PERIOD` (3
  frames de cinematica por frame de caminata) y `C_GETUP_ANIM_PERIOD`.
- **VRAM**: nunca hay mas de DOS tortugas vivas a la vez (169 tiles c/u = 338),
  bastante por debajo del pico de la escena A. `SPR_initEx(704)` sigue sirviendo
  para las tres escenas.
- `roof_tiny` / `roof_far` / `roof_near` quedaron siendo exclusivos de la
  escena B; `roof_climb` / `roof_climb_far`, de la A.

### Segunda pasada de ajustes (mismo dia)

Con la escena corriendo, Gustavo pidio cuatro cosas:

- **Splinter congelado.** Estaba alternando sus 2 poses en bucle. Ahora queda
  fijo en la segunda (baston en alto), que es como esta en el clip original.
  El `#define SPL_FRAME` reemplazo al `SPL_IDLE_PERIOD`.
- **El grupo, ligeramente separado.** Los offsets de `climbOffX/Y` estaban tan
  juntos que las 4 tortugas se fundian en una sola mancha verde. Se abrieron a
  `{0,-21,20,-41}` (y el juego chico a 2/3), y el grupo se corrio a
  `CLIMB_FROM_X = 124` para no encimarse con Splinter.
- **Un solo arco, sin rebote.** El salto eran 4 saltos encadenados (con pose de
  apoyo en cada aterrizaje) y se leia como un rebote. Ahora es **UN unico arco**
  de la vereda a lo alto de la fachada: `CLIMB_FROM_*` -> `CLIMB_TO_*` con una
  sola parabola de `CLIMB_APEX = 70`, pose de impulso solo en el primer frame y
  pose aerea el resto. Desaparecieron `climbPathX/Y[]`, `T_CLIMB_HOP` y
  `CLIMB_BIG_HOPS`. El cambio a la hoja chica ahora se hace en el **vertice**
  del salto (`CLIMB_SWAP_PCT`), que es donde menos se nota.
- **Escena C: caen en linea con la puerta.** Antes caian abajo a la izquierda y
  cruzaban toda la azotea en diagonal. Ahora caen **en linea con el vano, dos
  tiles a su derecha** (`C_LAND_X = C_DOOR_X + 16`), asi el recorrido es corto y
  casi recto — y eso es justamente lo que permite el otro cambio: la caminata
  pasa de `ANIM_WALK_BACK` (de espaldas) a **`ANIM_WALK_FRONT`**, la normal de
  perfil, espejada con `C_WALK_FLIP` porque el vano queda a la izquierda del
  punto de caida.

### Escena C: la trayectoria sale de una captura marcada a mano

Gustavo paso un screenshot de la escena corriendo con puntos rojos marcando de
donde tienen que caer las tortugas y donde aterrizar, mas una flecha con la
direccion de la caminata. Los puntos se midieron **contra el fondo** en vez de a
ojo: la captura mapea 1:1 sobre los 320x224 (verificado con el borde del vano y
el borde superior del muro derecho), asi que alcanzo con detectar el color de la
anotacion (230,27,27 — no esta en la paleta del fondo) y pasar los centroides de
cada mancha a coordenadas de pantalla.

Los puntos marcados: **(7,45) (39,61) (67,82) (92,99) (116,118) (137,135) y
(154,161)**, o sea una diagonal desde el humo de la esquina superior izquierda
hasta el medio de la azotea, y la flecha apuntando a la derecha.

- La caida dejo de ser vertical: ahora es esa diagonal, de `C_FALL_FROM_*` a
  `C_LAND_*`. En X va parejo y en Y acelera un poco (promedio de lineal y
  cuadratica), que es lo que dan los espaciados de los puntos: es el final de un
  salto, no una caida.
- El arranque quedo en (-20,24), **sobre la misma recta** que marco pero corrido
  fuera de cuadro, para que el sprite entre en pantalla en vez de aparecer de
  golpe ya medio visible.
- Aterrizan en (154,161) y caminan **derecho a la derecha** hasta el vano (238).
  Como ahora van hacia la derecha y el arte de `ANIM_WALK_FRONT` ya mira para
  alla, `C_WALK_FLIP` volvio a FALSE.
- El recorrido es casi horizontal, asi que la separacion entre las que caminan
  juntas se paso de un desvio en X a un **carril en Y** (`C_WALK_BOW` sobre fy).
- `T_C_FALL` subio de 14 a 16 frames: la diagonal es mas larga que la vertical
  que habia antes.

## 29 de agosto de 2026 (cont.) — 4 voice overs nuevos: April y el robot del látigo

Gustavo agregó 4 WAV nuevos a `res/audio/` (`help_me_april.wav`, `robot_twip.wav`,
`fire.wav`, `hang_on_april.wav`), entregados como estéreo 48000 Hz 8-bit —
formato de grabación, no apto para el hardware. Mismo problema que ya
resolvió el comentario de `attack_vo` en `audio.res`: la Mega Drive reproduce
PCM por el driver XGM2, que espera **mono** (no hay mezcla de canales en
runtime) a una tasa manejable por la Z80.

**Conversión (ffmpeg, en la máquina de Gustavo vía el puente de escritorio):**
mono + 11025 Hz + PCM de 8 bits sin signo, calcado del resto de los WAV de
`res/audio/` (los 12 preexistentes ya estaban así — se verificó con
`ffprobe` antes de tocar nada). Los 4 originales a 48 kHz estéreo quedaron
como backup en el mismo directorio (`*_orig48k.wav`), sin declarar en ningún
`.res` — no entran a la ROM. rescomp resamplea de nuevo internamente al rate
por defecto de XGM2 (13.3 kHz) al compilar, igual que con `attack_vo`.

**Dónde suena cada uno** (los 4 en el canal PCM `SOUND_PCM_CH4`, prioridad 15
— es el único canal que ningún archivo del proyecto usaba todavía; CH2/CH3
ya están comprometidos por `hit_turtles`/`foot_soldier_explode`/etc. durante
el gameplay, y CH1 lo puede tocar la música):

- **`fire_vo`** — en `cinematic_fire.c`, sincronizado con el globo "Fire!!"
  de la Escena A (`f == T_BAL_FIRE_IN`).
- **`hang_on_april_vo`** — mismo lugar, con el globo "Hang on, April"
  (`f == T_BAL_HANG_IN`).
- **`robot_twip_sfx`** — en `robot.c`, dentro de `robotSpawn()`: sale junto
  con el robot al emerger del piso (fin de la 1ra parte del nivel 1).
- **`help_me_april_vo`** — en `scenes.c`, `showLevel2()`, apenas termina el
  `levelFadeIn()` que revela la sala ("April's Room", 2da parte del nivel 1
  en términos de diseño — la escena sigue siendo `SCENE_LEVEL2` en la
  máquina de estados).

**Resource**: los 4 se declararon en `res/audio.res` como `WAV ... XGM2`,
misma sección que el resto de la voz en off. `res/audio.h` se regeneró
corriendo `rescomp` de verdad (toolchain de `claude/sgdk-toolchain.md`) en
vez de escribir los tamaños a mano — los WAV entran en el `.h` como
`extern const u8 nombre[tamaño]`, y ese tamaño depende del resampleo interno
de rescomp (no es trivial de calcular a ojo). Tamaños resultantes: `fire_vo`
7168, `hang_on_april_vo` 11008, `robot_twip_sfx` 14592, `help_me_april_vo`
17152 bytes.

**Validado**: proyecto real compilado con SGDK v2.11 (0 errores, mismos
warnings preexistentes de siempre en `enemy.c`/`scenes.c`, no relacionados).
ROM de prueba `out/rom_test_claude_audio.bin` entregada — pendiente
confirmación de Gustavo en emulador de que los 4 sonidos disparan en el
momento esperado y no se cortan entre sí (los 4 comparten CH4, así que uno
que empiece corta al anterior si todavía estuviera sonando; con las
duraciones actuales —0.5 a 1.3s— y la separación entre triggers no debería
pasar, pero conviene confirmarlo en juego real).

## 29 de agosto de 2026 (cont. 2) — Bug: pitido constante desde la cinemática de April Roof

Gustavo reportó un pitido constante (grave, no agudo) que arrancaba en la
cinemática de rescate y quedaba sonando sin parar. Probó tanto la ROM
entregada como su propio build recompilando con sus propios WAV reconvertidos
— mismo resultado, lo que descartaba el contenido/formato del audio como causa.

**Causa real**: los 4 voice-overs nuevos se habían puesteado en
`SOUND_PCM_CH4`, pensando (mal) que era "el canal libre". Revisando el
código fuente del driver XGM2 de SGDK (`src/snd/xgm2.c` + `drv_xgm2.h` del
propio SGDK v2.11), el driver **solo implementa 3 canales PCM reales**
(`XGM2_COM_PLAY_PCM0/1/2` y `XGM2_STATUS_PLAYING_PCM1/2/3` — no existe un
4to). `SOUND_PCM_CH4` SÍ está declarado en `sound.h` (`inc/snd/sound.h`,
enum con 4 valores), pero el Z80 nunca lo atiende. `XGM2_playPCMEx` calcula
el bit de comando como `XGM2_COM_PLAY_PCM_BASE << ch` con `ch=3` para CH4 —
un shift que cae sobre un bit del registro de comando del Z80 que NO
corresponde a ningún canal real, dejando el driver en un estado corrupto
(de ahí el pitido fijo: el DAC queda escribiendo un valor constante en vez
de service normal). Por eso pasaba con cualquier WAV: el bug no estaba en
el contenido del audio sino en el canal.

**Fix**: los 4 `XGM2_playPCMEx` (en `cinematic_fire.c` x2, `robot.c`,
`scenes.c`) pasaron de `SOUND_PCM_CH4` a `SOUND_PCM_CH2` — el mismo canal
que ya usan las demás voces/anuncios de entrada del juego (`say_your_p_sfx`,
`scream_april`, `attack_vo`, `drill_sfx`, `capsule_door_sfx`). Ninguno de
los 4 nuevos coincide en el tiempo con otro sonido en CH2 lo bastante seguido
como para que la prioridad compartida (15 en todos, igual que el resto del
proyecto) se note.

**Lección de la casa**: en este SGDK, `SOUND_PCM_CH1/2/3` son los únicos
canales PCM reales del driver XGM2 — `SOUND_PCM_CH4` existe en el enum de
`sound.h` pero NO en el driver Z80, y usarlo corrompe el registro de
comando en vez de fallar de forma segura. No usar CH4 para nada de PCM en
este proyecto.

**Validado**: recompilado con SGDK v2.11, 0 errores. ROM de prueba
`out/rom_test_claude_audio_fix.bin` entregada — pendiente confirmación de
Gustavo en emulador de que el pitido desapareció.

## 29 de agosto de 2026 (cont. 3) — Bug: flickering/transparencia en la drill capsule de Rocksteady

**Sintoma reportado**: al salir la capsula del taladro del suelo (intro del
jefe Rocksteady, nivel 2), el sprite parpadea y se ve mayormente
transparente durante la animacion de emergencia.

**Investigacion**: la capsula (`taladro_capsula`, definida en
`res/level2.res`) es un sprite grande -- se midio directamente sobre
`res/sprites/taladro_capsula.png` con Python+PIL contando tiles opacos de
8x8 por celda, y el frame mas pesado de la animacion de emergencia llega a
**112 tiles** (el comentario viejo en `scenes.c` decia 106 -- quedo
desactualizado). La capsula se crea con `SPR_addSprite()` justo despues de
que termina la oleada A de foot soldiers, que nacieron y murieron liberando
VRAM del pool de sprites -- exactamente el escenario que la propia
documentacion de SGDK (`inc/sprite_eng.h`) advierte como causa de fallo de
`SPR_addSprite`/`SPR_addSpriteEx`: pueden fallar o degradarse por
**fragmentacion de VRAM** aunque haya espacio libre total de sobra, si el
hueco contiguo mas grande es menor al tamano pedido. El sintoma descrito
(parpadeo + se ve mayormente transparente) coincide con ese modo de falla:
el sprite engine no consigue asignar todas las tiles que necesita en un
bloque contiguo.

Rocksteady mismo (`rocksteady_boss`, creado en `rocksteady.c` justo despues
de la secuencia de la capsula, en la misma ventana de VRAM potencialmente
fragmentada) comparte el mismo riesgo, aunque no fue reportado -- se
corrigio preventivamente.

**Fix**: se cambio la creacion de ambos sprites de `SPR_addSprite`/
`SPR_addSpriteEx` a `SPR_addSpriteSafe`/`SPR_addSpriteExSafe` (variante
que reintenta con `SPR_defragVRAM()` si la primera asignacion falla),
recomendada explicitamente por la documentacion de SGDK para este caso:
- `src/scenes.c`: capsula del taladro (`capsulaSpr`).
- `src/rocksteady.c`: sprite del jefe (`r->sprite`).

**Leccion de la casa**: cualquier sprite grande (>~50-60 tiles) que se crea
justo despues de que un monton de enemigos chicos nacieron y murieron
(oleadas de foot soldiers) debe usar `SPR_addSpriteSafe`/
`SPR_addSpriteExSafe` en vez de la variante normal, por el riesgo de
fragmentacion de VRAM documentado por SGDK. No hace falta que el sprite
grande sea el unico culpable -- el driver puede fallar aunque sobre VRAM
total.

**Validado**: recompilado con SGDK v2.11, 0 errores (solo warnings
preexistentes de -Wchar-subscripts no relacionados). ROM de prueba
`out/rom_test_claude_capsule_fix.bin` entregada -- pendiente confirmacion de
Gustavo en emulador de que el parpadeo/transparencia desaparecio.


## 29 de agosto de 2026 (cont. 4) — Capsula: la causa real era el limite de 80 sprites de hardware de la VDP

**Correccion sobre la entrada anterior**: la fragmentacion de VRAM (SPR_addSpriteSafe) no era la causa real del parpadeo/transparencia de la capsula. Gustavo confirmo con dos grabaciones (una del emulador, otra con la grabacion nativa de Kega Fusion) que la secuencia completa dura los ~4 segundos esperados a velocidad normal, asi que no era un problema de timing ni de VRAM -- ambas grabaciones ademas resultaron no confiables para ver el bug (la de Kega tenia 42s de audio contra solo 10.5s de video real, o sea que el propio grabador descarto la mayoria de los frames de video). Lo que sirvio fue la descripcion de Gustavo en vivo: la capsula aparece y desaparece COMPLETA (no a pedazos), igual que el efecto de parpadeo de invencibilidad al revivir -- y eso fue la pista correcta.

**Causa real**: revisando el motor de sprites de SGDK (`src/sprite_eng.c`, funcion `SPR_update()`), cada sprite logico se descompone en 1 o mas "VDP sprites" (unidades de hardware, maximo 32x32px cada una). La VDP de la Genesis/Mega Drive tiene una Sprite Attribute Table de **80 entradas como maximo** (`SAT_MAX_SIZE = 80`, limite real de hardware). SGDK recorre su lista interna de sprites ORDENADA POR PROFUNDIDAD (`depth`) y va escribiendo unidades de hardware en la SAT hasta llegar a 80; **cualquier sprite logico que quede despues de ese cupo NO se dibuja para nada ese frame** (no a medias -- completo, invisible), que es exactamente el sintoma reportado.

La capsula (`capsulaSpr`) se creaba con `SPR_setDepth(capsulaSpr, SPR_MAX_DEPTH)` -- pero `SPR_MAX_DEPTH` (0x7FFF) es el valor **por defecto** de cualquier sprite nuevo, asi que ese SPR_setDepth no cambiaba nada (mismo valor que ya tenia). Ademas, como los sprites nuevos se insertan al FINAL de la lista interna de SGDK por orden de creacion (no por profundidad, eso solo se recalcula si el valor de depth realmente CAMBIA), y la capsula se crea bien entrada la fase 2 (despues del HUD, retratos, tortugas y April, todos creados antes), terminaba practicamente al final de la lista -- la primera candidata a quedarse sin cupo en la SAT en cualquier frame donde el conteo total de "VDP sprites" se acercara a 80. Todo lo demas en esta escena (jugadores, April, Rocksteady, enemigos, shurikens) usa profundidad real basada en Y (`-(y)`, ver `player.c`, `enemy.c`, `rocksteady.c`, `scenes.c` linea ~2941 para April) -- la capsula era la UNICA que quedaba en el valor por defecto.

**Fix**: se cambio `SPR_setDepth(capsulaSpr, SPR_MAX_DEPTH)` por `SPR_setDepth(capsulaSpr, -(CAPSULA_CENTER_Y))`, siguiendo la misma convencion de profundidad por Y que usa el resto de la escena. Al ser un valor REALMENTE distinto del default, SGDK la reordena por profundidad en vez de dejarla varada al final de la lista por orden de insercion, lo que le da prioridad real frente a sprites de fondo/HUD a la hora de repartir el cupo de 80 unidades de hardware.

**Diagnostico temporal agregado**: mientras `phase==2 && bossStage<99`, se imprime en pantalla (columna 17, fila 3) el valor de `SPR_getNumActiveSprite()` como "S:NN", para confirmar en vivo si el conteo de sprites activos se acerca al limite durante la intro del jefe. Sacar este bloque de `scenes.c` (buscar el comentario "DEBUG TEMPORAL") una vez confirmado el fix.

**Pendiente**: que Gustavo pruebe `rom_test_claude_capsule_fix2_debug.bin`, confirme si el parpadeo desaparecio, y reporte el valor de "S:NN" que se ve en pantalla durante la secuencia (deberia rondar bien por debajo de 80 si el analisis es correcto).


## 29 de agosto de 2026 (cont. 5) — Capsula: causa real encontrada -- signo invertido en el temblor

**El contador de debug descarto el limite de 80 sprites**: Gustavo probo la ROM anterior y el contador marco S:5, S:6 al salir la capsula, S:7 con Rocksteady -- lejisimos del limite de 80. Se descarta esa hipotesis tambien.

**Causa real**: revisando el codigo del temblor (`capsuleShake`, usado en el loop principal de `showLevel2()`) se encontro un bug de signo real:

```c
s16 shake = capsuleShake(bossTimer);
dispCam += shake;
capsX   += shake;   // <-- signo al reves
```

`dispCam` alimenta `bgUpdate2`, `fireUpdate` y `smokeUpdate`, que escriben el scroll como `-cameraX` (convencion estandar del proyecto: `screenX = worldX - camara`). O sea que un punto FIJO del mundo (como la mascara de prioridad del humo del techo, que tapa la mitad superior de la capsula para el efecto "sale del piso" -- ver `smokeInit`) se mueve en pantalla en el sentido CONTRARIO a como sube `dispCam`. La capsula, en cambio, es un sprite posicionado en coordenadas de PANTALLA directas (`capsX`) -- sumarle el mismo `shake` la hace moverse en el sentido CONTRARIO al fondo, no en el mismo sentido.

Como el humo/fuego encima ademas tiene parallax 1/2 (`FIRE_SCROLL_NUM/DEN = 1/2`), el desfasaje relativo entre la capsula y la mascara de prioridad llegaba hasta 1.5x la amplitud del temblor (hasta ~24px de vaiven relativo, contra un ancho de 96px de la capsula) en cada frame -- la mascara de prioridad del humo tapaba una porcion variable e impredecible de la mitad superior de la capsula frame a frame, exactamente el "aparece y desaparece completo" que describio Gustavo (mas notorio en los frames chicos de la emergencia, donde la mayor parte del contenido visible cae justo en esa franja superior).

**Fix**: `capsX += shake` -> `capsX -= shake`, para que la capsula tiemble en el mismo sentido de pantalla que el fondo/fuego/humo (y por lo tanto se mantenga alineada con la mascara de prioridad que la tapa a proposito por arriba).

**Se saco** el contador de debug en pantalla ("S:NN") ya que cumplio su proposito (descartar el limite de 80 sprites).

**Se mantiene** el fix anterior de `SPR_addSpriteSafe` (capsula + Rocksteady) como buena practica preventiva, y el fix de profundidad de la capsula (`-(CAPSULA_CENTER_Y)` en vez de `SPR_MAX_DEPTH`) ya que sigue siendo mas correcto que el valor por defecto aunque no haya sido la causa de este bug puntual.

**Validado**: recompilado con SGDK v2.11, 0 errores. ROM de prueba: `out/rom_test_claude_capsule_fix3.bin`.

**Pendiente**: confirmacion de Gustavo en emulador.


## 29 de agosto de 2026 (cont. 6) — Robot del latigo: empuje al pegarle, 2 robots en 2P, y dos bugs de spawn de foot soldiers naranjas

Pedido de Gustavo (4 cambios en el mismo pase): que el robot del latigo se
resista mas a que lo maten pegado, que los foot soldiers naranjas dejen de
quedarse fuera de camara disparando shurikens sin poder ser alcanzados, que
el ultimo naranja antes del robot deje de aparecer de la nada, y que en 2
jugadores aparezcan DOS robots del latigo.

**1) Empuje al robot del latigo al golpearlo** (`src/robot.h`, `src/robot.c`,
`src/scenes.c`): se agrego un campo `hurtDir` a `Robot` y las constantes
`ROBOT_HURT_KNOCK_FRAMES` (12) / `ROBOT_HURT_KNOCK_SPEED` (2px), siguiendo el
mismo patron que ya usa el jugador (`PLAYER_HURT_KNOCK_FRAMES`/`_SPEED` en
`res/player.h`). `robotDamage()` ahora recibe la X del atacante y calcula
`hurtDir` alejandolo del golpe; el estado `ROBOT_HURT` aplica el
desplazamiento durante los primeros 12 frames del hurt (de los 14 totales),
clampeado a `[ROBOT_PATROL_LEFT, ROBOT_PATROL_RIGHT]` para no atravesar la
pared final ni salirse del arena. Total: 12x2 = 24px = ~3 tiles, como pidio
Gustavo.

**2) Foot soldiers naranjas atascados fuera de camara disparando shurikens**
(`src/enemy.c`): la causa era que la decision de atacar con shuriken y el
fallback de movimiento en `ENEMY_STATE_CHASE` solo miraban `dist` (distancia
al JUGADOR), nunca si el naranja mismo estaba dentro de la camara. Como
`ORANGE_SHURIKEN_RANGE_MAX` es 180px y la camara tiene 320px de ancho, un
naranja podia terminar mas alla del borde derecho visible (por ejemplo si el
jugador esta pegado al borde de camara) y seguir "dentro de rango" del
jugador sin estar nunca en pantalla -- inalcanzable e inmatable. Se agrego un
chequeo `onScreen` (usando `e->cameraOffsetX` y un `ENEMY_SCREEN_W` local de
320px) que: (a) exige estar en pantalla para poder tirar el shuriken, y (b)
fuerza que se acerque al jugador si no esta en pantalla, aunque la distancia
ya este dentro del rango de tiro. Se evaluo (y se descarto) espejar el clamp
de camara de `enemyMinX` hacia `enemyMaxX`: eso rompia los spawns naranjas
existentes que YA entran desde el borde derecho fuera de camara y pasan a
CHASE en el mismo frame (Zona 1 y Zona 3 de nivel 1) -- el fix quedo acotado
a la logica de ataque/movimiento en CHASE, sin tocar los clamps de posicion.

**3) El ultimo naranja antes del robot aparecia de la nada** (`src/scenes.c`,
zona 5 de combate de nivel 1): la causa resulto ser la MISMA familia de bug
que el punto anterior pero en sentido inverso. Este spawn se creaba con
`initEnemySpawn()` (que deja el enemigo en `ENEMY_STATE_SPAWNING`) pero
scenes.c pisaba el estado a `ENEMY_STATE_CHASE` en la misma linea, saltandose
la entrada. Como `enemyMinX()` fuerza a los naranjas en CHASE (no-SPAWNING) a
no bajar de `e->cameraOffsetX` (borde izquierdo visible), y este soldado
nacia a proposito unos pixels a la izquierda de ese borde (fuera de camara),
el primer `enemyUpdate()` lo clampeaba de golpe al borde visible -- de estar
fuera de pantalla paso a estar plantado en el borde en un solo frame, sin
transicion. Fix: usar `initEnemyKickSpawn()` en vez de `initEnemySpawn()` +
override manual, exactamente el mismo helper que ya usa sin problemas el
naranja de la Zona 1 (entrada con patada, `ENEMY_STATE_SPAWNING` real durante
el avance) -- asi entra caminando/pateando desde fuera de camara como el
resto de los spawns laterales.

**4) Dos robots del latigo en 2 jugadores** (`src/robot.h`, `src/robot.c`,
`src/scenes.c`): `robotSpawn()` ahora recibe la Y de aparicion como
parametro (antes estaba hardcodeada a `ROBOT_SPAWN_Y`), para poder tener dos
instancias en distinto lane. En `showLevel1()` se agrego un segundo `Robot
robot2` (mismo patron que `p1`/`p2` en vez de un arreglo, para no reescribir
todo el flujo del nivel); en 1 jugador queda `ROBOT_INACTIVE` y no hace nada
(`robotUpdate`/`robotCanBeHit` son no-op en ese estado). Cuando
`dosJugadores` es TRUE, se spawnea en el mismo `ROBOT_SPAWN_CENTER` (mismo
eje X) pero con `ROBOT_SPAWN_Y2` (195, contra 150 del primero) como pidio
Gustavo. Se duplico el bloque de colision/dano para robot2, y la condicion
de victoria ahora exige que AMBOS robots esten `ROBOT_GONE` en 2 jugadores.
No se agrego logica extra de separacion entre los dos robots (por ejemplo
para que no converjan al mismo Y con el tiempo durante los giros): no fue
pedido y el arcade original ya tiene precedente de jefes duplicados en 2P
sin ese tipo de logica.

**Validado**: recompilado con SGDK v2.11 desde una copia intacta del repo
(diff verificado byte a byte contra el working tree antes de aplicar), 0
errores (solo warnings preexistentes no relacionados). ROM de prueba:
`out/rom_test_claude_robot_encounters.bin`.

**Pendiente**: confirmacion de Gustavo en emulador (1P: empuje del robot y
que el ultimo naranja entre desde afuera de camara; 2P: los dos robots
aparecen y hay que matarlos a ambos).

## 12 de septiembre de 2026 - SCENE 2: titulo nuevo y el nivel de la calle (2-1)

Retomamos el port despues de la cutscene en la que Shredder se escapa por la
ventana del edificio en llamas. `showEnding()` ya no reinicia el juego:
encadena al titulo de la **Scene 2** y de ahi al nivel de la calle.

### Renombre de la maquina de estados

Los IDs de escena pasan a la nomenclatura del ARCADE, que es la que usan los
titulos en pantalla y no coincide con el orden interno:

| Antes | Ahora | Que es |
|---|---|---|
| `SCENE_LEVEL1_TITLE` | `SCENE_1_1_TITLE` | "SCENE 1 / FIRE! WE GOTTA GET APRIL OUT!!" |
| `SCENE_LEVEL1` | `SCENE_1_1` | la calle en llamas |
| `SCENE_LEVEL2` | `SCENE_1_2` | el pasillo/sala de April (Rocksteady) |
| -- | `SCENE_2_1_TITLE` | "SCENE 2 / C'MON, AFTER THAT SHREDDER CREEP!!" |
| -- | `SCENE_2_1` | la calle (este nivel) |

Las funciones acompañan: `showLevel1Title` -> `showScene11Title`, `showLevel1`
-> `showScene11`, `showLevel2` -> `showScene12`, mas `showScene21Title` y
`showScene21`. El titulo nuevo reusa tal cual `drawTextTypewriter` y
`title_font` del titulo del 1-1: misma fuente, mismo efecto letra a letra,
mismo skip por START.

### El nivel: recorrido en "L"

`res/images/lvl_2_scene/Stage 2-_16_colors.png` es el nivel entero del arcade
(2560x640, 16 colores) con las zonas que la camara nunca muestra dejadas en
TRANSPARENTE -- ese recorte es, literalmente, el plano del recorrido: se avanza
a la derecha por la vereda de arriba, en la esquina la calle dobla y se baja en
diagonal, y abajo se vuelve a avanzar a la derecha hasta el auto quemado.

**El recorte para el HUD no se hizo pisando la imagen.** La camara arranca en
`camY = 32`, o sea que muestra la banda `y = 32..255` (224px justos) y los 32px
de arriba quedan afuera. El HUD se dibuja encima de la franja superior igual
que en el 1-1.

### Lo tecnico: el fondo se streamea por TILES, no por columnas

El 1-1 carga su tileset entero (~495 tiles) una sola vez. Aca el nivel completo
son **1983 tiles unicos** y no entran: con `SPR_initEx(496)` quedan ~928 tiles
de VRAM de usuario. Asi que `tools/gen_level2_1_bg.py`:

1. Simula la trayectoria de camara y anota en que orden se revela cada celda.
2. Parte el recorrido en **11 secciones** (una cada 256px de avance) con
   deduplicacion LOCAL a cada seccion. El corte por avance -- y no por cantidad
   de tiles -- es clave: el arte se repite muchisimo (ladrillos, vereda,
   ventanas) y secciones chicas desperdician VRAM duplicando los mismos tiles.
   Con secciones de 96 tiles hacian falta ~1180; con estas, 880.
3. Emite un PNG por seccion (`TILESET ... NONE NONE`), el tilemap del mundo
   (`src/level2_1_map.c`, 320x80 celdas de `u16`) y las tablas del corredor de
   camara.
4. **Simula el ring de VRAM del runtime y falla si alguna celda VISIBLE fuera a
   quedar apuntando a tiles ya pisados.** No alcanza con chequear las celdas
   que se dibujan en ese frame: una celda dibujada hace 200 frames sigue
   visible y su tilemap quedo congelado con una direccion de VRAM.

El runtime (`src/level2_1.c`) mantiene esas secciones en un buffer **circular**
de 880 tiles y las copia de a 128 tiles por frame por `DMA_QUEUE`. Una seccion
puede quedar **partida en el wrap** (arranca al final del buffer y sigue al
principio): se carga en dos DMA y se lee con un modulo. Sin eso habria que
desperdiciar la cola del buffer y el pico de VRAM no entraba.

Cada celda del tilemap del mundo es `0x8000 | (seccion << 10) | indice`. El bit
15 hace falta: sin el, la celda (seccion 0, tile 0) valdria 0 y se confundiria
con el cielo.

### El plano se revela en los DOS ejes

BG_B es circular de 64x32 (512x256) y la camara se mueve en X y en Y, asi que
hay que dibujar columnas nuevas por la derecha **y** filas nuevas por abajo. Se
mantiene dibujada solo la ventana visible + 1 celda de margen (41x29): dibujar
las 64x32 celdas del plano gastaria tiles en filas que la camara nunca muestra
(el arte arranca en y=0 pero la camara nunca sube de y=32). Ese solo cambio
bajo el pico de VRAM un 15%.

### El corredor de camara y el cielo negro

En el codo, el arte no da para cualquier combinacion de camX/camY: el rip tiene
recortes en diagonal, y hay un tramo (camY 137..223) donde **ninguna** posicion
de camara de 320x224 cae entera adentro del arte. `lvl21CamFloor` /
`lvl21CamCeil` (generadas midiendo el arte fila por fila) acotan camX para cada
camY; donde el techo es imposible, gana el piso y asoma un rectangulo sin arte
**arriba a la derecha** mientras se dobla la esquina.

Se dejo asi a proposito, y no hizo falta pintar nada: las celdas sin arte se
dibujan con el tile 0 del VDP, que con `PAL0[0]` negro se ve como **cielo
nocturno** sobre los edificios -- que es exactamente lo que corresponde en esta
escena. Gasta 0 tiles de VRAM. Si en algun momento molesta el borde recto, se
pinta esa esquina en el PNG y el generador la toma sola.

### El poligono de la calle

El area caminable no es un rectangulo por fila: es la union de tres piezas (la
vereda de arriba, la banda diagonal y la vereda de abajo). La diagonal baja a
**45 grados exactos** -- medido sobre el PNG, su borde contra las vidrieras pasa
por (1641, 300) y (1763, 420), o sea `x - y = 1341` constante.

El recorte se hace despues de `updatePlayer()` probando ejes por separado
(primero el movimiento completo, si no entra solo X, si no entra solo Y), asi
caminar en diagonal contra el borde "resbala" en vez de frenarse en seco.

`player.h/.c` se generalizaron para esto: la lane de profundidad
(`BOUND_LANE_TOP/BOTTOM`) y la pared diagonal del final del 1-1
(`LEVEL_END_WALL_X_*`) pasaron de ser constantes globales a campos del `Player`,
con `setPlayerLane()` y `setPlayerEndWall()`. `initPlayer()` los deja en los
valores del 1-1, asi que ese nivel no cambia en nada.

El HUD se movio a `src/hud.h` (la implementacion sigue en `scenes.c`) para que
`level2_1.c` use exactamente el mismo en vez de duplicarlo.

### Archivos

| Archivo | Que es |
|---|---|
| `tools/gen_level2_1_bg.py` | genera todo el fondo (secciones + tilemap + tablas) |
| `res/level2_1.res` | la paleta y los 11 tilesets |
| `res/images/lvl_2_scene/genesis/` | PNG generados (no editar a mano) |
| `src/level2_1.c` | `showScene21()`: streaming, camara y poligono |
| `src/level2_1_map.c/.h` | GENERADOS: tilemap del mundo y tablas |
| `src/hud.h` | HUD compartido entre escenas |

Tocados: `res/scenes.h`, `src/main.c`, `src/scenes.c` (renombres +
`showScene21Title()` + el `return` de `showEnding()`), `src/cinematic_fire.c`
(renombre), `res/player.c/.h`.

### Pendiente a proposito

- **Sin enemigos**: esta entrega es para recorrer el nivel y calibrar.
- **Sin musica**: no esta el VGM del Stage 2 del arcade.
- El nivel termina con fade a negro y vuelve al arranque del juego. Mientras se
  calibra, **START + A** corta el nivel en cualquier momento.
- Los numeros del poligono (`ST_*` en `level2_1.c`) son de calibracion a ojo
  sobre el PNG: si el personaje pisa la vidriera o se sale de la vereda, se
  tocan ahi.

**Validado**: compilado con SGDK v2.11, 0 errores, y **corrido en emulador**
(mednafen headless en la sesion) recorriendo el nivel entero de punta a punta:
el streaming no corrompe tiles en ningun momento del recorrido, el codo pasa
limpio y el fade final vuelve al logo de Sega.

## 13 de septiembre de 2026 - Tema del jefe y Rocksteady con el doble de HP

Gustavo trajo dos VGM nuevos a `res/music`. Los dos quedan declarados en
`audio.res` (donde va TODO el audio, nunca en otro `.res`):

| Recurso | Archivo | Estado |
|---|---|---|
| `music_boss` | `06 - Fight! (Boss Theme).vgm` | implementado (abajo) |
| `music_scene_clear` | `09 - Scene Clear Theme 1.vgm` | declarado, sin enganchar todavia |

**`music_scene_clear` son 4s SIN punto de loop**: cuando se use, hay que llamar
`XGM2_setLoopNumber(0)` ANTES del play o el driver lo repite (la misma trampa
de `music_ending` que ya esta documentada junto a `MUSIC_ENDING_LEN`).

### Cuando arranca el tema del jefe

La secuencia de introduccion de Rocksteady tiene 4 stages (`bossStage` en
`showScene12`):

| stage | que pasa | audio |
|---|---|---|
| 0 | pausa dramatica, capsula oculta | -- |
| 1 | la capsula emerge del piso + temblor | `XGM2_stop()` (corta April's Room) + `drill_sfx` |
| 2 | **se abre la puerta** | `capsule_door_sfx` |
| 3 | Rocksteady aparece en la puerta | `say_your_p_sfx` + **`music_boss`** |

El play va en el stage 3, o sea con la puerta YA abierta (el stage 2 la abre y
espera a que suene el wav de la puerta), como pidio Gustavo. Es `XGM2_setLoopNumber(-1)`
y despues el play -- nunca al reves: el driver latchea el numero de loops en el
instante del play. Loop INFINITO porque la pelea dura mucho mas que los 32,5s
del tema.

**No hace falta nada mas para que se mantenga toda la pelea**: despues del
stage 3 no hay ningun otro XGM2 hasta `music_ending`, que lo pisa recien cuando
el jefe ya murio y arranca la cutscene de Shredder. El `XGM2_stop()` del corte
de respaldo de `MUSIC_ENDING_LEN` vive dentro del bloque `if (cutScene > 0)`,
asi que no toca la pelea.

### Rocksteady: HP duplicado

`ROCKSTEADY_HP` 62 -> **124** (la pelea se sentia corta). Un golpe normal saca
1 barra y el especial 3, asi que son ~124 golpes sueltos o ~41 combos B-B-B.

Dos constantes mas que habia que mover con el HP, porque estaban en valores
ABSOLUTOS y quedaban descalibradas al duplicarlo:

- **`ROCKSTEADY_KD_MAX` 4 -> 8.** La fase 2 entra por mitad de HP O por
  knock-downs, lo que pase primero, y el jefe cae cada `ROCKSTEADY_KD_INTERVAL`
  (10) golpes. Con el tope en 4 la fase 2 llegaba a los 40 golpes: fase 1 corta
  contra una fase 2 de 84. Con 8, el tope de caidas queda en 80 golpes, por
  encima de los 62 de la mitad del HP, asi que vuelve a mandar el HP y las dos
  fases duran lo mismo (62 y 62), igual que antes del cambio.
- **`ROCKSTEADY_FLASH_HP` / `_CRIT_HP`** pasan de 20/10 fijos a
  `ROCKSTEADY_HP / 3` y `ROCKSTEADY_HP / 6`. Son los umbrales del parpadeo de
  paleta que avisa "poca vida": con valores fijos pasaban de avisar al 32% y al
  16% a avisar al 16% y al 8%, o sea casi encima de la muerte. En relativo dan
  exactamente los mismos porcentajes de siempre.

### Validado en emulador, con audio

Compilado con SGDK v2.11 y corrido en mednafen headless grabando la salida de
audio (`-soundrecord`), midiendo el RMS segundo a segundo de la misma partida
con y sin el cambio:

```
 t    CON music_boss        SIN music_boss
 1-7s   ~1900  musica         ~1900  musica      <- April's Room
 8-11s   ~650  solo drill_sfx ~1900  musica      <- stage 1: XGM2_stop + taladro
12-36s  ~1800  MUSICA         ~312   casi nada   <- stage 3 en adelante: la pelea
```

Promedio de los 23s de pelea: **1836 con el tema, 312 sin el** (y varios
segundos en 0 absoluto, solo SFX sueltos). O sea: el tema arranca en el momento
correcto y no se corta.

> Nota de herramienta: la sesion de nube ya puede correr y ESCUCHAR la ROM.
> `mednafen` + `Xvfb` + `xdotool` (F9 = screenshot, W/A/S/D = d-pad, Enter =
> START) y `-soundrecord salida.wav` con `SDL_AUDIODRIVER=dummy`. Ver
> `claude/scene2-calle.md` para la receta completa.

### 13/09 (cont.) — un segundo de aire entre el tema del jefe y el de Shredder

Con `music_boss` sonando toda la pelea quedó a la vista algo que antes no se
notaba (porque durante la pelea no sonaba nada): el `playMusicVol(music_ending)`
del `cutScene == 1` PISABA la música del jefe en seco, en el mismo frame en que
aparecía Shredder.

Ahora el `case 1` de la cutscene tiene tres pasos en vez de uno:

1. primer frame: `XGM2_stop()` — se corta el tema del jefe;
2. `CUT_SILENCE_FRAMES` (60 NTSC / 50 PAL = 1 segundo justo) con la escena
   quieta: el jefe ya desapareció y Shredder todavía no se creó;
3. recién ahí entra Shredder (sprite + PAL3) con `music_ending`.

El `cutTimer` ya existía y hacía de pausa dramática de 2 frames; pasa a contar
el segundo de silencio, así que no hizo falta renumerar ningún `cutScene`.

El corte de respaldo de `MUSIC_ENDING_LEN` que corre después del switch no
molesta durante el silencio: con el driver parado `XGM2_isPlaying()` da FALSE.

**Medido en el emulador** (RMS por frame NTSC de la grabación de audio):
silencio de **59 frames = 0,98 s** entre el último sonido del tema del jefe y
el primero del de Shredder.

## 13 de septiembre de 2026 (cont. 2) — El salto: 2 tiles más alto y caída sin acelerar

Dos cambios en la física del salto (`res/player.h` / `res/player.c`), a pedido
de Gustavo.

### 1. El apex sube 16px clavados

La altura del salto NO se puede pedir de a cualquier número: la gravedad es
entera (1 px/frame²), así que el apex es la suma `1+2+...+FORCE` y va saltando
de a escalones grandes — FORCE 13 da 91 px, 14 da 105, 15 da 120. Para que
fueran 2 tiles JUSTOS sobre los 91 de antes se usa **FORCE 14 + un empujón
suelto de `PLAYER_JUMP_BOOST` (2 px) al arrancar**: 2 + 105 = **107 = 91 + 16**.

### 2. Sin patada, la caída ya no acelera

La caída pasa a ser de **velocidad constante** (`PLAYER_FALL_SPEED`, 6 px/frame)
en vez de acelerada por `GRAVITY`. El descenso queda parejo y da tiempo a
reposicionarse en el aire, que es para lo que sirve el salto en un beat'em up.

**La subida no cambia** (sigue desacelerando con `GRAVITY`, que es lo que se
ve natural) y **la patada en el aire tampoco**: si se patea, la caída vuelve a
ser acelerada. O sea que patear "pesa" y te tira al piso más rápido —
justamente la diferencia que Gustavo quería.

El `if` del apex quedó con tres ramas en vez de dos: hang en el ápice / caída
uniforme sin patada / gravedad (subida y caída con patada).

### Medido en el emulador, no estimado

Se compiló una ROM de test que cuenta el `jumpZ` máximo y los frames que dura
cada salto, y lo dibuja en pantalla con la fuente del HUD:

| | apex | duración |
|---|---|---|
| antes | 91 px | 31 frames |
| ahora, sin patada | **107 px** | 37 frames |
| ahora, con patada | 107 px | **34 frames** |

107 − 91 = **16 px = 2 tiles exactos**, y los 34 frames con patada contra 37
sin ella confirman que la patada sigue acelerando la caída.

(Al medir la altura contando píxeles verdes en pantalla daba ±5 px de ruido:
en el ápice el sprite recorre el loop de frames de `ANIM_JUMP` y cada frame
tiene el contenido a distinta altura dentro de la celda de 104x104. Por eso la
medición final se hizo sobre el valor real de `jumpZ`, no sobre la imagen.)

### Efecto lateral conocido

`PLAYER_JUMPKICK_EXTRA_Q` (el extra de desplazamiento en X de la patada FUERTE)
estaba calibrado en 9/16 px por frame para dar ~16 px sobre un vuelo de ~28
frames. Con el vuelo ahora en ~34 frames el extra real pasa a ~19 px. Se dejó
sin tocar: 3 px de diferencia no se notan y no valía la pena cambiarle el feel
a la patada sin que lo pidiera.

## 13 de septiembre de 2026 (cont. 3) — Hitbox de los ataques medido sobre el ARTE

Gustavo: "la patada conecta mucho antes de tocar a los foot soldiers". Eran dos
problemas encadenados, los dos por el mismo motivo: el hitbox no miraba el arte.

### Problema 1 — el alcance era una constante, fija durante todo el swing

`PLAYER_ATK_REACH_*` (56 Leo, 40 Mike, 60 Don, 38 Raph) valía desde el primer
frame del ataque. Pero el arma solo está extendida en uno o dos frames: en el
frame 0 de `ATTACK_1` de Leo la katana está recogida y el arte llega a **6 px**
del centro, mientras el hitbox ya valía 56. El golpe conectaba ~50 px antes de
que los sprites se tocaran.

### Problema 2 — la ALTURA no se miraba nunca

Peor en la patada en salto: conectaba igual con la tortuga por encima de la
cabeza del soldier. Y encima, el píxel más adelantado de ese frame **no es el
pie** (30 px) sino la katana que cuelga hacia abajo (47 px), así que medir "el
borde derecho del frame" a secas habría estirado el hitbox en vez de achicarlo.

### La solución: tabla de opacidad por FRANJA

`tools/gen_player_hitbox.py` mide, para cada personaje / animación de ataque /
frame / **franja horizontal de 8 px**, hasta dónde llega el píxel opaco más a
la derecha (offset desde el centro de la celda de 104x104). Genera
`src/player_hitbox.c/.h`: 6 animaciones x 12 frames x 13 franjas x 4 tortugas.

En runtime, `attackReachNow()` cruza esas franjas con la banda de altura que
ocupa el cuerpo del enemigo, **partiendo del tope del frame tal como se dibuja**
(`p->y - PLAYER_FOOT_OFFSET - p->jumpZ`). Por eso saltar sube las franjas y una
patada en el aire deja de tocar al enemigo que quedó abajo. Si ninguna franja
del jugador cae dentro del cuerpo del objetivo, no hay golpe.

El arte de las 4 sheets mira siempre a la derecha y el motor espeja el sprite,
así que el mismo número sirve para los dos lados.

Los objetivos PUNTUALES (shurikens, balas del jefe) pasan `targetBodyH = 0` y
usan el máximo del frame: ahí no hay cuerpo con el que cruzar franjas.

Se agregó el alto real del cuerpo de cada enemigo, medido con el mismo script:
`ENEMY_BODY_H_PURPLE` 60, `ENEMY_BODY_H_ORANGE` 58, `ROCKSTEADY_BODY_H` 64.

`PLAYER_ATK_SLACK` (0) es la única perilla que queda: px de gracia sobre el
borde del arte. Si al jugarlo se siente demasiado exigente, subirlo de a 2.

### Medido en el emulador, contra un objetivo sintético

Depender de que hubiera un foot soldier vivo hacía el test irreproducible (en
dos corridas el soldier ya estaba muerto y no conectaba nada). La ROM de test
barre un blanco IMAGINARIO (medio ancho 16, alto 60, misma lane) buscando la
separación máxima de centros que todavía conecta, y anota el `jumpZ` más alto
al que se logró conectar:

| | alcance máx | altura máx a la que conecta |
|---|---|---|
| patada en salto, antes | 44 px | **107 px (el ápex del salto)** |
| patada en salto, ahora | 46 px | **50 px** |
| combo de pie, ahora | 68 px | 0 (en el piso) |

O sea: la patada en salto ya no conecta desde cualquier altura — por encima de
~50 px el pie no llega al cuerpo del soldier. El límite teórico calculado a
mano sobre la tabla daba 51, y la ROM dio 50.

El combo de pie sigue llegando a 68 px (52 del arte de la katana extendida + 16
del cuerpo del soldier), que es contacto real de píxeles; lo que cambió es que
antes conectaba a 72 px **en cualquier frame del swing**, con la katana
guardada incluida.

## 13 de septiembre de 2026 (cont. 4) — La diagonal del arcade, foot soldiers y el cierre del nivel 2-1

### 1. El cuadro negro: la camara del arcade baja en DIAGONAL, no en L

Gustavo trajo **16 capturas del arcade original**. Cada una se localizo dentro
del PNG del nivel (minimos cuadrados sobre el fondo, ignorando el HUD y los
sprites); los 7 matches limpios caen sobre una **recta**:

```
camX = 0,803 * camY + 1289        ->  camX = (camY * 103 >> 7) + 1289
```

O sea que el arcade no hace un codo: se corre a la derecha 0,8 px por cada px
que baja. La version anterior clavaba camX en 1536 durante casi todo el
descenso, y ahi el arte solo llega a x=1735 mientras el viewport pedia hasta
1855 — **ese era el cuadro negro**.

### 2. Al rip le faltaba un pedazo de calle

Aun con la trayectoria correcta quedaba un hueco: con el viewport a camY
144..216 faltaban hasta **4800 px (6,7% de la pantalla)** abajo a la izquierda
del codo, hiciera lo que hiciera la camara. Es calle que el arcade SI dibuja y
el rip recorto.

Se rellena **en memoria, dentro del generador** (el PNG de Gustavo no se toca)
copiando en diagonal: la calle baja a 45 grados exactos, asi que el pixel
(x, y) es equivalente al (x+192, y+192). Quedo sin costura.

### 3. El corredor se calcula por AREA, no fila por fila

Antes `lo`/`hi` salian del min/max de x por fila: bastaba UNA fila de pixeles
para forzar toda la columna, y en el codo el resultado era contradictorio
(lo > hi). Ahora se arma una **imagen integral** de la mascara de opacidad y,
para cada camY, se busca el tramo contiguo de camX con **cero** pixeles vacios
que contenga a la recta del arcade.

Ademas camY tiene **freno propio**: no puede adelantarse a camX. El corredor se
estrecha al bajar y camX solo lo sigue a CAM_MAX_SPEED_X por frame; sin el
freno, durante esos frames el viewport quedaba a la izquierda del arte.

**Medido**: recorriendo el nivel entero, el maximo de pixeles negros en el area
de juego es **584 px (1%)**, y son las ventanas y sombras del propio arte. El
unico frame con mas (8421, 13,9%) es el del final, donde el auto quemado y las
puertas del fondo son negros de verdad.

### 4. Foot soldiers al azar (provisorio)

Sin oleadas guionadas: cada `LVL21_SPAWN_EVERY` (220) px de avance de camara
entra un soldier por un costado, a una profundidad sorteada con un LFSR de 16
bits sobre la calle **a la altura del jugador** (en la diagonal el poligono se
corre con X, y sorteando sobre la columna de entrada el soldier caia fuera).

El tope simultaneo lo fija la VRAM, no el diseno: con `SPR_initEx(616)` entran
2 tortugas (169 tiles c/u) + HUD (52 c/u) = 442, y sobran 174 para **2 soldiers
morados** (80 c/u) en 2 jugadores, **3** en 1 jugador. Para que eso entrara hubo
que bajar `RING_TILES` de 880 a **800** y regenerar el fondo (el generador
valida que el ring siga alcanzando: pico 790 / 800).

`enemy.h/.c` se generalizaron igual que se habia hecho con `Player`: la franja
de profundidad, la pared diagonal del final del 1-1 y el ancho del nivel pasaron
de constantes globales a campos del `Enemy`, con `setEnemyBounds()`.
`initEnemySpawn()` los deja en los del nivel 1, asi que ese nivel no cambia.

### 5. Cierre del nivel

Al llegar al final: **la imagen queda congelada** (no se actualiza nada, solo
`SYS_doVBlankProcess` para que sigan el VDP y el driver de audio) y suena
`music_scene_clear`, el VGM que quedaba sin usar. Es de ~4s SIN punto de loop,
asi que va con `XGM2_setLoopNumber(0)` ANTES del play. Despues de
`LVL21_CLEAR_SECS` (5) segundos: `SCENE_GAME_OVER`, y `showGameOver()` ya
devolvia `SCENE_SEGA`, o sea que vuelve al logo de Sega.

### 6. El bug que costo encontrar: desbordamiento de stack

Con los enemigos agregados, el nivel se **colgaba en el primer frame**: imagen
clavada, cero avance. No era la logica de enemigos (desactivando el bloque
andaba) sino el `Enemy enemies[MAX_ENEMIES]` **en el stack**: son ~1KB, y esta
funcion ya tiene dos `Player` y dos `HudPlayer` encima. Declararlo `static` lo
arreglo. Vale como regla para el resto del proyecto: los arrays grandes de
escena van `static`, no en la pila.

**Validado en emulador**: recorrido completo de punta a punta con capturas y
grabacion de audio — sin huecos negros, con soldiers apareciendo, y la
secuencia final congelado -> jingle -> GAME OVER -> logo de Sega.

## 13 de septiembre de 2026 (cont. 5) — El voice over de Rocksteady, y todos los textos en inglés

### 1. Por qué no se escuchaba "SAY YOUR PRAYERS!"

Dos causas sumadas, no una.

**La primera está en el WAV.** Midiendo los 14 voice overs de `res/audio/`, el
de Rocksteady es el único que está grabado bajo:

| archivo | pico | RMS |
|---|---|---|
| `say_your_p.wav` | **41,4 %** | **7,4 %** |
| `hang_on_april.wav` | 100,0 % | 23,8 % |
| `shredder_laugh.wav` | 99,2 % | 24,3 % |

O sea ~3x más bajo que el resto. Se normalizó con ganancia x2,38 (pico 41,4 →
98,4 %, RMS 7,4 → 17,7 %, sin clipear). El archivo original quedó guardado como
`res/audio/say_your_p_orig.wav`.

**La segunda es de mezcla, y la introduje yo el 13/09**: `music_boss` arranca en
el stage 3 del jefe, que es EXACTAMENTE el mismo tick en que se dispara el wav.
El PCM va en CH2 con prioridad 15 y le gana al PCM de la música, pero los
canales FM del tema siguen sonando por debajo y se lo comen igual.

### 2. Ducking

El tema entra a `VOL_MUSIC_BOSS_DUCK` (20 en vez de 90) y vuelve al volumen
normal recién cuando el wav terminó, con una rampa para que no se note el salto:

```
#define VOL_MUSIC_BOSS_DUCK 20
#define BOSS_TAUNT_DUCK_F  110   // el wav dura 1,76s = ~106 frames NTSC
#define BOSS_TAUNT_RAMP_F   40
```

110 + 40 = 150 < 170, que es lo que dura el stage 3 completo, así que la pelea
arranca a volumen pleno. La rampa se hace a mano con `XGM2_setFMVolume` y **no**
con `XGM2_fadeTo`: el fade del driver mueve el volumen real pero NO actualiza su
`fmVol` interno, así que el próximo `fadeTo` arrancaría desde el valor viejo.

Red de seguridad: si el jefe muere durante el taunt se fuerza `bossStage = 99` y
la rampa no corre nunca, así que ahí se restaura el volumen a mano.

### 3. Medido en emulador

Dos ROMs de debug que entran directo a la pelea (`SCENE_1_2` + `phase = 1`), una
con el arreglo y otra de control con el WAV viejo y sin ducking, grabando el
audio con mednafen. Las dos corridas quedan frame a frame alineadas:

| | música durante el taunt (RMS) | voice over (RMS pico) | relación |
|---|---|---|---|
| antes | ~2000 | ~550 | **−11 dB** (tapado) |
| ahora | ~300 | ~1640 | **+14 dB** (adelante) |

Se ve también la rampa: a los 8,45s el nivel arranca en 387 y sube parejo hasta
2043 a los 9,0s, justo donde la cuenta decía que iba a terminar.

### 4. Soundtest: las dos pistas nuevas

`soundTracks[]` pasa de 4 a 6 entradas con `FIGHT!` (`music_boss`) y
`SCENE CLEAR` (`music_scene_clear`).

Hubo que arreglar el campo antes de que entraran: el nombre se cortaba a 10
caracteres y el `VDP_clearText` limpiaba 10 columnas sobre un campo de hasta 14,
así que `CHARACTER PROFILES` se veía como `CHARACTER ` y quedaban letras
colgando al cambiar de pista. Ahora el soundtest tiene columna propia
(`OPT_SND_COL` 22, separada de la de LIVES) y 11 caracteres de nombre:
22 + `"< "` + 11 + `" >"` = 37, y el ON/OFF ocupa 37..39. **No queda una sola
columna libre**: una pista con nombre más largo hay que acortarla, no ampliar el
campo. Por eso `CHARACTER PROFILES` → `PROFILES`, `CHOOSE YOUR TURTLE` →
`CHAR SELECT` y `APRIL'S ROOM` → `APRILS ROOM`.

Además el soundtest ahora hace `XGM2_setLoopNumber(-1)` ANTES de cada play (la
regla de siempre): antes se quedaba con el loop que hubiera dejado la escena
anterior.

### 5. Todos los textos en inglés

Para mantener una sola línea idiomática, como el resto del juego, que imita al
arcade:

| antes | ahora |
|---|---|
| `VIDAS` | `LIVES` |
| `SALIR` | `EXIT` |
| `OPCIONES` | `OPTIONS` |
| `1 TORTUGA` / `2 TORTUGAS` | `1 TURTLE` / `2 TURTLES` |

Los identificadores del código (`OPT_ROW_VIDAS`, `vidasIniciales`,
`personajeSeleccionado`) siguen en castellano; sólo cambian los textos en
pantalla.

**Validado en emulador**: capturas de la pantalla de players y de las 6 pistas
del soundtest (la más larga, `SCENE CLEAR`, entra sin pisar el `OFF`), y
`FIGHT!` + `SCENE CLEAR` sonando de verdad desde el menú.

## 13 de septiembre de 2026 (cont. 6) — Fondo nuevo del nivel 1 y el Foot Soldier BLANCO

### 1. `bg01_final.png`: entra, pero el nivel 1 queda con 5 tiles de aire

Mismo tamaño (1376x224) y **misma paleta exacta** que `bg01_completa.png`, así
que el cambio es una línea en `res/level1.res`. Lo que cambia es el costo:

| | tiles únicos (dedup + flips, como los cuenta rescomp) |
|---|---|
| `bg01_completa.png` | 487 |
| `bg01_final.png` | **524** |

`showScene11` reparte la VRAM de usuario de forma relativa al fondo, así que
+37 tiles empujan todo lo de arriba:

```
TILE_USER_INDEX 16 + fondo 524 + fuego 64 + barras HUD 8
                   + sparks 16 + spark ascensor 15 + sparks_2 40  = 683
area de sprites (TILE_FONT_INDEX 1440 - SPR_initEx 752)           = 688
                                                          margen  = +5
```

**Entra, pero el techo del fondo del nivel 1 son 529 tiles.** Pasado eso, el
fuego —que reescribe sus 64 tiles cada 8 frames por DMA— empieza a pisar el
área de sprites y la pantalla se corrompe **sin ningún error**: no hay assert
que avise. Queda anotado acá y en `res/level1.res`.

Verificado recorriendo el nivel en emulador: fondo, fuego, puertas, sparks,
HUD y sprites, todo limpio.

### 2. Foot Soldier BLANCO (espada larga)

Sheet de 832x1040 = grilla 8x10 de celdas de 104x104 (la misma del naranja).

**Paleta**: los índices 1..15 son IDÉNTICOS a los del naranja; sólo difería el
0, que es el transparente y no se dibuja. O sea que comparte PAL3 sin gastar
una línea nueva — que no la hay, las 4 están repartidas.

**La sombra roja**: el rip traía abajo de las botas un parche plano del piso
del arcade pintado con el índice 2 (219,36,0). El morado trae el mismo parche
pero en marrón y se disimula con la vereda; en blanco cantaba como un charco.
`tools/gen_foot_white.py` genera `foot_soldier_white_gen.png` (el original NO
se toca) repintándolo al índice 10 (146,109,146), que es lo más parecido al
marrón del morado que hay en PAL3 — misma R y G y casi la misma luminancia
(124 contra 116). **No lo detecta por color ni por una franja fija de Y**: el
parche no llega al borde de la celda (en el walk vive en y=99..102 y el arte
termina en 102), así que separa las manchas rojas CONECTADAS y repinta sólo
las que terminan a menos de 4px del píxel más bajo del frame. La faja y la
guarda de la espada son otras manchas y quedan intactas.

**Costo de VRAM**: 56 tiles de pico, exactamente lo mismo que el naranja —
rescomp optimiza frame por frame y el aire de la celda de 104x104 no se paga.

**Animaciones** (fila del sheet):

| | | |
|---|---|---|
| [0] idle | [1] walk (5f) | [2] walk up (8f) |
| [3] estocada LARGA (3f) | [4] corte medio (3f) | [5] corte medio, variante (3f) |
| [6] salto (5f) | [7] espadazo cayendo (2f) | [8] golpeado (2f) |
| [9] muerte (4f) | | |

**Alcances**, medidos sobre el arte (offset del píxel opaco más a la derecha
respecto del centro del frame): la estocada [3] llega a **+52** — el arma más
larga del juego, contra los 38 del directo del morado — y ése es el sentido
del enemigo: pega desde donde el morado no llega. [4] sale a +41. [5] mide
mucho menos (+14: es un corte DESCENDENTE y la hoja termina apuntando al
piso), pero Gustavo lo describió como "igual alcance que el [4]" y en juego
barre el mismo frente, así que se le dejó un valor intermedio (32) en vez del
medido.

**Ventanas de hitbox**: con 3 frames a 8 ticks el timer va 24→1, o sea frame 0
= 24..17, frame 1 = 16..9, frame 2 = 8..1. La estocada pega en el **frame 0**
(la espada ya está extendida); [4] y [5] pegan en el **frame 2** (los dos
primeros son la carga por encima de la cabeza).

**El salto llega a 107px, igual que las tortugas** — que era el pedido. Sale
de la misma cuenta que `PLAYER_JUMP_FORCE`/`BOOST`: la gravedad es entera y
frena 1px por frame, así que el apex es 1+2+...+14 = 105, más el empujón
suelto de 2. **Medido en emulador** (build de debug que dibuja el jumpZ máximo
en pantalla): **107**, clavado.

**IA**: el blanco NO flanquea ni agarra como el morado — es espadachín, encara
de frente y busca la distancia de la estocada. Pegado usa los dos cortes
medios encadenados; a media distancia la estocada larga; de lejos (90..190px)
salta encima y baja con la espada (anims 6→7, el hitbox se enciende recién en
la bajada: subiendo es un ovillo que gira y no tiene filo). Durante el cooldown
retrocede para recomponer la distancia en vez de quedar pegado.

**HP 6** contra los 4 del morado y del naranja: aparece recién antes de
Rocksteady y tiene el arma más larga, así que se lee como un escalón.

### 3. Dónde aparecen

- **Escena 1**: en la emboscada de los ascensores (oleada 2), el 2do morado
  —el que entraba con patada por la derecha— ahora es un blanco que entra
  **saltando** (`initEnemyWhiteJumpSpawn`, el arco de 107px sin hitbox: es una
  entrada, no un golpe). Quedan 2 morados por la izquierda + blanco y naranja
  por la derecha.
- **Nivel 1-2**: **oleada B nueva**. Después de los 2 morados de la oleada A
  entran **2 blancos saltando por la izquierda** (uno por lane, al fondo y al
  frente) y **1 naranja por la derecha**, con la cámara todavía bloqueada:
  es una emboscada, no se puede escapar hacia adelante. Recién al limpiarla se
  desbloquea la cámara y se puede avanzar hasta Rocksteady.

  Los dos blancos nacen en la **misma X**: `enemyMinX` no deja nacer más allá
  de `-w`, así que separarlos en X no servía de nada — se separan por lane.

  Esto **renumeró las fases** de `showScene12`: 0 = oleada A, 1 = oleada B,
  2 = sala libre, 3 = Rocksteady. Todos los `phase == 2` del jefe pasaron a
  `phase == 3`.

### 4. Refactor que hizo falta

`enemy.c` estaba escrito para DOS tipos: los helpers de animación eran
ternarios `(type == ORANGE) ? ... : ...`. Con un tercer tipo pasaron a `switch`
(`enemyAnimIdle/Walk/WalkUp/Kick/PunchFront/Uppercut/Explode/Hit`,
`enemyExplodeTime`, `enemyBodyH`, `enemyBodyHalfW`). `comboStepsFor` y
`comboLengthFor` ahora reciben también el TIPO, no sólo el ataque.

El motor de combos del morado se reusó tal cual para los cortes del blanco
(cada paso con su anim, su duración, su ventana y su alcance). El salto va por
fuera: necesita un arco vertical, así que `Enemy` sumó `jumpZ`/`jumpVel` con el
mismo criterio que el `jumpZ` del `Player` — la lane `y` NO cambia en el aire,
`jumpZ` es un offset puramente visual que se resta al dibujar, así que la
profundidad y el orden de dibujo siguen siendo los del piso.

**Validado en emulador**: capturas del nivel 1 con el fondo nuevo de punta a
punta, del blanco peleando y muriendo en el nivel 1, de la oleada B completa
(2 blancos + 1 naranja simultáneos, sin corrupción de sprites ni de paletas) y
del salto midiendo 107.

## 13 de septiembre de 2026 (cont. 7) — Tres arreglos: el blanco flotando, los derribos y el KO

### 1. El foot soldier blanco que quedaba flotando

Reportado por Gustavo: "uno salta y queda desfasado del nivel, es como si su
piso estuviera a la altura de la cabeza de April". Reproducido en emulador
machacando el golpe mientras entra la oleada B: uno de los dos blancos queda
dibujado ~107px por encima del piso, para siempre.

**Causa**: `jumpZ` sólo lo mueven DOS lugares — la entrada saltando
(`ENEMY_STATE_SPAWNING`) y el ataque de salto (`ATTACK` con
`attackType == ENEMY_ATTACK_JUMP`). Si al blanco le pegan EN EL AIRE,
`damageEnemy` lo pasa a `HURT` (o a `DEAD`), que son estados donde ningún
código toca el arco: el offset queda congelado en el valor que tuviera —hasta
107— y como el sprite se dibuja en `y - footOffset - jumpZ`, se queda flotando
a esa altura. 107px es justo la altura de la cabeza de April: de ahí la
descripción.

**Arreglo, en dos capas**:

1. `damageEnemy` baja el enemigo al piso (`jumpZ = jumpVel = 0`). Un golpe en
   el aire lo tira, que además es lo que uno espera.
2. Red de seguridad al principio de `updateEnemy`: si `jumpZ != 0` y el estado
   NO es uno de los dos que son dueños del arco, se fuerza a 0. Así ninguna
   ruta futura —un cambio de estado desde la escena, una muerte, lo que sea—
   puede volver a dejar un enemigo despegado del piso.

**Validado con un A/B**: misma secuencia de golpes sobre la build vieja y la
nueva. En la vieja se ve el blanco flotando; en la nueva los tres enemigos
quedan con los pies en el piso.

### 2. Los derribos (anims 13 y 16) ahora se desplazan

Las dos animaciones de derribo son golpes potentes que dan por sentado que el
personaje VIAJA, pero el arte no lleva ese avance adentro: midiendo el centro
del cuerpo frame a frame en las 4 sheets, el dibujo oscila ±20px y **no
progresa**. O sea que el desplazamiento lo tiene que poner el motor.

Además había un detalle: **la anim 13 no se usaba en ninguna parte**. La
secuencia de derribo siempre iba por la cadena de espaldas (15 → 16), viniera
el golpe de donde viniera. Ahora se elige por lado, como corresponde:

| | cadena |
|---|---|
| la tumban DE FRENTE | **13** (sale despedida hacia atrás) → **14** (se levanta) |
| la tumban DE ESPALDAS | **15** (trastabilla) → **16** (rueda) → **17** (se levanta) |

El arrastre DECAE en vez de ser constante: arranca en `PLAYER_KD_SLIDE_SPEED`
(4 px/frame) y baja 1 cada `PLAYER_KD_SLIDE_DECAY` (5) frames hasta frenar, y
se corta al tocar el piso. Frenar de a poco se lee como inercia; un arrastre
constante que corta de golpe se nota como un tirón.

**Medido en emulador** con una build que dibuja anim, frame y X reales:

```
de frente:   A00 F0 X095 -> A13 F0..F5, X095 -> X039   (56 px a la izquierda)
de espaldas: A00 F0 X039 -> A15 F0..F2 -> A16 F0..F8, X039 -> X095 (56 px a la derecha)
             -> A17 (se levanta) -> A00
```

En los dos casos viaja hacia donde la tiraron y frena al caer.

**Ojo**: hoy el único ataque que derriba es la ametralladora de Rocksteady
(`playerHitBarsKnockdown`, desde `rocksteady.c`). Todo el resto usa la
reacción liviana (anims 11/12/15). Si querés que algo más tumbe —la estocada
larga del blanco, o su espadazo cayendo, que serían candidatos naturales— es
cambiar la llamada.

### 3. La anim de perder una vida corre sus 4 frames

`ANIM_KO` (fila 20) son CUATRO frames: la tortuga tirada con las estrellitas
girando. `playerEnterKO` hacía `SPR_setAutoAnimation(FALSE)` y la clavaba en el
frame 0, así que las estrellas no se movían. Ahora corre en **loop** mientras
dura `koTimer` — es una animación de espera, no una que termina.

**Medido en emulador**, leyendo `animInd`/`frameInd` reales del sprite: durante
el KO muestra `A20` y el frame cicla `F00 F01 F02 F03` sin parar. Antes se
quedaba en `F00`.

El fallback para sheets sin `ANIM_KO` (último frame de la caída de espaldas,
congelado) queda como estaba: ahí no hay nada que animar.

### Nota de método

Esta tanda se verificó con un truco que conviene repetir: una build de debug
que dibuja con `VDP_drawText` el `animInd`/`frameInd` del sprite y la X del
jugador en la fila 25. Mirar capturas a ojo no alcanza para decidir si una
animación "corre" o está clavada —y menos con el fuego animándose de fondo—;
leer el índice real del motor sí. Mismo criterio que el jumpZ del salto.

## 13 de septiembre de 2026 (cont. 8) — Rocksteady: balas nuevas, sin flash y IA rehecha

### 1. Sprite de balas con tres poses

`boss_bullet-new.png` son 48x16 = **tres frames de 16x16 en una fila**:
[0] tiro horizontal · [1] tiro hacia arriba (diagonal) · [2] impacto.

Va declarado con `time 0` (SIN auto-animación): el frame lo elige el código
con `SPR_setAnimAndFrame`, porque las tres poses no son una secuencia sino
tres estados distintos de la misma bala. Con `time > 0` se alternarían solas.

La paleta ya venía indexada sobre la de Rocksteady (verificado índice por
índice: los 16 colores coinciden), así que no hace falta una línea nueva.

**El tiro hacia arriba obligó a arreglar un modelo mal planteado.** Antes la
bala subía haciendo `y += dy` con `dy` negativo — pero en este motor **`y` es
PROFUNDIDAD (la lane), no altura**: subirla mandaba la bala al fondo de la
sala, y como el dibujo también depende de `y` daba la ilusión de que subía. El
efecto colateral es que el chequeo de impacto comparaba la lane de la bala con
la del jugador, así que el tiro "hacia arriba" no podía pegarle nunca a una
tortuga saltando (y sí a una parada, si la lane coincidía).

Ahora la bala tiene su propia `z` — **misma idea que el `jumpZ` del jugador**:
la lane no cambia en vuelo y `z` es un desplazamiento puramente visual que se
resta al dibujar. El impacto compara `z` contra el `jumpZ` del jugador
(`getPlayerJumpZ`, nuevo getter), así que el tiro recto pega a la tortuga en el
piso y el tiro hacia arriba pega a la que está en el aire, que es lo que uno
espera mirando la pantalla.

Al impactar la bala **no se borra en el acto**: pasa al frame [2] y se queda
quieta ahí `ROCKSTEADY_BULLET_HIT_FRAMES` (16) frames.

### 2. Fuera el flash blanco

`rocksteadyFlashOn/Off` reescribía los índices 2..15 de PAL3 a blanco puro
durante 8 frames en **cada** golpe que conectaba. Con `ROCKSTEADY_HP` en 124
eran ~124 destellos por pelea. Se eliminó entero (funciones, `flashTimer` y la
cuenta regresiva en el update).

**Ojo, no confundir**: el parpadeo por **HP bajo** sigue y no se tocó. Es otro
efecto, vive en `scenes.c` (`bossPal`/`flashPal`), alterna la paleta normal con
una "quemada" y es un aviso de vida crítica, no una reacción al golpe.

### 3. IA rehecha: ya no hay progresión de fases

Antes: fase 1 sin arma → al perder la mitad del HP (o a los 8 knock-downs)
sacaba el arma y **se quedaba así hasta el final**. Ahora **alterna**:

| | |
|---|---|
| cada **3 ataques completados** | guarda o saca el arma (anim [5]) |
| **siempre** | busca el eje Y del jugador — también en IDLE, no sólo caminando |
| **con arma** | tiro horizontal si está alineado en Y; **tiro hacia arriba si el jugador está saltando** |
| **sin arma y lejos** | embestida |
| melee | patada, sólo como contraataque (sin cambios) |

Se cuentan **ataques y no tiempo** a propósito: si el jugador se esconde el
jefe no cambia de modo solo, el ritmo lo marca la pelea. El cambio de `armed`
ocurre al TERMINAR la animación de manipular el arma, no al empezarla, así no
se lo ve disparando antes de sacarla. La sheet tiene una sola anim de "draw",
que se usa para las dos direcciones.

El knock-down cada 10 golpes ahora sólo pasa **sin arma**: la anim de caída [4]
lo dibuja desarmado y con el arma en la mano el arma desaparecería de golpe.

**La embestida golpea por contacto real**: antes usaba un radio fijo de 56px,
que pegaba bastante antes de que los sprites se tocaran. Ahora es solape de
cuerpos (`ROCKSTEADY_BODY_HALF_W` + `PLAYER_BODY_HALF_W` = 42).

**Se quitaron** (colgaban de la fase 2 y de su sistema de "anger", que ya no
existe): la retirada al fondo con ráfagas, la carga múltiple desde la esquina y
el +1 de velocidad por enojo. Decisión de Gustavo.

### 4. Verificado en emulador

Con una build de debug que dibuja el estado vivo del jefe en la fila 25
(`W` = armado, `S` = estado, `N` = ataques completados, `H` = HP):

```
W0 S03 N2 -> W0 S02 N3 -> W0 S08 N0 -> W1 S02 N0 -> W1 S10 N0 -> W1 S02 N1
-> ... -> W1 S02 N3 -> W1 S08 N0 -> W0 S02 N0
```

o sea: 3 ataques sin arma → ARMS_INTRO → 3 ráfagas con arma → ARMS_INTRO →
sin arma otra vez. La alternancia funciona.

Otra build mostró `B184 P182`: el jefe se planta a 2px de la lane del jugador,
o sea que el alineado en Y anda.

Los tres frames de la bala se vieron en pantalla: el horizontal saliendo del
cañón, el diagonal subiendo (con una build que fuerza el tiro hacia arriba), y
el de impacto (con una build que fuerza esa pose en todas las balas). Un
contador de impactos confirmó que el camino de colisión corre: 5 impactos
registrados en una corrida, con la vida del jugador bajando de 10 a 7.

### Pendiente de tu ojo

El balance. `ROCKSTEADY_HP` sigue en 124 y ahora la pelea es más pareja durante
toda su duración (antes la segunda mitad era siempre a los tiros). Puede que
haya que recalibrar el HP o los 3 ataques por tanda cuando lo juegues.

## 13 de septiembre de 2026 (cont. 9) — Rocksteady: pose de disparo y caminata en Y

Dos cosas que Gustavo vio jugando la build anterior.

### 1. La pose de disparo no coincidía con la bala

La anim [9] son 8 frames, pero **no son una secuencia sola**: son DOS poses de
dos frames cada una con sus frames de retroceso en el medio. Medido sobre el
arte:

| frames | pose |
|---|---|
| **[0][1]** | horizontal CON fogonazo |
| [2][3] | horizontal, arma retrocedida |
| [4][5] | arma arriba, sin fogonazo |
| **[6][7]** | arma arriba CON fogonazo |

El código reproducía la fila ENTERA (o sea, pasaba por las dos poses) y encima
**cada bala decidía su dirección por separado al salir**, mirando si el jugador
estaba saltando en ese instante. De ahí lo que reportó Gustavo: muy seguido se
lo veía apuntando arriba mientras tiraba recto.

Ahora la dirección se decide **UNA vez al abrir fuego** (`r->shotUp`) y vale
para toda la ráfaga — pose y balas cuentan lo mismo — y el estado SHOOT recorre
sólo el par que corresponde: dos frames por bala, la bala sale en el par
(el del fogonazo).

**No hizo falta partir la fila en dos animaciones del sheet**, que era la
alternativa que ofrecía Gustavo: el estado SHOOT ya manejaba los frames a mano
con `SPR_setFrame`, así que alcanza con arrancar en la base correcta
(`ROCKSTEADY_SHOOT_FR_H` 0 / `ROCKSTEADY_SHOOT_FR_UP` 6). Partirla habría
obligado a re-exportar la sheet y a correr todos los índices de animación
posteriores al 9, tocando más código para nada.

### 2. No caminaba al moverse en Y

El IDLE nuevo (el que alinea la lane del jugador aunque el jefe esté "quieto")
movía la Y pero dejaba puesta la pose de IDLE: el jefe se deslizaba de costado
sin mover las piernas. Ahora el IDLE mira si efectivamente se movió este frame
y elige `ROCKSTEADY_ANIM_WALK` (o `WALK_ARMS` con el arma) mientras se mueve, y
vuelve al IDLE cuando llega.

### Verificado en emulador

Build de debug que dibuja `U` (shotUp), `A`/`F` (animInd/frameInd reales del
sprite) y `S` (estado):

```
tiro recto:   U0 A09 F0 S10 · U0 A09 F1 S10     -> SOLO frames 0 y 1
tiro arriba:  U1 A09 F6 S10 · U1 A09 F7 S10     -> SOLO frames 6 y 7
alineando Y:  U1 A01 F1 S02 · U1 A01 F3 S02     -> anim 1 (WALK) en estado IDLE
quieto:       U1 A00 F0 S02                     -> vuelve a IDLE al llegar
```

## 13 de septiembre de 2026 (cont. 10) — Las balas salen de la boca del cañón

Las balas nacían a una altura fija — 40px bajo el tope del frame del jefe —
que caía a la altura de la BOCA de Rocksteady, no del arma. Y en X salían a
`dir * 22` del centro, un número puesto a ojo que además era **asimétrico**:
como el offset se aplicaba a la esquina superior izquierda del sprite de 16px
y no a su centro, mirando a la izquierda la bala salía 16px más adentro que
mirando a la derecha.

### Dónde está la boca, medido

Buscando la mancha de color 4/11 (el fogonazo) más alejada del cuerpo en cada
pose de la anim [9], en coordenadas de la celda de 104x104:

| pose | fogonazo en la celda | offset X (col − 52) | altura Z (96 − fila) |
|---|---|---|---|
| frame 0, horizontal | (92, 59) | **+40** | **37** |
| frame 6, hacia arriba | (67, 17) | **+15** | **79** |

(96 es `ROCKSTEADY_FOOT_OFFSET`, o sea dónde caen los pies dentro de la celda.)

### El modelo de altura, ahora físico

Aproveché para arreglar la semántica de la `z` de la bala. Antes era "altura
extra sobre la línea del disparo" y arrancaba en 0; ahora es la **altura REAL
sobre el piso**, y arranca en la altura de la boca del cañón. Con eso:

- el dibujo es directo: centro en `lane - z`, o sea esquina en `lane - z - 8`;
- el impacto compara la altura de la bala contra la del **torso** del jugador
  (`jumpZ + ROCKSTEADY_BULLET_TARGET_Z`, 30px sobre sus pies) con 24 de
  tolerancia.

Y eso hace que las dos balas se repartan el trabajo solas, sin casos especiales:

| | jugador parado (torso 30) | jugador en el ápice (torso 137) |
|---|---|---|
| tiro recto (z 37) | \|30−37\| = 7 → **pega** | \|137−37\| = 100 → pasa |
| tiro arriba (z 79 y subiendo) | \|30−79\| = 49 → pasa | sube 3px/frame, a los ~19 frames está a 137 → **pega** |

El spawn ahora recibe el CENTRO de la boca y él convierte a esquina, así que el
flip ya no descentra nada.

**Verificado en emulador**: capturas del tiro horizontal saliendo pegado al
fogonazo del cañón (antes salía ~11px más arriba, a la altura de la boca) y del
tiro hacia arriba saliendo de la punta del arma levantada y siguiendo su línea.
Y una corrida con el jefe siempre armado para confirmar que el cambio de altura
no rompió la colisión: la barra de vida baja parejo y las vidas van x3 → x1.

---

## 13 de septiembre de 2026 (cont. 11) — Alineación del jefe, el láser que daba la vuelta, el robot que huye y la vida que se guardaba

Cuatro cosas de esta tanda: el sprite de Rocksteady dibujado 8px más abajo que
el del jugador, el láser del robot reapareciendo por el otro lado de la
pantalla, el robot demasiado fácil de acorralar, y la vida del jugador
recargándose al pasar de 1-1 a 1-2.

### 1. Rocksteady quedaba 8px más abajo que la tortuga

La causa: `ROCKSTEADY_FOOT_OFFSET` decía 96, pero midiendo el arte del jefe
dentro de su celda de 104x104 los pies llegan **hasta la fila 104**, o sea
hasta el borde de abajo de la celda. Las tortugas, en cambio, terminan en la
fila 96-98 de las suyas. Ese desfase de 8px era exactamente lo que se veía.

Corregí la constante y **recalculé todo lo derivado de ella**, que no es poco:

| constante | antes | ahora | de dónde sale |
|---|---|---|---|
| `ROCKSTEADY_FOOT_OFFSET` | 96 | **104** | fila de los pies en la celda |
| `ROCKSTEADY_BODY_H` | 64 | **70** | alto del torso para la colisión |
| `ROCKSTEADY_MUZZLE_H_Z` | 37 | **45** | 104 − 59 (fogonazo horizontal) |
| `ROCKSTEADY_MUZZLE_UP_Z` | 79 | **87** | 104 − 17 (fogonazo hacia arriba) |
| lane de spawn (`r->y`) | 148 | **156** | +8 para compensar: con el offset nuevo el sprite se dibuja 8px más arriba para la misma lane |

Los offsets X de la boca no cambian (dependen de la columna, no de la fila).

**Verificado en emulador** con un readout en pantalla: `pie tortuga y=178`,
`pie jefe y=179..182`, con lanes `B184 P182`. O sea 1-4px de diferencia con 2px
de diferencia de lane — dentro de lo que corresponde. Antes eran 8px fijos.

### 2. El láser cruzaba de vuelta por el otro lado

No era que fuera "muy largo": era la **X de sprites del VDP, que tiene 9 bits
con origen en +128**. Todo lo que se dibuja a una X de pantalla ≤ −193 o ≥ +512
se envuelve y **reaparece del otro lado**. El culling del láser estaba hecho
sobre coordenadas de MUNDO (`laserX > 1376`), que no tienen nada que ver con
dónde cae en pantalla cuando la cámara se movió.

Lo pasé a coordenadas de pantalla, que es lo único que importa para el wrap:

```c
s16 sx = r->laserX - r->cameraOffsetX;
if (sx + WHIP_SPRITE_W < -16 || sx > ROBOT_SCREEN_W + 16) {
    robotKillLaser(r);
    return;
}
```

**Medido**: con el arreglo, el mínimo de X de pantalla que alcanza el láser
antes de morir es **−118** y el máximo **+92**. La zona peligrosa empieza en
−193, así que quedan 75px de margen. No hace falta acortar el sprite.

### 3. El robot ahora se aleja después de que lo golpean

Antes, de `HURT` volvía directo a patrullar y era cuestión de pegarle sin
moverse. Agregué un estado `ROBOT_RETREAT` entre medio: al salir de `HURT`
elige el extremo de la patrulla **más lejano al jugador** y, a la vez, la lane
opuesta a la del jugador (arriba si el jugador está abajo y viceversa), y se va
para allá caminando. Si llega, o si se le acaba el timer (`ROBOT_RETREAT_MAX_FRAMES`,
120), entra en `TURN` y sigue su rutina normal. Sigue siendo golpeable mientras
huye (`robotCanBeHit` incluye `ROBOT_RETREAT`), así que no es un estado de
invulnerabilidad barata: es solamente que hay que perseguirlo.

**Verificado** con una build que le pega sola:
`R09 (HURT) Y180 X1255 → R10 (RETREAT) Y165 X1260 → Y147 X1227 → ... → R03 (TURN) Y153 X1104`.
Se movió 33px en Y y 150px en X antes de retomar la patrulla.

### 4. La vida ya no se recarga al entrar a lo de April

`initPlayer` siempre arrancaba con `PLAYER_MAX_HEALTH`, así que cada cambio de
escena era una cura gratis. Agregué una persistencia mínima, por slot de
jugador, en `res/player.c`:

```c
static s16 s_persistHealth[2] = { PLAYER_MAX_HEALTH, PLAYER_MAX_HEALTH };
// en initPlayer:
p->health = s_persistHealth[persistSlot(joyId)];
if (p->health <= 0 || p->health > PLAYER_MAX_HEALTH) p->health = PLAYER_MAX_HEALTH;
```

`playerPersistSave()` se llama al ganar la escena y `playerPersistReset()` en el
arranque de una partida nueva. La guarda del `<= 0 || >` es la que evita el caso
feo: si por lo que sea quedó guardado un 0, la escena siguiente no arranca con
el jugador muerto.

**Verificado en emulador** con una build que entra a 1-1 con 4 barras y mata al
robot al instante: al aparecer en el pasillo de April la barra mide 7px (2
barras, porque ya venía recibiendo golpes), no los 31px de la barra llena. Y de
paso confirmé que **perder una vida sí sigue recargando la barra entera**: la
secuencia de capturas da 2 → 1 → 0 barras (muere, vidas x3 → x2) y al reaparecer
la barra vuelve a medir 31px.

---

## 14 de septiembre de 2026 — Caídas más suaves y el látigo que ahora termina en la tortuga

Tres pedidos de Gustavo: el foot soldier blanco cae como una plomada cuando usa
su espadazo aéreo, las tortugas también con la patada en salto, y el cable del
robot queda desfasado al atrapar a alguien.

### 1. El blanco ahora planea al caer

La subida no se toca (el apex sigue clavado en 107px, el mismo de las tortugas).
Lo que cambia es la bajada: la gravedad se aplica **1 de cada
`WHITE_FALL_GRAV_DIV` frames** en vez de todos. Con 2, las velocidades de bajada
van 0,0,1,1,2,2,3,3… en lugar de 1,2,3,4…

Toda la física del salto quedó en una sola función, `whiteJumpStep()`, que usan
las dos ramas que lo movían por separado (la entrada saltando del spawn y el
ataque aéreo):

```c
static void whiteJumpStep(Enemy* e) {
    e->jumpZ += e->jumpVel;
    if (e->jumpVel > 0) {                     // subiendo: gravedad entera
        e->jumpVel -= WHITE_JUMP_GRAVITY;
        e->gravTick = 0;
    } else if (++e->gravTick >= WHITE_FALL_GRAV_DIV) {   // cayendo: 1 de cada N
        e->gravTick = 0;
        e->jumpVel -= WHITE_JUMP_GRAVITY;
    }
}
```

El avance en X también baja (`WHITE_FALL_SPEED_X` 2 contra los 3 de la subida)
para que el vuelo entero siga cubriendo los mismos ~84px: si no, con la caída
más larga el salto se pasaba de largo.

**Medido en emulador** con un readout que cuenta los frames del arco:
`W U14 D22 Z107` — 14 frames de subida, **22 de bajada** (antes 14), apex 107.
O sea +57% de tiempo cayendo, con el apex intacto.

### 2. Las tortugas: velocidad TERMINAL en la caída con patada

La caída sin patear ya era pareja a 6 px/frame. La caída **con** patada usaba
gravedad sin tope y terminaba a 14 px/frame: eso era la plomada. Ahora acelera
igual al principio (patear sigue pesando) pero la velocidad se corta en
`PLAYER_KICK_FALL_MAX`.

Probé cuatro valores en el emulador contando los frames de caída desde el apex
de 107px, con la patada disparada en plena subida:

| tope | frames de caída | velocidad de impacto |
|---|---|---|
| sin tope (como estaba) | 13 | 14 px/frame |
| 9 | 14 | 9 |
| 8 | 15 | 8 |
| **7 (el elegido)** | **16** | **7** |
| sin patada (referencia) | 18 | 6 |

Me quedé con 7: **+23% de tiempo en el aire y la mitad de velocidad de
impacto**, y la patada sigue llegando al piso antes que el salto flotado. Bajar
más el tope lo invertiría (con 6 sería idéntico a no patear) y la patada
perdería su peso. Vale para las dos patadas aéreas, que comparten el camino.

### 3. El látigo ahora termina JUSTO en la tortuga

Medí el PNG (`robot_whip.png`, celda 184x80, cuerpo centrado en x=28) y apareció
el problema de fondo: **las filas [6] CAUGHT y [7]/[8] ELECTRO no son
animaciones**. Son 4 VARIANTES DE LARGO del mismo cable tenso:

| frame | punta en la celda | alcance (punta − 28) |
|---|---|---|
| 0 | 65 | 37 px |
| 1 | 97 | 69 px |
| 2 | 129/130 | 101/102 px |
| 3 | 161 | 133 px |

Y la fila [5] THROW, 11 frames, va de 51 a 131 px de alcance (punta 79…159).

Había dos bugs encima de eso:

1. El frame de electro se elegía **escalando linealmente** el frame del throw
   contra el `numFrame` de la anim. Con 11 frames de throw contra 4 de electro,
   el error llegaba a **38px**: el cable sobresalía por detrás de la tortuga o
   le quedaba corto.
2. CAUGHT se **reproducía como animación**, así que el cable se estiraba de 37 a
   133px delante del jugador mientras lo agarraba.

Además el enganche saltaba en cuanto el jugador estaba *dentro* del alcance, no
cuando la punta lo tocaba: si estaba pegado al robot, el látigo lo pasaba de
largo 40px.

Ahora, al enganchar: se elige la variante cuyo largo cae **más cerca** de la
distancia real, se congela ese frame (nada de reproducir la fila), y se le pega
un **tirón** al jugador — en X, para que la punta quede exacta, y en la lane del
robot, que es la altura a la que está dibujado el cable (ese era el otro
"desfase": el cable iba a una altura y la tortuga a otra, hasta 20px de
diferencia por `ROBOT_WHIP_TOL_Y`).

```c
r->grabFrame = robotGrabIndex(fwd - ROBOT_WHIP_GRAB_INSET);
s16 pcxNew = r->x + r->dir * (robotGrabReach[r->grabFrame] + ROBOT_WHIP_GRAB_INSET);
playerWhipGrabAt(tgt, pcxNew - PLAYER_SPRITE_W / 2, r->y);
```

De paso se corrigieron `ROBOT_WHIP_REACH_MIN` (50 → **51**) y
`ROBOT_WHIP_REACH_MAX` (120 → **131**), que estaban a ojo: los dos frames más
largos del throw no se usaban porque el alcance venía capado en 120.

**Verificado en emulador**: readout `S07 gf2 fwd 109` — estado GRAB, variante 2
(101px) y distancia real 109 = 101 + 8 de `ROBOT_WHIP_GRAB_INSET`, o sea exacto.
Y en la captura el cable muere dentro del torso de la tortuga (que lo tapa al
dibujarse encima), sin sobresalir ni quedar corto.

Nota: como CAUGHT ya no corre como animación, el paso a la electrocución se
cuenta a mano con `ROBOT_CAUGHT_FRAMES` en vez de esperar `SPR_isAnimationDone`.

---

## 14 de septiembre de 2026 (cont.) — Las balas del jefe sí pegan, el antiaéreo apunta cuando toca, y la embestida ya no se arrepiente

Tres cosas que reportó Gustavo sobre Rocksteady.

### 1. Por qué las balas no pegaban: el esquive aéreo

La colisión de la bala estaba bien. Lo instrumenté en emulador (un readout que
cuenta impactos y los mínimos de cada eje) y con el jugador quieto conectaba
sin problema: `mdx 2  mdy 2  mdz 15` contra tolerancias de 16/16/24.

El problema era el filtro de arriba, en `scenes.c`:

```c
if (playerCanBeHit(&p1) && rocksteadyBulletCheckHitPlayer(...))
```

y `playerCanBeHit` devuelve FALSE en `STATE_JUMPING` — el esquive aéreo estilo
arcade. O sea: **el tiro antiaéreo no podía conectar nunca**, por definición.
Justo el tiro cuya única razón de existir es castigar el salto.

Fix: una regla aparte para PROYECTILES, que son los que ya discriminan por
altura por su cuenta:

- `playerCanBeHitAir()` — igual que `playerCanBeHit` pero acepta a la tortuga en
  el aire (sigue respetando i-frames, HURT, KO y derribo).
- `playerHitProjectile()` — el golpe que usa esa regla.

El esquive aéreo contra golpes cuerpo a cuerpo queda intacto: esto vale sólo
para las balas del jefe.

Y de paso un bug que el cambio destapaba: `playerTakeHit` no tocaba `jumpZ`, así
que pegarle a la tortuga en el aire la dejaba **flotando** a la altura donde la
agarró el disparo (el mismo bug que tuvo el foot soldier blanco el 13/09). Ahora
`playerTakeHit` la baja al piso a mano si venía saltando.

**Tolerancia de altura del antiaéreo**: la bala de arriba sube 3px por frame y
avanza otros 3, así que cuando llega al jugador ya va por z≈120-130. Con los 24
del tiro recto sólo conectaba si la tortuga estaba casi exacto en el ápex.
Medido, ~30s saltando sin parar: con 24 conectó 1 de 3 impactos, con 48 conectó
2 de 4. Quedó `ROCKSTEADY_BULLET_HIT_Z_UP` = 48 — cubre la mitad de ARRIBA del
salto. El tiro recto se queda en 24: si se le ampliara, le pegaría también al
que salta y los dos tiros harían lo mismo.

### 2. El antiaéreo ahora se decide bala por bala

El 13/09 se había fijado `shotUp` UNA vez por ráfaga, para arreglar que el jefe
apuntara arriba mientras tiraba recto. El efecto colateral: si el jugador
saltaba a mitad de ráfaga, las tres balas salían rectas igual.

Ahora la dirección se re-decide **al empezar cada par de frames** (cada bala usa
dos frames del sheet: el del fogonazo y el siguiente). Lo que sigue prohibido es
cambiarla DENTRO del par, que era el bug original. Verificado: con el jugador
saltando, el readout muestra `SU1` mientras está en el aire y `SU0` al caer.

### 3. La embestida ya no cambia de dirección

`ROCKSTEADY_CHARGE` hacía `r->dir = (pcx >= bcx) ? 1 : -1;` **cada frame**: el
jefe frenaba y se volvía a mitad de la corrida siguiendo al jugador. Una
embestida que te persigue no se puede esquivar.

Ahora la dirección se **latchea** al arrancar (`r->chargeDir`, fijada en
`rocksteadyStartCharge`, que la recibe como parámetro) y el caso de la máquina
de estados sólo la lee. Sigue corrigiendo la lane, que es lo que la mantiene
peligrosa sin volverla teledirigida: se esquiva saliéndose de la franja, no
caminando para el otro lado.

Es correcto por construcción — la dirección no se vuelve a leer nunca — y como
smoke test conté los frames de embestida en los que el jefe retrocede respecto
de su propia dirección: **0 sobre 41 frames de corrida**.

---

## 14 de septiembre de 2026 (cont. 2) — Cinco WAV nuevos: gruñidos por personaje, COWABUNGA, muerte del jefe y vida perdida

### Conversión: los cinco llegaron fuera de formato

Los cinco venían **estéreo, 8-bit, 48000 Hz**. La convención de la casa (todo
el resto de `res/audio/`) es **mono, 8-bit, 11025 Hz**. Conversión: mezcla a
mono con control de fase (si promediar los dos canales matara el nivel se usa
el canal más fuerte — no hizo falta en ninguno), resampleo 48000→11025 con
`resample_poly` (que aplica su propio anti-alias) y normalización al pico de la
casa. Medido después de convertir:

| archivo | dur | pico | RMS | bytes |
|---|---|---|---|---|
| leo_raph_attack | 0,33s | 96,9% | 31,8% | 3.672 |
| mike_don_attack | 0,27s | 96,9% | 25,8% | 3.032 |
| cowabunga | 1,22s | 96,9% | 24,5% | 13.451 |
| boss_scream_rocksteady | 1,69s | 96,9% | 17,4% | 18.633 |
| lost_life_turtles | 2,22s | 96,9% | 18,7% | 24.476 |

Ninguno tenía el problema de `say_your_p` (que venía a pico 41% / RMS 7,4%):
los cinco llegaron con buen nivel de origen, sólo había que convertirlos. Los
dos gruñidos quedan con RMS por encima de la banda de voz (20-24%) a propósito:
son golpes cortos que tienen que cortar por encima de la música, igual que
`hit_turtles` (23,2%). Los originales de 48 kHz quedan como `*_orig48k.wav`,
sin declarar en ningún `.res`.

La ROM pasó de 1.572.864 a 1.703.936 bytes (un bloque de 128 KB de alineación).

### Dónde engancha cada uno

- **Gruñidos por personaje**: `playAttackGrunt()` en `player.c`, en los dos
  puntos del combo normal (primer golpe y encadenado). Leo (`charIndex` 0) y
  Raph (3) usan uno, Mike (1) y Don (2) el otro. Van en el **canal PCM 3**, el
  mismo donde estaba el `attack_turtles` genérico, así que el golpe que conecta
  (`hit_turtles`, canal 2) se superpone en vez de cortarlo. El "Attack!!"
  genérico queda **sólo para los especiales** (A y B+C), que así mantienen su
  acento propio.
- **COWABUNGA**: al confirmar 1 ó 2 jugadores. La pantalla se sostiene
  `COWABUNGA_HOLD_FRAMES` (78) antes de irse a la selección de personaje,
  porque la escena siguiente arranca su música con `XGM2_play`, que reinicia el
  driver y cortaría el PCM a mitad.
- **Grito de Rocksteady**: dentro de `rocksteadyDamage`, en la rama `hp <= 0` —
  el instante exacto del golpe fatal.
- **Vida perdida**: dentro de `playerEnterKO`, que es LA función que descuenta
  la vida. Canal PCM 3, para que el `hit_turtles` del golpe fatal (canal 2) se
  siga escuchando.

### El grito del jefe: entra justo, y con ducking

El wav dura 1,69s = **101 frames** NTSC. Desde el golpe fatal hasta que arranca
`music_ending` (que reinicia el driver) hay **42 frames** de animación de muerte
(7 frames a 6 ticks) + los **60** de `CUT_SILENCE_FRAMES` = 102. Entra completo
por un frame. El `XGM2_stop()` del primer frame de la cutscene no molesta: sólo
pone en NULL los streams FM/PSG, **no toca los canales PCM** (verificado en
`src/snd/xgm2.c` de SGDK v2.11).

Esos primeros 42 frames el grito competía con `music_boss` a volumen pleno —
el mismo problema que tuvo `say_your_p` el 13/09. Se aplica el mismo remedio:
**duck de los FM**, no subir el PCM. Al entrar el jefe en `ROCKSTEADY_DEAD` la
música baja a `VOL_MUSIC_BOSS_DUCK`. Y se **quitó** el restore de volumen que
había en el bloque de `ROCKSTEADY_GONE` (estaba para el caso de abortar el
taunt): subía el volumen justo en el final del grito, un frame antes de que la
cutscene cortara la música igual.

### Verificación

Todo medido con `mednafen -sound.driver sdl -sound 1 -soundrecord` y análisis
de envolvente RMS en numpy (receta de `claude/sgdk-toolchain.md`).

- **Los cuatro wav, aislados** (ROM de debug que los dispara uno detrás de otro
  en la pantalla de selección de jugadores, que es silenciosa):

  | | duración medida | esperada | RMS medio |
  |---|---|---|---|
  | lost_life_turtles | 2,30s | 2,22s | 558 |
  | boss_scream_rocksteady | 1,80s | 1,69s | 583 |
  | leo_raph_attack | 0,40s | 0,33s | 995 |
  | mike_don_attack | 0,40s | 0,27s | 647 |

  (la diferencia de duración es el bucket de 0,1s del análisis)

- **COWABUNGA en su lugar real**: pantalla en silencio hasta el START, ráfaga de
  **1,2s exactos** (11,2 → 12,4s de la grabación, RMS 731-1463), silencio, y
  recién a los 13,3s entra la música de la selección de personaje. O sea: se
  escucha entero y no lo pisa nada.
- **Gruñido de ataque en combate**: correlación cruzada de la grabación contra
  el wav de origen, 0,52 / 0,35 / 0,33 en tres golpes distintos (el personaje
  por defecto es Mike, y las correlaciones contra `leo_raph_attack` quedaron en
  el piso de ruido, 0,13-0,15 — o sea que además está eligiendo el wav correcto).
- **Muerte del jefe con música**: la envolvente muestra la música estable en
  ~2000 RMS, y en el golpe fatal cae a 1100-1600 (el duck) durante 1 segundo
  con el grito encima, hasta el silencio de la cutscene. El grito no queda
  tapado.

---

## 14 de septiembre de 2026 (cont. 3) — La tortuga trabada al recibir un disparo, y Rocksteady sin arma dejando de ser una estatua

### 1. Trabadas en la pose de golpe: la auto-animación apagada del salto

Gustavo mandó una captura con las DOS tortugas congeladas en la pose de hit
después de comerse un disparo. Causa exacta:

`STATE_HURT` sale con `SPR_isAnimationDone(p->sprite)`, o sea que necesita que
la animación **corra**. El salto apaga la auto-animación (`SPR_setAutoAnimation
(FALSE)`) porque maneja sus frames a mano por fases — subida / ápex / aterrizaje
— y **sólo la vuelve a prender al aterrizar**. Hasta ayer eso no molestaba
nunca, porque `playerCanBeHit` rechazaba `STATE_JUMPING`: en el aire no te
pegaban y punto. El cambio de ayer (balas del jefe usando `playerCanBeHitAir`,
para que el antiaéreo sirviera de algo) abrió el camino: golpe en el aire →
`STATE_HURT` con la anim congelada en el frame 0 → `isAnimationDone` nunca da
TRUE → trabada PARA SIEMPRE.

Un `SPR_setAutoAnimation(p->sprite, TRUE)` en `playerTakeHit`, junto al
`setAnimAndFrame` de la anim de hit. Vale para cualquier estado de origen, no
sólo el salto.

**Medido A/B** con un readout que cuenta los frames seguidos en `STATE_HURT`:

| | máximo de frames seguidos en HURT |
|---|---|
| sin el arreglo | **522 y subiendo** (trabada) |
| con el arreglo | **20** (lo que dura la anim) |

Y la captura de la build de control reproduce exactamente la pose congelada de
la captura de Gustavo.

### 2. Sin arma ya no se planta: rota entre esperar, embestir y patear

El bug de diseño estaba en el `IDLE` del jefe. Sin arma tenía dos salidas:

```c
if      (distX > ROCKSTEADY_CHARGE_TRIGGER_DIST) rocksteadyStartCharge(...);
else if (distX > ROCKSTEADY_KICK_RANGE)          rocksteadyStartApproach(r);
```

Con el jugador PEGADO (`distX <= 64`) no aplicaba ninguna, y la patada era
únicamente el contraataque de `ROCKSTEADY_COUNTER_HITS`. Resultado: el jefe se
quedaba plantado indefinidamente. Y el `APPROACH` tampoco ayudaba: al llegar a
contacto hacía `rocksteadyToIdle` y caía en el mismo agujero.

Ahora rota entre **tres** conductas, una por decisión (`r->unarmedStep`):

| paso | qué hace |
|---|---|
| 0 | **ESPERAR** en el lugar `ROCKSTEADY_WAIT_FRAMES` (45) + hasta 31 frames de azar |
| 1 | **EMBESTIDA**, si hay pista (`distX >= ROCKSTEADY_CHARGE_MIN_DIST`, 80) |
| 2 | **PATADA**: si ya está en rango patea; si no, `APPROACH` con `kickOnArrive` y patea al llegar |

Rotación y no sorteo, a propósito: sorteando, tres "esperar" seguidos se ven
igual que el bug que se está arreglando. Un paso puede **ceder el turno** al
siguiente si la distancia no le sirve (típico: demasiado cerca para embestir),
pero el bucle prueba como mucho los tres, así que nunca se cuelga.

`kickOnArrive` se limpia dentro de `rocksteadyStartCharge`: si la escalada del
`APPROACH` o el timer anti-camping cortan el acercamiento a mitad, la patada
pendiente se cancela con él en vez de dispararse más tarde fuera de contexto.

El "esperar" es lo que responde al *"no siempre perseguirlos para que no los
trabe"*: le da aire al jugador entre ataques, y de paso el contraataque por
golpes seguidos sigue existiendo igual.

**Medido** en una corrida de ~40s: `esperar 10 · embestir 4 · patear 10`. Las
embestidas salen menos porque a corta distancia el paso 1 cede el turno, que es
justo lo que se quiere. Y el máximo de frames seguidos en IDLE sin arma es
**117** ≈ 2s: los 45-76 del "esperar" más los 40 del `attackCooldown`. O sea,
la pausa más larga es la pausa DISEÑADA, no una estatua.

---

## 14 de septiembre de 2026 (cont. 4) — Modo secreto de CUATRO tortugas

Pedido de Gustavo: un código en la pantalla de cantidad de jugadores que
destrabe un modo de 4 players, con tortuga fija por mando y sin pasar por la
selección de personaje. Sabiendo de antemano que iba a traer problemas
visuales: es para testear.

### El código

**IZQ · ABAJO · IZQ · DER · ABAJO · DER · IZQ · IZQ · DER · DER**

Al acertarlo suena el "COWABUNGA!" y aparece la opción **4 TURTLES**. El menú
pasa de 3 a 4 filas y sube una fila entera (la última ya estaba en la 26, la
última de la pantalla de 28), así que las filas van de 22/24/26 a
20/22/24/26 y el cursor de la 18 a la 16.

ABAJO también mueve el cursor mientras se tipea: es a propósito, así funciona
cualquier código de arcade y no molesta porque después se elige la opción igual.
El desbloqueo es una `static`, así que sobrevive a entrar y salir de OPCIONES o
del modo atracto dentro de la misma partida encendida.

Al elegir 4 TURTLES se saltea `SCENE_CHAR_SELECT`: P1 Leo, P2 Mike, P3 Don,
P4 Raph, y se va directo a la cinemática con `playerPersistReset()` +
`continuesLeft = 3` (el mismo cierre que hace la selección de personaje).

### El motor: de 2 jugadores a N

El cambio de fondo. Todo lo que era `p1` + `if (dosJugadores) p2` pasó a un
arreglo `Player* pls[MAX_PLAYERS]` con `u8 nPl`, en los dos niveles: input,
física, cámara (líder/rezagado sobre los cuatro), límites, sofá, puertas por
cercanía, golpes jugador→enemigo, enemigo→jugador, shurikens, balas del jefe,
bolas de hierro, HUD, continues, persistencia y las cutscenes de salida.

Los módulos con IA recibieron una versión de N jugadores, dejando la vieja como
envoltorio para no tocar a los llamadores que no la necesitan:

- `updateEnemyN(Enemy*, Player** pls, u8 nPl)` — el reparto de objetivos pasó
  de un arreglo de 2 a uno de `ENEMY_MAX_TARGETS` (4). Al nacer, cada enemigo
  elige al jugador con MENOS enemigos encima (empate → sorteo entre los
  empatados); el retargeteo por cercanía ahora barre a todos con la misma
  histéresis de antes.
- `robotUpdateN(...)` y `rocksteadyUpdateN(...)` — eligen al más cercano en X
  entre los presentes, igual que antes pero sobre N.

### El HUD: cuatro barras sin marco

Con 3-4 jugadores NO se dibujan los marcos ni los retratos. No es sólo que no
entren: **cada marco + retrato cuesta ~50 tiles de sprites**, que es justo lo
que necesitan las dos tortugas extra (64 tiles cada una). En su lugar van cuatro
bloques pelados de 10 columnas (4 × 10 = 40 justas): `nUP` + puntaje arriba,
vidas + barra abajo. Todo eso es contenido de BG_A, así que no gasta nada del
presupuesto de sprites. Con 1-2 jugadores no cambia absolutamente nada.

La etiqueta `nUP` la dibuja `hudPlayerInit` y no `hudInit`, porque `hudInit`
corre ANTES de cargar la fuente del HUD.

Cuentas de VRAM que hubo que reacomodar:

- Las barras pasan de 2 a 4 bloques (`HPBAR_FRAME_TILES` = 4 → +8 tiles de
  usuario). Los sparks del nivel 1 se corren esos 8 tiles. Con 1-2 jugadores se
  siguen reservando 2, así que las direcciones quedan EXACTAMENTE donde estaban.
- En el nivel 1-2 el techo del motor de sprites baja de 773 a 765 por esos 8
  tiles, así que con 4 jugadores se usa `SPR_initEx(752)` en vez de 768.

### Verificado en emulador

- **El código**: tipeado en la pantalla de players, aparece "4 TURTLES" y el
  menú se reacomoda a 4 filas. Captura hecha.
- **El nivel 1-1 con 4**: las cuatro tortugas aparecen, se mueven y pelean, y el
  HUD muestra los cuatro bloques. Tras ~20s de combate los cuatro tienen
  contadores INDEPENDIENTES: `1UP x3 pts2 · 2UP x1 pts1 · 3UP x2 · 4UP x2`, con
  las cuatro barras en valores distintos. O sea que la IA reparte, pega y
  descuenta a los cuatro por separado.
- **El nivel 1-2 con 4**: entra, el fondo no se corrompe y el HUD de cuatro
  funciona. Con las cuatro tortugas encimadas se ve a lo sumo a dos: el resto
  queda tapado o lo descarta el motor por presupuesto — lo esperado, y aceptado
  de antemano como modo de prueba.

### Lo que NO se pudo verificar acá: los cuatro mandos

Los 4 joysticks salen de un **multitap** (TeamPlayer / Sega Tap). SGDK ya lo
detecta solo en `JOY_init` y llama a `JOY_setSupport(..., TEAMPLAYER)` por su
cuenta (ver `src/joy.c` de v2.11, ~línea 240) — **no hay que declararlo a
mano**: probé hacerlo desde `main()` y revienta la consola en el arranque
(excepción "LINE 1010 EMULATOR" apenas bootea).

Pero el problema es más de fondo: **con cualquier multitap activo en mednafen,
la ROM crashea en el boot con esa misma excepción**, tanto con
`-md.input.multitap tp1` como con `4way`, y también cuando el que lo habilita es
el propio `JOY_init` de SGDK. Sin multitap la ROM bootea perfecto. Así que no
puedo validar acá la lectura de JOY_3/JOY_4: puede ser una imprecisión del
TeamPlayer emulado de mednafen o un problema de SGDK v2.11, y hay que probarlo
en BlastEm/Gens/Kega o en consola real con un tap.

Todo lo demás del modo (spawn de los cuatro, render, IA, daño, HUD, VRAM) sí
está verificado, usando builds de prueba donde los cuatro jugadores leen el
mismo mando.

---

## 15 de septiembre de 2026 — El jugador 2 del modo de 4 no se movía: SGDK no numera los mandos del multitap como uno espera

Gustavo probó el modo de 4 con multitap: arranca, pero **se mueven tres y el
jugador 2 (Mike) no**. La causa es una suposición mía de ayer que resultó falsa.

### SGDK NO usa JOY_1..JOY_4 con un multitap

La tabla de traducción de `readTeamPlayer` en `src/joy.c` de SGDK v2.11 (y la
misma en `readEa4WayPlay`) dice:

```c
static const u16 xlt_all[2][4] = {
    { JOY_1, JOY_3, JOY_4, JOY_5 },   // multitap en el PUERTO 1
    { JOY_2, JOY_6, JOY_7, JOY_8 }    // multitap en el PUERTO 2
};
```

**JOY_2 queda RESERVADO para el mando directo del puerto 2** y el tap del
puerto 1 se salta ese índice. Con el mapeo ingenuo JOY_1..JOY_4 pasaba
exactamente lo reportado:

| jugador | leía | qué es en realidad |
|---|---|---|
| P1 | JOY_1 | pad 1 del tap ✓ |
| **P2** | **JOY_2** | **el mando del puerto 2, que no existe → nunca se movía** |
| P3 | JOY_3 | pad **2** del tap (o sea, el mando de P2) |
| P4 | JOY_4 | pad **3** del tap |
| — | JOY_5 | pad 4 del tap, **que no leía nadie** |

Tres se movían, uno no, y encima los que se movían estaban corridos un puesto.

### El arreglo

`playerJoy()` ahora consulta `JOY_getPortType()` y elige la tabla que
corresponde, cubriendo Sega Tap/TeamPlayer y EA 4-Way Play (ambos usan la misma
traducción) en cualquiera de los dos puertos. Sin multitap devuelve los dos
mandos de siempre, y los jugadores 3-4 apuntan a índices vacíos que leen 0: el
modo igual arranca y se puede mirar, simplemente no se controlan.

### Verificado

- **Regresión de 2 jugadores** (que es lo que sí puedo probar acá, porque el
  multitap emulado de mednafen crashea la ROM en el boot — ver la entrada de
  ayer): con P1 en WASD y P2 en las flechas, cada tortuga responde a SU mando y
  se separan. Los marcos y retratos del HUD normal siguen apareciendo.
- `JOY_readJoypad` acepta hasta `JOY_NUM`(8), así que JOY_5..JOY_8 son índices
  válidos: devuelven 0 si no hay nada conectado. No hay lectura fuera de rango.

### Caso conocido que queda abierto

El `JOY_init` de SGDK solo habilita el multitap si **ninguno** de los dos
puertos tiene un pad directo:

```c
if ((portType[PORT_1] != PORT_TYPE_PAD) && (portType[PORT_2] != PORT_TYPE_PAD))
```

O sea: **tap en el puerto 1 + un mando común en el puerto 2 = el tap no se
habilita** y no se lee ninguno de los cuatro. No se fuerza a mano porque
llamar a `JOY_setSupport` desde el código revienta la consola en el arranque
(probado ayer). Si aparece ese síntoma —con el tap puesto no responde NADIE—,
es esto, y se resuelve dejando el puerto 2 libre.

---

## 15 de septiembre de 2026 (cont.) — La salida del nivel 1-1 con 4 jugadores: sólo caminaba el P1, y pantalla negra trabada

Gustavo reportó que al terminar la primera parte de la escena 1, **sólo el
jugador 1 camina hacia la puerta**, y después **pantalla negra y trabado**.

No pude reproducir el cuelgue exacto acá (probé la victoria forzada, la victoria
real con robots y enemigos muertos por código, y con los jugadores 2-4 en game
over: la transición al 1-2 siempre completa). Pero aparecieron CUATRO bugs
reales, y uno de ellos es el mecanismo típico de un cuelgue así.

### 1. Sólo el P1 iba a la puerta — el abanico estaba mal calculado

La caminata final escalonaba a los jugadores **un ancho de sprite completo**
(104px) cada uno:

```c
OUTRO_DOOR_X - (s16)k * PLAYER_SPRITE_W   // 1243, 1139, 1035, 931
```

Con la cámara clavada en `ZONE5_ROBOT_LOCK` (1056) y la pantalla mostrando
1056..1376, los destinos del tercero y el cuarto (**1035 y 931**) caen FUERA del
cuadro por la izquierda: se iban caminando para el otro lado. Ahora el
escalonado es `OUTRO_FAN_X` = 24px en X y `OUTRO_FAN_Y` = 6px en la lane, así
que el último queda a 72px de la puerta y los cuatro entran en pantalla.
**Verificado**: capturas de la salida con los cuatro caminando juntos hacia la
puerta, fundido, y el 1-2 entrando bien.

### 2. Los cuatro jugadores compartían el MISMO slot de estado persistente

```c
static u8 persistSlot(u16 joyId) { return (joyId == JOY_2) ? 1 : 0; }
```

Con el multitap los jugadores 2-4 tienen JOY_3/JOY_4/JOY_5: **ninguno es
JOY_2**, así que los cuatro caían en el slot 0. Vidas, puntaje y barra de vida
se pisaban entre ellos al cambiar de nivel — el último en guardar ganaba. Se vio
clarísimo en una prueba: los cuatro entraban al 1-2 con `x0` vidas porque uno
solo había muerto.

Ahora el slot sale del ÍNDICE de jugador, resolviendo el joyId contra el mismo
mapa que usa `playerJoy()`, y los arreglos son de `MAX_PLAYERS`.

### 3. `SPR_addSprite` devolviendo NULL — el mecanismo del cuelgue

`initPlayer` hacía:

```c
p->sprite = SPR_addSprite(...);
SPR_setAnim(p->sprite, ANIM_IDLE);   // <- sin chequear NULL
```

`SPR_addSprite` devuelve **NULL** cuando no queda lugar en el presupuesto del
motor, y con CUATRO tortugas de 64 tiles cada una eso pasa de verdad. Lo
traicionero es que en la MegaDrive **no crashea**: la dirección 0 es ROM, así
que leer `sprite->animation->numFrame` devuelve basura en vez de reventar. Y el
síntoma de esa basura es justamente un cuelgue: **`SPR_isAnimationDone()` nunca
da TRUE**, y todos los estados que esperan el fin de una animación (`STATE_HURT`,
`STATE_ATTACKING`, y la propia cutscene de salida) se quedan esperando para
siempre.

Ahora hay guarda de NULL en `initPlayer`, `updatePlayer`, `playerRenderAt`,
`playerCutsceneStand` y `playerCutsceneWatch` (salen sin hacer nada) y en
`playerCutsceneWalkTo`, que además devuelve TRUE — o sea "ya llegó" — para que
la caminata final no espere a un jugador que no existe.

### 4. Con 4 jugadores el mini-jefe NO APARECÍA

Al probar la zona del robot con cuatro tortugas, **el robot no se dibujaba**. La
cuenta: 4 tortugas (256 tiles) + 4 foot soldiers (~224) + DOS robots (73 c/u,
146) = 626, más puertas, bolas de hierro y globos, contra un presupuesto de 752.
`SPR_addSprite` le devolvía NULL al robot, y un robot sin sprite **no actúa**
(`robotUpdate` sale en la primera línea): el nivel quedaba imposible de
terminar.

Dos cambios:

- **Presupuesto medido**: el último tile de usuario del nivel 1 cae en 667 con
  1-2 jugadores, así que el techo real es 1440 − 667 = **773**; con 4 jugadores
  son dos bloques de barra más y baja a **765**. El global de `main.c` es 752, y
  ahora `showScene11` lo sube a **764** cuando hay más de dos (antes de crear
  ningún sprite, porque `SPR_initEx` resetea el motor).
- **Un solo robot con 4 jugadores**. El segundo existe para equilibrar el modo
  de 2; con cuatro es lo que rompía el presupuesto. La condición de victoria
  ahora sólo lo exige si llegó a aparecer.

**Verificado**: con 4 jugadores en la zona del robot, el mini-jefe aparece y
pelea. Antes no se dibujaba.

---

## 15 de septiembre de 2026 (cont. 2) — Aire para los sprites del modo de 4: se apagan los sparks de puertas y del piso

Pedido de Gustavo: con 4 jugadores, apagar los sprites de sparks del PISO y los
de DETRÁS DE LAS PUERTAS. El del ASCENSOR se mantiene: acompaña la apertura de
los ascensores, que es un momento clave del nivel.

### Se gana por dos lados, no uno

Los sparks no son sprites normales: se crean con `SPR_addSpriteEx` apuntando a
un bloque FIJO de VRAM de fondo (`TILE_ATTR_FULL(..., vramInd)`), así que **no
consumen del presupuesto de tiles del motor**. Lo que se gana al apagarlos es:

1. **Sus bloques de VRAM de fondo dejan de reservarse** (sparks de puerta 16 +
   piso 40 = 56 tiles), y ese espacio se lo queda el área de sprites.
2. **56px menos de sprites de hardware por scanline** en las zonas de puertas,
   que es el OTRO cuello de botella cuando hay cuatro tortugas juntas.

### El presupuesto ahora se calcula, no se estima

Aprovechando el cambio, `showScene11` deja de usar un número puesto a ojo. El
área de sprites vive en `[TILE_FONT_INDEX - size .. TILE_FONT_INDEX-1]`, así que
el tope es `TILE_FONT_INDEX` menos el último tile de usuario del nivel (fondo +
fuego + un bloque de barra por jugador + los bloques de sparks). Todo eso se
suma y se pasa a `SPR_initEx` antes de crear un solo sprite.

**Medido con un readout en pantalla:**

| | fondo+fuego | barras | sparks | presupuesto de sprites |
|---|---|---|---|---|
| 1-2 jugadores | 604 | 8 | 71 | **757** (antes 752 fijo) |
| 4 jugadores | 604 | 16 | 15 | **805** |

O sea **+53 tiles** para el modo de 4 respecto del 752 global, además de los
sprites de hardware que se ahorran.

### Verificado

Dos ROMs de prueba idénticas salvo la cantidad de jugadores, con el jugador
caminando la misma distancia y capturando en el mismo punto:

- **1 jugador**: `SPK 71 · SPR 757`, y en el hueco oscuro de la derecha se ve
  el fuego detrás de la puerta.
- **4 jugadores**: `SPK 15 · SPR 805`, y el mismo hueco está limpio.

El bloque del ascensor se sigue cargando y animando en los dos modos (es el
único que `sparksStreamInit`/`sparksStreamUpdate` tocan siempre).

---

## 16 de septiembre de 2026 — Modo de 4 jugadores: HUD del arcade, cuatro robots del látigo y sparks del ascensor apagados

Cuatro pedidos de Gustavo en una sola tanda, todos sobre el modo de 4:

1. apagar también el spark de las puertas del ascensor;
2. devolverle al HUD el **marco** de la versión de 2P, ubicado como en el arcade;
3. que al final de la primera parte del nivel salgan **cuatro** robots del
   látigo ("sé que quizá estamos pusheando demasiado, pero quiero ver cómo lo
   maneja la consola y si el parpadeo inevitable es tolerable");
4. arreglar que al cargar el nivel 2 "se pasara al juego de dos players".

### 1. Sin ningún spark con 4 jugadores

`sparksStreamInit`/`sparksStreamUpdate` ya salían temprano para puertas y piso;
ahora el bloque del ascensor entra en la misma condición y `sparkTiles` pasa a
ser **0** en 4 jugadores (antes 15). Los 71 tiles de los tres bloques de VRAM de
fondo se los queda entero el motor de sprites: el presupuesto del nivel 1 con
cuatro jugadores queda en **820** (contra 757 con 1-2).

### 2. El marco del HUD, medido sobre la captura del arcade

En la captura que pasó Gustavo (320x224) los bordes inferiores de los cuatro
marcos caen en x = 17..86 / 89..159 / 161..231 / 233..303: **paso de 72px
exactos**, que es justo el ancho de nuestro marco (9 tiles), y el conjunto
centrado en pantalla. Redondeando a columna de tile — el CONTENIDO del HUD son
tiles de BG_A y tiene que caer alineado — queda:

| jugador | x del marco | columna base |
|---|---|---|
| 1 | 16 | 2 |
| 2 | 88 | 11 |
| 3 | 160 | 20 |
| 4 | 232 | 29 |

Los cuatro bloques se tocan sin solaparse y sobran 2 columnas de cada lado.
Y = 0, como en el arcade. **Sin retratos**: en el arcade tampoco los hay con
cuatro y no queda hueco.

`HUD4_BLOCK_COLS` pasa de 10 a `HUD_TILE_W` (9) y `hudPlayerCol(k)` devuelve
`HUD4_BASECOL0 + k*9`. La etiqueta "nUP" que `hudPlayerInit` dibujaba a mano en
el modo pelado ya no hace falta: viene en el arte del marco.

#### `hud_3p.png` / `hud_4p.png` generados, no dibujados a mano

No existía arte para 3UP/4UP. Se generaron desde `hud_2p.png` (72x128 indexado,
4 filas = 4 colores de tortuga) repintando **sólo la caja del dígito**
(x 8..15, y 0..13 de cada fila) con el fondo local del marco — medido en las
columnas x=6..9, que están libres de glifo en los dos PNG existentes:

| fila | fondo |
|---|---|
| 0..8 | 0 (transparente) |
| 9, 10 | 13 (borde claro del marco) |
| 11 | 4 (sombra del marco) |
| 12, 13 | 0 |

y dibujando encima el glifo nuevo con el color de la tortuga de esa fila
(9/14/15/7 = azul/rojo/violeta/naranja) más la sombra, que en este arte es la
dilatación del trazo por (+1,0), (0,+1) y (+1,+1) menos el trazo — regla
deducida del "2" y verificada pixel a pixel contra él.

La fila de color la elige el personaje con el mismo `hudAnimForChar`
(0=Leo 1=Mike 2=Don 3=Raph → filas 0/3/2/1) que usa la pantalla de selección.

### 3. Cuatro robots del látigo

`robot`/`robot2` (dos variables sueltas y **dos bloques de colisión copiados**)
pasan a ser `robots[LEVEL1_MAX_ROBOTS]` con un solo bucle para spawn, update,
golpes del jugador y victoria. Cantidad: 1 jugador → 1 robot, 2 → 2, 4 → **4**.

- **Lanes**: con cuatro van repartidos en las cuatro lanes útiles (142 / 161 /
  180 / 199, entre `BOUND_LANE_TOP` y `BOUND_LANE_BOTTOM`) y además **en
  zigzag de ±56px en X**: a 19px de separación entre lanes, con el mismo eje X
  se veían como un solo robot apilado.
- **Orden de pedido de VRAM**: primero los robots y después el naranja de
  escolta. El que pide primero se queda la VRAM.
- **El naranja no sale con 4 jugadores**: son 56 tiles y los necesitan los
  cuatro robots.
- **`robotSpawn` sin sprite ya no cuelga el nivel**: si `SPR_addSprite`
  devuelve NULL (presupuesto agotado), el robot queda `ROBOT_GONE` en vez de
  quedarse en APPEAR para siempre esperando un `SPR_isAnimationDone` que nunca
  llega. La victoria exige que ninguno siga en juego **y** que al menos uno
  haya llegado a GONE.

**Medido en pantalla** (readout temporal de presupuesto y de cuántos robots
consiguieron sprite): presupuesto **820**, y con el orden nuevo **4/4 robots**
con sprite. Cuentas del pico: 4 tortugas 256 + 4 marcos 144 + 4 robots 292 =
692 de 820. Antes de sacar al naranja y reordenar el spawn daba 2/4 y 3/4.

### 4. El nivel 2 "se volvía de dos"

Era `src/level2_1.c`, que se había quedado en dos jugadores fijos (ya convertido
a N el 15/09, verificado hoy en el emulador: las cuatro tortugas están y los
cuatro marcos también). De paso, su `SPR_initEx` fijo en 616 baja a **608** con
cuatro jugadores: las dos barras de vida extra son 8 tiles de usuario más.
`showScene12` (la sala del sofá) pasa de 752 a **760** por la misma cuenta.

### Verificado en el emulador

- **1 jugador**: HUD y nivel idénticos a antes (marco en x=40 + retrato en x=0).
- **4 jugadores**: los cuatro marcos 1UP/2UP/3UP/4UP con el color de cada
  tortuga, en 16/88/160/232; las cuatro tortugas en 1-1, en la sala del sofá y
  en el nivel 2-1; los cuatro robots del látigo aparecen y pelean.
- Hay **parpadeo** en los momentos cargados (límite de sprites por scanline y
  presupuesto de VRAM al tope). Es esperado y es justamente lo que se quería
  medir.

### Nota de método (para la próxima)

El código secreto se entra bien pero **hay que esperar a que la pantalla del
menú esté dibujada**: si se tipea durante el fundido se pierden pulsaciones y
la secuencia no cierra. Y el menú tiene modo atracto a los 15 segundos, que lo
reinicia con el cursor arriba — hay que hacer todo el tramo en una sola tanda.

---

## 16 de septiembre de 2026 (cont.) — Nivel 2-1: fondo v2, límites caminables sacados del dibujo y la cornisa de los portones

Gustavo trajo tres cosas para el nivel 2-1 (la calle):

1. `Stage 2-_16_colors_v2.png`: una versión nueva del fondo — recoloreada, más
   cálida (ladrillo naranja en vez de azulado), y con el pedazo de calle del
   codo YA PINTADO.
2. `Stage 2-_LIMITES.png`: el mismo arte con el **límite de pared** marcado en
   magenta a lo largo de todo el nivel.
3. En esa misma imagen, un cartel azul sobre la cornisa de los portones:
   *"ACÁ ES UNA PLATAFORMA QUE SE PUEDE PISAR / SE PUEDE SUBIR A ELLA SALTANDO
   HACIA ARRIBA / SE PUEDE BAJAR CAMINANDO HACIA ABAJO"*.

### El PNG nuevo: dos detalles antes de poder usarlo

- **Mide 2560x722, no 2560x640.** El arte sigue viviendo en las filas 0..639 y
  las 82 de abajo son transparentes (sobra del export). 722 no es múltiplo de
  8, así que `rescomp`/el generador reventaban al armar la grilla de tiles.
  `gen_level2_1_bg.py` ahora recorta a la última fila CON ARTE redondeada a
  tile, y de paso queda a prueba de la próxima exportación.
- **El relleno a mano del codo ya no hace falta.** El generador tenía un
  `fill_street_gap()` que copiaba en diagonal para tapar el pedazo de calle que
  le faltaba al rip. Con el v2 esa zona viene pintada, así que el relleno queda
  como no-op (sólo toca píxeles índice 0). Se deja igual: es la red de
  seguridad si aparece otro hueco.

Regenerado: 11 secciones (las mismas de antes, así que `level2_1.res` no se
toca), pico de 791 tiles vivos sobre los 800 del ring.

### Los límites: se acabaron los ocho números de calibración

La versión anterior aproximaba la calle con **tres piezas a mano**: dos
rectángulos y una diagonal de 45° (`ST_TOP_*`, `ST_DIAG_K_HI/LO`, `ST_BOT_*`).
Cada vez que se tocaba el arte había que recalibrar, y la diagonal recortaba de
más la plaza abierta del codo.

`tools/gen_level2_1_limits.py` (nuevo) lee el PNG de límites y saca dos tablas
de 320 entradas (una por tile de ancho):

- **`lvl21WalkTop[]`** = el borde INFERIOR del magenta de esa columna, + 1.
  Gustavo no pintó la pared entera, sólo la franja del límite, así que lo que
  importa de cada columna es el píxel magenta más bajo. El texto blanco que
  escribió adentro de la franja deja agujeros, pero como se toma el máximo no
  molesta. Sólo hubo **9 columnas sin magenta** (un hueco en la esquina), que
  se interpolan.
- **`lvl21WalkBot[]`** = el último píxel CON ARTE de la columna, menos 5. Debajo
  de la calle el rip no tiene nada dibujado, así que ese borde es la cuneta.

Cuesta 1280 bytes de ROM y sigue los escalones reales de las fachadas. El ancho
de calle que sale va de 64px (lo más angosto) a 455px (la plaza del codo).

El recorte en sí es el mismo de antes (probar el movimiento completo, después
sólo X, después sólo Y, para que caminar en diagonal contra una pared
"resbale"), sólo que ahora consulta la tabla.

### La cornisa

El cartel azul está puesto EXACTAMENTE sobre la cornisa de los portones y su
rectángulo sale medido del PNG: **x 1055..1592**, y 76..103. Está por detrás
del límite de pared (la calle ahí arranca en y=180), o sea 77px de portones en
el medio.

- **`walkable(fx, fy, air)`**: la franja de pared entre la cornisa y la calle
  sólo es transitable **en el aire**. Eso solo ya implementa las dos reglas del
  cartel: a la cornisa hay que llegar saltando, y bajarse es dejarse caer.
- **`playerFallTo()`** (nuevo, en `player.c`): mueve `y` de golpe a la lane de
  destino y le suma esa misma diferencia a `jumpZ`. Como `y` es PROFUNDIDAD y
  `jumpZ` es altura VISUAL, el sprite no se teletransporta: queda dibujado
  donde estaba y cae solo con la gravedad del salto. Con `jumpVel = 0` y
  `apexHang = 0` entra derecho en la rama de caída.
- **Los foot soldiers también suben** (pedido de Gustavo). `updateEnemyN` no
  sabe nada de la pared, así que el que tiene a su tortuga arriba se queda
  pegado al límite de la vereda; cuando eso pasa, el nivel le interpola la
  profundidad hasta la cornisa a 6px/frame (~13 frames, lo mismo que dura un
  salto) y en pantalla se lo ve trepar. Si su tortuga se baja, hace el camino
  inverso. Todo vive en `level2_1.c`: `enemy.c` no se tocó.

#### Dos números que hubo que medir en el emulador

- **Subirse era imposible por 5px.** Un salto dura 14 frames de subida + 4 de
  flote + 18 de caída = 36, y con `PLAYER_SPEED` 2 eso son 72px de
  profundidad… contra los 77 que hay entre la calle y la cornisa. En vez de
  tocar la física del salto (que es de todo el juego), la ayuda es LOCAL:
  estando en el aire, sobre la cornisa y **apretando arriba**, se suman 2px por
  frame en los últimos 48. No se dispara sola: hay que estar pidiendo arriba.
  Más 10px de tolerancia al aterrizar.
- **La franja de pies de la cornisa se recorta a y >= 96, no a los 76 del
  cartel.** La cámara de este nivel NUNCA SUBE de `LVL21_CAM_Y_MIN` (32): el
  plano sólo se revela hacia abajo y hacia la derecha, arriba de esa fila no
  hay nada dibujado. Un personaje mide 64px por encima de sus pies, así que
  para entrar entero en pantalla los pies no pueden estar más arriba de
  32 + 64 = **96**. Parado en y=76, a la tortuga se le iba la cabeza fuera del
  cuadro (probado). Con 96..103 queda parada sobre la moldura clara del borde
  de la cornisa, entera y bien visible. Si alguna vez la cámara pudiera subir
  más (regenerando el fondo con un `CAM_Y_MIN` menor), ese número baja solo y
  la cornisa se vuelve más profunda.

### Verificado en el emulador

- El fondo v2 entra y se ve con la paleta nueva.
- Caminando: la tortuga frena exacto contra la fachada y contra la cuneta, en
  el tramo de arriba, en la plaza del codo y en el de abajo; el nivel se
  recorre entero hasta el auto quemado.
- Saltando con arriba apretado se sube a la cornisa; caminando hacia abajo se
  cae a la calle con la animación de caída; un foot soldier trepó detrás y se
  quedó peleando arriba.
- Regresión de 1 jugador en el nivel 1: sin cambios.

---

## 17 de septiembre de 2026 — Fire! y Fight! con samples

Gustavo trajo dos versiones nuevas de temas que ya estaban: **"Fire con samples
(Prueba Gus).vgm"** reemplaza a `Fire!_(Stage 1-1).vgm` (música del 1-1) y
**"Fight con samples (Prueba Gus).vgm"** a `06 - Fight! (Boss Theme).vgm` (tema
de Rocksteady). Dos líneas de `res/audio.res` y listo, pero vale anotar qué
cambia por debajo.

### Qué traen de nuevo

Los temas viejos eran **FM + PSG puros**: `xgm2tool` reportaba `Sample num = 0`.
Los nuevos traen **un bloque PCM de 7690 bytes** (la batería sampleada) que el
conversor convierte en 1 sample de XGM2:

| | duración | loop | samples | XGC |
|---|---|---|---|---|
| Fire! viejo | 49s | sí | 0 | 14.442 B |
| **Fire! nuevo** | 55s (loop a 40s) | sí | **1 (7690 B)** | **20.092 B** |
| Fight! viejo | 32s | sí | 0 | 7.530 B |
| **Fight! nuevo** | 33s | sí | **1 (7690 B)** | **11.378 B** |

Son ~9 KB más de ROM en total, que entraron enteros en el relleno de alineación
(la ROM sigue midiendo 1.703.936 bytes).

### El canal PCM no choca con nada

El driver XGM2 toca el PCM de la música por el **canal PCM 1**, y en este
proyecto **ningún SFX usa CH1**: las voces y los golpes van por CH2 (30 usos) y
los secundarios por CH3 (11). Chequeado con un grep — las únicas menciones a
CH1/CH4 en el código son comentarios. Así que los samples de la música y los
del juego conviven sin pisarse.

### Verificado en el emulador

Con el **sound test de OPCIONES** (que ya existía y para esto vino bárbaro), 18
segundos grabados de cada tema en la ROM vieja y en la nueva:

| tema | RMS | pico | transientes fuertes |
|---|---|---|---|
| FIRE! viejo | 1411 | 42% de fondo de escala | 58 |
| **FIRE! nuevo** | **1938** | 34% | **73** |
| FIGHT! viejo | 2039 | 37% | 82 |
| **FIGHT! nuevo** | 2138 | 33% | 71 |

Sin una sola muestra al tope en ninguno de los cuatro: hay headroom de sobra.

Y comparando las dos ROMs byte a byte, todo lo que está de `0x095A00` para
adelante cambió — que es justo donde arranca `music_level1`.

### Lo único a tener en el radar

**FIRE! quedó ~2,8 dB más fuerte de RMS** (1411 → 1938; el pico bajó, pero la
densidad subió, que es lo que hacen los samples de batería). Los volúmenes
siguen todos en 90 (`VOL_MUSIC_LEVEL1`, `VOL_MUSIC_BOSS`), sin tocar. Si al
jugarlo tapa las voces del nivel 1 — que es justo el problema que ya hubo una
vez —, la compensación son ~65 en vez de 90.

`xgm2tool` avisa de cuatro *large frames* en Fire! (151/145/137/178 comandos) y
cuatro en Fight!. El tema viejo también tenía uno (142), así que es más de lo
mismo; si en consola real se escucha algún hipo en esos puntos, ahí está la
causa.

---

## 17 de septiembre de 2026 (cont.) — Los temas con samples dejan mudos los efectos: revertido, y por qué

Gustavo: *"En la primera parte del nivel 1, el pasillo del edificio, ahora con
este nuevo vgm no se escuchan los voice over ni los efectos de sonido"*.

Confirmado, medido y **revertido**: `music_level1` y `music_boss` vuelven a las
versiones FM+PSG. La ROM que queda es byte a byte idéntica a la del 16/09.

### Cómo se midió (la receta sirve para cualquier duda de mezcla)

Los intentos "a oído" con el juego no servían: la voz queda enterrada en la
música y las métricas de correlación cambian de una corrida a otra según en qué
punto del tema cae. La que sí sirvió:

1. Un WAV de **tono puro de 3,7 kHz** (`_tone_test.wav`, generado al vuelo) como
   SFX de prueba — una frecuencia que la música casi no toca.
2. Un hook temporal en la pantalla de OPCIONES que lo dispara cada 120 frames
   por `SOUND_PCM_CH2`, aprovechando que ahí está el **sound test** y se puede
   cambiar de tema sin recompilar.
3. Grabar 20 s con `mednafen -soundrecord` y mirar la energía de la banda
   3650-3760 Hz en ventanas de 0,25 s.

Sale una onda cuadrada perfecta si el SFX suena, y una línea plana si no.

| música de fondo | banda de 3,7 kHz |
|---|---|
| Fire! viejo (FM+PSG) | **14-16** con tono / 1-3 sin tono → **+24,5 dB**, cuadrada perfecta |
| Fire! con samples | **1-4 siempre**. El tono NO aparece nunca, 20 s seguidos |
| Fire! con samples, por CH3 | igual: **mudo** |
| Fire! con samples, pero con el bloque PCM **puesto en silencio** | igual: **mudo** |

### Las tres conclusiones

1. **No es saturación de mezcla.** El mixer del Z80 suma los 3 canales PCM en 8
   bits con recorte (`ADD` + clamp a $7F/$80, en
   `src/snd/xgm2/drv_xgm2_pcm_mac.i80`, macro `mixPCM1`), y los samples de
   Gustavo venían a **100% de fondo de escala**, así que la sospecha inicial era
   ésa. Se generó una versión con el PCM al 50% y **no cambió nada**. Con el PCM
   en silencio absoluto, tampoco.
2. **Los samples de la música tampoco suenan.** Comparando el espectro del tema
   con samples contra el mismo tema con el bloque PCM en silencio: 24,5/28,0/
   19,6/11,4/8,9/7,2 % contra 24,3/28,0/19,7/11,3/8,9/7,2 %. **Idénticos.** O
   sea que los temas "con samples" no aportaban ninguna batería: sólo rompían.
3. **El driver cree que el SFX está sonando.** Instrumentado con el valor de
   retorno de `XGM2_playPCMEx` y con `XGM2_isPlayingPCM`: 12 disparos, 12
   aceptados, 12 reportados como "sonando". No sale nada por el DAC igual.

### La causa: el sample está PITCHEADO

Parseando los VGM directamente:

| | disparos de sample | cambios de frecuencia del stream | frecuencias distintas |
|---|---|---|---|
| Fire con samples | 71 | **72** | **11** (12.713 … 32.000 Hz) |
| Fight con samples | 82 | **83** | **16** (13.468 … 26.937 Hz) |

Los dos temas manejan el DAC con **comandos de stream** y le cambian la
frecuencia de reproducción casi en cada golpe: la batería está afinada por
nota. **XGM2 toca PCM a UNA sola frecuencia fija**: ~13,3 kHz, o 6,65 kHz a
media velocidad, elegible por canal y nada más.

`xgm2tool` no puede representarlo y lo dice, aunque sin fallar:

```
Sample #0 added  [0-1E09]  len: 1E0A  rate: 0 Hz
Sample #0 changed  rate: 0 --> 16017 --> 14270 --> 12713 --> ... --> 28539
Command stream rate Stream freq removed at 0.0
Command ignored: 66
```

Las opciones `-di` y `-dd`/`-dr` de xgm2tool, que existen justamente para
"PCM not properly extracted", no cambian el resultado (probadas las tres
combinaciones: mismo `PCM data size: 5888`, mismos comandos ignorados).

### Qué necesitaría el VGM para poder usar samples

- **Una sola frecuencia de reproducción para el sample**, idealmente **13.300 Hz**
  (o 6.650 si se quiere gastar la mitad de ROM). Sin cambiarla por nota.
- Si hacen falta varias alturas, cada altura tiene que ser un **sample aparte**
  ya renderizado a esa altura. XGM2 soporta hasta ~248 samples por tema, así que
  entran de sobra; lo que no soporta es repitchear uno solo.
- Y conviene dejarlos **por debajo del 100% de fondo de escala** (50-70%),
  porque el canal PCM de la música comparte los mismos 8 bits del DAC con los
  dos canales de SFX del juego y la suma recorta.

Mientras tanto quedan los temas FM+PSG, que es lo que había.

---

## 17 de septiembre de 2026 (cont. 2) — El HUD de 1-2 jugadores, como el arcade

Pedido de Gustavo, con captura del arcade: barra de vida más grande, vidas
mostradas distinto, sacar los retratos del HUD de partida (que vuelvan sólo al
elegir tortuga en un continue), y que en 1 jugador el marco vacío del P2 diga
"PULSE START" y permita al segundo joystick sumarse en plena partida.

### El truco que hace que entre todo: el marco baja 4 píxeles

La barra alta no entraba sin comerse la fila del puntaje… hasta que Gustavo
señaló lo obvio: *"¿no se puede colocar las barras un poco más abajo? yo le veo
espacio"*. Tenía razón, y midiendo el arte (`hud_1p.png`, 72x32) se ve por qué:

| | dónde está |
|---|---|
| borde superior de la caja | y 0..2 para x ≥ 29; y 9..11 bajo la pestaña del "1UP" |
| borde inferior | y 28..31 |
| **interior útil a la derecha** | **y 4..27 = 24px = 3 filas de tiles** |

24 píxeles de interior, pero **arrancando en y=4**, que no es múltiplo de 8 — y
el contenido del HUD son tiles de BG_A, así que tiene que caer en la grilla.
Corriendo el marco a **y=4** (`HUD_FRAME_Y`), esas 24 filas caen exactamente en
las filas de tile 1, 2 y 3:

- **fila 1** (y 8..15) → el puntaje, alineado a la derecha, cols 4..7
- **filas 2-3** (y 16..31) → la **barra de 32x16** y el **dígito de vidas**

Cero pérdidas: la barra duplica su alto, las vidas se agrandan y el puntaje
sigue donde estaba. El marco asoma 4px más abajo sobre el nivel, y no se nota.

### Arte nuevo, generado (`tools/gen_hud_bar.py`)

- **`hp_bar.png`** pasa de 32x88 (11 frames de 32x8) a **32x176** (32x16). Diez
  segmentos de 2px con separador negro, como el arcade. El degradé sale del
  arcade (azul oscuro → blanco) traducido a PAL1, que no tiene azul oscuro:
  **lavanda → cyan → violeta claro → blanco**, que además sube parejo en
  luminancia (137 → 150 → 166 → 214).
- **`lives_digits.png`** (8x160): los diez dígitos en **verde**, de 8x16, para
  reemplazar el `x3` con la fuente del HUD. Se arman estirando el glifo de
  `hud_font` **2x exacto**. Repartir las filas extra "donde caiga" quedaba
  horrible: el 3 salía con la barra del medio gordísima.

Los dos se dibujan con la misma técnica de streaming que el fuego: un bloque de
VRAM de fondo por jugador y un DMA cuando cambia. El bloque pasa de 4 a
**`HUD_VRAM_PER_PLAYER` = 10 tiles** (8 de barra + 2 del dígito), y los tres
niveles ya lo calculaban con la constante, así que no hubo que tocar cuentas.

### Los retratos, sólo cuando hacen falta

`hudInit()` ya no los crea. Aparecen con `hudPortraitShow()` y se sueltan con
`hudPortraitHide()` **sólo mientras alguien elige tortuga**: al continuar, y
cuando el P2 se suma. Son 16 tiles de sprite cada uno que antes se pagaban toda
la partida. La pantalla de selección de personaje sí los quiere fijos: para eso
está `hudInitPortraits()`, que llama sólo ella.

### El P2 se suma en plena partida

Con un jugador, el marco del P2 **se crea igual** y adentro parpadea
"PULSE / START" — en dos líneas, porque el interior son 7 columnas y
"PULSE START" son 11 caracteres. Van en las **filas 2 y 3**, no en la 1: a la
altura de la fila 1 el arte todavía tiene la pestaña del "2UP" sobre las
columnas 1-2 y se comía media palabra (probado en emulador).

Si el joystick 2 pulsa START, ese mismo marco se vuelve un mini selector:
izquierda/derecha cambian el retrato (que aparece en el borde derecho, el hueco
que quedó libre) **saltándose la tortuga del P1**, y START confirma. **El nivel
no se pausa** — el P1 sigue jugando, como en el arcade.

`p2JoinPoll()` sólo devuelve el personaje elegido el frame en que se confirma;
**dónde aparece el jugador nuevo lo decide cada escena**, porque cada nivel
tiene sus propios límites. Está enganchado en los tres: `showScene11`,
`showScene12` y `showScene21`. El P2 entra al lado del P1 con las vidas y la
barra del estado persistente (`vidasIniciales`, 3 por defecto).

### Verificado en el emulador

- 1 jugador: marco P1 con barra alta + dígito verde de vidas + puntaje, marco
  P2 con "PULSE START" parpadeando, y **ningún retrato**.
- START en el joystick 2 → retrato en el borde derecho, izquierda/derecha
  cambian de tortuga saltando la del P1, START confirma → la segunda tortuga
  entra al nivel y su HUD se llena.
- 4 jugadores: los cuatro marcos con la barra nueva y el dígito verde.
- Pantalla de selección de personaje: sigue con sus retratos.

### Pendiente

Si el P2 se queda sin continues y queda definitivamente fuera, el marco **no**
vuelve a ofrecer "PULSE START": para eso habría que bajar `nPl` a 1 en caliente
y no vale la pena hasta que se pruebe el resto.

---

## 17 de septiembre de 2026 — La cámara del 2-1: los cuatro escalones

El nivel 2-1 nunca terminaba. El mapa no llegaba a mostrarse hasta el final, así
que la condición de fin de nivel (`cameraX >= LVL21_CAM_X_MAX && pies >=
LVL21_END_X`) no disparaba jamás. Y durante todo el descenso asomaba una banda
negra pegada al borde derecho de la pantalla.

Gustavo marcó sobre el mapa, con cuatro flechas negras, los puntos donde la
cámara tiene que hacer **tope**. Resultó que eso no había que agregarlo: ya
estaba en la geometría del arte, sólo que mal calculado y sin poder cumplirse.

### Bug 1: el índice 0 del rip también es negro

El corredor de cámara se calcula pidiendo que el viewport de 320x224 **no tenga
un solo píxel sin arte**. Pero el ripeo usa el índice 0 (el transparente) además
como color negro: los contornos de los techos, las juntas de 2px entre
edificios y la diagonal del alero del final del nivel están dibujados con él. En
pantalla se ven bien —el VDP pinta el índice 0 con el color de fondo, que es
negro— pero el generador los contaba como agujeros. Por eso el techo del
corredor se clavaba en `camX=2118`, 122px antes del final.

Ahora el corredor se decide sobre una máscara con los huecos finos cerrados
(`close_holes`): un píxel vacío cuenta como cubierto si tiene arte a menos de
24px a izquierda **y** derecha de su fila, o arriba **y** abajo de su columna.
Eso tapa contornos, juntas y aleros; las zonas realmente vacías del PNG miden
cientos de píxeles y siguen contando como vacías. **Los píxeles del PNG no se
tocan**: esos negros se siguen viendo negros. Con eso el techo llega a 2240 =
`LVL21_CAM_X_MAX` y el nivel termina.

### Bug 2: la banda negra no era transparencia, eran celdas sin sección

El fondo se streamea por tiles: el generador parte el nivel en secciones y el
runtime tiene en VRAM sólo las que la cámara usa. Para repartir las celdas en
secciones, el generador **simulaba una trayectoria de cámara** — la que va
pegada al piso del corredor. En la partida real el jugador empuja a la derecha y
la cámara va pegada al **techo**, así que dibujaba columnas que la simulación
nunca había visto: ésas quedaban con valor 0 en el tilemap, o sea tile 0, o sea
negras.

El generador ya no simula ningún camino. Calcula la **envolvente de todos los
recorridos posibles**: como `camX` y `camY` sólo crecen y el corredor los acota,
para cada fila de plano hay un intervalo de columnas posible, y de ahí sale
exactamente qué celdas puede llegar a dibujar el runtime, con qué progreso
mínimo se le pueden pedir y hasta qué progreso pueden seguir visibles. La
verificación del ring de VRAM se hace contra eso, que es una prueba mucho más
fuerte que la anterior.

### Los cuatro escalones

El techo del corredor no es una rampa: es una **escalera**, y sus peldaños son
exactamente las flechas de Gustavo.

| camY | tope camX |
|------|-----------|
| 32..103 | 1344 |
| 104..223 | 1416 |
| 224..343 | 1544 |
| 344..383 | 1633 |
| 384..416 | 2240 (fin del nivel) |

Lo que faltaba era el **piso**: el que sale del arte es bajísimo (1254..1304
durante todo el descenso), así que la cámara podía bajar pegada a la izquierda.
Ahora el piso de cada peldaño es el **tope del peldaño anterior**. Como `camY`
ya tenía el freno de no adelantarse a `camX`, las dos cosas juntas dan el
recorrido del arcade: la cámara avanza hasta el tope del escalón y se clava, el
jugador queda topado contra el borde derecho, y la única forma de seguir es
**bajar**; recién ahí el techo sube al peldaño siguiente.

Y de paso es lo que hace que entre en VRAM: con el piso pelado, la envolvente
pedía 960 tiles de fondo contra los ~770 que hay.

### De yapa: el ring y los sprites se estaban pisando

`SPR_initEx` tenía el número escrito a mano (616). Cuando el HUD pasó de 8 a 10
tiles por jugador (16/09) ese número quedó viejo y el ring del fondo y el motor
de sprites se solapaban 12 tiles. Ahora la cuenta se hace con los propios
`#define`:

    1440 - TILE_USER_INDEX - barras del HUD - LVL21_RING_TILES

Con el ring en 768 y el corte de secciones en 208px de avance quedan **636**
tiles de sprites con 2 jugadores (antes 616, y encima pisados).

También se generan ahora `res/level2_1.res` y `src/level2_1_sections.h`: la
cantidad de secciones cambia con `SEC_SPAN_PX` y escrita a mano se
desincronizaba (quedaron 11 declaradas mientras el script escribía 13).

### Verificado en el emulador

Recorrido completo del 2-1 con 1 y con 2 jugadores: la cámara pasa por los
cinco topes (1344 → 1416 → 1544 → 1633 → 2240), **sin una sola banda negra**, y
el nivel termina con el auto quemado en pantalla.

---

## 17 de septiembre de 2026 (cont.) — Arranque de los jugadores 2..4 y el tema del jefe

### El nivel arrancaba solo

Jugando de a dos, el nivel arrancaba con un scroll que nadie pidió. El P2 nacía
en `x=160` y la franja muerta de la cámara (`CAM_DEAD_ZONE_RIGHT`) es 120: como
la cámara sigue al que más avanzó, en el primer frame ya tenía 40px de
diferencia que corregir. Con cuatro tortugas era peor — el jugador 4 nacía en
`x=240` y el tirón era de 120px.

Ahora los jugadores 2..4 nacen **pegados al P1 y todos dentro de la franja
muerta**: con dos, el P2 en `x=104` (64px de separación); con tres o cuatro,
en 66 / 92 / 118. Los de atrás además se corren un poco en profundidad para no
quedar encimados. Está arreglado en los tres niveles (1-1, 1-2 y 2-1), que
tenían el mismo reparto.

### Fight! vuelve a la versión con samples

Gustavo probó la pelea contra Rocksteady con `Fight con samples (Prueba Gus)` y
**ahí no pasa** lo que pasa con Fire!: los efectos y las voces siguen sonando.
Así que `music_boss` vuelve a esa versión. Fire! se queda en FM+PSG.

Midiendo los dos VGM con un parser propio de comandos de stream, los números
quedaron claros (y son los que se le pasan al encargado de la música):

| | bloque PCM | starts | cambios de frecuencia | frecuencias distintas |
|---|---|---|---|---|
| Fire! (FM+PSG) | — | 0 | 1 | 32.000 Hz |
| Fire con samples | 7690 B | 71 | 72 | 11 (12.713 .. 32.000 Hz) |
| Fight! (FM+PSG) | — | 0 | 1 | 32.000 Hz |
| Fight con samples | 7690 B | 82 | 83 | 16 (11.326 .. 32.000 Hz) |

O sea: las dos traen **el mismo bloque PCM de 7690 bytes** y las dos **pitchean
la batería** cambiándole la frecuencia de reproducción al stream. XGM2 toca PCM
a **una sola frecuencia fija** (13,3 kHz, o 6,65 a media velocidad), así que esa
información se pierde y los samples no suenan a la altura escrita. Para que
suenen hay que exportarlos a una frecuencia fija y, si hacen falta varias
alturas, usar una muestra distinta por altura.

Por qué una silencia los SFX y la otra no, todavía no está explicado: la
diferencia medible entre las dos es la densidad (71 vs 82 disparos, pero Fire
dura menos) y el rango de frecuencias. Queda anotado por si vuelve a aparecer.

---

## 17 de septiembre de 2026 (cont.) — El jugador 2 no respondía

Gustavo reportó que eligiendo dos jugadores el P1 anda y el P2 no responde, y
preguntó si lo del modo de 4 había desajustado el modo de 2. **Sí, en parte** —
y apareció un segundo problema del mismo origen.

### Lo que estaba mal de verdad

La **selección de personaje** leía `JOY_1` y `JOY_2` a mano, mientras que el
juego usa `playerJoy()`. Con un multitap enchufado los mandos **no** se numeran
`JOY_1..JOY_4` (la tabla de SGDK es `JOY_1, JOY_3, JOY_4, JOY_5` para el puerto
1), así que las dos partes del juego apuntaban a mandos distintos: el P2 no
podía ni elegir tortuga, o elegía con un mando y después jugaba con otro. Lo
mismo el menú de cantidad de jugadores, que leía `JOY_1` pelado.

Arreglado: **todo pasa por `playerJoy()`**.

### Y `playerJoy()` ahora mira qué hay enchufado

Antes elegía una tabla fija según el tipo de puerto. Si quedaba un multitap
conectado de cuando se probó el modo de 4, el jugador 2 caía en la segunda
ranura del tap aunque su mando estuviera en el puerto 2 de la consola.

Ahora arma la lista de índices que **pueden** tener mando (según el tipo de cada
puerto) y descarta los que `JOY_getJoypadType()` reporta vacíos; los jugadores
se reparten sobre los que quedan, en orden. Si la detección fallara, cae en la
tabla de antes. Así da igual qué haya enchufado.

### Nota de método: la trampa del emulador

Medio camino de diagnóstico se fue en una pista falsa mía: el
`~/.mednafen/mednafen.cfg` de estas pruebas tenía `md.input.multitap 4way` de
cuando se probó el modo de 4 tortugas. Con eso SGDK reporta
`PORT_TYPE_EA4WAYPLAY` en los dos puertos — que es lo correcto, no un falso
positivo — y el puerto 2 directo queda apagado. Llegué a escribir un parche
para "deshacer" esa detección tocando los registros de los puertos a mano: **se
revirtió**, porque el diagnóstico estaba mal y encima dejaba muertos los dos
mandos. Queda anotado: antes de culpar a SGDK, mirar `md.input.multitap`.

### Verificado en el emulador

Con `md.input.multitap none` y con `4way`, en los dos casos:

- selección de personaje: el mando 2 mueve el cursor del P2 y confirma;
- nivel 1-1: el mando 2 mueve a la segunda tortuga.

---

## 18 de septiembre de 2026 — Música en la cinemática de presentación del nivel 1

La cinemática del rescate de April (`SCENE_CINEMATIC_FIRE`) no tenía música: sólo
los dos voice-overs de los globos. Ahora entra el tema de la intro arcade
(`music_intro_arcade`, "01 - Opening Demo"), **justo cuando termina el voice-over
"Hang on, April"**.

### El frame exacto

Medido sobre el WAV de origen (`res/audio/hang_on_april.wav`, mono 11025 Hz,
9030 muestras): dura **0,819 s = 24,6 frames** de cinemática (30 fps, 1 frame =
2 VBlanks). Arranca en `T_BAL_HANG_IN` (58), así que la voz se apaga en el 82,6.

```c
#define T_MUSIC_IN  (T_BAL_HANG_IN + 26)   // 84
```

Dos frames de respiro, y todavía con el globo en pantalla (sale en
`T_BAL_HANG_OUT`, 86). Verificado grabando el audio del emulador: el VO va de
34,05 a 34,65 s y la música entra en 34,70 — **0,05 s después**.

### Sigue sonando durante el título

La música arranca a mitad de la cinemática y tiene que seguir durante el título
del nivel, como en el arcade. Para eso la salida de la cinemática y la entrada
de `showScene11Title` usan `clearSceneEx(TRUE)` (keepAudio) en vez de
`clearScene()`, que hace `XGM2_stop()`. La corta el `clearScene()` final del
título, ya con la pantalla en negro, antes de que el nivel ponga `music_level1`.

### Con loop

Primera versión con `XGM2_setLoopNumber(0)`: quedaban **3,1 s de silencio** en la
cola del título, porque desde `T_MUSIC_IN` hasta que arranca el nivel pasan
18,4 s y el VGM dura 15,08 s. El tema trae punto de loop (`loopSamples` =
470400 = 10,67 s), así que se pasó a `-1` y repite solo. Medido de nuevo: 17,95 s
de música continua y sólo 0,6 s de negro entre el título y el nivel.

Recordatorio de siempre: **`XGM2_setLoopNumber` va ANTES del `play`** — el driver
latchea el número de loops en el instante del play.

---

## 18 de septiembre de 2026 (cont.) — La dinamita del foot soldier morado

Gustavo dibujó dos animaciones nuevas para el morado y trajo dos sprites más
(`tnt.png` y `explosion.png`, los dos con la paleta del morado). La **anteúltima**
animación — tirar un cartucho de dinamita — va en el **1-1, en la escalera**.

Es un ataque **guionado**: lo tira **un solo** foot soldier, **una sola vez**, y
cae **siempre en el mismo punto**. No es una habilidad de la IA.

### Dónde entra

En la **zona 2** del 1-1, que es justo donde la cámara queda clavada en
`cameraX = 300` y la escalera del fondo (x de mundo 505..620 sobre
`bg01_final.png`) ocupa la mitad derecha de la pantalla — el mismo encuadre que
las capturas del arcade. El dinamitero se suma a la oleada de esa zona y **pide
su VRAM primero**, misma regla que se usó con los robots del final.

| | |
|---|---|
| el que tira | x 508, lane 142 (el pie de la escalera), mirando a la izquierda |
| cae en | x 420, lane 165 (media pantalla, a la altura donde se pelea) |
| vuelo | 42 frames, arco de 72px sobre la recta |
| explosión | 7 frames x 6 ticks = 0,7 s |
| daño | **2 barras**, sólo a las tortugas, un golpe por jugador |

Después de tirarlo pasa a `CHASE` y pelea como cualquier otro morado. El flag se
apaga al soltar el cartucho: no vuelve a tirar en toda la partida.

### La trampa del sheet: rescomp borra las filas vacías

El sheet nuevo (832x1440, 13x18 frames de 64x80) perdió el punto de 2x2 px que
el viejo tenía en la **fila 14** (el agarre por la espalda, todavía sin dibujar).
**rescomp elimina las filas 100% transparentes**, así que sin ese punto las de
abajo se corren una y `ENEMY_ANIM_VOLTERETA` (15) terminaba reproduciendo la
dinamita. Verificado mirando los símbolos generados: faltaba
`foot_soldier_animation14`.

Solución igual que con el blanco: `tools/gen_foot_purple.py` genera
`foot_soldier_purple_gen.png` a partir del sheet de Gustavo (que **no se toca**)
volviendo a poner el punto. El `.res` declara el generado. El script es
idempotente: si algún día la fila 14 tiene arte, no toca nada.

### Detalles del vuelo

El cartucho usa la misma convención que el salto del jugador: `y` es la **lane**
(interpola de la del que tira a la del punto de caída, así pasa por delante o
por detrás de los sprites como corresponde) y `z` es una altura **puramente
visual**. La altura es una recta de la mano (56px sobre los pies) al piso **más**
una parábola de 72px — la misma cuenta del arco de la cinemática.

Sale de la mano en el **frame 11** de la animación (tick 88 de 104): entre el
frame 10, donde el TNT todavía está dibujado en el sprite, y el 11, donde ya no
está.

### Dos cosas que hubo que corregir probando en emulador

- **Prioridad alta.** El fuego del primer plano del 1-1 es un plano de alta
  prioridad y se comía media explosión. El cartucho y el estallido van con el
  bit de prioridad puesto, por encima de todo el fondo.
- **La hitbox se mide contra el CUERPO.** Con el test contra el punto central del
  jugador, parado al borde del estallido quedaba afuera por 2px (frame de 104px,
  centro a 42px del foco contra un radio de 40). Ahora suma
  `PLAYER_BODY_HALF_W`.

### VRAM

El cartucho (9 tiles) y la explosión (64) se crean y se liberan **en runtime**, y
nunca conviven: al tocar el piso se libera el del TNT y se pide el de la
explosión, que se suelta sola al terminar la animación. Si `SPR_addSprite`
devolviera NULL el ataque igual vuela y hace daño — sólo no se vería.

### La otra animación

La **última** (salir por la alcantarilla, 6 frames) queda declarada como
`ENEMY_ANIM_MANHOLE` pero **sin usar**: falta engancharla con la tapa voladora
(`tapa_voladora.png`).

### Ajuste de posición y orientación (mismo día)

Gustavo pasó un montaje con el sprite pegado donde lo quiere. Localizándolo
dentro de la captura por correlación contra el sheet — con la cámara clavada en
300, que es la de la zona 2 — dio **origen de frame en pantalla x=187, pies en
y=132, SIN espejar**. O sea mundo **x=487** (antes 508) y 10px más arriba.

Dos cosas que salieron de ahí:

- **La animación de la dinamita está dibujada mirando a la IZQUIERDA**, al revés
  que el resto del morado (que mira a la derecha y se espeja con `dir = -1`). El
  guante dorado va adelante, a la izquierda, y el brazo que tira sale hacia
  atrás, arriba a la derecha. Así que este spawn va con **`dir = +1`, sin
  espejar**. Estaba al revés y el guante quedaba del otro lado.
- **La altura la hace `jumpZ`, no la lane.** La lane sigue siendo
  `ENEMY_LANE_TOP` (142) para que la IA y las colisiones sean las de siempre, y
  el sprite se dibuja 10px más arriba: eso es lo que lo pone sobre el escalón.
  Al soltar el cartucho el offset baja de a 1px por frame, así que **se baja de
  la escalera mientras se recompone** y no pega un salto al pasar a `CHASE`.

---

## 19 de septiembre de 2026 — Fuera el PNG intermedio del morado

Gustavo arregló a mano un frame del walk del foot soldier morado (fila 1,
frame 3: la capucha se despegaba de la cabeza), recompiló, y **seguía saliendo
roto**.

No era su arreglo: **el `.res` no compilaba su sheet**. Compilaba
`foot_soldier_purple_gen.png`, el intermedio que generaba
`tools/gen_foot_purple.py`, y ese había quedado del día anterior. Se ve en las
fechas: su sheet del 19/09, el generado del 18/09.

El intermedio existía por una sola razón: **rescomp borra las filas 100%
transparentes**, y la fila 14 (el agarre por la espalda, todavía sin dibujar)
está vacía. Si se va esa fila, las de abajo se corren una y
`ENEMY_ANIM_VOLTERETA` (15) termina reproduciendo la dinamita. El script no
hacía otra cosa que volver a ponerle un punto de 2x2 px a esa fila.

**Se eliminó el paso.** El punto va ahora en el sheet de Gustavo (índice 9, x
20..21, y 59..60 del frame 0 de la fila 14) y el `.res` declara su archivo
directo:

```
SPRITE foot_soldier "sprites/foot_soldier_16colors_purple.png" 8 10 FAST 8
```

Borrados: `tools/gen_foot_purple.py` y `res/sprites/foot_soldier_purple_gen.png`.

La ROM resultante es **byte a byte idéntica** a la anterior — el arte es el
mismo, lo único que cambió es qué archivo se compila. Y las 18 animaciones
(`foot_soldier_animation0` .. `17`) siguen estando todas, sin huecos.

> **Regla que queda:** la fila 14 del sheet del morado **no puede quedar 100%
> transparente**. Para chequearlo, en `out/symbol.txt` tienen que estar
> `foot_soldier_animation0` hasta `foot_soldier_animation17` sin faltar ninguno.
> El día que se dibuje el agarre, el arte tapa el punto y el tema se cierra
> solo.
>
> Mismo cuidado con el BLANCO, que sí sigue teniendo generador
> (`tools/gen_foot_white.py` → `foot_soldier_white_gen.png`): ese repinta un
> parche del piso que traía el rip, así que no se puede eliminar igual. **Si se
> actualiza el sheet del blanco, hay que volver a correrlo.**

---

## 11/10/2026 — Scene 2: utileria de la calle y ventanas del arcade

Video nuevo en `gameplayARCADE/tmnt.avi` (SCENE 2 desde 3:07, frame ~11134;
320x224 sin escalar, ~59,19 fps). Es el mismo recorrido que el anterior
recapturado, asi que el guion de oleadas del 03/10 sigue valiendo; lo que se
agrego es todo lo que el arcade dibuja ENCIMA del fondo.

**Como se midio.** Cada frame calza 1:1 dentro del rip del nivel
(`511372.png`, mismas coordenadas que `Stage 2-_16_colors_v2.png`): un
template matching del frame sin el HUD da la camara del arcade en cada frame,
y con la camara, la posicion de mundo de cualquier sprite. En la bajada de la
esquina el matching da un error mas alto porque el rip tiene una zona sin arte
(rosa) que entra en cuadro, pero la posicion es correcta; ahi se trackeo
frame a frame con busqueda local.

**Nuevo modulo `src/street_2_1.c/.h`** + `tools/gen_level2_1_props.py` (genera
los PNG de `res/sprites/l21_*.png`, declarados al final de `res/props_2_1.res`):

| Cosa | Mundo | Notas |
|---|---|---|
| Ventana del frente | (238,33) | la rompe el morado del E1 (frame 11272) |
| Robodyne 1/2/3 | (1624,112) (1656,144) (1688,176) | 17476 / 17488 / 17800. La 3 ya esta rota en el fondo de 16 colores |
| Edificio K 1/2 | (1752,240) (1784,272) | 18207 / 18231. La variante de marco gris no vino como PNG: sale del rip |
| Hidrante 1 | cuerpo x 430, top 137, pies 182 | frente a "Electronics" |
| Hidrante 2 | cuerpo x 1278, top 189, pies 234 | |
| Cartel "Stunner" | colgado (1964,416), tirado (1970,552) | se cae en el 19045 con los 2 amarillos del andamio |
| Chica en skate | pies y=195, 2 px/frame a la izquierda | entra con la camara en 1179 (16716) |

- **Ventanas:** `L21K_WINDOW` ahora lleva el indice de la ventana. El soldier
  aparece con los pies en el alfeizar, cae pateando hasta el pie de la pared y
  la ventana queda rota (sprite PAL0 con solo el vidrio: lo que era igual al
  fondo se hizo transparente, 20-36 tiles). Si la camara ya paso la ventana,
  entra caminando por la derecha (para no trabar la oleada).
  Eventos corregidos: E1 (ventana del frente), E15 cam 1370 (Robodyne 1 y 2),
  E17 cam 1411 (Robodyne 3 + un amarillo por la 2), E18 cam 1490 (las dos del
  edificio K), E20 cam 1860 (cartel).
- **Hidrantes:** solidos como los parquimetros. Un golpe los abre: sale la
  tapa con el chorro (mata al soldier que toca) y queda el rocio en loop (saca
  1 de vida cada 40 frames a quien este delante). El agua sale alejandose de
  la tortuga. El rocio cuesta ~67 tiles: si no hay VRAM se sigue viendo el
  quieto hasta que haya.
- **Cartel:** colgado (112 tiles, solo cerca de camara) -> cae -> tirado. Al
  tocar el piso saca una barra a la tortuga que este debajo.
- **Chica en skate:** paleta propia en PAL3 (la de la TV, ya terminada). Si
  una tortuga le pega: grito de April (`scream_april`, CH3) y pasa al frame
  agachada; sigue patinando hasta salir por la izquierda.

Compilado con `m68k-linux-gnu-gcc` contra los headers de SGDK y `rescomp`
corrido sobre `props_2_1.res` (sin errores). **Falta probarlo en emulador.**

**Ajustes (misma noche):**
- Los hidrantes se abren al **segundo** golpe. El primero los sacude 8 frames
  y suena el golpe. Cada swing cuenta una sola vez (flanco por tortuga): sin
  eso un ataque de varios frames sumaba los dos golpes de una.
- Sprites del hidrante limpios: `clean()` en el generador borra las manchas
  sueltas sin colores de agua (el borde del cuerpo del frame vecino y restos
  del frame de arriba se colaban en las celdas del rocio) y las gotitas de
  1-2 px aisladas a mas de 10 px de todo.
- E21 (el de atras del taxi) ya no entra caminando: es un **tercer tirador de
  dinamita** (`L21K_TNT` arg 2). Se asoma en x 2205 con los pies a 536 (lane
  548 + jumpZ 12, como el de la puerta amarilla), el cartucho cae en
  (2222,586) y despues baja a pelear. Dispara con la camara en 2025.

**Mas ajustes (11/10):**
- Tirador del PILAR (el 2do, frente a la tele) 8 px a la izquierda (centro
  592) y el del taxi 8 px a la derecha (2213), para que queden contra el borde
  del pilar y del taxi. El de la puerta amarilla queda como estaba (363).
- El rocio del hidrante abierto es **solo estetico** (ya no pega). La tapa con
  el chorro sigue matando al soldier que toca.
- **Salida por la alcantarilla:** con Bebop derrotado el nivel no corta en
  seco. Cada tortuga en juego termina lo que estaba haciendo, camina (si esta
  a mas de 96 px en X o 40 en profundidad) hasta un punto a 72 px de su lado
  de la 5ta boca de tormenta y 24 mas al fondo, salta en arco (48 frames, 56 px
  de alto) y se hunde con la primera parte de la anim 21 (sin dano y sin
  volver a salir). Saltan de a una. 90 frames de calle vacia y el jingle.
  API nueva en player.c: `playerExitJumpStart/Step`, `playerManholeEnter`,
  `playerManholeGone` (mhPhase 4).
- **Vida extra cada 100 puntos** en GAME LEVEL NORMAL (no en ARCADE), con tope
  de 9 (las vidas del HUD son un digito). Va en `addPlayerScore`, asi que vale
  para todo el juego.

### 1-2 (sala de April): oleadas revisadas con el video nuevo (11/10)

La sala va del frame ~6290 al ~7880 de `gameplayARCADE/tmnt.avi`; la camara
se midio frame a frame contra `bg_nivel1_2.png` y los enemigos se contaron por
color (morado / blanco / naranja). El arcade es mucho mas corto de lo que
teniamos (la cola anterior salia de un video viejo):

- **Sala A:** solo los 2 morados del arranque, entrando juntos y caminando por
  la derecha (antes el primero nacia ya dentro de la pantalla y despues
  entraban 6 morados mas). Se saco `l12RoomA`.
- **Oleada B:** 2 blancos de la espada por la izquierda (uno por lane) y
  **1 naranja del FUSIL** por la derecha (`ENEMY_TYPE_FOOT_SOLDIER_GUN`, primera
  vez que se usa en un nivel). Ni naranjas de shuriken ni morado.
- **Final:** con la camara en el tope (120) entra 1 morado por la izquierda y
  la camara queda clavada; recien cuando cae emerge el taladro de Rocksteady.

### Robot del latigo (final del 1-1) revisado con el video (11/10)

Pelea en los frames ~4990-6150 de `gameplayARCADE/tmnt.avi`, camara fija; el
robot se siguio frame a frame por diferencia contra un fondo mediano.

- **Rueda a ~2,75 px/f** (era 2) con la anim de rodar [12]; tramos de ~72
  frames (era 120), se da vuelta en el borde o al pasar a la tortuga.
- **Las chispas de la rueda (anim [3]) son del FRENO**, no del arranque:
  18 frames derrapando con la velocidad bajando a 0; despues gira si la
  tortuga quedo atras y espera hasta completar los 48 del freno.
- **Eleccion del ataque por distancia:** cerca (<= 150 px) y alineada, latigo
  3 de 4; lejos, laser 3 de 4 (era 50/50).
- **Laser:** sale con el ultimo frame de la anim [9] (antes el aro, el rulo y
  la flecha) y viaja a **8 px/f** (era 3,5).
- **Golpeado:** sale despedido en arco (30 frames, 2,5 px/f, 20 px de alto,
  frames 0/1 de la anim [10]), queda tirado 14 frames (frame 2) y vuelve a
  rodar hacia la tortuga. El golpe final hace el mismo arco y explota en el
  piso.
- **Se le puede pegar siempre** salvo saliendo del suelo, despedido,
  explotando o con una tortuga enganchada (antes solo mientras rodaba; en el
  video casi todos los golpes entran con el robot frenado o atacando).
- Globo "Do not resist us" al enganchar (robot_resist_bubble, level1.res),
  cortado de la hoja de globos del arcade con tools/gen_globos.py.

**Hoja con todos los globos del arcade** en `res/images/globos/globos_arcade.png`
(38 globos de 64, 96 y 128 px de ancho). `tools/gen_globos.py` corta los que
se pidan y los remapea a PAL1 (relleno 11, borde 9, texto 8, sombra 7): para
sumar uno, agregar su caja a `GLOBOS` y declararlo en el `.res` del nivel.

### Pizza de la cornisa (2-1, 11/10)

`res/sprites/pizza.png` (4 frames: cerrada, abriendo, abierta con "ENERGY")
-> `tools/gen_level2_1_props.py` -> `l21_pizza.png` (40x48 x4, PAL0, alineados
por el borde izquierdo de la caja). Medida en el video: la caja esta sobre la
CORNISA de los portones, celda en mundo (1238,46), caja x 1242..1273 apoyada en
y=92. La tortuga que la toca recupera toda la vida (`health = PLAYER_MAX_HEALTH`);
la caja se abre (8 frames por cuadro), queda abierta con "ENERGY" 68 frames y
desaparece. Una sola vez, sin tiempo limite (video: tocada en 16456, se va en
16544). Vive en `street_2_1.c` (pizzaUpdate).

### Voice over del 2-1: pizza, dialogo con Bebop y "dine on turtle soup" nueva (11/10)

- WAVs nuevos (llegaron bajos, pico ~45% / rms 5-9%): recortadas las puntas y
  ganancia hasta rms 22% con rodilla tanh desde el 80%, como dinne_turtle. Los
  originales quedan como `*_orig.wav`. Declarados en `audio.res` (con la
  medicion): `pizza_time_vo`, `youre_dead_vo`, `any_prettier_vo`,
  `shut_your_mouth_vo`. `dinne_turtle.wav` reemplazada por la toma completa
  (2,77 s); la tele se adapta sola (mide con sizeof).
- Globos nuevos de la hoja del arcade (`tools/gen_globos.py`, PAL1):
  `pizza_time_bubble`, `youre_dead_bubble`, `any_prettier_bubble`,
  `watch_mouth_bubble` (en `props_2_1.res`). La cola de los de 64 px esta en
  x=39 y la de los de 96 en x=71 (medido en los PNG; el del robot usaba 45).
- **"Pizza time!"**: video frame 16173, camara en 990 (la caja ya entera en
  pantalla): globo en mundo (1199,65) con la cola sobre la caja, 64 frames, y
  la voz. Una sola vez (street_2_1.c).
- **Dialogo con Bebop** (video 20212-20543): a los 13 frames de que Bebop
  pisa la calle (y despues de su grito de entrada) "You're dead, shell-brain";
  la tortuga mas cercana contesta "They aint getting any prettier!" y Bebop
  cierra "Watch your mouth, slime ball!!" (es la voz shut_your_mouth). Cada
  frase entra 17 frames despues de que termina la voz anterior; globos de
  63 / 95 / 61 frames arriba de quien habla. La pelea sigue mientras hablan.
  Voces en CH3. Se corta si Bebop muere (level2_1.c, dlgUpdate).

### Sonidos, ratas de la cloaca, mordida del Mouser y cartel HIT BUTTONS (18/10)

- **car_highway / elevator_tecnodrome** (llegaron mono 8-bit 16 kHz y bajos):
  `tools/gen_sfx_arcade.py` los deja en `audio/gen/`. El auto de la autopista
  (5-1) suena una vez cuando su centro cruza el borde izquierdo de la pantalla
  (`CAR_SFX_X`, CH3). El ascensor del Technodrome (8-1) suena en LOOP por CH2
  mientras dura `PH_RIDE`; si algo le pisa el canal se vuelve a disparar y se
  corta al llegar abajo (o al salir del nivel en pleno viaje).
- **Ratas decorativas del sewer** (`swRat`, level3_1.c): `rat.png` (RGBA) pasado
  a PAL0 por `tools/gen_sewer_rat.py` -> `sewer_rat.png`. Tres ratas por la base
  de la pared (y 124 del fondo) en la primera parte: entran con la camara en
  40 (derecha), 170 (izquierda) y 320 (derecha), frenan 1 o 2 veces y salen por
  el otro lado. Sin colision, detras de todos.
- **Mordida del Mouser**: fila 25 nueva en `leo_new_13x13.png`
  (`ANIM_MOUSER_BITE`). La hoja llego de 2695 px de alto (la fila nueva media
  95 px, con los pies en 87): se bajo 8 px para que los pies queden en 95 como
  el resto y se completo a 2704 (26 filas). Original en
  `res/sprites/players/orig/`. Ojo: `tools/gen_players_new.py` no conoce esta
  fila. `playerMouserGrab` (GRAB_TYPE_MOUSER): cada boton avanza un frame; al
  zafar, la rata sale despedida hacia afuera, cae del brazo en arco
  (`zThrow`, `RAT_THROW_H`) y muere. Sin la fila (las otras tortugas): ANIM_HELD.
- **hit_buttons.png** (chars.res, PAL1): arriba de la cabeza mientras un foot
  soldier la agarra por la espalda (`hitButtonsUpdate` en player.c), dos frames
  alternados cada 10 cuadros. Solo existe durante el agarre (40 tiles).

### Scene 3-1 Central Park con nieve: prueba del fondo del artista (21/10)

- Fuente: `res/images/lvl_central_park/FASE CENTRAL PARK_TESTE CORES-sheet.png`
  (2048x234, una paleta de 15 colores). `tools/gen_level_snow.py` la completa a
  240 (repite las 6 filas de abajo), deja VACIAS las 32 de arriba (debajo del
  HUD en WINDOW no se ven nunca con la camara en y 0..16) y arma los BIN del
  formato ancho, los 8 tiles de los copos y el patron de nieve
  (`src/level_snow_bg.h`). Recurso: `res/level_snow.res` (153 KB de ROM).
- **Tiles**: 4420 unicos y **peor caso 1075 en 42 columnas** (el piso nevado
  solo, 546). Es lo mas caro del juego (cloaca 861). Probado unificar tiles
  parecidos: con 1 de cada 6 celdas cambiadas el peor caso apenas baja a 1104
  -- en una pantalla casi ninguna celda se repite (1158 de 1260). El arte
  definitivo tiene que reusar tiles (sobre todo el piso).
- **Motor**:
  - `stage_bg`: indice del formato ancho de 12 a **13 bits** (`SBG_RAW_INDEX_MASK`
    0x1FFF; el bit 12 no lo usaba ningun mapa, verificado), `SBG_MAX_TILES`
    3072 -> 4480 y `SBG_MAX_SLOTS` 896 -> 1088 (+~4 KB de RAM estatica).
    `tools/stage_raw.py build(..., max_tiles=)`.
  - `stage_level`: relleno de BG_A (`aPat`, `aPatW/H`, `aPatHigh`) que se
    dibuja una vez en todo el plano, y `stageAOffX/Y` (corrimiento extra del
    scroll de BG_A que pone el nivel). Solo sin primer plano / overlay / capa
    lejana. La nieve cae con el scroll vertical de BG_A y se mece con el
    horizontal: 8 tiles, ningun sprite, prioridad alta (por delante de las
    tortugas).
- `src/level_snow.c` (`showSceneSnow`, reemplaza la pantalla provisoria de
  `SCENE_SNOW`): sin oleadas ni jefe, se gana llegando al final y sigue
  `SCENE_CUT_CITY`. Musica `music_winter`. Franja caminable 144..232.
- **VRAM**: con 1083 slots de fondo quedan ~313 tiles para sprites: entra una
  tortuga con su HUD; la segunda puede no aparecer (sprite NULL, invisible).
- (21/10, mas tarde) **Corregido: no se veian el cielo ni los edificios.** Se
  habian dejado vacias las 32 filas de arriba suponiendo que el HUD las
  tapaba, pero el HUD en WINDOW es transparente fuera de los marcos y el fondo
  se ve detras. Ahora se carga la imagen entera (`HIDE_ROWS = 0`): 4717 tiles,
  peor caso **1158**; `SBG_MAX_TILES` 4736 y `SBG_MAX_SLOTS` 1176. Quedan ~230
  tiles de VRAM para sprites (una tortuga).
- (21/10, mas tarde) **El alto: 232, no 240.** Completar a 240 repitiendo
  filas abajo dejaba bajar la camara 16 px y se perdia el cielo de arriba.
  Ahora se recortan las 2 ultimas filas del arte (234 -> 232): `camYMax` 8,
  piso caminable hasta y 224. 4527 tiles, peor caso **1116** (~270 tiles de
  VRAM para sprites). Los topes de stage_bg (4736 / 1176) siguen alcanzando.
- (21/10, mas tarde) **Oleadas de prueba** en el 3-1: solo morados, de 2, 3,
  4, 5 y 6 (camara clavada en 120, 460, 800, 1140 y 1480), entrando por los
  dos bordes, para medir cuanto banca la VRAM con este fondo. Si un soldier no
  entra, stage_level espera / lo saltea (no se traba).
- (21/10, mas tarde) Con el piso original salian **de a dos** foot soldiers.
  **Piso simplificado**: el piso nevado es un patron que se repite cada ~119 px
  (476 = 4 x 119); como 119 no es multiplo de 8 cada repeticion cae corrida en
  la grilla y no reusa tiles. `gen_level_snow.py` (FLOOR_PERIOD) toma un tramo
  de 120 px del piso del arte (corte en x=276, donde mejor empalma y sin
  objetos) y lo repite exacto; los tiles con colores que no son de nieve (los
  dos canteros: contorno negro, verdes) y uno de margen quedan intactos (172).
  Peor caso **1116 -> 849**, 3120 tiles. Con 240 px queda 1005 y casi no se
  nota; 0 = el arte tal cual. Comparaciones en `Claude outputs/snow_floor_*.png`.
- (21/10, mas tarde) **Resto del fondo simplificado** (`tools/snow_simplify.py`,
  llamado por el generador; SIMPLIFY_TREES / SIMPLIFY_RIVER):
  - arboles + faroles: el sello se repetia cada 74 px EXACTO (100%): unidad
    de 72 sacando 2 columnas del follaje (las que menos se notan, lejos del
    farol). La baranda de arriba (barrotes cada 11) pasa a barrotes cada 12,
    con el poste de cada farol cruzandola. Unidad propia para los tramos A
    (alambrado) y B (baranda baja); los postes grandes del alambrado intactos.
    282 -> 137 tiles por pantalla.
  - agua con alambrado: tramo de 112 px repetido (la malla va cada 14: 112 =
    8 x 14). Pierde las sombras diagonales grandes del agua.
  - agua abierta de los tramos B: tramo de 72 px sin barrotes + barrotes cada
    24 (eran 21). Canteros y cartel intactos.
  - Resultado: **peor caso 670** (las pantallas van de 515 a 670; lo que
    queda es dibujo unico: canteros, cartel, postes), **1622 tiles** en total.
  - Como entra en los topes originales, `SBG_MAX_TILES` vuelve a 3072 y
    `SBG_MAX_SLOTS` a 896 (sin RAM extra). El generador avisa si se pasa. El
    indice de 13 bits queda (no cuesta nada).
  - Comparaciones en `Claude outputs/snow_full_0.png` y `snow_full_1.png`.
- (21/10, mas tarde) Con el fondo simplificado seguian saliendo 3 a la vez:
  ya no era la VRAM sino `STAGE_MAX_ALIVE_1P` (3) / `_2P` (2), iguales para
  todos los niveles. **Campos nuevos `maxAlive1P` / `maxAlive2P` en
  `StageLevel`** (0 = el de siempre, tope MAX_ENEMIES; `aliveCap()` en
  stage_level.c). El 3-1 los pone en **5 / 3** para probar; antes que la VRAM
  (~500 tiles libres de sprites, ~6 morados) aparecen el limite de sprites por
  linea y la CPU.
- (22/10) **Los canteros no se pisan.** Se caminaba por encima (franja
  pareja). El generador mide el borde de abajo de cada objeto del piso (el
  pixel mas bajo que no es color de nieve entre y 137 y 199) y arma
  `lvlSnowWalkTop` (tope de los pies por columna de 8 px, en
  `level_snow_bg.h`): borde + 4 px en sus columnas, 144 en el resto. Con eso
  stage_level los trata como pared desde el costado y solo se pasa por
  delante (tortugas y soldiers).

### Morado: rodea a la tortuga por debajo (22/10)

Antes, el morado que tenia que llegar a la ESPALDA de la tortuga (flanqueo)
caminaba en X mientras se alineaba en Y: si arrancaba del lado de adelante la
atravesaba por su misma lane y todos terminaban en fila de frente.

- **Rodeo** (enemy.c, CHASE del morado): si esta del lado de adelante
  (`eSide == side`), todavia flanqueando, sin cooldown y a menos de
  `MORADO_CIRCLE_RANGE` (96), pasa a `circling`: primero baja a
  `MORADO_CIRCLE_DY` + 0..15 px (sorteado por soldier, `circleDY`: no van
  todos por la misma linea) por debajo de los pies de la tortuga, recien ahi
  cruza, y cuando quedo del otro lado (a `MORADO_CIRCLE_CLEAR` del centro)
  vuelve a la lane y ataca por la espalda. Sin piso abajo (laneBottom) rodea
  por ARRIBA con la caminata normal. Mientras rodea el `flankTimer` no corre
  (rodear tarda mas que los 90 cuadros del timeout). El movimiento vertical
  del CHASE persigue `aimDy` (la Y del rodeo) en vez de `dy`.
- **Animacion**: rodeando por debajo usa la FILA 12 (de espaldas, la que
  llego con la hoja) con el frame A MANO segun donde esta: a la derecha de la
  tortuga el 0 (mira a la izquierda), debajo el 1 (de espaldas), a la
  izquierda el 2. Sin espejar (los frames traen el lado).
- La fila 12 se usaba como "guardia" mientras otro atacaba (y se reproducia
  como un giro): esa espera pasa a la postura de la fila 13 (STANCE).
- Constantes en enemy.h (`MORADO_CIRCLE_*`) para afinar.

### Sombra a los pies de Bebop y Rocksteady (22/10)

- `tools/boss_shadow.py` (`add(grid, cw, ch)`): elipse plana de 5 filas
  pegada al borde de abajo de cada celda (en las dos hojas los pies van ahi:
  es la linea del piso), con el GRIS OSCURO de la paleta compartida (indice
  2, 107/107/107), solo en pixeles transparentes (queda detras). Ancho = lo
  que ocupan las ultimas 10 filas del dibujo + 6 px por lado (24..72). En los
  frames en el aire o tirado sigue en la linea del piso.
- La llaman `gen_bebop_sheet.py` (regenerado: el generador reproducia la hoja
  exacta) y `gen_rocksteady_sheet.py` (necesita scipy, que no estaba en la
  maquina donde se hizo: `rocksteady_boss_gen.png` se proceso UNA vez a mano
  con la misma funcion; si se regenera, sale igual).
- Costo (rescomp): Bebop 77 -> 82 tiles en el peor frame, Rocksteady 68 -> 70.
  Sprites de VDP por frame sin cambios (Bebop 12 -> 11). El garage ya espera
  VRAM para sacar a Rocksteady (`ROCK_VRAM_RESERVE`).
- (22/10) **Nivel mas largo: 2048 -> 2840 px.** `gen_level_snow.py`
  (EXTRA_CYCLES, CYCLE, INSERT_X) inserta una copia de un ciclo entero del
  arte (alambrado con cartel + baranda baja con cantero, x 776..1567, 792 px:
  multiplo de 8) en x=1568, el mismo punto del ciclo siguiente. Las capas
  repetidas (arboles, agua, piso) se rearman despues sobre el ancho nuevo y el
  cielo se rearma con su periodo de 448 px (98,5% igual al original), asi la
  union no se ve. 1712 tiles (+90), peor caso 670 (igual). El ancho sale en
  `LVLSNOW_W` (level_snow_bg.h); el tercer cantero (x 2088..2279) lo toma solo
  la tabla de obstaculos. Las oleadas ahora se reparten en k/6 del ancho
  (`WAVE_X` en level_snow.c).

### Scene 3-1: fondo por capas con PARALLAX (22/10)

El artista paso el fondo con las capas separadas (`res/images/lvl_central_park/`,
2048x224, misma paleta): `skiline city`, `arbusto`, `grade arbusto`,
`rio escuro` / `rio claro`, `grade frente`, `chão`, `itens separados` y el
compuesto `modelo rio escuro` (verificado: las capas apiladas en ese orden lo
reproducen salvo 35 px).

- **Reparto** (el Mega Drive: dos planos + scroll por fila de 8 px; donde dos
  capas se pisan van en planos distintos):
  - BG_B banda 0, filas 0-9: cielo + arboles + baranda de arriba a **1/4**.
    Juntos porque las puntas nevadas (desde y 21) y las cabezas de los faroles
    (y 25) se meten en la franja del cielo sin caer en un borde de 8 px.
  - BG_B banda 1, filas 10-15: el rio a **1/2** (oscuro). La linea 80 (borde
    de la baranda, un solo color) va con el rio.
  - BG_A: el FRENTE (alambrado / baranda baja, piso, carteles, canteros,
    circulos de hielo) con la camara, streameado con el cache de stage_bg.
  - HUD en WINDOW (como el garage) para que se vea el cielo.
- **Motor** (`stage_level`): `StageBands` / `StageBand` (filas, velocidad
  num/den, mapa u16 como stage_raw). Cada banda dibuja sus columnas al entrar,
  con su propia X (`bandsUpdate`), y arma el scroll por fila de BG_B. Tiles de
  las bandas enteros en VRAM despues de los del primer plano. Con `bands` el
  fondo streameado va en BG_A. Siguen en modo liviano (3-4 jugadores).
- **Generador** nuevo (`tools/gen_level_snow.py`; el anterior, de imagen
  unica, queda como `gen_level_snow_unico.py`): arboles 74 -> 72, barrotes de
  arriba 11 -> 12, piso cada 120, rio y cielo ya periodicos (128 / 448), ciclo
  de 792 px insertado (2840 px), obstaculos desde los objetos (3 canteros).
  Deja `bg_snow_preview.png` (el compuesto).
- **Nieve**: con el parallax BG_A es el frente y el relleno aPat no tiene
  plano. Ahora son 14 SPRITES de 8x8 con los tiles fijos de `snow_flakes`
  (`SPR_addSpriteEx` sin auto-alloc: no gastan VRAM de sprites), delante de
  todo, cayendo, meciendose y corriendose con la camara. aPat queda en el
  motor sin uso.
- **Franja caminable**: el piso arranca en y 124 -> pies 132..216 (sin camara
  vertical: la imagen mide 224). Canteros: tope 145-148.
- **VRAM de fondo**: frente 457 (peor caso) + 8 + bandas 333 = **798** (con la
  imagen unica eran 678). Quedan ~598 tiles de sprites (antes ~718): unos 4
  morados con una tortuga. Para recuperar: velocidad menor del fondo, piso con
  periodo mas corto, o un cache para las bandas (hoy van enteras).
- Vista previa del scroll: `Claude outputs/parallax_preview.gif`.
- (22/10) **Nieve mas copiosa**: 28 copos con 1-2 jugadores, 12 con 3-4
  (sprites de VDP: tortugas 8-11, morado 6; de 80 quedaban ~30 libres con 1-2
  jugadores). Dos profundidades: 1 de cada 3 CERCA (tiles grandes 3-5, caen
  1,1-1,7 px/cuadro, se corren con la camara) y el resto LEJOS (puntos, 0,5-0,9
  px/cuadro, se corren a la mitad). Pasan al FINAL de la lista de sprites
  (`SPR_MAX_DEPTH`, detras de los personajes): si una linea pasa los 20
  sprites, se pierde un copo y no una tortuga.

### Scene 3-1: largo del nivel de NES, bancos y carteles ONE WAY (22/10)

- **Largo**: el ripeo del Central Park de NES (TMNT II, nivel 4) mide 2649 px
  a 256 de ancho -> 2649 * 320 / 256 = 3311. `gen_level_snow.py` inserta 2
  ciclos (EXTRA_CYCLES) y recorta a `CROP_W` = 3312: 4 canteros. Peor caso del
  frente 457 -> 483; las bandas siguen en 333 (periodicas). Total de fondo 824.
- **Bancos** (`banco.png`, misma paleta; las 8 filas de arriba de los PNG
  nuevos son la muestra de colores): pintados en el frente a la derecha de los
  canteros 1 y 3 (`BENCHES`: x 700 y 2296, patas en y 152). Las patas grises
  los vuelven obstaculo solos (tope 156).
- **Carteles ONE WAY** (`placa one way.png`, 8 cuadros de una vuelta): hoja
  `snow_oneway.png` en celdas de 56x96 alineadas por el poste (x 24), como
  `garage_oneway`. En el nivel son sprites (`signsUpdate` en level_snow.c, el
  PK_ONEWAY del garage reducido): existen mientras asoman en camara, al
  golpearlos giran (3 cuadros por frame) con el golpe de sonido, 16 de
  enfriamiento. En x 1064, 1888 y 2640, base 164 (`SIGNS`). No son obstaculo.

### Scene 3-1: el tractor, carteles de Pizza Hut y cache de las bandas (22/10)

Ubicaciones del mapa de NES (2649 px) pasadas a 3312: tractor en ~1010 y
~2300, Pizza Hut en ~1100 y ~2385.

- **Pizza Hut** (`pizza hut gold  com neve.png`, `pizza hut white com
  neve.png`, misma paleta): pintados en el frente (`PIZZA` en el generador),
  las patas en y 128, contra el alambrado (detras de la franja caminable). El
  dorado en x 1100; el blanco en 2440 (50 px a la derecha de la marca: en 2385
  tapaba el cartel LAP CLAP del alambrado).
- **Tractor** (`trator.png`: 2 cuadros, su PROPIA paleta -los indices 6-11 son
  sus amarillos-): `snow_trator_l` / `_r`, dos mitades de 128x112 (rescomp no
  admite 32 tiles de ancho), alineadas por la rueda de adelante, en **PAL3**
  (libre: en el nivel solo hay morados, PAL2). Cortadas con `TILE MEDIUM`:
  175 + 190 = 365 tiles, 31 sprites de VDP.
  - Es una OLEADA propia (`SP_TRACTOR`, actor de `STAGE_SPECIAL`): con la
    camara clavada (lockX 850 y 2140) sale solo sin soldiers vivos, cruza de
    derecha a izquierda a 3 px/cuadro (2 cuadros, 6 c/u) por el carril y 184
    y la camara se suelta cuando sale. La oleada siguiente no puede arrancar
    mientras la camara este clavada: nunca se cruza con soldiers.
  - Golpe: pies a 14 px del carril y dentro de x 10..250 de la celda ->
    `playerHitBarsKnockdown` de **4** barras, una vez por pasada.
  - Mientras pasa se SACAN los copos (28 sprites de VDP) y vuelven al salir.
  - El primer cartel ONE WAY se corrio a x 1200 (fuera de la pantalla del
    tractor 1: sus 33 tiles le sacaban el lugar).
  - Oleadas: 2 morados (450), TRACTOR (1000), 3 (1420), 4 (1880), TRACTOR
    (2290), 5 (2700), 6 (3060).
- **Cache de las bandas** (`StageBands.slots`, stage_level.c): como el de
  stage_bg, por referencias; un tile se sube (DMA_QUEUE) con la primera
  columna que lo usa y se suelta con la ultima. Peor caso 255 (+8) contra 333
  enteras: **78 tiles mas para sprites**. `slots` 0 = enteras (como antes).
- **VRAM**: fondo 496 + 263 = 759. Sprites ~637: con 1 jugador quedan ~415
  despues de la tortuga y el HUD -> el tractor (365) entra. Con 2 jugadores
  quedan ~195: NO entra y stage_level lo saltea a los 2,5 s (vuelven los
  copos, la camara sigue). Para 2 jugadores haria falta un tractor mas chico
  (~180 px de ancho) o menos fondo.
- (22/10, mas tarde) Correcciones del tractor y el cartel:
  - **La camara no se clavaba**: stage_level cuenta los vivos al principio del
    cuadro; el tractor arranca en la oleada de ese mismo cuadro, asi que con
    'alive' en 0 la oleada se daba por limpia y `camLockX` volvia a -1 en el
    acto (y la oleada siguiente podia arrancar con el tractor en pantalla). Al
    soltar la camara ahora se vuelve a preguntar `specialAlive()` (arregla
    tambien a los actores de la autopista).
  - **Asomaba un instante por la izquierda**: la X de los sprites de la VDP es
    de 9 bits y la mitad derecha recien creada (x de pantalla ~456) daba la
    vuelta. Visibilidad a mano por mitad: solo dentro de la pantalla y desde
    el 2.o cuadro.
  - **Sonido**: el loop del ascensor del Technodrome (`elevator_tecnodrome_sfx`,
    CH2, prioridad 6, como en el 6-1) mientras pasa; se relanza si una voz lo
    corta y se corta al salir.
  - **Cartel ONE WAY**: uno solo, al principio y mas abajo (x 210, base 200).

### Caminata de las tortugas: el cuerpo "tironeaba" (22/10)

Feedback de los testers: la caminata se veia rara, con la fluidez "rota".
Medido sobre las hojas (`*_new_13x13.png`): el centro de la PIEL (sin el arma)
oscila 3,6-7,3 px a lo largo del ciclo en el dibujo, pero con
`playerFrameDXTab` aplicado oscilaba 10-11,4 px. Causa: el generador
(`gen_players_new.py`, `frame_offsets`) anclaba CADA cuadro al centro del
rectangulo de la SOMBRA visible, y en la caminata los pies tapan sus extremos
(el ancho visible va de 17 a 28 px): el ancla saltaba 4-6 px entre poses.

- `WALK_FRONT` y `WALK_BACK`: un solo dx por fila, el que deja la piel donde
  esta en el idle de la misma tortuga (sin salto al arrancar / frenar). Queda
  solo el vaiven natural del dibujo. Valores: Leo 2 / -1, Mike -2 / -5,
  Don -7 / -4, Raph -5 / -8.
- Corregido en `src/player_offsets.c` (calculado con el mismo criterio sobre
  las hojas actuales; la tabla vieja quedo en `Claude outputs/_tmp/`) y en
  el generador (`WALK_SLOTS`), para que no vuelva al regenerar.
- Solo visual: hurtbox y colisiones usan la X del jugador, no el sprite.
- Tractor del 3-1: carril de 184 a 200 (dos tiles mas abajo).

### Patadas voladoras: la pose final llega antes (22/10)

Las dos patadas en el aire de la hoja nueva (`ANIM_JUMP_KICK` y
`ANIM_JUMP_KICK_DIR`, 3 poses en las cuatro tortugas) corrian solas con el
tiempo de la hoja (`FAST 10` en chars.res: 10 cuadros por pose): la pose
intermedia se quedaba mucho y la patada estirada (la ultima, la de mas alcance:
10 / 26 / 33 px) aparecia recien al cuadro 20. Ahora van A MANO
(`PLAYER_AIRKICK_F0_TICKS` 4, `PLAYER_AIRKICK_F1_TICKS` 3): la pose final
desde el cuadro 7 hasta aterrizar. La patada sigue pegando todo el vuelo
(`isPlayerAttackActive`), con el alcance de la pose que se ve.

### Pose quieta: la animacion de espera solo despues de un rato (22/10)

En las hojas nuevas la fila `IDLE` ya ES la animacion de espera (Leo 6 poses,
Mike 4, Don 5, Raph 3) e `IDLE2` es igual cuadro por cuadro: en loop, la
tortuga la hacia todo el tiempo. Ahora (STATE_IDLE, `playerHasNewSheet`)
queda CLAVADA en la pose 0 (auto-animacion apagada); tras
`PLAYER_IDLE_ANIM_DELAY` (300 cuadros, ~5 s) quieta reproduce `IDLE2` una vez
y vuelve a la pose fija, y asi cada 5 s. Las hojas viejas, como antes.

### El menu de jugadores salia sin el logo despues de terminar el juego (22/10)

Probado en hardware: despues de pasar el juego (epilogo, creditos, GAME OVER,
iniciales, tabla, y de nuevo SEGA... VRAM_CLEAR) la seleccion de cantidad de
jugadores aparecia SIN el logo. El logo es `title_menu_bg` (menus.res), la
UNICA imagen que seguia COMPRIMIDA (BEST): `VDP_loadTileSet` pide al heap un
buffer de 373 tiles (~12 KB) para descomprimir; al encender esta entero, pero
despues de una partida completa el heap queda fragmentado, no hay un bloque
tan grande y la carga falla SIN AVISAR (el mapa se dibuja con tiles vacios).
Es el mismo problema que ya habia tenido `char_select_bg` (10/10). Los
cambios del 22/10 (cache de bandas, copos, tractor: ~2,5 KB de RAM estatica)
achicaron el heap y lo dejaron a la vista.

- `title_menu_bg` pasa a NONE (se copia directo de la ROM). Era la ultima
  IMAGE comprimida del juego. Sirve tambien para OPCIONES (mismo fondo).
- REGLA: las IMAGE grandes van sin comprimir; un BEST/APLIB/FAST necesita un
  bloque libre del tamano de todos sus tiles en el heap.

### Martillazo con temblor y muerte del naranja en el del fusil (22/10)

- **Martillo**: cuando el martillo pega contra el piso (arranca el 4to frame
  del SWING, `timer == HAMMER_HIT_END`) VIBRA EL SPRITE del soldier
  `HAMMER_SHAKE_FRAMES` (10) cuadros: `e->shake`, el mismo temblor del golpe
  recibido (`enemyShakeX`, solo visual). (Primero lo hice con temblor de
  pantalla, `stageShake`: no era eso.)
- **Fusil**: muere con la muerte del naranja de los shurikens (vuela, cae, se
  prende y EXPLOTA) en vez de la caida de 3 frames y el parpadeo.
  `tools/gun_orange_death.py` (sin scipy; lo llama tambien
  `gen_foot_weapons.py` al final) copia la fila 6 de
  `Foot_Soldier_Orange_new.png` a la fila 6 de `foot_gun_gen.png` (misma
  paleta, sin remapeo), frames 0,1,2,3,3 (la explosion doble: 6 ticks por
  frame aca, 8 en el naranja). El cuerpo tirado baja 7 px debajo de los pies y
  no entra en la celda de 72: va `GUN_DEATH_DROP` (8) px mas arriba y
  `enemyDeathPose` baja el sprite esos px al morir (footOffset; lo resetea el
  spawn). `GUN_EXPLODE_TIME` 30, sin parpadeo (lo termina la explosion).
  Backup de la hoja anterior: `Claude outputs/_tmp/foot_gun_gen.png.antes`.

### Granitor y Traag: sonido de golpe y explosiones de la muerte de Traag (22/10)

- **Sonido al pegarles**: Granitor (fabrica) y Traag (Technodrome) suenan
  como los robots del latigo (Roadkill Rodney) al recibir un golpe:
  `mouser_hit_sfx` en lugar de `hit_foot_sfx`.
- **Muerte de Traag con explosiones** como Granitor: `TRAAG_DBOOMS` (5) en
  cadena sobre el cuerpo, una cada `TRAAG_DBOOM_GAP` (20) cuadros, centradas
  `TRAAG_DBOOM_DZ` (64) px sobre los pies con los mismos corrimientos que las
  de Granitor. Usan las explosiones del misil de Traag (`baxter_boom`, PAL2,
  los 2 lugares de `booms[]`, campo nuevo `dz`) sin dano (`hitMask` 0xFF).
  Al morir se van los misiles que quedaban en el aire. La cadena dura
  ~120 cuadros, antes de que desaparezca el montoncito (164). Sin temblor de
  pantalla: el 8-1 no es stage_level.

### Modo atracto: perfiles -> tabla de puntajes -> menu (22/10)

Si se deja quieta la seleccion de jugadores, despues del perfil de una
tortuga (si termino solo, sin tocar nada) ahora sigue la tabla "BEST 10
PLAYERS" y recien despues vuelve al menu. `hiscoreBoardAttract` (hiscore.h)
lo marca scene_profiles.c; en ese modo la tabla vuelve a SCENE_PLAYER_SELECT
(no a SEGA) y la corta cualquier boton de los dos joysticks (espera a que
suelten). Cortando el perfil con un boton se vuelve directo al menu, como
antes. Despues de una partida la tabla sigue igual (START, a SEGA).

### Autopista: motos sin piloto y barricada del final; cinematica del choque (23/10)

Arte nuevo del artista (res/images/lvl_5_freeway y lvl_6_skate).

- **Motos** (`fw_moto_alone`): un golpe al de la moto ya no la hace
  explotar. El foot soldier muere con la muerte del morado (sale volando
  hacia atras, cae y explota: `foot_soldier` anim `ENEMY_ANIM_EXPLODE`, PAL2,
  48 cuadros) y la moto sigue SOLA hasta salir de la pantalla (sola sigue
  atropellando). La moto sola tiene tiles propios; si no hay VRAM para ella,
  desaparece.
- **Barricada del final**: dos vallas con pinchos (`fw_valla`, de
  vallas.png pasada a la paleta de la ruta por `tools/gen_freeway_end.py`:
  PAL0, porque PAL3 la usan los blancos que estan en pantalla en ese momento)
  y detras dos pilas de gomas (`fw_tire_pile`, pile_tire.png tal cual: PAL2).
  Aparecen cuando la camara se acerca al final. Desde `END_WALL_X` (1976) la
  franja caminable es PARED (`lvl51WalkTop`, nuevo): nadie pasa al otro lado.
  Por eso la oleada N (los blancos) y los morados de la O entran todos por la
  izquierda, `bossFeetX` baja a 1896 y la O se dispara en 1940.
- **Los de la goma** (oleada O) salen de atras de las pilas: arrancan
  escondidos detras de una, se llevan una goma (la pila pasa de tres a dos) y
  caminan hacia la tortuga. Si tiran desde atras de las vallas, la goma pasa
  por arriba. Despues de tirar, si quedaron detras de la pared, primero salen
  caminando y recien ahi pasan a ser morados comunes.
- **Cinematica del choque** (`SCENE_CUT_VAN`, despues del nivel de las
  patinetas): la imagen `cuscene_accident.png` (`cut_accident`, cutscenes.res
  nuevo, sin comprimir) con fundido, 4 segundos (START la adelanta) y sigue el
  titulo de la SCENE 5. `src/cut_scenes.c` nuevo; sale de la lista de
  pantallas provisorias.
- Limpieza: `res/_tmp_trac.res/.h` (un .res de prueba del tractor que habia
  quedado en res/ y se compilaba en la ROM) pasa a `Claude outputs/_tmp/`.

### Patinetas: helicopteros (23/10)

- Golpe a cualquier helicoptero: suena `mouser_hit_sfx` (el de los robots
  del latigo) en lugar de `boss_hit`.
- Los VIOLETAS (bombarderos) ya no revolotean alrededor de la tortuga:
  cruzan la pantalla de derecha a izquierda a `COP_BOMBER_Q` (1,25 px/f,
  ~7 s), en Y siguen el carril de la tortuga, nunca vuelven a la derecha y al
  salir por la izquierda (`COP_BOMBER_OUT_X`) se sueltan solos: no hace falta
  matarlos (se puede igual, saltando). Bombas mas seguidas: una cada 40-70
  cuadros (antes 120-180), la primera apenas entran en pantalla. Los rosas,
  como estaban.

### Krang: "I'm invincible!" al empezar la pelea, con globo (23/10)

- Cuando Krang cae a la sala y toca el piso dice "I'm invincible!"
  (`krang_speech_vo`, la misma voz de la cabeza al escaparse): level9_1 la
  arranca con `bossVoStart` (primero la voz entera, despues
  `music_vs_krang`; antes el tema arrancaba al aparecer). `krangJustLanded()`
  avisa el cuadro del aterrizaje.
- GLOBO `krang_inv_bubble` (el 16 de globos_arcade.png, sumado a
  `tools/gen_globos.py` como im_invincible_baloon.png; PAL1, 64x32) mientras
  suena la voz (`SAY_T` 116 cuadros): las dos veces, arriba del pecho del
  androide (`KRANG_MOUTH_DY`) al caer y arriba de la cabeza cuando se escapa.
  Nunca se mete en el HUD (`SAY_TOP_MIN`).

### Baxter: sonido propio al golpearlo (23/10)

`baxter_hit.wav` (del artista, ya MONO 8-bit 11025 Hz) suena en cada golpe a
Baxter (`baxterPlayerHits`, antes `hit_turtles`): `baxter_hit_sfx` en
audio.res, CH3 prioridad 15. Llego bajo (pico 58%): puntas recortadas y
normalizado a pico 96,9% (rms 14,7%); el original queda como
`baxter_hit_orig.wav`. Los Mousers siguen con `mouser_hit_sfx`.

### Mousers: el golpe de los robots del latigo tambien al sacarselos de encima (23/10)

El golpe comun a un Mouser ya sonaba con `mouser_hit_sfx` (el mismo de los
robots del latigo y los helicopteros). Faltaba cuando la tortuga se saca de
encima al que la tiene mordida (mash): salia despedido sin sonido. Ahora
suena el mismo golpe.

### Rama `mapper`: preparacion para el bank switch SSF (23/10)

Para poder pasar de 4 MB (ver el informe de espacio). Con
`ENABLE_BANK_SWITCH`, SGDK usa 0x300000-0x3FFFFF como ventanas para los datos
FAR: lo que se lee directo de la ROM tiene que quedar en los primeros 3 MB.

- `.res` NEAR (directiva `NEAR`): audio (el Z80 lee la musica y los samples
  mientras suenan), los niveles (fondos streameados, tiles por cuadro, mapas
  leidos celda por celda), props_2_1, intro_tmnt (la intro lee sus mapas) y
  roof_april (el humo). FAR: chars, enemies, final_bosses, granitor, traag,
  baxter, profiles, intro, menus, credits, cutscenes, idle_missile y el nuevo
  `roof_april_far.res` (los fondos y sprites de la cinematica, que carga
  SGDK; el humo queda en roof_april.res).
- Sprites comprimidos (`NONE` -> `FAST`) en todos los `.res` (en los FAR es
  obligatorio: un sprite sin comprimir se sube con DMA en cola y para el
  VBlank la ventana puede apuntar a otro banco). Quedan sin comprimir los que
  el codigo sube a mano: factory_capsule, taladro_capsula, sparks,
  spark_ascensor, fw_moto, sk_cop_body, sk_cop_rotor, snow_flake_spr.
- `C:\SGDK\inc\config.h`: `ENABLE_BANK_SWITCH` con `#ifndef` (sin el flag
  queda en 0 como siempre). `tools/mapper/build_sgdk_lib_ssf.bat` arma la
  libreria con mapper en `C:\SGDK\lib_ssf` (la normal no se toca) y
  `tools/mapper/build_rom_ssf.bat` compila la ROM con
  `-DENABLE_BANK_SWITCH=1` y corre `tools/mapper/check_mapper.py`, que revisa
  que lo NEAR entre en 3 MB. Detalle y reglas: `tools/mapper/README.md`.
- Estimado: ROM ~3,7 MB (los sprites comprimidos ahorran ~210 KB), NEAR
  ~2,87 MB (margen ~200 KB para lo nuevo que tenga que ser NEAR).

### Hiscore: iniciales de todos a la vez, cabecera de la SRAM, tabla mas alta (23/10)

- **Una sola pantalla de iniciales** para todos los que entran en el top 10
  (antes, una por jugador). Cada TORTUGA tiene un lugar fijo de 10 columnas
  (Leo, Mike, Don, Raph): retrato a color, marco con "nUP", puntaje, puesto y
  sus 3 letras; las que no cargan, en negro. Cada uno con su joystick; se
  termina cuando terminan todos o a los 30 s. Los puestos se reservan antes,
  del mejor puntaje al peor (`hsEntryAll`, `hsInputStep`).
- **No se guardaban los puntajes**: la cabecera (`src/boot/rom_head.c`)
  decia que la ROM terminaba en 0x0FFFFF (1 MB, el valor del ejemplo de
  SGDK) siendo de 4 MB, y la SRAM de bytes impares arrancaba en 0x200000.
  Ahora ROM hasta 0x3FFFFF y SRAM 0x200001-0x20FFFF (norma de Sega para 0xF820).
  Ademas `hsSramIO` relee lo que escribe y reintenta (KLog si la SRAM no
  responde). En la Mega EverDrive la SRAM se pasa a la SD al volver al menu
  (reset), no al apagar.
- **Tabla de fabrica** de 290 a 20 (de a 30; antes 100 a 10). `HS_VERSION`
  pasa a 2: una SRAM con la tabla vieja se vuelve a formatear.

### Technodrome: las columnas del laser se mueven en profundidad (23/10)

Antes la cabeza de cada columna subia y bajaba en su lugar (parecia que
saltaba). Ahora, como en el arcade, la columna entera se desplaza en
PROFUNDIDAD (lane 140..240 de la franja de arriba, ida y vuelta) con la
cabeza fija a 8-10 px del piso: el laser va a la altura del pecho y se
esquiva saltando.
- 3 columnas en vez de 4 (9 sprites menos), a 0,375 / 0,625 / 0,875 px por
  cuadro, arrancando en lanes distintas. La de la izquierda (x 560) mira y
  dispara a la DERECHA (cabeza espejada); las otras dos (614, 668) a la
  IZQUIERDA.
- `ThPillarDef` suma `laneMin`, `laneMax` y `dir` (al final). Con laneMin =
  laneMax la columna se comporta como antes: las 2 de la fabrica (level7_1)
  siguen subiendo y bajando la cabeza, mirando a la izquierda.
- Golpes, sombra, profundidad de dibujo y laser usan la lane ACTUAL.

### Technodrome: 3 morados salen por el hueco de la puerta (23/10)

Oleada nueva arriba, entre la 2da y la 3ra: con los pies del lider en 760
la camara se traba en 600 y por el hueco negro de la pared (x 768-799, y
48-110 del mapa; la puerta queda en x 168-199 de pantalla) salen 3 foot
soldiers MORADOS, de a uno cada 45 cuadros (`L8_DOOR_GAP`). Aparecen en la
puerta con los pies en el borde de arriba de la franja y salen caminando con
los 2 ultimos cuadros de `ENEMY_ANIM_BREAK_DOOR` (los de los ascensores del
1-1, `initEnemyElevatorSpawn`); despues pelean como siempre. Nuevo
`side = L8_SIDE_DOOR` en `topWaves` y `spawnDoorEnemy` en level8_1.c.

### Central Park: alcantarillas en los circulos de hielo y el tacho de basura (23/10)

Arte nuevo: "tampa bueiro_lixeira.png" (tacho, boca abierta y tapa), recortado
por `tools/gen_snow_props.py` en snow_trash (48x56), snow_hole (40x24) y
snow_lid (32x24), en la paleta del nivel (PAL0).

- **Alcantarillas** en los 4 circulos de hielo del primer tramo (centros
  medidos sobre "itens separados.png": 54,182 / 147,165 / 314,176 / 423,166).
  Como las bocas de tormenta del 2-1: antes, la tapa cerrada; cuando los pies
  del que va adelante pasan trigX (200/260/330/380) sale un morado con la tapa
  (anim 17, `initEnemyManholeSpawn`) y la tira; las 2 de mas atras atacan por
  la espalda. Queda la boca abierta y la tortuga que la pisa caminando se cae
  (`playerManholeFall`, 3 barras, globo "Duuuh, who put the light out" y su
  voz). Las tapas en vuelo se devuelven de un golpe y barren soldiers, igual
  que en el 2-1. Tapa y boca con tiles fijos en los extraTiles (+26).
- stage_level: `stageSpawnManhole(x, y, dir)` (respeta el tope de vivos y la
  VRAM; si no se puede, se reintenta) y el bucle de jugadores corre
  `playerManholeStep` en lugar de `updatePlayer` mientras una tortuga esta en
  el pozo.
- **Tacho de basura** en x 790 (a la derecha del primer banco): un golpe lo
  hace salir volando en X a 6 px/f, como los conos del garage, y le saca 2 de
  vida a cada soldier que cruza; al salir de pantalla no vuelve.

## 23/10 — Central Park: jefe TORA, lluvia de esferas de hielo y el DISCO
- tools/gen_snow_boss.py: snow_tora (104x104: camina 4 / espera-lanza 2 / golpe 2 / golpeado 1 / muere 3), snow_iceball (80x72: esfera + 2 de rotura), snow_iceshadow, snow_disco (3 cuadros), snow_disco_sh. Todo con una paleta (PAL3).
- src/tora.c/.h (nuevo): persigue y pega cuerpo a cuerpo (1 barra, derriba); cada 200-290 f corre (4 px/f) al extremo de la arena mas lejos de la tortuga, levanta los brazos, le cae la esfera en las manos y la lanza en arco (110-180 px, hacia la lane de la tortuga, con sombra): 2 barras. Super armor corriendo/atrapando/lanzando; anti-trabado (4 golpes seguidos -> se escapa a lanzar). Sonido de golpe = mouser_hit_sfx. HP 34 (diffBossHp). Muerte: 3 poses + parpadeo. +5 puntos.
- Esferas (toraIce*): la lluvia muestra la sombra 44 f (parpadea) y despues cae; aplasta con 2 barras (3 en ARCADE). Se rompen con window_broken_sfx y un temblor corto.
- level_snow.c: lluvia en dos tramos (camara en 1480 y 2540; 8 esferas, de a 2), nunca junto con el tractor (los dos usan PAL3). Disco flotando en x LVLSNOW_W-104 con vaiven. Jefe con music_boss; bossFeetX W-96 -> W-200 (entra por la derecha). En la pelea, copos SNOW_N_FEW.

### Simbolos raros en las vidas de OPCIONES = ROM de mas de 4 MB (23/10)
- out/rom.bin media 4.325.376 bytes: con el jefe Tora la ROM paso los 4 MB. `_stext` (donde quedan en la ROM los valores iniciales de las variables, .data) estaba en 0x4010E0, FUERA de los 4 MB direccionables sin mapper: al arrancar se copiaba basura a las variables inicializadas (vidasIniciales = PLAYER_START_LIVES, etc.) y OPCIONES mostraba simbolos en lugar del numero.
- Arreglo en main: sprites de jefes (una sola instancia, cuadros chicos: 53-95 tiles, entran en el buffer de 8 KB del DMA) NONE -> FAST: granitor_boss, granitor_boom, traag_boss, baxter_boss, baxter_boom. Ahorro ~67 KB (60->33, 34->23, 53->24 KB).
- REGLA: despues de compilar, `_stext` en out/symbol.txt tiene que ser < 0x400000 (sin mapper).
- Tora no caminaba: la hoja tiene tiempo 0 en rescomp (sin animacion automatica). La caminata va a mano (toraWalk: 9 frames por cuadro, 4 corriendo).

### Rama mapper al dia (23/10)
- main: commit bf0d6be (Tora, Central Park, hiscore, Technodrome, sprites de jefes FAST).
- mapper: merge de main (4c58e75). Conflictos de granitor/traag/baxter_res resueltos con la version de mapper (todo FAST). Los sprites de Tora, esferas y disco pasan a res/level_snow_far.res (FAR). Cabecera: fin de ROM 0x7FFFFF con bank switch. Desde ahora se trabaja en mapper.

### HUD roto con la lluvia de hielo (23/10)
- Probado en Genesis Plus GX (core libretro, en la nube): la esfera que cae del cielo se dibujaba sobre las filas del HUD. El HUD tiene sprites (los recuadros 1UP/2UP) y con los 6 de la esfera en esas lineas se pasa el limite de sprites por linea.
- tora.c: ninguna esfera se muestra con su borde de arriba en y < 32 (TORA_HUD_BOTTOM); arco del lanzamiento 40 -> 10; Tora atrapa la esfera en la lane 194 (TORA_CATCH_LANE) para que quede debajo del HUD.
- OPCIONES con simbolos: no se reproduce en GPGX con la ROM del mapper (vidas = 3 al arrancar, despues del modo demo y despues de una partida entera con GAME OVER). Falta saber emulador y pasos.
- (23/10) Sombra de las esferas (snow_iceshadow): elipse con degrade de 3 grises (indices 2-3-4) y borde tramado, generada en gen_snow_boss.py (soft_shadow).
- (23/10) Disco: remapeado a pal_snow (PAL0) en gen_snow_boss.py; ya no parpadea con el flash de vida baja de Tora (PAL3). Su sombra: soft_shadow con los grises 3/4/5 de pal_snow.

### Central Park: final con la patada al disco (23/10)
- Con Tora fuera (y sin esferas en el aire), endUpdate (level_snow.c): espera hasta 90 f a que todas las tortugas esten de pie; la mas cercana al disco camina a 78 px del disco (lane DISCO_LANE+6, del lado donde esta), salta 40 f / 52 px con las poses de la patada voladora (playerCutsceneKickStart/Step, player.c) y a los 22 f arrancan 9 explosiones (7 chicas rat_boom, 2 grandes baxter_boom; PAL3 = paleta de Baxter). El disco desaparece a los 20 f; 110 f de explosiones + 50 quieto y termina el nivel (scene clear).
- stage_level: stageScriptMask (bit por jugador): no llama a updatePlayer ni corre el misil de quieto. Se pone en 0 al entrar y al salir del nivel.
- Las explosiones grandes nunca en las filas del HUD.

### Tora: voz y globo al entrar (24/10)
- res/audio/tora.wav (MONO 8-bit 8000 Hz, 1,32 s, rms 10,3%) -> 11025 Hz, puntas recortadas, ganancia x2,09 a rms 22% con rodilla tanh: 1,144 s. Original: tora_orig.wav. WAV tora_vo en audio.res.
- gen_globos.py: COMPUESTOS, globos que el arcade no tiene. Plantilla = un globo de la hoja sin su texto; letras recortadas de otros globos (GLYPHS: x0, top, x1; 9 filas). tora_ice_baloon.png 96x32: "Time to put you" / "on ice!". SPRITE tora_ice_bubble en level_snow_far.res.
- tora.c: estado TORA_TAUNT al terminar de entrar (quieto, sin recibir dano, globo PAL1 sobre la cabeza) mientras bossVoActive(); level_snow arranca la voz con bossVoStart(tora_vo, ..., music_boss) al ver toraJustArrived. bossMusicByVo = TRUE.
- (24/10) Final de Central Park: el disco volvia a aparecer (discoUpdate lo recreaba); ahora disco.gone. Flash a blanco de las 4 paletas (8 f) con la primera explosion; el disco se quita durante el flash.
- (24/10) Central Park: ultima oleada 6 -> 4; TORA_HP 34 -> 56. Golpe a Bebop (level2_1, level4_1) y a Tora: boss_hit (Rocksteady ya lo usaba).
- (24/10) Tora: grito boss_scream_rocksteady_vo al morir (CH2). boss_hit.wav: pico 21,9%/rms 5,5% -> ganancia x4,58, rms 25% (rodilla tanh); original boss_hit_orig.wav.
- (24/10) Central Park: alcantarillas 4 -> 2 (sin x 54 y 147). Lluvia = oleada SP_RAIN {1640,1480} y {2480,2330}: camara clavada hasta que no queda ninguna esfera (specialAlive). Patada final: peak 52 -> 66, 44 f, pose de patada desde el 45% del arco (player.c), impacto f 26.

## 25/10 - Garage: la salida ahora es la capsula del taladro (mapper)
- Pedido: "arma la secuencia de salida en el nivel del Garage (reemplaza la que esta ahi)", con 17 capturas del arcade de la capsula saliendo del piso.
- tools/gen_drill_capsule.py (+ tools/drill_capsule_src/f00..f16.png): registra las capturas (la camara tiembla +-2 px), saca el fondo restando un piso limpio, mide lo que sube la capsula entre cuadros (anillo / ojo de buey) y completa lo que tapa el HUD con filas de cuadros vecinos. Salida res/images/lvl_4_garage/garage_capsule.png: 17 cuadros de 104x184 en una fila, 8 grises de MD (requiere scipy).
- res/level4_1_far.res (FAR, FAST): garage_capsule (13x23 tiles) y cork_bubble (el globo de la hoja del arcade, agregado a GLOBOS de gen_globos.py).
- level4_1.c: capsuleUpdate41 reemplaza el cierre "April saludando 90 frames". Tras caer los jefes y saludar April: 40 f de respiro, drill_sfx, la pantalla tiembla (stageShake) mientras corre el sprite (9 f por cuadro, 153 f), globo de la tortuga lider ~80 f, y queda entera 70 f antes de cerrar. Sin VRAM para el sprite: se cierra sin capsula (a los 120 f). PAL2 lleva sus grises (los jefes ya no estan).
- Ajustes: CAP_WORLD_CX/CAP_LANE (donde sale), CAP_FRAME_TICKS (velocidad), CAP_BUB_T, CAP_HOLD_T. Sin probar en juego.

## 25/10 - Desmutacion de las tortugas (rayo de Shredder)
- `res/sprites/turtle_demutant.png` (6 cuadros 42x64) agregado como fila 27
  (`ANIM_DEMUTANT`) a las 4 hojas de tortugas con `tools/add_demutant_row.py`.
  OJO: `gen_players_new.py` regenera las hojas SIN la fila: correr despues
  `tools/add_demutant_row.py`.
- Nuevo `STATE_DEMUTANT` (res/player.c): cuadros a mano, `DEMUT_FRAME_TICKS` 8
  por cuadro, ~1 s en el ultimo y despues `playerEnterKO` (imagen de vida
  perdida). Intocable mientras dura. `playerDemutantHit` lo dispara desde
  `beamUpdate` (src/shredder_boss.c). Sin la fila: derribo fatal de antes.
- Solo verificada la sintaxis con gcc. Falta probar en emulador.

## 25/10 - Hitbox del rayo de Shredder
- Pegaba solo en la lane de Shredder (+-3 px); el rayo son 3 rayitos en
  abanico (+-72 px a 268 px de la punta) y una tortuga cruzada por ellos no
  sentia nada. `beamCrosses` (src/shredder_boss.c): pega si la lane coincide
  O si algun rayito cruza el cuerpo. Tunables: BEAM_CORE_UP/BODY_H/BODY_TOL.
  Largo por cuadro verificado contra los PNG (ok). Solo sintaxis, sin probar.

## 25/10 - Tubo de spray congelante (Technodrome) + congelacion de las tortugas
**Paletas (el problema):** el Technodrome ya usa las 4 (PAL0 mapa, PAL1
tortugas, PAL2 morados, PAL3 blancos/columnas). Solucion sin paleta nueva:
- El TUBO viene de la hoja del arcade "Robot Enemies", que tiene la MISMA
  paleta que el foot soldier blanco -> va en PAL3 tal cual (sin remapear).
- El HIELO (`turtle_frosen.png`, paleta azul propia) se REMAPEA a los colores
  de PAL1 que sirven (azul 9, azul violaceo 11, grises 4/10, blanco 13) y se
  agrega como filas de las 4 hojas de tortugas (ANIM_FROZEN 28 = 4 cuadros,
  ANIM_FROZEN_BREAK 29 = 2 cuadros): no necesita paleta ni VRAM extra.
  Queda mas plano que el original (solo ~5 colores). `tools/add_frozen_rows.py`
  (despues de gen_players_new.py y add_demutant_row.py, en ese orden).
**Tubo** (src/techno_tubes.c/.h, res/level8_1_far.res FAR, arte con
tools/gen_techno_tube.py): disco -> se abre -> sube (40 cuadros), apunta 24,
chorro de 80 cuadros, pausa 36, otro chorro, se hunde. Hasta 2 a la vez, uno
cada ~150-240 cuadros mientras la tortuga lider este entre x 1040 y 1390
(el piso de los triangulos), 70-140 px al frente de una tortuga al azar, en su
lane +-34, nunca a menos de 44 px de una tortuga. El spray llega a 58 px y
+-10 de lane (saltando se esquiva). 3 golpes lo destruyen (+1 punto).
**Congelacion:** `playerFreezeHit` (res/player.c): -2 barras, STATE_FROZEN:
4 cuadros de hielo x 2 vueltas (FREEZE_TICK 9), se rompe (2 cuadros, 8 c/u) y
vuelve al idle con invulnerabilidad; sin barras: KO directo. Sin las filas en
la hoja: golpe liviano de siempre.
Sin probar en emulador; se verifico rescomp (chars y level8_1_far) y sintaxis
con gcc. Ajustes: TT_* en techno_tubes.c y FREEZE_* en player.h.

### 26/10 - Tubos: ajustes (Gustavo)
- **Paleta propia para el hielo:** se sacaron las oleadas de x 1080 y x 1300 del
  Technodrome (zona de los tubos, x 1040-1390): sin soldiers PAL2 queda libre.
  El hielo vuelve a su arte original (indices sin remapear en las filas 28-29,
  `tools/add_frozen_rows.py` reescrito) y al congelarse la tortuga pasa a PAL2
  con `pal_frozen` (`playerSetFreezePalette`, res/level8_1.res); al romperse
  vuelve a PAL1 y PAL2 recupera la de los soldiers. La oleada siguiente (x 1460)
  espera a que no quede tubo ni tortuga congelada (`ttBusy`).
- **Tubos:** tiran a izquierda Y derecha (el sprite se espeja, direccion al
  azar), salen en cualquier lugar visible de la zona (tapan el paso), hasta 3
  a la vez cada ~70-130 cuadros, suben mas rapido (28 cuadros), apuntan 16 y
  pausan 24. Se destruyen de UN golpe. Solo salen con 0 soldiers vivos.

### 26/10 - Columnas con laser: las 2 primeras disparan a la IZQUIERDA y la tercera a la DERECHA; velocidades Q4 11 / 16 / 14 (la 2da, la mas rapida).

### 26/10 - Morado rodeando: saltitos
Mientras rodea (frames 0/1/2 de la fila de espaldas, un solo cuadro cada uno) el
sprite sube y baja (MORADO_HOP_PERIOD 12 cuadros, MORADO_HOP_HEIGHT 4 px) solo
mientras se desplaza. Campos nuevos Enemy.hopT/hopZ; solo visual (no toca
jumpZ ni los golpes). src/enemy.c / enemy.h.

### 26/10 - 2-1: la chica en skate suma +1 punto a la tortuga que la golpea (street_2_1.c, una sola vez por pasada).

## 26/10 - SLASH, personaje secreto
**Activacion:** en el menu de titulo, A B A C A B B (el codigo del sound test; sigue
destrabando BGM20/21) ahora ademas (des)activa el modo Slash: suena el COWABUNGA al
prenderlo y el golpe al apagarlo. Con el modo prendido y **1 JUGADOR** se salta la
seleccion de personaje (mismo cierre que el modo de 4) y se juega con Slash. Con 2 o
4 jugadores, o apagado, todo como siempre. `slashMode` (scenes.c); `playerChar(0)`
devuelve PLAYER_CHAR_SLASH (4); `p2JoinReset` deja el P2 en DONE: no hay invitacion ni
se puede enganchar un segundo jugador. Los usos de `& 3` (HUD, cinematicas, creditos)
lo ven como Leo.
**Hoja:** `tools/gen_slash_sheet.py` convierte `slash_spritesheet.png` (celdas de
96x80, 7 filas) a `slash_new_13x13.png`: celdas de 104x104, UNA FILA POR PlayerAnim
hasta ANIM_MANHOLE (22 filas), asi golpes/KO/volteo/vidas del motor siguen sin cambios;
lo que no tiene (get up, KO, held...) usa la pose "golpeado". Arte REMAPEADO a la paleta
de las tortugas (PAL1: la comparten el HUD y los fades, no hay otra linea libre; el
mapa de colores manual esta en MANUAL). `slash_player` en chars.res.
**Funcionamiento** (res/player.c, `slashStep`, solo IDLE/WALKING/ATTACKING; el resto de
los estados es el de las tortugas):
- B: combo de DOS golpes (ANIM_ATTACK_1 -> ANIM_ATTACK_2, B en cualquier momento del 1ro).
  Alcance por cuadro en slashReach1/2 (el cuadro 0 de cada uno es la preparacion).
- C: salto; la bola gira todo el salto y lastima lo que toque (isPlayerAttackActive,
  alcance SLASH_REACH_JUMP). Contra jefes pega una vez por salto (bossKickGate).
- A mantenido: se cubre (ANIM_SPECIAL), quieto e intocable (slashGuard en
  playerCanBeHit/Air).
- Golpeado: suena `boss_hit` (CH3) en vez del golpe de siempre.
- `isPlayerKillAttack`: cualquier ataque o el salto de Slash mata a los foot soldiers de
  un toque (los 5 sitios 'isPlayerSpecialAttack ? ENEMY_HP : 1' contra soldiers).
Sin probar en emulador: rescomp (chars.res) y gcc -fsyntax-only. Ajustes: slashReach*,
SLASH_REACH_JUMP, tiempo de animacion (8, chars.res).

### 26/10 - Slash: scenes.c inicializaba al P1 con personajeSeleccionado (2 escenas) y no con playerChar(0): arrancaba Leo. Corregido; revivePlayer (continue) conserva a Slash.

### 26/10 - Slash con su paleta original
La hoja de Slash ya no se remapea a los colores de las tortugas: lleva SUS colores,
reordenados por una asignacion optima (Hungarian en tools/gen_slash_sheet.py) para que
cada uno caiga en el indice de PAL1 de la tortuga al que mas se parece. En slashMode los
niveles cargan esa paleta en PAL1 (`playerSheetPalette()`, en lugar de
leo_player.palette->data: stage_level, 2-1, 8-1, 9-1 y los fades de scenes.c), asi el HUD
y todo lo de PAL1 se acomoda a Slash (la barra roja queda marron, etc). Fuera del modo,
todo igual. La cinematica del techo (cinematic_fire) sigue con Leo.

### 26/10 - Version del build en el menu de titulo
abajo a la derecha: "V <git describe> <fecha>". build_rom_ssf.bat genera src/build_info.h (ignorado); sin el, queda "dev".

### 27/10 - FROSTY (muneco de nieve robot) en Central Park
- Arte: tools/gen_frosty.py recorta res/images/lvl_central_park/frosty-sheet.png en frosty_snow / _break / _bot / _missile / _shadow / _boom (la explosion de Baxter pasada a la paleta de Frosty, indices 12 y 14); medidas en src/frosty_art.h (generado). Entradas en res/level_snow_far.res (FAR). Una sola paleta en PAL3.
- src/frosty.c/.h: oleada SP_FROSTY en level_snow.c entre el primer tractor y la oleada de 3 morados (trig 1050, lock 1130). 1 jugador: 2 por la derecha; mas de uno: 2 derecha + 1 izquierda. Muneco: salta hacia las tortugas, 2 golpes (retroceso) -> rotura 3 cuadros -> robot: 2 golpes, el 2do lo tira y explota (boom de Baxter). El robot lanza la nariz cada tanto: arco y despues persigue girando (max ~2,5 grados/cuadro), 2 barras, 7 s de vida. Sonido de golpe = baxter_hit_sfx; explosion = foot_soldier_explode. 1 punto al destruir.
- stage_level: nuevo gancho opcional StageLevel.waveBusy (la oleada siguiente no se dispara mientras devuelva TRUE) - con la camara clavada las tortugas llegaban al trigX de la siguiente.
- (27/10, tarde) Gustavo achico frosty-sheet.png al 75% (471x172): gen_frosty.py con rects nuevos, celdas mas chicas (snow 56x88, break 80x80, bot 64x88, misil 40x16, sombra 32x16), frosty_art.h con FA_MIS_*/FA_SH_*; constantes de frosty.c escaladas. El misil ya no gira/persigue: avanza siempre a 2,5 px/cuadro hacia la tortuga y dibuja arcos (|seno|, ~80 px de largo) que se achican con la distancia.

### 27/10 - Cutscene de Splinter tras la fabrica (SCENE_CUT_SPLINTER)
- Fondo = 1587_fundo.png + cuerpo de Splinter (lo que no cambia en los 13 cuadros); sprite solo de la parte que cambia (64x40 en 168,104, 13 cuadros, 22 tiles). tools/gen_cut_splinter.py lo genera y verifica que reproduce cada cuadro exacto. cutscenes.res: cut_splinter_bg / cut_splinter_mouth.
- Voz: thank_you_my_turtles.wav (8000 Hz mono 8-bit, 1,24 s) como thank_you_vo en audio.res; rescomp la deja en 16640 bytes a 13,3 kHz = 1,25 s (la duracion no cambia). Los *.wav estan en .gitignore: el repo no la lleva.
- cut_scenes.c: showCutSplinter (fade in, 0,4 s quieto, voz + cuadros 0..12 repartidos en la duracion de la voz, 2 s con la boca cerrada, fade out, START saltea) -> SCENE_DOJO. main.c: ya no es pantalla provisoria.

### 27/10 - Choque de la camioneta: imagen nueva + Leo como sprite
- cuscene_accident.png reemplazada (581 tiles unicos). LEO_TURTLES.png (lienzo 320x224) se recorta con tools/gen_cut_turtles.py a leo_turtles_spr.png (64x64, paleta propia en PAL1) y va en (80,96). showCutVan lo muestra si alguna tortuga en juego es Leo (playerChar(k)==0); cutImage ahora acepta un sprite opcional y funde las dos paletas juntas. Para las otras tortugas: agregar su PNG a SRC en el script, un SPRITE en cutscenes.res y su condicion.

### 27/10 - Baxter: voice over "Yippee-I-Ay!" + globo
- yeepi_a_yey.wav (8000 Hz mono 8-bit, 1,2 s) declarado como yippee_vo en audio.res (rescomp: 16128 bytes a 13,3 kHz, misma duracion). Los *.wav estan en .gitignore: el repo no lo lleva.
- Globo: la captura venia escalada ~3,26x (no se podia usar directa), asi que tools/gen_yippee.py lo redibuja a tamano real (59x29 en lienzo 64x32) con la fuente del arcade y los indices de PAL1 (11/9/8). Sale res/sprites/yippee_baloon.png -> baxter_yippee_bubble ("8 4 FAST 0") en baxter_res.res.
- level3_1.c: bossStart31 llama bossVoStart(yippee_vo, ..., music_boss) y crea el globo; yipUpdate lo pega encima de la nave (clamp a pantalla, la nave entra por la derecha) y lo suelta cuando termina la voz o Baxter muere. bossMusicByVo = TRUE: el tema del jefe entra despues de la voz.
- Sin probar en emulador: rescomp (baxter_res y el WAV) y gcc -fsyntax-only de level3_1.c.

### 27/10 (noche) - Frosty: sheet achicado otra vez al 75%
- frosty-sheet.png ahora 353x129. gen_frosty.py: rects nuevos (componentes conexas del sheet), celdas 40x64 (snow/bot) y 64x64 (break), GB 3, BALL_HALF 19; misil 32x16, sombra 24x16. level_snow_far.res con las medidas nuevas. frosty.c: hop/hover/stand, hitbox, nariz y misil (alturas/hitbox) x0,75; velocidades sin cambio.

### 28/10 - Cutscene tras The Sewer (SCENE_CUT_SHREDDER_APRIL)
- Reemplaza la pantalla provisoria. showCutShredderApril (cut_scenes.c): fondo 1432_1459_shredder_bg (BG_B, PAL0), April atada como sprite 80x128 en (120,80) (PAL1), Bebop+Rocksteady fijos en BG_A (cuadro 28, PAL2), boca de Rocksteady sprite 64x64 en (222,160) con 2 cuadros (cerrada/abierta) y globo 96x32 en (192,96) (PAL2). April y el primer plano no comparten pixeles, asi que no hace falta prioridad.
- Los 28 bebop_rocksteady_N solo tienen 4 cuadros distintos (1/2/4 cerrada+globo, 3 abierta+globo, 5 abierta sin globo, 6..28 cerrada sin globo). tools/gen_cut_sewer.py saca cut_april_spr / cut_rock_mouth / cut_rock_bubble; recomponer (april+fg28+boca+globo) da identico pixel a pixel a los cuadros 1, 3, 5 y 28.
- Secuencia: 0,75 s quieto -> aparece el globo + come_and_get_them (boca abre/cierra cada 6 cuadros, duracion calculada del tamano del WAV a 13,3 kHz) -> 8 cuadros -> shell_brain -> se saca el globo, boca abierta un instante, se cierra, 3 s y fundido -> SCENE_S3_TITLE. START saltea. Voces: come_get_vo y shell_brain_vo en audio.res (los .wav estan en .gitignore).
- Sin probar en emulador: rescomp de cutscenes.res y de los WAV, gcc -fsyntax-only de cut_scenes.c.

### 28/10 (noche) - Baxter: mas veloz y salida de las tortugas
- baxter.h: BAXTER_FLY_XQ 384->576 (1,5->2,25 px/f) y BAXTER_FLY_YQ 768->1152 (3->4,5 px/f): lo que tarda entre un punto de la grilla y otro baja un tercio. La entrada y la flotacion no cambian.
- level3_1.c: bossExit31 (en lugar de terminar apenas Baxter y las ratas desaparecen): espera a que las tortugas se asienten (max 2 s), las guiona (stageScriptMask), caminan hasta quedar con el centro a 24 px (3 tiles) del borde izquierdo de la pantalla (cada una en su carril), y saltan todas juntas (playerExitJumpStart, 80 cuadros, pico PLAYER_EXIT_JUMP_PEAK) hasta 112 px fuera del borde izquierdo y 72 px sobre el tope de la camara. Al salir se ocultan; 0,5 s de pantalla vacia y sigue la escena (la cutscene de Shredder/April). Constantes XT_* arriba de bossInit31.
- Sin probar en emulador (gcc -fsyntax-only).

### 28/10 (noche) - Soldiers saltan el escalon
- Fila nueva del artista (4 cuadros, morado) estaba pegada debajo de la grilla de 80 px del sheet (1440..1570): rescomp no la tomaba. Se guardo cruda en res/sprites/foot_soldier_ledge_jump_src.png y tools/gen_foot_ledge_jump.py la acomoda como ULTIMA fila de cada hoja (morado = anim 18; 4 px de arriba y 1 de abajo del cuadro 2 se recortan por la celda de 80). Para los demas tipos se recolorea (traje morado 1,2,3 -> naranja/blanco/amarillo, resto al color mas cercano) y se centra sobre su idle: yellow(9), orange(9), gun(8), white(11), knife(9), hammer(6), spear(7). Provisorio hasta que el artista dibuje la propia. El script corta cada hoja a sus filas originales: se puede correr de nuevo (y hay que correrlo DESPUES de gen_foot_weapons.py).
- stage_level.c: al cruzar la banda del escalon (3-1 vereda/canal, 7-1 plataforma) un soldier que camina (PATROL/CHASE) y cuyo tipo tiene la fila (enemyLedgeJumpAnim, enemy.c) salta: 3 cuadros parado, 4 inicio, 14 en el aire (arco: +8 px al bajar; al subir medio escalon + 8), 6 aterrizaje. La posicion logica cambia de piso en el acto como antes; lo que se anima es eStepZ y el cuadro. Si deja de caminar (ataque, golpe...) el salto se corta y vuelve a decaer como antes. Sube y baja con la misma animacion.
- Sin probar en emulador: rescomp de enemies.res (todas las filas nuevas presentes en el indice esperado) y gcc -fsyntax-only de stage_level.c y enemy.c.

## Misil de Frosty: busca la espalda
- Misil con 5 filas de rotacion (0..90 grados) x 2 cuadros, espejado H/V para los 16 rumbos.
- Direccion con giro limitado: apunta 26 px detras de la tortuga, por eso rodea con vueltas amplias; las curvas se cierran con el tiempo y cerca del objetivo; sube un poco la velocidad.
- Si pasa por delante vuela sobre la cabeza. Constantes FR_MIS_* en src/frosty.c.

## 28/10 - misil de Frosty lento + graficos rotos
- Misil: cosFix16/sinFix16 devuelven FIX16 de 6 bits fraccionarios (+-64), no +-1024; el avance usaba >>10/>>11 y iba 16 veces mas lento. Ahora >>6/>>7.
- Graficos rotos (globos Fire!/Hang on April, cuadros sueltos de tortugas y foot soldiers): la ROM paso de 4 MB (4239075 bytes usados) y lo que queda despues de 0x400000 (p.ej. roof_baloon en 0x404ce2) sale mal. Se sacaron de audio.res 6 WAV sin uso (55 KB): lost_life_turtles_vo, one_up_sfx, special_attack_sfx, jump_attack_sfx, mike_don_attack_vo, leo_raph_attack_vo. check_mapper.py avisa si pasa de 4 MB.

## 28/10 - WAV a 6650 Hz (halfRate)
- XGM2 solo acepta 13300 o 6650 Hz. tools/gen_wav_6650.py pasa los 46 WAV de audio.res a mono 6650 Hz con filtro (res/audio/6650/), guarda los de partida en res/audio/originales_pre6650/ (los de res/audio no se tocan) y apunta audio.res ahi con " 6650". Los PCM bajan de ~680 KB a ~356 KB.
- Todas las llamadas XGM2_playPCMEx pasan halfRate = TRUE (salvo la voz de la intro, que no esta en audio.res). BOSS_VO_RATE, SWR_VO_RATE y LVL21_PCM_RATE = 6650 (duraciones por bytes).
- Los 6 WAV sin uso se dejan comentados en audio.res.

## 28/10 - cutscenes comprimidas
- cut_splinter_bg, cut_sewer_bg y cut_sewer_fg pasan de NONE a FAST (LZ4W): tiles 6336->3530, 5376->2622, 8864->4732 y mapas 2240->~380 c/u: ~15 KB menos. cut_accident (18 KB) sigue sin comprimir por la regla del heap.

## 29/10 - fix: no compilaba res/player.c
- Los 6 WAV que se habian sacado "por sin uso" (jump_attack_sfx, leo_raph_attack_vo, mike_don_attack_vo, special_attack_sfx, lost_life_turtles_vo, one_up_sfx) los usa res/player.c (el chequeo solo miro src/). Vuelven a audio.res (a 6650 Hz) y res/player.c reproduce con halfRate = TRUE.

## 29/10 - cutscene antes del Technodrome (SCENE_CUT_TECHNODROME)
- showCutTechnodrome (cut_scenes.c): fondo "Technodrome fundo_01" en BG_B (PAL0) + "machine_01" en BG_A (PAL1), musica music_techno_cutscene (una pasada, 9,8 s; setLoopNumber(0) antes del play), si juega Leo: sprite de Leo y a los 2 s el globo "There it is" (PAL2). START saltea; dura 10 s y sigue SCENE_S6_TITLE. Se saco la pantalla provisoria de scenes.c.
- tools/gen_cut_techno.py: indices de paleta con el mismo color MD unificados + tiles casi iguales (<=4 px, 1 nivel de color) fusionados: 896+469 -> 881+460 tiles. VRAM justa: planos 64x32 (VDP_setPlaneSize), SPR_initEx(64).
- fundo_02..05 solo cambian la zona derecha (agua/tunel, 224 tiles por cuadro); machine_02..05 y turtles_01..05 no aportan nada nuevo (Leo y globo son estaticos). No se animo el fondo (VRAM).
- (29/10) Animacion por paleta del fondo del Technodrome: fundo_01..05 solo cambian en el tunel (venas grises) y un brillo leve del agua. Los 4 grupos de pixeles con la misma secuencia de colores (3019 de 5089 px cambiantes, 59%) tienen indice propio en PAL0 (3, 4, 8, 12) y el codigo les cambia el color cada TCH_PAL_STEP_TICKS ticks (cut_techno_pal.h, generado). Tiles 883 + 460.

## 29/10 - paleta temporal del foot purple (idea del artista)
- tools/gen_temp_palette.py (idempotente, --revert): los 3 morados de la paleta "chamas" (PAL2, indices 1-3) pasan a (72,0,145) / (145,36,218) / (182,109,255) (los de NEW_PALETA_FOOT_SOLDIERS.act) y los 2 violetas de la paleta de las tortugas (PAL1, indices 11-12) a (72,0,145) / (145,36,218), como en la hoja nueva de Leo del artista. Solo se reescribe el chunk PLTE de 84 PNG de res/ (log en tools/gen_temp_palette_log.json); los pixeles no cambian. No se tocaron res/sprites/players/orig ni _descartados.
- OJO: res/sprites/players/raph_new_13x13.png tiene ademas el arreglo de Raph sin commitear: queda con la paleta nueva pero fuera del commit.

## 29/10 - muerte del foot de la LANZA = la del purple
- tools/spear_purple_death.py copia la fila 5 (ENEMY_ANIM_EXPLODE, 6 frames) de foot_soldier_purple_13x13.png a la fila 6 de foot_spear_gen.png (SPEAR_ANIM_EXPLODE), en SEQ [0,1,1,2,3,4,4,5] (8 casillas de 6 ticks = 48 ticks = los 6 frames x 8 del purple). Lo llama gen_foot_weapons.py al final.
- enemy.c: la lanza usa ENEMY_EXPLODE_TIME (48, igual que antes) y ya no parpadea al morir (termina con la explosion). El martillo sigue con su caida + parpadeo.
- ROM: ~+3 KB (comprimido por rescomp). No probado en emulador.

## 30/10 - la PUERTA por la que entra Traag (Technodrome)
- Capturas del arcade (tools/techno_door_src/arcade_00..06.png) alineadas con el mapa: pixel arcade (ax,ay) = pantalla del juego (ax+10, ay-17) con la camara en (4352, 2592) (98 % de pixeles iguales en la pared).
- tools/gen_techno_door.py (idempotente; lo llama gen_level8_1.py): repinta en techno_map/techno_tiles el HUECO ABIERTO de la puerta (donde el mapa traia un rectangulo gris liso, indice 8) con la paleta del mapa, y genera res/images/lvl_8_techno/techno_door_closed.png (48x144, ~70 tiles) y techno_door_fly.png (64x96, ~78 tiles), ambos con pal_techno. Vuelve a empaquetar por bloques (200 bloques, el tope es 256). Tiles unicos en la pantalla del jefe: 219 (cache de 512).
- level8_1.c: la puerta cerrada es un sprite (PAL0, depth maximo) que se crea con la camara en x >= 4000; al cumplirse la condicion del jefe se suelta, Traag entra con traagSpawnDoor (aparece en el hueco x 4594, pies 2740, 50 frames en la pose de caminar y despues los 6 px que le faltan), suena capsule_door_sfx (PROVISORIO) y la puerta vuela a 6 px/f hacia la izquierda hasta salir de pantalla (SPR_addSpriteSafe: sin VRAM no se ve la puerta volando, el resto sigue igual).
- Tiempos y velocidad de la puerta: estimados (las capturas no traen tiempo; entre una y otra la puerta avanza 64 px). Pose de Traag al salir: la de caminar (frame 0) mirando a la izquierda; en el arcade parece mirar a la derecha.
- No probado en emulador.

## 30/10 - laseres de la puerta + electrocucion de las tortugas
- Arcade: despues de que la puerta sale volando aparecen en el hueco 3 barras amarillas que titilan; la tortuga que las toca se electrocuta. Capturas en tools/electro_src/arcade_laser_0..2.png (0 = solo las barras, 1 y 2 = los dos cuadros de la electrocucion de Leo).
- Barras medidas del arcade: tubo de 4 px x 96 (borde amarillo, centro claro, tapita abajo), A en arcade (224,49), B y C corridas +12 x / +12 y (perspectiva del hueco). Mundo: x 4586/4598/4610, tope 2624/2636/2648, lane (base) 2720/2732/2744.
- src/techno_lasers.c/.h (tlStart / tlUpdate / tlEnd): 3 sprites de techno_laser_bar (PAL1, indices 7 y 13 de las tortugas; tools/gen_techno_laser.py, 2 cuadros 8x104 = 13 tiles c/u). Titilan TL_ON_FRAMES=12 / TL_OFF_FRAMES=6 (ESTIMADO: las capturas no traen tiempos) y solo pegan encendidas. Pega si la tortuga esta a <=14 px de la barra en x y <=8 en la lane (en el suelo o en el aire). TL_DMG=2 barras, suenan electric_shock_sfx (CH3) + shock_pain_vo (CH2). level8_1.c: tlStart a L8_LASER_DELAY=70 cuadros del golpe de Traag (estimado), tlUpdate por cuadro, tlEnd al salir.
- player.h/.c: ANIM_ELECTRO = 30 (fila 30 de las hojas), playerHasElectroAnim, playerElectroHit (modelo playerBurnHit): quieta PLAYER_ELECTRO_FRAMES=48, los 2 cuadros alternan a mano cada PLAYER_ELECTRO_TICK=4 (STATE_HURT con rama propia; sin auto-animacion), invencible 48+45. Sin la fila: golpe liviano.
- tools/gen_turtle_electro.py: recorta los 2 cuadros de Leo de las capturas (diff contra la sin tortuga) y pasa los colores a PAL1 -> res/sprites/turtle_electro.png (2 x 96x72). tools/add_electro_row.py los agrega como fila 30 a las 4 hojas (el MISMO cuadro en las 4, hasta que se rippeen los de cada una: reemplazar turtle_electro.png y volver a correr add_electro_row.py). Orden de herramientas: gen_players_new.py -> add_demutant_row.py -> add_frozen_rows.py -> add_electro_row.py.
- VRAM: la estrella amarilla entera subia maxNumTile de la hoja de 64 a 81 (+17 tiles por jugador en TODOS los niveles); se le recortaron las puntas (STAR_REACH=6 px alrededor del cuerpo) y queda en 64 como antes (el cuadro mas grande de la fila mide 56). Los cuadros definitivos tienen que entrar en 64.
- raph_new_13x13.png: el commit lleva solo la fila 30 sobre la version del HEAD; el arreglo de Raph sin commitear (fila 18) sigue en el working tree.
- No probado en emulador. Verificado: rescomp compila level8_1.res y las 4 hojas, gcc -fsyntax-only limpio en techno_lasers.c, player.c y level8_1.c.

## 30/10 - la VAN estrellada (techo y paragolpes verdes) sobre el fondo de la fabrica
- "VAN_VERDE FACTORY.png" (105x224, paleta de las tortugas, solo los verdes 2/5/8) se superpone al bg_factory.png en su esquina (0,0) y coincide con la captura. Dibujo real: 80x113 px, 2 piezas. bg_factory (PAL0) no tiene verde, por eso van como sprites en PAL1.
- tools/gen_van_overlay.py recorta las 2 piezas: van_roof_gen.png (64x32, mundo (0,0)) y van_bumper_gen.png (64x64, mundo (16,49)). rescomp: techo 28 tiles / 2 sprites VDP, paragolpes 30 tiles / 5 sprites VDP (58 tiles de VRAM en total mientras estan en pantalla).
- level7_1.c (vanInit/vanUpdate71): se crean en levelInit (estan durante la intro de los Mousers), atras de todo (SPR_MAX_DEPTH, prioridad baja), se mueven con la camara y se SUELTAN cuando camX >= 80 (no ocupan VRAM en las peleas). Con 3-4 jugadores (stageLite) no se ponen.
- OJO: el techo (y 0..29) cae en la franja del HUD: x 0..39 es libre, x 40..58 queda dentro del marco del P1 (y el marco es un sprite, va por delante). Solo se ve mientras la camara esta en x < 59.
- No probado en emulador. Verificado: rescomp + gcc -fsyntax-only.

## 30/10 - musica del epilogo y de los creditos
- audio.res: music_epilogue ("21 - Epilogue.vgm", 12032 B en XGM2) y music_turtle_boogie ("22 - Turtle Boogie.vgm", 33280 B). Los dos SIN punto de loop. ROM +45 KB (3816 -> ~3861 KB de 4096; NEAR 2642 -> ~2687 KB de 3072).
- Duraciones (header VGM, total # samples @ 44100): Epilogue 1693440 = 38,40 s (2304 cuadros NTSC / 1920 PAL); Turtle Boogie 3503668 = 79,45 s (4767 NTSC / 3972 PAL).
- ending.c: endMusicStart (XGM2_setLoopNumber(0) ANTES del play) / endMusicStop. endFrames cuenta los cuadros desde el play (endWait y crStep).
  - Epilogo: el tipeo del texto queda igual (~16 s NTSC) y la pausa final (antes 8 s fijos) dura hasta EPI_MUSIC_LEN: la escena termina con el vgm.
  - Creditos: ya no hay un tiempo fijo por pantalla (4 s, la ultima 6 s: ~105 s en total, mas que el vgm). Cada pantalla se queda lo que falta de vgm - fundido final (30) - tipeo de las que siguen - 2 s extra de la ultima, repartido entre las que quedan; la ultima se queda con el resto. Simulado: ~3,2 s por pantalla y la escena termina en 4767 cuadros NTSC / 3972 PAL (= el vgm).
  - START sigue cortando; al salir se hace XGM2_stop y setLoopNumber(-1).
- No esta en el sound test (res/music tiene dos "21": Epilogue y Winter's Here; el sound test numera las extras por posicion).
- No probado en emulador. Verificado: rescomp compila los 2 XGM2, gcc -fsyntax-only de ending.c, check_mapper (con los tamanos nuevos entra).

## 30/10 - la CAMIONETA de las tortugas al terminar el garage (nivel 4)
- Pedido: al terminar el nivel y salvar a April, la camioneta (res/images/lvl_4_garage/TURTLE_VAN.png: puerta cerrada / abierta) entra por la izquierda, abre la puerta, las tortugas "entran", se cierra, vibra dos veces y sale por la derecha; April desaparece cuando la tapa. Capturas del arcade en res/images/lvl_4_garage/secuencia/1678..1714.png (sin commitear: son referencia).
- Medido de las capturas (plantilla contra el dibujo; pantalla del juego = captura - (2, 0)): la camioneta entra decelerando (x de pantalla -208, -148, -106, -68, -38, -14, 4, 14, 20: una captura = un punto), queda parada en x = 20 (su fila 0 en y de mundo -2), vibra +2/-2 px y sale acelerando.
- COMO SE DIBUJA: dibujo de BG_A (30x18 tiles = 240x144 px), NO sprites: 48 sprites de hardware y 30 tiles por linea con el HUD (18) + las tortugas pasan el limite de 40 tiles/linea. En el garage BG_A esta libre (fg NULL, HUD en WINDOW) y stage_level ya trae stageAOffX/Y (el relleno de la nieve): la camioneta se desliza con el scroll del plano, pixel a pixel, sin reescribir tiles. Prioridad baja: las tortugas (sprites) van por delante. El HUD (WINDOW) tapa los 32 px de arriba (el techo), como los paneles del HUD del arcade.
- tools/gen_garage_van.py: parte TURTLE_VAN.png (descarta la tira de muestras de la paleta, filas 0..7), arma 4 estados de la puerta corrediza (el panel con las cajas se corre 66 px: 0 cerrada, 22, 44 = cuadros intermedios armados con el panel del dibujo cerrado sobre el interior del abierto, 3 = el dibujo abierto del usuario tal cual) y deduplica tiles con flips: 468 tiles unicos (14,6 KB) + 4 mapas de 18x30 u16 (4,2 KB) + paleta de 16 (van_pal_gen.png). Verificado: los 4 estados se reconstruyen pixel a pixel desde tiles + mapas. Salida: van_tiles.bin, van_map.bin (BIN NEAR en level4_1.res), van_pal_gen.png (PALETTE pal_van), src/level4_1_van.h.
- VRAM: los 468 tiles van en VRAM de sprites. Un sprite OCULTO (copia de la definicion de garage_cone con maxNumTile = 468, sin carga automatica de tiles) reserva el bloque; los tiles suben por la cola de DMA (48 por frame, ~10 frames). sprDefragLock se sube mientras vive; si un defrag de afuera lo muda, se detecta (cambio de indice) y se recargan los tiles. Sin 468 tiles contiguos libres durante 120 frames: se saltea la camioneta y el nivel cierra como antes. PAL2 lleva la paleta (jefes y capsula ya no estan).
- Plano de 512 px: lo que sale por un borde reaparece por el otro (la camioneta mide 240 y la pantalla 320): garage_van.c blanquea las columnas que se repetirian (vx < -192: las primeras; vx > 272: las ultimas; estan fuera de pantalla donde corresponde, no se pierde nada).
- src/garage_van.c/.h (vanInit / vanUpdate / vanRelease / vanAprilCovered): VRAM -> carga -> las tortugas se quedan quietas (stageScriptMask, como la salida del 3-1) -> entrada (54 frames, tabla medida, interpolada) -> parada 10 frames -> puerta en 3 pasos de 5 frames -> las tortugas caminan frente a la puerta (lane 156/164) y saltan al hueco de a una (playerExitJumpStart, 18 frames, 14 de separacion) y se ocultan -> 12 frames -> puerta cerrando -> 12 -> 2 vibraciones (+2/-2 px, 4 de cada 12 frames) -> 10 -> sale (x = 20 + t^2/2) -> 40 frames libres -> el nivel cierra (suena la musica de stage clear). Tiempos: ESTIMADOS (las capturas no traen reloj). Sonidos PROVISORIOS: car_sfx al entrar y salir, capsule_door_sfx al abrir y cerrar.
- level4_1.c: capDone41 / aprHidden41. Al terminar la capsula (CAP_HOLD) se la libera y sigue la camioneta; bossUpdate41 devuelve TRUE cuando vanUpdate termina. April se libera cuando la camioneta cubre su x (vx >= -75: ya tapa su centro) y no se vuelve a crear. Antes de ese punto la camioneta (prioridad baja) pasa por DETRAS del sprite de April unos 5 frames (no hay tapado parcial).
- NO incluido: el globo "Let's move it" que sale en el arcade sobre la camioneta mientras vibra.
- No probado en emulador. Verificado: rescomp compila level4_1.res (van_tiles 14976 B, van_map 4320 B), gcc -fsyntax-only limpio en garage_van.c y level4_1.c. ROM: ~+20 KB (NEAR).

## 30/10 - garage: sin la capsula del taladro antes de la camioneta
- Despues de probar la camioneta, Gustavo vio que antes salia la capsula del taladro (la del 25/10): en el arcade no esta en este final. level4_1.c: LVL41_CAPSULE = 0 la desactiva (el codigo queda; con 1 vuelve). Ahora, cuando April ya saluda (APR_WAVE), espera CAP_WAIT_T = 40 frames y entra la camioneta. Se pierde con la capsula el globo "Oh, no. it's that overgrown cork-screw again" y el temblor de piso.
- No probado en emulador. gcc -fsyntax-only limpio.

## 30/10 - la camioneta: globo y voz "Let's move it"
- Globo: tools/gen_globos.py suma ("lets_move", 368, 8, 64, 32) de la hoja del arcade -> res/sprites/lets_move_baloon.png (PAL1 como los otros). level4_1_far.res: SPRITE lets_move_bubble 8 4 FAST (32 tiles, FAR junto a cork_bubble).
- Voz: res/audio/lets_move.wav (mono 8-bit 8000 Hz, 0,76 s, ya fuerte: rms 28%) -> original copiado a originales_pre6650/, res/audio/6650/lets_move.wav (6650 Hz, rms bajado a 22% = el nivel de los otros VO, pico 79%); audio.res: WAV lets_move_vo XGM2 6650 (5120 B). Se toca en CH2, prioridad 15.
- garage_van.c (VS_SHAKE): 1ra vibracion; a los 12 frames suena el VO y aparece el globo (pantalla x 110, mundo y 49: medido de las capturas 1703-1707, donde esta quieto en (112,48) de captura); el globo dura el VO (46 frames NTSC, calculado de sizeof) + 6; la 2da vibracion cae al final del globo; 10 frames despues arranca la camioneta. Sin VRAM libre para el globo (SPR_getLargestFreeVRAMBlock) se omite pero el VO suena igual.
- No probado en emulador. rescomp (level4_1_far.res, el WAV) y gcc -fsyntax-only limpios.

## 30/10 - cutscene del beso tras el garage (SCENE_CUT_KISS)
- Pedido: despues del garage (y la camioneta) sigue la escena en que April besa a la tortuga ("I owe you one"); la bandana cambia segun la tortuga que juega, y con varios jugadores va la del que tiene mas puntos en ese momento. La voz la agrega Gustavo despues.
- Fuente: res/images/lvl_4_garage/1500_1523/ (24 cuadros 320x224 en dos capas: TURTLES = Leo sobre salmon con una silueta negra donde va April, el globo y los corazones; APRIL = April con el indice 0 transparente). Las dos capas son planos de 40x28 tiles: la tortuga en BG_B (PAL0), April en BG_A (PAL1), el globo como sprite (PAL2, copia de la paleta de la tortuga sin repintar).
- tools/gen_cut_kiss.py: deduplica tiles de las dos capas y los 24 cuadros (893 tiles unicos = 28,6 KB; el 0 es vacio), guarda el mapa del cuadro 1 (2 x 40x28 u16 con la paleta en los bits 13..14) y, para los cuadros 2..24, solo lo que cambia respecto del anterior (kiss_delta.bin, 3,6 KB; el beso cambia ~280 tiles de April y ~110 de la tortuga). Se verifica reconstruyendo los 24 cuadros pixel a pixel. Salidas: res/images/lvl_4_garage/kiss/ + src/cut_kiss.h (constantes). Vista previa: kiss/_preview.png (sin commitear).
- Retoques de las capas: (1) en los cuadros 5..10 la capa de April tiene un hueco de 708 px (el pelo/cara que el globo tapaba en la captura): se rellena con el cuadro 1; (2) el globo se saca de la capa de la tortuga (se usa el cuadro 1 debajo) y se arma como sprite con los pixeles que el cuadro 5 tiene de mas (64x32 en (122,48)): es el globo AZUL con borde violeta de esta escena del arcade (el de la hoja de globos es el celeste/violeta de los otros; si se prefiere ese, cambiar la seccion "globo" del generador); (3) un pixel suelto en (256,112) de April y otro en x = 0 del cuadro 6 de la tortuga se descartan.
- BANDANA: en la capa de la tortuga la bandana y las munequeras de Leo son los indices 10 (azul claro, 0,119,206) y 11 (oscuro, 72,0,145); el codigo (cut_scenes.c, KISS_BAND) los repinta en PAL0 antes del fundido: Leo azul, Mike naranja (255,87,0 / 204,60,0), Don violeta (145,36,218 / 72,0,145), Raph rojo (206,0,0 / 146,0,0), Slash magenta (los colores de su hoja). Los colores de Mike y Raph los elegi yo (en el juego Mike no tiene sombra de bandana y la de Raph es naranja): se cambian en la tabla KISS_BAND.
- TORTUGA: kissTurtle() mira numJugadores() y playerPersistPeek (el puntaje que el nivel guardo al ganar): gana el de mas puntos; empate = el jugador de menor numero; uno sin vidas solo cuenta si no queda otro. Con 1 jugador es la suya.
- Flujo: SCENE_CUT_KISS (scenes.h, main.c) entre SCENE_4_1 y SCENE_S4_TITLE; level4_1.c: .nextScene = SCENE_CUT_KISS; showCutKiss() (cut_scenes.c) devuelve SCENE_S4_TITLE. No esta en el menu de pausa (el garage sigue entrando por SCENE_4_1).
- Tiempos: ESTIMADOS (los cuadros no traen reloj): 10 ticks por cuadro a 60 Hz (8 a 50 Hz) = 4 s en total + 2 s con el ultimo cuadro; el globo sale en los cuadros 5..10 (KISS_BUB_FIRST/LAST). Se ajusta con KISS_STEP_TICKS y KISS_POST_SECS. START la saltea.
- VOZ: gancho listo, kissVoice() (cut_scenes.c) se llama cuando aparece el globo; tiene la linea XGM2_playPCMEx(owe_you_vo ...) comentada. Para activarla: WAV 6650 Hz en res/audio/6650/ + "WAV owe_you_vo ... XGM2 6650" en audio.res, y descomentar.
- VRAM: 893 tiles de planos + 32 del globo, plano de 64x32 y SPR_initEx(64) como el Technodrome. Los tiles suben por la cola de DMA (64 por cuadro de video, ~14 frames en negro). ROM: ~+37 KB (NEAR).
- No probado en emulador. rescomp compila cutscenes.res (kiss_*), gcc -fsyntax-only limpio en cut_scenes.c, main.c y level4_1.c.

## 30/10 - HUD: marco del P2 con tiles basura ("PRESS START" sin borde) - subidas repartidas
- Sintoma (captura en el 2-1, 1 jugador): el marco del P2 sin borde blanco y con restos de tiles de tortugas/enemigos; el del P1 bien. Tambien en otros niveles.
- Causa (leyendo SGDK, sprite_eng.c loadTiles + dma.c): los tiles de un sprite suben por la cola de DMA, con tope de 7200 bytes por frame en NTSC (DMA_TRANSFER_CAPACITY_NTSC; el buffer temporal de 8 KB de los sprites comprimidos no es el limite: sin comprimir el tope es el mismo). Cuando un frame pide mas, DMA_queueDma/DMA_allocateAndQueueDma fallan, loadTiles lo ignora y el motor igual borra NEED_TILES_UPLOAD: un sprite que no cambia de frame (el marco) queda con la VRAM vieja para siempre. Al arrancar el nivel se crean juntos los marcos (1 KB c/u), las tortugas (5,4 KB por frame 104x104) y enemigos.
- Arreglo (scenes.c): (1) hudInit = hudCreateSprites + SPR_update + SYS_doVBlankProcess: los marcos suben en su propio frame, antes de crear las tortugas. (2) hudPlayerUpdate vuelve a pedir la subida de los marcos (sprRequestUpload: bit NEED_TILES_UPLOAD 0x0004 de sprite_eng.c) en las llamadas 8, 40 y 160 (unos 4, 20 y 80 frames con 2 jugadores, el doble con 1). push_start no hace falta: alterna de frame cada 32 y se corrige solo.
- Si no se corrige: el defecto vendria de otra parte (VRAM pisada por otro bloque o defrag), no del tope de DMA.
- No probado en emulador. gcc -fsyntax-only de scenes.c limpio (solo los warnings viejos de ex/ey).

## 31/10 - voz "I owe you one" (beso) e iron_ball nuevo
- res/audio/i_owe_you_one.wav (8 kHz 8 bit, 0,88 s, pico 100%, rms 27,8%): original copiado a originales_pre6650/, pasado a 6650 Hz con gen_wav_6650.convert y bajado x0,794 hasta rms 22% (pico 79%, el nivel de los otros VO) -> res/audio/6650/i_owe_you_one.wav, audio.res: WAV i_owe_you_vo XGM2 6650 (5.852 B). cut_scenes.c: kissVoice() la toca en CH2 (prioridad 15) al salir el globo (cuadro 5); el globo dura 6 cuadros x 10 ticks = 1 s, la voz 0,88 s.
- res/audio/iron_ball.wav NUEVO (8 kHz, 1,04 s, pico 96%, rms 22,5%, un golpe de metal con cola) reemplaza al viejo (0,2 s, pico 29%): original a originales_pre6650/iron_ball.wav, 6650 Hz SIN cambio de ganancia -> 6650/iron_ball.wav (6.916 B, antes 1.330). iron_ball_sfx lo toca cada pique de las bolas de la escalera del 1-1 (scenes.c, prio 15) y las del ascensor del Technodrome (techno_hazards.c, prio 8): sin tocar codigo. Ojo: dura 1 s y el pique del 1-1 es cada ~20 cuadros, asi que cada golpe corta la cola del anterior.
- KRANG tambien usaba iron_ball_sfx (al caer del techo, krang.c): para no cambiarle el sonido, el viejo quedo como res/audio/6650/krang_drop.wav (y su original en originales_pre6650/krang_drop.wav), audio.res: WAV krang_drop_sfx (1.330 B), krang.c lo usa. Si se prefiere el nuevo en Krang, volver a iron_ball_sfx en krang.c:655 y sacar la linea del .res.
- ROM: ~+11 KB (NEAR). Los WAV estan en .gitignore (quedan locales). rescomp compila los tres WAV; gcc -fsyntax-only limpio en cut_scenes, krang, scenes y techno_hazards. No probado en emulador.

## 31/10 - HUD: el marco del P2 se corrompe a mitad de nivel (2-1) - causa: SPR_defragVRAM
- Captura nueva (2-1, 1 jugador): al principio el HUD estaba bien; se rompio despues de golpear un parquimetro que salio volando y le pego a foot soldiers amarillos. El marco del P2 muestra restos del globo "Tonight I dine on turtle soup" (el del Shredder del principio del nivel) + "PRESS START" encima.
- Causa (SGDK sprite_eng.c, SPR_defragVRAM): re-asigna la VRAM de TODOS los sprites de VRAM automatica desde cero, EN EL ORDEN DE LA LISTA, y a los que cambian de lugar les marca NEED_TILES_UPLOAD. Todo se sube en el mismo SPR_update por la cola de DMA (7200 bytes/frame en NTSC); lo que no entra se descarta sin aviso y igual se da por subido. El marco (que no cambia de frame) queda con lo que habia antes en su lugar nuevo: la VRAM del globo ya liberado. Lo dispara sprVramFits (enemy.c) al entrar un enemigo con la VRAM fragmentada (aca: los foot soldiers amarillos + el parquimetro volador, que tambien es un sprite) y SPR_addSpriteSafe/ExSafe (jefes, capsulas...). Es la misma causa de fondo que la captura anterior (tope de DMA), con otro disparador.
- Arreglo (scenes.c, reemplaza el de las llamadas 8/40/160): hudHealTick() una vez por frame (vtimer) desde hudPlayerUpdate: (1) mira el tile base de los marcos (attribut & TILE_INDEX_MASK); si cambio -- o recien arranco el HUD -- vuelve a pedir la subida a los 2, 6 y 20 frames; (2) cada 64 frames la pide de todos modos (1-2 KB de DMA cada ~1 s). hudInit sigue subiendo los marcos en su propio frame.
- NO arregla: los demas sprites estaticos (props, globos...) que un defrag deje con tiles perdidos; solo se curan los que cambian de frame. Si se ve, la solucion de fondo es repartir los pedidos de subida despues de cada defrag (sprVramFits).
- No probado en emulador. gcc -fsyntax-only de scenes.c limpio.

## 31/10 - HUD con basura al romper el hidrante (2-1): mismo defrag, mas aviso
- Captura: tras destruir el hidrante el marco del P2 vuelve a mostrar restos de tiles de tortugas. street_2_1.c hydUpdate/hydOpen llaman sprVramFits() hasta 3 veces (rocio de ~67 tiles, chorro de 56, quieto): con la VRAM fragmentada dispara SPR_defragVRAM y de ahi el mismo problema del parquimetro (ver entrada anterior).
- Cambio: sprVramFits (enemy.c) llama hudHealSoon() (hud.h / scenes.c) justo despues de SPR_defragVRAM: los marcos suben de nuevo a los 2, 6 y 20 frames sin esperar a que hudHealTick vea el cambio de tile base. Sigue el pedido periodico cada 64 frames.
- Duda abierta: si el defecto se ve DESPUES de este arreglo y dura mas de ~1-2 s, la causa no es la subida perdida (los marcos se re-suben solos) y hay que buscar quien pisa esa VRAM.
- No probado en emulador. gcc -fsyntax-only de enemy.c, scenes.c, street_2_1.c y level2_1.c limpio (solo warnings viejos).

## 31/10 - 2-1: franja negra abajo a la izquierda + sonido del cartel
- Captura: en el nivel 2-1, tramo de calle (x < 1254), se veia una linea negra al pie de la pantalla. Causa: el arte de esas columnas termina en la fila de pixeles 255 y con camY 33..39 (el corredor solo fuerza camY=32 mientras camX < 1254) se ven hasta 7 lineas mas abajo = celdas sin arte = tile 0 = negro.
- Cambio: tools/gen_level2_1_bg.py (pad_street_bottom, PAD_*): copia la fila lisa 254 de la calle sobre las 16 lineas siguientes de esas 1254 columnas. Se aplica DESPUES de build_corridor, asi las tablas de camara no cambian. Resultado: la fila de celdas 32 queda con arte en las 157 columnas de la calle (la 33 no es alcanzable ahi). Pico del anillo de VRAM: 764/768 (igual que antes); la seccion 4 pasa de 126 a 125 tiles. Regenerado: 13 lvl21_secNN.png, src/level2_1_map.c (solo lvl21Map y el conteo de SecTiles).
- Ojo: el generador borra los PNG viejos (os.remove) y en la carpeta conectada no se puede borrar. Se corrio en /tmp y se copiaron los resultados encima. Tambien se corrigio el generador para que escriba el bloque NEAR del .res (la rama mapper lo habia agregado a mano y se perdia al regenerar).
- street_2_1.c billUpdate: al tocar el suelo el cartel suena iron_ball_sfx (CH3, prio 15), igual que las bolas de hierro.
- No probado en emulador. gcc -fsyntax-only de street_2_1.c limpio.

## 31/10 - Garage (4-1): la camioneta TCRI abre las puertas y bajan dos morados
- Pedido: en el arcade una de las camionetas estacionadas abre las puertas dobles de atras y salen dos foot soldiers morados (captura). Hay truck_door.png (123x81, puertas abiertas; indices 1..5 = los de la paleta del fondo). Es la camioneta GRIS "TCRI" (cuerpo amarillo, al lado del cajon PIPE PAINT), no la verde TRUST; las coordenadas BK de la oleada de x 415 (368/398) ya apuntaban a ella.
- Fondo (tools/gen_level4_1_bg.py): nueva region variable TRUCK (celdas 39..54 x 3..13 = 16x11). truck_door.png va pegado en (316,30) (medido: linea clara superior del panel y=30, bisagras x=337 y x=417). Variante 0 = cerradas (el fondo de siempre); 1 y 2 = las hojas cerradas comprimidas en X (32 y 14 px) con el interior de truck_door.png detras; 3 = ya de canto, se ve el lado de adentro (9 px); 4 = truck_door.png entero. Las luces traseras, el paragolpes y la patente quedan del fondo. Regenerado: bg_garage_tiles.bin (1974 -> 2164 tiles), bg_garage_var.bin, src/level4_1_bg.h (map.bin igual).
- VRAM: el generador sumaba los tiles de TODAS las variantes (656). Ahora calcula el peor caso EXACTO probando las combinaciones de variantes (una por region a la vez, como en sbgSetVariant): antes 607, con las puertas 611. level4_1.c: bgSlots = LVL41_BG_WORST + 64 (675; antes 672): el pool de sprites queda igual.
- Oleada: { SP_TRUCK, W, W } (antes W, W, P, P con BK). SP_TRUCK es un actor (specialSpawn/specialAlive de level4_1.c): abre las puertas de a 5 frames, espera 14, suelta el primer morado y 30 frames despues el segundo (stageSpawnEnemyAt con STAGE_FROM_TRUCK, centros x 362 y 392, lane 132). Cuenta como "vivo" hasta que salen los dos (la camara no se suelta antes). Si la oleada se repite, las puertas siguen abiertas y salen otros dos.
- Motor: STAGE_FROM_TRUCK (stage_level.h/.c) + initEnemyTruckSpawn (enemy.c/.h, somersault = 3): lane 132 pero dibujado 28 px mas arriba (jumpZ), camina bajando 1 px por frame; sin golpes hasta llegar; despues CHASE. stageSpawnEnemyAt posiciona el sprite en el acto (levelUpdate corre despues del bucle de soldiers).
- Sin sonido de puertas (no hay un WAV adecuado).
- No probado en emulador. gcc -fsyntax-only de level4_1.c, enemy.c, stage_level.c limpio (solo warnings viejos). check_mapper: ROM 3944 KB de 4096; lo NEAR ya pasaba de 3 MB antes (aviso viejo).

## 31/10 - Foot del martillo: muere con la muerte del purple (como la lanza)
- Pedido: que el foot del martillo muera igual que el purple, como ya se hizo con la lanza (29/10, b196273).
- res/sprites/foot_hammer_gen.png: la fila 5 (HAMMER_ANIM_EXPLODE; antes la caida de 4 frames sin explosion) pasa a ser la muerte del purple (fila 5 de foot_soldier_purple_13x13.png: sale volando, cae y explota). tools/hammer_purple_death.py (nuevo, usa remap/SEQ de spear_purple_death.py): celda del martillo 104x96, pies en el borde de abajo, cuerpo centrado en x=52; 6 frames del purple repartidos en 8 casillas de 6 ticks = 48 = ENEMY_EXPLODE_TIME. gen_foot_weapons.py lo llama al final (despues de la lanza). Solo cambia la fila 5 de la hoja; las demas quedan igual.
- enemy.c: enemyExplodeTime() del martillo = ENEMY_EXPLODE_TIME (igual que la lanza; vale 48 igual que FW_EXPLODE_TIME) y el martillo ya no parpadea al morir (termina con la explosion). enemy.h: comentario de HAMMER_ANIM_EXPLODE (8f).
- Arreglado de paso: nada mas. La llave (tirado) y el empuje de la muerte son genericos y no dependen del tipo.
- No probado en emulador. rescomp compila la hoja (SPRITE foot_hammer, anim 5 con 6 tilesets unicos / 8 casillas), gcc -fsyntax-only de enemy.c limpio. Comparado a ojo contra la fila del purple (misma direccion, misma posicion de los pies).

## 01/11 - The Sewer: el caiman del arcade (sin usar en el original) cruza el canal
- Pedido: meter el caiman en el Sewer; pasa de derecha a izquierda, muerde (con la boca abierta) a la tortuga que tiene de frente, no se lo puede lastimar (peligro de escenario como el tractor de nieve o el auto de la carretera), con la paleta del nivel (variante 3, ocre/ladrillo).
- Arte: res/images/lvl_3_sewer/sewer_gator_pal0.png (2 cuadros de 128x32, PAL0 = pal_sewer; sin los indices 1 y 14, que cicla el agua). Lo genera tools/gen_sewer_gator.py pal0 (variante C: BODY {90:12,123:7,139:9,156:8,180:13,213:11,222:10}, negro/sombra = 2 granate, ondas = 4, dientes = 10). Version con la paleta de las tortugas aparte (sewer_gator.png, no usada). res/level3_1.res (NEAR): SPRITE sewer_gator 16 4 FAST 0 (rescomp: 1,5 KB, maxNumTile 39). res/level3_1.h: extern agregado a mano (el build lo regenera igual).
- level3_1.c (swGator): una sola instancia; tres pasadas, cuando la camara llega a camX 200 / 480 / 760 y no hay jefe. Entra por la derecha (x = camX + 328), 1,56 px/f, sale por la izquierda. Boca cerrada 30 frames / abierta 18 (cuadro 1 / 0). Con la boca abierta, la tortuga que tenga la cabeza adelante (hurtCX +-12 contra x-8..x+44 del sprite, pies a +-12 del carril 206) pierde 2 barras y cae (playerHitBarsKnockdown, attackerX = pcx+16 => la tira a la izquierda), una vez por pasada y por tortuga; suena hit_turtles. Saltando no pega (playerCanBeHit). Y del sprite: fondo fila 222 = mundo 190; cuerpo en 192..210. Profundidad -206.
- VRAM: sprVramFits(maxNumTile) antes de crearlo; si no entra (2+ jugadores) espera 360 frames y se saltea esa pasada. Visibilidad a mano (como el tractor): el sprite de 128 px recien creado a la derecha daria la vuelta (X de 9 bits). swInit/swRelease lo reinician/sueltan.
- No probado en emulador. gcc -fsyntax-only de level3_1.c limpio con y sin ENABLE_BANK_SWITCH; rescomp compila el sprite. Ajustes probables al probarlo: SW_GATOR_BARS, tiempos de la boca, camX de las pasadas, zona de la mordida (SW_GATOR_BITE_X0/X1) y carril/TOL_Y.

## 01/11 - Reaccion al golpe normal de las tortugas: mas rapida
- Queja: la animacion de cuando las tortugas reciben un golpe normal (no el que las derriba) se veia muy lenta. Causa: los 4-6 cuadros de HIT_1 / HIT_2 (3 en HIT_BEHIND_1) duran 10 ticks cada uno (SPRITE ... FAST 10 en chars.res, igual que todas las anims), o sea ~40-60 frames de reaccion; STATE_HURT espera a que termine la anim.
- res/player.c, STATE_HURT: si la anim es HIT_1 / HIT_2 / HIT_BEHIND_1 y sprite->timer > PLAYER_HURT_ANIM_TICKS (res/player.h, 6), se lo baja a 6. Cada cuadro dura ~7 frames en vez de 11: la reaccion queda en ~28-42 frames. No toca el knockback (10 frames), la invencibilidad (45), el derribo (STATE_KNOCKED_DOWN) ni las otras anims (burn, electro, KO), porque solo actua en STATE_HURT y solo en esas tres anims. Para ajustar: PLAYER_HURT_ANIM_TICKS (10 = como antes; 4 = mucho mas rapido).
- No probado en emulador. gcc -fsyntax-only de res/player.c limpio con y sin ENABLE_BANK_SWITCH.

## 01/11 - Shuriken del naranja: reaccion liviana (ya no derriba)
- Aviso: el shuriken del naranja derribaba a la tortuga. Causa: pegaba con damagePlayer, que es footHit con volteo = PLAYER_ARCADE_CONTROL (desde el 18/10 todo golpe de foot soldier derriba, y el shuriken, el cuchillo, la lanza y el boomerang usan la misma regla).
- res/player.c: damagePlayerLight (nueva; declarada en player.h): mismas barras que footHit (1 exacta en NORMAL; PLAYER_ARCADE_HIT_BARS en las otras) pero volteo = FALSE => HIT_1 / HIT_2 / HIT_BEHIND_1 (la reaccion liviana, ya acelerada con PLAYER_HURT_ANIM_TICKS). Agarrada por un foot soldier se comporta como damagePlayer (frame 3 del HELD).
- Usada en los 4 sitios del shuriken: stage_level.c, level8_1.c y dos en scenes.c. Cuchillo, lanza, boomerang y golpes cuerpo a cuerpo siguen derribando (si se quejan: cambiar footHit / esos sitios).
- No probado en emulador. gcc -fsyntax-only de player.c, stage_level.c, level8_1.c y scenes.c limpio con y sin ENABLE_BANK_SWITCH.

## 01/11 - Cuchillo tambien liviano; la bala y la lanza vuelven a derribar (correccion)
- Pedido: que el cuchillo (el que tira el blanco) tampoco derribe; los demas (lanza, boomerang, melee) como estaban.
- Error mio en el commit anterior (05c70ad): shurikenCheckHitPlayer atiende TODOS los proyectiles (SHOT_SHURIKEN, SHOT_BULLET, SHOT_SPEAR, SHOT_KNIFE), asi que al cambiar los 4 sitios del shuriken a damagePlayerLight tambien quedaron livianos la bala de los fusileros y la lanza tirada. Corregido: enemy.c guarda el tipo del ultimo impacto (lastShotKind) y shurikenLastHitLight() (enemy.h) dice TRUE solo para SHOT_SHURIKEN y SHOT_KNIFE; los 4 sitios (stage_level.c, level8_1.c, 2 en scenes.c) usan damagePlayerLight si da TRUE y damagePlayer si no.
- Quedan derribando: bala, lanza (tirada y de melee), boomerang, martillo, y los golpes cuerpo a cuerpo (incluida la punalada y la patada del blanco del cuchillo, que van por enemyDamagePlayer). Liviano: shuriken y cuchillo tirado.
- No probado en emulador. gcc -fsyntax-only de enemy.c, stage_level.c, level8_1.c y scenes.c limpio con y sin ENABLE_BANK_SWITCH.

## 01/11 - Everdrive MD v2.6: el mapper funciona con SYS_resetBanks solo en 6 y 7
- Confirmado por el tester: la edicion FULL (mapper SSF) con SSF_BANKS_6_7_ONLY arranca y juega en el Everdrive MD v2.6 (tercer juego que le corre con el mapper, junto con el SSF2 y el Shinobi de Mr. Todd X). Antes de eso solo arrancaba la LITE.
- Reporta "algunos pixeles que parpadean", puede ser del original o nuestro: pedir cuando/donde (escena) y revisar si coincide con lo FAR leido por DMA_QUEUE (README del mapper, "Reglas para lo nuevo"). LITE no tiene ese riesgo (sin bank switch).
- tools/mapper/README.md actualizado (tabla y resultado). Mientras la ROM entre en 4 MB, la LITE sigue siendo la descarga recomendada.

## 01/11 - Autopista (5-1): basura del HUD sobre la ruta al final (barricada)
- Reporte del tester (0.4.0): en un nivel de la autopista, al final del camino, formas de los marcos del HUD (1UP/2UP...) tiradas sobre la ruta, en una capa por encima.
- Causa probable: las dos vallas de la barricada (fw_valla, 100 tiles) comparten tiles: la que se crea primero (valla[0], x = 1992) es la duenia y la otra (valla[1], x = 1976) apunta a su tile index. Pero la de x = 1976 entra en pantalla 16 px de camara ANTES, y SGDK sube los tiles de un sprite recien cuando se ve (AUTO_VISIBILITY): ese rato la segunda se dibujaba con lo que hubiera en esa VRAM (tiles del HUD).
- level5_1.c: la duenia pasa a ser la de x = 1976 (VALLA_OWNER = 1, la que entra primero) y la que apunta es la de x = 1992 (VALLA_FOLLOW = 0). endRelease suelta primero la que apunta y despues la duenia. Misma logica de seguir a la duenia si SPR_defragVRAM la muda (queda un cuadro de retraso en ese caso).
- Sin probar en emulador (no vi el fallo, es lo que sale de leer el codigo). gcc -fsyntax-only limpio con y sin ENABLE_BANK_SWITCH. Las motos (bikesStart) usan el mismo truco de tiles compartidos, pero ahi la duenia es la primera en entrar; no se toco.

## 01/11 - Creditos finales: TESTER / ROBOT-RANDOM
- ending.c, crEntries: nueva pantalla { "TESTER", NULL, "ROBOT-RANDOM" } entre los creditos del port (despues de RAY CASTELLO) y el THANK YOU final. Solo glifos de la fuente arcade (letras y guion). La duracion de cada pantalla se reparte sola contra el vgm (CR_MUSIC_LEN), asi que no hizo falta tocar tiempos: cada pantalla queda un poco menos; la ultima sigue cerrando con la musica.
- No probado en emulador. gcc -fsyntax-only limpio con y sin ENABLE_BANK_SWITCH.

## 01/11 - Rapto de April (final del nivel 1-2): suena el vidrio roto al salir por la ventana
- Pedido: en la cutscene en que Shredder se lleva a April por la ventana, que suene el vidrio roto (window_broken_sfx, el mismo que ya suena en el 2-1 cuando los foot entran por la ventana).
- scenes.c, cutScene case 4 (arco de Shredder hacia la ventana): en el cuadro SHREDDER_GLASS_T (28 de 36 del vuelo) se reproduce window_broken_sfx por SOUND_PCM_CH3, prioridad 14 (como street_2_1.c). Se eligio a ojo, poco antes del final del arco; si queda adelantado o tarde, tocar SHREDDER_GLASS_T (0..35). La escena sigue sonando en showEnding (el PCM no se corta al cambiar de escena).
- No probado en emulador. gcc -fsyntax-only de scenes.c limpio con y sin ENABLE_BANK_SWITCH.

## 02/11 - CONTINUE grande (1 jugador) y cartel de GAME OVER con ciclo de paleta
- Pedido (con capturas del arcade): (1) cuenta atras grande y roja en el centro cuando el unico jugador se queda sin vidas; (2) cartel GAME OVER (res/sprites/gameover.png, 5 variantes) como UN sprite + animacion de paleta, en el centro cuando se pierden todas las vidas (sin continuar o sin continues), con fundido a negro y el vgm "28 - Game Over.vgm"; (3) el mismo cartel + vgm tras los creditos, en lugar del "GAME OVER" en letras.
- Arte: tools/gen_gameover.py. El cartel tiene 5 variantes con la MISMA forma y distintos colores: se parte en "clases" de pixel (tupla de indices en las 5 variantes) y se guarda un solo cuadro de 112x32 + 5 paletas (src/gameover_pal.h, generado). Hay 16 clases coloreadas y un sprite admite 15 opacos: se fundieron las dos mas parecidas (236 px, costo 23); 3 de 5 cuadros quedan identicos al original y 2 con esos 236 px en un tono apenas distinto. Sprite: 56 tiles en vez de 280.
- CONTINUE grande: sprites en PAL1 (la paleta de las tortugas ya trae el rojo, indice 14, y el blanco) para no pisar ninguna linea del nivel ni los planos (BG_A es primer plano en varios niveles). continue_digits: 10 cuadros 40x56 estilo 7 segmentos; continue_label: "CONTINUE" con la fuente del HUD. Soporta 2 digitos (por si la cuenta arranca en 10 o mas; hoy CONT_START_SECONDS = 9, no lo toque). Si no hay VRAM de sprites cae al texto del HUD.
- "Solo": continueStepAll calcula que ningun otro jugador siga en la partida (todos los demas en CONT_OUT, o 1P). Con 2P y el companero vivo (o contando) queda el texto "CONTINUE?" en el HUD como antes; si el companero queda fuera mientras cuenta, pasa al centro (campo nuevo ContPlayer.big).
- GAME OVER dentro del nivel: se llama desde continueStepAll cuando todos quedaron fuera (un solo punto para los 6 niveles/motores). Fundido propio de las 64 colores a negro (0,8 s), se ocultan los sprites del nivel y se vacian BG_A/BG_B, y recien ahi se carga la paleta del cartel en PAL3 (las 4 lineas estan en uso en los niveles: PAL3 la usan los blancos, los jefes y capas de fondo; con el cartel ya visible durante el fundido se recolorearian). Suena music_gameover (res/audio.res, 3,5 s, sin loop), el cartel rota 5 paletas cada 5 cuadros, se queda >= 4 s (START lo saltea tras 1,2 s) y se apaga. showGameOver detecta que ya se mostro (gameOverTakeShown) y va directo a las iniciales.
- Tras los creditos showGameOver muestra el mismo cartel y jingle (gameOverScreen). Si el cartel no consigue VRAM de sprites, vuelve el "GAME OVER" en letras.
- Se agrega res/gameover_res.res/.h (NEAR), src/gameover.c/.h. clearSceneEx y contResetAll olvidan los punteros del CONTINUE grande.
- NO probado en emulador ni en hardware (solo gcc -fsyntax-only con y sin ENABLE_BANK_SWITCH y rescomp). A mirar: que el numero quede bien centrado/alto, la velocidad de la paleta (GO_PAL_PERIOD), la duracion del fundido (GO_FADE_IN_T10) y que en todos los niveles se vea el ultimo cuadro del nivel mientras funde.

## 02/11 (2) - CONTINUE grande por encima de todos los sprites
- gameover.c: rotulo y digitos con SPR_setDepth(SPR_MIN_DEPTH) al crearse y de nuevo en cada contBigShow (una vez por segundo), por si otro sprite (globo, jefe) se puso en MIN despues. Ya tenian prioridad de tile alta (por encima de los planos). No probado en emulador.

## 02/11 (3) - Tema del CONTINUE y Technodrome (Hyperstone Heist) en el sound test
- audio.res: music_continue ("27 - Continue.vgm", 35 s sin loop, 5 KB) y music_technodrome_hs ("29 - The Technodrome (Hyperstone Heist Drum Samples).vgm", 13 KB una vez convertido; el VGM pesa 2,3 MB pero xgm2tool lo deja chico). El nivel 6-1 NO cambia: sigue con music_technodrome.
- Tema del continue (scenes.c, contMusic): suena solo mientras la cuenta va GRANDE (un jugador, o el companero ya fuera). Al apretar START (o si el companero vuelve y la cuenta pasa al HUD) se reanuda el tema del nivel desde el principio: playMusicVol ahora recuerda el ultimo tema/volumen (lastMusic). Si la cuenta llega a 0 no se reanuda nada: sigue el jingle del GAME OVER. Todos los temas de los niveles pasan por playMusicVol (unico XGM2_play de scenes.c), asi que lo recordado es el tema vigente; si un jefe tiene su tema pendiente tras la voz (boss_vo) y el jugador cae justo antes, se reanudaria el tema anterior.
- Sound test: la pista nueva es BGM29 y va entre BGM18 y las extra (A B A C A B B: 20 y 21). Como el numero ya no es correlativo, scenes.c tiene la tabla soundNums (con chequeo de tamano en compilacion). Los jingles 27 y 28 no estan en el sound test (no se pidio).
- Los .vgm siguen fuera de git (.gitignore). res/audio.h se regenera al compilar (le agregue las dos externs a mano para el chequeo).
- No probado en emulador (gcc -fsyntax-only con y sin ENABLE_BANK_SWITCH, rescomp de los dos VGM sin avisos). Ojo: no se si el XGM2 toca bien las muestras de bateria del 29 (el audio.res ya avisa que XGM2 reproduce PCM a una sola frecuencia); escucharlo en el sound test.

## 02/11 (4) - La cuenta del continue grande dura lo que el vgm
- music_continue dura 35 s (sin loop) y la cuenta era de 9 s: sonaba cortado. Con la cuenta grande (un jugador) ahora arranca en CONT_SOLO_START_SECONDS = 34 y baja de a un digito por segundo (el 0 tambien dura 1 s): 35 s, justo el vgm. La cuenta del HUD (2P con companero) sigue en 9.
- El texto del HUD ahora admite 2 digitos (si el companero vuelve y la cuenta pasa del centro al HUD con >= 10); CONT_MSG_TOTAL_W 10 -> 11 (cols 15..25, los marcos arrancan en la 26).
- No probado en emulador. Si 35 s se hace largo, se puede dejar la cuenta en 9 y alargar cada digito (35/10 s), o cortar el vgm; se cambia CONT_SOLO_START_SECONDS.

## 02/11 (5) - Golpes de foot soldier: el 3ro seguido derriba; la patada voladora de una
- Antes (desde el 18/10, PLAYER_ARCADE_CONTROL=1) TODO golpe de foot soldier derribaba. Ahora, en enemyDamagePlayer (enemy.c):
  * Patada voladora -> damagePlayer: derribo de una. Es la FLYKICK del blanco y del cuchillo y la KICK del morado y del naranja (la KICK del cuchillo es corta, no cuenta).
  * Salto con espadazo del blanco (ENEMY_ATTACK_JUMP) -> tambien derribo de una (es un ataque en el aire; si no se quiere, mandarlo a damagePlayerMelee).
  * Todo lo demas cuerpo a cuerpo (punos, espadazos, culatazo, martillo, lanza, patada corta) -> damagePlayerMelee (player.c): reaccion liviana (HIT_1/HIT_2/HIT_BEHIND_1) y el TERCERO seguido derriba.
- "Seguido": Player.meleeHits/meleeTimer; cada golpe tiene PLAYER_MELEE_COMBO_FRAMES (120, ~2 s NTSC) para que llegue el siguiente; vencido, la cuenta vuelve a 0. Cualquier derribo (de quien sea) y initPlayer la reinician. Ojo: tras cada golpe hay PLAYER_HURT_INVINCIBLE (45 cuadros) de i-frames, asi que los 3 golpes tienen que llegar con >= 0,75 s entre si y < 2 s del anterior; con un combo de un solo soldier (cada golpe a ~32-45 cuadros) rara vez salen 3 seguidos.
- Agarrada por un foot soldier (STATE_GRABBED) sigue igual (frame 3 del HELD). Proyectiles sin cambios (shuriken/cuchillo livianos, balas/lanza derriban).
- Barras iguales que antes (NORMAL 1 exacta, ARCADE PLAYER_ARCADE_HIT_BARS).
- No probado en emulador (gcc -fsyntax-only con y sin ENABLE_BANK_SWITCH).

## 02/11 (6) - CONTROL PAD: TYPE D y TYPE C por defecto
- Feedback de un jugador: agregar TYPE D = A.SPECIAL B.JUMP C.ATTACK. player.h: CONTROL_TIPO_D, CONTROL_TIPOS 4; player.c: fila nueva de playerRemapJoy ({A, C, B}: fisico B -> salto logico C, fisico C -> golpe logico B); scenes.c: optPadText con la fila D (la pantalla OPCIONES ya dibuja "TYPE A".."TYPE D" y recorre CONTROL_TIPOS).
- Por defecto ahora TYPE C (A salto, B golpe, C especial): controlTipo = CONTROL_TIPO_C en player.c. Antes arrancaba en TYPE A. Solo cambia la entrada del juego (player.c:905); los menus siguen leyendo el mando crudo.
- No probado en emulador (gcc -fsyntax-only con y sin ENABLE_BANK_SWITCH).

## 03/11 - Sewer: la pared de POSTES con pinchos que sube y baja
- Asset del usuario: res/images/lvl_3_sewer/spiked_pole_start__01583C.png (16x192 RGBA, 4 colores). tools/gen_sewer_poles.py lo pasa a sewer_pole_pal0.png (16x176, indexado con la paleta del fondo = PAL0; gris claro->15, medio->5, oscuro->4, negro->2; sin los indices 1 y 14 del agua). `python tools/gen_sewer_poles.py preview` deja _to_delete/_poles_preview.png con los 6 postes sobre el fondo. res/level3_1.res (NEAR): SPRITE sewer_pole 2 22 FAST 0 (rescomp: 6 sprites VDP, 44 tiles, 178 B comprimidos).
- Ubicacion: por correlacion de la captura del arcade con bg_sewer_md.png (escala 5,12 px por px, x_fondo = 541 + px/5,12; fila = 17 + py/5,12). Centros X de mundo 746, 757, 769, 780, 791, 805; puntas en las filas 134, 144, 154, 163, 173, 185 (mundo Y = fila - 32: 102..153). Quedan sobre el desague redondo, entre el hueco {692,45} y el {861,71} (la zona de "las rejas").
- level3_1.c, swPoleUpdate (se llama desde swUpdate; init en swInit, release en swRelease). Ciclo: ARRIBA 110 f (fuera de pantalla) -> CAE (gravedad 2 px/f^2, ~14 f) -> ABAJO 70 f -> SUBE 3 px/f (~64 f) -> ... Al clavarse suena iron_ball_sfx (CH3, prio 15). Existen solo con la camara entre 410 y 830.
- Golpe: durante la caida (los ultimos 40 px) y 8 frames despues de clavarse, una tortuga con |dx| <= 14 del eje de algun poste y |dy de pies| <= 10 de su punta recibe playerHitBarsKnockdown(3 barras) + hit_turtles (CH2 prio 12), una vez por caida y por tortuga. No toca enemigos. No hay muro solido: ABAJO no pega (solo la caida).
- VRAM: un solo juego de tiles (44) para los 6: el poste 0 los tiene y esta forzado VISIBLE (se suben al crearlo); los otros 5 apuntan a su tile index (truco de fw_valla, level5_1.c) con SPR_FLAG_AUTO_VISIBILITY. Si SPR_defragVRAM mueve al dueno, se actualiza el indice. Cuesta ~33 sprites VDP con la trampa abajo (6 el dueno siempre): en la oleada de las rejas con varios enemigos puede haber parpadeo por el tope de 80 sprites/20 por linea.
- No probado en emulador (gcc -fsyntax-only con y sin ENABLE_BANK_SWITCH, rescomp del .res). Para ajustar: SW_POLE_UP_T/DOWN_T/RISE/GRAV (ritmo), SW_POLE_HIT_DX/DY/HIT_OFF (zona de golpe), SW_POLE_BARS, swPoleX/swPoleB (posicion), SW_POLE_CAM0/CAM1.

## 03/11 (2) - Postes: blancos (PAL3), suben solo hasta el borde de la camara, PARED solida; pizza despues
- Color: en PAL0 (la del fondo) salian grises azulados porque el escenario no tiene blancos. Ahora van en PAL3 (la del foot blanco, la misma que el misil/Mouser/salpicon): sewer_pole_pal3.png (claro->11 blanco, medio->12 plata, oscuro->13, negro->15). Al crear el poste duenio se recarga PAL3 con foot_soldier_white.palette (como el salpicon de stage_level.c); sin Baxter en pantalla (swBoss) esa paleta es del nivel. sewer_pole_pal0.png ya no se usa (movido a _to_delete).
- Altura: ya no salen de la pantalla. "Arriba" = la punta del poste mas corto (el de la izquierda, B=102) toca el borde de arriba de la camara (offq = (102 - stageCamY) * 4: 134 px con la camara en -32; sigue a stageCamY); los otros 5 asoman por debajo (puntas a 10..51 px del borde). Cae con gravedad en cuartos de px (SW_POLE_GRAV_Q 5: ~14 frames, como antes) y sube a 3 px/f (~45 frames).
- PARED: mientras estan ABAJO (de clavarse hasta que empiezan a subir) nadie los atraviesa, ni tortugas ni soldiers. Se uso el tope caminable por columna (clampWalk en stage_level.c, vale para jugadores y enemigos): swWalkTop es una copia de lvl31WalkTop (se arma en showScene31; .walkTop apunta a ella) y swPoleWall() sube el tope de cada columna de 8 px entre x 738 y 813 a la Y de la punta del poste mas cercano + 3; el ultimo poste (columnas 800..815) sube a 161 (LVL31_LEDGE_TOP + 1) para cerrar toda la vereda. Efecto: no se puede pisar "detras" de las puntas (escalera igual a la de los postes) y por abajo solo queda el canal. Si al clavarse hay alguien dentro, clampWalk lo corre a la Y del tope (hasta ~15 carriles) y, ademas, la caida lo golpea.
- PIZZA (swPizzaUpdate, mismo molde que la del 5-1): sewer_pizza (res/images/lvl_3_sewer/sewer_pizza_pal3.png, 4 cuadros de 40x48, sale de fw_pizza.png del 5-1 pasada a PAL3 con tools/gen_sewer_pizza.py). Celda en x = 836 (justo pasando el ultimo poste, que termina en 813), pies Y = 140. El globo "Pizza time!" (pizza_time_bubble, PAL1) con pizza_time_vo sale cuando la camara llega a x = 596 (la caja a 240 px del borde izquierdo); al tocarla: vida completa + get_pizza_sfx. props_2_1.h incluido en level3_1.c.
- No probado en emulador (gcc -fsyntax-only con y sin ENABLE_BANK_SWITCH, rescomp del .res: poste 6 sprites VDP/44 tiles, pizza 1 sprite/8-12 tiles). A mirar: que la pared se sienta bien (si se prefiere que los soldiers se corran, o que haya hueco), que la pizza no quede dentro de la oleada de las rejas (trigX 822) y la VRAM con pizza + postes + enemigos a la vez.

## 03/11 (3) - Rama modo-mega-arcade: pantalla de SELECCION DE MODO (MEGA / ARCADE)
- Rama nueva `modo-mega-arcade` (creada desde main; en el repo no habia ninguna rama nueva).
- Flujo: PLAYER SELECT -> (cowabunga) -> MODE SELECT -> CHAR SELECT (o directo a la cinematica con Slash / 4 jugadores, que son los cierres que antes hacia showPlayerSelect). B en la pantalla de modo vuelve a PLAYER SELECT. SCENE_MODE_SELECT agregada a res/scenes.h y a main.c; showModeSelect() en scenes.c (seccion 5a).
- Arte: CONVERSION AUTOMATICA de la imagen que paso el usuario (res/images/mode_select/mode_select_src.png, 1131x619) con tools/gen_mode_select.py: banner 240x32 (30x4 tiles, PAL2) y dos paneles de 144x144 (18x18, MEGA en PAL0 y ARCADE en PAL1), cada uno cuantizado a 15 colores + indice 0 (fondo 0x0200, igual en las cuatro lineas porque el backdrop es el color 0 de PAL0). res/mode_select.res (FAR, IMAGE NONE ALL): 24 KB de ROM (quedaban ~105 KB), tiles unicos 111 + 280 + 299. Para reemplazarla por arte redibujado: mismos nombres/tamanos de los tres PNG indexados (cada uno con su paleta de 16).
- "Se tiene que notar donde esta parado": el panel elegido va a color completo y el otro al 45% (msShade baja los 3 bits de cada canal de la paleta de SU linea); el cambio es gradual (4 cuadros) y por DMA_QUEUE (buffers static). Abajo, la descripcion del modo elegido (PAL3, fuente default) y "A/C/START: SELECT  B: BACK". Al confirmar el panel parpadea 6 veces. Izq/der elige; el modo por defecto es MEGA (o el ultimo elegido).
- MEGA = el juego tal cual (todos los niveles, DIFICULTAD_NORMAL). ARCADE = dificultad DIFICULTAD_ARCADE (se fija `dificultad` al confirmar el modo: es la misma que antes se elegia en OPCIONES) y gameModeSkip(): SCENE_SNOW y SCENE_CUT_CITY -> SCENE_4_1 (garage), SCENE_DOJO -> SCENE_CUT_TECHNODROME. Se aplica en dos puntos del recorrido: la cutscene de Splinter (cut_scenes.c: return gameModeSkip(SCENE_DOJO)) y el titulo SCENE 3 (showSceneS3Title). OJO: en ARCADE el titulo "SCENE 3 / LET'S MELT THE SNOW, AND REBUILD NYC!!" se SALTEA entero (habla de la nieve y no se de que tiene que hablar en el arcade): de CUT_SHREDDER_APRIL se va directo al garage. Si se quiere un titulo arcade para ese tramo, hace falta el texto. La cutscene de Splinter se mantiene en los dos modos. El selector de niveles de la pausa (codigo Konami) sigue pudiendo entrar a Central Park / dojo en cualquier modo.
- OPCIONES: se saco la fila GAME LEVEL (NORMAL/ARCADE). Las otras suben: PLAYER REST 6, CONTINUE 8, CONTROL PAD 10 (renglones 12-16), SOUND TEST 18, EXIT 20 (optTileRow); OPT_ROW_COUNT 5.
- Tambien vale en 2 jugadores: el modo lo elige el jugador 1 (playerJoy(0)).
- No probado en emulador (gcc -fsyntax-only de scenes.c, main.c y cut_scenes.c con y sin ENABLE_BANK_SWITCH; rescomp de mode_select.res). A mirar: el resultado visual de la conversion (marco cian algo palido, el banner), la velocidad del cambio de brillo y que la ROM LITE siga entrando en 4 MB (check_rom_size.py).

## 03/11 - Tora: spritesheet nuevo + esfera de hielo de 4 cuadros
- tools/gen_snow_boss.py lee new_tora_spritesheet.png (misma grilla 104x104; segment() con ygap=2) y new_ice_ball.png
  (columnas explicitas: esfera, rajada, pedazos, esquirlas + sombra del artista 56x17 en celda 56x24).
- snow_iceball ahora 96x64 x 4 cuadros (res: 12 8). tora.c: ICE_CELL 48,32; rotura 1 rajada -> 2 pedazos (t=4) -> 3 esquirlas (t=9) -> libre (t=16).
- tora.h escalado a ojo: ICE_R 32->27, ICE_HIT_DX 24->21, ICE_HIT_Z 52->45, HOLD_Z 122->117, BODY_TOP 84->82, SAY_DY 92->90.
- Verificado: rescomp + gcc -fsyntax-only (FULL y LITE). NO probado en emulador.

## 03/11 - Raph: giro con patada (A) mas rapido e intocable
- Solo el giro de A: PLAYER_RAPH_SPIN_TICKS 4->3, KICK_TICKS 14->10, SPIN_VX 3->4; playerCanBeHit/Air devuelven FALSE mientras specialSpin (STATE_ATTACKING + attackIsSpecial).
- El sai (B+C) queda como estaba (se revirtio la tabla propia). NO probado en emulador.

## 03/11 - Granitor: dos cajas de pizza en la pelea
- Posicion medida sobre la captura del arcade (alineada con bg_factory: arcade x 0..287 = mundo 1737..2024, y mundo ~ 0,37*y_captura - 15): caja 1 celda x 1748, pies 116; caja 2 celda x 1765, pies 140 (pantalla del jefe: camX 1704).
- level7_1.c: PZ71_* (aparecen en bossStart71, se levantan = toda la vida + get_pizza_sfx, se abren con ENERGY y desaparecen). Sprite factory_pizza (res/level7_1.res, NEAR) en PAL0 con tools/gen_factory_pizza.py (desde fw_pizza.png). Sin globo/voz "Pizza time!" (no pedido).
- res/level7_1.h: se agregaron tambien van_roof/van_bumper (faltaban en el header versionado). rescomp + gcc FULL/LITE OK. NO probado en emulador.

## 03/11 - Scene 7: al ganar, las tortugas saltan al hueco del ascensor
- level7_1.c: bossExit71 (EX71_*), llamada desde bossUpdate71 cuando Granitor esta GONE. Por tortuga: espera a asentarse (idle/walking), camina al punto de salto (a 64 px del hueco, lane 114), saltan de a una (playerExitJumpStart, 44 f, pico 56) a (x 1872, lane 97: el pie de la puerta del ascensor) y se hunden con la anim 21 (playerManholeEnter; stage_level corre el step). Invulnerables mientras, 60 f de sala vacia y recien ahi el jingle.
- Coordenadas del hueco medidas sobre bg_factory (zona oscura bajo la puerta, x 1833..1912, borde del piso y 97): son estimadas, ajustar EX71_X / EX71_Y si no calza. NO probado en emulador.

## 03/11 - BUG Technodrome: fantasma en la esquina izquierda al terminar el descenso
- Causa: la puerta cerrada de Traag (sprite 48x144, mundo x 4580) se crea con la camara en 4000, cuando su X de pantalla es 580. La X de un sprite del VDP es de 9 bits: entre ~464 y ~512+320 "da la vuelta" y se dibuja en la izquierda (a camara 4013 queda en x~55), deslizandose hasta salir. Coincide con el captura del reporte (losa gris alta de 48 px; el rojo del borde es la ventana roja del mapa).
- Arreglo (level8_1.c): doorSpr y doorFly se ocultan mientras su X de pantalla este fuera de [-48, 320). NO probado en emulador.

## 03/11 - BUG Granitor: puntito azul que parpadea al dar el culatazo
- Causa: el cuadro 0 del culatazo (granitor_boss.png, fila 4) traia 2 px sueltos en (115,10) de la celda, arriba a la derecha, lejos del cuerpo. Se limpiaron tambien: 7 px en el borde izquierdo del cuadro 2 de esa fila (la punta del arma del cuadro 1, cortada por el borde de su celda) y 1 px suelto en (33,113) de los cuadros 2-5 de la fila 0 (quieto B). 13 px en total; nada mas cambia.
- NO probado en emulador.

## 03/11 - BUG puntitos brillantes arriba de la pantalla con el jefe al parpadear (y en el logo Konami)
- Causa: el parpadeo de poca vida cambia la paleta del jefe con PAL_setPalette(..., DMA), que en SGDK es un DMA INMEDIATO: se ejecuta en pleno cuadro (tras el vblank, con el haz dibujando) y los escrituras a CRAM fuera del vblank dejan puntitos de color ("CRAM dots") arriba de la pantalla. Lo mismo hacia el logo Konami (PAL_setColors DMA + PAL_setColor).
- Arreglo: los cambios en tiempo de juego van por la cola (DMA_QUEUE, que SYS_doVBlankProcess vacia en el vblank): granitor.c, bebop.c, krang.c (2), tora.c, traag.c, scenes.c (Rocksteady, 3). Konami: DMA_QUEUE_COPY (el buffer 'pal' local se reusa 3 veces por cuadro). Quedan en DMA directo las cargas de spawn/init. NO probado en emulador/Everdrive.

## 03/11 - Cutscene Shredder/April (despues del Sewer): risa de Shredder
- cut_scenes.c showCutShredderApril: tras "shell-brain" de Rocksteady (y sacar el globo) suena shredder_laugh_sfx por CH2 (2,4 s, prioridad SPL_VO_PRIO). Entra entera antes de que termine la pausa final (10 ticks + 3 s); START la corta (ya se hace XGM2_stopPCM(CH2)). NO probado en emulador.

## 03/11 - Cutscene despues de 1-2 (Shredder saliendo del edificio): dura lo que el vgm
- scenes.c showEnding: en vez de 3 s fijos, la escena corre hasta que termina music_ending (corte en MUSIC_ENDING_LEN, 485 NTSC / 404 PAL cuadros del vgm "April is Kidnapped"), o START. Tope de seguridad 12 s; si la musica ya no suena al entrar, 3 s como antes. NO probado en emulador.

## 03/11 - Mousers: todos persiguen al jugador
- baxter.c baxterRatSpawnAt (los Mousers de la cloaca y la fabrica): chaser = 1 siempre. Antes solo RAT_CHASERS (2) perseguian y el resto deambulaba por puntos al azar de la arena ("caminando perdidos"). Las ratas de la nave de Baxter (ratSpawnFromShip) no cambian. NO probado en emulador.

## 03/11 - Mousers de los huecos: 5 por hueco, una sola vez + Mouser prendido como el arcade
- level3_1.c: waves31 con 5 Mousers por hueco (hueco 0 y 1 en la oleada grande, hueco 2 antes de las rejas, hueco 4 en la sala de Baxter = 4 huecos x 5). Se saco el MO que repetia el hueco 0 en la oleada de 548. swHoleUsed (bitmask, se limpia en swInit): swHoleStart ignora un hueco que ya solto, asi no vuelven a salir de ahi.
- Mouser prendido (3 capturas del arcade en tools/latch_ref/): tools/gen_sewer_mouser_latch.py recorta el Mouser de cada captura (componente conexa) a res/sprites/sewer_mouser_latch.png (3 frames 48x40, paleta de sewer_mouser, PAL3) y escribe las esquinas en coordenadas de la celda de la tortuga (LATCH_OX/OY en baxter.c). Alineado contra ANIM_MOUSER_BITE de Mike (offsets 29,2 / 36,1 / 33,2 captura->celda).
- baxter.c: en RAT_LATCH el sprite del Mouser (solo sewer_mouser; las ratas de la nave siguen igual) se esconde y se muestra ratLatchShow: sprite aparte pegado a la celda de la tortuga, frame = p->heldFrame (avanza con el mash), por delante de la tortuga, espejado si la rata viene por la derecha. Leo/Don dibujan la mordida 12/8/5 px a la derecha de Mike/Raph (latchCharDX). Sin VRAM o sin anim de mordida (Slash): pose del salto de siempre.
- player.c/h: playerMouserFace() espeja a la tortuga hacia el Mouser (el arte mira a la izquierda); biteFlip lo restaura al salir de STATE_GRABBED.
- Verificado: rescomp de level3_1.res + gcc -fsyntax-only (FULL y LITE) de baxter/level3_1/level7_1/player. NO probado en emulador. A mirar: que el Mouser calce sobre el brazo en Leo/Don (el offset sale de los bbox de las hojas, no de capturas propias) y la VRAM con 3 Mousers + uno prendido.

## 03/11 - Fabrica (7-1): los Mousers salen solo del hueco del piso (5)
- Captura del arcade: hueco negro 19x11 en el piso, al fondo a la izquierda de la caja. Ubicado contra bg_factory (camara de la captura ~80-94, el fondo trae una mancha oscura justo ahi): centro mundo (213, 81), +-5 px.
- level7_1.c: se sacaron los Mousers que entraban por los bordes (oleadas 54 y 175). La oleada 54 lleva SP_MOUSER con side = 5: hole71Start abre el hueco (factory_hole, 3 poses, tools/gen_factory_hole.py, PAL3) y hole71Update suelta uno cada HL71_GAP frames (max HL71_ALIVE vivos) via baxterRatSpawnAt, cayendo desde la boca a una lane del piso. Una sola vez (hl71Used); specialAlive71 mantiene la camara clavada hasta que salen los 5.
- Verificado: rescomp level7_1.res + gcc -fsyntax-only (FULL y LITE). NO probado en emulador. A mirar: posicion fina del hueco, y que la salida (anim de "salir del hueco" de la pared + caida a la lane) se vea bien en un hueco de piso.

## 03/11 - Creditos: tester ZeroVolt
- ending.c crEntries: la pantalla TESTER lleva ROBOT-RANDOM y ZEROVOLT (segundo nombre, misma pantalla: no cambia la duracion total de los creditos). gcc -fsyntax-only FULL/LITE OK. No probado en emulador.

## 03/11 - Continue: la cuenta grande arranca en 15
- scenes.c CONT_SOLO_START_SECONDS 34 -> 15 (un jugador, cuenta grande en el centro). Ya no hace falta que suene entero music_continue (35 s): se corta con la cuenta y vuelve el tema del nivel. La cuenta chica del HUD (2P) sigue en 9. gcc FULL/LITE OK, no probado en emulador.

## 03/11 - Version 0.4.1
- scenes.c GAME_VERSION "0.4.0" -> "0.4.1" (se ve abajo a la derecha del menu de titulo: VERSION 0.4.1 + fecha del build).

## 04/11 - Cuelgue en la cutscene del incendio (0.4.1, Model 2): no era el juego
- Diagnostico con S/F/V/J1/J2 en pantalla: el juego esperaba que se suelte START (roofSkipPressed) y el joystick 2 estaba presionando START (una figura de Raphael se cayo sobre el pad). La 0.4.1 no tiene el bug. Diagnostico revertido (git checkout de cinematic_fire.c).

## 04/11 - Escena de prueba Shadow/Highlight (fuego traslucido)
- src/sh_test.c/.h: escena de prueba SIN recursos (todo generado por codigo): pared en BG_B (baja prioridad), llamas en 4 zonas (opaco, tramado/dither, sombra por prioridad, glow con operadores de highlight = sprites PAL3 color 14), personaje de VDP crudo que se mueve. A = S/H on/off, B = personaje delante/detras, START sale. Se activa con TMNT_SH_TEST 1 (build_config.h o -DTMNT_SH_TEST=1; por defecto 0): main.c la corre antes del logo de SEGA. gcc -fsyntax-only FULL/LITE/TEST OK. NO probado en emulador. Ojo: el color 14 de PAL3 es magenta a proposito (con S/H apagado se ve donde estan los operadores).

## 04/11 - Game Over colgado (0.4.1, reportado por testers): stack pisando el fin del heap
- Sintoma: en 2-2 (cartel viejo en texto) y 4-2 (cartel animado), tras la cuenta del Continue aparece el GAME OVER y despues pantalla negra sin sonido. LITE y FULL, consola y Kega Fusion.
- Reproducido en Genesis Plus GX (LITE, nivel 2-2, puntaje 21 = entra al top 10) con un frontend libretro propio. PC muestreado: bucle de MEM_pack (heap de SGDK) llamado desde SPR_initEx de hsSceneBegin (iniciales/tabla).
- Causa: gameOverPlayInLevel() se llama desde adentro del nivel (stack ya en ~1,7 KB de los 2,5 KB, STACK_SIZE 0xA00) y reservaba base[64] + buf[64] (256 bytes) + buf[15] en goRunSign, mas SPR_update/PAL_* debajo: el stack bajaba hasta 0xFFF5CD y pisaba la marca de fin del heap (0xFFF5FE, quedaba en 0x0001). El siguiente SPR_initEx hacia MEM_pack y giraba para siempre. Es el mismo bug que ya se arreglo en la escena del jefe de Rocksteady (25/09).
- gameover.c: goBase[64] y goBuf[64] ahora son static (gastan 256 bytes de BSS en vez de stack); goRunSign reutiliza goBuf. Margen: el stack pasaba el limite por ~49 bytes, se liberan ~286.
- tools/mapper/check_edition.py: la copia FULL (out/tmnt_megadrive_port_<version>_full.bin) sale rellena con 0xFF hasta 5 MB (5120 KB) para el Everdrive MD v2.6 (solo activa el mapper con ROMs > 4 MB); se relee el archivo para verificar. pad_rom_test.py queda por compatibilidad. Los testers ya no tienen que rellenar a mano.
- NO probado el arreglo en emulador (no hay toolchain m68k aca): hay que recompilar LITE y FULL.

## 04/11 - Version 0.4.2
- scenes.c GAME_VERSION "0.4.1" -> "0.4.2": arreglo del Game Over colgado + FULL rellena a 5 MB (ver entrada anterior).

## 04/11 - Continue de un jugador: solo la cuenta grande (0.4.2)
- Sintoma (tester): primero aparecia la cuenta chica del HUD y despues la grande. Causa: contBigShow devolvia FALSE cuando no habia VRAM de sprites contigua (nivel lleno / VRAM fragmentada) y contDrawText caia al texto del HUD; al segundo siguiente, con lugar, pasaba a la grande. Es la misma falta de VRAM que hacia salir el GAME OVER viejo en texto.
- gameover.c: cbAdd y goSignCreate usan sprVramFits (desfragmenta la VRAM si el total alcanza). Nuevo contBigShown().
- scenes.c: con un solo jugador contDrawText nunca dibuja la chica; si la grande no entra espera y continuePoll reintenta cada cuadro; solo tras ~180 cuadros (3 s) sin lograrlo cae al texto del HUD. La musica del continue suena igual. continueStepAll: el otro jugador cuenta como "fuera" tambien si aun no paso por continuePoll pero ya esta fuera sin cuenta (slot del P2 que nunca entro).
- NO probado en emulador.

## 04/11 - Nivel 5-2 El Dojo (solo el fondo, sin enemigos)
- Arte: res/images/lvl_dojo/DOJO_PALETA CORES.png (1296x239; 15 filas de muestra de colores + 224 de arte) y dojo_reflejo.png (94x61, el reflejo de las ventanas). Las 3 ventanas del arte (x 928/1036/1144, y 40..100) traen el skyline pintado con el reflejo (franjas blancas) encima; la mascara coincide 100% con el blanco de las 3.
- tools/gen_level_dojo.py: FRENTE en BG_A (el arte recortado a 1264 px = el pilar gris; el vidrio queda transparente salvo el reflejo, que se mueve con la camara) y BANDA de BG_B con el skyline a 1/2 de la camara (filas de tile 5..12). Las 3 ventanas son recortes corridos 0/44/24 px del mismo dibujo: se juntan en una tira de 138 px y lo que tapaba el reflejo se rellena con otra ventana (333 px que ninguna ve se copian del vecino). La tira (136 px) se repite en ping-pong (espejada, 272 px) para que empalme sin corte. Salida: bg_dojo_*.bin/png, bg_dojo_preview.png (camara 0/mitad/final), bg_dojo_skyline.png, src/level_dojo_bg.h. Frente 1173 tiles (peor caso 490), banda 118 tiles (peor caso 117).
- res/level_dojo.res (NEAR) + res/level_dojo.h (rescomp), src/level_dojo.c (StageLevel levelDojo; showSceneDojo): sin oleadas ni jefe, se camina de punta a punta (pies 146..216, tope parejo) y al llegar al final (levelW-200) sigue SCENE_CUT_TECHNODROME. Musica: music_shogun ("20 - Shogun.vgm", ya estaba en audio.res), volumen 80.
- main.c: SCENE_DOJO llama a showSceneDojo(); scenes.c: sale de pendingScenes. tools/mapper/README.md: level_dojo en la lista NEAR.
- gcc -fsyntax-only OK (level_dojo.c, main.c, scenes.c); rescomp OK. NO probado en emulador (no hay toolchain m68k aca).
- Pendiente: el arte sigue mas alla de x 1264 (cortado a mitad de una ventana); si el nivel continua, hay que pasar el resto.

## 04/11 - Dojo: franja negra arriba (HUD)
- Causa: el HUD va en el plano WINDOW (filas de tile 0-3, y 0..31), que REEMPLAZA a BG_A ahi: las canerias del arte (filas 0-3 del frente) nunca se veian y, sin nada en BG_B en esas filas (la banda del skyline es 5-12), se veia el color de fondo (negro). En la nieve no pasaba porque el cielo de BG_B llega hasta la fila 0.
- gen_level_dojo.py: las 4 filas de arriba del arte se sacan del frente y pasan a una segunda banda de BG_B (band1, 1/1 de la camara, 160 celdas). level_dojo.c / level_dojo.res / res/level_dojo.h actualizados. Banda: 298 tiles, peor caso 197 (limite 320). NO probado en emulador.

## 04/11 - Fuego traslucido por TRAMADO (variante, el macizo queda)
- tools/gen_fire_dither.py: desde res/sprites/fire_strip_new.png (NO se toca) genera fire_strip_dither.png (mismo 64x512, misma paleta PAL2, indice 0 transparente) volviendo transparentes pixeles en patron Bayer 4x4 segun el color: crema/amarillo (4,5,6) 100%, naranja (7) 75%, naranja rojizo (9) 50%, rojo (10) 50%, rojo oscuro (11) 25%. Queda el 71% de los pixeles. El periodo 4 divide a 8 y 64: empalma entre tiles y entre celdas. Tabla DENSITY editable. Preview: res/sprites/fire_strip_dither_preview.png (original arriba, tramado abajo, sobre fondo de cuadros).
- level1.res: TILESET fire_tiles_dither (+16 KB NEAR); res/level1.h con el extern (igual al que genera rescomp). build_config.h: FIRE_DITHER (1 = tramado, 0 = macizo; por defecto 1). scenes.c: macro FIRE_TILESET en fireInit/fireUpdate (el fuego de primer plano del 1-1 y la otra escena que usa fireInit).
- gcc -fsyntax-only OK con FIRE_DITHER 1 y 0; rescomp OK. NO probado en emulador. Ojo: el tramado se mueve con el scroll del plano (5/4 de la camara) contra un fondo quieto: puede "brillar"; en CRT se mezcla, en emulador se ve la malla.

## 04/11 - Fuego por tramado DESCARTADO
- El usuario probo el fuego traslucido por tramado (FIRE_DITHER) y "quedo horrible": se revierte el commit completo (fire_strip_dither.png, gen_fire_dither.py, FIRE_DITHER, FIRE_TILESET, fire_tiles_dither). Queda el fuego macizo de siempre (fire_strip_new.png). Si se retoma la idea de traslucido, queda la via de Shadow/Highlight (src/sh_test.c, escena de prueba).

## 05/11 - Dojo: fondo final (DOJO_FINAL.png, 2460x224) con parallax de 6 ventanas
- Fuente nueva res/images/lvl_dojo/DOJO_FINAL.png (sin filas de muestra; mismos 16 colores, el 15 sigue siendo negro). Dos grupos de 3 ventanas (x 928/1036/1144 y 1711/1819/1927); el vidrio es de 94x63 desde y=37 (el de la version de prueba se habia medido 3 filas mas abajo). El reflejo (434 px) sale de lo que es blanco en las 6 ventanas (coincide con dojo_reflejo.png).
- tools/gen_level_dojo.py reescrito: frente en BG_A con el vidrio transparente salvo el reflejo (fijo); cada grupo son 3 recortes (corridos 20/0/44 px, coinciden 100%) de un skyline propio (A y B distintos): se reconstruyen sin reflejo (371 px que ninguna ventana ve se copian del vecino) y van en la banda de BG_B (filas 4..12) a 1/2 de la camara, en ping-pong de 136 px y SOLO en las columnas que cada grupo puede mostrar (456..792 y 848..1184): el resto de la banda queda vacio. Aparte, las filas 0-3 del arte (el HUD las tapa en WINDOW) van en la banda "top" a 1/1. Ancho del nivel 2464 (2460 + 4 columnas repetidas). Frente 1902 tiles (peor caso 465), bandas 502 tiles (tope 512), peor caso en pantalla 249 (tope 320).
- level_dojo.c / level_dojo.res / res/level_dojo.h / src/level_dojo_bg.h regenerados. gcc -fsyntax-only OK (level_dojo.c, main.c, scenes.c), rescomp OK. NO probado en emulador.
- INTENTO DESCARTADO (no esta en el repo): negro del arte como indice 0 transparente + indice 15 naranja animado junto con el 14, con PAL3 como copia de PAL0 con el 15 negro para las celdas a la altura de la banda (bit 15 del mapa ancho en stage_bg.c). El usuario prefiere no usar una linea de paleta (se reservan para enemigos): se revirtio stage_bg.c/.h y se deja la paleta tal cual (negro opaco en el 15).
- Sin commitear a proposito: res/images/lvl_dojo/sprites_bambu e vela.png (velas/candelabros y bambu para los props del nivel; todavia no se usan).

## 05/11 — Dojo (5-2): huecos con soldiers, candelabros voladores y bambu
Pedido: props del dojo (mockup del usuario). NO probado en emulador (sin toolchain m68k aca). Todo en PAL0: PAL2/PAL3 quedan para enemigos.
- tools/gen_dojo_props.py: de "sprites_bambu e vela.png" (todos sus colores ya estaban en pal_dojo) saca dojo_candle (32x64: anim 0 = llama x3, anim 1 = el inclinado con el apagavelas), dojo_bamboo (32x72, 6 cuadros: 0 agujerito, 1-5 las 4 canas subiendo por la punta) y dojo_hole (32x16: hueco chico / circulo negro). res/level_dojo.res (SPRITE x3) + res/level_dojo.h regenerado.
- enemy.c/h: initEnemyHoleSpawn + holeStep (lidThrow = 2): el morado sale saltando con el cuadro 3 de la fila 18 (la del salto del escalon, brazos arriba), 44 ticks (30 de arco de 26 px + 14 de aterrizaje), sin tapa; despues CHASE. stage_level: stageSpawnHole(x, y, dir) (copia de stageSpawnManhole).
- src/dojo_props.c/.h (levelInit/Update/Release del dojo):
  - HUECOS (5): al pasar los pies del que va adelante el trigX se cava (12 ticks chico + 12 completo) y sale el morado (se reintenta si no hay lugar/VRAM). Quedan abiertos: la tortuga que los pisa se cae (playerManholeFall, 3 barras, globo "Duuuh...").
  - CANDELABROS (6): llama animada; un golpe -> cuadro inclinado 6 ticks y sale volando 5 px/f alejandose de la tortuga; mata (hp entero) a cada soldier que cruza, una vez cada uno, y suma punto. Arte espejado cuando vuela a la derecha (como el parquimetro). No bloquean el paso.
  - BAMBU (4): ciclo agujerito 45 -> sube (5 cuadros x 2) -> arriba 50 -> baja -> descanso 60. En los primeros cuadros de la subida, quien este parado encima (en el piso, no saltando: playerCanBeHit) recibe playerHitBarsKnockdown 1 barra. Solo corre con el sprite en pantalla.
- Posiciones: PLACEHOLDERS en las tablas de dojo_props.c (no tenia las coordenadas del mockup a mano); hay que acomodarlas.
- sprites_bambu e vela.png pasa a versionarse (lo usa el generador).

## 05/11 — build_rom_ssf.bat no dejaba tmnt_megadrive_port_0.4.2_full.bin
- Causa: check_mapper.py fallaba ("lo NEAR pasa de 3 MB (0x343D78) y la ROM pasa de 4 MB") y el .bat salta check_edition.py (el que escribe el _full.bin con nombre y relleno a 5 MB). El _full.bin que quedaba en out/ era viejo.
- El unico dato crudo pasado los 3 MB eran kiss_tiles / kiss_map / kiss_delta (cutscene del beso, 36,7 KB): estaban en cutscenes.res (FAR) pero cut_scenes.c los lee por puntero y con DMA_queueDma. Movidos a res/cut_kiss_near.res (NEAR) + res/cut_kiss_near.h; cutscenes.res/.h sin ellos; cut_scenes.c incluye el header nuevo; README del mapper actualizado.
- Verificado con el symbol.txt del ultimo build: fuera de esos 3 simbolos no hay nada no-FAR pasado 0x300000; sin FAR el resto ocupa ~2,9 MB. NO se pudo recompilar la ROM aca (sin m68k): hay que correr build_rom_ssf.bat y mirar que check_mapper diga OK. ROM total ~4,13 MB: en FULL esta bien (relleno a 5 MB); LITE no entraria en 4 MB.

## 05/11 — Globos del 1-1 corruptos (ROM > 4 MB): causa real = LZ4W + ventana del mapper
- Reproducido en Genesis Plus GX con la _full.bin real: rayas negras en los 2 globos (VRAM: tiles 1094-1143 distintos de una ROM que anda; el buffer descomprimido en RAM ya sale mal).
- NO era "la ROM pasa de 4 MB" a secas, ni _stext, ni el reparto NEAR/FAR (esas hipotesis quedaron descartadas: ROMs relinkeadas > 4 MB se veian bien).
- Causa: LZ4W copia bytes "de ROM" con offset signo de 16 bits (hasta ~32 KB antes del stream). roof_baloon esta en 0x40211C (pagina 8, a 8 KB del inicio); SGDK la mapea en la region 6 (0x300000) y por debajo hay la region 5 (pagina 5), no la pagina 7. El emulador lo confirma: la copia leia 0x2FBFE8 en vez de 0x3FBFE8.
- Arreglo: SGDK src/mapper.c (LZ4W_LOOKBACK / setBankPair): dato en los primeros 64 KB de la pagina N => region 6 = N-1, region 7 = N, se devuelve 0x380000. Parche en tools/mapper/sgdk_mapper_lz4w_lookback.patch. Verificado (06/11): lib_ssf recompilada + FULL de 4117 KB; los 4 cuadros de globos en Genesis Plus GX son identicos pixel a pixel a los de una ROM que anda, y el usuario lo confirmo en su emulador. Pendiente: Everdrive PRO / v2.6.
- check_mapper.py: con ROM > 4 MB falla si mapper.c no tiene el arreglo o lib_ssf es mas vieja que mapper.c. Ya no dice "sacar recursos".
- Nota: el "algunos pixeles que parpadean" del tester del Everdrive v2.6 (01/11) podria ser este bug (la 0.4.0 pasaba de 4 MB? no confirmado).

## 06/11 — SFX: explosiones y disparos casi no se oian (reporte de la comunidad, 0.4.2)
- Comentario: "los efectos siguen muy bajos o faltan: foot soldiers que explotan, balas de las armas; solo se oyen los golpes de las tortugas".
- Causa (por codigo, sin probar en emulador): foot_soldier_explode (1,04 s) y los golpes (hit_turtles 0,3 s, hit_foot_sfx, mouser_hit_sfx, boss_hit, special_attack...) iban todos por CH3 con prioridad 15. XGM2 reemplaza si prioridad nueva >= la actual (xgm2.c: solo rechaza si prio_actual > nueva), asi que el siguiente golpe cortaba la explosion. rodney_shoot_sfx (CH3, prio 6/12/14) no podia cortar un golpe de prio 15.
- Cambio: src/sfx_mix.h (nuevo) con sfxBoom(fallbackPrio) y sfxShot(fallbackPrio): primero CH2 (canal de las voces) con prio 12 (explosion) / 11 (disparo); si XGM2_playPCMEx devuelve FALSE (CH2 ocupado por una voz de prio 15) cae al CH3 con la prioridad que tenia cada llamada. 40 llamadas reemplazadas en 21 archivos de src/ (mismos argumentos que antes como fallback).
- Efectos secundarios esperados: los gritos de ataque de las tortugas (CH2, prio 8) no entran durante el ~1 s de la explosion; las voces (15) siguen cortando la explosion; los loops de ascensor del 5-x/8-1 (CH2, prio 6) se cortan y se relanzan solos como ya hacian con las voces.
- Pendiente de oido: confirmar que se escucha la explosion en peleas con golpes seguidos, y que los gritos de ataque no se sienten ausentes. Si molestan: bajar SFX_BOOM_CH2_PRIO a 8 en sfx_mix.h (los gritos vuelven a cortar la explosion) o acortar el WAV.

## 06/11 — Laser del robot del latigo salia mas abajo que la punta del arma
- robot.c: el sub-sprite del rayo (whip_waves 96x16, linea del rayo en la fila 7) se dibujaba a tope-del-frame-del-robot + 40, o sea la linea del rayo quedaba en la fila ~47 de la celda 184x80.
- Medido en res/sprites/robot_whip.png (anim 9, ultimo cuadro): la punta del arma y el rayo estan en la fila ~32 de la celda. Se cambio el +40 por ROBOT_LASER_DY = 25 (robot.h; 32 - 7), en robotFireLaser y robotUpdateLaser. Sube ~15 px.
- Sin cambios: la X (el rayo nace en el centro del cuerpo, ROBOT_BODY_CX = 28; la punta del arma esta ~27 px mas adelante en la celda) y el area de golpe (usa laserY, los pies). No probado en emulador.


## 07/11 — Jefe del Dojo: SHOGUN (5-2)
- Pedido de Gustavo: agregar al jefe SHOGUN (res/images/lvl_dojo/SHOGUN.png) y recrear la pelea de NES (video): en algun momento se le separa la cabeza y levita en circulo amplio; tiene lanza y golpea con ella.
- Decisiones (respuestas de Gustavo): la cabeza es intocable pero lastima; se separa POR TIEMPO (~15 s de pelea); el jefe esta al final del escenario con la camara clavada (la ultima pantalla); vida/dano como Tora / Granitor.
- Arte: tools/gen_dojo_boss.py corta SHOGUN.png en dojo_shogun.png (celdas 128x128, centro de las piernas en x 30, 7 filas: camina, lanza, golpeado, muerte y las 3 variantes SIN cabeza), dojo_head.png (56x48: levita, rueda, con el pelo, tirada), dojo_head_sh.png (sombra) y dojo_boom.png (3 explosiones). Una sola paleta (PAL3, solo mientras dura la pelea). res/level_dojo_far.res (FAR, FAST) + level_dojo_far.h escrito a mano; rescomp lo procesa sin errores: 23 KB empaquetados, cuerpo 96 tiles maximo.
- src/shogun.c/.h (modelo: tora.c): ENTER (entra por la derecha) -> CHASE (persigue a la tortuga mas cercana) -> ATTACK (lanza alzada SHOGUN_WIND=22 frames de aviso, golpe con ventana de 7 frames, SHOGUN_SPEAR_DMG=2 y derriba, alcance ~76 px) -> HURT. A los SHOGUN_HEAD_T=900 frames de pelea: SPLIT (44 frames, el cuerpo queda golpeado, la cabeza sube con el pelo) y despues la cabeza ORBITA una elipse que cubre la arena (4 grados de 1024 por frame, ~256 frames por vuelta, a 62 px de altura, con sombra), titilando calavera/nuca. Contacto con la cabeza: SHOGUN_HEAD_DMG=1 (cooldown 50 frames por tortuga); saltando se esquiva (playerCanBeHit no cuenta al que esta en el aire). Sin cabeza el cuerpo camina mas rapido y ataca mas seguido. Anti-trabado igual que Tora (la racha de golpes se absorbe y contraataca).
- Vida SHOGUN_HP=48 (Granitor 40, Tora 56) escalada por diffBossHp. Muerte: 3 cuadros, explosion encima (dojo_boom + sfxBoom), el mismo grito de Tora, la cabeza cae al piso, parpadea y desaparece; 45 frames despues se gana el nivel (cutscene del Technodrome).
- level_dojo.c: bossInit/Start/Update/Dying/Release; arena = camX+24 .. camX+296, lane LVLDOJO_WALK_Y_MIN/MAX; sigue sonando music_shogun (sin tema aparte ni voz).
- NO compilado completo ni probado en emulador. Chequeado: gcc -fsyntax-only con -Wall -Wextra de shogun.c y level_dojo.c sin avisos, y rescomp de level_dojo_far.res OK.
- A ajustar de oido/vista: SHOGUN_HEAD_T (cuando se separa), SHOGUN_ORBIT_STEP / SHOGUN_ORBIT_Z (velocidad y altura de la cabeza), SHOGUN_ATK_DX / SHOGUN_HIT_DX / SHOGUN_HIT_W (alcance de la lanza), SHOGUN_WIND (aviso), SHOGUN_SPEAR_DMG, SHOGUN_HP, el espejado (centro de piernas en x 30 de la celda: si se ve corrido al mirar a la izquierda, tocar shogunRender).
- Ojo: la ROM ya pasa los 4 MB (la edicion LITE no se puede armar igual, de antes); el jefe suma ~23 KB.

## 07/11 — Dojo: PORTA TIGRE (el tigre camuflado en las puertas)
- Pedido de Gustavo: agregar el enemigo "PORTA TIGRE.png" (tigre pintado en las puertas del escenario) replicando el video de NES. Respuestas: aguanta VARIOS golpes; al morir se QUEMA (las 3 llamas del asset); cada puerta suelta UN tigre.
- Hallazgo: las 2 puertas de la hoja son las del fondo redibujadas con el tigre pintado: calzan pixel a pixel con DOJO_FINAL.png en x=1319 y x=1561 (y=31, 78x80), y la paleta del PNG es identica a la del fondo (PAL0). El sprite de la puerta se dibuja encima del fondo.
- Arte: tools/gen_dojo_tiger.py -> dojo_tdoor (2 cuadros, "respira"), dojo_tsil (silueta blanca/gris), dojo_tiger (agazapado, salto, corrida x3; ojo: el agazapado mira a la IZQUIERDA y el resto a la derecha), dojo_tshadow, dojo_tflame. res/level_dojo_far.res (+ .h a mano). Verificado con un montaje: puerta / silueta / agazapado calzan sin costura sobre el fondo.
- src/dojo_tiger.c/.h (llamado desde dojo_props.c, como los huecos): PINTADO -> al pasar los pies del que va adelante a TG_TRIG_DX=230 px antes de la puerta se saca la pintura y parpadea la silueta (TG_FLASH_T=110 frames) -> AGAZAPADO 14 frames -> SALTO en arco (26 frames) hacia la tortuga mas cercana, cayendo en SU lane -> CORRE (3 px/f) cruzando la pantalla; con una tortuga adelante a 36..92 px y en su lane EMBISTE (salto de 24 frames, 110 px). Tocarlo (sin estar saltando) da TG_RUN_DMG=1 / TG_POUNCE_DMG=2 barras y derriba. Sale de pantalla y desaparece. La puerta queda lisa.
- Golpes: TG_HP=5 (golpe 1, patada saltando 2, especial 5), no se frena; parpadea naranja/verde (PAL3, se guarda y devuelve lo que tenia: la usan los foot soldiers). Muerte: se frena, parpadea con 3 llamas encima y desaparece; +2 puntos, sfxBoom.
- NO compilado completo ni probado en emulador. Chequeado: gcc -fsyntax-only -Wall -Wextra sin avisos; rescomp OK (puerta 100 tiles, tigre 50, silueta 44; +11 KB de ROM aprox. empaquetados).
- A ajustar: TG_TRIG_DX / TG_FLASH_T (aviso), TG_RUN_PX, TG_LEAP_DX, TG_POUNCE_*, TG_HP, danos. Pendiente de ver: cuanta VRAM queda con puerta (100 tiles) + tigre + soldiers (si no entra, la puerta no se dibuja y se ve lisa; el tigre igual sale), y el parpadeo naranja/verde (si los foot soldiers en PAL3 se ven raros ese instante, pasar a otra linea).

## 07/11 — Dojo: el tigre vuelve hasta morir, camara trabada, musica de jefe
- Pedido de Gustavo: el PORTA TIGRE tiene que volver a pasar hasta matarlo (sale de camara y vuelve a entrar corriendo hacia el otro extremo) y la camara se traba hasta matarlo. Al jefe, la musica de jefe.
- dojo_tiger.c: nuevo estado TS_OFF. Al salir de pantalla se esconde TG_REENTER_T=45 frames y vuelve a entrar por el MISMO lado (a TG_REENTER_X=60 px del borde) corriendo hacia el otro, en la lane de la tortuga mas cercana. Sin VRAM para el tigre al terminar el aviso, reintenta hasta TG_CROUCH_RETRY=150 frames.
- La activacion ya no es por distancia dentro del modulo: level_dojo.c tiene 2 OLEADAS de actor (SP_TIGER = STAGE_SPECIAL|1, x = numero de puerta). trigX = puerta - TG_TRIG_DX (100), lockX = puerta - TG_LOCK_DX (121: la puerta queda en el medio). specialAlive = tigres activados vivos (la camara no se suelta); waveBusy = hay un tigre vivo (la oleada de la otra puerta espera). Los soldiers vivos de los huecos tambien traban la camara mientras dura la oleada.
- level_dojo.c: .bossMusic = music_boss (vol 80); stage_level la arranca al entrar el Shogun.
- NO compilado completo ni probado en emulador (gcc -fsyntax-only -Wall -Wextra sin avisos).

## 07/11 — Shogun: aparece titilando en vez de entrar caminando
- Pedido de Gustavo. shogun.c: el jefe aparece ya adentro de la arena (arenaRight - SHOGUN_ENTER_DX), quieto y mirando a la tortuga mas cercana, titilando cada vez menos: en un ciclo de SHOGUN_APPEAR_STEP=8 frames se ve 1/8 al principio y 8/8 al final (SHOGUN_APPEAR_T=90 frames). Despues empieza la pelea (CHASE). No recibe dano mientras aparece.
- NO compilado completo ni probado en emulador (gcc -fsyntax-only sin avisos).

## 07/11 — Tigre: retrocede al golpearlo y aguanta 5 golpes; Shogun: explosiones en cadena
- Pedido de Gustavo. dojo_tiger.c: cada golpe cuenta 1 (antes la patada saltando 2 y el especial 5): aguanta exactamente TG_HP=5 golpes. Al recibir uno pasa a TS_KNOCK: retrocede en contra de su direccion frenando (TG_KNOCK_V0=4 px/f -> 0 en TG_KNOCK_T=14 frames, ~28 px), si estaba en el aire cae, y despues sigue corriendo en la misma direccion (no embiste por 20 frames). Invulnerable mientras retrocede.
- shogun.c: la muerte ahora tiene EXPLOSIONES EN CADENA como Granitor: SHOGUN_BOOMS=7 explosiones de dojo_boom (chica -> grande, 6 frames por cuadro), una cada SHOGUN_BOOM_GAP=9 frames, repartidas sobre el cuerpo (tabla boomOff), cada una con sfxBoom; pool de SHOGUN_BOOM_POOL=3 sprites. Reemplaza a la explosion unica. Se usa dojo_boom (paleta del Shogun en PAL3) y no granitor_boom (necesita la paleta de Granitor).
- NO compilado completo ni probado en emulador (gcc -fsyntax-only -Wall -Wextra sin avisos).

## 07/11 — Shredder: en NORMAL el rayo saca 5 barras en vez de la vida
- Pedido de Gustavo. shredder_boss.c (beamUpdate): con dificultad == DIFICULTAD_NORMAL el rayo llama a playerBeamHitBars(p, x, SHRED_BEAM_NORMAL_BARS=5) en vez de playerDemutantHit. En ARCADE sigue desmutando (pierde la vida entera).
- player.c/.h: nueva playerBeamHitBars: resta las barras EXACTAS (playerTakeHitEx con exact=TRUE: sin la reduccion 3/4 de NORMAL, son 5 de 10) y, si le queda vida y la hoja tiene ANIM_ELECTRO, la deja electrocutada como playerElectroHit. Si tenia 5 o menos barras, KO normal.
- NO compilado completo ni probado en emulador (gcc -fsyntax-only sin avisos nuevos).

## 07/11 — 1-1: las bolas de la escalera aplastan a los foot soldiers
- Feedback de la comunidad (YouTube): en el arcade las bolas que caen por la escalera del 1-1 golpean a los enemigos. Gustavo: activarlo, pero que no pise a los que recien entran.
- scenes.c (ironBallUpdate): vuelve la colision con los soldiers (sacada el 30/08): los mata (damageEnemy con su vida), los lanza alejandolos de la bola (enemyDeathPush) y suena la explosion. Excepciones: tienen que llevar IRON_BALL_ENEMY_GRACE=60 frames en juego fuera de SPAWNING (ironBallGrace, lo avanza ironBallGraceTick una vez por frame) y su centro tiene que estar IRON_BALL_ENEMY_MARGIN=40 px adentro de la pantalla.
- NO compilado completo ni probado en emulador (gcc -fsyntax-only: sin avisos nuevos).

## 07/11 — Anti-trabado de los jefes (feedback YouTube: "no es Final Fight")
- Comentario: en el arcade no se le puede pegar a los enemigos (sobre todo a los jefes) tantas veces seguidas; avanzan o te devuelven el golpe en medio del combo.
- Umbrales mas bajos (aguantan ~2 golpes limpios y reaccionan): RS_COUNTER_HITS, BEBOP_COUNTER_HITS y SHRED_COUNTER_HITS 4 -> 3 (contraatacan en el 3ro); TORA_STREAK_MAX 4 -> 2, SHOGUN_STREAK_MAX 4 -> 2, GRAN_STREAK_MAX 3 -> 2 (el 3ro lo absorben). Traag ya estaba en 2.
- Krang (no tenia): KRANG_STREAK_MAX=2 / KRANG_STREAK_RESET=90; el 3er golpe seguido lo absorbe (saca vida, no lo frena) y al azar patea hacia el que le pego o retrocede KRANG_BACK_T=30 frames a 2 px/f mirando a la tortuga.
- Shogun: el anti-trabado ahora al azar contraataca (como antes) o RETROCEDE (SHOGUN_BACK_T=26 frames a 3 px/f).
- Baxter no se toco: vuela por una grilla y no se frena con los golpes (no se lo puede trabar).
- NO compilado completo ni probado en emulador (gcc -fsyntax-only sin avisos).

## 07/11 — Traag y Krang: pegado al cuerpo ya no se los traba
- Reporte de Gustavo: pegado al cuerpo de Traag o de Krang su golpe nunca te daba y se los mataba a golpes.
- Traag: la caja del culatazo empezaba 24 px delante de su centro (TRAAG_PUNCH_HIT_DX 64 - W 40) y el se acerca hasta TRAAG_MIN_DIST 25: la tortuga encima quedaba afuera. Ahora pega desde TRAAG_PUNCH_BACK=16 px DETRAS del centro hasta el borde de adelante (104). Ademas decide pegar con la tortuga en la lane desde la que ella le pega (TRAAG_HIT_DY_UP/DOWN: -5..+7) y no solo con +-2 (TRAAG_ALIGN_DY).
- Krang: la patada solo pegaba hacia adelante (fwd >= 0) y por la zona muerta para darse vuelta (KRANG_TURN_DZ 15) podia quedar mirando para el otro lado; y decidia atacar con +-3 de lane cuando la tortuga le pega con +-5. Ahora: 'near' usa KRANG_HIT_DY, al empezar la patada se da vuelta hacia la tortuga sin zona muerta, y la patada pega tambien hasta KRANG_KICK_BACK=16 px detras del centro.
- NO compilado completo ni probado en emulador (gcc -fsyntax-only sin avisos).

## 08/11 — Datos del arcade (ROM de MAME + decompilacion) y la muerte de los foot soldiers como en el arcade
- Fuente: Downloads/tmnt-port-1.0.5 (decompilacion del TMNT arcade a C, tmntarcade-decomp de Sebastian Toyos, BSD-3) + G:/mame/roms/tmnt.zip (World 4 Players). La logica esta en el C; los numeros (arcos, colocaciones, tiempos de animacion) en la ROM del 68000 (963-x23/x24 + x21/x22 intercalados). Los registros de la ROM estan al reves que los struct de ram.h (data_record da vuelta los bytes): arc = x_speed, x_drag, height_speed, gravity, x_step, height_speed_limit; animation_frame = time, last_sprite, sprites, body_box, attack_depth (10 bytes, +8 si attack_depth >= 0). Velocidades en Q8 (256 = 1 px/f).
- Medido: enemy_killed_back_arc vx 1152 (4,5 px/f), freno 8, vz 1024 (4 px/f), gravedad -64, tope -1536; killed_forward igual hacia el otro lado; knocked_back_arc vx 1024, freno 16, vz 512. Pared: enemy_spin_animation 6+6+18 = 30 frames pegado, baja a 1 px/f (height -= 0x100), queda tirado (slide_down 8+8+8). Tirado al caer: knocked_back_fly_animation 4+16+4+1 = 25 frames.
- Feedback de YouTube puntos 3 y 4. enemy.c: enemyDeathPush ahora arranca el vuelo (thrown 3): de espaldas, con esos numeros; al caer queda tirado (thrown 6) ENEMY_LIE_T=25 frames deslizandose (freno 16) y recien ahi explota (deathFlyFinish, como la llave). Si el centro arranco adentro de la pantalla y llega al borde (o a la pared diagonal del 1-1): queda PEGADO (thrown 4) 30 frames con un golpe seco (boss_hit), BAJA por la pared a 1 px/f (thrown 5) y queda tirado. El sonido de la explosion se movio a cuando explota: se saco el sfxBoom(15) de los 5 lugares que llaman a enemyDeathPush (stage_level, level2_1, level8_1, scenes x2) y de la bola del 1-1.
- La llave no se toco (sigue su arco propio); falta la de Donatello (punto 2: enemy_thrown_by_donatello_swing, thrown_by_donatello_placement 04A1FC) y que las tortugas tambien peguen contra la pared.
- NO compilado completo ni probado en emulador (gcc -fsyntax-only: sin avisos nuevos).

## 08/11 — IA del foot soldier MORADO como en el arcade
- Pedido de Gustavo (despues del feedback de YouTube). Fuente: enemy_think (048A94) y los movimientos (049234-0499EA) de la decompilacion tmnt-port + la definicion del soldier sin arma en la ROM (enemy_definitions 053EFE): por acercamiento (offset approach*8) 4 movimientos y 4 chances; ataques en +0x28 (4 registros de 12 bytes: reach_y, x_min, x_max, chance, 4 ataques, 4 chances); reacciones en +0x58. dodge_chance 5, salud 6 (3 barras).
- Valores leidos: approach 0: walk_to_target 90 / charge 10; 1: walk_to_side 60 / circle 20 / shuffle 20; 2: keep_distance 70 / walk_across 30; 3: back_off; 4: run_away. Ataques (lane <= 4): dx 1-31 60% (grab 80 / swing 20); 32-40 30% (chop 30 / jab 30 / swing 30 / high kick 10); 48-56 20% (jump kick 30 / high kick 30 / swing 40); 64-72 15% (jump kick). Velocidades: caminar 1 px/f, al costado 1,25, alrededor 1,5, escapar 2, carga 3 (frena 0,5/f pasada la tortuga).
- enemy.c: purpleArcadeChase reemplaza (con PURPLE_ARCADE_AI 1 en enemy.h; 0 = lo de antes) el flanqueo hacia la espalda del morado en ENEMY_STATE_CHASE: acercamientos 0-4, los DOS costados por tortuga (paSideOwner/paSideNext: se renuevan cada frame por vtimer, asi no quedan tomados por un soldier muerto), los 9 movimientos y la eleccion de ataque por franjas. Mapeo a nuestras filas: chop/swing/high kick -> uppercut, jab -> directo, jump kick -> patada voladora, grab -> agarre (solo por la espalda, como el arcade). Un golpe por ataque (comboLen 1) y PA_ATK_CD=10 frames (diffCooldown) entre ataques (no es del arcade: red de seguridad).
- Sin arte nuevo: la carga y el correr alrededor usan la caminata; el agachado del back_off, la guardia.
- NO compilado completo ni probado en emulador (gcc -fsyntax-only sin avisos nuevos).

## 08/11 — Animaciones del foot soldier sacadas directo de la ROM del arcade (prioridad alta)
- tools/rip_arcade_foot.py: lee la ROM tmnt de MAME con tmnt_rom.py / tmnt_graphics.py de la decompilacion tmnt-port (BSD-3), recorre los cuadros de cada animacion y arma cada cuadro con sus sprites del K051960 (x = borde izquierdo, y = borde de arriba hacia arriba, desde los pies; celdas con los offsets del K051960) y la paleta de sprites del area 0 (color 4 = morado). Primera version con x/y como centro: piezas sueltas; corregido.
- Salida en res/images/rip_arcade/foot_purple/ (sin commitear, son de referencia/base para la hoja): run_in (7, correr y dar la vuelta), run_a..d (3 c/u: el correr por direccion de enemy_run_animations 049358), dash (8), crouch_walk (5), shuffle_start/step/turn (3/4/2), high_kick (5), wall_spin (2, con los destellos), wall_slide_down (3), knocked_back (2), knocked_back_fly (3); foot_purple_anims.json con celda, pies y la secuencia [cuadro, ticks] del arcade; _preview.png.

## 08/11 — Todas las animaciones del foot soldier (kind 00) sacadas de la ROM
- tools/rip_arcade_foot.py: ahora la lista completa (49) y RIP_ONLY=a,b,c para sacar solo algunas (el device corta a los 3 min); un cuadro con tiempo 0 al principio es un cuadro fijo; el preview se arma con todas las tiras guardadas.
- Nuevas en res/images/rip_arcade/foot_purple/: walk (8: en el arcade el parado es el 1er cuadro de la caminata), walk_turn (8), grab (8), flinch_back/bent/reel/hunched (5/4/4/2), knocked_forward (1) + _fly (3) + _lie_getup (6), knocked_back_lie_getup (5), jab/chop/swing (4 c/u), jump_kick (3), die (9, con la explosion), die_on_back (7), wall_forward (2) + _slide_down (4), throw_low (3), crouch, leap, dive_in_uncurl (1 c/u), dive_in_curl (4), dive_in_dive (2), hang_in_start (2), hang_in (1), walk_in_walk (3), step_out (6), step_out_bomber (3), step_down (1), drop (2), hop_up (2), crouch_to_hop (3). Revisadas en el preview: armadas bien.


## 08/11 -- Traag con los cuadros y la IA del arcade
- tools/rip_arcade.py (nuevo, generico): saca de la ROM (MAME tmnt.zip + la decompilacion tmnt-port 1.0.5) las animaciones de cualquier objeto a tiras PNG + json (tiempos, pies). Traag (el "rock_soldier_technodrome", kind 1D): a00..a11, misil y explosion en res/images/rip_arcade/traag/ (sin commitear, como las del foot).
- tools/gen_traag_arcade.py (nuevo): arma res/sprites/traag_boss.png (celdas 160x112, pies en 80,96, mirando a la derecha: parado, agachado, camina 6, burla 3, dispara 9, culatazo 4, golpeado, derrotado 2) y traag_missil.png (80x16, 2 cuadros) con la paleta de 16 colores de la hoja anterior (color mas cercano). La vieja quedo en _to_delete/traag_old/. traag_res.res: 20x14 y 10x2; rescomp OK (max 110 tiles y 12 sprites VDP por cuadro).
- src/traag.c/.h reescritos con la logica del arcade: movidas al azar con las tablas de la ROM (camina hacia una tortuga 24..128 frames re-apuntando cada 16, sigue, parado 24..48, burla), misil 1 de cada 4 al terminar una movida con una tortuga adelante a 70+ px (uno a la vez, derecho a 3 px/f a 56 de altura, revienta en el borde de pantalla o si le pegan), culatazo con chance por frame (de 64) segun jugadores / culatazos seguidos / vida debil, 5 variantes de tiempos y 3 cajas (arriba, medio y abajo pegado al cuerpo; no se interrumpe). Golpeado: 28 frames en el cuadro amarillo + 8 sin recibir golpes. Derrota: 100 frames, 6 explosiones en cadena, el montoncito a los 172 y se va a los 370. Entra agachado por la puerta. Misma API para level8_1.c.
- NO compilado completo ni probado en emulador. gcc -fsyntax-only de traag.c y level8_1.c sin avisos.


## 08/11 -- Paleta de las tortugas para GAME LEVEL = ARCADE (assets de Ray)
- Ray paso las 4 hojas de las tortugas, hud_1p y char_select_head con la paleta del modo Arcade (una sola de 16 colores para PAL1). tools/gen_turtles_arcade.py las incorpora: las hojas quedan con los indices de Ray pero con la paleta de siempre embebida (NORMAL), y la del Arcade va en res/player.c (turtleArcadePal). playerSheetPalette() devuelve esa paleta cuando dificultad == DIFICULTAD_ARCADE (Slash sigue con la suya). La escena C del techo (cinematic_fire.c) ahora tambien usa playerSheetPalette().
- Indices que cambio Ray (se ven en los dos modos): Leo, la sombra de la mascara 11 -> 4 (el 11 ahora es el magenta de Don); Raph, rojo/naranja (14/15) intercambiados y retoques en la fila 18; un indice 255 suelto en la hoja de Raph se paso a 1. Don y Mike sin cambios de pixeles.
- HUD: hud_1p de Ray (sombra del marco 2 -> 10, 1UP de Leo 11 -> 4, de Raph 14 <-> 15); el mismo cambio fila por fila a hud_2p/3p/4p, regenerado hud4_outline/hud4_label (gen_hud4_shared.py) y el retrato de Leo de frames_hud 11 -> 4. char_select_head vino igual. Originales en _to_delete/turtles_old/.
- NO compilado completo ni probado en emulador. rescomp de chars.res y level1.res OK; gcc -fsyntax-only de player.c y cinematic_fire.c sin avisos nuevos.


## 08/11 -- Traag: arreglo del sprite, hurtbox y misil en arco otra vez
- El sprite se veia mal armado (el pecho tapaba la cara): el ripper dibujaba las piezas de cada cuadro en el orden de la lista y en el K051960 la PRIMERA queda arriba. tools/rip_arcade.py y rip_arcade_foot.py dibujan al reves; re-ripeados Traag (hoja regenerada) y el foot soldier (res/images/rip_arcade/foot_purple, sin commitear).
- Hurtbox: el arcade usa medio ancho 10 y alto 90 (body_boxes + 0x7C). Lo que lo hacia casi imposible de golpear: TRAAG_FOOT_OFFSET 96 (origen del arcade) con las suelas en la fila 102 (se lo veia una lane mas abajo), y el culatazo sin poder interrumpirse mientras tira culatazos casi siempre con la tortuga cerca. Ahora FOOT_OFFSET 102, BODY_H 90, y en el culatazo se le puede pegar mientras levanta el arma (paso 0), salvo despues de TRAAG_STREAK_MAX (3) golpes seguidos sin que termine uno.
- Misil: vuelve al de antes (sale del cano, arco corto, revienta en el piso y la explosion voltea). Lo dispara con la decision del arcade (al terminar una movida, tortuga adelante a 70+ px, 1 de 4).
- NO compilado completo ni probado en emulador. gcc -fsyntax-only de traag.c y level8_1.c sin avisos; rescomp OK.


## 08/11 -- Foot soldier naranja (shuriken) ripeado del arcade
- En el arcade el naranja de los shuriken es el kind 0D: el mismo set de animaciones del morado con el color 5 (el morado es el 4; sacado de su start, 04EEFC "move.b #5, ($42,A0)") mas las suyas: tirar el shuriken (055A24) y el shuriken (girando, volando, golpeado).
- tools/rip_arcade_foot.py: color y nombre por entorno (FOOT_COL=5 FOOT_NAME=orange) y las animaciones propias del naranja. Salida en res/images/rip_arcade/foot_orange/ (53 tiras + json + _preview, sin commitear como las otras).
- tools/gen_foot_sheet_arcade.py (nuevo): hoja completa foot_orange_sheet.png (864x6360, celdas 96x120 = 12x15 tiles, pies en 48,96, una fila por animacion, 16 colores: los 21 del arcade, juntando los 6 pares mas parecidos y menos usados) + foot_orange_sheet.json (fila, cuadros, tiempos del arcade, paleta) + preview con nombres.
- (08/11) Pasada a la paleta del juego (la de res/sprites/Foot_Soldier_Orange_new.png, PAL3): `python3 tools/gen_foot_sheet_arcade.py orange --pal=res/sprites/Foot_Soldier_Orange_new.png` -> foot_orange_sheet_md.png (+ _md.json, _md_preview.png). Cada color al mas parecido, salvo naranja claro -> F79C00, brillo -> FFD642 y los grises repartidos en 404040 / 606060 / C0C0C0 para no perder el sombreado.


## 08/11 -- Foot soldier NARANJA: hoja y conducta del arcade
- tools/gen_foot_orange_md.py (nuevo) arma res/sprites/Foot_Soldier_Orange_new.png desde la hoja completa ripeada y pasada a la paleta del juego (res/images/rip_arcade/foot_orange/foot_orange_sheet_md.png + .json, commiteados como fuente): 18 filas espejadas a la derecha, misma grilla 104x104 con pies en (52, 96) y misma paleta. enemies.res: FAST 4. rescomp: 53 tiles max por cuadro (la vieja 56), +21 KB de ROM.
- Filas: idle, camina, camina arriba, tiro del shuriken, jab, chop, muerte (volando, tirado y los 9 cuadros de la explosion), 3 golpeados (atras / doblado / tambaleando, alternan), patada voladora (con el agachado), salto del escalon, swing, patada alta, agachado (espera), corre (dash), contra la pared y bajando por la pared.
- Conducta (ORANGE_ARCADE_AI): la IA del arcade del morado con la tabla del naranja (kind 0D, definicion 05433E): acercamiento 1 = 80% costado / 20% rodeo, sin agarre; ataques por franja (1-31: jab/chop/swing/patada alta; 32-40: patada voladora larga/chop/swing/patada alta; 48-56: patada voladora/patada alta/swing; 64-96 al 40%: shuriken). Cada ataque con los cuadros y tiempos de la ROM y la ventana de golpe de sus cajas (orangeCombo* en enemy.c); el shuriken sale a los 20 frames del tiro. Corre con el dash, se agacha esperando que la tortuga se levante, y en la muerte contra la pared usa sus cuadros de pared. Nuevos ENEMY_ATTACK_SWING / _HIGHKICK; ENEMY_ATTACK_FLYKICK en el naranja = la patada larga.
- NO compilado completo ni probado en emulador. gcc -fsyntax-only de enemy.c, scenes.c, stage_level.c, level4_1.c y level7_1.c sin avisos nuevos.


## 08/11 -- Foot soldier MORADO: hoja del arcade y ataques del arcade
- Como el naranja: rip (re-ripeado con el orden de piezas corregido), hoja completa a la paleta del juego (gen_foot_sheet_arcade.py purple --pal=..., con los 3 morados del arcade a los 3 del juego y los grises repartidos) y tools/gen_foot_purple_md.py arma res/sprites/foot_soldier_purple_13x13.png: 24 filas, 104x104 con pies en (52, 96) (era 64x80 con los pies abajo), FAST 4 (era 8). La vieja queda en res/sprites/orig/foot_soldier_purple_13x13_antes_arcade.png.
- Se mantienen los indices ENEMY_ANIM_* 0..18; nuevas SWING 19, HIGHKICK 20, RUN 21, WALL 22, WALL_SLIDE 23. Del arcade: idle/camina, patada voladora (con el agachado), chop, jab, muerte (vuela, tirado, explota), los 3 golpeados, giro, agachado, guardia, agarre, voltereta de entrada (run_in, cuadros dobles: dura lo mismo), salto del escalon. Lo que el arcade no tiene para el kind 00 (romper la puerta, la dinamita desde la escalera, la alcantarilla) sale de la hoja vieja, corrido a la celda nueva y con cada cuadro DOBLE (initEnemyDoorSpawn 1->2, initEnemyElevatorSpawn 3->6, manholeStep frame*2). TNT_HAND_DX 74 y LID_HAND_DX 66 (+20 de la celda).
- Ataques: los del arcade con sus cuadros y tiempos (purpleArc* con las secuencias del naranja): dx 1..31 agarre 80 / swing 20; 32..40 jab / chop / swing / patada alta; 48..56 patada voladora / patada alta / swing; 64..72 patada voladora. Corre con el dash en la carga y el rodeo; contra la pared usa sus cuadros.
- Costo: rescomp OK, 53 tiles max por cuadro (la vieja 46), unos +40 KB de ROM.
- NO compilado completo ni probado en emulador. gcc -fsyntax-only de enemy.c, scenes.c, stage_level.c, level2_1.c, level5_1.c y level8_1.c sin avisos nuevos.

## 08/11 - Arcade Mode: paleta del arcade para los foot soldiers
- enemySheetPalette() (enemy.c): PAL2 = footArcadePal (colores de la ROM) en ARCADE MODE, la del juego en MEGA MODE.
  Usada en stage_level, level2_1, level8_1 (+ congelado) y scenes (2 fades). Morado y naranja comparten PAL2:
  morado 1-3, naranja 7/9/10. Las variantes con arma (martillo, lanza, pistola) comparten PAL2 y cambian de tono parejo.
- Sin compilar completo ni probar en emulador (solo gcc -fsyntax-only).

## 08/11 - Spritesheets del arcade de los foot soldiers con arma
- tools/rip_arcade_foot_weapons.py: espada(01/color 7), martillo(02/5), cuchillo(03/7), lanza(05/4), hacha(07/5), pistola(09/5), boomerang(0B/6).
  Cada uno = animaciones comunes con su color + su bloque propio (recorrido en orden desde la direccion inicial) + proyectiles.
  Salida: res/images/rip_arcade/foot_<tipo>/foot_<tipo>_sheet.png/.json (celdas por tipo, pies abajo al centro, miran a la IZQUIERDA, paleta de 15 colores del arcade).
- Solo extraccion: NO integradas al juego todavia.

## 08/11 - Integracion de los foot soldiers con arma (hojas del arcade)
- tools/gen_foot_weapons_md.py: arma res/sprites/{foot_soldier_white_gen, foot_soldier_knife_gen, Foot_Soldier_Yellow_boomerang, foot_gun_gen, foot_hammer_gen, foot_spear_gen}.png
  con cuadros del arcade (espejados) en la paleta del juego, mismas filas/cantidad de cuadros que las viejas (SPEC elige los cuadros). Viejas en res/sprites/orig/*_antes_arcade.png.
- Celdas nuevas (W x H, pies): espada 152x96 (88), cuchillo 80x80 (72), boomerang 96x72 (64), pistola 144x72 (64), martillo 112x96 (88), lanza 144x72 (64);
  constantes ENEMY_SPRITE_*/ENEMY_FOOT_OFFSET_* en enemy.h (cuchillo separado del blanco, pies por tipo en el spawn), boca de la pistola 36/28, boomerang 28.
- Cuchillo: tirada de 6 cuadros / 35 ticks (arcade), sale con KNIFE_THROW_RELEASE 15. Tiempos y alcances de ataque: los de antes (sin tocar).
- rescomp OK y gcc -fsyntax-only de enemy.c limpio; sin compilar entero ni probar en emulador. Proyectiles (knife_proj, gun_fx, spear_fx, boomerang) sin cambiar.

## 08/11 - Espada (blanco): IA del arcade + hitbox por cuadro
- WHITE_ARCADE_AI: usa purpleArcadeChase con la tabla de la definicion 053F86 (tajo/tajo bajo/salto, bandas 1-31/32-40/48-56/62-70), sin agarre, patadas ni rodeos.
- Tajos de 5 cuadros x 4 ticks (WHITE_ARC_TIME 20) con cajas de golpe por cuadro (AtkBox en ComboStep: x0..x1 hacia adelante, ventana de timer):
  tajo 32..43 (ticks 8-11) y 15..21 (12-15); tajo bajo 46..61 (8-11); solapadas con el cuerpo de la tortuga (+-PLAYER_BODY_HALF_W), lane WHITE_ARC_TOL_Y 10.
- Salto con tajo: el arco de antes, alcance 23 (era 20). Flying/leaping del arcade -> el mismo salto. Sin compilar entero ni probar en emulador.

## 08/11 - Cuchillo (blanco): IA del arcade + hitbox por cuadro
- KNIFE_ARCADE_AI: purpleArcadeChase con la definicion 054096: acercamientos camina / costado 80 + corre alrededor 20 / guarda distancia / se aleja / esquiva;
  ataques (80%, lane <= 4): 1-48 punalada, 49-63 patada alta o voladora 50/50, 64-80 tira el cuchillo.
- Punalada 30 ticks (6/6/12/6), patada alta de 5 cuadros 34 ticks, cajas por cuadro (AtkBox): punalada 28..34; patada 11..18 y 11..22. Tiro: 35 ticks, sale a los 20 (KNIFE_THROW_RELEASE 15, ya coincidia).
- Hoja: fila 5 pasa a 5 cuadros. Sin compilar entero ni probar en emulador.

## 08/11 - Lanza (foot soldier spear): IA y cajas del arcade
- SPEAR_ARCADE_AI: usa purpleArcadeChase. Estocada dx 1..63 (50%/cuadro), tiro dx 80..96 (3%, solo con lanza), lane <= 4.
- Estocada: 4 cuadros x 6 ticks con caja por cuadro (23..33 / 39..49 / 50..60 / 23..33).
- hits_left (spearHits = 3): cada estocada que pega resta; al llegar a 0 tira la lanza (35 ticks, sale a los 20) y pasa a morado.
- Sin compilar completo ni probar en emulador (solo gcc -fsyntax-only). Pendiente: invulnerable durante el tiro.

## 08/11 - Martillo (foot soldier hammer): IA y cajas del arcade
- HAMMER_ARCADE_AI (definicion 05400E, kind 02): dx 1..48, lane <= 5, 50%/cuadro -> smash_hammer de 58 ticks.
- Cuadros 2,6,2,2,2 + apoyado hasta 58; cajas: tick 8-9 31..41, ticks 10-13 43..49 (hacia adelante). Vibra al caer (tick 10).
- Acercamientos: camina / costado / guarda distancia / se aleja (3 y 4).
- Sin compilar completo ni probar en emulador (gcc -fsyntax-only limpio).

## 08/11 - Amarillo (boomerang): IA del arcade + golpes cuerpo a cuerpo
- YELLOW_ARCADE_AI (definicion 0542B6): piensa como el naranja (mismos acercamientos y golpes: jab/chop/swing/patada alta/patada voladora, mismos cuadros y cajas); a 64-96 px al 40% tira el boomerang (solo si no tiene otro en el aire y lane <= 8). La atrapada sigue por el camino anterior.
- Hoja nueva: filas 9..13 (jab, chop, swing, patada alta, patada voladora) en tools/gen_foot_weapons_md.py; la celda pasa de 96x72 (pies 64) a 96x96 (pies 88). enemies.res 12x12 tiles. ENEMY_LEDGE_ANIM_YELLOW 9 -> 14 (el cuadro que usaba era flinch_back, provisorio).
- rescomp OK (27 KB), gcc -fsyntax-only limpio; sin compilar entero ni probar en emulador.

## 08/11 - Pistola (foot soldier gun): IA y cajas del arcade
- GUN_ARCADE_AI (definicion 05422E): dx 32..160, lane <= 4, 99%/cuadro -> rafaga de 4 tiros (cada 8 ticks, agachado final; 40 ticks); dx 1..48, lane <= 6, 30% -> culatazo (28 ticks, caja 30..50 en el cuadro 1).
- Hoja: fila 3 (SHOOT) pasa a 5 cuadros (4 del apuntado + agachado gun_crouch_walk). Celda igual.
- Corregido: spear/hammer/gun en purpleArcadeChase usaban las filas de idle/correr/guardia del morado; ahora usan enemyAnimIdle/Walk de su hoja (plainAnim).
- rescomp OK, gcc -fsyntax-only limpio; sin compilar entero ni probar en emulador.

## 08/11 - Proyectiles con el arte del arcade (cuchillo, bala, lanza)
- tools/gen_foot_projectiles_md.py (nuevo): arma knife_proj_gen.png (celda 40x24: vuelo + 3 struck), foot_gun_fx.png (celda 16x32: vuelo / struck 3f / burst 3f) y foot_spear_fx.png (celda 96x40: vuelo + 4 struck) desde las hojas ripeadas, espejadas, a la paleta de cada PNG y alineadas por el origen del arcade. La lanza (azul en el arcade) va a la rampa de grises porque la paleta de los enemigos no tiene azul. Backups en res/sprites/orig/*_antes_arcade.png.
- Impactos: la bala hace struck al tocar el piso y burst al pegarle a la tortuga (9 ticks); el cuchillo y la lanza muestran su struck (9 y 12 ticks) al pegar o al romperlos la tortuga. Antes desaparecian de golpe.
- enemies.res: foot_gun_fx 2x4 tiles FAST 3; foot_spear_fx 12x5 tiles. Posiciones de dibujo ajustadas a las celdas nuevas.
- Boomerang: sin cambios (su hoja ya tenia los cuadros del arcade, solo recoloreados).
- rescomp OK (maximo 32 tiles por cuadro de lanza), gcc -fsyntax-only limpio; sin probar en emulador.

## 08/11 - Boomerang: giro y rotura a la velocidad del arcade
- Giro: 8 cuadros a 1 tick cada uno (antes 4 ticks); el cuadro lo pone boomerangStep (autoanimacion apagada, campo tick).
- Impacto contra la tortuga: 2 cuadros x 2 ticks (BOOM_IMPACT_TIME 12 -> 5); roto por un golpe: 3 cuadros x 2 ticks (BOOM_BROKEN_TIME 14 -> 7).
- gcc -fsyntax-only limpio; sin probar en emulador.

## 08/11 - Baxter Stockman: hoja y IA del arcade
- Hoja: tools/rip_arcade_stockman.py extrae de la ROM (anims 0x15C80/0x15CD6/0x15D1E/0x15D34, paleta 12 = stockman_palette 0x00C6C4); tools/gen_baxter_boss_md.py arma res/sprites/baxter_boss.png (celdas de 64x72: fila 0 vuelo 4f, fila 1 garras 4f, fila 2 golpe 2f) con la paleta PAL3 del port. Original en res/sprites/orig/baxter_boss_antes_arcade.png. Capturas en res/images/rip_arcade/baxter/.
- IA (objects/stockman.c): entra por la derecha a 3 px/f; rumbo de 16 direcciones que gira 0x20/f hacia una tortuga al azar (se re-elige cada 64 cuadros) zigzagueando entre las direcciones 12 y 4, +-1 px/f de profundidad hacia sus pies, balanceo de 24 px cada 64 cuadros. Zona X 960..1136 (centrada en la arena), profundidad 24..120 proyectada a pantalla.
- Mousers: temporizador {96,64,32,24,20,16,14,12} menos 8 por nivel de dificultad; suelta solo con (ratas vivas+1) <= {6,7,8,9}[jugadores-1] y fuera de la franja de profundidad 56..104; garras 25 cuadros (3,4,4,4,4,3,3).
- Golpe: sacudon de 30 cuadros sin poder pegarle (rojo 8 cuadros). A los 3600 cuadros de vuelo se va para arriba (BAXTER_LEAVE_ARCADE = 0 lo desactiva; la escena lo cuenta como jefe superado). Vida 32 y la explosion/ratas sin cambios.
- rescomp OK (8x9 tiles), gcc -fsyntax-only limpio; sin probar en emulador.

## 08/11 - Hojas por modo: martillo, espada y cuchillo
- Martillo: la hoja del arcade era naranja. MEGA MODE usa foot_hammer_mega (indices 7->3, 9->2, 10->1, la misma correspondencia naranja->morado de las hojas md de los foot soldiers); ARCADE MODE conserva foot_hammer_gen (naranja).
- Espada y cuchillo: MEGA MODE usa foot_soldier_white_mega / foot_soldier_knife_mega (misma grilla, un escalon mas de gris como los de antes: 13->14, 12->13, borde del blanco 11->12); ARCADE MODE conserva las hojas del arcade (_gen).
- tools/gen_foot_mega_recolor.py las genera; enemySheetDef elige por modo (dificultad == DIFICULTAD_ARCADE).
- rescomp OK, gcc -fsyntax-only limpio; sin probar en emulador.

## 08/11 - Baxter: colores de la hoja anterior
- La hoja del arcade pasada a la paleta del port dejaba al piloto gris/rosado (el arcade lo dibuja con trama semitransparente) y dos manchas de humo abajo. tools/gen_baxter_boss_md.py ahora pega el piloto de la hoja anterior (orig/baxter_boss_antes_arcade.png) dentro de la cabina, limpia los restos rosados y borra las manchas. Mismos cuadros y grilla; rescomp OK.

## 08/11 - Sewer: puntos de spawn del arcade
- tools/rip_arcade_spawns.py lee de la ROM (MAME tmnt.zip + decompilacion tmnt-port 1.0.5) las listas de spawn por area (area_spawn_lists 04796A): registro de 8 bytes en la ROM = x(u16) y(u16) altura flags kind param; flags: bits 0-3 dificultad minima, 4-5 grupo, 6 = entra por la izquierda (sin el bit, por la derecha). Salida en res/images/rip_arcade/spawns/area_N.json. La cloaca es el area 3 (109 registros; Baxter = kind 5C en x 1276).
- El scroll de spawn arranca en 352: camara del port = x - 352 (Baxter -> 924, el port lo tenia en 928). Un registro sale si dificultad >= su minimo (spawns.c); en el arcade dificultad = ajuste + jugadores + tiempo, tope 7.
- tools/gen_level3_waves.py arma waves31 (dificultad base 3, la de 1 jugador; --diff=N para otras). Cambios con respecto a las oleadas del video: aparecen los foot soldiers de ESPADA (kind 01), que no estaban; las oleadas son 10 (camaras 0, 32, 160, 224, 368, 486, 576, 672, 800, 896); los morados del agua salen de las ondulaciones (kind 17, a los 90 cuadros) y los dos de los caños son kind 00 param 05.
- Mousers por hueco: tabla mouser_hole_counts de la ROM (dificultad 3: 4, 7, 6, 5, 5 -- antes 5 fijos); un Mouser cada 60 cuadros (antes 45), el primero a los 16 (SW_HOLE_GAP 60, SW_HOLE_FIRST 44). Los huecos del port coinciden con los del arcade (x del registro + ~331).
- No se tocaron ratas (kind 23), caiman (24), postes (52), pizza (26) ni lanzador de misiles (51): ya existen en el port con otra logica.
- Baxter: el arcade usa y GRANDE = al fondo (arriba en pantalla; el agua es y 16..48, la vereda 96..124). La proyeccion de la nave estaba al reves: corregida (BAXTER_D_MAX - d), el seguimiento vertical y la entrada (spawnea en y 32, abajo).
- gcc -fsyntax-only limpio; sin probar en emulador.

## 08/11 - Rayo de Shredder en Mega Mode: desmutacion sin morir
- En NORMAL el rayo (commit 35816ff) mostraba la electrocucion; tiene que seguir mostrando la tortuga desmutada (ANIM_DEMUTANT) pero sin matar al jugador.
- res/player.c: playerBeamHitBars ahora resta las 5 barras exactas, arranca la misma desmutacion que playerDemutantHit y marca demutSurvive (campo nuevo en Player); al terminar el cuadro final STATE_DEMUTANT vuelve a STATE_IDLE con la invulnerabilidad de siempre en vez de KO. Si el rayo la deja sin barras: desmuta y muere como en el arcade. Sin la fila ANIM_DEMUTANT: la electrocutada de antes.
- ARCADE sigue igual (playerDemutantHit: pierde la vida entera). gcc -fsyntax-only limpio; sin probar en emulador.

## 08/11 - Martillo y lanza: la muerte a la velocidad del arcade
- Problema: la fila de la muerte llevaba 8 cuadros a 6 ticks (la hoja va a FAST 6) y el soldado se sacaba a los 40 ticks desde la caida: se veia lenta y se cortaba antes del cuadro grande (el 8vo) y del ultimo (anillo de humo).
- La ROM (animacion 0x54DBA, compartida por todos los foot soldiers): 9 cuadros x 4 ticks = 36. tools/gen_foot_weapons_md.py ahora arma la fila con los 9 cuadros (seq('die', 0, 8)); la hoja pasa a 9 columnas (celdas iguales). foot_hammer_mega.png regenerada.
- enemy.c/.h: FW_DEATH_FRAMES 9 / FW_DEATH_TICKS 4 / FW_DEATH_TIME 36; el martillo y la lanza muestran el cuadro a mano segun los ticks transcurridos (enemyDeathManual) y retoman desde el cuadro tirado (enemyExplodeResume, antes "tiempo - tiempo/6").
- rescomp OK, gcc -fsyntax-only limpio; sin probar en emulador.

## 08/11 - Dojo: la muerte del Shogun con explosiones sucesivas como las de Granitor
- Antes: 7 explosiones chicas (dojo_boom 56x56, 3 cuadros x 6 ticks, sin temblor). Ahora igual que Granitor: 5 explosiones de 128x128 (4 cuartos de 64x64, los de la derecha espejados sobre los mismos tiles), 8 cuadros x 4 ticks, una cada 14 frames, sfxBoom(15) + stageShake(10) en cada una y sprDefragLock mientras dura la cadena.
- Arte: tools/gen_dojo_boom_big.py recolorea granitor_boom_gen.png a la paleta del Shogun (PAL3): blanco->2, amarillo->12 (ambar), naranja->10, rojo->11. Nuevo res/images/lvl_dojo/dojo_boom_big.png declarado en level_dojo_far.res; se quito dojo_boom (ya no se usa).
- src/shogun.c (boomsChain/boomsUpdate/boomsRelease reescritos) y shogun.h (SHOGUN_BOOMS 5, GAP 14, FRAMES 8, TICKS 4, HALF 64). La liberacion al terminar el parpadeo y en shogunRelease no cambia.
- rescomp OK, gcc -fsyntax-only limpio; sin probar en emulador.

## 08/11 - Carretera: el del misil / la goma con el objeto como sprite aparte (como el arcade)
- En la ROM el soldado del cohete (kind 56, anims 0x5C92A / 0x5C944) y el de la goma (kind 6A, 0x5C87A) son UN sprite de cuerpo de 64x64 (codigos 0xC0, 0x1BF0, 0xD0, y al tirar throw_low 0xE0/0xF0/0xD40) mas sprites de hardware aparte para el objeto (misil: 2 de 32x32; goma: 1 de 64x64) con su propio desplazamiento; al tirar nace otro objeto (start_shot) y el soldado queda con las manos vacias. Antes el port usaba fw_thrower (rip de fans) con el objeto pegado al cuerpo.
- tools/rip_arcade_carrier.py (nuevo) saca de la ROM las capas por separado, sin la sombra del arcade, a la paleta del morado (PAL2): fw_thr_body.png (celdas 64x72: carga, apunta, tira, camina vacio x8), fw_thr_rocket.png (3 cuadros 64x32) y fw_thr_tire.png (64x64). level5_1.res: se saca fw_thrower y entran los tres.
- src/level5_1.c: cada thrower tiene dos sprites (cuerpo + objeto); el objeto se coloca con los offsets de la ROM (misil carga (-24,74/73), apunta (-40,82); goma carga (-24,98), tira (-48,102)), espejado si mira a la derecha, y se libera al soltar. Secuencia: carga -> apunta (6 ticks) -> suelta a los 10 -> E0/F0/vacio 6 ticks c/u (THR_THROW_T 28) -> morado comun. Al salir tras la barricada camina con la animacion de caminar vacio. gen_level5_actors.py todavia genera fw_thrower.png pero ya no se usa.
- rescomp OK, gcc -fsyntax-only limpio; sin probar en emulador.

## 08/11 - Carretera: oleadas de la ROM y el robot del latigo (Roadkill Rodney)
- Las oleadas de la autopista (waves51) venian del video (x 0,867) y estaban corridas hasta ~200 px respecto de la ROM; los "blancos en monociclo" eran en realidad los Roadkill Rodney (kind 0x53, param 0x80), que el port no tenia en este nivel (iban como blancos de espada). Ahora waves51 sale de res/images/rip_arcade/spawns/area_5.json (camara = x - 352, dificultad base 3): 24 oleadas -- morados, martillos (02), lanzas (05), cuchillos (03, los blancos del arcade), 3 con misil (0x56), Rodney (3 en la cam 384 y 2 en la 800), motos (0x71), los 3 autos, los de las gomas (0x6A) y la barricada.
- Los autos arrancan con la camara del layer del arcade (highway_first_car: layer x >= 0x10000 / 0x30000 / 0x50000 = cam 256 / 768 / 1280): rojo 256 (antes ~254, igual), amarillo 768 (antes 983) y azul 1280 (antes 1463). Sus pasajeros coinciden con los registros p7 (rojo, 4 morados) y x1632-34 (azul, 3 martillos). La pizza queda donde estaba.
- Rodney: robot.c/.h reutilizado tal cual (la IA, el latigo, el laser, el globo y la salida del suelo ya eran los del arcade). Nuevos limites por robot (Robot.minX/maxX/laneTop/laneBottom + robotSetBounds; el 1-1 sigue con los de siempre via robotInit). level5_1.c: SP_RODNEY (hasta ROD_MAX 3 a la vez; carga la paleta del robot en PAL3 = la del foot blanco; sin VRAM reintenta), rodUpdate (golpes de las tortugas -> robotDamage, 5 puntos al destruirlo), rodRelease, y el SP_WAIT / specialAlive lo cuentan (comparte PAL3 con el auto y las motos).
- rescomp OK, gcc -fsyntax-only limpio; sin probar en emulador. A ver en pantalla: VRAM con 3 Rodney + otros, y la posicion de aparicion de los Rodney (x = borde derecho - 90 - 56*n, lane al azar).

### 08/11/2026 — Rodney: explosión de la ROM y ajustes de IA

- **Explosión:** la fila 11 de `robot_whip.png` recoloraba el cuerpo (ojo y rueda en magenta). Ahora son los 9 cuadros de la ROM (anim `0x5879E`, 2 ticks c/u) con el cuerpo azul y la explosión aparte (`tools/gen_rodney_wreck.py`; original en `res/sprites/orig/`). `ROBOT_DEAD` avanza los cuadros a mano.
- **IA (robot.c, vale para nivel 1 y carretera):** salud 12, golpe normal 2 / especial 7, látigo preferido a ≤100 px; rush a 3 px/f hasta 180 frames, frena al pasarse 80 px de la tortuga (derrape 24 f = 0,125 px/f²); ráfaga de 3 rayos cada 4 frames. Sin portar todavía: sistema de lados (2 por tortuga) y la espera mientras la tortuga está caída.

### 08/11/2026 — Dojo: puertas que se abren con soldiers

- **Sprite:** `door_dojo.png` (4 cuadros de 42x80: cerrada → abriéndose → hueco negro) se pasa a la paleta del nivel en celdas de 48x80 (`tools/gen_dojo_door.py` → `door_dojo_md.png`, sprite `door_dojo` en `level_dojo.res`). El cuadro 0 calza exacto (diferencia 0) con las puertas pintadas, así que el sprite solo existe mientras se mueven.
- **Puertas:** las 6 que se abren (2da y 4ta de cada grupo; x 375/457, 704/786, 2100/2182; y 31) en `dojo_props.c`. Al acercarse el líder se abre, salen 3 morados (de a uno, saltando desde el fondo del piso) y se cierra con los cuadros al revés. El flip se decide por puerta (`doors[].flip`); el pomo de las 6 coincide con el arte, así que ninguna va espejada.
- **Jefe:** `dojoPropsBoss(TRUE)` al empezar la pelea: cada 20 s se abre una puerta que se vea entera y sale un soldier. Se apaga cuando el Shogun empieza a morir.
- **Cañas del piso:** desactivadas en todo el nivel (el código sigue, comentada la llamada a `bamboosUpdate`).

### 08/11/2026 — Foot soldier: la fila GRAB vuelve a estar vacía

La hoja del arcade del morado (732f425) puso en la fila 14 (`ENEMY_ANIM_GRAB`) 8 cuadros dibujados, y el soldier que agarra a una tortuga se veía encima del dibujo que ya trae la hoja de la tortuga (`ANIM_HELD`). La fila quedó transparente de nuevo (`foot_soldier_purple_13x13.png` y `ROWS` de `tools/gen_foot_purple_md.py`, con el cuadro `EMPTY`).

### 08/11/2026 — Dojo: prueba de animación de los colores 13 y 14

`dojo_props.c`: los colores 13 (rojo) y 14 (amarillo) de PAL0 (el 15, negro, no entra) se intercambian en ciclos de 4 tics: 2 lentos (30 frames) y 2 rápidos (8 frames). Es una prueba; se apaga con `DOJO_PAL_CYCLE 0` y se restaura la paleta al salir del nivel.

### 08/11/2026 — Cápsula del taladro (nivel 1-2): la secuencia del arcade

Leído `stage/drill_arrival.c` de la decompilación (areas 1 y 7, un paso por frame, 60 Hz): 0 espera al scroll y lo traba · 1 temblor de 0xC0 = 192 f con el taladro sonando (sonidos FE y 34) y nada a la vista · 2 aparecen agujero (obj 44, 6 cuadros x 20 ticks), cuerpo con la mecha (obj 45, 3 cuadros x 8 ticks, ROM 2D796) y puerta (obj 46, 2D836); el cuerpo y la puerta suben 0xC0/256 = 0,75 px/f hasta pasar la altura final (222 f) con el temblor · 3 espera de 0x70 = 112 f: temblor hasta quedar 0x30, ahí para el taladro y suena el 35; con la cuenta en 0 la puerta se mueve 2 px/f y a los 3 frames sale Rocksteady (`start_rocksteady`) · 4 los objetos desaparecen y queda el agujero dibujado en el fondo (tile block). El temblor son las tablas `shake_x/shake_y` (ROM 030652): paso cada 2 frames, ciclo de 8 con ±2 px que suma 0 (el port usaba 8 px).
`scenes.c`: la secuencia del 1-2 ahora sigue esos tiempos (192 f de temblor con la cápsula oculta, 222 f subiendo, 112 f de puerta con temblor hasta los 64, puerta abierta y Rocksteady). Sin cambios en el arte (`taladro_capsula`). No portado: el agujero con escombros, la mecha y la puerta como 3 sprites aparte (se pueden sacar de la ROM) ni el temblor vertical.

### 08/11/2026 — Fix: anims del morado corridas por la fila GRAB vacía

La fila 14 vacía de la entrada anterior rompió la hoja: **rescomp descarta las animaciones totalmente vacías** y la tabla `foot_soldier_animations` quedó con 23 entradas (de la 15 en adelante, todo corrido un lugar: `ENEMY_ANIM_RUN` mostraba la de la pared, etc.). Se restauró la fila 14 tal como estaba y el soldier ahora se **oculta por código** mientras agarra (`enemy.c`: HIDDEN al final de `updateEnemyN` si está en `ENEMY_STATE_GRAB`, y AUTO_FAST al principio en cualquier otro estado, para cubrir los caminos que retornan antes). `gen_foot_purple_md.py` vuelve a poner los cuadros de `grab`, con la advertencia.

### 08/11/2026 — Dojo: animación de paleta desactivada

`DOJO_PAL_CYCLE 0` en `dojo_props.c` (el código queda para volver a probarla).

### 09/11/2026 — The Factory (área 7 del arcade): spawns, cápsula, ventanas, láseres, Mousers y Granitor

- **Oleadas de la ROM** (`level7_1.c`, `area_7.json`): cámara = x del registro − 352 − 25 (el fondo del port va ~25 px antes: ventanas 1064/1128/1184 → 1041/1105/1169, huecos 230/358 → 213/333, cápsula en la 1175 = capa B 0x4B000). Base 1 jugador (diff ≤ 3). Cambia mucho respecto del video: los "naranjas" eran los del **fusil** (kind 09), hay **hachas** (kind 07, acá el martillo), un **segundo hueco** de Mousers, **3 ventanas**, **2 dinamiteros**, **3 Roadkill Rodney** (x1568) y el **de espaldas** (kind 4B, cuchillo). No portados: los 3 tambores de aceite (kind 28).
- **Huecos de Mousers** (kind 4F): los dos pintados en el fondo; se abren a < 0x100 en pantalla, 4 Mousers cada uno (`mouser_hole_counts`), el primero a los 16 frames y uno cada 60.
- **Ventanas** (kind 15): el soldier salta pateando desde el alféizar (como el 2-1), suena `window_broken_sfx` y la ventana queda rota (`factory_window`, `tools/gen_factory_window.py`, PAL0). Helpers nuevos `stageClaimEnemy` / `stageClaimDone`.
- **Dinamiteros** (kind 18): el tirador del 1-1/2-1 (`initEnemyTntSpawn` + `tntUpdate`) junto a la caja STOCKMAN y a los barriles.
- **Cápsula**: la misma secuencia y sonido del 1-2 (se corta la música, `drill_sfx` relanzado, 192 f de temblor oculta, 222 f subiendo, 112 f de puerta con temblor hasta los 64 y `capsule_door_sfx`); temblor de las tablas del arcade (`stageDrillShake`, ±2 px cada 2 frames) con la cápsula pegada al fondo (`stageShakeNow`). Al abrirse vuelve la música del nivel.
- **Láseres** (kind 39/3A, electric column): espera de 8 tiempos (192…96), baja en 12 f, 48 f titilando (un frame sí y otro no), se va en 6; electrocuta (`playerElectroHit`). Gráfico nuevo rosa/blanco del arcade en PAL3 (`tools/gen_factory_laser.py`; antes blanco provisorio en PAL1).
- **Mousers** (kind 4E, cloaca y fábrica; no las ratas de la nave de Baxter): corren a 0,75 px/f apuntando cada 8 f un rato al azar (< 240 f) o hasta 62 px, se arriman de costado a 0,5 px/f, muerden a ≤ 48 px; si se acaba el rato se sientan 120 f; con la tortuga en el piso se alejan 32 f y esperan. Antes: 0,42 px/f derecho a la tortuga.
- **Granitor** (kind 1E): jugadas por pesos de la ROM (caminar / seguir / quedarse / saltar, duraciones 24-128), caminata apuntada en 16 direcciones cada 16 f a ~0,94 px/f (antes 0,58), ráfaga solo al terminar una jugada con una tortuga adelante a ≤ 140 px y 11 de lane (32/48/64/80 f, una llama cada 4, corta pasados 32 si pegó), culatazo con la chance por frame de la ROM, salto a 4 px/f con 40 f entre salto y temblor y **sin** daño al caer, se le puede pegar también disparando o golpeando. Se mantiene el anti-trabado.

### 09/11/2026 — Foot soldier del ABANICO (kind 07) en The Factory

El que la ROM llama "axe soldier" es en realidad el del **abanico**: `throw_axes` es el gesto con el que lanza **ondas** (kind 08, `axe_start`: 4 cuadros que giran). Nuevo tipo `ENEMY_TYPE_FOOT_SOLDIER_FAN` (8, PAL2):
- Hoja `foot_fan` (`tools/gen_foot_weapons_md.py fan`, desde `rip_arcade/foot_axe`): celda 72x72, pies (36,64), las mismas 9 filas que el fusil (reusa su código: caminar, golpeado, muerte, la IA del arcade de "a distancia").
- Ataque a distancia (`fanArcThrow`, 56 frames): una onda cada 16 frames, 3 en total (ROM `enemy_throw_axes`), a 4 px/f; atraviesa lo que toca y no se puede romper (`SHOT_FAN`, `foot_fan_fx` de `tools/gen_foot_fan_fx.py`). Cerca: patada alta (`fanArcKick`, `high_kick_axe` 8/6/6/6/8).
- The Factory: los registros x512-513 y x1201 (antes iban como el del martillo).

### 09/11/2026 — Skate (área 6): spawns de la ROM, explosiones en el aire y la camioneta del final

- **Oleadas** (`level6_1.c`, `area_6.json`): trigX = (x − 352) × 5/6 (el arcade avanza a 6 px/f, el port a 5). El área solo tiene helicópteros (kind 43: rosa = balas, violeta = misiles) y soldiers en patineta-cohete (kind 69: **cuchillo**, **fusil**, **abanico**; antes iban blancos de espada y martillos). Orden del arcade: rosas, cuchillos, rosas, abanicos+fusiles, violetas, cuchillos, fusiles+abanicos, pares violeta+rosa. Por rendimiento los helicópteros van solos (SP_WAIT entre tramos) y las cantidades están recortadas; el rosa se va a los 900 frames como en el arcade (antes se quedaba hasta morir).
- **Explosiones**: el helicóptero destruido explota en el aire, en el centro del cuerpo (antes en el piso). Las del helicóptero y las bombas de los violetas usan la **explosión grande de Baxter** (`fw_bomb_boom`, la de la autopista, 4 cuartos); si hay otra en curso o no entra en la VRAM, la chica.
- **Final**: la camioneta de las tortugas (`TURTLE_VAN.png` del garage, `tools/gen_skate_van.py`) como sprites (3 tiras de 80x144 + el panel de la puerta, PAL3; en el skate BG_A es la ruta), con la secuencia del garage: entra por la izquierda y frena, las tortugas se acomodan y saltan adentro, la puerta se cierra y arranca por la derecha; después SCENE_CUT_VAN (el choque). Se muestra solo lo que entra en el SAT; sin VRAM se saltea.
- **La curva del arcade**: ver la entrada siguiente (09/11, portada).

### 09/11/2026 — Skate: la CURVA del final, sacada de la ROM

- `tools/rip_arcade_layer.py`: renderiza las capas de fondo del arcade (K052109) como ya se ripeaban los sprites: `area_layers` (ROM 01E5A0) da mapa, bloques y ancho; bloques de 4x4 tiles (color + 16 códigos), filas del mapa de abajo hacia arriba; código del tile como `tmnt_tile_callback` de MAME con los bancos de `area_tile_banks` (00676E); paletas de `area_palettes` (lista 1 = capa A, 2 = capa B).
- La ruta del port es la misma del arcade (misma paleta), 16 px más arriba y con lámparas/rayas en x_port = x_arcade + 60 (mod 512). `tools/gen_skate_curve.py` toma la capa A del área 6 desde x 2564 hasta 3244 (la curva con la pared; abajo a la derecha queda transparente: se ve el cielo de BG_B), la pasa a la paleta del port y la pega al final de la ruta (`bg_skate_road.png`, 882 columnas: 797 de ruta + 85 de curva). `gen_level6_skate_cols.py` arma los bins desde ahí: 2245 tiles (+543), peor caso 429 celdas (bgSlots 448).
- `stage_bg.c`: `sbgSetWrapCols` (solo se repiten las primeras columnas) y `sbgCurveArm` (desde la próxima columna de mundo cuya columna de imagen esté en la fase de la curva, se dibuja el tramo final). `level6_1.c` la arma al cerrarse la puerta de la camioneta, como el arcade (la ruta sigue hasta la curva mientras la camioneta se va); 110 frames de espera para que se vea pasar.

### 09/11/2026 — Skate: fondo pisado y cuelgue a mitad del nivel; tablas y sombras rotas

- **Cuelgue** (la música seguía, el fondo lleno de pedazos de ruta): el scroll de la ruta es u16 y da la vuelta a los 65536 px (8192 columnas: ~2:36 a 7 px/f). Con las oleadas de la ROM el nivel ahora dura más que eso. Al dar la vuelta la ventana de columnas de `sbgUpdate` saltaba de la 8190 a la −1 y se soltaban y cargaban ~8000 columnas en un cuadro (cola de DMA y cache reventados). Ahora las columnas dibujadas se corren 8192 (el plano no cambia: 8192 es múltiplo de 64) y la imagen se corre lo mismo (`sbgWrapOff`). También la curva (`sbgCurveOn`). La capa lejana avanza por diferencias (`applyScroll`): `(u16)camX / 3` saltaba en la vuelta.
- **Tablas de los soldiers rotas** (restos naranjas a los pies): las bases de las tablas eran sprites "visibles" fuera de pantalla para que SGDK subiera sus tiles, con profundidad 0: quedaban al final del SAT y, con la pantalla llena, SGDK no las procesaba. Si `SPR_defragVRAM` las mudaba (más seguido desde la explosión grande, que pide 2 bloques de 64 tiles), la subida al lugar nuevo no llegaba y las copias mostraban lo que había en esa VRAM. Ahora van ocultas (no gastan SAT) y sus tiles se suben a mano cuando cambia el índice (como las bases del helicóptero).
- **Sombras del helicóptero**: un solo cuadro, SGDK no las vuelve a subir. `sprVramFits` cuenta las desfragmentaciones (`sprDefragCount`) y el skate vuelve a subir tablas y sombras 4 cuadros después de cada una (`staticHeal`), cuando ya pasó la subida de golpe de la mudanza.

### 09/11/2026 — Skate: nivel mas corto
El nivel se estiraba mas de 2:36 (mucho mas que los ~95 s de avance hasta la camioneta): las oleadas van encadenadas y cada helicoptero rosa vivo se quedaba 900 frames. Menos helicopteros por oleada (6+5+5+4 en vez de ~19+10) y el rosa se va a los 480 frames.

### 09/11/2026 — Dojo: el buraco nuevo de los foot soldiers
`BURACO FOOT SOLDIER DOJO_FINAL.png` (3 cuadros: grietas, rotura, hueco) reemplaza al hueco genérico: `tools/gen_dojo_hole.py` lo pasa a `dojo_hole.png` (3 celdas de 40x24, PAL0, centradas). `dojo_props.c`: 8 ticks por cuadro durante la excavación (24 en total, antes 12+12) y el hueco queda abierto con el último.

### 09/11/2026 — Skate: el final llega a un avance FIJO
Antes el final esperaba a que no quedara nadie vivo, y la duración dependía de cuánto se tardara en matar. Nuevo `StageLevel.forceEndX` (+ `levelDismiss`): al llegar el avance a ese valor se dejan de lanzar oleadas, se retiran los soldiers vivos y lo del nivel (helicópteros, balas, llamas) y se cuenta como terminado. Skate: `forceEndX` 26800 (~89 s a 5 px/f) y `bossFeetX` 27300 (antes 28400); arranca la camioneta ~90 s después de empezar el nivel, sin importar cuántos queden. Las oleadas que no llegaron a lanzarse se saltean.

### 09/11/2026 — Skate: +4 s, la camioneta choca en la curva, sin tema de nivel completo
- `forceEndX` 28000 y `bossFeetX` 28500 (+1200 de avance = 4 s más).
- Final: la camioneta ya no se va por la derecha mientras la curva viene después de un rato largo; se queda en su lugar (la ruta corre) y cuando la baranda de la curva toca su frente (`sbgCurveScreenX` + `VAN_CURVE_HIT_X`/`VAN_FRONT_X`) salta a la cutscene (4 cuadros después). Tope de 420 cuadros si la curva no se empalma.
- `StageLevel.noClearMusic`: el skate no toca el tema de nivel completo ni espera los segundos de fanfarria.

### 09/11/2026 — Dojo: el soldier que sale por la puerta se veía un cuadro abajo a la izquierda
Los soldiers de las puertas (`stageSpawnEnemyAt`, STAGE_FROM_BACK) se crean en `levelUpdate`, que corre después del bucle de soldiers: el sprite nuevo se dibujaba un cuadro en su posición cruda (x de mundo, sin la cámara) antes de su primer update. Se lo posiciona al crearlo, como ya se hacía con los de la caja de la camioneta (STAGE_FROM_TRUCK).

### 09/11/2026 — Cinemática del rescate de April: sprites nuevos del artista
Las dos hojas nuevas (`genesis/Arcade - Teenage Mutant Ninja Turtles.png` y `... 2.png`, paleta única de 15 colores del arcade) reemplazan el arte de las escenas A y B. `tools/gen_roof_assets.py` ahora las parte solo (la tira de muestras de arriba se ignora) y copia los índices tal cual, sin recuantizar:
- **Escena A** (`roof_climb`, `roof_climb_far`, `roof_splinter`, `roof_baloon`): las 4 apoyadas con sombra, las 4 en el aire, Splinter (2 poses) y los 2 globos. Miden lo mismo que las viejas (cajas idénticas), así que quedan en el mismo lugar y no cambia ningún arco ni posición. Raph y Don venían tocándose en la hoja y se separan por columna.
- **Escena B** (el zoom por sustitución de sprite): las 4 tortugas cayendo son el tamaño "cerca"; "lejos" (`roof_far`) es ese a 2/3 y "chico" (`roof_tiny`, punto de fuga) el lejos a 2/3, con una reducción que toma el color dominante de cada caja (el contorno pesa doble para no perder líneas). Cada uno centrado por su caja: el swap tiny → far → near no pega saltos. El Mike nuevo mide 108 de ancho, así que `roof_near` pasa de 104 a 112 (+15 tiles; pico de la escena B 351 de 384 reservados).
- Todo comparte ahora una sola paleta. Arte viejo: `old_assets_bak/` (hojas generadas) y `Assets/`.

### 09/11/2026 — Cinemática de April: Splinter levanta el bastón al terminar el "Fire!!"
Splinter en reposo casi no se veía (la pose cambiaba a los 10 cuadros, con el fundido de entrada todavía en curso: dura 20). Ahora "Fire!!" (globo + voz) entra en el cuadro 18 (antes 10; sale en el 43) y Splinter se queda quieto en su 1ª pose hasta que se apaga la voz (fire.wav, 0,52 s = ~16 cuadros): `T_SPL_RAISE` = 34, ahí pasa a la 2ª pose (bastón en alto). "Hang on, April" y la música no se tocan.

### 09/11/2026 — Cutscene Shredder/April (después de The Sewer): faltaba el primer plano (Bebop y Rocksteady)
Solo se veía el fondo, April y la boca de Rocksteady suelta abajo a la derecha (un sprite sobre nada). Causa: `cut_sewer_fg` (y `cut_sewer_bg`, `cut_splinter_bg`) iban comprimidas (FAST, 28/10) y `VDP_loadTileSet` de una imagen comprimida pide al heap un bloque contiguo de todos sus tiles (8,8 KB el primer plano); después de jugar el nivel el heap queda fragmentado, no lo hay y la carga falla SIN AVISAR (la misma regla del 22/10: las IMAGE grandes van sin comprimir). Las tres vuelven a NONE (+~15 KB de ROM; LITE ya no entraba en 4 MB). Mismo síntoma que `title_menu_bg` y `char_select_bg`.

### 09/11/2026 — Limpieza: hojas de sprites sin uso a `res/sprites/_descartados/`
Auditoría de todos los PNG de `res/` contra los `.res`, `src/` y `tools/`. Movidas (git mv equivalente) las hojas que nadie lee:
- `orig/*_antes_arcade.png` de los foot soldiers (9: boomerang amarillo, gun, gun_fx, hammer, knife, white, spear, spear_fx, knife_proj) → `_descartados/orig/`. Eran las versiones previas al rip del arcade.
- `hit_buttons.png` → `_descartados/`. El `SPRITE hit_buttons` de chars.res no se usaba en `src/` (queda comentado).
- `players/slash_new_13x13.png` → `_descartados/players/`. El `SPRITE slash_player` tampoco se usaba (queda comentado; `tools/gen_slash_sheet.py` la regenera si vuelve a hacer falta).
Se dejaron en su lugar las hojas que son entrada o respaldo de un generador: `orig/` restante (baxter, purple, whip, taladro, traag), `players/orig/`, `don_anim_13x13.png` (lo lee gen_intro_assets.py), `rip_arcade/`, las secuencias de cutscenes y los `*_opt.png` que reescriben las herramientas.

### 09/11/2026 — Foot soldier blanco (espada): muerte de 6 cuadros y fila nueva "contra la pared"
Gustavo dibujó en `foot_soldier_white_mega.png` dos cosas: la explosión de la fila 9 pasó de 4 a 6 cuadros (dos explosiones más, el aro punteado quedó al final) y una fila NUEVA, la 12, de 2 cuadros (de cabeza y con chispas) para cuando el blanco sale despedido y pega contra el borde de la pantalla o una pared. Hoja: 1216x1152 -> 1216x1248 (13 filas).
- `tools/sync_white_wall_rows.py`: pasa esas dos filas a la hoja del ARCADE (`foot_soldier_white_gen.png`, que seguía con 12 filas; sin la fila 12 el `SPR_setAnim` del MEGA y del ARCADE no coincidían) deshaciendo el recoloreo del MEGA (12->11, 13->12, 14->13, exacto porque el 14 no se usaba), y limpia 12 píxeles sueltos de la celda 4 de la fila 10 (patada). OJO: NO volver a correr `gen_foot_mega_recolor.py` ni `gen_foot_white.py` sobre estas hojas: pisarían lo dibujado a mano (el recoloreo cambiaría ~860 px de esas dos filas).
- `enemy.h`: `WHITE_ANIM_WALL` = 12; `WHITE_EXPLODE_TIME` 32 -> 48 (6 x 8); el cuchillo, que comparte la constante, pasa a `KNIFE_EXPLODE_TIME` = 32 (su hoja no cambió). `ENEMY_LEDGE_ANIM_WHITE` sigue en 11.
- `enemy.c`: `enemyWallAnim()` / `enemyWallSlideStart()` reemplazan los tres `if (ORANGE || FOOT_SOLDIER)` de `deathFlyStep`; el blanco pegado a la pared alterna sus 2 cuadros (chispas) y al bajar por la pared se queda en el 1º, quieto.
- rescomp lee las dos hojas sin errores (ROM +~3 KB). No probado en emulador.

### 09/11/2026 — Foot soldier morado: cae boca abajo y explota sin darse vuelta
Cuando el morado salía despedido, pegaba contra la pared y bajaba deslizándose, al llegar al piso volvía a la fila de muerte (boca ARRIBA) para explotar: quedaba raro. Gustavo agregó a la fila 23 (`ENEMY_ANIM_WALL_SLIDE`, que ya tenía 3 cuadros) la explosión boca abajo: ahora son 9 cuadros: 0-1 baja por la pared, 2 tirado boca abajo con chispa, 3-8 la explosión (aro punteado al final).
- `enemy.c`: el cuadro 0 de la bajada pasa al 1 a los `ENEMY_WALL_SLIDE_HOLD` (4) ticks y se queda ahí (antes la fila se animaba sola; con 9 cuadros habría empezado a explotar en pleno deslizamiento). Al tocar el piso, `deathFaceDown` hace que `deathFlyFinish` siga en la misma fila desde el cuadro 2 y que la muerte dure `ENEMY_FACEDOWN_EXPLODE_TIME` (32 = 7 x 4 + 4). Sin la pausa de "tirado" de 25 ticks: el cuadro 2 ya trae la chispa de la explosión.
- La muerte que no toca la pared sigue igual (cae boca arriba, fila 5).
- No probado en emulador.

### 09/11/2026 — Foot del MARTILLO y de la LANZA: salto del escalon, pared y caida boca abajo (copiados del purple)
Gustavo pidio que los dos tengan lo mismo que el morado: contra la pared, caida boca abajo con explosion y el salto con el que sube las plataformas. `tools/foot_weapons_purple_rows.py` copia de `foot_soldier_purple_13x13.png` las filas 18 (salto, 4 cuadros), 22 (pared, 2) y 23 (baja por la pared 0-1 + boca abajo y explosion 2-8, 9 cuadros) a las hojas nuevas: martillo (arcade: `foot_hammer_gen.png`, con el traje pasado a naranja; mega: `foot_hammer_mega.png`, tal cual) filas 7, 8, 9; lanza (`foot_spear_gen.png`) filas 8, 9, 10. Sin armas (en el arcade las sueltan al morir).
- OJO, de paso se arreglo un bug: `ENEMY_LEDGE_ANIM_HAMMER/SPEAR` (6 y 7) apuntaban, desde que las hojas se rehicieron con el arcade (08/11), a la fila de "golpeado encorvado", asi que el martillo y la lanza saltaban el escalon con esos cuadros. Ahora son 7 y 8 (el salto de verdad). Lo mismo le pasa al blanco: su fila 11 es `flinch_reel_sword`, no un salto (`ENEMY_LEDGE_ANIM_WHITE`; arreglado en la entrada siguiente).
- Los cuadros del purple llegan 90 px sobre los pies y no entraban en las celdas (martillo 96 de alto con pies en 88, lanza 72 con pies en 64): las dos pasan a 104 con los pies en 96. `enemies.res` (14 13 y 18 13), `ENEMY_SPRITE_H_*` (104) y `ENEMY_FOOT_OFFSET_*` (96). Las filas viejas se conservan (corridas hacia abajo, comprobado pixel a pixel). ROM +~24 KB.
- `enemy.c`: `enemyWallAnim()` suma martillo y lanza; `enemyFaceDownAnim()` (morado, martillo, lanza) reemplaza al `if (FOOT_SOLDIER)` de ayer. Martillo y lanza llevan los cuadros a mano (4 ticks, `FW_DEATH_TICKS`): al caer boca abajo la muerte dura `FW_FACEDOWN_TIME` (28 = 7 x 4) y el cuadro sale de los ticks transcurridos, desde el 2. `deathFaceDown` se limpia en cada muerte.
- `gen_foot_ledge_jump.py`: sacados 'hammer' y 'spear' de TYPES. Si se regeneran las hojas con `gen_foot_weapons_md.py`, correr `foot_weapons_purple_rows.py` DESPUES.
- rescomp lee las tres hojas sin errores. No probado en emulador.

### 09/11/2026 — Foot soldier blanco (espada): caida boca abajo con explosion y salto del escalon
Gustavo sumó a `foot_soldier_white_mega.png` (ahora 15 filas, 1216x1440): fila 13 = baja por la pared (0-1) + boca abajo y explosion (2-7, 6 cuadros; la hoja tiene 8 columnas asi que no entra el aro final de 9) y fila 14 = salto del escalon, de 3 cuadros (agachado, en el aire, agachado).
- `tools/sync_white_wall_rows.py` pasa 9, 12, 13 y 14 a la hoja del ARCADE (deshaciendo el recoloreo). Gustavo tambien agrego pixeles blancos sueltos de retoque en las filas 0-8, 10 y 11 de la MEGA (~700 px): NO se pasaron a la del arcade (no se si son solo del mega); si hay que pasarlos, avisar.
- `enemy.h`: `WHITE_ANIM_WALL_SLIDE` 13, `WHITE_FACEDOWN_TIME` 48 (6 x 8), `ENEMY_LEDGE_ANIM_WHITE` 11 -> 14 (la 11 es un golpeado, no un salto: el bug que se vio con el martillo y la lanza). `enemy.c`: `enemyFaceDownAnim()` suma al blanco, y se saco su caso viejo de bajada quieta.
- `stage_level.c` (`ledgeJumpStep`): las filas de salto de 3 cuadros se mapean parado/inicio -> 1o, vuelo -> 2o, aterrizaje -> 3o (el purple, el martillo y la lanza traen 4).
- rescomp lee las dos hojas sin errores. No probado en emulador.

### 09/11/2026 — Foot soldier blanco: los retoques de la hoja MEGA pasan tambien a la del ARCADE
Los ~700 px blancos que Gustavo agrego a mano en las filas 0-8, 10 y 11 de `foot_soldier_white_mega.png` se llevaron a `foot_soldier_white_gen.png` (mismo camino inverso del recoloreo: `tools/sync_white_wall_rows.py` ahora sincroniza TODAS las filas, mega -> arcade). Filas tocadas en el arcade: 0, 1, 2, 4, 6, 7, 8 y 11 (19 a 126 px cada una, todos pixeles transparentes o de borde que pasan a blanco). La hoja mega es la que se edita a mano: no correr `gen_foot_mega_recolor.py` ni `gen_foot_white.py`.

### 09/11/2026 — Cuchillo, amarillo, fusil, abanico y naranja: salto del escalon, pared y caida boca abajo (adaptados del purple)
Mismo procedimiento que el martillo y la lanza, en la gama de cada uno (`tools/foot_weapons_purple_rows.py`, ahora con una tabla por hoja):
- Cuchillo (arcade y mega): filas 10 (salto), 11 (pared), 12 (baja + boca abajo + explosion). Colores con el mismo mapeo que uso Gustavo al pasar el purple al blanco de espada (comparado pixel a pixel); la mega, con el recoloreo `whites` sobre las filas nuevas. Celda 80x80 -> 96x104, pies en (48, 96).
- Amarillo (`Foot_Soldier_Yellow_boomerang.png`): filas 15, 16, 17; traje 1,2,3 -> 8,7,6. Celda 96x96 -> 96x104.
- Fusil (`foot_gun_gen.png`) y abanico (`foot_fan_gen.png`): filas 9, 10, 11 (los dos comparten filas, `FAN_ANIM_*` = `GUN_ANIM_*`); traje naranja (10,9,7). Fusil 144x72 -> 144x104; abanico 72x72 -> 96x104 (los cuadros del purple llegan 47 px a cada lado de los pies). Las dos hojas pasan de 8 a 9 columnas (la caida boca abajo lleva 9 cuadros).
- Naranja: ya tenia pared (fila 16) y bajada (17), pero explotaba boca arriba. Fila nueva 18 = sus 2 cuadros de bajada + los 7 de la explosion boca abajo del purple en naranja (`ORANGE_ANIM_FACEDOWN`).
- `enemy.h`: celdas y pies nuevos (cuchillo 96x104, abanico 96x104, yellow y fusil alto 104; pies siempre en 96), `*_ANIM_WALL` / `*_ANIM_WALL_SLIDE` y `*_FACEDOWN_TIME` por tipo (8 x los ticks por cuadro de cada hoja: cuchillo 40, yellow y fusil/abanico 48, naranja 32). `ENEMY_LEDGE_ANIM_KNIFE/YELLOW/GUN` pasan a 10/15/9: apuntaban a filas de golpeado (el mismo bug del blanco, el martillo y la lanza). `enemies.res`: 12 13 (cuchillo, abanico), 12 13 (yellow), 18 13 (fusil).
- `enemy.c`: `enemyWallAnim()`, `enemyFaceDownAnim()` y `enemyFaceDownTime()` cubren los 9 tipos con pared; el codigo viejo de la bajada del naranja quedo sin uso.
- `gen_foot_ledge_jump.py`: TYPES solo conserva purple y naranja. Si se regeneran las hojas con `gen_foot_weapons_md.py` / `gen_foot_orange_md.py`, correr `foot_weapons_purple_rows.py` DESPUES.
- ROM +~37 KB (rescomp). Aviso para probar: los cuadros del purple son mas grandes que los del fusil/abanico/cuchillo, asi que esos sprites piden mas tiles de VRAM por instancia (`maxNumTile`). No probado en emulador.
- Aparte: en la fila 13 del blanco de espada (hoja mega) las celdas 4, 5 y 6 tienen dibujo que cruza el borde de la celda de 152 px (se ve cortado en juego): ver mensaje a Gustavo.

## 09/11 — Alineado de los cuadros del blanco de espada (filas 12, 13 y 14)
- Los cuadros que Gustavo puso a mano en `foot_soldier_white_mega.png` (fila 12 pared, 13 baja + explosion boca abajo, 14 salto del escalon) estaban colocados a ojo: en la fila 13 los cuadros 4 y 5 cruzaban el borde de su celda de 152 px y los cuerpos tumbados quedaban ~7 px por encima del piso de las demas filas del blanco.
- Nuevo `tools/align_white_rows.py`: toma cada cuadro (con sus colores, sin recolorear nada) y lo lleva a la misma posicion respecto de los pies que tiene en el purple (pies del blanco (76, 88) vs (52, 96) del purple => dx +24, dy -8). Cuadro del aire del salto (90 px de alto): no entra con los pies en 88, queda con el borde superior en y=0. Verifica que la cantidad de pixeles no cambie. Idempotente.
- Despues se sincronizo mega -> arcade con `tools/sync_white_wall_rows.py` (mismos pixeles en ambas hojas).
- Resultado: todos los cuadros dentro de su celda; los tumbados apoyan en y=92-93 (como las demas filas, ground +4/+5 sobre los pies). Tamano de las hojas sin cambios (no toca `enemies.res` ni `enemy.h`).
- No volver a correr `gen_foot_mega_recolor.py` ni `gen_foot_white.py` (pisarian el dibujo a mano).

## 09/11 — Salto de altura variable (como el arcade)
- Del estudio del control del arcade (port a PC `tmnt-port-1.0.5`, `turtle_jump_rise`): la subida recta de 5 px/f dura hasta 16 frames SOLO mientras se mantiene apretado el boton de salto; si se suelta, la gravedad arranca en ese frame. Nosotros subiamos siempre la altura completa.
- `res/player.c` (`STATE_JUMPING`, control arcade): nuevo `p->jumpCut` (player.h). Mientras `jumpT < PLAYER_AJ_RISE_F` y el salto (logico `BUTTON_C`, ya remapeado por `playerRemapJoy`) no esta apretado, `jumpCut = 1` y la gravedad (`PLAYER_AJ_GRAV_Q`) empieza ya. Se pone a 0 al saltar y al aterrizar. No aplica a Slash.
- Resultado simulado con el integrador (contra la rutina del arcade, mismos valores +-1 px): manteniendo ~118 px y 62 frames en el aire (igual que antes); un toque ~53 px y 36 frames; soltando a mitad, 60-100 px.
- Animacion: en un salto corto, justo antes de tocar el piso va la ultima pose (aterrizaje), porque el aterrizaje llega antes de recorrer las poses.
- No se toco el golpe en el aire (fisica/alturas): el codigo del arcade lo trata distinto de lo que medimos en video; se mide antes de cambiarlo. Pendiente tambien `PLAYER_DIAG_Y_Q` 336 -> 352 (diagonal del arcade).
- Sin probar en emulador (solo chequeo de sintaxis).

## 09/11 — Golpe en el aire como el arcade (MEDIDO)
- Medido corriendo el codigo decompilado del arcade (port a PC `tmnt-port-1.0.5`) en headless, frame a frame: `tools/arcade_trace/` (README con como armarlo; 1500 frames = 0,3 s). Salto mantenido 117,5 px / 62 frames (= el nuestro); un toque de 2 frames 57,5 px (ya hecho en el commit anterior).
- Golpe en el aire en el arcade (jump + ataque a distintas alturas, con y sin direccion/lane):
  - lo elige la **ALTURA** al apretar, no la direccion: < 56 px (Raph < 32) "baja": sube ~28 px mas y avanza 2,5 px/f; 56-95 px "media": casi no sube y avanza 4 px/f; >= 96 px "alta" (el giro): casi no sube y avanza 2 px/f. La direccion solo da el lado al que mira (apretando izquierda sale 116/68/90 px hacia la izquierda, igual que a la derecha).
  - Vertical: reinicia la velocidad (aunque venga cayendo): la baja re-impulsa (~3,75 px/f), las otras ~1 px/f; el cuerpo se hunde 4 px en el frame del golpe; despues cae con 0,25 px/f2 sin tope practico (llega a 7-8 px/f). Nosotros frenabamos en seco y caiamos con 0,3125 y tope 7: el golpe nuestro aterrizaba ~6 frames antes.
  - La X y la LANE quedan bloqueadas durante el golpe (dy = 0 con arriba/abajo apretados). Nosotros dejabamos mover la lane.
- `res/player.c` (STATE_JUMPING, control arcade) + constantes `PLAYER_AJ_KICK_*` en `player.h`: tipo por altura previa al movimiento del frame (`zBefore`, como el arcade); `kickVxQ` (Q4) con acumulador en `kickCarry`; gravedad propia `PLAYER_AJ_KICK_GRAV_Q` 64 (tope 8); `walkStep` ya no corre durante el golpe. `PLAYER_AJ_SPIN_MIN_Z` 100 -> 96 (el umbral del arcade; el giro sale con o sin direccion).
- Simulado el integrador contra 14 pulsaciones medidas (alturas 15-117 px, subiendo, arriba y bajando): maxima altura, frames en el aire y avance dentro de +-2 px / +-2 frames (`tools/arcade_trace/ksim3.py`).
- Sin probar en emulador (solo sintaxis).

## 09/11 - Muerte boca abajo tambien para el que se lanza con la llave (purple, blanco y demas con fila de pared)
- Bug: `thrownStep` (enemigo lanzado con el agarre, `thrown == 2`) nunca ponia `deathFaceDown` ni miraba la pared: siempre caia y explotaba boca arriba. Solo el que moria de un golpe (`deathFlyStep`) tenia la version boca abajo.
- `src/enemy.c`: al soltarlo se calcula `flyWall` (en pantalla => puede pegar contra el borde). En vuelo, si toca el borde de la pantalla (o la pared del nivel) pasa a `thrown = 4` (pegado -> baja por la pared -> boca abajo, los mismos estados de `deathFlyStep`). Si cae al piso sin tocar pared y el tipo tiene fila boca abajo (`enemyFaceDownAnim >= 0`), marca `deathFaceDown` y llama a `deathFlyFinish` (explosion boca abajo desde el cuadro 2). Los tipos sin esa fila siguen como antes.
- Sin probar en emulador (solo sintaxis, 0 errores).

## 10/11 - Arreglo de compilacion: slash_player y hit_buttons restaurados
- El commit b317e46 (9/11) comento `slash_player` y `hit_buttons` en `res/chars.res` y movio sus PNG a `_descartados` diciendo "sin uso en src". Era un error: `res/player.c` los usa (PLAYER_CHAR_SLASH, `playerSheetPalette`, `hitButtonsUpdate`) y la compilacion fallaba con "'slash_player' undeclared" / "'hit_buttons' undeclared".
- Restauradas las dos lineas SPRITE y movidas las hojas de vuelta a `res/sprites/hit_buttons.png` y `res/sprites/players/slash_new_13x13.png`.
- Verificado: compilador m68k (gcc 11, `-m68000`, flags de SGDK) sobre todos los `src/*.c` y `res/*.c`: 0 errores; rescomp 3.95 procesa `chars.res`. No se enlazo ni se genero la ROM desde aca (el toolchain de SGDK en la PC es de Windows).

## 10/11 - Dojo: canas del piso en el tramo marcado, lanceros y puerta del jefe (3 soldiers)
Pedido de Gustavo (captura con 5 lineas rojas en el fondo): reactivar las canas "de otra manera y solo en esa seccion", lanceros durante el tramo y, con el jefe, una puerta que se abre una vez y suelta 3 soldiers.
- Captura ubicada en el fondo por comparacion pixel a pixel: x0 = 914 de DOJO_FINAL.png (462 px de ancho, termina antes de la puerta del tigre 0). Las 15 canas se midieron sobre la captura: 5 lineas diagonales con 3 canas cada una (adelante / medio / atras); centro = 917 + primera columna visible, pies = tope + 64.
- Arte: tools/gen_dojo_cane.py (nuevo) saca `dojo_cane` (8x72, 6 cuadros: 0 agujerito, 1..5 subiendo) de la misma hoja del artista; UNA caña por sprite (antes `dojo_bamboo` eran 4 pegadas). `res/level_dojo.res/.h`: `dojo_cane` reemplaza a `dojo_bamboo` (rescomp OK: 9 tiles el cuadro mas grande). OJO: no corre gen_dojo_props.py para esto (pisaria dojo_hole.png).
- `src/dojo_props.c` (seccion CAÑAS, reemplaza a BAMBU): 5 lineas x 3 canas en el tramo x 914..1376 (CANE_X0/X1). Las 3 canas de una linea comparten etapa y cuadro: aviso (agujerito 40 f) -> suben (10 f) -> arriba (45 f) -> bajan (10 f) -> descanso (70 f) = ciclo de 175 f. Cada linea arranca con un atraso distinto (`caneDelay` = 0/105/35/140/70, desordenado a proposito), asi nunca salen dos lineas a la vez. Al subir (primeros 3 cuadros) la tortuga parada encima y en el piso recibe 1 barra y cae (como el bambu viejo). Solo corre mientras la camara toca el tramo; al salir se apaga todo y al volver empieza de cero con aviso. Los sprites existen solo de aviso a bajada y solo cerca de la pantalla.
- Lanceros: `level_dojo.c` suma 2 oleadas de FOOT_SOLDIER_SPEAR antes del tigre de la puerta 0: A (2: uno por cada lado; trigX 940, camara clavada en 950) y B (3; trigX 1060, camara en 1080). Las oleadas disparan en orden de trigX y clavan la camara hasta limpiarlas.
- Jefe: `dojoPropsBoss(TRUE)` abre UNA vez la puerta que se vea entera (la de x 2182) y salen 3 morados; ya no hay puerta cada 20 s y la puerta no se reabre (al cerrar queda DS_DONE). Con el jefe muriendo (`shogunIsDying`) no sale nadie mas (`dojoPropsBoss(FALSE)` pone dLeft = 0) y `bossKillFoot` hace explotar (damageEnemy + sfxBoom) a todo soldier vivo; los que todavia estan saliendo (SPAWNING) caen el frame siguiente. El nivel termina recien cuando el Shogun ya se fue (`shogunIsFinished`) y no queda ningun soldier en juego (tope de 10 s por si alguno se traba). Se sacaron los dos `dojoPropsBoss(TRUE)` duplicados.
- Chequeo: gcc m68k (-m68000, flags de SGDK) sobre todos los .c: 0 errores. NO probado en emulador (ni la ROM generada).
- A ajustar de vista: CANE_WAIT_T / WARN_T / UP_T / caneDelay (ritmo), CANE_HALF_W / HALF_D (zona de golpe), CANE_WAVE_A/B_X/LOCK y la cantidad de lanceros (2 y 3), y si con lanceros + 15 canas alcanza la VRAM (si no entra una caña no se dibuja ni pega; se reintenta).

## 10/11 - Technodrome: rayo del pod, tubos de spray como el arcade y musica a 90
Pedido de Gustavo (captura con el pod de la pared marcado): rayo con `bolt_gen.png` desde ese punto, subir el volumen de la musica del nivel de 80 a 90 y replicar los tubos de spray congelante tal como los aplica el arcade.
- Musica: `VOL_MUSIC` 80 -> 90 en `src/level8_1.c` (tambien lo usan Traag y el clear, que comparten la constante).
- Tubos (`src/techno_tubes.c/.h`, reescritos). Arcade (objeto 0x2F, `scenery.c` + datos de la ROM): 5 FILAS de boquillas en x 1080..1336 cada 64 px (en el port, centros de los triangulos 1082,1146,1210,1274,1338), cada una con 5 lanes escondidas (parametro 0/2: 24,48,72,96,120; parametro 1: 12,36,60,84,108 desde el borde de abajo del piso; parametros por fila 1,2,1,0,0). Una tortuga a < 64 px a la IZQUIERDA de la fila y en la lane de una boquilla (+-8) y sin estar en reaccion de golpe la hace salir (una por fila). Sube 21 cuadros, a los 31 tira UN chorro de 60 cuadros SIEMPRE hacia la izquierda (72 px, lane +-8, alto ~70: un saltito no lo esquiva), a los 91 se hunde en 21 y la fila puede volver a disparar. Solo se rompe entre los cuadros 21 y 91; si la rompen, esa fila no vuelve. Congela y saca 2 barras como antes. Ya no hay spawn al azar, ni zona, ni 2 rafagas ni direccion al azar. Siguen sin dispararse con soldiers vivos (PAL2 = hielo).
- Rayo (`src/techno_bolt.c/.h` nuevos, `techno_bolt` en `res/level8_1_far.res/.h`): del pod de la pared (x 1392, debajo de la llama, y 92) cae a lo largo del piso. Arcade (objeto 0x30, el de x=1382): espera al azar de la tabla `electric_beam_waits` (80,70,60,50,50,40,30,20 cuadros), prendido 60 cuadros, caja de +-12 px que crece a lo largo de la profundidad (24, 58, 154, 188). Electrocuta con `playerElectroHit` (2 barras, una vez por rayo y tortuga; saltando alto se pasa). Titila cada 2 cuadros; solo corre con el pod en pantalla. Dos sprites (el de abajo en vflip empalma) para cubrir hasta el borde del piso.
- Arte: `tools/gen_techno_bolt.py` pasa `res/sprites/bolt_gen.png` (antes krang_bolt_gen.png, renombrado por Gustavo) a los indices de PAL3 (violeta/azul/gris claro/blanco): `res/images/lvl_8_techno/techno_bolt.png`.
- Nota: el arcade tiene otro rayo igual en x=550 (no se agrego, porque no lo pediste).
- Chequeo: gcc m68k (-m68000, flags de SGDK): 0 errores ni warnings en techno_tubes.c, techno_bolt.c y level8_1.c; rescomp procesa `level8_1_far.res`. NO probado en emulador. A ajustar de vista: TB_TOP_Y/TB_X (posicion), TB_HIT_DX, TT_DMG/TB_DMG, y TT_TRIG_DIST/TT_REACH_*.

## 10/11 - Dojo: entrada cayendo, tigre espera a los soldiers, cabeza del jefe en 8 y oleadas de la puerta cada 8 s
Pedido de Gustavo (capturas con el 8 dibujado y las X de los huecos, estas ultimas quedan para el proximo pedido).
- Entrada: `level_dojo.c` define `introStep` (devuelve FALSE de una) para usar la entrada cayendo de `stage_level.c`; campo nuevo `StageLevel.dropStraight` (`stage_level.h/.c`): con TRUE la caida es derecha desde arriba (altura STAGE_DROP_Z, escalonada en 2P), sin arrancar 40 px a la izquierda ni derivar. Las tortugas arrancan escondidas hasta terminar el fundido.
- Tigre (`dojo_tiger.c`): `dojoTigerStart` devuelve FALSE mientras quede cualquier foot soldier vivo (el nivel lo reintenta cada cuadro, la camara ya esta clavada); antes se armaba con soldiers en pantalla, sin VRAM para la silueta, y la puerta/tigre cambiaban de cuadro esperando. Ademas la silueta reintenta crearse durante el destello.
- Cabeza del jefe (`shogun.c/.h`): el recorrido pasa de elipse a un 8 horizontal (lemniscata de Gerono: x = cos a, y = sin 2a; la lane sube/baja +-35 y la altura al reves +-18 para que se vea de ~107 px de alto como el dibujo). Arranca por el cruce del centro. Hace SHOGUN_ORBIT_LOOPS = 4 vueltas completas (1024 cuadros) y, si el jefe sigue vivo, pasa a HEAD_RETURN: vuelve al cuello siguiendo al cuerpo (lastima igual en el camino), y cuando el cuerpo esta caminando (no atacando) se pega: cura SHOGUN_HEAL_PCT = 30 % de la vida maxima, arranca de nuevo la cuenta de ~15 s y se vuelve a separar. Si el jefe muere con la cabeza afuera (orbita o volviendo) cae como antes.
- Puerta del jefe (`dojo_props.c`): ya no es una sola vez. Cada DOOR_BOSS_SECS = 8 s de pelea sale otra oleada de 3 morados por una puerta visible (va rotando), pero solo si las puertas estan cerradas y no queda ningun soldier vivo: la oleada nunca se pisa; pasados los 8 s espera a que mueran y sale en cuanto mueren. La primera sale al empezar. Si el jefe muere los que quedan explotan (sin cambios).
- Chequeo: gcc m68k (-m68000, flags de SGDK): 0 errores y sin warnings nuevos en shogun.c, dojo_props.c, dojo_tiger.c, level_dojo.c, stage_level.c (y level7_1.c / level_snow.c, que usan StageLevel). NO probado en emulador. A ajustar de vista: SHOGUN_ORBIT_STEP/LOOPS/DZ/MARGIN, SHOGUN_HEAL_PCT, DOOR_BOSS_SECS.

## 10/11 - Dojo: 7 huecos nuevos de los que salen soldiers (las X de Gustavo)
- Las 3 capturas con X amarillas se ubicaron en el fondo por comparacion con `bg_dojo_md.png` (reescalando la captura a 320x224; camara x = 1727, 635 y 1440) y los centros de las X se pasaron a mundo (x = camara + px/4,94; y = py/5,44). Chequeo: los huecos viejos de las capturas (860/175 y 1780/180) caen exactamente en sus lugares con ese calculo.
- `dojo_props.c`: `HOLE_N` 5 -> 12. Nuevos (x/y/trigX): 724/202/564, 748/166/588, 1646/181/1486, 1695/200/1535, 1704/160/1544, 1843/159/1683, 1962/202/1802 (trigX = x - 160 como los de antes). Mismo comportamiento: al pasar el lider por trigX se abre el hueco, sale un morado y queda abierto (la tortuga que lo pisa caminando se cae).
- La salida de la tortuga que se cae tiene tope en el borde del piso (`LVLDOJO_WALK_Y_MAX` 216): los huecos de y 200/202 la dejarian fuera del piso con HOLE_OUT_DY = 22.
- Chequeo: gcc m68k, 0 errores y sin warnings nuevos. NO probado en emulador. A ajustar de vista: los trigX (los de 1646/1695/1704 saltan casi juntos: salen 3 morados a la vez) y la cantidad de huecos por tramo.

## 10/11 - Technodrome: barras laser mas a la derecha y final entrando por la puerta
- `techno_lasers.h`: `TL_X0` 4586 -> 4593 (las 3 barras 7 px a la derecha; la zona de descarga se mueve con ellas). Comparadas con la captura del arcade (`arcade_laser_0.png`, pantalla del port = arcade + (10,-17)) la posicion ya coincidia, pero en la captura del port quedaban a la izquierda del hueco; el corrimiento es a ojo.
- `level8_1.c`: apenas Traag empieza a morir las barras desaparecen (`tlEnd`, y no se crean si todavia no habian salido). Cuando Traag termina de irse (`traagIsGone`) las tortugas pasan a caminar solas (`playerCutsceneWalkTo`, sin leer input) a la boca de la puerta (L8_END_X/Y = 4592/2738, donde aparece Traag), siguen hacia adentro del hueco (L8_END_IN_X/Y = 4616/2724) y se esconden; la 2da camina un poco mas atras. Cuando entraron todas (o pasado el tope L8_END_MAX_T) termina el nivel por el mismo camino de siempre (jingle de nivel completo y siguiente escena).
- Chequeo: gcc m68k, 0 errores y sin warnings en level8_1.c y techno_lasers.c. NO probado en emulador. A ajustar de vista: TL_X0 (corrimiento) y L8_END_* (punto de entrada).

## 10/11 - Raph: la patada baja en salto ahora se activa
- `player.h`: `PLAYER_AJ_KICK_LOW_Z_RAPH` 32 -> 56 (igual que las otras tortugas). El 32 salia de `turtle_jump` del arcade (kind 3, `attack_height = 0x20`), pero en el port la ventana quedaba en ~5 cuadros tras el despegue (POP 11 + subida 5 px/f), asi que casi siempre salia la patada media. Ahora con Raph: < 56 px = baja, 56..95 = media, >= 96 = alta.
- Chequeo: gcc m68k de player.c. NO probado en emulador. Si se quiere volver a lo del arcade, basta con poner 32 de nuevo.

## 10/11 - Technodrome: laseres un poco mas abajo y Traag recibe patadas en salto
- `techno_lasers.h`: `TL_TOP0` 2624 -> 2628 (las 3 barras 4 px mas abajo; la lane de descarga baja con ellas).
- `traag.c/.h`: contra Traag la patada en salto casi nunca conectaba (en el piso si). Dos causas: la lane se pedia alineada a +-5/+7 igual que en el piso, y el cuerpo (90 px) quedaba corto para la patada vista desde el aire. Ahora, si la tortuga esta pateando en el aire, la lane admite -14/+16 (`TRAAG_AIR_DY_UP/DOWN`) y el cuerpo cuenta como 124 px (`TRAAG_AIR_BODY_H`). En el piso queda igual. Sigue pegando una sola vez por salto (`bossKickSpent`).
- Chequeo: cambios triviales (constantes y un condicional); NO compilado aca ni probado en emulador. A ajustar de vista si ahora pega de mas.

## 10/11 - Skate: tortugas 3 px mas abajo y la muerta apoyada en la tabla
- `level6_1.c`: `LVL61_PLAYER_DROP` 3 -> `.skatePlayerDrop` (campo nuevo en `stage_level.h`); `stage_level.c` carga `playerSkateLift = skateLift - skatePlayerDrop` (5 -> 2). La tabla sigue donde estaba (usa `LVL61_SKATE_LIFT`) y los soldiers tambien: solo bajan las tortugas.
- `player.c/.h`: en patineta, con la tortuga en `STATE_KO` ya en el piso (`jumpZ == 0`, o sea tirada, no volando), `playerDrawZ` resta `PLAYER_SKATE_KO_DROP` (6 px): antes quedaba con el cuerpo flotando arriba de la tabla.
- Chequeo: NO compilado aca ni probado en emulador. A ajustar de vista: `LVL61_PLAYER_DROP` y `PLAYER_SKATE_KO_DROP`.

## 10/11 - Technodrome: fondo retocado (lanzador del rayo)
- El usuario rehizo a mano el dibujo del lanzador del rayo en `Claude outputs/techno_bg_completo.png` (render del mapa entero). Nuevo `tools/apply_techno_bg_edit.py`: compara ese PNG contra techno_tiles/map celda por celda (8x8), cuantiza lo cambiado a `techno_pal.png` y agrega los tiles nuevos; despues corre `pack_techno_map.py`. Resultado: 11 celdas cambiadas, 7 tiles nuevos (2445 -> 2452), 0 pixeles fuera de paleta; bloques de la ROM +128 bytes (201 unicos). Verificado que el mapa por bloques coincide con techno_map.bin.
- OJO: `gen_level8_1.py` regenera techno_map/tiles desde las capturas del arcade y pisaria este retoque; si se vuelve a correr hay que volver a pasar apply_techno_bg_edit.py.
- NO probado en emulador (hace falta recompilar: cambiaron techno_tiles/blocks/bidx).

## 10/11 - Technodrome: la punta del rayo (techno_bolt_init)
- Nuevo sprite `techno_bolt_init` (2 cuadros 16x16, PAL3): la punta del rayo, que va justo arriba de `techno_bolt` con el mismo cuadro (0/1) para que el comienzo no se vea cortado. El PNG que paso el usuario era RGBA (no indexado): `tools/gen_techno_bolt.py` ahora lo convierte (fuente guardada en `res/sprites/bolt_init_gen.png`) a un PNG indexado con la paleta de PAL3 (violeta->1, azul->4, blanco->11, gris claro->12, transparente->0) -> `res/images/lvl_8_techno/techno_bolt_init.png`.
- `level8_1_far.res`: `SPRITE techno_bolt_init ... 2 2`. `techno_bolt.c`: tercer sprite `sprI` en (TB_X, TB_TOP_Y - 16), mismo cuadro y profundidad; se crea y libera junto con el rayo. No cambia la caja de dano.
- NO compilado ni probado en emulador (hay que recompilar: recurso nuevo). Quedan sin usar `techno_bolt_init1.png` / `techno_bolt_init2.png` (los dejo sin commitear).

## 10/11 - Intro del nivel 1 (cinematica de April): fondo de la escena B con la paleta nueva
- `roof_bg_b.png` ahora sale de `genesis/TELA 1.png` del artista (320x240: tira de muestras arriba y barras negras a los costados): recorte (32,16)-(288,240) = 256x224, 13 colores, indice 0 sin usar, indices tal cual. `tools/gen_roof_assets.py` ya no regenera roof_bg_b desde `Assets/sky_buildings.png` (hace el recorte).
- Pendiente: escenas A (`tela 2_1` + `tela 2_2`) y C (`TELA STAGE 2_PARTE 1/2`): cada una trae DOS capas con paletas distintas (A: 11 + 15 colores = 25 juntos), no entran en un solo PAL0 de 16; hay que pasarlas a dos planos (BG_B + BG_A con dos lineas de paleta), con sus cuadros de animacion (A: 3 de humo + 3 de fuego en x=219..287 de la imagen de 320, y=0..152; C: 7 cuadros por capa).
- NO probado en emulador.

## 10/11 - Intro del nivel 1 (cinematica de April): escenas A y C en dos planos con la paleta nueva
- El artista paso cada escena A y C en DOS capas con paleta propia (15 colores + transparente): A = `tela 2_1` (atras) + `tela 2_2` (adelante); C = `TELA STAGE 2_PARTE 2` (atras, la azotea) + `PARTE 1` (adelante, humo y fuego). Las dos capas de cada escena son complementarias (no se pisan ni dejan huecos, tambien en cada cuadro de animacion; el generador lo asserta). Por eso van en dos planos: atras = BG_B con PAL0, adelante = BG_A con PAL2. Las tortugas, Splinter y los globos comparten la paleta arcade en PAL1.
- Nuevo `tools/gen_roof_layers.py`: recorta las capas (A 256x224, C 320x224 + 224x224), fuerza el indice 0 de cada paleta a NEGRO (es el backdrop del VDP; el magenta del arte se veria de fondo), detecta las celdas de 8x8 que cambian entre cuadros (A: 3 cuadros de humo/fuego, C: 7) y genera: fondo sin esas celdas, una tira `*_anim.png` de 8 px de ancho con los cuadros y `src/roof_cells.h` con las coordenadas de las celdas.
- `cinematic_fire.c`: sistema `RoofLayer` (carga la capa, la dibuja entera o por rectangulos para el wipe, y cada N ticks (`ROOF_A_INTERVAL` / `ROOF_C_INTERVAL`) sube por DMA el cuadro siguiente de sus celdas). La escena C usa doble buffer de VRAM para no mostrar un cuadro a medias. Splinter y los globos pasaron a PAL1; `roofBuildPal` arma las 4 lineas de CRAM. La escena B sigue con un solo plano (`roof_bg_b`, ahora con idx 0 negro tambien en `gen_roof_assets.py`).
- `roof_april.res` (TILESET `*_anim`, NONE NONE para mapeo 1:1, NEAR porque se lee crudo) y `roof_april_far.res` (IMAGE `roof_[ac]_{back,front}`). `roof_bg_a/c` y `roof_bg_a_smoke*` quedan sin usar (no se borran). Costo de ROM aprox. +17 KB (A) y +82 KB (tiras de C).
- Chequeo: gcc m68k `-fsyntax-only -Wall` sobre cinematic_fire.c con los headers de SGDK: sin errores ni warnings propios (solo faltantes de los stubs de headers del proyecto). NO compilado completo ni probado en emulador. A mirar: VRAM de la escena A (~1000 tiles de fondo + sprites; el numero real de tiles lo da rescomp), velocidad de las animaciones, y que la escena C no parpadee.

## 10/11 - Intro del nivel 1: tiles corruptos (Splinter, humo y tortugas) = fondos pisando los sprites
- Causa: el techo de VRAM para tiles de fondo NO era ~1612 sino 1440 menos la reserva de sprites (con planos 64x32 los mapas arrancan en 0xC000 = tile 1536 y la fuente ocupa 1440..1535; SGDK pone los sprites justo debajo). Escena A: fondo 594+306 + bloques de cuadros 70+114 = 1100 contra un techo de 1088 (reserva 352): el bloque de cuadros del fuego pisaba los primeros 12 tiles de sprites, que son los de Splinter (se crea primero) -> el cuadrado de basura. Escena C: 466 + 736 de doble bloque = 1218 contra 992 (reserva 448): el humo/fuego y las tortugas en el aire se pisaban entre si.
- Las reservas de sprites estaban sobredimensionadas por cuentas viejas (169 tiles por hoja). Con los `maxNumTile` reales de rescomp (hojas del juego 64, climb 29, climb_far 18, splinter 28, globo 32): A pico 248, C pico 256. Ahora `ROOF_SPR_TILES_A` 352 -> 272 y `ROOF_SPR_TILES_C` 448 -> 288 (techos 1168 y 1152).
- A queda en 1100 (< 1168). C: 482 de fondos + frente 2 x 248 + atras 120 = 1098 (< 1152), y el 2do bloque de atras va en el hueco 0xD000-0xDFFF (`ROOF_VRAM_GAP`, 128 tiles que SGDK no usa porque ahi estaba la ventana; se mueve a 0xE000 al entrar y vuelve a 0xD000 al salir).
- `roofLayerLoad` ahora solo sube el fondo; `roofLayerBlocks(L, idx0, idx1)` ubica los bloques de cuadros.
- Chequeo: gcc m68k -fsyntax-only sin errores propios; tiles reales de rescomp (594/306/401/65). NO probado en emulador.

## 10/11 - Version 0.5.0
- `scenes.c`: `GAME_VERSION` 0.4.8 -> 0.5.0 (se ve en el menu de titulo, junto a la fecha de compilacion).

## 10/11 - Traag con la paleta rota: lo NEAR se paso de los 3 MB (y el humo de la escena C tambien)
- Sintoma: Traag desde que sale por la puerta en blanco/celeste, con huecos del color de la pared, y su misil tambien blanco = toda la linea PAL3 mal. La paleta que se cargaba era basura: `traagPal[i] = traag_boss.palette->data[i]` es una lectura DIRECTA (CPU) de un dato que en la ROM nueva quedo en 0x310148, o sea en las ventanas de banco (0x300000-0x3FFFFF) que SGDK reasigna cuando lee datos FAR (ver tools/mapper/README.md). Con la ventana apuntando a otro banco se leia cualquier cosa.
- Causa de fondo: las tiras de cuadros de la intro (`roof_[ac]_{back,front}_anim`, ~98 KB sin comprimir, NEAR) empujaron lo NEAR a 0x3108F0 (66 KB pasados los 3 MB). Todo lo que cae ahi se lee con el banco que toque: las paletas de los recursos FAR (traag_boss, roof_*, ...) y, peor, las propias tiras de la escena C (0x3027A8..0x3100A8: el humo/fuego de la C salia corrupto ademas del problema de VRAM de antes). `check_mapper.py` lo marcaba ("ERROR: lo NEAR pasa de 3 MB") pero la compilacion sigue igual: mirar esa linea despues de cada build.
- Arreglo: las 4 tiras pasan a `roof_april_far.res` (FAR, sin comprimir, NONE NONE para el mapeo 1:1); `roof_april.res` queda sin recursos (solo notas). Como el DMA en cola no puede leer FAR, `cinematic_fire.c` copia cada tanda a un buffer de RAM con `FAR_SAFE` + `memcpy` y de ahi la sube con `DMA_QUEUE` (`roofLayerStage`/`roofLayerFill`; buffer de 5888 bytes con MEM_alloc en `roofSceneA/C`, se suelta al salir). Lo NEAR baja unos 99 KB: queda en ~0x2F8200 (unos 32 KB por debajo de los 3 MB).
- Robustez: `traagSpawn` y `roofBuildPal` leen las paletas con `FAR_SAFE` (si vuelven a caer pasados los 3 MB no se rompe).
- Chequeo: gcc m68k `-fsyntax-only` (con y sin ENABLE_BANK_SWITCH) sin errores propios; rescomp corre bien con el .res nuevo. NO compilado completo ni probado en emulador: al compilar, `check_mapper.py` tiene que terminar en `OK` y NEAR por debajo de 0x300000. Si el humo de la escena C o de la A se ve cortado, mirar `ROOF_BUF_BYTES` y la cola de DMA.
- Moraleja (para lo que se agregue): lo NEAR crece sin avisar; revisar `NEAR hasta` del check despues de agregar assets NEAR grandes, y no leer por CPU `->palette->data` de recursos FAR sin `FAR_SAFE`.

## 10/11 (4) - Technodrome a 2 jugadores: nivel termina con el companero eligiendo tortuga
- Sintoma (reporte): el companero se quedo sin vidas y estaba por elegir tortuga en el continue cuando murio Traag y termino el nivel; acto seguido salio el error. NO se pudo reproducir ni leer la pantalla de error: el arreglo ataca el estado anomalo que se veia en el codigo.
- Causa probable: `traagIsDying` incluye TRAAG_GONE, asi que `continueStepAll` quedaba congelado durante todo el `endWalk`: el companero seguia en CONT_SELECTING (continue ya gastado, retrato creado) y el nivel terminaba encima; ademas al empezar el `endWalk` se le forzaba STATE_IDLE al que estaba caido.
- Arreglo (`src/level8_1.c`): con `endWalk` el continue vuelve a andar (`dying` incluye `!endWalk`); al caido no se le toca el estado; si vuelve a entrar durante el final (`endOut[]`) camina a la puerta como los demas; el nivel espera (tope ~11 s) mientras alguien este en CONT_SELECTING.
- NO compilado completo ni probado en emulador. Si vuelve a salir el error, anotar el tipo de excepcion y el PC de la pantalla.

## 10/11 (5) - The Factory (7-1): capsula -> abejas -> Rodney, y menos soldiers en el tramo de las columnas
- Antes la oleada de los Rodney (trigX 1191) arrancaba apenas salia la capsula (su trigX es menor que el de la capsula), asi que abejas y Rodney salian a la vez, y las de boomerang tambien.
- `src/level7_1.c`: nuevo `waveBusy71` (`ffxAlive() > 0 || rod71Active() > 0`): la oleada siguiente espera a que la capsula termine y mueran todas las abejas; salen los Rodney; recien muertos esos siguen las de boomerang/cuchillo. La camara queda clavada todo ese tiempo (specialAlive ya incluye capsula, abejas y Rodney).
- Tramo de las columnas con laser (camara 1330..1783): morados 3 -> 2 y boomerang 4 -> 2 (el del cuchillo queda). `diffWaveExtra` sigue sumando por dificultad/jugadores.
- NO compilado completo ni probado en emulador.

## 10/11 (6) - Dojo: camara trabada en el tramo de las canas y sin huecos durante el 2do tigre
- Canas (x 914..1376): las oleadas de lanceros (A trig 940 / B trig 1060) se encadenaban sin esperar a que murieran (la proxima se disparaba apenas la anterior terminaba de salir), y la camara se corria con soldiers vivos. `dojoWaveBusy` (level_dojo.c) ahora, mientras la camara no llegue a la puerta 0, no deja disparar la oleada siguiente con soldiers vivos (`stageAliveEnemies`): la camara queda clavada en la oleada en curso hasta matarlos a todos. `dojoPropsCamX()` (dojo_props.c) pasa la camara del cuadro.
- 2do tigre: desde que el que va adelante pasa de x 1461 (TG_DOOR1_X - TG_TRIG_DX) y hasta que muere (`dojoTigerGone(1)`), los huecos del piso no se abren ni sueltan soldiers (`tigerSeg` en holesUpdate); quedan dormidos/pendientes y salen al morir el tigre.
- NO compilado completo ni probado en emulador.

## 11/11 - Reporte de hardware de la 0.5.0: tiles rotos al azar, peor en NTSC (auditoria)
- Reporte (Genesis 1/2/3 NTSC y 2 PAL; Evergenesis v3, Medpro, Everdrive MD): errores graficos y logicos aleatorios, distintos en PAL y NTSC; el CRC 59E15DFC es la FULL (SSF) de 5 MB, o sea que TODOS corrieron con bank switching. En emulador no se ve. NO se pudo reproducir aca ni probar en consola.
- HALLAZGO 1 (el mas fuerte): hay 70 tilesets SIN comprimir pasados el 0x300000 (rescomp deja `compression = 0` a los cuadros chicos aunque el sprite sea FAST; medido regenerando los .s). El motor de sprites los sube con `DMA_queueDma(FAR_SAFE(..))` y el DMA corre en el VBlank: si otro FAR_SAFE cambio la ventana del banco antes, lee bytes de otro lado. Son proyectiles/efectos (shredder_fx 8, frosty_missile 5, tnt_sprite 4, foot_gun_fx 4, techno_tube 3, krang_zap 2, boomerang 2, 1 cuadro del foot_soldier, etc.). Arreglo: `tools/mapper/sgdk_sprite_far_dma.patch` (SGDK `sprite_eng.c`: copia a RAM con DMA_copyAndQueueDma). REQUIERE aplicar el patch y recompilar lib_ssf (build_sgdk_lib_ssf.bat); check_mapper.py avisa si falta. Detalle en tools/mapper/README.md.
- HALLAZGO 2: el DMA por cuadro. SGDK arranca con 7200 B (NTSC) / 8000 B (PAL) y el motor de sprites demora los cuadros que no entran, pero eso es todo el margen del VBlank sin contar tabla de sprites, scrolls, paletas ni las paradas del Z80. NTSC tiene ~38 lineas de VBlank contra ~89 de PAL (de ahi que NTSC falle mas; no es por los 16 vs 20 ms). `src/main.c`: en NTSC el tope pasa a DMA_CAP_NTSC = 6000 B (PAL queda igual). Si en hardware sobra o falta, es ese numero.
- HALLAZGO 3: las entradas de enemigos eran en rafaga (varios soldiers en el mismo cuadro: cada uno sube su primer cuadro de hasta ~2-3 KB y despues animan en fase). El tope de vivos ya era 3 (1P) / 2 (2P). Ahora las entradas se ESPACIAN: un soldier cada 20 cuadros y solo con la cola de DMA del cuadro por debajo de 3000 B (si no baja, a los 30 cuadros entra igual, no se traba el nivel). `stage_level.c` (oleadas, manhole, hueco, claim, STAGE_FROM_*; no STAGE_IN_PLACE), `level8_1.c` y `level2_1.c` (boca de alcantarilla y cola de oleadas).
- Lo que SI revise y esta bien: paletas de recursos FAR (`*_palette_data`) todas < 0x300000; los recursos que el codigo lee crudo (intro_dolly/quad/luz, hp_bar, lives_digits, fire/smoke, level_dojo...) son NEAR; todos los SPRITE de los .res FAR son FAST; NEAR termina en 0x2FB808 (quedan 18 KB).
- Pendiente para el tester: probar la ROM nueva (con el patch + lib_ssf recompilada) en las mismas consolas; si siguen los errores, pedir foto + escena. NO compilado completo ni probado en emulador.

## 11/11 (2) - Granitor: paleta nueva (granitor_boss_new.png / GRANITOR.act) y IA/hitboxes contra el port a PC
- Paleta: res/sprites/granitor_boss.png reemplazada por granitor_boss_new.png (misma hoja 864x864, indices remapeados 1:1: 3->9, 4->1, 11->4, 13->5, 14->3, 15->2; colores = GRANITOR.act cuantizados a MD). Se limpiaron 960 px de muestras de color del artista (x 8..127, y 0..7) a indice 0. granitor_flame.png y granitor_boom_gen.png remapeados a los indices nuevos (la llama usa 1,2,3,4,5,9; la explosion 1,2,4,9). Originales en `*_antes_paleta.png`. tools/gen_factory_fx.py (boom) y tools/gen_dojo_boom_big.py (leen los indices) actualizados: la salida del dojo es identica byte a byte.
- Se compararon src/granitor.c con el port a PC (tmnt-port-1.0.5, rock_soldiers.c) y las tablas/animaciones de la ROM (tmnt.zip, 014DA0, 011C42...). Ya coincidian: pesos de jugadas, duraciones, rafagas, tabla de chance del culatazo, salto, 40 golpes. Corregido:
  - Culatazo: antes 21 f, pegaba 4 f solo de 24 a 104 px ADELANTE (una tortuga encima o atras quedaba afuera, el mismo fallo que ya se arreglo en Traag/Krang). Ahora las 3 versiones de la ROM (A rapida / B / C lenta, segun tortugas en juego y golpes dados): preparacion 2/5/6 f, brazo arriba (caja alta: no toca a una tortuga parada), golpe de frente 9..75 px adelante, remate de 41 px detras a 31 adelante, y 24 f quieto con el arma abajo. Lane 11 (7+4). Una vez por culatazo y tortuga.
  - Llama: el arcade la hace con el "gun blast": lane 12 (antes -3..+5, mientras que la IA dispara con 10 de lane), ancho que crece 1..16 (+12 de la tortuga) en vez de 12 fijo, y a una tortuga parada solo le llega entre las edades 7 y 18 (cerca del arma esta a salvo).
  - Tras la rafaga, 16 f con el arma abajo antes de la proxima jugada (anim 4 del arcade).
  - Un golpe recibido reinicia la cuenta de culatazos (rock_soldier_struck: blows = 0); al recuperarse usa la fila 6 de pesos (antes la 5); comparaciones estrictas (dx < 60, dy < 12; adelante dx < 140, dy < 11).
- NO se tocaron (decision de diseno, ver reporte): invulnerabilidad tras un golpe (arcade 28 f de quejido + 8 = 36; port 12), +2 golpes de vida por jugador, dano del especial (5) y de la patada voladora (2) cuando en el arcade cada golpe cuenta 1, y el hurtbox (arcade 10 de semiancho y 0..90 de alto; port 20 y 30..84, medido sobre el arte).
- NO compilado completo (solo gcc -fsyntax-only de granitor.c) ni probado en emulador.

## 11/11 (3) - Version 0.5.1
- GAME_VERSION 0.5.0 -> 0.5.1 (src/scenes.c). Incluye: arreglos de hardware de la 0.5.0 (spawns espaciados, tope de DMA NTSC, patch de sprites FAR), Factory/Dojo (camara y oleadas), Granitor (paleta nueva e IA/hitboxes del arcade) y la hoja nueva de la lanza.

## 12/11 - Reporte de la 0.5.1: Dojo (5-2) sigue con graficos rotos y un ADDRESS ERROR al correr
- Reporte (Mega Drive 2 PAL VA0, Evergenesis V3): en el 5-2 los fondos se rompen alrededor de puertas abiertas y huecos; al correr a la derecha desde el inicio con patadas voladoras queda una cola de puertas/huecos esperando (tope 3 soldiers vivos), se rompe la pantalla, el jugador puede quedar trabado y hubo un ADDRESS ERROR (PC 09005C, a0 32023F3E). Si se limpia oleada por oleada no pasa.
- PC 0x09005C = SPR_update+0x28E (out/symbol.txt): la animacion automatica leyendo `frames[]` de un puntero de animacion basura. NO esta confirmada la causa exacta del crash (no se puede reproducir sin la consola); la hipotesis es la misma de los tiles rotos: demasiados sprites/puertas/huecos a la vez + scroll rapido (el BG por columnas tambien usa la cola DMA) saturan cola/buffer.
- HALLAZGO: `loadTiles` del motor de sprites de SGDK ignoraba el resultado de la cola DMA (80 entradas) y del buffer temporal (8 KB). Si estaban llenos la subida se perdia en silencio y el sprite quedaba con los tiles viejos para siempre; las puertas abiertas y los huecos pendientes tienen el cuadro quieto, asi que quedaban rotos hasta cerrarse. En emulador no pasa (no se llena igual).
- ARREGLO 1 (SGDK): `loadTiles` devuelve si pudo encolar y `SPR_update` conserva NEED_TILES_UPLOAD para reintentar el cuadro siguiente (`tools/mapper/sgdk_sprite_upload_retry.patch`, aplicado a C:\SGDK\src\sprite_eng.c; marcador `TMNT port (11/11b)` en check_mapper.py). HAY QUE correr `build_sgdk_lib_ssf.bat`.
- ARREGLO 2 (dojo_props.c): una puerta (3 soldiers) o un hueco (1) nuevo arranca solo si vivos + pendientes (dLeft de puertas + huecos cavados/pendientes) + lo suyo <= tope de vivos + 2 (`dpRoomFor`, nuevo `stageMaxAlive()`). Antes se abrian todas las que el jugador iba pasando y la cola crecia sin limite. La pelea con el jefe (puertas por tiempo) no cambia.
- Efecto en el juego: si el jugador corre mas rapido que las oleadas, las puertas/huecos que quedan atras ya no se abren (menos soldiers que antes, pero sin cola ni corrupcion); los huecos esperan su turno porque no tienen limite de x.
- NO compilado completo (solo gcc -fsyntax-only de dojo_props.c, stage_level.c, level_dojo.c y sprite_eng.c) ni probado en emulador ni consola.

## 12/11 (2) - Version 0.5.2: watchdog del tigre de la puerta 0 (camara clavada sin enemigos a la vista)
- Reporte (2 testers, 0.5.0): se quedan trabados en el Dojo con la camara clavada en la puerta 0 (x≈1198), la puerta todavia pintada y nadie a la vista. El tigre solo se arma (`dojoTigerStart`) si NINGUN enemigo esta activo, asi que tiene que haber uno "vivo" que no se ve ni llega a pelear (o un cuadro de VRAM/DMA perdido). No se encontro la causa de origen.
- Watchdog (dojo_tiger.c): si hay enemigos activos pero ninguno con sprite dentro de la pantalla (+TG_WATCH_MARGIN 64 px) durante TG_WATCH_T 300 cuadros (~5-6 s) mientras el tigre espera, se los saca (sprite liberado, INACTIVE) y el tigre arranca. Si alguno se ve, se pelea normal y el contador vuelve a 0. Es una red de seguridad, no un arreglo del origen.
- GAME_VERSION 0.5.1 -> 0.5.2 (src/scenes.c). Incluye tambien el reintento de subida de tiles de SGDK (hay que correr build_sgdk_lib_ssf.bat) y el tope de cola de puertas/huecos del Dojo.
- NO compilado completo (solo gcc -fsyntax-only de dojo_tiger.c y scenes.c) ni probado en emulador ni consola.

## 12/11 (3) - Retratos del highscore: hoja "tela pontuação.png"
- Gustavo dejo res/images/hiscore/tela pontuação.png (320x450, la paleta del selector): fila 1 = retratos con fondo (identicos a los del selector, `select player_15 CORES.png`: no hay nada que cambiar ahi), fila 2 = retratos SIN fondo, fila 3 = siluetas.
- res/images/hiscore/hs_portraits.png (SPRITE 8x16 tiles, 4 frames, indice 0 transparente) se regenero con la fila 2: cambian solo Leo (89 px) y Don (172 px), que tenian restos de fondo en los huecos entre el arma y el cuerpo; Mike y Raph quedan identicos. La paleta es la misma.
- Siluetas (fila 3): su mascara coincide pixel a pixel con la de la fila 2, y la carga de iniciales ya dibuja las tortugas que no entran con la paleta negra (`hsPalBlack`) sobre el mismo sprite, asi que da exactamente esa silueta. No hace falta un sprite nuevo (ahorra VRAM).
- tools/gen_highscore.py: `portraits()` ahora lee la fila 2 de la hoja (`portraits_from_tela`) si existe; si falta, corta del selector como antes. Se corrio solo `portraits()` (no se regeneran hiscore_gfx.c/.h).
- NO compilado ni probado en emulador.

## 12/11 (4) - build_rom_ssf.bat no dejaba la ROM: lo NEAR pasaba de 3 MB (0x300AF0)
- Sintoma: despues de compilar no aparecia tmnt_megadrive_port_0.5.2_full*.bin. out/rom.bin si se generaba, pero `check_mapper.py` (que corre el .bat antes de `check_edition.py`) sale con ERROR: "lo NEAR pasa de 3 MB (0x300AF0) y la ROM pasa de 4 MB" y el .bat corta ahi (esto se ve corriendo el script con el out/ de la compilacion; la consola mostraba el ERROR).
- Causa: el orden de enlace es codigo/lib -> .res NEAR (en orden alfabetico) -> .res FAR; props_2_1.res es el ultimo NEAR y empuja las paletas de los FAR, la fuente y el logo de SGDK y `stop_xgm` (codigo de la lib) a 0x3003A8..0x300AF0, pasado el 0x300000. Eso son 2,7 KB de mas. Con el mapper esa parte se lee a traves de la ventana de banco: puede dar datos equivocados en consola real.
- Arreglo: 4 sprites de props_2_1.res (`l21_hydrant_spray`, `l21_hydrant_jet`, `l21_bill_front`, `l21_bill_flat`, ~7,5 KB, solo los carga el motor de sprites con FAST) pasan a res/props_2_1_far.res (FAR); street_2_1.c incluye props_2_1_far.h. Se dejaron en NEAR `tv_april` y `l21_skategirl` porque el codigo lee su paleta cruda (`->palette->data`). Se espera que lo NEAR baje a ~0x2FEE00 (~4,7 KB de margen).
- NO compilado ni probado (no hay rescomp/toolchain aca): hay que correr build_rom_ssf.bat y mirar que check_mapper diga OK y que los hidrantes y el cartel del 2-1 se vean bien (los cuadros chicos sin comprimir en FAR dependen del patch de DMA FAR de sprite_eng.c).

## 12/11 (5) - Caja de pizza unica (paleta de las tortugas) y Traag con paleta nueva
- PIZZA: res/sprites/pizza.png (hoja nueva de Gustavo: franja de colores arriba y 4 cuadros) ya viene en la paleta de las tortugas (identica a la de leo_player, PAL1). tools/gen_pizza_box.py la deja en res/sprites/pizza_box.png (160x48, 4 cuadros de 40x48 con los MISMOS bordes que las cinco copias anteriores: el codigo de cada nivel no cambia). Un solo recurso, `pizza_box` (res/pizza_far.res, FAR, FAST), que se dibuja con PAL1 en todos los niveles: street_2_1.c (2-1), level3_1.c (3-1, antes PAL3), level4_1.c (4-1), level5_1.c (5-1) y level7_1.c (7-1, 2 cajas); cada fuente incluye pizza_far.h.
  - En modo ARCADE PAL1 es turtleArcadePal (algunos indices cambian un poco: 3, 5, 8, 11, 12), asi que la caja toma esos tonos, como las tortugas.
  - Sprites a desuso (movidos a res/sprites/_descartados/): l21_pizza.png, sewer_pizza_pal3.png, garage_pizza.png, fw_pizza.png, factory_pizza.png; sus SPRITE salieron de props_2_1, level3_1, level4_1, level5_1 y level7_1 (.res). Ademas baja ~5 hojas de la ROM y del NEAR. Generadores: gen_sewer_pizza.py y gen_factory_pizza.py quedan OBSOLETOS (salen con un mensaje); gen_level2_1_props.py, gen_level4_1_bg.py y gen_level5_actors.py ya no generan la caja.
- TRAAG: "traag_boss new 1.png" (1440x911: franja de 15 filas con la paleta + la hoja; las mascaras de las 72 celdas coinciden pixel a pixel con la vieja, solo cambian indices y colores). tools/gen_traag_new_palette.py recorta la franja y deja res/sprites/traag_boss.png (1440x896, paleta de 16 entradas: la 15 negra). La paleta es toda otra (indices distintos): traag.c no usa indices fijos (carga traag_boss.palette en PAL3 y arma el parpadeo con bossFlashBurn, que trabaja color a color), pero el MISIL comparte PAL3, asi que se paso a la paleta nueva por escalera de colores (traag_missil_new.png: blanco, naranja claro/medio/oscuro, marron, grises). traag_missil.png (vieja) queda porque gen_sewer_missile.py parte de ella.
  - A desuso: la hoja vieja (res/sprites/_descartados/traag_boss_paleta_vieja.png). gen_traag_arcade.py y gen_traag_fx.py quedan OBSOLETOS (pisarian la hoja nueva).
- NO compilado completo (gcc -fsyntax-only de las 5 fuentes con un header de prueba de pizza_far.h) ni probado en emulador: hay que correr build_rom_ssf.bat (rescomp genera res/pizza_far.h) y mirar la pizza en 2-1, 3-1, 4-1, 5-1 y 7-1 y el jefe/misil del 8-1.

## 12/11 (6) - Perfiles (atracto): retratos del selector en vez de los viejos
- La escena de perfiles (scene_profiles.c, la que entra a los 30 s sin tocar nada en el menu) usaba 4 PNG propios (images/profiles/{leo,mike,don,raph}_profile.png, cada uno con su paleta). Ahora usa los del selector de personajes: fila 1 de "tela pontuação.png" (con fondo de color, identicos a los de "select player_15 CORES.png"), en un solo SPRITE `profile_portraits` de 4 cuadros (0 Leo, 1 Mike, 2 Don, 3 Raph; 256x128) con UNA paleta que se carga en PAL0 (copiada a RAM con FAR_SAFE). Generador: tools/gen_profile_portraits.py. Mismo tamaño (64x128) y misma posicion/animacion de entrada.
- A desuso (res/images/profiles/_descartados/): leo_profile.png, mike_profile.png, don_profile.png, raph_profile.png; sus SPRITE (profile_leo/mike/don/raph) salieron de profiles.res. tools/preview_profiles.py ahora corta los cuadros del sheet nuevo.
- NO compilado completo (gcc -fsyntax-only de scene_profiles.c con un header de prueba de profile_portraits) ni probado en emulador: hay que correr build_rom_ssf.bat (rescomp regenera res/profiles.h) y esperar los 30 s en el menu de jugadores.

## 12/11 (7) - Reporte de Nostromo1978 (itch.io, Genesis Plus GX): 3 puntos. Hecho el 3: el misil en el jefe de 1-2
- Reportes: (1) soldados lanzados se estrellan contra una pared invisible (Robot-Random: en el arcade esa animacion es rara, ahora sale con casi todos los de a pie), (2) el robot del 1-1 antes del cuarto de April se ve lento y pegado a la pared, (3) al llegar al primer jefe cae un misil en la cabeza.
- (3) Es el misil por inactividad del modo ARCADE (idle_missile.c): 7 s quieto con la camara parada. En 1-2 corria tambien durante la cápsula, la voz y la entrada de Rocksteady (la tortuga queda parada a la fuerza). Nueva `idleMissileHold(bool)` (idle_missile.c/.h): con TRUE el contador no corre (el misil ya en el aire sigue). scenes.c (1-2) la llama antes de `idleMissileUpdate` con `phase == 3` (entrada y pelea con Rocksteady). Los otros jefes (2-1, 3-1, 8-1, etc.) no se tocaron.
- Pendiente: (1) hacer que la pared de pantalla solo valga con la camara bloqueada (`flyWall`, enemy.c:2061 y 2342); (2) revisar el robot del 1-1 contra el borde (ROBOT_MAX_X 1300 vs pared diagonal 1308..1352).
- NO compilado completo (gcc -fsyntax-only de idle_missile.c y scenes.c) ni probado en emulador.

## 12/11 (8) - Soldados que vuelan: la pared de pantalla solo vale con la camara clavada (reporte 1 de Nostromo1978)
- Causa: desde el 8-9/11 el soldado que sale despedido (golpe fatal o la llave) se pegaba, bajaba y explotaba boca abajo contra CUALQUIER borde de la pantalla (`flyWall`, enemy.c) con solo haber arrancado dentro de ella. En el arcade esa animacion solo sale con los costados bloqueados, asi que era rara; aca salia con casi todos.
- Ahora: `enemySetScreenWalls(bool)` (enemy.h/.c, FALSE por defecto) y `flyWall` exige esa bandera. Cada nivel la pone cada frame antes de actualizar a los enemigos: stage_level.c (camara al maximo o en la `camLockX` de la oleada), scenes.c 1-1 (CAM_MAX_X o cameraLockX alcanzado), scenes.c 1-2 (LEVEL2_CAM_MAX_X o cameraLockX), level2_1.c (`bossStarted`), level8_1.c (`camLockX` alcanzado o fin del nivel de abajo). Con la camara libre el soldado sigue de largo (se limita a los bordes del nivel como antes).
- NO cambia la pared del nivel (`levelMaxX` y la diagonal del 1-1, `enemyMaxX`): esa sigue valiendo siempre.
- Limites: el tope del nivel de arriba del 8-1 (L8_TOP_CAM_MAX_X 1348) no esta incluido (solo su camLockX); si ahi falta la pared, agregarlo.
- NO compilado completo (gcc -fsyntax-only de enemy, stage_level, level2_1, level8_1 y scenes) ni probado en emulador.

## 12/11 (9) - Robot del 1-1 (y rodneys de 5-1/7-1) pegado a la pared (reporte 2 de Nostromo1978)
- Causa (leyendo el codigo, no confirmada en emulador): en ROBOT_FLEE el robot corre en `r->dir` hasta (a) salir de camara, (b) pasarse 80 px de la tortuga o (c) 180 cuadros. Con la tortuga a su derecha corre hacia la derecha, pero el tope de la arena es `r->maxX` (ROBOT_MAX_X 1300; la camara esta clavada en 1056, asi que 1376 nunca se alcanza) y el clamp del final del update lo deja clavado ahi: no sale de camara ni se pasa de la tortuga, asi que "camina" contra la pared hasta agotar los 180 cuadros (3 s), con la animacion de rodar. De ahi lo "lento, torpe, pegado a la pared". A la izquierda no pasaba (el borde de camara, 1056, queda antes del tope 1000).
- Arreglo (robot.c, ROBOT_FLEE): si `dir > 0 && x >= maxX` o `dir < 0 && x <= minX` pasa directo a `robotToBrake` (derrape, se da vuelta y ataca), igual que al salir de camara. Vale tambien para los rodneys de 5-1 y 7-1 (mismos limites por robotSetBounds).
- Limite: si la tortuga queda pegada al tope, el robot frena, ataca, vuelve a correr hacia ella, vuelve a frenar contra el tope (no camina en el lugar, pero repite). Si se ve raro, dar la vuelta (dir = -dir) al chocar en vez de frenar.
- NO compilado completo (gcc -fsyntax-only de robot.c) ni probado en emulador.

## 12/11 (10) - Globo "nUP" y parpadeo de cada tortuga al empezar el nivel
- Pedido de Gustavo: al empezar cada nivel, la tortuga parpadea y arriba de ella aparece el globo del jugador (res/images/hud/char_select_badge.png, el de la seleccion de personaje: 4 filas = jugador 1UP..4UP, 4 cuadros = tortuga Leo/Mike/Don/Raph, celdas 32x32, arte 30x29).
- Modulo nuevo src/player_badge.c/.h: `playerBadgeReset()` (antes del bucle, junto a `idleMissileReset`) y `playerBadgeUpdate(pls, nPl, camX, camY)` (cada frame, con la camara final, justo antes de `SPR_update`). Al primer cuadro: pone `p->blinkTimer = 2 s` (el parpadeo VISUAL de revivir, no da invulnerabilidad: no lo usa ninguna logica de golpes; lo baja `updatePlayer`) y crea el sprite del globo con `TILE_ATTR(PAL1,...)` -- su paleta es IDENTICA a la de las tortugas (verificado contra leo_new_13x13.png), asi que en ARCADE toma los tonos de `turtleArcadePal` como las tortugas. Se coloca centrado en el cuerpo (`getPlayerHurtCX`) y apoyado arriba de la hurtbox (`PLAYER_HURT_Y0` - 2 px - 29), clampeado a la pantalla; profundidad `SPR_MIN_DEPTH` (por delante de todo). A los PB_SECS (2 s) se suelta solo. Si no hay VRAM de sprites (`sprVramFits(maxNumTile)`, p. ej. 4 jugadores) ese globo se saltea; si la tortuga queda sin vidas o no tiene sprite se lo saca. No va con Slash (`isSlash`).
- Enganchado en los 6 bucles de nivel: scenes.c (1-1 y 1-2, este ultimo solo fuera de la cutscene), level2_1.c (2-1, fuera del outro), level8_1.c, level9_1.c y stage_level.c (3-1, 4-1, 5-1, 6-1 patineta, 7-1, dojo, nieve). Costo: ~0,5 KB de codigo en lo NEAR (el recurso ya estaba en menus.res).
- Lo que NO hace: no sale al revivir ni cuando entra un P2 a mitad del nivel (se puede agregar llamando de nuevo a `playerBadgeReset()` con esa tortuga); la pausa lo congela (el contador corre solo con el bucle).
- NO compilado completo (gcc -fsyntax-only de player_badge, scenes, level2_1, level8_1, level9_1 y stage_level) ni probado en emulador: hay que correr build_rom_ssf.bat, mirar `check_mapper` (NEAR hasta) y probar la posicion del globo sobre cada tortuga (incluso saltando y al borde de la pantalla) y con 2 y 4 jugadores.

## 12/11 (11) - Dojo: la puerta del tigre ya no "respira" y los huecos no se abren de mas (reporte de Gustavo)
- TIGRE: antes de activarse, la puerta pintada (dojo_tdoor) alternaba cada TG_BREATH_T (40) cuadros entre el cuadro 0 (tigre "fundido") y el 1 (el resaltado, 189 px distintos): parecia que ya estaba por salir. Ahora queda QUIETA en el cuadro 0 (dojo_tiger.c, TS_DORMANT); el resaltado/parpadeo es solo el aviso de TS_FLASH (la silueta), cuando le toca. `TG_BREATH_T` (dojo_tiger.h) ya no se usa. El cuadro 1 de dojo_tdoor.png queda sin uso en el juego.
- HUECOS: el limite que puse el 11/11 (DP_QUEUE_EXTRA 2, `dpRoomFor`) dejaba cavar hasta stageMaxAlive()+2 = 5 huecos (3 vivos + 2 de cola); los de la cola quedaban abiertos y vacios hasta que mataban a alguien, y despues salian los soldiers de a uno. Nueva `dpRoomNow(n)` (dojo_props.c): un hueco solo empieza a cavarse (HS_DORMANT -> HS_DIG) si `vivos + debidos + 1 <= stageMaxAlive()`, o sea cuando su soldier puede salir YA (cavar dura HOLE_DIG_TICKS = 24 cuadros). Asi no se ve ningun hueco hasta que le toca a su soldier. Las PUERTAS siguen con `dpRoomFor` (cola de DP_QUEUE_EXTRA): una puerta suelta DOOR_SOLDIERS (3) de golpe y con tope 2 (2 jugadores) nunca entraria sin el extra.
- Consecuencia a mirar: sin hueco "precavado", entre que muere uno y sale el siguiente pasan ~0,4 s (el cavado) en vez de salir al instante. Si se siente lento, se puede cavar con 1 de adelanto.
- NO compilado completo (gcc -fsyntax-only de dojo_props, dojo_tiger y level_dojo) ni probado en emulador ni consola.

## 12/11 (12) - 2-1: pequenos rebotes al quedarse corto saltando a la cornisa (reporte de Gustavo)
- Sintoma: salto medio hacia la cornisa, se queda corto y la tortuga da saltitos repetidos a la altura de los portones.
- Causa (por lectura del codigo, no reproducida en emulador): al aterrizar en la zona de pared (ni calle ni cornisa), `playerStepStreet` llama `playerFallTo(p, walkTop)` (baja a la calle con un saltito, `PLAYER_DROP_HOP_Q`). Durante esa caida el jugador sigue en el aire y, si mantiene ARRIBA, el carril (y) vuelve a subir unos px (en el aire `walkable()` permite la franja de pared); el nuevo aterrizaje cae otra vez unos px "adentro" de la pared -> `!onStreet` -> otro `playerFallTo` con otro saltito -> bucle de rebotes cortos hasta soltar ARRIBA.
- Arreglo (level2_1.c): `plFall[k]` ("cayendo a la calle") se pone en las dos veces que `playerStepStreet` llama a `playerFallTo` (se bajo de la cornisa / aterrizo contra los portones). Mientras dura y esta en el aire: (a) no vale el tiron de `LVL21_LEDGE_PULL`, (b) si el movimiento del cuadro subio el carril por encima del borde de la calle (`walkTopAt(fx)`), se lo devuelve con `playerFallTo` (suma la diferencia a la altura: no hay salto visual). Se apaga al pisar la calle (`onStreet`) y se limpia al empezar el nivel. `playerStepStreet` recibe ahora el indice `k` del jugador (2 llamadas: bucle principal y outro).
- Un intento de subir despues de pisar la calle funciona igual que antes (el flag ya esta apagado).
- NO compilado completo (gcc -fsyntax-only de level2_1.c) ni probado en emulador: probar el salto medio a la cornisa quedandose corto, con ARRIBA apretado y soltado, 1 y 2 jugadores; y que subirse bien a la cornisa siga andando.

## 12/11 (13) - Sewer (3-1) y Factory (7-1): mismo bucle de rebotes que el 2-1, mismo arreglo
- Revision pedida por Gustavo tras el (12): los unicos lugares con escalon/plataforma por carriles son el 2-1 (cornisa, level2_1.c propio), y el Sewer 3-1 (escalon) y la Factory 7-1 (plataforma NFP-1), que comparten `ledgePlayer` de stage_level.c. 4-1, 5-1, Dojo, nieve, patineta y 8-1 no usan ledgeTop/ledgeBot.
- La estructura era la misma: al aterrizar dentro de la banda sin llegar al borde de arriba (`lt + LEDGE_SNAP`), `playerFallTo(p, lb)` lo baja con un saltito; en el aire el carril puede volver a subir apretando ARRIBA y el aterrizaje cae otra vez en la banda -> otro saltito, en bucle.
- Arreglo (stage_level.c): `ledgePlayer(..., bool* fall)` con `plFall[k]` por jugador. Se prende en los dos `playerFallTo(p, lb)` (aterrizo en la banda / se paso del borde caminando) y se apaga al aterrizar (`*wasAir`) o si el escalon esta apagado (jefe). Mientras esta en el aire con `fall`, dentro del tramo del escalon (`ledgeAtX`), si el carril quedo por encima de `lb` se lo devuelve a `lb` con `playerFallTo` (suma la diferencia a la altura: sin salto visual). Un salto normal de abajo hacia arriba (sin `fall`) no cambia.
- Los SOLDIERS no tienen el problema (no saltan: su carril cruza la banda de una y se compensa con eStepZ).
- NO compilado completo (gcc -fsyntax-only de stage_level, level3_1 y level7_1) ni probado en emulador: probar en el escalon del Sewer y la plataforma de la Factory el salto corto contra la pared con ARRIBA apretado, y que subirse bien siga funcionando.

## 12/11 (14) - Cinematica del incendio (Stage 1): la musica entra justo despues del "Fire!!" (feedback de un jugador)
- Pedido: que la musica arranque apenas termina el grito "Fire!!" y Splinter hable ("Hang on, April") encima de ella.
- cinematic_fire.c: `T_MUSIC_IN` pasa de `T_BAL_HANG_IN + 26` (84, despues de la voz de Splinter) a `T_BAL_FIRE_IN + 16` (34): fire.wav dura 0,52 s = 15,6 cuadros de cinematica desde el 18, o sea que se apaga en el 33,6; el 34 es ademas el cuadro en que Splinter levanta el baston (`T_SPL_RAISE`). "Hang on, April" (cuadro 58, CH2) suena con el tema andando: las voces van por CH2 y la musica por su canal, igual que los "Attack!" del nivel.
- Efecto colateral a mirar: el tema (music_intro_arcade, UNA pasada sin loop, 15,08 s) arranca 50 cuadros = 1,7 s antes y termina 1,7 s antes: queda mas silencio al final del titulo "SCENE 1" (hasta que showScene11Title lo apaga y el nivel entra con music_level1). Si molesta: dejarlo con loop (XGM2_setLoopNumber(-1)) y apagarlo en el titulo (ya lo hace title11StopMusic solo cuando termina), o arrancar music_level1 en vez de esperar.
- Si en consola real "Hang on, April" se oye cortado/bajo con la musica encima, subir su prioridad no sirve (ya es 15): bajar CINEMATIC_MUSIC_VOL (90) un poco.
- NO compilado completo (gcc -fsyntax-only de cinematic_fire.c) ni probado en emulador ni consola.

## 12/11 (15) - Central Park (3-1, nieve): musica del nivel 80 -> 90
- level_snow.c: `.musicVol` de `music_winter` pasa de 80 a 90 (pedido de Gustavo). El tema del jefe (Tora, `.bossMusicVol` y el 80 de `bossVoStart`) queda en 80.
- NO compilado completo (gcc -fsyntax-only de level_snow.c) ni oido en emulador/consola.

## 12/11 (16) - Factory (7-1): Splinter se libera y las tortugas SALTAN al hueco del ascensor
- Pedido de Gustavo: al vencer a Granitor, la soga debe bajar a Splinter alargandose, y al llegar al piso pasar a `splinter_free` (3 cuadros, parado moviendo los brazos); despues las tortugas saltan al hueco del ascensor (se veia como si giraran en el piso).
- Causa del "giro en el piso": `playerRenderAt` (res/player.c, lo usa toda la salida guionada) colocaba el sprite SIN la altura del salto (`jumpZ`). `stage_level` si la suma, pero lo hace ANTES de `bossUpdate`, y este lo recolocaba a ras del piso. Ahora resta `jumpZ` (y la pose del salto si esta en `STATE_JUMPING`, sin la patineta).
- Liberacion (level7_1.c, `splinterFree71`, se llama desde `bossUpdate71` cuando Granitor ya cayo y la salida espera a que termine): quieto 40 frames -> aparece el sprite `splinter_tied` (el mismo cuadro 0 del overlay) -> un frame despues se borra el overlay (`stageOverlayClear`, nuevo en stage_level: el overlay de BG_A no se mueve en vertical) -> baja 30 px (1 px cada 2 frames) con un 2do tramo de soga (`splRope2`, el mismo sprite en la fila multiplo de 3 que sigue: el dibujo de la soga se repite cada 3 filas) -> 12 frames quieto en el piso -> se sueltan los sprites del atado y entra `splinter_free` (cuadros 0-1-2-1, 8 frames c/u, pies en la y 136). A los 100 frames libre arranca `bossExit71`; Splinter sigue moviendo los brazos mientras ellas saltan.
- Sprites nuevos FAR (`res/level7_1_far.res`, FAST; NEAR no crece): `splinter_tied` 5x10 y `splinter_free` 7x10, de `tools/gen_factory_splinter_free.py` (paleta de las tortugas, PAL1). README del mapper actualizado.
- Sin VRAM para el sprite (se reintenta 120 frames) Splinter queda colgado y sigue la salida: no se traba el nivel.
- NO compilado completo (gcc -fsyntax-only de level7_1.c, stage_level.c y player.c) ni probado en emulador/consola. Mirar: la soga alargandose sin huecos, el pase atado->libre, el arco del salto al hueco (x 1872) y `check_mapper` (NEAR no deberia cambiar mucho: solo el codigo).

## 12/11 (17) - Robot del latigo (Roadkill Rodney): al explotar suena la misma explosion que los foot soldiers
- robot.c: al pasar a `ROBOT_DEAD` (golpe final, al tocar el piso) se llama `sfxBoom(15)` (sfx_mix.h: `foot_soldier_explode`, CH2 con caida a CH3), el mismo que usan los foot soldiers y la dinamita. Antes explotaba sin sonido propio.
- NO compilado completo (gcc -fsyntax-only de robot.c) ni oido en emulador/consola.

## 12/11 (18) - Voz "Come and get them" (cut_scenes.c, Splinter): mas volumen
- `res/audio/6650/come_and_get_them.wav` (`come_get_vo`): ganancia x2,3 (pico 11737 -> 26995 de 32767, como `attack`, `any_prettier` y `fire`, que rondan 27000). Mismo largo y formato (6650 Hz, 16 bits mono), sin recortes. Original guardado en `out/_scratch_come_and_get_them_orig.wav`.
- Hay que recompilar para oirlo (el WAV entra en la ROM por rescomp). Sin probar en emulador/consola.

## 12/11 (19) - Dojo (5-2): PARADAS OBLIGATORIAS para puertas y huecos (reporte de la 0.5.2)
- Reporte (0.5.2, Evergenesis): se podia correr y dejar atras los soldiers; con 3 en pantalla las puertas/huecos se abrian y no salia nadie, y la cola de apariciones rompia el juego o los graficos. Pedia las paradas que faltaban (1-5 y 10-12; 6-9 ya estaban: las 2 oleadas de lanceros de las canas y los 2 tigres).
- Cada grupo de puertas y huecos es ahora una oleada STAGE_SPECIAL (`SP_STOP`, level_dojo.c): camara clavada ~121 px antes del primer elemento del grupo y no se avanza hasta que salieron todos sus soldiers y murieron. Paradas (en orden de x): 1 puerta 375 | 2 hueco 430 + puerta 457 | 3 puerta 704 | 4 huecos 724, 748 y 860 | 5 puerta 786 | (canas A, B, tigre 1, tigre 2) | 10 huecos 1646, 1695 y 1704 (al morir el 2do tigre) | 11 huecos 1780, 1843 y 1962 | 12 puertas 2100 y 2182 + hueco 2150 (antes del jefe). El hueco de x 1330 sigue por posicion (cae en la pelea del 1er tigre). La agrupacion de 1-5 y 11-12 es por posicion (inferida), no medida del arcade/NES.
- dojo_props.c: `dojoStopStart(k)` arma las puertas (`doorStop[]`) y huecos (`holeStop[]`) del grupo, que ya no se activan por la posicion del que va adelante; salen de a uno respetando el tope de vivos (1P 3, 2P 2). Las PUERTAS usan la misma regla que los huecos (solo abren si hay lugar para su primer soldier: `dpRoomNow(1)`); se saco `dpRoomFor`/`DP_QUEUE_EXTRA`. `dojoStopPending()` mantiene la parada viva (cuenta como actor en `dojoSpecialAlive`).
- `dojoWaveBusy` ahora vale para todo el nivel: la parada siguiente no se dispara con la anterior pendiente ni con soldiers vivos (antes solo antes de la puerta del 1er tigre).
- Red de seguridad (`stopWatchdog`): parada pendiente con 0 soldiers vivos durante 480 frames (sin VRAM para la puerta, etc.) se da por terminada, para no dejar la camara clavada.
- NO compilado completo (gcc -fsyntax-only de dojo_props.c y level_dojo.c) ni probado en consola. Probar: que cada parada clave la camara con la puerta/hueco a la vista, que no se pueda pasar de largo, 2 jugadores (tope 2), y que despues de la 12 entre el Shogun.

## 13/11 - Stage 1: el fuego de los ascensores 3 px a la derecha (reporte de Gustavo)
- scenes.c: `ELEV_SPARK_HALF_W` 20 -> 17. El sprite `spark_ascensor` se ubica en `sx - ELEV_SPARK_HALF_W` (las dos posiciones, al crearlo y al seguir la camara), asi que baja 3 px hacia la izquierda de su centro -> corre 3 px a la derecha; pisaba 3 px el marco izquierdo del ascensor.
- NO compilado completo (gcc -fsyntax-only de scenes.c) ni visto en pantalla.

## 13/11 (2) - Menu de pausa en ingles
- pause_menu.c: "PAUSA" -> "PAUSE", "SEGUIR" -> "RESUME", "START: ELEGIR" -> "START: SELECT", "START: SEGUIR" -> "START: RESUME". Mismo largo que antes: no cambia el centrado ni el ancho del cuadro. Es la fuente ASCII de SGDK (todas las letras estan). Lo demas del menu ya estaba en ingles (SCENE 1..6, FINAL, 1-1.. EPI, CRE).
- NO compilado completo (gcc -fsyntax-only de pause_menu.c) ni visto en pantalla.

## 13/11 (3) - Version 0.5.3
- GAME_VERSION 0.5.2 -> 0.5.3 (src/scenes.c). Incluye desde la 0.5.2: paradas obligatorias del Dojo (puertas y huecos), puertas/huecos que solo abren con lugar para su soldier, Splinter liberado y salto de las tortugas al ascensor en la fabrica (7-1), explosion del robot del latigo con el sonido de los foot soldiers, voz "Come and get them" con mas volumen, fuego de los ascensores del 1-1 corrido 3 px, menu de pausa en ingles, globo "nUP" y parpadeo al empezar cada nivel, y los arreglos de los reportes de Nostromo1978 (misil, pared de pantalla y robot en el tope de la arena) y de los rebotes en cornisas (2-1, cloaca, fabrica).

## 13/11 (4) - 2-1: los 2 amarillos del andamio del cartel ya no quedan flotando y usan la fila del salto
- Reporte (Gustavo, con 2 capturas): uno de los foot soldiers que "se esconden" tras el cartel que cae quedo trabado, en el aire a la altura de la captura (se pudo matar y seguir); y el cuadro que muestran mientras cae el cartel debe ser el 2do (indice 1, agachado) de la animacion de salto en el lugar, y para caer tienen que usar esa animacion.
- Causa probable: los del E20 (L21K_DROP, amarillos) entraban con `initEnemyKickSpawn`. En la hoja del amarillo la fila 2 (ENEMY_ANIM_KICK) es la de GUARDIA (1 cuadro), asi que se los veia en guardia, y la gravedad de esa entrada (`jumpZq`, 51 px sobre la lane) solo corria para el morado: el amarillo quedaba flotando los 32 frames del SPAWNING y despues se cortaba de golpe a 0, con `jumpZq/jumpVel` todavia colgados. (No lo pude reproducir: es lo que se ve en el codigo.)
- enemy.c: `initEnemyScaffoldDropSpawn` + `scaffStep` (nuevos). Usan la fila del salto del tipo (`enemyLedgeJumpAnim`: 0 parado, 1 agachado, 2 en el aire, 3 aterrizaje; la del amarillo es la 15): cuadro 1 (agachado) ENEMY_SCAF_HOLD = 16 frames (lo que tarda el cartel en caer: 80 px a 5 px/f), despues cae con la gravedad de la ventana (~20 frames) con el cuadro 2, aterriza 8 frames con el cuadro 3 y pasa a CHASE. Si la hoja no tiene esa fila, entra con la patada de antes. Al salir del SPAWNING se ponen `jumpZq` y `jumpVel` en 0 (para cualquier entrada).
- level2_1.c: L21K_DROP usa la funcion nueva (solo lo usa el E20).
- NO compilado completo (gcc -fsyntax-only de enemy.c y level2_1.c) ni probado en consola. Mirar: los dos agachados en el andamio mientras cae el cartel, el salto, y que ninguno quede en el aire.

## 13/11 (5) - Footsoldier amarillo: su explosion va mas rapida (4 ticks por cuadro)
- Reporte (Gustavo): la animacion de explosion de los amarillos del cartel de 2-1 se ve lenta.
- Causa: la hoja del amarillo corre a FAST 6 (6 ticks por cuadro) y la explosion (6 cuadros) duraba 36 ticks; el purple/naranja van a 4 y la lanza/martillo llevan la muerte a mano a 4 ticks por cuadro (FW_DEATH_TICKS).
- enemy.c/.h: el amarillo entra en `enemyDeathManual` (cuadros a mano, 4 ticks). Nuevo `enemyDeathFrames()` (amarillo = 6 cuadros de explosion normal; la caida boca abajo sigue con los 9 de la fila 17). `YELLOW_EXPLODE_TIME` 36 -> 24 (6 x 4) y `YELLOW_FACEDOWN_TIME` 48 -> `FW_FACEDOWN_TIME` (28 = 7 x 4). `enemyExplodeResume` usa los 6 cuadros del amarillo para retomar desde el cuadro tirado.
- NO compilado completo (gcc -fsyntax-only de enemy.c OK) ni probado en consola. Mirar: matar un amarillo (parado, en el aire y lanzado contra la pared/boca abajo): la explosion debe verse mas rapida, completa (sin saltear el ultimo cuadro) y desaparecer sin parpadeos raros.

## 13/11 (6) - Al morir un jefe se corta su tema en el golpe final
- Reporte (Gustavo): cuando un boss muere el tema debe cortarse; seguia sonando un rato y no calzaba con la musica de fin de nivel.
- Causa: solo Krang y Shredder hacian XGM2_stop() al morir; los demas (Granitor, Shogun, Tora, Traag, Baxter, Bebop, Rocksteady) dejaban el tema hasta el jingle de fin de nivel.
- boss_vo.c/.h: `bossMusicDeath()` (corta el tema con XGM2_stop y anula el tema pendiente de la voz de entrada) y `bossMusicSetBosses(n)` (default 1; se reinicia en bossVoReset).
- Se llama ANTES del golpe/grito de muerte (igual que Krang/Shredder) en granKill, shogunKill, toraKill, traagKill, baxterKill, bebopDamageEx (rama hp<=0) y rsToDead. level4_1.c: `bossMusicSetBosses(2)` al salir Bebop: el tema se corta con la muerte del segundo (Bebop o Rocksteady, el que caiga ultimo). La escena de Rocksteady de scenes.c (jefe solo) corta al instante en vez de bajar el volumen y cortar despues.
- NO compilado completo (gcc -fsyntax-only de los 9 .c OK) ni probado en consola. Mirar: cada jefe (3-1 Baxter, 4-1 Bebop+Rocksteady, 7-1 Granitor, Dojo Shogun, Nieve Tora, Technodrome Traag, 2-1 Bebop, escena de Rocksteady): silencio al golpe final, el grito/explosion se oyen igual, y luego entra el jingle de fin de nivel.

## 13/11 (7) - Golpes de jefe: el derribo "con vuelo" del arcade (attack 7) vs el derribo comun
- Pedido (Gustavo): inferir del port a PC (tmnt-port-1.0.5, el arcade decompilado) como reacciona la tortuga a los golpes de los jefes, e implementarlo.
- Lo que sale del decompilado (turtles.c `turtle_hit`, engine/sprites.c y tablas del ROM): el `attack` del enemigo se copia a la tortuga como `hit`; los 7 bits bajos son la reaccion: 0-3/6 flinch, 4 derribo, 5 derribo de espaldas, 7 vuelo (8 de espaldas), 9 hielo, 10-11 electrocutado/quemado, 14-16/21 agarrado, 24 rayo de Shredder. `turtle_hit_speeds`: el derribo (4) tiene drift 0x500 / salto 0x400 y el vuelo (7/8) 0x800 / 0x600 (1,6x mas lejos, 1,5x mas alto). Ultima barra: siempre reaccion 7. Valores de attack: Rocksteady y Bebop (puño y carga) = 7, culatazo/bala/disparo = 0; Krang laser 7, puño 0x87; Granitor golpe 0, llamarada 0xB; Shredder rayo 0x98. Los golpes de jefe hacen 3 unidades = una barra entera, asi que en el arcade siempre agotan la barra (la regla "flinch mientras no se agote" no cambia nada con ellos).
- player.c/.h: nuevo `playerHitBarsFly` (= playerHitBarsKnockdown pero con vuelo): campo `Player.kdFly`, `PLAYER_KD_VX_FLY` 5 (vs 3) y `PLAYER_KD_Z_FLY` 52 (vs 35) en `volteoStep`. La muerte (playerEnterKO con empuje) siempre vuela. Los demas derribos quedan como estaban (el volteo medido en el video).
- Usan el vuelo: Rocksteady (contacto), Bebop (contacto), Krang (puño y rayos de la viga). Granitor/Tora/Shogun/Traag/Shredder/Frosty/escenario siguen con el derribo comun.
- NO se implemento (no se pudo confirmar sin MAME): la variante "de espaldas" (reacciones 5 y 8, animaciones distintas) y el golpe que agota barra de 1 unidad (el 3ro seguido derriba) para balas/disparos.
- NO compilado completo (gcc -fsyntax-only de player.c, rocksteady.c, bebop.c, krang.c OK) ni probado en consola. Cambio de struct Player: recompilar todo (clean); la lib de SGDK no cambia. Mirar: golpe de Rocksteady/Bebop/Krang -> la tortuga sale mas lejos y mas alto que con un derribo de foot soldier; la muerte tambien vuela mas; que no se salga de los limites del escenario ni quede trabada.

## 13/11 (8) - La llave hacia la pantalla (3 cuadros, foot_scale_throw)
- Pedido (Gustavo): cuando solo queda UN foot soldier morado en pantalla y se le hace la llave (agarre + tirarlo), justo antes de que salga despedido se limpia su sprite y se muestra un sprite de 3 cuadros muy grande (`foot_scale_throw.png`, misma paleta del morado) que da el efecto de tirarlo hacia la pantalla; al terminar se limpia.
- res/enemies.res (FAR, comprimido): `SPRITE foot_scale_throw "sprites/foot_scale_throw.png" 14 16 FAST 0` (336x128 = 3 cuadros de 112x128; ~30/38/96 tiles no vacios por cuadro, entra holgado una vez liberado el soldier de 13x13).
- enemy.c/.h: `scaleThrowOk` (solo el MORADO y solo si es el unico entrada no INACTIVE de la lista del nivel, `stageEnemies()`; en los niveles que no la usan, como el 2-1 o el 1-1, no pasa nunca), `scaleThrowStart/Step/Finish`. Se dispara en `thrownStep` en el instante en que se suelta de verdad (throwT >= 16; si le cortan la llave a la tortuga sigue el vuelo de siempre). Pasos: libera el sprite del soldier, suma el punto, agrega el sprite grande (paleta tomada del sprite del soldier, prioridad alta, `SPR_MIN_DEPTH`), cuadros a mano 6+6+10 ticks (`SCALE_THROW_TICKS`), centrado en el medio del cuerpo que se llevaba la tortuga, y al terminar lo libera, el soldier queda INACTIVE y suena `sfxBoom` (el golpe contra la pantalla). Mientras dura el enemigo sigue ocupando su lugar (DEAD, thrown 7): no entra nada nuevo ni se cierra la ola antes de tiempo. Sin lugar en VRAM el soldier desaparece sin animacion.
- NO compilado completo (gcc -fsyntax-only de enemy.c OK, declarando a mano el simbolo que genera rescomp) ni probado en consola. Hace falta recompilar con rescomp (genera `foot_scale_throw` en enemies.h). Mirar: ultimo morado de una ola + llave: el sprite grande aparece centrado donde estaba el soldier, 3 cuadros de menos a mas grande, y desaparece; con 2+ enemigos vivos la llave se ve como siempre; sin que quede trabada la ola ni queden tiles basura. Ajustes: tiempos (`SCALE_THROW_TICKS`), posicion vertical (`cy` en scaleThrowStep), sentido del sprite (no se espeja), sonido.

## 13/11 (9) - La llave hacia la pantalla: ahora detecta "el unico enemigo vivo" en cualquier nivel
- Reporte (Gustavo): compilo y nunca sale, siempre hace la llave normal.
- Causa probable: `scaleThrowOk` miraba la lista `stageEnemies()` de stage_level, que solo usan 3-1, 4-1, 5-1, 6-1, 7-1, Dojo y Nieve; el 1-1 y el 2-1 llevan su propia lista de enemigos, asi que ahi la condicion nunca se cumplia. (No lo pude probar: es lo que se ve en el codigo.)
- enemy.c: registro propio (`enemyReg`, 24 entradas): cada `updateEnemyN` anota su puntero y el frame (`enemyRegTouch`, antes del chequeo de sprite). `scaleThrowOk` da TRUE si es el morado y ningun otro enemigo registrado se actualizo en los ultimos 3 frames sin estar INACTIVE (los punteros de otros niveles quedan con marca vieja y no cuentan). Se saco la dependencia de stage_level.
- NO compilado completo (gcc -fsyntax-only de enemy.c OK) ni probado en consola.

## 13/11 (10) - La llave hacia la pantalla: ya no se queda trabada en el primer cuadro
- Reporte (Gustavo, captura del 1-2 con el sprite grande clavado en el cuadro 0).
- Causa: en `updateEnemyN` (estado DEAD) `thrown >= 3` va a `deathFlyStep` (la muerte del arcade usa thrown 3-6) y yo habia puesto la llave hacia la pantalla en `thrown = 7`: ese estado caia en `deathFlyStep`, que no lo conoce y no hace nada, asi que `scaleThrowStep` solo corria la vez que lo arrancaba `scaleThrowStart` y el enemigo quedaba ocupando el lugar para siempre.
- enemy.c: `if (e->thrown == 7) { scaleThrowStep(e); return; }` antes del `>= 3` en updateEnemyN.
- NO compilado completo (gcc -fsyntax-only de enemy.c OK) ni probado en consola. Mirar: los 3 cuadros corren (6+6+10 ticks), desaparece, la ola sigue.

## 13/11 (11) - La llave hacia la pantalla: el sprite se desplaza apenas mientras cae
- Pedido (Gustavo): que el sprite se mueva levemente en una direccion mientras "cae hacia la pantalla".
- enemy.c/.h: `scaleThrowStep` suma `-throwDir * throwT * SCALE_THROW_DRIFT` px al centro (SCALE_THROW_DRIFT = 1 px por tick, ~22 px en los 22 ticks): hacia donde iba a volar, o sea el lado contrario al que mira la tortuga. Para cambiar el sentido o la cantidad: el signo en scaleThrowStep / SCALE_THROW_DRIFT (agregar un termino en cy si se quiere tambien vertical).
- NO compilado completo (gcc -fsyntax-only de enemy.c OK) ni probado en consola.

## 13/11 (12) - La llave hacia la pantalla: solo en MEGA MODE
- Pedido (Gustavo): que solo este disponible en Mega Mode.
- enemy.c: `scaleThrowOk` devuelve FALSE con `dificultad == DIFICULTAD_ARCADE` (Mega Mode = el modo que no es Arcade, `DIFICULTAD_NORMAL`, como en enemySheetPalette/enemySheetDef). En Arcade Mode la llave sale siempre como en el arcade.
- NO compilado completo (gcc -fsyntax-only de enemy.c OK) ni probado en consola.

## 13/11 (13) - Sombra de las tortugas cuando saltan
- Reporte (feedback de un jugador): la sombra que se ve caminando desaparece al saltar y se pierde la referencia de profundidad.
- Causa: la sombra esta HORNEADA en el arte de las tortugas (gris, indice 4 de PAL1, ~27x6 px bajo los pies) y los frames del salto no la traen.
- Cambios: res/sprites/jump_shadow.png (64x8, 2 frames de 32x8: ovalo alargado grande y ovalo mas chico, indice 4 con la paleta de las tortugas) + `SPRITE jump_shadow ... 4 1 FAST 0` en chars.res. player.c: `jumpShadowUpdate` (al final de updatePlayer, con x/y/jumpZ de ese frame) crea el sprite mientras `state == STATE_JUMPING`, lo deja en la lane (no sube con jumpZ), elige frame por altura (`jumpZ >= JSH_HIGH_Z` = 40 -> frame chico), depth -y+1 (detras de la tortuga) y lo suelta al aterrizar o al ser golpeada en el aire. No se muestra en la patineta (playerSkateLift). Player.jumpShSpr (player.h), NULL en initPlayer. Ajustes en player.c: JSH_HIGH_Z, JSH_DX (corrimiento hacia atras, 6 px como la sombra horneada), JSH_DY (altura sobre la lane).
- NO compilado completo (gcc -fsyntax-only de player.c OK; rescomp no corrido) ni probado en consola. Mirar: que el ovalo aparezca bajo la tortuga al saltar y desaparezca al caer, que se achique en lo alto, que quede alineado con la sombra de caminar (si no, JSH_DX/JSH_DY), y que con 4 jugadores saltando juntos no falte VRAM/sprites. Hay que recompilar limpio (cambia la struct Player y chars.res).

## 13/11 (14) - Soldados: sin paredes invisibles y el golpe seco suena "PAF"
- Reporte (feedback de un jugador): los soldados chocaban contra paredes invisibles (los bordes de la pantalla con la camara clavada) y sonaba el "Ow" (boss_hit), que es solo de los jefes. En el arcade solo chocan contra paredes/obstaculos reales; si no hay nada visible que los frene salen volando fuera de la pantalla. El sonido del choque tiene que ser un "PAF" fuerte.
- Cambios (enemy.c): `flyWall` queda siempre en FALSE (los dos lugares donde se calculaba con `enemyScreenWalls`); `enemySetScreenWalls` se conserva (los niveles lo siguen llamando) pero ya no hace nada. Las paredes reales del nivel (`enemyMaxX`: borde del nivel y la pared diagonal del 1-1) se siguen respetando. El choque contra ellas ahora suena `hit_foot_sfx` (prio 15) en vez de `boss_hit`.
- NO compilado completo (gcc -fsyntax-only de enemy.c OK) ni probado en consola. Mirar: tirar un morado con la llave cerca del borde de la pantalla con la camara clavada (jefe 1-1, 2-1, etc.): tiene que salir volando fuera de pantalla y explotar al caer, sin pegarse a un borde. En la pared diagonal del 1-1 sigue pegandose, ahora con el golpe de soldado.

## 13/11 (15) - La llave del final del combo tiene cooldown de 4,5 s
- Pedido (feedback): despues de hacer la llave tiene que pasar un rato (4-5 s) para poder volver a hacerla.
- Cambios (player.c/.h): `Player.throwCd` (u16, 0 en initPlayer, baja 1 por frame al principio de updatePlayer); `PLAYER_THROW_CD_F` = 270 (4,5 s a 60 Hz). En `arcNext`, la llave solo se intenta si `throwCd == 0`; al hacerla se arma el cooldown. Con el cooldown activo el golpe final del combo sale normal (A3/KICK/A4 segun el paso), sin cortar el combo.
- NO compilado completo (gcc -fsyntax-only de player.c OK) ni probado en consola. Mirar: hacer la llave y volver a hacer el combo enseguida (tiene que salir el golpe final normal); a los ~4,5 s la llave vuelve. El cooldown es por jugador y se reinicia al empezar el nivel. En PAL (50 Hz) dura 5,4 s.

## 13/11 (16) - Patada voladora: 1/3 de vida y derriba; giro de lo alto = KO
- Pedido (feedback): la patada voladora normal le saca 1/3 de la vida a un soldier y lo tira al piso (en el arcade es el "control de multitud": 3 patadas lo matan). El ataque aereo mas alto (el giro con arma, JUMPKICK_SPIN) mata de una a los soldados comunes, con el mismo dano que el especial. Los jefes y las unidades especiales reciben el mismo dano pero se quedan parados (solo el retroceso/pausa corto de siempre).
- Cambios: enemy.c/.h: `enemyPlayerDamage(e, p, &knock)` decide el dano (especial y giro: ENEMY_HP; patada voladora: 1 y cuenta en `Enemy.kickHits`, a la 3ra (`ENEMY_KICK_HITS`) mata; el resto: 1). `enemyKnockdown`: derribo NO letal con state HURT y `thrown == 8` (vuela corto hacia atras con la pose de la caida de la muerte, queda tirado `ENEMY_KNOCK_LIE_T` = 40 ticks, se para en CHASE con `ENEMY_KNOCK_RISE_INV` de invulnerabilidad; `knockStep` en updateEnemyN antes de la rama DEAD). Solo se derriba a morado, naranja, blanco, cuchillo y amarillo (`enemyCanKnock`); martillo, lanza, pistola y abanico reciben el dano sin caer. Los 5 bucles de golpe a soldados (stage_level.c, scenes.c x2, level2_1.c, level8_1.c) usan `enemyPlayerDamage` y llaman a `enemyKnockdown` si queda vivo. player.c/.h: `isPlayerSpinAttack`. Nuevos campos en Enemy (kickHits, knockPh): recompilar limpio.
- NO compilado completo (gcc -fsyntax-only de enemy.c, player.c, stage_level.c, scenes.c, level2_1.c, level8_1.c OK) ni probado en consola. Mirar: patada voladora a un soldado comun (cae, se para, la 3ra lo mata); patada a un grupo (cada uno cae); giro alto (mata de una); con 2 jugadores; que un derribado no se quede colgado (nivel que espera "todos muertos"); jefes sin cambios (todavia NO se les toco el dano de la patada). El soldier derribado reusa la pose de la caida de la muerte (no hay cuadro de "levantarse": se para de golpe).

## 13/11 (17) - El especial cuesta 2 barras de vida (Mega Mode)
- Pedido (feedback): el especial (B+C o el boton solo) le saca 2 barras de vida al jugador.
- Cambios (player.c/.h): `startSpecial` (lo usan B+C, B+C tardio, el boton A y el giro de Raph) resta `PLAYER_SPECIAL_COST` = 2 barras, nunca deja menos de 1 (con 2 baja solo 1, con 1 no cuesta). Solo en Mega Mode: en Arcade Mode no cuesta, como el arcade.
- NO compilado completo (gcc -fsyntax-only de player.c OK) ni probado en consola. Mirar: la barra del HUD baja al disparar el especial; con poca vida nunca lo mata. Si se quiere tambien en Arcade Mode, sacar la condicion `dificultad != DIFICULTAD_ARCADE`.

## 13/11 (18) - Derribo de la patada voladora: el blanco, el cuchillo y el amarillo caian con la chispa de la explosion
- Reporte (Gustavo): el blanco, al caer despues de la patada voladora, mostraba un cuadro con el comienzo de una explosion. Pregunta: "puede ser que no tenga un cuadro sin eso?".
- Causa: si. En las hojas del BLANCO, el CUCHILLO y el AMARILLO el cuadro 0 de la fila de muerte trae una chispa encima del cuerpo y el 1 un flash grande (la explosion empieza al aterrizar, esta bien para la muerte); no hay ningun cuadro de "tirado" limpio. El morado y el naranja SI lo traen (cuadro 1) y esos estaban bien. El derribo (13/11 (16)) reusaba esos cuadros.
- Cambios: `tools/add_knock_row.py` agrega una fila al final de las 5 hojas (foot_soldier_white_gen/mega, foot_soldier_knife_gen/mega, Foot_Soldier_Yellow_boomerang) con UN cuadro: el cuadro 0 de la muerte con la chispa borrada (se detecta el disco de la chispa por los colores que no son del cuerpo y se rellena con el cuerpo vecino; es idempotente). Filas nuevas: WHITE_ANIM_KNOCK 15, KNIFE_ANIM_KNOCK 13, YELLOW_ANIM_KNOCK 18 (enemy.h). enemy.c: `enemyKnockAnim` (devuelve -1 si el tipo no la tiene, o si la hoja es vieja) y el derribo (`enemyKnockdown`/`knockStep`) la usa para volar y para quedar tirado; el morado y el naranja siguen con su cuadro 1. La muerte NO cambia (sigue explotando como antes).
- Probado: rescomp compila las 5 hojas con la fila nueva (animation 15/13/18 frame0). NO compilado completo (gcc -fsyntax-only de enemy.c OK) ni probado en consola. Mirar: derribar con patada voladora a un blanco, uno de cuchillo y uno amarillo: tiene que verse el cuerpo tirado sin chispa; el relleno de la zona de la chispa es automatico y puede verse algo mas plano que el resto del cuerpo (si molesta, retocar el cuadro 0 de la fila nueva a mano en los PNG). Si se vuelve a correr un generador de hojas (gen_foot_white*.py, gen_foot_knife.py...) hay que correr de nuevo tools/add_knock_row.py.

## 13/11 (19) - La llave hacia la pantalla: cualquier soldier de la paleta del morado, al azar
- Pedido (Gustavo): ahora que la llave tiene cooldown, que "Lanzar hacia la pantalla" se pueda con cualquier foot soldier purple (incluidos lanza y martillo), pero al azar: no siempre hacia la pantalla, tambien puede ser hacia el otro lado.
- Cambios (enemy.c/.h): `scaleThrowOk` ya no exige que sea el ultimo enemigo: vale para morado, lanza y martillo (comparten la paleta del morado; el cuadro grande usa la linea de paleta del propio soldier) y tira el dado una vez al soltarlo: `SCALE_THROW_PCT` = 50 % hacia la pantalla, el resto vuela hacia atras como siempre. Con otros enemigos en pantalla puede faltar VRAM para los 224 tiles del cuadro grande, asi que se comprueba ANTES de sacar el sprite del soldier (`SPR_getFreeVRAM() + tiles del soldier >= foot_scale_throw.maxNumTile`); si no alcanza, vuela hacia atras. Se borro el registro de enemigos (`enemyReg`, que solo servia para detectar al ultimo). Sigue solo en Mega Mode.
- NO compilado completo (gcc -fsyntax-only de enemy.c OK) ni probado en consola. Mirar: la llave a morado/lanza/martillo con varios enemigos en pantalla: ~la mitad salen hacia la pantalla (3 cuadros y desaparece, +1 punto) y la otra mitad vuela hacia atras; que con muchos enemigos/sprites no se vea basura ni falte el cuadro (si falta VRAM debe volar hacia atras). Para cambiar la proporcion, SCALE_THROW_PCT en enemy.h.

## 13/11 (20) - Version 0.5.4
- Pedido (Gustavo): subir el numero de version a 0.5.4.
- Cambios: `GAME_VERSION` en src/scenes.c pasa de "0.5.3" a "0.5.4" (titulo del menu y nombre de la ROM de `check_edition.py`/los .bat). Incluye lo de 13/11 (13) a (19): sombra de salto, feedback de combate, derribo sin chispa y la llave hacia la pantalla al azar.
- NO compilado ni probado. Mirar: que el menu de titulo diga VERSION 0.5.4 y que la ROM salga como tmnt_megadrive_port_0.5.4_full.bin.

## 13/11 (21) - La llave hacia la pantalla tambien con el foot soldier naranja
- Pedido (Gustavo): sumar `foot_scale_throw_orange.png` (el cuadro grande para el naranja, el del arma), con la misma paleta que el morado; si se podia, resolver el cambio de colores por codigo para no cargar otro grafico.
- Decision: se carga el grafico. Comparados los dos PNG, solo cambian dos indices (2 -> 10 y 3 -> 9: el traje morado por el naranja), todo en la misma paleta PAL2. Por codigo solo se podria intercambiar esas entradas de PAL2 mientras dura la animacion (~22 frames), y como PAL2 la comparten TODOS los soldados, los demas morados/naranjas en pantalla cambiarian de color un instante (y un fundido en ese momento dejaria la paleta mal). El segundo grafico pesa ~2,4 KB empaquetado (0,05 % de la ROM; medido con rescomp: 4592 bytes los dos), asi que no vale la pena el riesgo. Si igual se prefiere el truco de la paleta, se puede.
- Cambios: res/enemies.res (`SPRITE foot_scale_throw_orange ... 14 16 FAST 0`, FAR como el otro); enemy.c: `scaleThrowDef` elige el grafico por tipo, `scaleThrowOk` acepta `ENEMY_TYPE_FOOT_SOLDIER_ORANGE` (mismo dado SCALE_THROW_PCT, solo Mega Mode) y la comprobacion de VRAM y el alta del sprite usan el de cada tipo.
- NO compilado completo (rescomp de los dos PNG OK; gcc -fsyntax-only de enemy.c OK) ni probado en consola. Mirar: la llave a un naranja en Mega Mode: la mitad de las veces sale hacia la pantalla con el traje naranja (3 cuadros), sin cambiar el color de otros soldados; el resto vuela hacia atras como siempre. Hay que correr check_mapper.

## 13/11 (22) - La llave hacia la pantalla tambien con el blanco (espada) y el del cuchillo
- Pedido (Gustavo): un spritesheet como foot_scale_throw pero con la paleta del foot soldier blanco, para que tambien salga con los de cuchillo y espada ("asi ya tendriamos a todos").
- Cambios: `tools/gen_scale_throw_white.py` genera `res/sprites/foot_scale_throw_white.png` (336x128, mismos 3 cuadros) a partir de foot_scale_throw.png, remapeando los indices a la paleta del blanco (PAL3, foot_soldier_white.palette): traje 2 -> 3 (azul oscuro), luz del traje 3 -> 12 (gris claro), piel/manos 5,6,7 -> 6,7,8; grises y negro igual. `SPRITE foot_scale_throw_white ... FAST 0` en enemies.res (~2,4 KB). enemy.c: `scaleThrowDef` devuelve este grafico para WHITE y KNIFE y `scaleThrowOk` los acepta (mismo dado SCALE_THROW_PCT, solo Mega Mode). La linea de paleta sale del propio soldier (PAL3), asi que no hay cambios de CRAM.
- NO compilado completo (rescomp del PNG OK, 2428 bytes; gcc -fsyntax-only de enemy.c OK) ni probado en consola. Mirar: la llave a un blanco de espada y a uno de cuchillo (cloaca/nivel 3 y 7, donde PAL3 tiene la paleta del blanco): colores del soldier tirado hacia la pantalla. La luz del traje (gris claro) es una eleccion: otras opciones probadas eran 4 (azul vivo), 11 (blanco) y 14 (gris oscuro); se cambia en MAP[3] del script. Faltan sin este efecto: amarillo (boomerang), pistola y abanico. Correr check_mapper.

## 13/11 (23) - La llave hacia la pantalla con el amarillo, el de la pistola y el del abanico
- Pedido (Gustavo): para la pistola y el abanico usar el sprite del naranja; el del amarillo, generarlo.
- Cambios: pistola (GUN) y abanico (FAN) usan `foot_scale_throw_orange` (van en PAL2 con indices del naranja). El amarillo: `foot_scale_throw_yellow.png` (generado, PAL2 con la paleta del morado): traje 2 -> 7 (dorado) y 3 -> 6 (amarillo), manos 7 -> 5 y 5 -> 4 (crema, como la piel de su hoja). El script de recolor pasa a `tools/gen_scale_throw_recolor.py` (genera el blanco y el amarillo; antes `gen_scale_throw_white.py`). enemies.res: `SPRITE foot_scale_throw_yellow ... FAST 0` (~2,4 KB). enemy.c: `scaleThrowDef` y `scaleThrowOk` suman YELLOW, GUN y FAN: ahora la llave hacia la pantalla puede salir con todos los foot soldiers (morado, lanza, martillo, naranja, pistola, abanico, blanco, cuchillo y amarillo), al azar (SCALE_THROW_PCT) y solo en Mega Mode.
- NO compilado completo (rescomp del PNG amarillo OK, 2426 bytes; gcc -fsyntax-only de enemy.c OK) ni probado en consola. Mirar: la llave a un amarillo (traje dorado, manos crema), a uno de pistola y a uno de abanico (traje naranja); que el dibujo no se vea raro con las poses de esos tipos (posicion centrada en su cuerpo). Correr check_mapper.

## 13/11 (24) - Garage: las puertas de la camioneta TCRI, mas cerca del arcade
- Pedido: revisar el port de PC y ver si se puede mejorar como se abren las puertas de la camioneta estacionada del Garage.
- Lo que hace el arcade (src/objects/states.c, kind 1B double_door, "two doors of area 4 that swing open to let out two Foot soldiers"): double_door_wait espera a que la puerta entre en pantalla (screen_x < 0x100); entonces, EN EL MISMO FRAME, arranca su animacion de 2 cuadros, suena el efecto 0x3F, dibuja el bloque "puertas pateadas" y suelta los dos objetos de las hojas (X +-0x10); cuando termina la animacion, double_door_open deja dibujado el hueco abierto. No hay rutina de "puerta de camioneta" aparte, y las tablas (animacion, tiempos, bloques) salen de la ROM, que no esta en el repo: los tiempos exactos no se pueden leer.
- Comparado con 31/10 (4 cuadros de variante de fondo, hojas que giran y quedan abiertas a los lados = truck_door.png, dos morados): la estructura ya era la misma. Faltaban dos cosas: el arcade abre de golpe y con sonido; la nuestra esperaba 5 frames antes del primer cuadro y era muda.
- Cambios (src/level4_1.c, lvl41Special): al llegar la oleada del SP_TRUCK, el primer cuadro de la apertura (variante 1) se pone en el acto y suena el portazo (krang_drop_sfx, el golpe pesado que ya usa Krang; el 0x3F del arcade es el mismo efecto que suena cuando los jefes aterrizan). La apertura dura 5 frames menos. Salida de los soldiers, tiempos de las demas variantes y el repetir de la oleada igual que antes.
- No toque: el disparo por posicion (el arcade abre al entrar la puerta en pantalla; aca abre cuando la oleada de x 415 la alcanza, con la camara ya clavada en 235 y la camioneta a la vista) ni piezas voladoras (las hojas del arcade son objetos que giran, no vuelan; ya las hacemos con el fondo).
- NO compilado completo (solo gcc -fsyntax-only de level4_1.c, limpio) ni probado en consola. Mirar: que las puertas arranquen de golpe con el portazo, que el sonido no tape el VO/hit de ese momento y que el volumen del golpe no sea excesivo (prioridad 14, canal PCM 3).

## 13/11 (25) - Krang: el "I'm invincible!" de la cabeza no sonaba (lo pisaba la 1ra explosion)
- Reporte: el voice over de Krang al ser derrotado ("I'm invincible!", krang_speech_vo) no suena.
- Causa: en el frame en que termina KRANG_DEATH, krangUpdate llama boomsChain (la 1ra de las 4 explosiones con espera 0) y headSpawn (la voz, CH2 prioridad 15); a continuacion level9_1 llama krangShotsUpdate -> boomsUpdate -> boomStart(0) -> sfxBoom, que prueba CH2 con prioridad 12. XGM2_playPCMEx solo rechaza si el canal figura como ocupado con prioridad mayor, y el bit de estado lo pone el Z80 en su propio ciclo (el mismo problema que ya documenta boss_vo.c con el XGM2_stop): en el mismo frame todavia figura libre, la explosion pasa y escribe sobre los argumentos del canal 2: la voz se pierde. Las otras 3 explosiones llegan ya con el canal ocupado y caen a CH3; el resto (shredder_laugh, golpes a CH3, musica detenida) no la corta: la cabeza flota 240 frames y la voz dura 116.
- Cambios (src/krang.c): voGuard (SAY_T + 8 frames, se arma en headSpawn, baja en boomsUpdate, se pone en 0 en krangInit); mientras vale, boomStart toca la explosion directo por CH3 (prioridad 15, la misma de antes en el fallback) en vez de sfxBoom. Fuera de esa ventana todo igual.
- NO compilado completo (solo gcc -fsyntax-only de krang.c, limpio) ni probado en consola. Mirar: matar a Krang y que se oiga "I'm invincible!" con las explosiones de fondo (si las explosiones quedan bajas por CH3 junto al golpe, es por el canal). Si aun asi no suena, el siguiente sospechoso seria el XGM2_stop() del golpe final todavia en curso: se puede mover la voz a CH1.

## 14/11 - Dojo (5-2): el lancero que se iba por la derecha y quedaba inmatable (reporte de ZeroVolt, 0.5.3)
- Reporte (Mega Drive 2 PAL VA0, Evergenesis V3; tambien en Kega Fusion): en el tramo de las canas un lancero camina hacia la derecha, sale de pantalla y "reaparece" a la izquierda; si se llega a la parada obligatoria ANTES de que salga, pasa a quedar en el medio de la pantalla caminando en el lugar hacia la izquierda, inmatable, y el nivel no avanza. Se reproduce corriendo a la derecha con patadas voladoras.
- Causa (por lectura del codigo, no reproducido): enemyMaxX() solo conoce el final del NIVEL (levelW - w); la cota de camara existia solo a la IZQUIERDA (enemyMinX: el centro de la lanza/pistola/abanico no sale de camara). Los de arma guardan distancia (KEEP/SIDE/CIRCLE/BACKOFF del arcade) y, con la tortuga cerca del borde derecho, retroceden o rodean hacia la derecha SIN limite: se van 400+ px fuera de pantalla. El sprite usa X de 9 bits en el VDP, asi que a mas de ~384 px de la camara se dibuja del otro lado ("reaparece a la izquierda") y a ~700 px cae en el medio. Con la camara clavada la tortuga no puede ir mas alla del borde y no lo alcanza (inmatable); como sigue con paVx != 0 pero clampeado contra el final del nivel, anda "en el lugar" mirando a la tortuga.
- Cambios (src/enemy.c): enemyChaseMaxX() = enemyMaxX() mas el borde derecho de la camara (centro a 8 px adentro para naranja/amarillo/pistola/abanico/lanza; borde izquierdo de la celda en el borde para el resto); no rige en SPAWNING. Se usa en el movimiento de persecucion (la IA del arcade, purpleArcadeChase, y la persecucion vieja) y, si un soldier ya quedo pasado el borde (partida en curso en ese estado), se lo trae de vuelta. Caidas, vuelos y lanzamientos siguen con enemyMaxX (las paredes del nivel).
- Efecto colateral: en todos los niveles esos soldiers ya no se van caminando por la derecha de la pantalla (antes solo lo evitaba la izquierda).
- NO compilado completo (solo gcc -fsyntax-only de enemy.c, limpio) ni probado en consola. Mirar: reproducir el caso (correr con patadas voladoras hasta la parada del tramo de las canas con el lancero todavia caminando a la derecha); que el lancero/pistola/abanico no se vayan de camara y que al entrar por la derecha no den un salto de posicion al terminar de entrar.

## 14/11 (2) - Foot soldiers: la muerte vuela y se desliza la mitad (reporte de ROBOT-RANDOM, 0.5.3)
- Reporte (Genesis Model 1 VA3 NTSC, Everdrive MD v2.6): los soldiers que mueren "se deslizan lejisimos, a veces fuera de pantalla, como en una cinta"; pedia que fuera la mitad.
- Revision: las cifras del port son las medidas de la ROM (08/11): vx 1152 (4,5 px/f), freno 8, ~32 frames de vuelo = ~128 px, y tirado 25 frames con freno 16 = ~67 px; total ~195 px (~253 con el especial, que es invento nuestro). Contra la decompilacion: enemy_hit manda a todo golpe que mata por enemy_killed_back/forward (mismo arco), enemy_landed no frena. Salir de pantalla es el efecto de haber sacado las paredes invisibles (13/11, pedido de otro tester). Gustavo eligio acortar a la mitad igual.
- Cambios: enemy.h: ENEMY_KILL_VX_Q 1152 -> 576, ENEMY_KILL_VX_SPECIAL_Q 1408 -> 704 y constantes nuevas ENEMY_DEATH_DRAG_Q 4 (arcade 8) y ENEMY_DEATH_LIE_DRAG_Q 8 (arcade 16): mismos tiempos de vuelo/tirado, la mitad de distancia (~98 px; ~125 con el especial). enemy.c: la muerte (deathFlyStep, casos 3 y 6) usa los frenos nuevos; el derribo de la patada voladora (0.5.4, ENEMY_KNOCK_*) y la llave siguen con ENEMY_KILL_DRAG_Q / ENEMY_LIE_DRAG_Q / ENEMY_THROWN_* como estaban. Para volver al arcade: 1152 / 1408 y frenos 8 / 16.
- NO compilado completo (solo gcc -fsyntax-only de enemy.c, limpio) ni probado en consola. Mirar: matar un soldier con un golpe comun y con el especial: que no cruce media pantalla y que contra el borde no se vea raro; recompilar todo (cambia enemy.h).

## 14/11 (3) - Sombra del salto: mal puesta en el 2-1 (y en el 8-1) por la camara vertical
- Reporte (con 2 capturas): en el 2-1 la sombra del salto aparece mucho mas abajo (en la captura, al pie de la pantalla) o mucho mas arriba de donde deberia.
- Causa: jumpShadowUpdate (13/11) se ubicaba con stageCamY, la camara vertical de stage_level. El 2-1 (level2_1.c) y el 8-1 (level8_1.c) tienen la suya (cameraY / camY, scroll vertical del fondo) y NO tocan stageCamY, que ahi vale 0; la tortuga se ubica bien porque esos niveles la vuelven a poner a mano despues de updatePlayer (playerSetSpritePos con su camara), pero la sombra no.
- Cambios (res/player.c): playerSetSpritePos (el que usan todos esos niveles para ubicar a la tortuga con SU camara) ahora tambien ubica la sombra (jumpShadowFollow: x desde sx, pies = sy + PLAYER_FOOT_OFFSET + playerDrawZ, menos JSH_DY). Sirve igual para el stage_level (que reubica tras mover la camara: antes la sombra iba un cuadro atrasada), 9-1 y cualquier nivel con camara propia. jumpShadowUpdate sigue creandola/soltandola/cambiando el cuadro.
- NO compilado completo (solo gcc -fsyntax-only de player.c, limpio) ni probado en consola. Mirar: saltar en el 2-1 en varias alturas del recorrido (camara arriba y abajo) y en el 8-1: la sombra debe quedar bajo los pies, en la lane. Recompilar todo (cambia res/player.c).

## 14/11 (4) - Technodrome (8-1): sin soldiers en la zona de las columnas con laser, y las columnas mas rapidas
- Pedido (Gustavo): hay una pequena ralentizacion en la parte de las columnas que lanzan rayos del nivel del arcade (Technodrome, 8-1). Desactivar el spawn de los foot soldiers y que las columnas se muevan mas rapido.
- src/level8_1.c (topWaves): comentadas las 3 oleadas de la zona de las columnas (x 540: 4 blancos con la camara clavada en 360; x 760: 3 morados por el hueco de la puerta; x 820: blancos y lanzas). Quedan la primera (x 200, antes de las columnas) y la de x 1460 (despues, pasados los tubos). Sin la de x 540 ya no se clava la camara en 360: las columnas se activan por posicion de pantalla (thPillarsUpdate) y no dependen de ella; nada del nivel usa los indices de las oleadas (solo topIdx + 1 < TOP_WAVES). Para volver: descomentar las 3 lineas.
- src/techno_hazards.c (thTechnoPillars): velocidad en profundidad x1,75: 11 / 16 / 14 -> 19 / 28 / 24 (Q4: 0,69 / 1,0 / 0,875 -> 1,19 / 1,75 / 1,5 px/f); la 2da sigue siendo la mas rapida. La tabla es solo del Technodrome (la fabrica usa otra).
- NO compilado completo (gcc -fsyntax-only de level8_1.c y techno_hazards.c, limpio; queda sin usar la macro D, solo aviso) ni probado en consola. Mirar: que la ralentizacion desaparezca, que las columnas no se vean demasiado rapidas para esquivar los lasers, y que sin esas oleadas el tramo no quede vacio de mas.

## 14/11 (5) - Technodrome (8-1): la camara se traba con las columnas y se destraba al romperlas; despues, los 3 morados por la puerta
- Pedido (Gustavo, con captura): que la pantalla se trabe en la posicion de la captura (las 3 columnas a la vista), que se destrabe al "matar" las columnas, que avance hasta una posicion donde solo se vea la ultima columna muerta, se vuelva a trabar y salgan los 3 foot soldiers por la puerta como antes.
- Medido en la captura: columnas a x de pantalla ~178/230/285 con mundo 560/614/668 -> camara ~380 (antes 360).
- src/level8_1.c: L8_PIL_TRIG 500 (pies del lider) / L8_PIL_LOCK 380: al llegar, camLockX = 380 (o la camara si ya la paso) mientras haya columnas en pie; al romperse las 3 (thPillarsAllDead) se suelta (camLockX = -1, una sola vez: pilHold / pilDone) y la camara sigue libre. La linea que suelta la camara al terminar la oleada anterior (spawned y alive == 0) ahora respeta pilHold. Oleada de la puerta (x 760, 3 morados D, D, D) restaurada con lockX 632 (antes 600): con camara en 632 la ultima columna (x 668) queda en x 36 de pantalla y la anterior (614, borde derecho 630) ya no se ve; la puerta (x 784) queda en x 136-167. La oleada de x 540 (4 blancos) sigue sacada (la traba de las columnas la reemplaza) y la de x 820 (blancos y lanzas) sigue desactivada, como pidio Gustavo por el rendimiento; ambas quedan comentadas.
- src/techno_hazards.c/.h: thPillarsAllDead() (todas las de la tabla de thInit rotas: 4 golpes cada una).
- Sin soldiers hasta la puerta: la camara trabada no deja pasar de x ~636, asi que la oleada de x 760 no se dispara hasta que se rompen las columnas.
- NO compilado completo (gcc -fsyntax-only de level8_1.c y techno_hazards.c, limpio) ni probado en consola. Mirar: que la camara se trabe con las 3 columnas como en la captura, que se suelte con la 3ra rota (y no antes), que al avanzar quede en 632 con solo la ultima columna a la vista y salgan los 3 morados por la puerta; si hay un jugador congelado/KO, que no quede trabado.

## 14/11 (6) - Technodrome (8-1): parpadeo de paleta entre #CECECE y #001063
- Pedido (Gustavo): una segunda animacion de paleta que alterne el #CECECE (indice 7) y el #001063 (indice 2) del mapa.
- Revision: los dos indices casi solo aparecen en la fila 0 de bloques del mapa (la franja del techo) y en un tramo del pozo (bloques x 16-18, y 10); no tocan los grises del piso ni las paredes. 7: ~21 mil px, 2: ~19 mil px de todo el mapa.
- src/level8_1.c (techPalStep): cada TP_SWAP_T = 12 frames los dos colores se intercambian (7 <-> 2). Va en el mismo PAL_setColors de 16 colores que ya se manda por DMA_QUEUE: sin tiles ni DMA extra. Para cambiar el ritmo: TP_SWAP_T.
- NO compilado completo (gcc -fsyntax-only de level8_1.c, limpio) ni visto en pantalla. Mirar: que el techo parpadee y que no cambie nada que no deba (si algun detalle del fondo usa esos mismos indices, se va a ver).

## 14/11 (7) - Technodrome (8-1): la puerta de los foots se abre antes de que salgan
- Pedido (Gustavo): nuevo spritesheet res/images/lvl_8_techno/door_technodrome_foots.png (5 cuadros de 32x63, puerta que se abre) para montarlo sobre el hueco de la pared de arriba. Antes de que salgan los foots se ejecuta la animacion una vez, con el sonido de la capsula del taladro, y despues el sprite se descarta.
- tools/gen_techno_door_foots.py (nuevo): del PNG de Gustavo (queda intacto) saca res/images/lvl_8_techno/techno_door_foots.png: 160x64 (rescomp pide alto multiple de 8: se agrega una fila transparente ABAJO) y colores pasados a los indices de pal_techno (el sprite va en PAL0): #001063 -> 2, #63526B -> 8, #736B7B -> 14, transparente -> 0. Los 3 colores son estaticos salvo el 2, que intercambia con el 7 en el parpadeo del techo (14/11 (6)): la puerta late junto con el mapa.
- res/level8_1.res: SPRITE techno_door_foots 4x8 tiles, 1 animacion de 5 cuadros, time 0 (lo avanza el codigo). rescomp de prueba: ~0,9 KB en ROM.
- src/level8_1.c: el hueco (x 768-799, y 48-110: justo 32x63, el sprite va con la esquina en 768,48) trae la puerta cerrada como sprite detras de todo (SPR_MAX_DEPTH), creado al acercarse la camara (x 400) y oculto mientras no entre en pantalla (X del VDP de 9 bits, igual que doorSpr). Cuando arranca la oleada de la puerta (x 760, la de los 3 morados): suena capsule_door_sfx (CH3, prio 15, como en el jefe), 12 cuadros cerrada, cuadros 1-4 de a 12 cuadros (L8_FDOOR_STEP), 16 abierta (L8_FDOOR_HOLD) y se suelta el sprite; recien ahi sale el 1er foot (el spawn por la puerta espera mientras footDoorSt sea 1 o 2). Total ~1,3 s. Sin VRAM para el sprite: los foots salen directo, sin animacion. Se suelta tambien al irse del tramo de arriba y al salir del nivel.
- NO compilado completo (gcc -fsyntax-only de level8_1.c, limpio; rescomp del sprite solo, OK) ni probado en consola. Mirar: que la puerta cerrada se vea bien sobre el hueco (sin costuras con el mapa ni la fila de abajo), que la animacion termine cuando el sonido ya esta bien avanzado y los tiempos (L8_FDOOR_*) se sientan bien, que el sprite desaparezca y salgan los 3 morados, y que el parpadeo del techo (indice 2) no se vea raro en la puerta.

## 14/11 (8) - Voltereta contra la pared (el movimiento del arcade) para Leo, Mike, Don y Raph
- Pedido (Gustavo): agregar la voltereta que el arcade hace contra ciertas paredes (6 cuadros: 0 apoyada en la pared, 1-4 vuelta de espaldas en el aire, 5 pisando el piso) a la hoja de Leo (ya con los colores bien) y, desde turtle_flip.png (4 filas), a Mike, Don y Raph ajustando su paleta. Con capturas marcando donde el arcade lo permitia; mirar el port de PC por mas datos.
- Arte: tools/add_flip_row.py (nuevo) recorta los 6 cuadros de res/sprites/leo_flip.png / turtle_flip.png, borra la sombra gris del cuadro 5, los pasa a la paleta compartida de las tortugas (tablas de color por tortuga; Mike con plastron/mascara naranja, Don violeta, Raph rojo) y los escribe como la fila 31 (ANIM_WALL_FLIP) de res/sprites/players/{leo,mike,don,raph}_new_13x13.png (ahora 3328 px de alto; cuadros alineados por pies). rescomp de las 4 hojas: OK, 32 animaciones, la 31 con 6 cuadros; ROM +~30 KB.
- Port de PC (turtles.c, turtle_jump_top / turtle_wall_jump): se engancha si esta a >= 0x40 px del piso, en el salto, sin golpe en el aire, empujando hacia una pared que toca (bit del mapa del piso). Queda apoyada 8 cuadros, despues cae alejandose 3 px/cuadro (0x300) con gravedad 0x28 (40 en Q8) desde velocidad 0, sin control, y aterriza mirando a la pared. Las paredes salen del mapa del piso (ROM): NO estan en el repo del port.
- res/player.h/.c: ANIM_WALL_FLIP = 31 + playerHasFlipAnim (Slash y hojas viejas no la tienen: no vuela). Campos flipPhase/flipT/flipSide. Constantes PLAYER_FLIP_* (altura 64, apoyo 8, vx 3, gravedad 40, 7 cuadros de reloj por cuadro de la vuelta, toque 10 px). Gancho en STATE_JUMPING (fase 1 apoyada, fase 2 en el aire) y una SONDA por nivel: playerSetWallProbe(fn) -> +1/-1/0 segun la pared; ayudas playerWallBySpans (tramos de X de pies; con el tope caminable la pared es el borde de adelante) y playerEndWallProbe (pared diagonal del 1-1). clearSceneEx la apaga; si un golpe corta la voltereta se restauran la animacion y el loop.
- Zonas (medidas con template matching de tus capturas contra los fondos; X de mundo de pies): 2-1 tramos 830-880, 1021-1049, 1603-1651, 2488-2523 (src/level2_1.c; en todos el tope caminable sube con X, y la pared existe solo donde el borde de adelante esta mas abajo que la lane de la tortuga); sewer 1127-1187 (level3_1.c) y fabrica 1956-2001 (level7_1.c) por los campos nuevos StageLevel.flipSpans/flipN; 1-1 la pared diagonal (scenes.c); 1-2 pared derecha desde x 372 (scenes.c). Technodrome (sala de Traag): SIN zona todavia, no hay captura para medirla.
- NO compilado completo (gcc -fsyntax-only de player.c, level2_1.c, stage_level.c, level3_1.c, level7_1.c y scenes.c, limpio; rescomp de las 4 hojas, OK) ni probado en consola. Mirar: que enganche solo saltando alto (>= 64 px) y empujando contra esas paredes; que el cuadro 0 quede pegado a la pared (espejado si la pared esta a la izquierda: hoy todas las zonas son a la derecha) y el 5 pise el piso; PLAYER_FLIP_FRAME_T / PLAYER_FLIP_TOUCH para afinar; colores de Mike/Don/Raph; que no salga en 1-1/1-2 con la camara scrolleando antes de la pared; check_mapper (ROM +30 KB, NEAR <= 3 MB).

## 14/11 (9) - Voltereta de pared: diagnostico en pantalla (no se activaba en el 1-1 ni en el 1-2)
- Reporte (Gustavo): la voltereta no se activa ni en el 1-1 ni en el 1-2. Leyendo el codigo (gancho en STATE_JUMPING, sondas, hojas con 32 animaciones) no encuentro la causa, asi que res/player.c trae una lectura TEMPORAL en pantalla (PLAYER_FLIP_DEBUG 1): mientras salta el P1, en la linea 3 muestra pr (hay sonda), an (la hoja tiene la voltereta), z (altura), k (golpe en el aire), w (que dice la sonda: 1 pared a la derecha, 0 nada, 9 sin sonda), x (X de los pies) y d (pad: 1 derecha, 2 izquierda).
- NO compilado completo (gcc -fsyntax-only de player.c, limpio) ni probado en consola. Mirar: saltar contra la pared del final del 1-1 / 1-2 empujando a la derecha y pasar el texto que sale. Se apaga con PLAYER_FLIP_DEBUG 0.
- (misma tarde) El texto no se vio: va en BG_A y scrollea con la camara, puede quedar fuera de pantalla. Ahora TAMBIEN tiñe el contorno (color 1 de PAL1) de la tortuga mientras salta: rojo sin sonda, amarillo hoja sin voltereta, azul salto bajo (<64), verde alto pero sin pared, magenta hay pared pero no aprieta hacia ella, blanco todo listo.

## 14/11 (10) - Version 0.5.5 y la zona NEAR pasada de 3 MB (el ROM "no compilaba")
- Pedido (Gustavo): cambiar la version a 0.5.5 y revisar por que el ROM no compilo (build_rom_ssf.bat con la voltereta de pared).
- Causa: el ROM SI se linkeaba (out/rom.bin), pero check_mapper.py fallaba: lo NEAR terminaba en 0x3022D8 = 3080,7 KB, 8,7 KB pasado el limite de 3 MB, con la ROM sobre 4 MB ("con el mapper se leerian datos equivocados"). Venia casi al limite (con la voltereta, la puerta del Technodrome y el codigo de hoy se paso).
- Arreglo: 8 sprites de la autopista que solo carga el motor de sprites (SPR_addSprite, FAST, sin .palette ni tiles a mano) pasan de res/level5_1.res a res/level5_1_far.res (nuevo, FAR): fw_thr_body, fw_thr_rocket, fw_thr_tire, fw_missile, fw_tire, fw_bomb_boom, fw_moto_alone, fw_tire_pile. Mismo arte y mismos tamanos; rescomp de level5_1_far.res: ~22 KB menos en NEAR. level5_1.c, idle_missile.c y level6_1.c incluyen level5_1_far.h. README del mapper actualizado. Quedan en NEAR fw_car_l/r, fw_moto y fw_valla (la paleta de fw_car_l se lee por puntero; fw_valla la usa tambien level3_1.c).
- `GAME_VERSION` en src/scenes.c: "0.5.4" -> "0.5.5" (titulo del menu y nombre de la ROM de check_edition.py).
- NO compilado completo (gcc -fsyntax-only de level5_1.c, idle_missile.c, level6_1.c y scenes.c con un level5_1_far.h de prueba, limpio; rescomp del .res nuevo, OK) ni probado en consola. Mirar: que build_rom_ssf.bat pase check_mapper (NEAR <= 3 MB), y en la autopista (3-1 del arcade): el que tira el misil/la goma, el misil y la goma, la explosion de la bomba de Baxter (tambien en el 6-1 y el misil de espera), las motos solas y las pilas de gomas.

## 14/11 (11) - Voltereta de pared: se saca el diagnostico en pantalla
- Gustavo confirma que la voltereta funciona (el ROM no compilaba por la zona NEAR, ver (10)). res/player.c: se borra el bloque PLAYER_FLIP_DEBUG (texto en la linea 3 y tinte del contorno de PAL1). Nada mas cambia.
- NO compilado completo (gcc -fsyntax-only de player.c, limpio) ni probado en consola. Mirar: que ya no salga el texto ni el contorno de color al saltar.

## 14/11 (12) - Ametralladora (machinegun.wav): Rocksteady, foot soldiers de la pistola y helicopteros del skate
- Pedido (Gustavo): nuevo res/audio/machinegun.wav (mono 8 bit, 8 kHz, 0,56 s) que suene cuando Rocksteady dispara su ametralladora, cuando disparan los foot soldiers de la pistola y cuando disparan los helicopteros del nivel del skate.
- Audio: res/audio.res `WAV machinegun_sfx "audio/6650/machinegun.wav" XGM2 6650` (como los demas SFX). tools/gen_wav_6650.py (corrido, solo toco la linea nueva): original guardado en res/audio/originales_pre6650/, mono 6650 Hz en res/audio/6650/ (3724 muestras; rescomp 3840 bytes en NEAR, ~4 KB).
- src/sfx_mix.h: `sfxMachinegun(fallbackPrio)`, igual que sfxShot: CH2 con prioridad 11 y, si esta ocupado, CH3 con la prioridad que se pase. Suena UNA vez por RAFAGA (el wav dura 0,56 s, casi lo que dura cada rafaga), no por bala.
- Donde: Rocksteady (src/rocksteady.c, ROCKSTEADY_SHOOT/FRENZY): al primer tiro de cada ronda de 3 (r->ft == 0), prioridad 14. Foot soldier de la pistola (src/enemy.c): al primer tiro de la rafaga de 4 (timer 31, GUN_ARCADE_AI) y, en la otra rama (rafaga de 2), al GUN_SHOT1_TIMER solo si es ENEMY_TYPE_FOOT_SOLDIER_GUN (el abanico comparte ENEMY_ATTACK_GUN y no suena). Helicopteros del skate (src/level6_1.c): a la primera bala de la rafaga de 3 de los ROSAS; el violeta tira una bomba, no suena.
- NO compilado completo (gcc -fsyntax-only de enemy.c, rocksteady.c y level6_1.c con un stub de machinegun_sfx; rescomp del WAV, OK) ni probado en consola. Mirar: que se oiga en las tres (si en la pelea de Rocksteady la musica lo tapa o lo corta, probar la prioridad), que no se pise con las voces/golpes y que el sonido dure lo que la rafaga. Las explosiones/golpes siguen igual.

## 14/11 (13) - Traag: "Crush the turtles!" cada tanto y una caja de pizza arriba a la izquierda
- Pedido (Gustavo): nuevo res/audio/crush_the_turtles.wav que Traag dice cada cierto tiempo durante su pelea, y una caja de pizza en esa pelea: en la sala donde se traba la camara, arriba a la izquierda (captura del arcade de referencia).
- Audio: el WAV venia de 117 s (la frase en el primer segundo, ~115 s de silencio digital y un resto muy bajo de 0,5 s al final: parece un export mal cortado). Con eso ocupaba ~780 KB de ROM, asi que se recorto la frase (0,96 s, fade de 20 ms) y se paso a 6650 Hz con convert() de tools/gen_wav_6650.py a res/audio/6650/crush_the_turtles.wav (rescomp: 6400 bytes en NEAR). El original queda sin tocar. res/audio.res: `WAV crush_the_turtles_vo "audio/6650/crush_the_turtles.wav" XGM2 6650`. Si el resto del final era parte de la frase (otra linea), avisar.
- src/level8_1.c: la voz va por CH2 con prioridad 15 (como las otras voces). La primera vez a los 300 cuadros (~5 s) de que entra Traag y despues cada 600 + random 0-299 cuadros (10-15 s); se calla cuando Traag empieza a morir. L8_CRUSH_FIRST / _MIN / _RND.
- Pizza (src/level8_1.c, mismo esquema que level7_1.c / level5_1.c): sprite pizza_box (PAL1) en la celda de mundo (4357, pies 2738) = pantalla x 9-41, pies y 146 con la camara trabada (4352, 2592): medido de la captura (caja x 9-43, y 132-147 a 320 px de ancho). Aparece cuando entra Traag, la que la toca recupera toda la vida (get_pizza_sfx), se abre con ENERGY y desaparece. Se libera al salir del nivel.
- ZONA NEAR: venia con 10,6 KB libres (check_mapper de la 0.5.5) y la ametralladora (3,8 KB) mas esta voz (6,4 KB) casi la agotaban. Se saca rocksteady_boss (47,5 KB de tiles; ~3 KB de metadatos quedan en NEAR) de res/level2.res a res/level2_far.res (FAR, FAST, igual que los demas sprites movidos); src/rocksteady.h incluye level2_far.h y scenes.c lee su paleta con FAR_SAFE y la copia a bossPal (RAM) antes de mandarla a CRAM (antes DMA directo desde el puntero de la paleta, que en FAR no sirve). Libera ~44 KB.
- NO compilado completo (gcc -fsyntax-only de level8_1.c, scenes.c, rocksteady.c y level4_1.c con stubs de los .h generados, limpio; rescomp del WAV y de la hoja de Rocksteady, OK) ni probado en consola. Mirar: check_mapper (NEAR <= 3 MB); que la pizza salga arriba a la izquierda como en el arcade (X/Y: L8_PZ_X, L8_PZ_FEET), se levante y no se vea cortada ni detras del fondo; que Traag se oiga sin pisar sus golpes/explosiones y no se repita de golpe; y la pelea con Rocksteady (4-1 y 2-2): sprite, color de la paleta y el parpadeo de vida baja, que son lo que toca el cambio a FAR.
- (14/11 (14)) VIBRACION DE CAMARA en la llave que manda al foot soldier contra la pantalla (Mega Mode). En scaleThrowFinish (src/enemy.c), junto al sfxBoom del golpe, se llama stageShakeAmp(SCALE_THROW_SHAKE_FRAMES 8, SCALE_THROW_SHAKE_AMP 2): +-2 px horizontales alternando cada 2 cuadros (los jefes usan 3), solo planos, no el HUD ni los sprites. src/stage_level.c: stageShake pasa a ser stageShakeAmp(frames, amp) con amplitud propia (stageShake sigue con 3; si ya hay un temblor se queda con el mas largo y el mas fuerte) y se agregan stageShakeStep() (corrimiento del frame y avanza el contador, para los niveles con scroll propio) y stageShakeClear() (se llama al armar el nivel para que no quede un temblor viejo). Los niveles con scroll propio lo suman: scenes.c bgUpdate (1-1) y bgUpdate2 (1-2) a la tabla de BG_B, level2_1.c lvl21BgUpdate a BG_B, level8_1.c applyScroll a BG_A/BG_B menos las filas del HUD; los de stage_level (3-1, 4-1, 5-1, 6-1, 7-1, nieve, etc.) ya lo aplican en su applyScroll. Ajuste: SCALE_THROW_SHAKE_FRAMES / _AMP en src/enemy.h.
- NO compilado completo (gcc -fsyntax-only de enemy.c, stage_level.c, scenes.c, level2_1.c y level8_1.c, limpio) ni probado en consola. Mirar: que el temblor se sienta justo en el golpe contra la pantalla (no antes), que sea chico, que el HUD quede fijo, y que no quede temblor pendiente al pasar de nivel.
- (14/11 (15)) TECHNODROME: (a) se DESACTIVA el intercambio de paleta 7 <-> 2 (gris/azul del techo) agregado en (14/11): se veia mal. Queda detras de TP_SWAP_ON (0) en src/level8_1.c, por si se quiere volver a probar; las demas animaciones de paleta (rojos, rosa, amarillo, lucecitas, azul) siguen. (b) PARED de la sala de Traag: se podia pasar por detras (a la zona de la puerta). El borde del piso es una diagonal de 45 grados; medido en la captura (camara trabada 4352, 2592) cae en x - y = 1859 de mundo (L8_BOT_WALL_C; en la puerta, y 2740 -> x 4599, donde sale Traag). botWallRightX() da el tope derecho de los pies (margen L8_BOT_WALL_M 6) y en el tramo de abajo se aplica como borde derecho de cada jugador y, como el borde del ascensor, tambien se corrige la X si al subir/bajar contra la pared queda del otro lado. Se desactiva con endWalk (las tortugas entran caminando a la puerta). Traag NO se toco (arena propia, sin ese borde).
- NO compilado completo (gcc -fsyntax-only de level8_1.c limpio) ni probado en consola. Mirar: que no se pueda pasar de la pared en ningun carril (arriba/abajo), que el borde coincida con el dibujo (L8_BOT_WALL_C +-: mas chico = mas a la izquierda; L8_BOT_WALL_M el margen), que el final (entrar por la puerta) siga andando, y que el techo ya no parpadee gris/azul.
- (14/11 (16)) Los soldiers arrojados chocan contra las paredes de la voltereta. Pedido (Gustavo): en todos los lugares donde se hace la voltereta (son paredes), el footsoldier que se arroja contra ellas tiene que mostrar su animacion de choque contra la pared. Antes solo chocaban con el borde del nivel (enemyMaxX) y la diagonal del 1-1. Ahora: enemy.h/.c `enemySetWallProbe(bool (*)(frontX, feetY))`; `enemyFlipWallHit()` (retrocede la X hasta justo afuera de la pared) se consulta en los dos vuelos hacia la derecha: la muerte (deathFlyStep, estado 3) y la llave (thrown 2); si pega pasa a "pegado" (estado 4) con su fila WALL, el PAF y despues baja y explota boca abajo, igual que contra el borde del nivel. res/player.c/.h `playerWallAtFront(frontX, feetY, spans, n, topAt)`: mismo criterio que la sonda de la tortuga (tramo {x0,x1} + tope caminable mas abajo que la lane), con frontX = X del centro + w/2 + mitad del cuerpo. Se fija en los mismos lugares que la de las tortugas: 1-2 (scenes.c, {372,9999} sin tope), 2-1 (level2_1.c, sus 4 tramos con walkTopAt), 3-1 y 7-1 (stage_level.c, flipSpans) y se apaga en clearSceneEx. El 1-1 ya estaba cubierto por la diagonal (enemyMaxX). Solo paredes a la DERECHA (las de la voltereta lo son todas).
- NO compilado completo (gcc -fsyntax-only de enemy.c, stage_level.c, scenes.c, level2_1.c, level3_1.c, level7_1.c y res/player.c, limpio) ni probado en consola. Mirar: arrojar (llave) y matar a un soldier contra cada pared (1-2 fondo derecho, 2-1 sus 4 tramos, alcantarilla, fabrica): que se pegue con el cuadro de pared, baje y explote; que en el 2-1/3-1/7-1 solo pase donde el tope caminable esta mas abajo que el (si el soldier vuela por delante de la diagonal, sigue de largo, como la tortuga).
- (14/11 (17)) DINAMITA con REBOTES. Pedido (Gustavo): la dinamita que tiran los footsoldiers rebota levemente dos veces antes de explotar. Es la misma (tnt, src/enemy.c) en el 1-1 (escalera), 2-1 (los dos tiradores) y 7-1 (la caja STOCKMAN): todos pasan por tntUpdate/tntUpdateEx. Nuevo estado TNT_BOUNCE entre TNT_FLYING y TNT_BLAST: al terminar el vuelo (mismo arco de siempre) toca el piso, rebota con un arco de TNT_BOUNCE1_APEX 14 px en 14 cuadros y despues otro de TNT_BOUNCE2_APEX 6 px en 10, siguiendo hacia donde iba, y recien ahi se convierte en la explosion. El punto de explosion (landX, landY) NO cambia: el vuelo ahora toca el piso TNT_BOUNCE1_DX 5 + TNT_BOUNCE2_DX 3 = 8 px antes (tnt.xl) y los rebotes lo llevan hasta ahi. tntUpdate/Ex devuelve TRUE (y las escenas tocan sfxBoom / abren la ventana de dano) al empezar la EXPLOSION, o sea ~24 cuadros mas tarde que antes (el cartucho se ve rebotando ese tiempo). Ajustes en src/enemy.h: TNT_BOUNCE*.
- NO compilado completo (gcc -fsyntax-only de enemy.c, scenes.c, level2_1.c y level7_1.c, limpio) ni probado en consola. Mirar: 1-1, 2-1 y 7-1: que rebote dos veces (grande y chico) y explote en el mismo lugar de siempre; que la explosion/daño sigan coincidiendo con el sonido, y que el sprite no quede huerfano si se sale del nivel en medio de un rebote (tntReleaseAll ya lo libera).
- (14/11 (18)) 2-1: ASSETS NUEVOS de res/images/lvl_2_scene (fondo "Stage 2-_16_colors_v2 fix MD COLOR.png", ventanas rotas, hidrante, cartel) aplicados y regenerados. El fondo nuevo trae OTRA PALETA (14 colores) y el nivel entero dibujado (lo que el v2 dejaba vacio ahora tiene arte o el gris del piso). Cambios en las herramientas:
  - tools/gen_level2_1_bg.py: SRCPNG = el PNG nuevo; el v2 viejo queda como OLDPNG para (a) calcular el CORREDOR de camara (los topes salen igual: camX 1344/1416/1544/1633/2240) y (b) volver transparentes las celdas que caen en zonas realmente vacias del v2 (12421 celdas; si no, el pico del ring sube de 768 a 861 tiles y no entra: el edificio alto de arriba a la derecha, que la camara casi no muestra, queda como antes, vacio). Ademas UNIFICA los colores que la Mega Drive ve iguales (rescomp trunca cada canal a 3 bits: v >> 5): los grises 4 (99,99,99) y 5 (115,115,107) son el mismo en la consola y partian +119 tiles unicos; unificados quedan 2084 vs 2068 del v2. Resultado: 13 secciones [305,170,177,205,118,199,230,124,186,153,284,263,118], "ring OK. pico 752 / 768" (antes 764). El script ya no borra los lvl21_secNN.png que va a reescribir (solo los sobrantes): no hace falta poder borrar archivos. Regenera genesis/lvl21_pal.png, genesis/lvl21_sec00-12.png, src/level2_1_map.c (el .h y el .res no cambian).
  - tools/gen_level2_1_props.py: lee el fondo nuevo y compara las ventanas contra el en espacio MD (>> 5); las constantes por indice se pasan a la paleta nueva (cuerpo del hidrante 6/15/3, agua 1/10/12/13/14). Regenera res/sprites/l21_win_front/side, l21_hydrant(_spray/_jet), l21_bill_front/flat con los PNG nuevos (broken_window_*, hydration, publicity_). La chica en skate (skategirl.png) no cambio: tiene paleta propia.
  - tools/gen_parking_meter.py: el parquimetro es arte de la paleta VIEJA; ahora pasa cada color viejo al indice nuevo que ocupa en el fondo (se saca comparando los dos PNG del fondo). El negro del parquimetro no tiene indice en la paleta nueva (no hay negro, el 0 es el transparente): va al gris mas oscuro (2).
- Limites del nivel: NO se tocaron (gen_level2_1_limits.py sigue leyendo el v2 y el LIMITES).
- NO compilado completo (rescomp de level2_1.res y props_2_1.res OK; gcc -fsyntax-only de level2_1.c, street_2_1.c y meters_2_1.c limpio) ni probado en consola. Mirar en el 2-1: que los colores del fondo, los parquimetros, hidrantes, ventanas y el cartel se vean bien juntos (todos van en PAL0), que el pavimento/vereda no tenga saltos de color, que no aparezcan bandas negras ni tiles corruptos al bajar la esquina (cambio de secciones) y que la VRAM de sprites siga sobrando (el ring bajo de 764 a 752 tiles de pico, no sube).
- (14/11 (19)) 2-1: VUELTA al fondo y a los assets anteriores (pedido de Gustavo). Se restauran tal como estaban antes de (14/11 (18)): res/images/lvl_2_scene/genesis (lvl21_pal + lvl21_sec00-12), src/level2_1_map.c, res/sprites/l21_* y parking_meter_*_gen, los PNG fuente broken_window_front/side, hydration y publicity_, y los tres scripts (gen_level2_1_bg.py, gen_level2_1_props.py, gen_parking_meter.py). El PNG nuevo del fondo ("Stage 2-_16_colors_v2 fix MD COLOR.png") se deja en la carpeta sin usar, y las versiones nuevas de las ventanas, el hidrante y el cartel quedan en res/images/lvl_2_scene/nuevos_14-11/. Todo el trabajo de adaptacion (paleta nueva, unificacion de grises 4/5, mascara de zonas vacias, props y parquimetro a la paleta nueva) esta en el commit e11f0a1 por si se quiere retomar.
- (14/11 (20)) 2-1: foot soldiers TRABADOS en la cornisa / la pared (reporte de Gustavo con 2 capturas: uno quedaba caminando en el lugar sobre la plataforma sin bajar; otro nacia "muy arriba" y quedaba pegado a la pared hasta que el player bajaba y se acercaba). Causa: la IA (updateEnemyN) no sabe de paredes y src/level2_1.c recorta con clampToWalk, que REVIERTE todo paso que no cae en terreno valido. Si la posicion de partida YA es invalida (ni calle ni cornisa: y 104..walkTop-1, o por encima de la cornisa) cada paso se revierte y queda para siempre caminando en el lugar; eso pasa cuando algo le cambia la Y sin recorte (separateEnemies, un golpe, un spawn en una lane que en esa columna es pared) o cuando eOnPlat se apaga por 1 px (inPlatY). Tampoco se destrababa el que, en terreno valido, choca contra un escalon de la fachada mas alto que su lane (p.ej. x 1040: 157 -> 180) mientras su tortuga esta en otra Y. Arreglo (solo level2_1.c, en el bucle de enemigos): (1) ANTI-TRABA parte 1: un soldier en CHASE/PATROL/TURN, en el piso, fuera de toda zona valida y por encima del borde de la calle, arranca la trepada/bajada de siempre (eClimb): sube a la cornisa si su tortuga esta arriba y el esta en la X de la cornisa; si no, baja a la calle. (2) parte 2: si quiere avanzar en X y el recorte lo frena en los dos ejes durante 10 cuadros seguidos (eStuck), se desliza de a 3 px hacia la lane mas cercana (hasta 40 px, arriba o abajo) donde ese paso SI es valido; al avanzar el contador vuelve a 0. No toca los frenos legitimos (esperar a atacar, ir solo en Y contra la pared).
- NO compilado completo (gcc -fsyntax-only de level2_1.c, sin errores) ni probado en consola. Mirar en el 2-1: soldier de la cornisa con la tortuga abajo (baja y la persigue), el que viene de la izquierda con la tortuga arriba (ya no queda pegado a la pared: baja/avanza hasta la X de la cornisa y sube), y que el deslizamiento de la parte 2 no se vea como un salto raro ni haga que se suban/bajen solos en una pelea normal.

## 14/11 (21) Datos exactos de los jefes del arcade (ROM + decompilacion de tmnt-port)
- Nuevo: arcade_reverse_eng/BOSSES_ARCADE_DATA.md y tools/extract_boss_data.py (lee tmnt.zip de G:\mame\roms y vuelca stats, tablas y animaciones de Granitor/Traag/Krang). Fuente de la logica: Downloads/tmnt-port-1.0.5/src/objects/{rock_soldiers,krang,helpers}.c.
- Hallazgos que contradicen al port: (a) cada golpe resta 1 siempre (especial/voladora no cuentan mas); (b) proteccion tras golpe Granitor/Traag 28+8=36 cuadros, Krang 32+12=44 (aca Granitor 12, Krang 30); (c) las rachas anti-trabado no existen en el arcade; (d) en el arcade los jefes se interrumpen en cualquier cuadro del culatazo/rafaga/misil; (e) Krang tiene 52 golpes (+2/jugador), no 40.
- NO se cambio codigo del juego todavia: solo documentacion.

## 14/11 (22) Rama bosses-arcade-exact: Granitor, Traag y Krang con los numeros exactos del arcade
Base: arcade_reverse_eng/BOSSES_ARCADE_DATA.md (ROM + decompilacion de tmnt-port). NO compilado completo ni probado en emulador: solo gcc -fsyntax-only de granitor.c, traag.c, krang.c, difficulty.c, level8_1.c, level9_1.c y scenes.c.
- difficulty.c/.h: diffBossHitsArcade(base, porJugador) = base + N*jugadores (sin escalar por nivel de dificultad). Granitor 40+2, Traag 40+1, Krang 52+2. Estos tres jefes ya no usan diffBossHp/diffBossTrack: sumarse P2 en plena pelea no cambia la vida (el arcade la calcula al aparecer).
- Cada golpe resta 1 (antes especial 5 y voladora 2).
- Proteccion tras un golpe: Granitor 28+8 (antes 12), Krang 32+12 (antes 30), Traag igual (28+8). Se implementa como invuln = HURT + HIT_DELAY desde el golpe.
- Sin rachas anti-trabado en los tres (Granitor GRAN_STREAK, Traag streak/armor, Krang streak/contraataque/retroceso).
- Traag: culatazo interrumpible en cualquier cuadro; "debil" = menos de 20 golpes (antes menos de la mitad).
- Granitor: indice de la chance de culatazo corregido (+1 cuando MIRA a la tortuga, como la ROM; estaba invertido) y sin espera de 60 cuadros entre culatazos de cercania (GRAN_CLOSE_CD 0).
- Krang: golpeable tambien en patada, pose/burla, apuntando rayos (hasta que dispara y desde 9 cuadros despues) y armando el puño; intocable mientras el puño vuela. Antes solo quieto o caminando.
- Pendiente (no tocado): velocidades de caminata, salto de Granitor y puño de Krang respecto del arcade (dependen de la escala del MD).

## 15/11 (1) Version 0.5.6
- GAME_VERSION 0.5.5 -> 0.5.6 (scenes.c). Incluye la rama bosses-arcade-exact (Granitor/Traag/Krang con numeros del arcade).

## 15/11 (2) Watchdog de caminata en el lugar (reporte de un tester, 0.5.5, Dojo)
- Reporte: "un foot soldier con lanza queda trabado en el ciclo de caminata, no puedo matarlo y la pantalla no se mueve" (Dojo). Mismo sintoma que el de ZeroVolt (0.5.3), que ya se corrigio el 14/11 con enemyChaseMaxX (c56b6aa, incluido en 0.5.5); o sea que o ese arreglo no cubrio todos los casos o hay otra causa. NO reproducido; leyendo el codigo no encontre una unica causa (el Dojo no usa walkTop ni escalones; enemyCanBeHit solo bloquea SPAWNING/HURT/invincible).
- Cambio (red de seguridad, src/enemy.c purpleArcadeChase + paStuck en enemy.h): si la IA pide moverse (paVx/paVy != 0) pero e->x/e->y no cambian durante 60 cuadros seguidos, se renueva el acercamiento: PA_MV_WALK hacia la tortuga (30 cuadros); a los 120 cuadros, hacia el centro de la camara. Cualquier avance pone el contador en 0.
- NO compilado completo (solo gcc -fsyntax-only de enemy.c, level_dojo.c, stage_level.c, level2_1.c, level5_1.c). Falta pedirle al tester la version del titulo, si era 1P/2P y en que parte del Dojo (canas / puertas / huecos / tigre).

## 15/11 (3) Rama titulo-silueta-jefe: silueta del jefe bajo el titulo de cada SCENE (solo Mega Mode)
Pedido de Gustavo: debajo de "SCENE N / frase", el jefe del tramo caminando en el lugar, de un solo color llamativo (silueta plana), centrado. Jefes: 1 Rocksteady, 2 Bebop, 3 Tora, 4 Granitor, 5 Granitor, 6 Shredder.
- src/scenes.c: tabla titleSils (hoja, fila de caminar, centro X de lo opaco y fila de los pies, medidos con PIL sobre cada hoja), titleSilBegin/Step/End. PAL2 (libre en los titulos; PAL0 fuente, PAL1 HUD) con los 16 colores = TITLE_SIL_COLOR (0x0E08 violeta/magenta; formato 0BGR, se cambia en un solo lugar). Sprite con SPR_addSpriteSafe, auto-animacion apagada y cuadro avanzado a mano cada TITLE_SIL_TICKS (6) frames (Tora y Shredder traen timer 0). Los pies quedan en y=216 y el jefe mas alto (~92 px) llega a y=124.
- El texto sube TITLE_SIL_RISE (2) filas en Mega (titleRise): SCENE 1 filas 8/11/13, el resto 8/11. En Arcade todo queda como antes y no se crea el sprite.
- Si no hay VRAM (SPR_addSpriteSafe = NULL) no se muestra y el titulo sigue normal. Granitor es el mas grande (18x18 tiles = 324 por cuadro).
- NO compilado completo ni probado en emulador: solo gcc -fsyntax-only de scenes.c. Mirar: que el sprite no pise el texto ni el HUD, el centrado de cada jefe, el color, la velocidad de la caminata, que los niveles arranquen bien despues (PAL2 queda con el color plano hasta que cada nivel cargue la suya) y el titulo de SCENE 5 con Granitor (lo pidio asi).

## 15/11 (4) Skate: pared invisible a la derecha (comentario de YouTube, 0.5.5)
- Reporte: en la 0.5.5 se sacaron las paredes invisibles, pero en el nivel de la patineta siguen a la derecha; ademas, en el nivel 2 hay lugares donde los enemigos deberian chocar contra paredes del escenario y deslizarse.
- Causa (skate): level6_1 declara levelW = SCREEN_W (camara fija, corre el fondo), asi que enemyMaxX() (= levelMaxX - w) es el borde de la pantalla y deathFlyStep / thrownStep / knockStep pegaban contra el aire ("pared del nivel").
- Cambio: enemySetOpenRight (enemy.c/h). stage_level lo fija por nivel (TRUE si autoScrollQ != 0) y clearScene lo apaga. Con el, enemyFlyMaxX (usada solo en deathFlyStep, thrownStep y knockStep) = camara + 330 en vez de levelMaxX - w: el soldier sigue de largo fuera de la pantalla (el tope evita la vuelta del X de 9 bits del VDP). La persecucion/caminata (enemyChaseMaxX) no cambia.
- NO compilado completo ni probado: solo gcc -fsyntax-only de enemy.c, stage_level.c, scenes.c y level6_1.c. Mirar: matar / lanzar con la llave a un soldier pegado al borde derecho del skate (debe salir volando afuera, sin el "PAF" contra el aire) y que el sonido de la explosion al caer afuera no moleste.
- Nivel 2 (no tocado): las paredes de la voltereta (lvl21FlipSpans, 4 tramos) solo frenan los vuelos HACIA LA DERECHA (enemyFlipWallHit); falta la version hacia la izquierda y mas tramos. Hacen falta las X/lanes de las paredes que faltan (capturas del arcade).

## 15/11 (5) 2-1: la pared de la voltereta / de los vuelos cubre toda la diagonal
- Idea de Gustavo ante el comentario de YouTube (0.5.5, "en el nivel 2 hay lugares donde los enemigos deberian chocar contra las paredes y deslizarse"): la pared diagonal de la calle es mas larga que el tramo marcado.
- Medido sobre lvl21WalkTop (cada 8 px): sube con X de 1560 a 1887 (207 -> 543) y vuelve a ser horizontal en 1888-2215; vuelve a subir desde 2472 hasta 2559 (fin de la tabla). lvl21FlipSpans: {1603,1651} -> {1603,1887} y {2488,2523} -> {2488,2559}. El 830-880 ya cubria toda su diagonal (832-879) y el escalon 1021-1049 no cambia.
- Sirve a la voltereta de las tortugas (lvl21WallProbe) y a los soldiers que salen volando hacia la derecha (lvl21EnemyWall).
- NO compilado ni probado (gcc -fsyntax-only de level2_1.c). Mirar: voltereta y llave/muerte de un soldier hacia la derecha a lo largo de toda la diagonal (1603-1887 y 2488-2559) y que no se pegue en el aire donde la diagonal ya no esta.
- Pendiente (no hecho): la diagonal que BAJA con X (tope de 550 a 488 entre 2280 y 2399) es una pared del lado IZQUIERDO; los vuelos hacia la izquierda no tienen paredes (enemyFlipWallHit solo mira a la derecha) ni la voltereta de espaldas.

## 15/11 (6) Skate: el especial pega a los helicopteros; el giro de Raph ya no mata de una (pedido de un jugador)
- Helicopteros (level6_1.c): el chequeo de golpe exigia estar saltando (COP_HIT_JZ 24) y patada voladora o caja del ataque. Ahora, con isPlayerSpecialAttack, se saltea el salto y la caja: basta la lane (COP_HIT_DY) y el alcance en X (COP_HIT_DX + 20). Sigue el cooldown de COP_HIT_CD entre golpes (el especial dura ~30 ticks: 1-2 golpes por especial).
- Raph (boton A, specialSpin): era "especial" y mataba de una a cualquier foot soldier (isPlayerKillAttack). Nueva isPlayerRaphSpin (player.c/h); en enemyPlayerDamage cuenta como la patada voladora: 1 de dano + derribo (kickHits; a la 3ra muere). Aplica a todos los niveles que usan enemyPlayerDamage (1-1, 1-2, 2-1, 3-1/stage_level, 8-1...). Los demas especiales (sai de Raph B+C, los de los otros) siguen matando de una; los jefes y robots no cambian.
- NO compilado ni probado: solo gcc -fsyntax-only de enemy.c, level6_1.c, stage_level.c, scenes.c y res/player.c. Mirar: Raph con A contra un grupo (cada soldier recibe 1 golpe y sale tirado; a la 3ra muere); en el skate, especial debajo de un helicoptero (rosa 4 golpes, violeta 5, con el cooldown de 20 cuadros).

## 15/11 (7) Rama fondo-2-1-detalle: el arte completo del artista en el 2-1, con fusion de tiles casi iguales
Pedido de Gustavo: que el 2-1 muestre mas detalle del arte del artista; "se puede simplificar los tiles de forma mas inteligente?".
- Base: se restauran los assets de e11f0a1 (fondo "fix MD COLOR", ventanas, hidrante, cartel, parquimetros en la paleta nueva, scripts gen_level2_1_bg/props/parking_meter), que se habian revertido en 089bf84.
- Medicion (copia del generador en _to_delete/gen_new.py, ring minimo por busqueda binaria): con los dos grises unificados (indices 4 y 5, iguales en la Mega Drive) el arte COMPLETO pide 776 tiles de ring contra 768 (844/862 sin unificar: las cifras viejas de 848/864). Flip H/V no sirve (2560 vs 2561 tiles). El pico esta en las secciones 7-10 vivas a la vez (la bajada diagonal y la avenida de abajo, x 1336-2263, y 96-639). Los cortes cada 208 px son un minimo de suerte: 192 -> 822, 220/224 -> 957.
- tools/gen_level2_1_bg.py: merge_key + MERGE_TOL = 2 / MERGE_MAXD = 70: dentro de cada seccion, un tile que difiere en <= 2 pixeles de otro ya guardado, y solo entre colores parecidos (distancia <= 70 en la paleta de 3 bits; un escalon de la MD = 32), usa ese. MASK_EMPTY_V2 = False: ya no se pasan a transparente las zonas que el v2 dejaba vacias (arte completo). pad_street_bottom sale si no hay columnas que rellenar. GEN_PREVIEW=<carpeta> guarda orig/fusion + .npy.
- Resultado: pico del ring 736 / 768 (32 tiles libres), 13 secciones, 7,7% de las celdas con arte cambian, 1070 de 783232 px (0,14%) distintos. Comparacion visual en _to_delete/prev21/comparacion.png.
- Regenerado: lvl21_sec00-12 y lvl21_pal, src/level2_1_map.c (.h/.res/sections.h salen iguales). rescomp OK de level2_1.res y props_2_1.res; gcc -fsyntax-only de level2_1.c, street_2_1.c, meters_2_1.c, bebop.c limpio. NO compilado completo ni probado en emulador.
- Mirar en el 2-1: que no queden bandas negras ni tiles rotos al bajar la esquina (las zonas vacias del v2 ahora tienen arte), el detalle del fondo contra el v2, los parquimetros/ventanas/hidrante/cartel con la paleta nueva y la VRAM de sprites con 2-4 jugadores (el ring sigue en 768). Si algo se ve mal por la fusion: MERGE_TOL = 0 (no entra: 776) o 1 (pico 746) y regenerar.

## 15/11 (8) 2-1: vuelta al mapa anterior (pedido de Gustavo)
- Se vuelve al fondo v2 y a los assets anteriores en la rama titulo-silueta-jefe (los 31 archivos de la entrada (7) se restauran tal como estaban en 8b3aee7: lvl21_sec00-12, lvl21_pal, level2_1_map.c, props y parquimetros, y los 3 scripts).
- El trabajo del arte completo con fusion de tiles queda guardado en la rama fondo-2-1-detalle (306c4ca) por si se retoma; la entrada (7) de arriba describe esa rama, no esta.

## 15/11 (9) fondo-2-1-detalle: nuevo "fix MD COLOR" con los grises separados + fusion de 4 px
- Gustavo retoco res/images/lvl_2_scene/Stage 2-_16_colors_v2 fix MD COLOR.png: 1.005.659 px pasaron a transparentes (las zonas que el v2 dejaba vacias, ya no hace falta MASK_EMPTY_V2). Pidio ademas separar los dos grises que la Mega Drive ve iguales: indice 4 (99,99,99) -> (99,99,140) = (3,3,4) en la consola (gris con un toque azul; solo se toco la paleta; 16 colores MD distintos). Copia del anterior: _to_delete/fix_MD_COLOR_antes_gris4.png.
- Costo: sin la unificacion del gris el arte pide mas tiles: ring minimo 847 exacto / 797 con fusion de 2 px / 746 con 4 px (MAXD 70) contra 768.
- tools/gen_level2_1_bg.py: MERGE_TOL 2 -> 4 (MERGE_MAXD 70: solo entre colores parecidos; casi todo es 4<->5, un escalon de la MD). Resultado: ring OK (pico 765/768 en la simulacion con el ring de 768), 13 secciones, 941 de 12126 celdas con arte cambian (7,8%), 1973 de 775448 px (0,25%).
- Regenerados: lvl21_pal, lvl21_sec00-12, src/level2_1_map.c y, por la paleta nueva, los sprites de gen_level2_1_props.py / gen_parking_meter.py (l21_* y parking_meter_*): solo cambia el indice 4 de su paleta; las ventanas (l21_win_front/side) reindexan 346 y 489 px del gris (99,99,99) al indice 5, que en la consola es el mismo color que antes. rescomp OK de level2_1.res y props_2_1.res; gcc -fsyntax-only de level2_1.c limpio. NO compilado completo ni probado en emulador.
- Mirar: el gris azulado (indice 4) en el fondo; bandas negras / tiles rotos al bajar la esquina; ventanas, hidrante, cartel y parquimetros; la VRAM de sprites (el ring sigue en 768).

## 15/11 (10) fondo-2-1-detalle: segundo gris neutro (2,2,2) en vez del azulado
- El gris (99,99,140) = (3,3,4) se veia lila ("inusable"). El indice 4 de Stage 2-_16_colors_v2 fix MD COLOR.png pasa a (74,74,74) = (2,2,2) en la consola: gris oscuro neutro, claramente distinto del indice 5 (3,3,3). Los pixeles y la transparencia no cambian, solo la paleta. Copia anterior: _to_delete/fix_MD_COLOR_antes_gris4.png.
- Ojo: (2,2,2) es el mismo color de la linea del indice 2, asi que el generador los unifica (15 colores MD distintos, no 16). Los otros neutros libres: solo (1,1,1), casi negro. Si se prefiere un tercer nivel propio, hay que usar ese o un tinte.
- Generador con MERGE_TOL 4: ring OK, pico 762/768; 950 de 12126 celdas con arte cambian (7,8%). Se pidio verlo andando aunque la cuenta de VRAM sea justa.
- Regenerados: lvl21_pal, lvl21_sec00-12, level2_1_map.c y los sprites l21_* / parking_meter_* (reindexan por color exacto). rescomp OK de level2_1.res y props_2_1.res; gcc -fsyntax-only de level2_1.c limpio. NO compilado completo ni probado en emulador.
- Mirar: que el gris se note contra el 5 en vereda/cordon/pared diagonal, bandas negras o tiles rotos al bajar la esquina, y la VRAM de sprites con 2-4 jugadores (ring en 768, pico 762).

## 15/11 (11) Topes de soldiers vivos por nivel (VRAM medida) + anillo del 2-1 a 832
- Pregunta: por que el 1-1 deja 4 soldiers a la vez y los demas solo 2 con 2 jugadores. El 1-1 usa MAX_ACTIVE_ENEMIES = 4 (enemy.h, fijo); el resto usa stage_level.c con STAGE_MAX_ALIVE_1P/2P = 3/2, un valor por defecto "como el 2-1" que casi ningun nivel cambiaba (solo la nieve).
- Medido con rescomp (maxNumTile): tortuga 64 tiles (Leo/Mike/Raph/Don; Slash 75), foot soldiers 53-62, spear_fx 32, TV 42 + globo 32. Los 169 / 80 de los comentarios eran de las hojas viejas.
- Presupuesto de sprites con 2 jugadores (1440 - 16 - HUD 20 - fondo): 1-1 749, 2-1 572 (ahora), 3-1 382, 4-1 729, 5-1 563, 6-1 815, 7-1 820, dojo 674, nieve 611. Descontando 2 tortugas (128) + retratos del continue (32) + 100 de reserva (suposicion) sobra para: 3-1 2, 5-1 4, nieve 6, 4-1 / 6-1 / 7-1 / dojo 7-10.
- Topes nuevos (1P/2P): 4-1 5/4, 5-1 4/3, 6-1 5/4, 7-1 5/4, dojo 5/4, 2-1 4/3. 3-1 queda 3/2 (es el justo). Nieve queda 3/3 (la bajaron de 5 a 3 a proposito el 25/10). Con 3-4 jugadores NO cambia nada: campo nuevo maxAlive4P (0 = 2; nieve = 3) usado por aliveCap cuando stageLite.
- 2-1 (fondo-2-1-detalle): RING_TILES 768 -> 832 (sprites 636 -> 572; con 4 jugadores 552) y MERGE_TOL 4 -> 2. Generador: ring OK, pico 803/832, 552 de 12126 celdas con arte cambian (4,6 % en vez de 7,8 %). Comentarios del SPR_initEx y del tope actualizados.
- rescomp OK de level2_1.res; gcc -fsyntax-only limpio de level2_1/stage_level/level3_1/4_1/5_1/6_1/7_1/dojo/snow. NO compilado completo ni probado en emulador.
- Mirar: parpadeo de sprites (limite por linea) y slowdown con 4-5 soldiers en 4-1, 6-1, 7-1 y dojo; 5-1 con auto y motos; 2-1 con 2P: que no falte ningun sprite (TV, ventanas, parquimetros) con 3 soldiers vivos. Si algo falla por VRAM en el 2-1: baja LVL21_MAX_ALIVE_2P a 2 o el RING_TILES.

## 16/11 Cinematica de April (escena C): un cuadro con el humo y el fuego borrados al empezar
- Reporte de un tester (0.5.5, Mega Drive Model 2 PAL con Everdrive y BlastEm 1.0.0): "el segundo cuadro parpadea en negro justo al empezar la cinematica del edificio de April". Las capturas (antes / cuadro con error / despues) son de la escena C (la azotea): en el cuadro malo el fondo fijo esta bien y solo falta el humo/fuego de la izquierda (negro con unos pocos fragmentos).
- Descartado: los 7 cuadros de las tiras roof_c_*_anim estan bien (se armaron fuera del juego con roof_cells.h y se miraron los 7); las tiras caen a 0x460734-0x478E34 (un solo banco SSF) y se leen con FAR_SAFE.
- Causa (por lectura de codigo, NO reproducida): al terminar el wipe de entrada, `roofLayersWipe` REDIBUJABA todo el fondo (`roofLayerRect` de cols x rows por DMA) y recien despues volvia a apuntar las celdas animadas con ~370 `VDP_setTileMapXY` por CPU. El tilemap de la ROM trae esas celdas en blanco (el fondo "sin celdas animadas"), asi que entre el DMA y las escrituras pasaba un cuadro con humo y fuego borrados, y con los fragmentos que ya se habian vuelto a apuntar. Ocurre una sola vez por entrada a la escena (justo despues del wipe), por eso el tester lo vio una vez.
- Arreglo: se saca ese redibujo final (el ultimo paso del bucle, t = T_WIPE con w = cols y h = rows, ya cubrio toda la pantalla). `src/cinematic_fire.c`, solo `roofLayersWipe`. gcc -fsyntax-only limpio; NO compilado completo ni probado en emulador.
- Mirar: la escena C al empezar (despues del wipe diagonal): que no haya un cuadro negro a la izquierda; y la escena B (usa el mismo wipe, una sola capa, sin celdas animadas). Si sigue, el siguiente sospechoso son las ~370 escrituras de `roofLayerShow` en cada cambio de cuadro (cruzan el fin del VBlank) y habria que repartirlas.

## 16/11 (2) 2-1: arte exacto (sin fusion) con el PNG retocado
- Gustavo bajo un poco mas el detalle de Stage 2-_16_colors_v2 fix MD COLOR.png (710 px distintos, misma paleta, 19 px mas transparentes).
- Regenerado con MERGE_TOL = 2: pico 801/832, 278 de 12126 celdas con arte cambian (2,3 %). Con MERGE_TOL = 0: ring OK, pico 823/832, 0 celdas cambian = el arte tal cual, sin fusion. Queda MERGE_TOL = 0 (el generador simula el anillo, asi que 9 tiles libres alcanzan; si se agrega arte y no entra, volver a 1 o 2).
- RING_TILES sigue en 832 (sprites 572 con 2 jugadores). rescomp OK de level2_1.res; gcc -fsyntax-only de level2_1.c limpio. NO compilado completo ni probado en emulador.

## 16/11 (3) 2-1: otro retoque del PNG
- Stage 2-_16_colors_v2 fix MD COLOR.png: 1541 px distintos respecto del commit anterior, misma paleta y misma transparencia. Regenerado con MERGE_TOL = 0 (arte exacto): ring OK, pico 813/832 (antes 823). rescomp OK de level2_1.res; gcc -fsyntax-only de level2_1.c limpio. NO compilado completo ni probado en emulador.

## 16/11 (4) Central Park (nieve): piso nuevo "NOVO CHÃO NEVE.png"
- Gustavo agrego res/images/lvl_central_park/NOVO CHÃO NEVE.png (2048x105, misma paleta, solo colores de nieve 0/1/5/15: sin los parches marrones del piso anterior, borde de arriba irregular).
- tools/gen_level_snow.py: FLOOR_SRC = 'NOVO CHÃO NEVE.png' y FLOOR_Y0 = H - 105 = 119 (se pega contra el borde de abajo; antes chão.png arrancaba en y 124). Funcion nueva load_floor (acepta cualquier alto). chão.png queda en la carpeta, sin usar.
- Regenerados: bg_snow_md.png, bg_snow_tiles.bin, bg_snow_map.bin, bg_snow_preview.png y src/level_snow_bg.h. El frente pasa de 1355 a 1250 tiles unicos y el peor caso en pantalla de 488 a 376: bgSlots del nivel 496 -> 384, o sea 112 tiles mas para sprites (con 2 jugadores ~611 -> ~723). El tope de soldiers de la nieve sigue en 3 (decision del 25/10); hay lugar para subirlo.
- Ojo: el generador, con ARCHIVOS IGUALES, escribe en la tabla lvlSnowWalkTop 4 paredes angostas de 8 px (x 1104, 1168, 2440, 2512 = postes de los carteles de Pizza Hut) que el level_snow_bg.h commiteado (2ec5a84) no tiene. No es del piso nuevo (pasa tambien con el script anterior). Se dejo la tabla del header tal cual estaba, para no cambiar por donde se camina sin que nadie lo pida; el generador la volvera a poner si se regenera. Decidir si esos postes deben ser pared.
- rescomp OK de level_snow.res; gcc -fsyntax-only de level_snow.c limpio. NO compilado completo ni probado en emulador.
- Mirar: el piso en el juego (borde irregular de arriba contra el rio y el alambrado), los circulos de hielo y la nieve que cae sobre el piso blanco (se pueden ver menos), y que las sombras / sprites sigan legibles sobre fondo tan claro.

## 16/11 (5) Central Park (nieve): tope de soldiers 3/3 -> 5/4
- Pedido de Gustavo. Con el piso nuevo (entrada 4) el fondo pide 112 tiles menos de VRAM, asi que con 2 jugadores quedan ~723 tiles de sprites. LVLSNOW_MAX_ALIVE_1P 3 -> 5, _2P 3 -> 4; con 3-4 jugadores sigue en 3 (constante nueva LVLSNOW_MAX_ALIVE_4P).
- Mirar: parpadeo por el limite de sprites por linea (28 copos + soldiers + tortugas) y slowdown. Si molesta, 4/3. gcc -fsyntax-only de level_snow.c limpio; NO compilado completo ni probado en emulador.

## 16/11 (6) - Technodrome (8-1): audio distorsionado cuando Traag tira la puerta (reporte de tester, 0.5.3 emu / 0.5.5 hard)
- Reporte: raro, sin patron, hardware (Evergenesis, MD2 PAL) y emulador; "desde la 0.5.3"; al pasar del tema del Technodrome (BGM16) al del jefe (BGM06) las pistas quedan "mezcladas" hasta el final.
- Causa probable (NO reproducida, no tengo emulador): al arrancar el jefe se hacia TODO en un frame: XGM2_play(music_boss) + XGM2_playPCMEx(capsule_door_sfx, CH3) + spawn de Traag/puerta (DMA de sprites, que frena al Z80). Los comandos al driver XGM2 los procesa el Z80 en su ciclo; un PCM en el mismo frame que un cambio de tema puede pisarlo (ya documentado en boss_vo.c) y la DMA del mismo frame demora al Z80.
- Cambio (src/level8_1.c): XGM2_stop() al iniciar el jefe; el tema del jefe entra 2 frames despues (bossMusicDelay) y el portazo a los 8 (bossDoorSfxDelay), igual que boss_vo con las voces. Solo chequeo de sintaxis (gcc -fsyntax-only); NO probado en emulador.
- Si sigue pasando: probar aparte (a) no tocar sprites en ese frame, (b) quitar el PCM del portazo, para aislar.

## 16/11 (7) - Nieve: la oleada de Frosty suma dos mas por la izquierda
- Pedido: donde entran los dos Frosty por la derecha, que entren otros dos por la izquierda.
- src/frosty.c: FR_MAX 3 -> 5, pendSide { +1,+1,-1 } -> { +1,+1,-1,-1,-1 }, frostyStart: pendN 2/3 -> 4/5. 1 jugador: 2 por la derecha + 2 por la izquierda; 2+ jugadores: 2 der + 3 izq (los 3 de antes + 2 izq). Entran de a uno cada 45 cuadros; cada uno espera a tener VRAM (sprVramFits 40+6 tiles) y, si hay poca, entra a medida que caen los anteriores (el skip de 240 cuadros solo vale sin ninguno vivo). Peor caso ~5 x (frosty_break 64 + sombra 6) = 350 tiles sobre ~723 libres con 2 jugadores; con 3-4 (stageLite) pueden entrar mas despacio. La camara sigue clavada hasta que mueren todos.
- Solo chequeo de sintaxis; NO probado en emulador. Ojo con el limite de sprites por linea con 4-5 Frosty juntos.

## 16/11 (8) - Bebop: sonido de disparo (bebop_gun.wav)
- Pedido (Gustavo): res/audio/bebop_gun.wav suena cuando dispara Bebop. El WAV llego ESTEREO, 8 bit, 48000 Hz (0,572 s), o sea sin ajustar: tools/gen_wav_6650.py lo paso a MONO, 16 bit (para que rescomp no re-muestree), 6650 Hz con filtro pasa-bajos: 27456 -> 3804 muestras, pico 54% (como machinegun, 50%); rescomp 3840 B en NEAR. Original guardado en res/audio/originales_pre6650/ (los .wav estan en .gitignore, como los demas: hay que copiarlos a mano).
- res/audio.res: `WAV bebop_gun_sfx "audio/6650/bebop_gun.wav" XGM2 6650`. src/sfx_mix.h: `sfxBebopGun(fallbackPrio)` (CH2 prio 11, caida a CH3). src/bebop.c (BEBOP_SHOOT): suena UNA vez por ronda de 3 aros, al primero (a == BEBOP_SHOT_RING1), prioridad de caida 14 (como la ametralladora de Rocksteady): el wav dura 0,57 s, lo que la ronda.
- Solo chequeo de sintaxis (gcc con el header de rescomp de un .res de prueba); NO probado en consola. Mirar: que no lo tape la musica del jefe ni el grito, y si conviene un sonido por aro en vez de uno por ronda.

## 17/11 (1) - 2-1: fondo regenerado con el PNG retocado de nuevo
- Gustavo simplifico algunos tiles de "Stage 2-_16_colors_v2 fix MD COLOR.png". tools/gen_level2_1_bg.py regenerado (MERGE_TOL 0 = arte exacto, sin fusion: 0 de 12126 celdas cambian): 13 secciones [308,173,187,210,131,220,248,134,190,166,290,270,134] y pico de tiles vivos del ring 809 / 832 (antes 813). src/level2_1_map.c y res/images/lvl_2_scene/genesis/lvl21_sec*.png regenerados. Solo el fondo (props sin tocar).
- Aviso: en el PNG los indices 2 y 4 siguen siendo el mismo gris (74,74,74): en la Mega Drive son el mismo color (el generador los unifica), asi que no se notan dos grises distintos ahi.
- NO compilado ni probado en emulador (gcc -fsyntax-only de level2_1_map.c).

## 17/11 (2) - Menos simultaneos con 2 jugadores en el 2-1 y en la nieve (ralentizaciones)
- Reporte (Gustavo): ralentizaciones jugando de a 2, mas notorias en el 2-1 y en Central Park. Los topes que subi el 15-16/11 salieron de la cuenta de VRAM de sprites (que alcanza), no de CPU/DMA: en consola real con 2 tortugas + soldiers + copos/props pesa el update de sprites y la cola de DMA, que no se ve en emulador.
- 2-1 (src/level2_1.c): LVL21_MAX_ALIVE_2P 3 -> 2 (1P queda en 4). Central Park (src/level_snow.c): LVLSNOW_MAX_ALIVE_2P 4 -> 3 (1P 5, 3-4 jugadores 3). Frosty (src/frosty.c): con 2+ jugadores 5 -> 4 (2 por cada lado, igual que con 1).
- Palancas que NO toque (por si sigue): copos de la nieve (28 sprites con 1-2 jugadores; SNOW_N_FEW 12 con 3-4), STAGE_SPAWN_GAP (20 cuadros) y el tope de 1P (2-1: 4, nieve: 5).
- Solo chequeo de sintaxis; NO probado en consola.

## 17/11 (3) - Nieve: 18 copos con 2 jugadores
- Pedido (Gustavo), siguiendo lo de las ralentizaciones: SNOW_N_TWO 18 (src/level_snow.c); 1 jugador sigue en 28 (SNOW_N_MANY) y 3-4 en 12 (SNOW_N_FEW). Menos sprites de VDP para actualizar por cuadro. Solo chequeo de sintaxis; NO probado en consola.

## 17/11 (4) - Baxter: sombra en el piso y altura de vuelo fija (123 px)
- Pedido (Gustavo): Baxter vuela, asi que tiene que ir siempre separado del piso (su sombra) la altura maxima del salto de las tortugas; la sombra no puede salir por abajo de la pantalla ni el sprite por arriba de la camara.
- Antes: la profundidad del arcade (24..120) movia directo el sprite (borde de arriba 26..146 + balanceo +-12), sin sombra ni altura: el sprite podia bajar hasta y 230 (fuera de la pantalla de 224) y la IA comparaba la lane de la tortuga con los PIES del sprite.
- Ahora (src/baxter.c/.h): BAXTER_HOVER_Z 123 (= apice del salto, PLAYER_JUMP_V0_Q). La profundidad mueve la SOMBRA (lane del piso, b->gy) entre BAXTER_SH_Y_MAX 216 (la lane mas baja de las tortugas; el ovalo queda en 212..220) y BAXTER_SH_Y_MIN 187 (= FEET_Y 52 + 123 + balanceo 12: con eso el sprite, balanceando, roza y 0 y no sale por arriba); la nave va 123 px mas arriba y solo la mueve el balanceo. Banda de la sombra: 29 px (216..187) -> la nave queda siempre en el tercio de arriba de la pantalla (sprite y 0..~113).
- Sombra: 2 sprites de jump_shadow (frame 0, PAL1: el gris de la sombra de las tortugas) a +-8 px, centrados en la lane, depth -(gy)+1. Sin VRAM: sin sombra. Se suelta al morir, al irse y en baxterRelease.
- IA: la nave sigue la lane de la tortuga contra su SOMBRA (antes contra el sprite). Los golpes: ademas del alcance en altura de siempre, la tortuga tiene que estar en la lane de la sombra (|dy| <= BAXTER_HIT_LANE 28); sin eso, con la nave a 123 px del piso, una tortuga en una lane de arriba le pegaba parada en el piso. Las ratas caen derecho hasta una lane cerca de la sombra (groundY-24 .. +16) y no en cualquier lane bajo la panza. Se saco el descenso de la entrada (la sombra se saldria por abajo).
- Efecto en el juego: para pegarle hay que saltar casi al apice (nave con el borde de abajo de la colision en y ~74..103) y estar en su lane. Si resulta muy dificil, bajar BAXTER_HOVER_Z (SH_Y_MIN se recalcula solo y la banda de la sombra se ensancha).
- Solo gcc -fsyntax-only (baxter.c, level3_1.c); NO probado en consola/emulador. Preview de la geometria en _to_delete/baxter_shadow_preview.png (simulacion, no captura).

## 17/11 (5) - Baxter: altura de vuelo 123 -> 80 px
- Pedido (Gustavo): distancia con la sombra a 80 px. src/baxter.h: BAXTER_HOVER_Z 80; BAXTER_SH_Y_MIN = 52 + 80 + 12 = 144 (se recalcula solo), BAXTER_SH_Y_MAX sigue en 216: la sombra recorre 72 px (antes 29) y el borde de arriba del sprite (con el balanceo) queda entre y 0 y 96; el borde de abajo de la colision (y+62) entre 62 y 158. Para pegarle ya no hace falta el ápice del salto (123): alcanza saltar ~40-80 px, siempre en la lane de la sombra (BAXTER_HIT_LANE 28).
- Solo chequeo de sintaxis; NO probado en consola.

## 17/11 (6) - Salto de alegria con "COWABUNGA!" al vencer a los jefes
- Pedido (Gustavo): 2 cuadros nuevos al final de la fila de la cara quemada (ANIM_BURN = fila 26) de las 4 hojas: cuadro 2 = tortuga agachada, cuadro 3 = saltando de alegria (res/sprites/players/{leo,don,mike,raph}_new_13x13.png; rescomp confirma 4 cuadros en esa fila). Se activan al ganarle a Bebop (2-1, antes de tirarse a la alcantarilla), Baxter (3-1, antes de saltar fuera de la pantalla), Tora (Central Park, antes de la patada al disco), Shogun (Dojo, antes de cerrar el nivel) y Shredder (9-1: festejan y despues caminan hacia la izquierda hasta salir mientras explota el tecnodromo). Cada salto: suena cowabunga_vo y aparece el globo cowabunga_baloon.
- res/player.c/.h: playerCheerStart/Step/Reset (como playerExitJumpStart/Step: el nivel llama Step en lugar de updatePlayer hasta que devuelve TRUE). 12 cuadros agachada, 28 de salto en el lugar (pico PLAYER_CHEER_PEAK 24 px, cuadro 3), 8 agachada al caer, y espera a que termine la voz (~74 cuadros NTSC / 62 PAL). La voz y el globo salen al despegar y UNA sola vez por tanda aunque salten varias tortugas (el globo sigue a la primera; cola a 42 px del borde izquierdo, a 88 px sobre los pies). Hojas sin los cuadros (Slash): usa ANIM_JUMP 0/1.
- Quemada (Granitor): como ahora la fila tiene 4 cuadros y la auto-animacion los recorreria todos, playerBurnHit pasa a cuadros a mano (alterna 0 y 1 cada 10 cuadros, 45 cuadros, igual que antes; sale a IDLE con hurtTimer 0, patron de ANIM_ELECTRO en STATE_HURT). PLAYER_BURN_FRAMES paso a player.h.
- Globo: res/sprites/cowabunga_baloon.png (104x42) usa los colores de la paleta de las tortugas pero con OTROS indices (2,3,4,5 en vez de 4,7,10,13): tools/gen_cowabunga_baloon.py lo pasa a res/sprites/cowabunga_baloon_pal1.png (104x48 = 13x6 tiles, indices de PAL1: negro 1, gris 4, amarillo 7, gris 10, blanco 13). res/chars.res: `SPRITE cowabunga_bubble "/sprites/cowabunga_baloon_pal1.png" 13 6 FAST 0` (+ extern en res/chars.h). Se dibuja en PAL1 con depth minimo. ~1,2 KB en NEAR.
- Niveles: src/level2_1.c (OUT_CHEER entre OUT_WAIT y OUT_WALK), src/level3_1.c (XT_CHEER entre XT_WALK y XT_JUMP), src/level_snow.c (END_CHEER entre END_SETTLE y END_WALK), src/level_dojo.c (festejo antes del TRUE de bossUpdateDojo), src/level9_1.c (vcSt 1-4 en la fase 3: esperan a asentarse -> festejo -> caminan a la izquierda hasta salir; el temblor del tecnodromo se alarga hasta que salen, tope +200 cuadros, y despues el fundido a blanco de siempre).
- Solo gcc -fsyntax-only de los 7 .c tocados y rescomp del globo y de la hoja de Leo; NO compilado completo ni probado en consola/emulador. A mirar: altura/posicion del globo (CHEER_BUB_HEAD 88), alto del salto, que el pie no se corra (los cuadros nuevos no estan en la tabla playerFrameDXTab: dx 0), que la voz no la tape el sonido de la muerte del jefe, tiempos del festejo en cada final y que en 9-1 salgan todas antes del blanco.

## 17/11 (7) - La tapa de alcantarilla devuelta mata de un golpe al soldier que alcanza
- Pedido (Gustavo). src/enemy.h: LID_ENEMY_DMG 2 -> 99 (lo usan el 2-1 y la nieve: damageEnemy(..., LID_ENEMY_DMG) al alcanzar una tapa devuelta). La tapa sigue sin consumirse (barre a mas de uno, una vez por soldier) y suma 1 punto al dueno si lo mata. Solo gcc -fsyntax-only; NO probado en consola.

## 18/11 (1) - El salto de alegria con Cowabunga, solo en Mega Mode
- Pedido (Gustavo). res/player.c: cheerEnabled() = dificultad != DIFICULTAD_ARCADE; playerCheerStart no hace nada y playerCheerStep devuelve TRUE de una en Arcade Mode, asi que los finales (Bebop, Baxter, Tora, Shogun, Shredder) siguen sin la pausa, el salto, la voz ni el globo. En el 9-1 las tortugas igual caminan a la izquierda y salen en los dos modos. Solo gcc -fsyntax-only; NO probado en consola.

## 18/11 (2) - El fueguito bajo la cabeza de Krang que escapa (arcade, 9-1)
- Pedido (Gustavo, con el arte del fueguito). tools/gen_krang_flame.py recorta las 2 llamas de res/sprites/krang_flame_src.png (los domos rosas de abajo no se usan) y arma res/sprites/krang_flame_gen.png 64x32 (2 frames de 32x32, llama pegada arriba y centrada) pasando los colores al indice mas cercano de la paleta de Krang (PAL2: blanco celeste, amarillo, crema, marron claro y violeta para el borde). res/final_bosses.res: SPRITE krang_flame 4 4. src/krang.h/.c: Krang.headFlame; en el KRANG_HEAD el fueguito se crea al dejar de flotar (timer > KRANG_HEAD_FLOAT), va bajo la cabeza (KRANG_FLAME_DY 26 dentro de su celda), detras de ella, titila entre los 2 frames cada 4 cuadros y se libera junto con la cabeza (y en krangRelease).
- Solo gcc -fsyntax-only + rescomp de la hoja; NO compilado completo ni probado en consola. A mirar: que arranque pegado a la barbilla (KRANG_FLAME_DY), que los colores de PAL2 no se vean muy palidos (el arte original usa naranjas/salmon que PAL2 no tiene), y si lo queres tambien mientras flota.

## 18/11 (3) - PRUEBA: la intro cantada del arcade (title.wav) como PCM en lugar del vgm
- Pedido (Gustavo): ver si el audio cantado es usable en la consola. tools/gen_title_pcm.py convierte res/music/title.wav (mono 16 bit 20 kHz, ~13,1 s, picos al 100%) -> recorta la cola de silencio (fade de 0,15 s), resample con kaiser a 13300 Hz (el rate por defecto de XGM2; a 6650 la voz quedaria muy apagada), pico a 0,92 y cuantiza a 8 bit con dither TPDF + error feedback. Salidas: res/audio/intro_title_pcm.wav (16 bit con los valores ya de 8 bit, 167.168 B = 12,57 s en ROM) y res/audio/intro_title_preview.wav (8 bit unsigned: lo que suena en la consola, para oirlo en la PC). res/audio.res: WAV intro_title_pcm XGM2. src/intro_arcade.c: INTRO_TITLE_PCM 1 -> en el mismo punto donde arrancaba el vgm (1 s despues del cielo) se dispara con XGM2_playPCMEx por CH2 (prio 15, sin halfRate) y no suena musica FM/PSG; al saltear con START se corta con XGM2_stopPCM. INTRO_TITLE_PCM 0 vuelve al vgm. La musica del titulo (cinematic_fire.c) no se toco.
- Solo gcc -fsyntax-only + rescomp del WAV; NO compilado completo ni probado en consola. A mirar: calidad (todo el tema mezclado en 8 bit/13,3 kHz), distorsion/cortes del PCM durante los DMA de la intro (el Z80 pierde el bus), y la sincronia: el tema dura ~12,6 s contra 10,5 s del vgm, asi que el golpe final cae ~1-2 s tarde respecto de la linea de tiempo.

## 18/11 (4) - La intro cantada (PCM) tambien en la cinematica "Fire!!" y el titulo de la Scene 1
- Gustavo probo y seguia sonando el vgm: el ROM ya traia el PCM, pero lo que se oye tras elegir tortuga es la cinematica del rescate (cinematic_fire.c, T_MUSIC_IN) + showScene11Title, que tambien disparaban music_intro_arcade. res/scenes.h: INTRO_TITLE_PCM (interruptor unico, antes local de intro_arcade.c) e INTRO_TITLE_PCM_CINE_CH = CH3 (CH2 lleva la voz "Hang on, April"). cinematic_fire.c: en T_MUSIC_IN dispara intro_title_pcm por CH3 en vez del vgm. scenes.c: title11StopMusic espera a que termine el PCM de CH3 (XGM2_isPlaying() da FALSE de entrada porque ya no hay musica) y showScene11Title lo corta (XGM2_stopPCM) antes de entrar al nivel para que no se pise con music_level1.
- Solo gcc -fsyntax-only; NO probado en consola. Ojo: en este lugar el PCM arranca en el cuadro 34 de la cinematica y dura 12,6 s, asi que puede seguir sonando durante el titulo y cortarse al entrar al nivel.

## 18/11 (5) - Version 0.5.7 y por que la prueba del PCM no se oia
- src/scenes.c: GAME_VERSION 0.5.6 -> 0.5.7.
- Causa de que siguiera sonando el vgm viejo: la build SI compilaba (out/rom.bin con intro_title_pcm en 0xEDF00), pero tools/mapper/check_mapper.py falla ("lo NEAR pasa de 3 MB: 0x3259B0, faltan 150 KB") y por eso check_edition.py no regeneraba out/tmnt_megadrive_port_*_full(_pad5mb).bin: el emulador abria el _pad5mb.bin viejo. La zona NEAR (audio incluido: el PCM lo lee el Z80 directo) tenia solo ~12 KB de margen y el PCM mide 163 KB. Para probar sin pasar por el chequeo: out/test_intro_pcm_pad5mb.bin (copia de out/rom.bin con relleno 0xFF a 5 MB; en esa ROM los fondos de la nieve y del dojo, que quedan pasado 0x300000, se ven mal).
- Pendiente de decidir si el PCM se usa: habria que liberar ~150 KB NEAR (o dejar INTRO_TITLE_PCM 0 para publicar).

## 18/11 (6) - Los tiles de fondo del 3-1, 4-1 y 5-1 pasan a la zona FAR (para que entre el PCM de la intro)
- Pedido (Gustavo): liberar NEAR (check_mapper daba 0x3259B0, -150,4 KB). stage_bg.c es el unico que lee esos BIN, y solo en dos lugares: tileCpu (un tile por CPU) y el VDP_loadTileData de slotAcquire; los dos pasan ahora por FAR_SAFE(ptr, 32) (no-op si el dato esta en NEAR o sin mapper, asi que los demas niveles y LITE quedan igual). Si el metodo seria DMA_QUEUE y los tiles son FAR (>= 0x300000), baja a CPU (la cola corre en el VBlank con la ventana de banco quiza en otro lado). res: bg_sewer_tiles (78.400 B) -> res/level3_1_far.res (nuevo), bg_garage_tiles (69.248 B) -> level4_1_far.res, bg_freeway_tiles (75.840 B) -> level5_1_far.res; los mapas siguen NEAR. src/level3_1.c incluye level3_1_far.h. Libera 223.488 B (218,3 KB): NEAR queda ~3004 KB de 3072 (margen ~68 KB).
- Solo gcc -fsyntax-only (con -DENABLE_BANK_SWITCH=1) + rescomp del BIN; NO compilado completo ni probado. A mirar: que pase check_mapper, y en 3-1 / 4-1 / 5-1 que el fondo no tenga tiles rotos o negros al scrollear (sobre todo en hardware / Everdrive).

## 18/11 (7) - check_mapper.py reconoce los BIN de los .res FAR
- La 0.5.7 compilaba y linkeaba bien (out/rom.bin), pero check_mapper.py daba "NEAR hasta 0x45AF58" y cortaba el .bat antes de check_edition: solo contaba como FAR los simbolos *_data de un .res sin NEAR y los tres BIN movidos (bg_sewer_tiles, bg_garage_tiles, bg_freeway_tiles, ahora en 0x41E142+) no terminan en _data, asi que los tomaba como NEAR. tools/mapper/check_mapper.py: los BIN de un .res FAR cuentan como FAR. Resultado sobre la misma ROM: NEAR hasta 0x2EF2EC = 3004,7 KB, quedan 67,3 KB, OK. check_edition deja out/tmnt_megadrive_port_0.5.7_full(_pad5mb).bin.

## 18/11 (8) - Fabrica (5-1 del jugador, SCENE_7_1): 4 soldiers a la vez y los Mousers esperan
- Pedido (Gustavo): bajar los foots a 4 al mismo tiempo y que los Mousers no se activen hasta que queden solo dos foots en pantalla, para que no se llene de enemigos. src/level7_1.c: maxAlive1P 5 -> 4 (maxAlive2P ya era 4); en hole71Update un hueco no suelta su Mouser mientras stageAliveEnemies() > HL71_FOOTS_MAX (2): el contador de espera ya cumplido queda armado y sale en cuanto bajan a 2 o menos. Los huecos igual se abren, y la intro de Splinter y los Mousers ya sueltos no cambian. Ojo con la numeracion: "5-1" del jugador es SCENE_7_1 (la fabrica); la autopista (SCENE_5_1) es el 4-1.
- Solo gcc -fsyntax-only; NO probado en consola. A mirar: que los Mousers no queden esperando de mas (la oleada no avanza hasta que salen todos) y el ritmo de la 1ra oleada (3 morados + hueco).

## 18/11 (9) - La voz cantada de la intro con los samples nuevos + el vgm FM6 libre (en lugar del PCM largo)
- Pedido (Gustavo): usar su vgm de la intro y las voces extraidas (res/music/teenage_mutant_ninja_turtles.wav, heroes_in_a_half_shell.wav, turtle_power.wav; 11025 Hz 8 bit, 2,52 / 1,44 / 0,64 s, picos 59-83/128) en lugar del PCM de 163 KB de title.wav.
- tools/gen_intro_voice.py reescrito: resample a 13300 Hz (kaiser), compresion de tiempo sin cambiar el tono (WSOLA, 2,133/2,595 = tempo del arcade -> el del vgm), normaliza a pico 118 y deja res/audio/intro_voice/{tmnt,heroes,power}.wav (2,08 / 1,19 / 0,54 s: 50.688 B en total; con 6650 serian la mitad pero hay que reproducirlas con halfRate). tools/vgm_free_fm6.py sobre "01 - Opening Demo.vgm" (13.067 B; comprobado que FM5 sigue siendo copia exacta de FM4: 31 key on/off iguales) -> "01 - Opening Demo (FM6 libre).vgm" (95 escrituras descartadas, 630 movidas FM6->FM5): sin eso el DAC queda apagado y la voz sale muda.
- res/audio.res: WAV intro_vo_tmnt / intro_vo_heroes / intro_vo_power + XGM2 music_intro_arcade_vo (el vgm FM6 libre; la cinematica sigue con music_intro_arcade original) y intro_title_pcm comentado (sale de la ROM: -163 KB). res/scenes.h: INTRO_TITLE_PCM 0. src/intro_arcade.c: INTRO_VOICE 1 (tabla: TMNT a 2110 / 4150 / 6283 ms, Heroes a 8520, Turtle power a 9800, los tiempos de la version anterior de las voces; la musica baja a 55 mientras canta) y arranca music_intro_arcade_vo.
- NEAR: ~3004,7 KB - 163,3 KB + 53 KB = ~2894 KB (margen ~178 KB). Solo gcc -fsyntax-only + rescomp de las 3 voces y el vgm; NO compilado completo ni probado. A mirar: que la voz entre sobre el tema (tiempos de la tabla, se ajustan solos en introVo[]), volumen/ducking, y que no haya cortes por los DMA. La cinematica "Fire!!" queda con el vgm solo.

## 18/11 (10) - Audio corrupto al cambiar de BGM16 (Technodrome) a otro tema: que tiene de distinto el BGM16
- Nuevo dato del tester (0.5.6, MD2 PAL, Evergenesis): en el SOUND TEST, cambiando seguido entre BGM16 y BGM15/17, esos temas quedan corruptos. Ahi no hay portazo ni DMA de sprites: queda descartado lo que se toco el 16/11 (6) (que sigue siendo valido como mejora defensiva).
- Que tiene de distinto (medido, tools sobre los .vgm y xgm2tool): "16 - The Technodrome.vgm" (577 KB, modificado el 8/11) es vgm 1.60 con DAC en streaming (485.838 comandos 0x8n + 307 saltos 0xE0 + 1 bloque de 7.922 B + escribe 0x2B): compilado a XGM2 trae SDAT de 11.520 B (6 muestras PCM de bateria) y el driver las toca por el canal PCM de la musica. Los temas 06/14/15/17/18 compilan con SDAT 0 (FM+PSG puro; el 15 trae un bloque PCM pero no lo dispara). El comentario de audio.res decia "sin PCM": era de la version vieja del tema. Coincide con "desde 0.5.3". Solo el Sewers (BGM10, SDAT 37.632 B) mas lleva PCM dentro de la musica.
- Por que podria romper el cambio de tema (hipotesis, sin emulador): XGM2_play = XGM2_load (sube por Z80_upload la tabla de muestras del tema nuevo al Z80 mientras el viejo sigue sonando, con su PCM en curso) + XGM2_playTrack (el comando de play recien despues); el sound test mandaba el play ENCIMA del tema anterior, sin stop. El comando de play del driver reinicia el estado del DAC (DAC_ENABLE = 0) con un PCM aun en curso.
- Cambios: (1) src/scenes.c, sound test: al cambiar de pista con una sonando, XGM2_stop() + 2 cuadros (SYS_doVBlankProcess x2, como boss_vo) y recien el play. (2) tools/vgm_strip_dac.py: deja el vgm sin DAC (mismo largo, 2.077.542 muestras, mismo punto de loop, juntando las esperas: 87 KB, compila a 9 KB con SDAT 0) -> "16 - The Technodrome (sin PCM).vgm". (3) res/audio.res: linea comentada para probar A/B (music_technodrome sin PCM) y comentario corregido. El juego sigue con el tema original.
- Solo chequeo de sintaxis + xgm2tool; NO probado. Prueba sugerida: (a) con este cambio, repetir el cambio BGM16 <-> 15/17 en el sound test; (b) si sigue, usar la version "sin PCM": si ahi deja de pasar, la causa es el PCM dentro del tema (habria que pedirle a Sansenpai35 una version sin DAC o con la bateria en PSG/FM).

## 18/11 (11) - Spritesheets de Foot Soldiers armadas desde los rips del arcade
- Pedido: los PNG de "animations (1)" tienen piezas cortadas (ej. enemy_hang_in_start: botas arriba, cuerpo abajo). Causa: las piezas que salen por el borde inferior del lienzo dan la vuelta en vertical (modulo H).
- tools/gen_footsoldier_sheets.py: detecta componentes que tocan la fila 0 y empalman con las columnas de la ultima fila de un cuerpo cortado, las baja +H y extiende el lienzo; detecta el ancho de celda; clasifica por paleta (morado, blanco_azulado, naranja, rosa, fucsia_azul, amarillo, granate) y escribe por color: animaciones/*.png, spritesheet_<color>.png, _vista_previa.png + manifest.json.
- Salida fuera del repo: Downloads/footsoldiers_armados. Solo se reubican piezas con empalme exacto (11 animaciones); las armas sueltas quedan como en el rip.
- Solo verificado visualmente con hojas antes/despues; no afecta al juego.

## 18/11 (12) - Parquimetro (2-1) y cartel 20 MPH (4-1) lanzados: matan de un golpe a TODO soldier que tocan
- Causa probable: el bucle de golpes usaba enemyCanBeHit(), que descarta a los soldiers en HURT o con invincible; un soldier recien golpeado por la tortuga (o en su ventana de invencibilidad) era atravesado por el parquimetro sin morir.
- Cambios: enemy.c/h enemyCanBeKilledByProp() (solo excluye DEAD/INACTIVE/SPAWNING); level2_1.c y level4_1.c usan esa funcion, ponen invincible=0 antes de damageEnemy y, si muere, lo lanzan con enemyDeathPush en el sentido del objeto (sin sfxBoom: suena al caer, como los golpes normales). metersHitEnemy suma el parametro dir.
- Solo chequeo de sintaxis; NO probado en emulador. Prueba: golpear un soldier y tirarle el parquimetro encima; pasar el parquimetro por 3-4 soldiers seguidos.

## 18/11 (13) - Robot del latigo (Rodney): rayos de 32 px que nacen en la punta del arma
- Pedido (Gustavo): el laser parece demasiado largo o salen dos a la vez, y esta un poco desalineado del arma.
- Causa: la rafaga son 3 rayos cada ROBOT_BOLT_GAP=4 frames a 8 px/f (32 px entre uno y otro) pero cada rayo usaba la anim LASER de whip_waves, que crece 32 -> 64 -> 96 px: se solapaban y formaban una linea de ~160 px. Ademas nacian en el CENTRO del cuerpo (r->x), unos 33 px antes del aro de la punta del arma (medido en robot_whip.png anim 9: aro en x~51 de la celda, linea pintada desde x~61; centro del cuerpo = 28).
- Cambios (robot.c/.h): cada rayo es el cuadro 0 fijo (32 px, sin auto-animacion); nacen a ROBOT_BOLT_MUZZLE=33 px del centro (espejado segun dir); la caja de golpe, el corte fuera de camara y el origen del empuje usan ROBOT_BOLT_W=32 en vez de WHIP_SPRITE_W=96; boltCellX corre la celda 96x16 con HFlip (la linea queda en los 32 px de la derecha).
- Solo chequeo de sintaxis; NO probado en emulador. A ajustar de vista: ROBOT_BOLT_MUZZLE (+-2 px), ROBOT_BOLT_GAP (si queres huecos entre rayos: 6 -> dashes de 32 con 16 de aire). Ojo: los cuadros 3-7 del propio robot traen pintada una linea de ~28 px (carga del arma); si se ve doble con los rayos, es eso y no un spawn extra.

## 18/11 (14) - Robot del latigo: sin parpadeo al ser golpeado y con el sonido de Baxter
- robot.c: robotRender ya no oculta el sprite mientras dura la invulnerabilidad (ROBOT_INVULN_T sigue igual: solo se saca el titilar). robotDamage suena baxter_hit_sfx (el de golpear a Baxter) en vez de mouser_hit_sfx.
- Solo chequeo de sintaxis; NO probado en emulador.

## 18/11 (15) - Robot del latigo: latigo mas rapido y menos desplazamiento (no se va de pantalla)
- robot.h: ROBOT_THROW_TICKS 3 -> 2 (lanzamiento y recogida del latigo 1,5x mas rapidos). ROBOT_FLEE_BEHIND 80 -> 56 (rueda menos despues de pasar a la tortuga). Nuevos ROBOT_EDGE_MARGIN=64 y ROBOT_SCREEN_PAD=24.
- robot.c: el rush frena a ROBOT_EDGE_MARGIN px del borde de pantalla (antes frenaba AL salir de camara y el derrape de ~36 px lo sacaba); al final del update, en HURT/BRAKE/FLEE el centro del cuerpo se clampa a la pantalla +-ROBOT_SCREEN_PAD (el empuje del golpe de 75 px tampoco lo saca).
- Solo chequeo de sintaxis; NO probado en emulador. Ajustes de vista: ROBOT_THROW_TICKS (1 = el doble), ROBOT_FLEE_BEHIND, ROBOT_EDGE_MARGIN.

## 18/11 (16) - Baxter: explosiones multiples al morir (como Granitor)
- baxter.c: ademas de la explosion central (sin cambios: FULL/HALF/QUARTER) explotan BAXTER_XBOOMS=4 mas alrededor de la nave (offsets -26,-20 / 24,14 / 6,-32 / -16,24), una cada BAXTER_XBOOM_GAP=14 cuadros, a BAXTER_XBOOM_TICKS=5 ticks por frame, cada una con sfxBoom(15). Mismo patron que gBooms de granitor.c.
- VRAM (la cloaca tiene ~210 tiles libres con una tortuga, ~70 con dos): las extra usan HALF (2T) o QUARTER (T, un cuarto + 3 espejos); si ni el QUARTER entra no se ven pero suenan. sprDefragLock sigue en 1 mientras haya alguna.
- BAXTER_DEAD ahora dura hasta que termina la central Y las extra (~+0,6 s); recien ahi pasa a GONE (el fin de la pelea espera GONE). baxterRelease libera las extra.
- Solo chequeo de sintaxis; NO probado en emulador. Mirar: que no falte VRAM con 2 jugadores, y que el final del nivel no se sienta demorado. Ajustes: BAXTER_XBOOMS/_GAP/_TICKS y xbOff.

## 18/11 (17) - Garage 4-1: las tortugas entran saltando desde la marca del piso
- stage_level.h/.c: campos opt-in enterJump/enterFeetX/enterFeetY. Con enterJump los jugadores arrancan escondidos y tras el fundido aparecen sobre la marca (offsets por jugador) y saltan a la derecha (deriva STAGE_ENTER_VX=1 px/f en el aire). Limite izquierdo relajado STAGE_ENTER_LEFT=48 hasta que aterrizan.
- res/player.c/.h: playerJumpIn() (mismo arranque que el salto del arcade, sin patada, mirando a la derecha).
- level4_1.c: enterJump=TRUE, pies en (31,186) mundo (rombo oscuro abajo a la izquierda del fondo). Ajustables.
- Solo chequeo de sintaxis, no probado en emulador.

## 18/11 (18) - Technodrome: 3 robots del latigo antes de Traag + culatazo de Traag alcanza al que salta
- level8_1.c: al limpiar la ultima oleada de abajo y llegar la camara al fondo (4352) salen 3 Roadkill Rodney (de a uno, L8_ROB_GAP=30 cuadros) y la camara queda trabada; Traag no entra hasta que los 3 estan destruidos (robSt). rob8Spawn/rob8Update/rob8Release. Tunables: L8_ROB_* (x de salida, tope derecho 4540 por la pared en diagonal, lanes 2716/2756/2796).
- robot.c: el robot ahora resta stageCamY al dibujar (sprite, rayos, globo): la sala de Traag tiene camara vertical y antes se dibujaba corrido (los otros niveles tienen stageCamY=0 o ya lo usaban igual que el player).
- player.c/.h: playerHitBarsKnockdownAir(): derriba tambien a la tortuga saltando (la baja al piso). Causa del bug: traagBlowHits usaba playerHitBarsKnockdown, que descarta STATE_JUMPING (playerCanBeHit) aunque el culatazo ya habia marcado hitMask y sonado.
- traag.c: el culatazo usa la version Air. Las cajas de altura (BLOW_BOX/zOverlap) no se tocaron: ya cubren altura baja y media; solo no alcanza un salto muy alto (>~83 px, no se da).
- Solo chequeo de sintaxis, no probado en emulador.

## 18/11 (19) - Creditos: "THANK YOU TO THE COMMUNITY!" -> SPECIAL THANKS con los 33 nombres
- ending.c: CreditEntry.more[3]; 7 pantallas "SPECIAL THANKS" con 5 nombres (rol en fila 1, nombres en 3,5,7,9,11; las dos ultimas con 4). MAMDOUH_MADUAR va como "MAMDOUH MADUAR" (la fuente arcade no tiene guion bajo). El tiempo por pantalla se reparte solo segun el vgm (como antes).
- Solo chequeo de sintaxis, no probado en emulador.

## 18/11 (20) - Garage: la camioneta TCRI abre mas rapido y suelta 3 morados que SALTAN de la caja; los blancos despues
- level4_1.c: apertura de puertas TRUCK_STEP_TICKS 5 -> 2 (TRUCK_WAIT_OPEN 6). Oleada x 415 partida en dos: {SP_TRUCK} y despues {W,W} por la derecha; lvl41WaveBusy (waveBusy) retiene la segunda hasta que los 3 morados esten muertos. Los 3 se cargan escondidos mientras abren (truckSpawnNext) y al estar la caja abierta aparecen juntos (truckGo).
- enemy.c/.h: initEnemyVanJumpSpawn + enemyVanGo + vanStep (lidThrow 6 agachado/escondido, 7 salto, 8 aterrizaje; fila de salto del morado, cuadros 1/2/3). Arco: impulso ENEMY_VAN_V0_Q 1250 (~48 px sobre la caja, ~44 cuadros), gravedad la de la ventana; cada uno con su vx (-288/0/+288 Q8 = izquierda, recto, derecha) para separarse. ENEMY_VAN_HOLD 16 cuadros agachados tras la orden.
- stage_level.c/.h: STAGE_FROM_TRUCK_JUMP + stageSpawnTruckJumper(type,x,y,vxQ).
- Solo chequeo de sintaxis, no probado en emulador.

## 18/11 (21) - Garage: puerta de la camioneta sin tirones + maximo 4 foots a la vez
- stage_bg.c sbgSetVariant: solo suelta/sube las celdas que CAMBIAN entre una variante y la otra (antes soltaba y re-subia por CPU las 176 celdas de las puertas en cada cuadro de la apertura aunque el tile fuera el mismo: tirones en cada paso, la puerta se veia lenta y rara). Vale para todas las regiones variables (auto, puerta del ascensor, camioneta, Dojo).
- level4_1.c: TRUCK_STEP_TICKS 2 -> 3; maxAlive1P 5 -> 4 (2P ya era 4).
- Los cuadros intermedios del arte (gen_level4_1_bg.py, TRUCK_FRAMES) no se tocaron: se ven bien en los renders; si siguen raros hay que ver la captura.
- Solo chequeo de sintaxis, no probado en emulador.

## 18/11 (22) - Garage: la cola del camion verde sigue tapando al auto cuando arranca
- Causa: la variante 1 de la region CAR (el hueco) era el fondo pelado: al arrancar el auto desaparecia la parte de la cola del camion que cae dentro de la region (x 688-723) y el auto (sprite, por delante de todo) pasaba por encima de la cola de golpe.
- tools/gen_level4_1_bg.py: variante 1 = hueco + cola, con las 48 celdas enteras de la cola (cols 86-89, filas 3-14) en PRIORIDAD ALTA (bit 15 de la entrada); variante 2 = igual sin prioridad. Regenerados bg_garage_tiles.bin / bg_garage_var.bin / level4_1_bg.h.
- stage_bg.c: cellPrio() (bit 15, solo formato ancho) en sbgSetVariant y en colLoad (ruta de regiones).
- level4_1.c: al arrancar el auto variante 1; cuando su borde izquierdo pasa x 720 (LVL41_CAR_TAIL_END_X) pasa a la variante 2 (las tortugas que caminen ahi no quedan tapadas por la cola). Render de control del cuadro inicial (sprite + celdas con prioridad por encima) = identico al auto estacionado.
- Pendiente de ver en emulador: que el VDP ponga las celdas de BG_B con prioridad alta por encima de los sprites normales (asi es el orden de capas del VDP), y que el HUD/fgTop no cambie.
- Solo chequeo de sintaxis, no probado en emulador.

## 18/11 (23) - Puertas de la camioneta: graficos rotos al abrir (cache de tiles) + morado visible antes de tiempo
- stage_bg.c sbgSetVariant: ahora PIDE y dibuja las celdas nuevas y recien despues suelta las viejas. Antes soltaba primero: la subida por CPU de un tile nuevo podia pisar el slot de uno viejo que otra celda todavia mostraba (tarda mas de un cuadro) y se veian tiles cambiados de lugar (puntos amarillos, barras, triangulo) mientras abria. Pico simulado con el mapa real: 634 slots de 675 (LVL41_BG_WORST+64).
- enemy.c updateEnemyN: el AUTO_FAST de cada cuadro del morado ya no pisa el HIDDEN del que espera en la camioneta (lidThrow 6 sin vanHold): se veia agachado dentro con las puertas cerradas, de a uno.
- Solo chequeo de sintaxis, NO probado en emulador. Si el glitch sigue: hacer clean build (rescomp puede no regenerar los .bin) y mandar captura.

## 18/11 (24) - Garage: los foot de la pistola bajan en fila desde atras de la camioneta verde (3 en vez de 4)
- Oleada x 790 de level4_1.c: { G, G, G, W } (antes G x4 + W); los G con side nuevo STAGE_FROM_BACK_DOWN (x 735/780/825, ~45 px de separacion).
- stage_level: STAGE_FROM_BACK_DOWN nace en el fondo del piso (como STAGE_FROM_BACK) pero ya no camina de costado: enemy.c initEnemyWalkDownSpawn (somersault 4, campo downY) baja 1 px/frame por Y hasta STAGE_BACKDOWN_LANE_PCT (62% del piso) y ahi pasa a CHASE. Salen de a uno (spawnGate, 20 cuadros), asi forman una pared delante del jugador.
- Limite: el sprite se dibuja SOBRE el fondo, no tapado por la camioneta (sin prioridad de tiles como en el auto): aparecen en la base de la camioneta, no "detras" de verdad.
- Solo chequeo de sintaxis, NO probado en emulador.

## 18/11 (25) - Garage: el auto arrolla foots decorativos + pelea larga de 30 foots antes de Bebop
- level4_1.c (VISUAL): al arrancar el auto (CAR_WAIT -> CAR_DRIVE) entran por la derecha 3 morados DECORATIVOS (sprites sueltos, no Enemy: no cuentan para oleadas, no se golpean ni lastiman, solo si entra su hoja en VRAM). Se calcula de antemano por donde pasa el auto (misma cuenta de CAR_DRIVE) para que lleguen a su lane justo cuando la franja de atropello (CAR_HIT_*) los alcanza; cada uno sale volando con la anim EXPLODE (48 cuadros), sfxHit y un arco. Simulado en Python con camX 480-680: los 3 chocan (cuadros 19/26/32), velocidad de entrada ~1-4 px/f con la camara real (520-600).
- stage_level: StageLevel.fillTotal/fillFrom. La ULTIMA oleada completa su cantidad hasta que el total de soldiers soltados desde la oleada fillFrom llegue a fillTotal (repite sus entradas en orden, hay que matarlos todos: el jefe espera alive == 0). Salen a medida que mueren por el tope de vivos.
- level4_1: .fillFrom = 7 (oleada de la pistola, x 790) y .fillTotal = 30; la ultima oleada (x 1009) pasa a 8 entradas mezcladas { G, P, W, O, Y, P, W, O } con lados alternados. Previos: 4 + 1 + 2 = 7, la ultima aporta 23.
- Solo chequeo de sintaxis, NO probado en emulador.

## 18/11 (26) - Garage: los barriles tardan mas en explotar y explotan con la explosion GRANDE de Baxter
- Mecha: BARREL_FUSE_LOOPS 2 -> 3 (de ~40 a ~60 ticks).
- Explosion: garage_boom_big (res/level4_1_far.res, FAR, FAST; 8 cuadros x 4 cuartos de 64x64 = la explosion de Baxter 128x128) generada por tools/gen_garage_boom_big.py con la paleta del fondo (PAL0): blanco -> amarillo claro 11, amarillo -> naranja 14, naranja -> 13, rojo -> 12 (con el gris 5 el destello quedaba un disco gris apagado). level4_1.c la arma como baxter.c: FULL 256 tiles / HALF 128 / QUARTER 64 segun la VRAM libre (espejos; sprDefragLock como contador mientras dura). BOOM_FRAMES 8 x BOOM_TICKS 5. Se saco garage_boom (TNT) de level4_1.res.
- El area de dano de la explosion NO cambia (BOOM_RADIUS_X 40 / Y 22): solo el dibujo es mas grande.
- rescomp acepta el sprite (14 KB empaquetados). Solo chequeo de sintaxis, NO probado en emulador; hace falta clean build (res nuevo).

## 19/11 (27) - Version 0.5.8
- GAME_VERSION 0.5.7 -> 0.5.8 (src/scenes.c; sale en el menu de titulo y en el nombre de la ROM de check_edition.py).

## 19/11 (28) - Plataformas/escalones como el arcade: saltos intermedios y enemigos en bordes
Revisado el port del arcade (turtle_raise_floor / enemy hop). stage_level.c ledgePlayer (cloaca 3-1 y Factory 7-1): en el aire, entrar a la cara del escalon desde abajo con altura >= 8 px SUBE y apoya arriba (descuenta la altura; si no queda, aterriza arriba al cuadro siguiente); con menos altura lo frena en el borde de abajo; pasar el borde de arriba en el aire cae abajo (fall). level2_1.c playerStepStreet: misma regla para la cornisa (entrar a la pared desde la calle en el aire con z>=8 -> cornisa; saltando desde la cornisa y pasando el borde -> cae a la calle). ledgeEnemy: el soldier caminando solo cambia de piso si el objetivo esta en el OTRO piso (si no, se queda en su borde y sigue en X): corrige la oscilacion arriba/abajo en el borde de la Factory. Solo chequeo de sintaxis, NO probado en emulador.

## 19/11 (29) - Plataformas: salto con arco completo, Factory sin pared en los costados y cara bien alineada
(1) Subir a plataforma/escalon/cornisa en el aire ya no teletransporta: al entrar a la cara con z>=8 queda "subiendo" (mount) y el salto sigue su arco; apoya arriba cuando la altura alcanza al piso de arriba o al empezar a caer (stage_level.c ledgePlayer, level2_1.c playerStepStreet). (2) Factory: PLAT_BOT 128 -> 137 (medido sobre bg_factory.png: cara hasta la fila 136, piso desde la 137; antes se podia pisar la pared). (3) Factory: ledgeSideDrop (antes de clampWalk): parado arriba, pasar la diagonal del frente cae al piso de abajo y salir del tramo cae al piso de afuera (stageWalkTopAt), caminando o en el aire; ya no es pared invisible. Solo chequeo de sintaxis, NO probado en emulador.

## 19/11 (30) - Garage, MEGA MODE: jefe Baxter-mosca (reemplaza a Bebop+Rocksteady; Arcade igual)
- Hoja nueva res/images/lvl_4_garage/Baxter Stockman final.png -> tools/gen_baxter_fly.py la segmenta (122 recuadros) y genera res/sprites/baxter_fly_{,beam_h_,beam_d_,bullet_}gen.png + src/baxter_fly_art.h (celdas 112x104, pelo como ancla; manos amarillas como sprites aparte). 4 SPRITE nuevos en res/level4_1_far.res (FAST, FAR; rescomp OK, ~34 KB de ROM). Paleta en PAL2 (PAL3 sigue con April).
- src/baxter_fly.c/.h: maquina de estados segun el video: entra por la derecha, vuela ALTO cruzando la pantalla; RAFAGA diagonal a ~110 px; PICADA a la lane de la tortuga con balas rasantes; MANO AEREA diagonal (el rayo baja hasta el piso); ATERRIZA y CAMINA con la pistola, con rafagas rasantes o la mano HORIZONTAL (a pie). Derribo cada tercio de vida (BXF_HP 60 escalado por diffBossHp), muerte con garage_boom_big. Golpes via playerAttackHitsFlying; balas/manos via playerHitProjectile.
- level4_1.c: flyMode = dificultad != DIFICULTAD_ARCADE elige Baxter-mosca (yippee_vo, bossMusicSetBosses(1)) en vez de Bebop+Rocksteady; bossDying/bothGone/release adaptados.
- Solo chequeo de sintaxis + rescomp, NO probado en emulador. A afinar jugando: alineacion de la mano diagonal con la pistola, hitboxes de las manos, tiempos/probabilidades de ataque, VRAM con 2 jugadores (cuerpo 14x13 tiles), colores de April.

## 19/11 (31) - Baxter-mosca: vuelo con los frames de alas, 1 golpe por patada voladora, sonidos de jefe humanoide, muerte sin explosion
- Vuelo/entrada/acercamiento usan ahora los cuadros 11-14 del sheet (alas atras/arriba, los de la captura de Gustavo) en vez de los de caminar en el piso; la ranfaga en el aire alterna los cuadros con fogonazo (4,5,6) y sin (7,8,9) y el fogonazo solo aparece al disparar (FIRE pasa a 6 cuadros; la hoja generada queda de 672x1040).
- Patada voladora: un solo golpe por patada (kickLock por jugador, se libera cuando termina la patada). Los demas golpes siguen con la invulnerabilidad corta de siempre.
- Sonidos: al golpearlo suena boss_hit (el de Bebop/Rocksteady); sus disparos usan la ametralladora (sfxMachinegun) y la mano aerea el arma de Bebop (sfxBebopGun).
- Muerte: sin explosion. Con el golpe fatal suena el grito de Rocksteady (boss_scream_rocksteady_vo), cae, queda tirado (cuadro DOWN) y parpadea cada vez mas rapido hasta desaparecer (BXF_DEAD_T 120 f). Se saco el codigo de garage_boom_big de baxter_fly.c.
- Solo chequeo de sintaxis + rescomp, NO probado en emulador.

## 20/11 (1) - Skate (carretera): camioneta sin doble puerta y menos foots
- Camioneta del final (level6_1.c, sprites): el cuerpo sk_van_body era el dibujo ABIERTO, que ya trae el panel (4 cajas) pintado a la izquierda, y encima se dibujaba el sprite del panel cerrado: salia con DOBLE puerta (8 cajas, sin ver el interior). tools/gen_skate_van.py ahora arma el cuerpo con el dibujo CERRADO + el interior del abierto en el hueco (igual que los estados de gen_garage_van.py), SIN panel; el panel es solo sk_van_door y ahora se ve siempre (antes se escondia en el estado 3 porque el cuerpo lo traia). Verificado componiendo cuerpo + panel en los estados 0 y 3 (un solo panel; abierto deja ver el interior). rescomp OK (sk_van_body 172/160/145 tiles por tira).
- Oleadas de soldiers de waves61 recortadas ~1/3 (de a 3+3 a 2+2, cuchillos 6 -> 4 / 4 -> 3, etc.; los helicopteros no se tocaron) y maxAlive 5/4 -> 4/3 (1P/2P).
- Solo chequeo de sintaxis + rescomp, NO probado en emulador. A mirar: que la camioneta se vea con un solo panel al entrar, al abrir (el panel se corre hasta x=1 y deja ver el interior) y al cerrar; que el panel no desaparezca por el presupuesto del SAT (vanBudget lo pone ultimo).

## 20/11 (2) - Skate: sonidos, voz, globo y musica de la camioneta del final
- Al entrar la camioneta suena car_highway_sfx (el mismo que los autos de la autopista; antes car_sfx, un placeholder) y el tema del nivel se apaga con XGM2_fadeOutAndStop(30 cuadros); al terminar el fade arranca music_scene_clear (setLoopNumber(0) antes, como en stage_level.c; el cierre del nivel ya lo vuelve a -1).
- "Hang on, guys!": res/audio/hang_on_guys.wav (20 kHz 16 bit, 1,06 s) -> res/audio/6650/hang_on_guys.wav (puntas recortadas, rms ~20,5% con rodilla tanh, 6650 Hz; el original queda) = hang_on_guys_vo (6400 B en ROM, audio.res). Suena en el canal de las voces (CH2, prio 15) cuando salta la primera tortuga a la camioneta, junto con el globo hang_on_guys_bubble (sheet de globos, caja 188,168 -> tools/gen_globos.py; sprite 8x4 en level6_1.res, PAL1), que dura lo que la voz + 6 cuadros y tiene la punta sobre el parabrisas (VAN_BUB_DX/VAN_BUB_WY).
- Impacto con la curva del final: suena elevator_tecnodrome_sfx (CH3, una vez, sin loop) y VAN_HOLD_T pasa de 4 a 40 cuadros (la imagen queda un momento en el choque); se corta con XGM2_stopPCM antes de la cutscene.
- Solo chequeo de sintaxis + rescomp, NO probado en emulador. A mirar: que el fade no corte la voz/sfx (el fade es de la musica), que el jingle de stage clear (~4 s) no se superponga con el "Hang on" (volumen), la posicion del globo respecto de la cabina, y que el panel de la puerta no se oculte por el presupuesto del SAT con el globo en pantalla. Ajustes: VAN_MUS_FADE_F, VAN_VOL_CLEAR, VAN_HOLD_T.

## 20/11 (3) - Skate: al cortarse el nivel los soldiers y helicopteros explotan; el jingle de stage clear no sonaba
- forceEndX (stage_level.c): antes los soldiers vivos se liberaban sin mas. Ahora, si estan a la vista, explotan donde estan por el hook nuevo StageLevel.levelEnemyBoom (level6_1: boomAt, la explosion chica; BOOM_MAX 3 -> 5). lvl61Dismiss hace lo mismo con los helicopteros.
- Stage clear mudo: XGM2_fadeOutAndStop termina con un XGM2_stop() propio dentro del VBlank, y el jingle arrancaba justo ese cuadro (contador propio de 30 cuadros = el del fade) y quedaba pisado. Ahora vanExtrasUpdate espera a !XGM2_isProcessingFade() (minimo FADE_F+2 cuadros, tope FADE_F+90) y recien ahi hace stop/setLoopNumber(0)/playMusicVol.
- Solo chequeo de sintaxis, NO probado en emulador.

## 20/11 (4) - Skate: el stage clear sigue sonando por la cutscene del choque y termina con ella
- Antes el jingle (corto, sin loop) se acababa en plena escena de la camioneta y, ademas, stage_level lo cortaba (XGM2_stop) al ganar y clearScene lo volvia a cortar. Ahora: level6_1 lo arranca en LOOP (setLoopNumber(-1)); stage_level no toca la musica con noClearMusic y limpia con clearSceneEx(TRUE); cutImage (cut_scenes.c, SCENE_CUT_VAN) recibe keepMusic y lo apaga con un XGM2_fadeOutAndStop junto con el fundido final (despues vuelve setLoopNumber(-1)).
- Ojo: si el jingle dura 2-4 s se va a repetir varias veces hasta el final de la cutscene. Alternativa: tocarlo una sola vez, arrancandolo a destiempo para que termine con la cutscene.
- Solo chequeo de sintaxis, NO probado en emulador.

## 20/11 (5) - Skate: el stage clear suena una sola vez, desde el choque de la camioneta
- Se saca el loop. Al entrar la camioneta solo hace fade el tema del nivel (y queda en silencio); el stage clear arranca UNA vez en el choque (vanClearJingle, setLoopNumber(0), junto al sfx del ascensor) y no se corta al pasar a la cutscene (keepMusic en cutImage); si todavia suena al final se apaga con el fundido. Puede quedar un tramo de la cutscene sin musica (pedido).
- Solo chequeo de sintaxis, NO probado en emulador.

## 20/11 (6) - 2-1: los foots caminan unos px mas arriba en la cornisa
- Con los pies en LVL21_PLAT_Y1 (103, el borde de la plataforma) se los veia caminar SOBRE el borde. Ahora el sprite del soldier que esta en la cornisa (o trepando/bajando por ahi) se dibuja LVL21_PLAT_FOE_UP = 4 px mas arriba; el desplazamiento entra/sale de a poco al trepar o bajar (no hay salto visual). Solo cambia el dibujo: la Y logica (golpes, topes, anti-traba) no se toca. Los jugadores no cambian.
- Solo chequeo de sintaxis, NO probado en emulador.

## 20/11 (7) - La dinamita explota con la explosion de Baxter (1-1, 2-1, 7-1) y su radio de dano sube
- Modulo nuevo src/baxter_boom.c/.h: fw_bomb_boom (4 cuartos de 64x64 = 128x128, 8 cuadros x 4 ticks = 32 cuadros), de a una, con la misma logica de VRAM que idle_missile.c (2+2 espejos, o 1+3 espejos con poco lugar, sin VRAM devuelve FALSE).
- enemy.c: al terminar los rebotes el cartucho ya no pide explosion_sprite (64x64) sino baxBoomStart centrada donde estaba la chica (y1-32). Si no entra en la VRAM cae a la chica de antes (tnt.big). El estado de explosion dura 32 cuadros con la grande (42 con la chica). tntInit/tntReleaseAll tambien manejan la nueva. Lo usan todos los niveles con dinamita porque es el mismo tnt de enemy.c (scenes.c 1-1, level2_1, level7_1).
- Dano: TNT_BLAST_RADIUS_X 40 -> 72 y _Y 26 -> 36 (la explosion es el doble de ancha); la ventana de dano sigue en 24 cuadros.
- Ojo VRAM: la grande ocupa 64-128 tiles de sprites mientras dura; en 2-1 (anillo ajustado) puede caer a la chica.
- Solo chequeo de sintaxis, NO probado en emulador.

## 20/11 (8) - Version 0.5.9
- GAME_VERSION 0.5.8 -> 0.5.9 (scenes.c).

## 20/11 (9) - Feedback de un video: el especial cuesta 1 barra y solo si conecta; Raph mata de una; la alcantarilla no resta vida en Mega Mode
- Especial (player.c/.h): PLAYER_SPECIAL_COST 2 -> 1. startSpecial ya no cobra al arrancar: lo hace playerAttackLanded (todos los golpes que conectan pasan por ahi: soldiers, jefes, proyectiles) en el PRIMER impacto, una sola vez por especial (Player.specialPaid). Si no toca a nadie, no cuesta. Sigue sin dejarlo en 0 y sin cobrar en Arcade Mode.
- Raph (enemy.c, enemyPlayerDamage): el giro con patada (boton A) deja de pegar como patada voladora (3 golpes + derribo, pedido del 15/11): ahora, como el resto de los especiales, mata de una a los soldiers (isPlayerKillAttack).
- Alcantarilla abierta (playerManholeFall): en Mega Mode NO resta barras (la caida y la animacion siguen igual); en Arcade Mode cuesta PLAYER_MANHOLE_DMG como antes.
- Solo chequeo de sintaxis (player.c, enemy.c), NO probado en emulador. Mirar: el especial en el aire sin enemigos no baja la barra; al pegar baja 1 y una sola vez aunque conecte a varios; con 1 barra no cuesta; jefes tambien cobran; caer por una alcantarilla en Mega Mode no baja la barra pero si en Arcade.

## 20/11 (10) - Feedback de un video: robots con 2 patadas voladoras; el especial cubre 360 grados y es intocable
- Robots del latigo (robot.c/.h, usados en 1-1/scenes.c, 5-1, 7-1, 8-1): la patada voladora pegaba como un golpe comun (2 de 12: 6 patadas). Ahora ROBOT_KICK_DMG = 6: DOS patadas lo matan, como en el arcade. Nuevo robotDamageFor(p) (especial 7, patada voladora/giro aereo 6, resto 2) reemplaza los 4 calculos repetidos en los niveles. Vale en los dos modos. Los Mousers de Baxter ya morian de un golpe y el robot de Frosty tiene 2 golpes: no se tocaron.
- Especial (player.c): playerAttackHitsBand mide al objetivo que esta ATRAS como si estuviera adelante (mismo alcance del frame) mientras dura un especial: cubre 360 grados (soldiers, jefes, robots, proyectiles). Solo cambia el lado: los frames que pegan siguen siendo los de las tablas.
- playerCanBeHit/playerCanBeHitAir: TODOS los especiales (B+C, A, giro de Raph) son intocables mientras dura el ataque (antes solo el giro con patada de Raph, desde el 03/11).
- Solo chequeo de sintaxis, NO probado en emulador. Mirar: especial con un soldier atras y otro adelante (pegan los dos); un golpe enemigo durante el especial no hace dano ni corta el giro; robot con 2 patadas voladoras muere (la 1ra lo despide, la 2da lo mata); con un especial 2 especiales. Ojo balance: con intocable + 360 el especial es mas fuerte para todas las tortugas; si es mucho, sacar el espejo de dx o la intocabilidad de B+C.

## 20/11 (11) - Se saca el golpe en 360 grados del especial
- Revision pedida: no hay dato del arcade que lo confirme (la carpeta arcade_reverse_eng no tiene la hitbox del especial; Wikipedia y Turtlepedia solo dicen que es un giro/barrido con el arma en un saltito, y que Raph rueda y termina con una patada/sai). Se revierte el espejo de dx de (10): el especial vuelve a pegar solo adelante (+ PLAYER_ATK_BACK 12 atras), con los frames que pegan de las tablas.
- Se mantiene lo demas de (10) (intocable durante el especial, robots con 2 patadas voladoras); tampoco hay dato del arcade sobre la intocabilidad: queda por el feedback del video.
- Solo chequeo de sintaxis, NO probado en emulador.

## 20/11 (12) - Alcantarilla abierta: la tortuga se centra en el agujero al caer
- Problema (feedback de un video: "la animacion al caer no esta bien ajustada"): la trampa se dispara con los pies hasta 12 px en X y 10 en Y del centro del agujero (2-1) y la secuencia de caida se dibujaba donde la tortuga pisaba, asi que podia hundirse corrida respecto del hueco.
- Cambios: player.c/.h: playerManholeFallAt(p, cenX, cenY, outX, outY) = playerManholeFall + centrado: en la fase 1 (hundiendose, 3 frames x 7 ticks) p->x/p->y van hacia el centro del agujero a 1 px por tick y al terminar quedan exactos (campos nuevos mhCenX/mhCenY/mhCenOn). La salida (fase 3) ya salia desde ahi y reaparece abajo como siempre. playerManholeFall queda igual (sin centrar) por compatibilidad. Los 3 llamadores (level2_1.c, dojo_props.c, level_snow.c) usan la nueva con el mismo centro que usan para disparar la trampa.
- Solo chequeo de sintaxis, NO probado en emulador. Mirar: pisar el agujero por un borde (izq/der/arriba/abajo) y que el hundimiento quede centrado, sin salto brusco; con 2 jugadores en el mismo hueco; si el desplazamiento de 1 px/tick se nota mucho, se puede hacer mas lento (solo el ultimo tramo) o instantaneo.

## 20/11 (13) - Alcantarilla: la tortuga se centra PLAYER_MH_CEN_DY = 5 px mas abajo
- Pedido: centrada pero mas abajo, para que las manos de la salida queden en consonancia con el borde de abajo del hueco. playerManholeFallAt suma PLAYER_MH_CEN_DY (5 px, player.h) a la lane de destino. Solo chequeo de sintaxis, NO probado en emulador; ajustar el valor a ojo.

## 20/11 (14) - Skate: alineado con el arcade (limite de enemigos, helicopteros 900 cuadros, fin por limpieza, misiles violetas)
- Tope de vivos por modo (StageLevel.maxAliveArc1P/2P, solo Arcade Mode): skate Mega Mode 2 / Arcade Mode 3 (1P y 2P), los helicopteros cuentan.
- COP_LIFE 480 -> 900 cuadros (arcade 0x384). Sin forceEndX (28000): el nivel termina al limpiar la pantalla (bossFeetX 28500); al arrancar la camioneta se retiran misiles/balas/llamas en el aire.
- Cuadro del choque (cutImage): 160 cuadros NTSC / 133 PAL (antes 4 s).
- Violetas: ya no cruzan bombardeando; se quedan delante de la tortuga (COP_PURPLE_SIDE 44, DIVE 12) y sueltan 3 misiles (COP_MIS_*, idle_missile en PAL2, max 3 en el aire) que caen en el carril de la tortuga; al tocar el piso: MEDIA explosion de Baxter (cuarto superior izquierdo fw_bomb_boom anim 0 + su espejo H, halfBoomAt), mismo dano (radio 30x12, derribo 2 barras). Si hay otra explosion grande o no entra en VRAM, la chica.
- Solo chequeo de sintaxis, NO probado en emulador.

## 20/11 (15) - Skate: se revierte el fin por limpieza y el tope por modo; los misiles violetas usan el arte del misil de Traag
- Se revierte (stage_level.c/.h y cut_scenes.c vuelven a 94e51ca; level6_1.c): maxAlive 4/3, forceEndX 28000, COP_LIFE 480, cuadro del choque 4 s. Motivo: sin forceEndX el nivel terminaba antes de mostrar la camioneta (VS_MAKE no encuentra lugar en VRAM -> "sin camioneta" tras VAN_VRAM_T=120 cuadros: quedaban explosiones/sprites ocupando VRAM; forceEndX lo limpiaba todo antes).
- Se mantiene: violetas que se quedan delante de la tortuga y sueltan 3 misiles (COP_MIS_*, GAP 100+40 para que entren en COP_LIFE 480) y la MEDIA explosion de Baxter al tocar el piso (cuarto superior izquierdo fw_bomb_boom anim 0 + espejo H).
- Misil: sk_missile = misil de Traag (traag_missil_new.png) girado con la punta abajo y remapeado a la paleta de los foots (PAL2) con tools/gen_skate_missile.py -> res/sprites/skate_missile.png (2 frames de 16x80); rescomp OK (2 sprites VDP, 12-14 tiles por cuadro). Reemplaza al idle_missile (que era el arte de la hoja Robot Enemies).
- Solo chequeo de sintaxis + rescomp, NO probado en emulador.

## 20/11 (16) - Skate: el misil de los violetas cae horizontal con la punta a la izquierda
- Pedido: la punta apunta a la IZQUIERDA, no hacia abajo. sk_missile ya no se gira: es traag_missil_new remapeado a PAL2 (2 frames de 80x16, mira a la derecha) y se espeja en el juego (SPR_setHFlip). MIS_W 80 / MIS_H 16; el borde de abajo apoya en el piso + z. rescomp OK (2 sprites VDP, 10-14 tiles).
- Solo chequeo de sintaxis + rescomp, NO probado en emulador.

## 20/11 (17) - Technodrome: la 3ra columna con laser tambien mira y dispara a la izquierda
- techno_hazards.c thTechnoPillars: la columna de x 668 pasa de dir +1 a -1 (las 3 a la IZQUIERDA; el arte ya mira a la izquierda, no se espeja ni el laser). Solo chequeo de sintaxis, NO probado en emulador.

## 20/11 (18) - Technodrome (ascensor): esferas mas seguido, en orden de lineas, de a dos
- techno_hazards.c: BALL_MAX 3 -> 2 (dos a la vez como mucho); separacion entre una y la siguiente BALL_EVERY 70+0..47 -> 48+0..15 cuadros (la segunda sale como minimo 48 cuadros despues: pega primero una y despues la otra); si ya hay dos, la siguiente sale apenas se libera una (reintenta cada cuadro). BALL_FIRST 50 -> 30.
- Orden: 5 lineas de profundidad (ly 10/32/54/76/98, +-3 px) de ARRIBA a ABAJO (BALL_LINES) y despues 3 (BALL_RAND) en orden al azar; despues vuelve a empezar (ballSeq, se reinicia en thInit).
- Solo chequeo de sintaxis, NO probado en emulador. Ajustes: BALL_EVERY, BALL_LINES/ballLines, BALL_RAND.

## 20/11 (19) - Baxter-mosca: sin cuadro sin arma, vuelo mas rapido, siempre ataca al terminar el cruce, balas de pie horizontales y mas
- Arma que desaparece: era el cuadro 14 de la hoja (FLY, alas arriba) que no trae el arma en las manos. tools/gen_baxter_fly.py: FLY = ids 11,12,13 (BXF_N_FLY 3) y el juego alterna 0,1,2,1 (flyFrame, baxter_fly.c).
- BXF_SPEED_X 2 -> 3 (vuelo de lado a lado un poco mas rapido).
- Al terminar el cruce (llega al punto) ahora SIEMPRE ataca (antes elegia otro punto y atacaba por un temporizador, a mitad de camino o tarde): chooseAttack pesos 36/26/18/20 -> 42/40/10/8 (rafaga en el aire / mano de energia al piso / picada / aterriza). Se saca el temporizador atkT del vuelo.
- Ametralladora de pie: la bala usaba la diagonal de la rafaga aerea (por eso se veia torcida). Nuevo cuadro 2 de baxter_fly_bullet = bala horizontal de la hoja (id 24, 7x4); baxter_fly.c lo usa cuando vz == 0. Mas balas: picada 3 -> 9 (cada 6 cuadros), rafaga caminando 4 -> 8 (cada 5), sonido cada 2; BXF_BULLETS 6 -> 12.
- rescomp OK (bala 3 cuadros). Solo chequeo de sintaxis, NO probado en emulador. Ajustes: BXF_SPEED_X, pesos de chooseAttack, intervalos de las rafagas.

## 20/11 (20) - Baxter-mosca: sonido de la mano de energia en tierra y anti-spam de golpes en el piso
- BEAM_GND: suena sfxBebopGun(14) al disparar la mano (timer 24), igual que la mano en el aire.
- Anti-spam: con los pies en el piso (z <= BXF_GROUND_Z 8) un golpe lo deja invulnerable BXF_INVULN_GND 40 cuadros (antes 10) y, pasado el golpe (HURT), despega rapido por GETUP (BXF_TAKEOFF_FAST 5 px/f en vez de 2) en vez de volver a caminar; durante el despegue GETUP no se lo puede golpear. Antes se lo podia encadenar pegado a el en tierra con el boton de ataque.
- Solo chequeo de sintaxis, NO probado en emulador. Ajustes: BXF_INVULN_GND, BXF_TAKEOFF_FAST.

## 20/11 (21) - Baxter-mosca: parpadeo rojo con poca vida
- baxter_fly.c usa boss_flash (como Granitor/Krang): con hp <= maxHp/4 (ultimo cuarto) alterna cada 4 cuadros la paleta PAL2 (la suya: cuerpo, balas y manos) con su version quemada (bossFlashBurn); al morir (hp 0) vuelve a la normal. Solo chequeo de sintaxis, NO probado en emulador.

## 21/11 (22) - Pantalla de control de Baxter (Mega Mode, solo chequeo de sintaxis / NO probado en emulador)
Antes de la pelea con Baxter-mosca: flash blanco, aparece baxter_fly_control.png (BG_A prioridad alta, pal en PAL3, ascensor cerrado), pistolas bxc_gun a los costados, mira bxc_mira que persigue y dispara a la tortuga, soldiers morados (max 3, segun VRAM) lanzados SIEMPRE hacia la pantalla (scaleThrowForce); 6 impactos -> explosiones/flashes -> flash general y desaparece la imagen -> se abre el ascensor y sigue la pelea. Voz y musica al empezar la fase. Si no hay VRAM se saltea la fase. Constantes bxc* en src/level4_1.c. Nuevo: stageDismissEnemies, scaleThrowForce/Hits en enemy.c, tools/gen_baxter_control.py.

## 21/11 (23) - Pantalla de control: fix (se saltaba la fase) - solo chequeo de sintaxis / NO probado en emulador
Causa probable: bxcSetup pedia en UN solo bloque 224 (cuadro de la llave) + pistolas + mira = ~258 tiles contiguos y casi nunca habia; la fase se salteaba despues del flash. Ahora el bloque oculto es una copia en RAM de la definicion con maxNumTile = tiles de la imagen (190 con la imagen nueva), se reserva ANTES del flash (fuerza SPR_defragVRAM si hay VRAM libre pero fragmentada) y si no hay lugar se saltea sin flash. Pistolas/mira se piden aparte. Se agregan al repo los PNG de baxter_fly_control/gun_control/mira_baxter.

## 21/11 (24) - Baxter control v2 (solo parte de abajo + marco generado) - NO probado en emulador
Nueva imagen baxter_fly_control_v2.png (240x83, solo la parte de abajo). tools/gen_baxter_control_v2.py arma res/images/lvl_4_garage/baxter_fly_control.png (320x240) pegandola en (40,157) y generando el marco de lineas blancas (medidas copiadas del original: arriba y=64 con marcas cada 8 px, laterales a +-69 del centro con marcas hacia afuera). Resultado: 98 tiles unicos (antes 190). X debe ser multiplo de 8 (x=50 dio 188).

## 21/11 (25) - Pantalla de control: los soldiers no volvian a salir (solo chequeo de sintaxis / NO probado en emulador)
Causa probable: cada spawn pide 224 tiles seguidos (soldier + cuadro grande de la llave) y yo tenia sprDefragLock=1: con sprites chicos (chispas/golpes) en medio del bloque libre ya nunca habia 224 seguidos. Ahora no se bloquea la desfragmentacion: SPR_defragVRAM solo cambia el indice del sprite oculto (no mueve los tiles cargados a mano), asi que bxcCheckMoved() compara el indice cada cuadro (y justo despues del spawn) y re-dibuja la imagen en el lugar nuevo.

## 21/11 (26) - Pantalla de control: sin pistolas y spawns mas tolerantes (solo chequeo de sintaxis / NO probado en emulador)
Pistolas laterales desactivadas (BXC_GUNS 0; ahorra 36 tiles de VRAM). Spawn de soldiers: el primero (sin otros vivos) pide lugar para el cuadro grande de la llave (BXC_FOOT_RESERVE); los siguientes solo BXC_FOOT_SLACK (24); si pasan BXC_STALL_T (150) cuadros sin poder salir ninguno, se pide solo el lugar del soldier. Asi la fase no se queda sin soldiers aunque no entre la animacion grande (el impacto se cuenta igual).

## 21/11 (27) - Pantalla de control: mira parpadeante + esfera que hace el dano (solo chequeo de sintaxis / NO probado en emulador)
La mira parpadea cada cuadro (impresion de transparencia). Cuadro 0 = buscando, cuadro 1 = lo tiene en la mira (bxcLock>0 o recien disparado). Al disparar sale una ESFERA (nuevo sprite bxc_orb, 5 cuadros de 30 a 6 px, PAL3, generado en tools/gen_baxter_control.py) que cae en el punto fijado y vuela 20 cuadros (BXC_ORB_FRAMES*BXC_ORB_STEP); el dano (BXC_MIRA_DMG) lo hace solo al llegar, si hay una tortuga ahi (se puede esquivar). Si no hay VRAM para la esfera el dano igual se aplica sin dibujo.

## 22/11 (28) - Perfiles de April y Splinter en la escena de perfiles (solo chequeo de sintaxis / NO probado en emulador)
SCENE_PROFILES sortea entre 6 (Leo, Mike, Don, Raph + April + Splinter), nunca el mismo dos veces seguidas. Retratos: profile_april (2 cuadros: normal y guino con corazon; en la pausa final guina cada 90 ticks) y profile_splinter, cada uno con su paleta en PAL0 (tools/gen_profile_extra.py arma profile_april.png). Textos transcriptos de april_data/april_bio y splinter data/splinter_bio; el nombre de la primera linea (APRIL O NEIL / SPLINTER) se agrego porque las imagenes de datos traen 4 lineas sin nombre. Splinter tiene 5 lineas de descripcion: arranca una fila antes (18) para entrar en pantalla. TurtleProfile ahora tiene nInfo e infoRow.

## 22/11 (29) - SFX nuevos: refill_life, hydrant_water y foot_soldier_explode_v2 (solo chequeo de sintaxis / NO probado en emulador)
tools/gen_sfx_nov22.py los pasa a la convencion (puntas recortadas, pico 96,9%, 6650 Hz 16 bit mono; llegaron con pico 12%/37%/23%). refill_life_sfx: un blip por cada barrita que se rellena en los titulos de nivel (scenes.c titleHudStep, CH3 prio 10; con START no suena). hydrant_water_sfx: 12 cuadros despues de romperse el hidrante (street_2_1.c, CH2 prio 10). foot_soldier_explode ahora apunta a la v2 (mismo simbolo: cambia tambien en las otras explosiones que lo usaban; la anterior queda en audio/6650/foot_soldier_explode.wav).

## 22/11 (30) - 7-1: la entrada cayendo usa el frame de caida de la primera cinematica (solo chequeo de sintaxis / NO probado en emulador)
Feedback de la comunidad: usar la animacion de caida de la cinematica de la azotea para cuando las tortugas caen despues de que la Van se estrella (7-1). Esa cinematica (escena C) dibuja la caida con el ULTIMO frame de ANIM_JUMP congelado; el juego recorria las poses del salto. Ahora playerDropInHold (res/player.c) deja ese frame fijo hasta tocar el piso (Player.dropHold, se limpia al aterrizar o en cualquier salto nuevo) y el nivel lo pide con StageLevel.dropFrozen (solo level7_1; el 2-1 y el dojo siguen con playerDropIn).

## 22/11 (31) - Cutscene del choque de la Van: las tortugas CAEN (solo chequeo de sintaxis / NO probado en emulador)
Aclaracion de Gustavo: el pedido de la comunidad era la cutscene del choque (SCENE_CUT_VAN), no el 7-1 (el cambio del 7-1, dropFrozen, queda igual). En vez del sprite fijo de Leo (cut_leo, ya sin uso), cada tortuga que juega cae desde la Van con las poses de roof_tiny/roof_far/roof_near (la fila de animacion = personaje: 0 Leo, 1 Mike, 2 Don, 3 Raph), con el zoom por sustitucion de sprite de la cinematica de la azotea: chico 26 cuadros, mediano 22, grande el resto (90 en total), acelerando hacia abajo-izquierda hasta salir de cuadro; escalonadas 30 cuadros. cutImage(.., fall): SPR_initEx(480) y paleta de roof_far en PAL1 (FAR_SAFE). Constantes CUT_FALL_* en src/cut_scenes.c.

## 22/11 (32) - Cutscene del choque: cada tortuga sale de la Van y queda en SU lugar del arcade (solo chequeo de sintaxis / NO probado en emulador)
Con la captura de un arcade de 4 jugadores (el arcade es de 256 px: la imagen de 320 lleva 32 px de margen; medido por correlacion contra cuscene_accident.png) se fijaron los lugares por PERSONAJE (centros de celda en 320x224): Leo (114,130) abajo-izq, Mike (227,160) abajo-der, Don (135,49) arriba-izq, Raph (246,66) arriba-der. Reemplaza a la caida hacia abajo del (31): ahora salen de la Van (196,72) con roof_tiny (14 cuadros) y pasan a roof_far (el tamano mas parecido al de la captura, un 20% mas grande) frenando al llegar (36 cuadros), escalonadas 12 cuadros por puesto, y quedan ahi hasta el final. SPR_initEx(440).

## 22/11 (33) - Footsoldiers del abanico: disparo de Bebop
- enemy.c: el ataque de FOOT_SOLDIER_FAN ahora suena con sfxBebopGun(12) (una vez por ataque, en la 1ra onda, FAN_WAVE_T1) en vez del shuriken_throw_sfx por onda. Solo chequeo de sintaxis, NO probado en emulador.

## 22/11 (34) - Patinetas del 6-1: llamita trasera que titila + la de los foots mira a la derecha
- tools/gen_board_flame.py: desde sk_board_turtle/foot.png genera sk_board_*_f.png (2 cuadros de 64x24); la de los foots va ESPEJADA (antes miraba a la izquierda); la llama sale de la imagen de referencia del arcade (amarillo/blanco, paleta PAL1: indices 6/7/13).
- level6_1.res: las patinetas pasan a esas hojas, sin compresion y opt NONE (2 sprites VDP y 24 tiles por cuadro, igual que antes; mas ROM: ~3 KB).
- level6_1.c: los 2 cuadros solo difieren en los tiles 0 y 1; cada 4 cuadros se suben SOLO esos 2 tiles (64 bytes) a la base de cada tipo (boardFlameUpdate): todas las tablas titilan juntas, sin sprites extra ni VRAM extra. La recarga tras SPR_defragVRAM usa el cuadro de llama actual.
- Solo chequeo de sintaxis + rescomp, NO probado en emulador.

## 22/11 (35) - Escena del beso: las tortugas de atras (2 y 4 jugadores)
- Las 3 imagenes nuevas (player_2/3/4.png = Mike, Don, Raph) calzan al pixel en la captura del arcade de 4 jugadores; las posiciones salen de ahi (la captura esta 6 px a la derecha de los cuadros 1500_1523). Ya vienen recortadas por lo que les tapan Leo y April en el cuadro 1; en los 24 cuadros Leo/April solo tapan MAS (se midio: 0 huecos).
- Van como 3 sprites de prioridad baja (kiss_back2/3/4) DETRAS de los planos: los planos pasan a prioridad alta (bit 15 del mapa) y el fondo salmon de la capa de Leo es el indice 0 (backdrop PAL0[0] = salmon). El globo pasa a prioridad alta.
- Paletas: pasadas a los colores del juego (verdes, amarillo y ocre de Leo, negro, verde oliva, blanco, gris; el cinturon marron queda gris por falta de lugar). Bandana/munequeras/rodilleras = rampa de 3 tonos (claro, medio, oscuro) que se repinta en runtime con KISS_BAND de la tortuga del jugador: Mike + Don en PAL3 (kiss_pal_b3), Raph + globo en PAL2 (kiss_pal_b2; 10/11 del globo intactos). PAL_fadeIn ahora cubre 0..63.
- Orden: por puntaje (kissRank, mismo criterio de antes: sin vidas al final, empate = menor numero). 1ro = Leo con su bandana; 2do = pose de Mike, 3ro = pose de Don, 4to = pose de Raph, cada una con la bandana de la tortuga que eligio ese jugador. 2 jugadores = 1 de atras, 3 = 2, 4 = 3.
- tools/gen_cut_kiss.py regenera todo (bins, header, sprites, paletas, _preview.png). VRAM: 893 + 185 tiles de sprites (SPR_initEx 208).
- Solo chequeo de sintaxis + rescomp, NO probado en emulador.

## 22/11 (36) - 6-1 con 2 jugadores: la camioneta no aparecia (hipotesis: VRAM)
- Hipotesis (sin confirmar, no se pudo medir): la camioneta pide ~590 tiles contiguos de la VRAM de sprites (3x172 + 72) y con 2 jugadores el margen es minimo; sin lugar VS_MAKE la saltea tras VAN_VRAM_T cuadros y el nivel sigue a la cutscene sin camioneta.
- level6_1.c: vanMakeRoom() en bossStart61: se sueltan las tablas de los foots (base de 24 tiles + copias; boardFootsOff impide recrearlas) y se desfragmenta la VRAM UNA vez (SPR_defragVRAM + sprDefragCount++ + hudHealSoon, igual que sprVramFits; staticHeal re-sube las bases de las tablas de las tortugas). VAN_VRAM_T 120 -> 240.
- Solo chequeo de sintaxis, NO probado en emulador.

## 22/11 (37) - Jefe Mouser al final de la autopista (solo Mega Mode)
- Nuevo src/mouser_boss.c/.h (hoja res/images/lvl_5_freeway/mouser_boss.png de Gustavo; la hoja del juego sale de tools/gen_mouser_boss.py: 17 -> 16 colores, mismos colores casi iguales unidos, 3 lugares de la paleta para la bola de fuego de Gustavo (fire_ball_boss.png), sombra NEGRA con dithering a los pies (tools/boss_shadow.py ahora admite floor/dither/skip_rows/w_min/w_max/h; el cuadro del salto no la lleva: en el aire usa jump_shadow)). res/level5_1_far.res: mouser_boss (13x13), mouser_fire (4x4), mouser_boom (la explosion de la autopista con la paleta del jefe).
- Ataques (patron libre, a ajustar): camina hacia su tortuga | BOLA DE FUEGO rapida (6 px/f, horizontal, playerBurnHit) | BOCA: salen saltando 6 Mousers, uno cada 8 cuadros (nuevo baxterRatSpawnLeap en baxter.c: nacen en la pose del salto y avanzan mientras caen) | SALTO adelante (playerHitBarsFly si la toca). Al golpearlo: baxter_hit_sfx (el de Baxter en su nave). Al morir: tirado + 5 explosiones (baxBoomStartDef nuevo en baxter_boom.c) + grito + bossMusicDeath.
- level5_1.c: hooks de jefe (bossInit/Start/Update/Dying/Release), todos no-op en Arcade. En Mega NO se muestran vallas ni pilas de gomas (la pared invisible sigue; los de la goma entran por el borde). Con 2 jugadores sale un 2do jefe por la izquierda si mbVramFits (hoja + 64 tiles libres) en los primeros 120 cuadros. Musica music_boss. El nivel termina con los jefes, los Mousers y la ultima explosion fuera.
- Solo chequeo de sintaxis + rescomp, NO probado en emulador. Pendiente de ajustar: vida (MB_HP 50), tiempos de ataque, VRAM con 3-4 jugadores.

## 22/11 (38) - Jefe Mouser: sombra pegada, Mousers agresivos, 2 golpes = salto, festejo Cowabunga
- Sombra: tools/gen_mouser_boss.py lleva los pies de cada cuadro (filas 0,1,2,4,5) a la misma fila (FLOOR_Y = 100); antes el cuadro mas alto (caminando, boca abierta) quedaba hasta 7 px arriba de la sombra. Se quita el vaiven de la caminata; la fila 3 (golpeado) ya tocaba el borde.
- Mousers del jefe (baxterRatSpawnLeap -> r->fierce): cazan sin parar (1,4 px/f al perseguir, 1 px/f al arrimarse, apuntan cada cuadro) y nunca se sientan; los de la cloaca/fabrica no cambian.
- Jefe: 1er golpe = queda golpeado; 2do dentro de MB_COMBO_T (80 cuadros) = SALTA (su salto de ataque) en vez de quedar golpeado; se acabo el trabarlo. (Se saca la "armadura" de 44 cuadros.)
- level5_1.c: con los jefes y sus Mousers fuera y la ultima explosion terminada, las tortugas esperan a asentarse (tope 90 cuadros) y festejan con playerCheerStart/Step (salto + "Cowabunga!") antes de cerrar el nivel (stageScriptMask).
- Solo chequeo de sintaxis, NO probado en emulador.

## 22/11 (39) - Autopista Mega Mode: sin pared invisible, Mousers explotan con el jefe, sonido de la goma
- level5_1.c: showScene51 solo pone la pared (lvl51WalkTop = 255 desde END_WALL_X) en Arcade; en Mega, sin vallas, se recorre toda la pantalla (y los Mousers ya no quedan trabados fuera de pantalla: usan stageWalkTopAt).
- Al morir los jefes explotan todos los Mousers que queden (baxterRatKillAll nuevo en baxter.c).
- Cuando la goma que tiran los foots toca el piso suena iron_ball_sfx (la bola del ascensor del Technodrome).
- Solo chequeo de sintaxis, NO probado en emulador.

## 22/11 (40) - Autopista: los foots que bajan de los autos saltan con la animacion del salto del escalon
- STAGE_JUMP_IN (solo lo usa el auto de level5_1.c) ahora llama a initEnemyCarJumpSpawn (enemy.c, nuevo): arma el salto de la camioneta del garage (initEnemyVanJumpSpawn / vanStep) pero sin esperar la orden: agachado ENEMY_CAR_HOLD (4) cuadros (cuadro 1 de la fila del salto del escalon), en el aire con arco (cuadro 2) desde STAGE_CAR_JUMP_Z (40 px, el techo) avanzando hacia el centro de la pantalla, y aterrizaje (cuadro 3); despues CHASE. Vale para todos los tipos (antes solo el morado saltaba, con la patada; los demas bajaban caminando).
- Enemy.vanV0Q (nuevo): impulso hacia arriba del salto (0 = el de la camioneta, ENEMY_VAN_V0_Q); STAGE_CAR_JUMP_V0_Q 640 / _VX_Q 320 en stage_level.h para ajustar el arco.
- Solo chequeo de sintaxis, NO probado en emulador.

## 23/11 (41) - Cutscene de las 4 tortugas en patineta tras el jefe Mouser (solo Mega Mode)
- Nueva SCENE_CUT_SKATE (res/scenes.h, main.c, showCutSkate en cut_scenes.c): level5_1.c ahora termina en ella (.nextScene) y de ahi sigue al 4-2. En Arcade pasa de largo (devuelve SCENE_6_1 al instante, sin tocar nada).
- Arte: los PNG de Gustavo (leo/raph/don/mike.png, lienzos 320x240) quedan tal cual. tools/gen_cut_skate.py recorta cada tortuga y genera res/images/lvl_5_freeway/cut_skate_{leo,raph,don,mike}.png: 10 cuadros de 0,12x a 1,0x (vecino mas cercano, sin mezclar colores), 16 colores con el 0 transparente. Las 4 juntas suman 39 colores, asi que cada tortuga es UN sprite con su propia linea de paleta (PAL0 Raph, PAL1 Don, PAL2 Mike, PAL3 Leo). res/cut_skate_far.res (FAR, ~39 KB de ROM); medida de celda en tiles: leo 12x17, raph 8x10, don 13x13, mike 11x14; unos 350 tiles de VRAM en el cuadro final.
- Composicion final = la del ejemplo (calzado por template matching, escala 1.0 las cuatro: Don (143,19), Raph (105,61), Mike (81,108), Leo (150,94)); fondo plano (194,33,155) en el indice 0 de PAL0 (backdrop). Capas: Raph por delante de Don y Mike (se agrega primero).
- Animacion: cada tortuga sale del centro de la pantalla (SKT_X0/Y0) chica y crece 10 pasos de 4 cuadros mientras viaja a su lugar con frenado al final; una cada 13 cuadros (Raph, Don, Mike, Leo). Despues 3 s quietas con la composicion, START la saltea, fundido a negro. Constantes SKT_* arriba de showCutSkate para ajustar tiempos.
- Sin musica propia: sigue el jingle de nivel completado si todavia suena y se apaga con el fundido.
- Solo chequeo de sintaxis (gcc -fsyntax-only) + rescomp, NO probado en emulador. Vista previa de la secuencia hecha en PC con los mismos calculos de posicion.

## 23/11 (42) - Cutscene de patinetas: Mike delante de Raph; Mousers del jefe ya no se retiran
- cut_scenes.c: orden de capas de showCutSkate = Mike, Raph, Don, Leo (la primera queda por delante).
- baxter.c (ratArcadeMove): causa probable de que los Mousers del jefe "queden quietos": la IA del arcade los manda a RA_BACK (se alejan 32 cuadros) y despues a RA_SIT (sentados, esperando) cada vez que playerCanBeHit() es FALSE, o sea con la tortuga saltando, con invulnerabilidad (invincible), en un especial, herida, etc. Mientras la tortuga pelea, eso es casi siempre. Para los fierce (los del jefe) "down" ahora es siempre FALSE: siguen persiguiendo y arrimandose, y solo muerden cuando playerCanBeHit(). Los Mousers de la cloaca / fabrica no cambian.
- Solo chequeo de sintaxis, NO probado en emulador. Si siguen quietos, la causa seria otra (pasar el caso: 1 o 2 jugadores, que hacia la tortuga, si estaban sentados o parados caminando sin avanzar).

## 23/11 (43) - Cutscene de patinetas: colores cruzados
- Error mio del cambio de capas (42): las paletas se copiaban en pal + 16*i (i = orden en la tabla, que ahora es Mike, Raph, Don, Leo) pero cada sprite usa su LINEA fija (Raph PAL0, Don PAL1, Mike PAL2, Leo PAL3), asi que cada tortuga se veia con la paleta de otra. Ahora se copia en pal + 16*t->pal.
- Solo chequeo de sintaxis, NO probado en emulador.

## 23/11 (44) - Version 0.6.0
- GAME_VERSION 0.5.9 -> 0.6.0 (scenes.c).

## 23/11 (45) - Jefe Mouser: la sombra del salto mantiene la forma de la del piso
- Antes, al saltar se usaban DOS ovalos grises de las tortugas (jump_shadow, PAL1) y la sombra cambiaba de forma respecto de la del piso (elipse negra con dithering). Ahora hay una sola: sprite nuevo mouser_jump_shadow (res/level5_1_far.res, 88x8 x 4 cuadros, PAL2 = paleta del jefe), generado por tools/gen_mouser_boss.py con boss_shadow.add (mismo alto 5, mismo dithering y mismo ancho que la del piso de la celda 0,0: 44 px) en 4 tamanos (100 / 86 / 72 / 58 %).
- mouser_boss.c (shadowPlace): una sombra centrada en el cuerpo, en la linea del piso; el cuadro sale de la altura (b->z * 3 / MB_LEAP_H): se achica al subir, como la de las tortugas. Ajustable en SH_SCALES (el generador).
- Solo chequeo de sintaxis + rescomp, NO probado en emulador.

## 23/11 (46) - Bebop y Rocksteady: sombra negra con dithering (la del jefe Mouser)
- tools/gen_bebop_sheet.py y gen_rocksteady_sheet.py: boss_shadow.add(..., idx=1, dither=True): la sombra pasa del gris liso (indice 2) al negro de los contornos (indice 1) con dithering (tablero en el borde, macizo en el centro). Mismo tamano y posicion de siempre (alto 5, ancho segun los pies, pegada al borde de abajo de la celda).
- Se regeneraron res/sprites/bebop_boss_gen.png y rocksteady_boss_gen.png: solo cambian pixeles de la sombra (3226 y 6841, antes indice 2, ahora 0/1); el resto de las hojas, el disparo de Bebop y la bala de Rocksteady quedan identicos. Paleta sin tocar.
- Solo revisado en una vista previa de las hojas, NO probado en emulador.

## 23/11 (47) - PRUEBA: dos jefes Mouser a la vez tambien con un jugador
- level5_1.c: MB51_TWO_BOSSES_1P = 1. En bossStart51 sale el 2do jefe junto con el 1ro (por la izquierda, lane +20) con cualquier cantidad de jugadores, siempre que mbVramFits() de el visto despues de crear el 1ro; si no hay VRAM en ese momento, bossUpdate51 lo reintenta durante MB51_SECOND_WAIT (120 cuadros) como antes. Con la musica de 2 jefes (bossMusicSetBosses(2)).
- Para volver al comportamiento anterior (2do jefe solo con 2+ jugadores): MB51_TWO_BOSSES_1P 0.
- Que mirar al probar: si aparecen los dos (si no, es falta de VRAM: mbVramFits pide la hoja + 64 tiles libres), parpadeos de sprites con los dos jefes + Mousers + bolas de fuego, lentitud, y que el nivel termine recien cuando mueren los dos.
- Solo chequeo de sintaxis, NO probado en emulador.

## 23/11 (48) - Jefe Mouser: 4 Mousers, solo un jefe a la vez suelta Mousers, caminata vertical
- MB_MOUSERS 6 -> 4 (mouser_boss.h).
- mouser_boss.c: mousersLocked(): un jefe no elige el ataque de Mousers si queda algun Mouser en el escenario (baxterRatBusyCount() > 0: vivos o explotando; antes el tope era > 2) ni si el OTRO jefe esta soltando (spawner, en MB_SPAWN). Hasta que se mueren todos, el otro hace fuego o salto.
- Caminata hacia arriba/abajo: causas encontradas (1) la sombra horneada seguia a los pies de cada cuadro: al caminar cambiaba de ancho (44/56/70 px) y de centro (hasta 9 px) de un cuadro al otro, y como en X el cuerpo se desplaza eso no se notaba; (2) la velocidad vertical era 1 px cada 2 cuadros (la mitad que en X) con la misma animacion, y los pies patinaban. Ahora: boss_shadow.add(fixed_rows, cx_fixed, w_fixed) y gen_mouser_boss.py dejan la sombra de las filas 0-3 con ancho fijo 64 y centro fijo en la columna 52 (MB_CX, asi tampoco se corre al espejar); el cuadro 0 de la sombra del salto usa ese mismo ancho (SH_W); y gy se mueve 1 px por cuadro. Si todavia se ve raro: probar velocidad vertical menor con otra cadencia, o una fila de caminata propia para vertical.
- Hojas regeneradas: mouser_boss_sheet.png, mouser_jump_shadow.png.
- Solo chequeo de sintaxis + rescomp, NO probado en emulador.

## 23/11 (49) - Perfiles de Mike y Don sin descripcion; "ILLEGAL INSTRUCTION" al saltear los creditos
- scene_profiles.c: los perfiles de Mike y Don (agregados el 22/11 con April y Splinter) no tenian nInfo / infoRow (quedaban en 0): la escena dibujaba los datos pero salteaba la descripcion (el bucle de la bio corre 0 veces). Ahora `4, INFO_ROW` como Leo y Raph.
- Pantalla de error al apretar START en los creditos (despues del logo de Konami, ya empezada otra vuelta): PC = 0FF01008 (basura, el RTS saco una direccion pisada), y los registros d2-d5/a2/a6 y toda la pila estaban llenos de palabras con solo nibbles 0 y F (0FF0, FF00, 0FFF...). title_font usa los indices 0-3, la fuente por defecto de SGDK (font_default) SOLO 0 y 15: son los tiles de font_default. font_default esta comprimida (BEST) y VDP_loadFont(&font_default, DMA) la descomprime en un bloque del heap (unpackTileSet -> MEM_alloc, ~3 KB) justo al salir de showSGDKIntro / showCredits (la "restauro la fuente"). O sea: el descompresor escribio sobre la pila (el bloque que le dio el heap se pisaba con ella). La causa de fondo (por que el heap devuelve un bloque asi despues de jugar todo el juego: fuga de memoria / bloque corrupto en algun nivel) NO esta encontrada.
- Mitigacion: res/font_raw_far.res + res/images/font/font_default_raw.png (mismo PNG de SGDK, 96 tiles, NONE NONE, 3 KB) y src/font_default.h con FONT_DEFAULT_LOAD() = VDP_loadFont(&font_default_raw, DMA): sube directo de la ROM, sin pedir memoria. Reemplaza las 14 llamadas a VDP_loadFont(&font_default, DMA) (scenes.c, ending.c, gameover.c, scene_profiles.c). Si el error era ese bloque, desaparece; si el heap estaba roto o agotado, puede aparecer en otro lado.
- Para buscar la causa de fondo: probar con kprintf/KLog (Gens KMod / BlastEm) o mostrar MEM_getFree() al volver al menu de titulo despues de cada nivel; si baja de una vuelta a otra hay una fuga.
- Solo chequeo de sintaxis + rescomp, NO probado en emulador.

## 23/11 (50) - Menu de titulo: "1 TURTLE / 2 TURTLES / OPTIONS" con title_font
- Antes el menu era una IMAGEN (title_menu3 / title_menu4, letras del arte). Ahora son textos dibujados con VDP_drawText y la misma fuente arcade (title_font, PAL2) que usa el resto del juego.
- scenes.c (menuDraw4P): renglones cada 16 px (2 filas de tiles), columna 17 (x = 136). 3 opciones: filas 18/20/22; con el secreto de 4 jugadores: filas 16/18/20/22 ("4 TURTLES" antes de OPTIONS). Al desbloquear en vivo se borra el area antes de redibujar.
- Cursor: MENU_ITEM_STEP 17 -> 16, MENU_ITEM_Y0 = fila * 8, MENU_CURSOR_DY -6 (valores estimados a ojo: si la cabecita queda alta o baja, ajustar MENU_CURSOR_DY).
- menus.res: sacados title_menu3 / title_menu4 (ya sin uso) -> menos ROM. Los PNG quedan en res/images/intro_tmnt/genesis/. menuVram desaparece.
- Solo chequeo de sintaxis (gcc -fsyntax-only), NO probado en emulador.

## 23/11 (51) - Sombra de Baxter-mosca: negra con dithering, siempre visible
- Antes: 2 ovalos grises de las tortugas (jump_shadow, PAL1) solo mientras z > 2, a +-8 px del pelo. En el piso no tenia sombra y al despegar/aterrizar quedaba separada de los pies.
- Ahora: UN sprite baxter_fly_shadow (res/sprites/baxter_fly_shadow_gen.png, 5 cuadros de 80x8, PAL2 = paleta del cuerpo) con la misma elipse negra con dithering de Bebop / Rocksteady / Mouser (boss_shadow.add; negro = indice 15, el de los contornos). Generada por tools/gen_baxter_fly.py (el resto de sus salidas quedo identico).
- baxter_fly.c (shadowPlace): siempre visible (menos GONE, y parpadea con el cuerpo al morir), centrada en la linea del piso (gy - 4, igual que la del Mouser) y en la X del pelo. Cuadro 0 = tirado (72 px), 1 = de pie (60), 2..4 = 56/52/48 segun z (<= 8, < 32, < 64, resto). En el aire sigue en el piso, debajo del cuerpo.
- res/level4_1_far.res: SPRITE baxter_fly_shadow 10 1. Costo ~1 KB de ROM.
- Si en el piso la sombra queda corrida del centro de los pies (el pelo no esta exactamente sobre ellos al caminar), ajustar la X en shadowPlace.
- Solo chequeo de sintaxis (gcc -fsyntax-only) + rescomp, NO probado en emulador.

## 23/11 (52) - Nieve: maximo 4 foot soldiers a la vez
- level_snow.c: LVLSNOW_MAX_ALIVE_1P 5 -> 4. La oleada de 5 morados (x 2700) los juntaba a los 5; ahora entran 4 y el quinto espera a que caiga uno (stage_level ya respeta el tope). 2P y 3-4P ya estaban en 3.
- Solo chequeo de sintaxis (gcc -fsyntax-only), NO probado en emulador.

## 23/11 (54) - Creditos: 5 nombres mas de la comunidad
- ending.c: MACROSSORC2002 entra en la ultima pantalla (ya traia URABAHN511, que no se repite) y una pantalla nueva con PGRASS24, BRUCE LEE NUNCHAKUX2 01, DVDBIRGER y JOE NOVA 99 (guiones bajos como espacio: la fuente no los tiene). Total: 38 nombres de la comunidad.
- Tiempos: la duracion total sigue atada al vgm (CR_MUSIC_LEN); al sumar una pantalla se repartia parejo y todas bajaban. Ahora el reparto es con pesos (CR_W_ARCADE 2 / CR_W_OTHER 3): las 13 pantallas del staff del arcade se quedan 2/3 de lo que las del port y la comunidad. Simulado (PAL / NTSC): arcade ~1,1 / 1,3 s, resto ~1,6 / 1,9 s, ultima ~3,8 / 4,1 s (despues de escribirse el texto).
- Solo chequeo de sintaxis, NO probado en emulador.

## 23/11 (55) - Skate: un foot menos en las oleadas de pistola y abanico
- Reporte de Gustavo: ralentizacion cuando salen los foots de la pistola (G) y los del abanico (F). level6_1.c waves61: las 6 oleadas mixtas pasan de 4 a 3 soldiers (la primera de cada tramo, con su espera: 4 en vez de 5): x 9947 {F,F,G}, 11200 {F,F,G}, 12400 {F,F,G}, 20187 {G,G,F}, 21400 {G,G,F}, 22600 {F,F,G}. Cuchillos y helicopteros sin cambios; maxAlive sigue en 4/3.
- Solo chequeo de sintaxis (gcc -fsyntax-only), NO probado en emulador. Si sigue, bajar maxAlive1P a 3 o espaciar las oleadas.

## 23/11 (56) - Pantalla de control de Baxter con la paleta de Baxter-mosca
- Pedido de Gustavo (baxter_fly_control_v3.png: el arte de abajo repintado, con la paleta del cuerpo de Baxter-mosca de referencia): res/images/lvl_4_garage/baxter_fly_control_v3.png = el recorte 240x83 del arte (filas 86..168 del archivo; arriba solo trae la paleta y el sprite de referencia). Es la nueva fuente de tools/gen_baxter_control_v2.py (antes _v2.png, que queda en la carpeta sin uso).
- Paleta de la imagen (PAL3 en el juego, sale sola de baxter_fly_control.png): ahora la de Baxter-mosca (indice 14 casi blanco, 15 casi negro). El marco de lineas blancas usa el 14 (antes el 15 de la paleta vieja).
- tools/gen_baxter_control.py: la mira (rojo -> 8, blanco -> 14) y la esfera (borde 8 rojo, relleno 9 amarillo, centro 14 blanco) se regeneran en la paleta nueva (bxc_mira.png, bxc_orb.png). Pistolas (bxc_gun) sin cambios (paleta de los soldiers, y estan apagadas: BXC_GUNS 0).
- Tiles unicos de la imagen: 103 (eran 98). rescomp OK de level4_1.res y level4_1_far.res. Sin cambios de codigo.
- Solo rescomp + vista previa en PC, NO probado en emulador. Mirar: que el flash blanco / la mezcla de paletas se vean bien con los colores nuevos y que la mira / esfera se lean contra el arte.

## 23/11 (57) - Pantalla de control de Baxter: cooldown de la llave a la mitad
- Pedido de Gustavo. player.c (arcNext): al hacer la llave, throwCd = PLAYER_THROW_CD_F / 2 (135 cuadros = 2,25 s) cuando scaleThrowForce esta prendido (solo esa fase, ver level4_1.c); en el resto del juego sigue en 270 (4,5 s). Con 6 impactos (BXC_HITS) una tortuga sola los junta en ~11 s de llaves como minimo. Un cooldown ya empezado antes de la fase sigue con su valor.
- Solo chequeo de sintaxis (gcc -fsyntax-only), NO probado en emulador.

## 23/11 (58) - Splinter de la fabrica (7-1) con la paleta de Gustavo (la de los foot soldiers blancos / Mousers)
- Pedido de Gustavo (splinter_free_gen.png: TODO el arte de Splinter repintado: Mousers llevandoselo, atado y suelto). Maestro: res/images/lvl_7_factory/splinter_pal_sheet.png. tools/gen_factory_splinter_pal.py lo corta (intro 3x72x64, suelto 3x56x80, atado 4x38x75) y corre gen_factory_splinter.py / gen_factory_splinter_free.py, que con los *_pal.png usan los colores del maestro tal cual (sin pasarlos a la paleta de las tortugas; sin los *_pal.png siguen como antes). Regenerados: mousers_splinter_gen, splinter_tide_ts, splinter_rope, splinter_tied_gen, splinter_free_gen.
- LINEAS DE PALETA (el problema): en la fabrica PAL0 = fondo, PAL1 = tortugas, PAL2 = foot soldiers morados, PAL3 = Granitor (desde que arranca) y el atado se ve justo en esa pelea. Elegido por Gustavo: ceder PAL2 en la pelea.
  - Intro (Mousers con Splinter): PAL3 con la paleta del sprite (ya salia asi), ahora la nueva.
  - level7_1.c: Splinter (overlay de BG_A, soga, cuerpo que baja, suelto) pasa a PAL2. No se dibuja hasta bossStart71 (oleadas terminadas y ninguno vivo): ahi splinterShow71 carga la paleta nueva en PAL2 (splinter_tied.palette) y recien ahi aparece atado. Antes (splinterInit71) se borra el overlay.
  - stage_level.h/.c: campo nuevo StageLevel.ovPal (0 = PAL1 como siempre); el 7-1 usa PAL2.
- Efecto: Splinter ya no se ve atado en la pared mientras se avanza hacia la sala (aparece cuando cae Granitor). En la pelea no salen foot soldiers morados, asi que nadie se ve con los colores de Splinter; si aparece alguno, saldria con ellos.
- rescomp OK de level7_1.res y level7_1_far.res; gcc -fsyntax-only de level7_1.c y stage_level.c. NO probado en emulador. Mirar: el cambio de paleta al arrancar Granitor (que no haya foot soldiers morados vivos en ese momento), la soga y el cuerpo bajando, el suelto, y los Mousers del intro (el resto de la fabrica que comparte esa paleta, abejas / lasers / hoyos, no cambia).

## 23/11 (59) - Splinter atado visible al avanzar hacia la sala (corrige la 58)
- Pedido de Gustavo: se tiene que ver Splinter cuando se avanza hacia la sala (en la 58 aparecia recien al arrancar Granitor).
- Idea: hasta que entra Granitor, PAL3 YA tiene la paleta de Gustavo (es la del foot blanco: el intro y despues del intro la carga level7_1.c con foot_soldier_white; la misma de Mousers / abejas / lasers). Splinter va en PAL3 desde el principio, con los colores exactos y sin tocar los foot soldiers morados de PAL2.
- Al arrancar Granitor (bossStart71, oleadas terminadas y ningun morado vivo), que pisa PAL3, Splinter se muda a PAL2: splinterToBossPal71 carga splinter_tied.palette en PAL2, stageOverlaySetPal(PAL2) (nuevo, stage_level.c/.h: repinta las celdas del overlay que ya estan en el plano; las que se dibujen despues salen con la paleta nueva), la soga pasa a PAL2 (SPR_setPalette) y splPal queda en PAL2 para los sprites que siguen (cuerpo que baja, suelto). El cambio es en el mismo cuadro en que Granitor carga su paleta.
- StageLevel.ovPal ahora es la paleta INICIAL del overlay (el 7-1: PAL3). Sacado el "no se dibuja hasta bossStart71" de la 58.
- Solo chequeo de sintaxis (gcc -fsyntax-only), NO probado en emulador. Mirar: Splinter atado con colores correctos al acercarse a la sala (PAL3), y que al caer Granitor no parpadee ni cambie de color (celdas del overlay + soga a PAL2 en el mismo cuadro).

## 23/11 (60) - Voz "That's the final insult!" de Baxter-mosca (garage, Mega Mode) + su globo
- Pedido de Gustavo: voz (thats_final_insult_baxter.wav) cuando Baxter aparece volando en el garage (2da fase del jefe) y un globo con el texto.
- Audio: llego MONO 8-bit 11025 Hz de 1,73 s, muy bajo (pico 27%, rms 4,6%). Pasado a la convencion de las voces (mono, 16-bit, 6650 Hz, puntas recortadas 10 ms / 20 ms, ganancia x3,2 con rodilla tanh desde el 60%): pico 78%, rms 20,5% sobre la voz (14,5% contando los silencios del medio, que se dejaron como los grabo), 1,703 s, 11.520 B en ROM. Quedan res/audio/thats_final_insult_baxter.wav (original) y res/audio/6650/thats_final_insult_baxter.wav; res/audio.res: WAV baxter_insult_vo (XGM2 6650).
- Globo: el arcade no trae la frase, asi que se arma con letras de la fuente del arcade (tools/gen_globos.py, COMPUESTOS "final_insult", plantilla 96x32 de "They aint getting any prettier!"; glifos nuevos h a l s ' f). Sale res/sprites/final_insult_baloon.png (paleta de las tortugas, PAL1) y res/level4_1_far.res: SPRITE final_insult_bubble 12 4.
- src/baxter_fly.c/.h: insultTick() en bxfUpdate. Cuando Baxter esta en ENTER, ya no suena el grito de entrada (bossVoActive) y el pelo esta a 30 px del borde derecho, toca la voz en CH2 prioridad 15 (como el grito de muerte; los golpes usan CH3) y crea el globo (con chequeo de VRAM: sin lugar, suena igual). El globo sigue al pelo con la punta apuntando a la cabeza, clamp a pantalla, y se va a los frames de la voz + 20 (o al terminar el jefe / bxfRelease). Campos nuevos en BaxterFly: voDone, bubT, bub.
- Solo chequeo de sintaxis (gcc -fsyntax-only), NO probado en emulador. Mirar: que la voz suene una sola vez al entrar Baxter (y no pise el tema), el globo sobre su cabeza sin tapar mucho, y que se vaya al terminar la frase.

## 23/11 (61) - Garage: la apertura de las puertas de la camioneta TCRI ya no se ralentiza (A + B)
- Reporte de Gustavo: se ralentiza cuando se abren las puertas de la camioneta de donde salen los foot soldiers.
- Causa (por lectura del codigo, sin medir): cada paso de la puerta (4 pasos, uno cada 3 cuadros) reescribe 59-82 celdas y sube hasta 47-52 tiles por CPU, y sbgSetVariant recorria las 176 celdas dos veces llamando 4 veces a cellEntry por celda (cada una recorre todas las regiones: ~700 llamadas por paso). Encima truckUpdate41 cargaba los 3 morados (SPR_addSprite + sprVramFits, que puede desfragmentar VRAM) justo en los mismos cuadros de los pasos.
- A) level4_1.c: los 3 morados se cargan ANTES (escondidos, uno por cuadro, TRUCK_PRELOAD_MAX 24 cuadros de tope por si falta VRAM); lvl41Special solo arranca la fase y las puertas (primer cuadro + portazo krang_drop_sfx) saltan en truckUpdate41 en un cuadro sin carga, ~3 cuadros (50 ms) despues de llegar la oleada. El resto del flujo no cambia.
- B) stage_bg.c: sbgSetVariant lee las entradas vieja y nueva directo del arreglo de la variante (o del mapa para la 0, baseEntry) sin pasar por cellEntry. Supone regiones que no se pisan (auto, puertas del ascensor y camioneta estan en columnas distintas). Mismo orden de antes (primero se piden y dibujan las nuevas, despues se sueltan las viejas) y mismo resultado; beneficia tambien al auto y la persiana del ascensor.
- No se hizo la opcion C (repartir las subidas de tiles en 2 cuadros): si todavia traba, es el siguiente paso.
- Solo chequeo de sintaxis (gcc -fsyntax-only), NO probado en emulador. Mirar: que las puertas abran fluidas y los 3 morados salten juntos (que no salgan antes de abrir ni tarden), que el fondo de las puertas, el auto y la persiana del ascensor se dibujen igual que antes (sin tiles cambiados de lugar).

## 24/11 (62) - OPTIONS: opcion MUSIC ON / OFF (pedido de un tester)
- Pedido de un tester: poder prender y apagar la musica de fondo desde el menu, para probar mas comodo.
- OPTIONS (scenes.c): fila nueva MUSIC entre SOUND TEST y EXIT (tile row 22; el fondo es un degradado oscuro, entra sin tocar el arte). Izquierda/derecha o A/C la alternan; muestra ON / OFF. Por defecto ON; vale mientras el juego esta prendido (no se guarda en la SRAM).
- bgmEnabled (global, res/scenes.h). playMusicVol (que usan niveles, jefes, menus, boss_vo, etc.) con MUSIC OFF no arranca el tema y frena el que quedara sonando; igual guarda lastMusic. Tambien lo respetan: el jingle de game over (gameover.c), la pantalla de continue (contMusic) y el tema PCM del titulo (intro_arcade.c y cinematic_fire.c). El SOUND TEST usa playMusicRaw y suena aun con MUSIC OFF (es explicito). Efectos y voces no cambian.
- Escenas que dependian de XGM2_isPlaying(): ya tenian rama para "sin musica" (el cierre del final dura 3 s, game over sale por su tiempo minimo, las voces de la intro cantada solo salen si hay tema).
- Solo chequeo de sintaxis (gcc -fsyntax-only), NO probado en emulador. Mirar: la fila MUSIC se ve y el cursor la alcanza, con OFF ningun nivel / jefe / menu / game over suena, el SOUND TEST sigue sonando, y con ON vuelve todo igual que antes.

## 24/11 (63) - Pila: stageLevelRun pasa de 1104 a 384 bytes de locales (crash "Line 1111" en la autopista Mega, MiSTer)
- Reporte de un tester (0.6.0 FULL, core MegaDrive de MiSTer, stage 5 Mega): pantalla "LINE 1111 EMULATOR", PC = E0D100 (RAM: el RTS saco una direccion falsa). Encima del SP hay 32 bytes que parecen un tile de 4 bits (CDE0D100 CDE0CCCC CEE0CCCC EE00DDCE...), a0 = 002B71BC (origen en ROM) y a1 = E0FFF7CA (destino, 32 bytes arriba del SP). Ese patron NO esta en la ROM tal cual: son datos DESCOMPRIMIDOS (LZ4W) escritos sobre la pila.
- Mismo sindrome que el de los creditos del 23/11 (49), el del game over del 04/11 y el del 25/09: la pila (STACK_SIZE 0xA00 = 2,5 KB) en algun momento pasa de largo, pisa el fin del heap (0xFFF5FE) y, mas tarde, un MEM_alloc (el buffer de descompresion) devuelve un bloque que se superpone con la pila viva. La pila en el momento del crash estaba usada en 2134 de 2560 bytes: poco margen.
- Medido con -fstack-usage (host, aproximado): stageLevelRun, que es el fondo de la pila de TODOS los niveles, usaba 1104 bytes de locales (4 Player ~700 + target[64] 128 + el resto). Encima van lvl51Update (160) / mbUpdate (128) / SPR_update / interrupciones.
- stage_level.c: `static Player p1..p4` y `static u16 target[64]` (stageLevelRun: 1104 -> 384 bytes, -720); stageOverlayClear usa un bloque de ceros `static const` (ROM) en vez de 160 bytes en la pila. Ningun otro lugar llama a stageLevelRun dentro de otro (los 7 niveles lo llaman de afuera), asi que static es seguro; initPlayer reinicializa a cada tortuga en uso (antes los p3/p4 sin usar eran basura de pila, ahora ceros).
- Costo: ~830 bytes mas de RAM estatica = ~830 bytes menos de heap (heap total ~21,9 KB: de 0xFFA056 a 0xFFF5FE). Si despues aparecen fallos de VRAM/heap en pantallas pesadas, es esto.
- NO se resolvio la causa raiz exacta: el pico que pisa el heap puede estar en otro camino (otra funcion con locales grandes o interrupciones). Falta una marca de agua de la pila (llenar de 0xAA el heap libre y ver hasta donde se pisa) para medir el pico real.
- Solo chequeo de sintaxis (gcc -fsyntax-only), NO probado en emulador. Mirar: que los niveles arranquen igual con 1 y 2 jugadores (y con 4), que el fade de entrada y la pausa sigan bien, y que el crash no vuelva (hay que repetirlo en MiSTer: autopista Mega, ir hasta el jefe Mouser).

## 24/11 (64) - Creditos: SegaJohn99 en la pantalla de TESTER
- Pedido de Gustavo: sumar a SegaJohn99 (itch.io/profile/segajohn99) a los testers.
- ending.c: la pantalla "TESTER" pasa a 3 nombres (ROBOT-RANDOM, ZEROVOLT, SEGAJOHN99) usando `more[]` (rol en la fila 1, nombres en 3/5/7, como las pantallas de Special Thanks). Los pesos de tiempo se reparten solos (crTypeFrames suma los nombres).
- SEGAJOHN99 tambien sigue en la pantalla de SPECIAL THANKS donde ya estaba (18/11); no se quito.
- Solo chequeo de sintaxis (gcc -fsyntax-only), NO probado en emulador. Mirar: la pantalla TESTER con los 3 nombres, bien centrados, y que los creditos sigan terminando junto con el vgm.

## 24/11 (65) - Garage con 4 jugadores: la camioneta ya no traba el nivel (no salia ningun morado)
- Reporte de Gustavo (probando de a 4): al abrirse las puertas de la camioneta del garage no sale ningun foot soldier y el nivel queda trabado.
- Causa (por lectura del codigo): el garage no define maxAlive4P, asi que con 3-4 jugadores (stageLite) el tope de vivos es STAGE_MAX_ALIVE_2P = 2. La camioneta carga ESCONDIDOS los 3 morados y recien cuando estan los 3 los suelta (truckGo): el 3ro nunca entraba (stageSpawnEnemyAt devuelve FALSE por el tope), trkOut quedaba en 2, nadie salia y lvl41SpecialAlive mantenia la camara trabada. Con 1-2 jugadores el tope es 4 y no pasaba. Ya era asi antes de los cambios del 23/11.
- level4_1.c: trkNeed = min(3, tope de vivos) (stageMaxAlive() de stage_level.c); con 2 salen uno a cada lado y con 1 el del medio. Ademas un tope de espera TRUCK_STALL_MAX = 300 cuadros (5 s): si faltan por tope o VRAM, salen los que ya estan cargados, y si no hay ninguno se da por terminado (el nivel nunca queda trabado). La carga previa (23/11) usa el mismo trkNeed.
- Con 1-2 jugadores no cambia nada (trkNeed = 3).
- Otros niveles con "esperar N a la vez" no se revisaron.
- Solo chequeo de sintaxis (gcc -fsyntax-only), NO probado en emulador. Mirar: con 3-4 jugadores salen 2 morados de la camioneta y siguen; con 1-2 salen 3 como siempre.

## 24/11 (66) - Revision del dojo por el mismo problema de la camioneta (sin cambios de comportamiento)
- Pedido de Gustavo: ver si en el dojo (puertas que se abren y sueltan soldiers) puede pasar algo parecido a la camioneta del garage con 4 jugadores.
- Revisado (dojo_props.c, level_dojo.c): NO pasa. El dojo no carga soldiers escondidos esperando a tener N juntos: cada puerta saca a sus 3 de a uno (DOOR_GAP) con stageSpawnEnemyAt, que se reintenta hasta que hay lugar; los huecos igual (stageSpawnHole); cada puerta/hueco nuevo solo arranca si alive + debidos + 1 <= stageMaxAlive() (dpRoomNow). Con el tope en 2 (3-4 jugadores, el dojo no define maxAlive4P) salen mas despacio, a medida que mueren, pero salen. Ademas stopWatchdog (480 cuadros sin ningun soldier vivo) da por terminada una parada trabada (sin VRAM para el sprite de la puerta, etc.), y el jefe solo abre otra puerta cuando no queda nadie vivo.
- Las oleadas de lanceros (2 y 3 entradas) tambien entran de a uno. Tampoco hay esperas por N en la autopista (auto y motos: cada jinete se reintenta solo), skate ni fabrica.
- level4_1.c usa stageMaxAlive() (ya existente) en vez del stageAliveCap() que agregue en la 65 (se saca de stage_level.c/.h); mismo comportamiento.
- Solo chequeo de sintaxis (gcc -fsyntax-only), NO probado en emulador.

## 24/11 (67) - Version 0.6.1
- GAME_VERSION 0.6.0 -> 0.6.1 (scenes.c; sale en el menu de titulo y en el nombre de la ROM de check_edition.py).
- Incluye desde la 0.6.0: voz y globo "That's the final insult!" de Baxter-mosca, apertura de la camioneta del garage sin ralentizacion, opcion MUSIC ON/OFF en OPTIONS, pila de los niveles aliviada (stageLevelRun 1104 -> 384 bytes; crash Line 1111 de la autopista Mega en MiSTer), camioneta del garage con 4 jugadores sin trabarse, SegaJohn99 entre los testers de los creditos.
- Solo chequeo de sintaxis (gcc -fsyntax-only), NO probado en emulador.

## 24/11 (68) - Cuelgue / "LINE 1010" en la fabrica (7-1) al irse los Mousers con Splinter: guardian del fin del heap
- Reporte de testers (videos de YouTube + comentario "v6 mega mode ... skate ... Splinter ... se colgo; con level skip anduvo"): pantalla de error LINE 1010 EMULATOR justo cuando los Mousers salen de pantalla y deberian entrar las tortugas. Mismos registros que el LINE 1111 de la etapa 5 en MiSTer (a1=E0FFF7CA, d2=E0FFF5CA, d5=0x200): un bloque de 512 bytes en 0xFFF5CA-0xFFF7CA, o sea PISANDO el limite de la pila (0xFFF600).
- Causa probable (por lectura, no confirmada en emulador): el heap de SGDK termina en una palabra en 0 en 0xFFF5FE, pegada al tope de la pila. Un pico de pila de apenas 2 bytes de mas (en cualquier momento anterior: skate, cutscene, un nivel) la deja con basura PARA SIEMPRE; despues MEM_pack/MEM_alloc recorren la lista mas alla del final, toman palabras de la pila como tamanos de bloque y dan como libre un bloque que pisa la pila viva. El siguiente MEM_alloc grande (descompresion de tiles al volverse visibles las tortugas tras la intro) escribe 512 bytes sobre las direcciones de retorno -> LINE 1010/1111. Explica por que aparece recien en la fabrica despues de jugar varios niveles y no con el salto de nivel desde el menu (heap recien inicializado), y por que la direccion es siempre la misma.
- Nuevo src/heap_guard.h: `heapGuardFix()` reescribe ese 0 (y cuenta en `heapGuardHits` si lo encontro pisado). Se llama en main.c en cada cambio de escena y en stage_level.c al entrar a stageLevelRun, en cada cuadro del bucle de intro y del bucle principal del nivel (pila baja en todos esos puntos, asi que no puede pisar nada vivo).
- No evita el desborde en si (la 0.6.1 ya bajo stageLevelRun de 1104 a 384 bytes, lo que deberia sacar el pico), pero impide que un desborde chico quede latente y estalle despues. Si el pico fuera grande (mas de ~50 bytes) tambien se pisaria la cabecera del ultimo bloque libre y esto no alcanza.
- Pendiente (opcional): marca de agua de la pila / mostrar heapGuardHits en un overlay de debug para confirmar donde se produce el desborde.
- Solo chequeo de sintaxis (gcc -fsyntax-only), NO probado en emulador. Mirar: jugar Mega Mode seguido hasta la fabrica (garage, autopista, skate) y ver que al irse los Mousers entran las tortugas; con 1 y 2 jugadores.

## 25/11 (69) - Build para testers con medidor de CPU (TMNT_TESTER)
- Comentario de un jugador sobre el video de 4 jugadores: va algo lento. Para separar CPU / VRAM / colisiones se necesita medir, asi que se agrega una ROM aparte para testers.
- build_config.h: flag `TMNT_TESTER` (0 por defecto: la ROM publicada no cambia). Con 1: en los niveles (stageLevelRun) aparece en la fila 0 del HUD, arriba a la izquierda, "C123 P187" = carga de CPU promedio de los ultimos 8 cuadros (SYS_getCPULoad de SGDK) y pico en los ultimos 30 cuadros, en %. Mas de 100 = la logica no entra en un cuadro y se ve en camara lenta. Se redibuja cada 30 cuadros. El menu de titulo dice "VERSION 0.6.1 TESTER <fecha>" (tambien "LITE TESTER").
- Nuevo tools/mapper/build_rom_tester.bat (FULL por defecto; `lite` para LITE): compila con `-DTMNT_TESTER=1` y check_edition.py (nuevo 3er argumento `tester`) deja `out\tmnt_megadrive_port_<ver>_full_tester.bin` (+ `_pad5mb`) o `_lite_tester.bin`. Hace clean antes, igual que los otros scripts.
- Uso previsto: pedirle al tester que mande una foto/captura donde se vea el medidor al ponerse lento (por ej. al abrirse la camioneta con 4 jugadores) y en que nivel/momento fue. Si C/P pasan de 100 es CPU; si se ve lento con C bajo, mirar VRAM/DMA.
- Posible solape: la fila 0 queda detras/bajo el borde superior de los marcos de HUD de 4 jugadores (a partir de la columna 2); no se pudo ver en pantalla. Si molesta, mover a otra columna/fila en cpuMeterTick.
- Solo chequeo de sintaxis con TMNT_TESTER=0 y =1 (gcc -fsyntax-only), NO probado en emulador ni compilada con el .bat. Mirar: que con el flag en 0 todo siga igual y que con 1 el texto se lea y no pise el HUD de forma fea.

## 25/11 (70) - Medidor de CPU de testers: tambien en el 1-1, 1-2, 2-1, Technodrome y Krang/Shredder
- Reporte de Gustavo: en la build de testers (captura del 1-1, el departamento en llamas) no se veia el medidor. Causa: la 69 lo puso solo en stageLevelRun (autopista, garage, skate, fabrica, nieve, dojo, cloaca), y el 1-1 y el 1-2 (scenes.c: showScene11/showScene12), el 2-1 (level2_1.c), el Technodrome (level8_1.c) y Krang/Shredder (level9_1.c) tienen su propio bucle.
- Nuevo src/cpu_meter.h/.c (cpuMeterReset / cpuMeterTick(plano)); stage_level.c usa el modulo en vez del codigo propio. cpuMeterTick(BG_A) se llama antes de SYS_doVBlankProcess en el bucle principal de showScene11, showScene12, showScene21, showScene81 y showScene91. Con TMNT_TESTER=0 las llamadas son macros vacias (la ROM publicada no cambia).
- No lo ven los niveles que no usan esos bucles (cinematicas, titulos, menues): es a proposito.
- Posible: si el HUD de esas escenas redibuja la fila 0 de BG_A en cada cuadro o el texto cae detras de los marcos, el medidor parpadea o se ve cortado; sin emulador no pude verlo. Si pasa, mover fila/columna en cpu_meter.c.
- Solo chequeo de sintaxis con TMNT_TESTER=0 y =1 (gcc -fsyntax-only), NO probado en emulador.

## 25/11 (71) - Krang: velocidades del arcade (caminar y puño cohete)
- Feedback de YouTube: Krang se golpea "demasiado facil" y en el arcade castiga mucho mas (sensacion de Gustavo: sobre todo con las patadas).
- Revision de la decompilacion tmnt-port-1.0.5 + ROM (tmnt.zip, script ad hoc sobre body_boxes 0x053756): la caja de cuerpo de Krang en el arcade es el CUERPO ENTERO (mitad de ancho 32 y alto 118 caminando/lasers; 16-21 x 112 en la patada; 48 x 104 golpeado), mas grande que la nuestra (26 x 110). No hay una caja chica de "antena", asi que NO se toco la caja de golpe. Las colisiones del arcade usan la caja del frame actual (check_attacks, sprites.c).
- krang.h: KRANG_WALK_Q 213 -> 256 (0,83 -> 1 px/cuadro, krang_walk_speeds) y KRANG_FIST_Q 1216 -> 1664 (4,75 -> 6,5 px/cuadro, x_speed 0x680). BOSSES_ARCADE_DATA.md actualizado (seccion 6).
- Sigue sin hacerse (a proposito, fuera del pedido): el "correr" del arcade (krang_charge_speeds, 1,5 px/cuadro, columna k=2 de las movidas) no esta implementado; la patada del port dura 34 cuadros contra 30 del arcade (anim 4) y su caja de ataque es distinta (arcade: (2,6,-12,56,9,24) y (6,14,-40,60,12,26)); KRANG_HIT_DY 5 de tolerancia de lane. Son las pistas si "el arcade castiga mas con las patadas".
- Solo chequeo de sintaxis (gcc -fsyntax-only), NO probado en emulador. Mirar: que Krang camine algo mas rapido, que el puno cruce la pantalla mas rapido y que siga siendo esquivable (saltando / agachado) sin que se sienta injusto.

## 25/11 (72) - Krang: la corrida del arcade
- Pedido de Gustavo (despues de igualar las velocidades): agregar la corrida de Krang para acercar la sensacion del arcade, donde cierra distancia mucho mas rapido antes de patear/disparar.
- Arcade (krang.c de tmnt-port-1.0.5): la caminata va en tramos de krang_move_times = 24/32/40/48/56/64/96/128 cuadros (dado 0..7). Al terminar cada tramo (sin una tortuga delante para lasers/puño) krang_pick_move tira un dado de 16 contra krang_move_chances[tramo que termino] = [caminar, seguir, correr, pose]: despues de caminar [5,11,0,0]; despues de seguir [6,4,6,0]; despues de correr [8,0,3,5]. Correr usa krang_charge_speeds (768 cada 2 cuadros = 1,5 px/cuadro). Un ataque o un golpe vuelve a empezar en caminar.
- krang.h: KRANG_RUN_Q 384 (1,5 px/f), KRANG_MV_WALK/ON/RUN y los campos Krang.mv / Krang.mvT. krang.c: tablas kMvTimes y kMvChance, nextMove() (fin de tramo) y toWalk() inicializa el tramo; en KRANG_WALK el paso usa KRANG_RUN_Q si mv == RUN y se cuenta mvT. La pose es KRANG_TAUNT (la que ya tenia). Los ataques cuerpo a cuerpo y el puño siguen decidiendose como antes (tienen prioridad sobre el cambio de tramo). Caminar y "seguir caminando" son lo mismo en el port (el arcade solo las distingue para la tabla de dados).
- Diferencias con el arcade que quedan: el arcade decide el ataque cercano con dado cada cuadro (9/16) y al terminar el tramo con tortuga delante elige lasers/puño/pose (aca: dentro de distancia, patada o laser 50/50 como antes); la animacion de caminar corre igual en la corrida (como en el arcade).
- Solo chequeo de sintaxis (gcc -fsyntax-only), NO probado en emulador. Mirar: que Krang a veces corra tras 2 tramos de caminata (se nota por la velocidad), que no se pase de largo ni atraviese a las tortugas, que la pose salga despues de correr y que el combate no quede demasiado agresivo con 2+ jugadores.

## 25/11 (73) - Krang: la patada del arcade y el chispazo del laser en el piso
- Patada (anim 4 de krang_animations del arcade, 30 ticks): cuadro 0 hasta t<2, cuadro 1 hasta t<6, cuadro 2 desde t>=6 (antes 34 ticks con 9/20). Pega en dos ventanas con cajas distintas medidas en el ROM: t 2..5 con la pierna recogida, de -9 a +33 px delante del centro; t 6..13 con la pierna extendida, de +16 a +64. Tolera 12 px de lane (profundidad del ataque 8 + la de la tortuga 4) en vez de los 5 de KRANG_HIT_DY. Cada tortuga se come un solo golpe por patada (hitMask) y el daño sigue siendo KRANG_KICK_DMG 2.
- krang.h: KRANG_KICK_T 30, KRANG_KICK_F1_T/F2_T, KRANG_KICK_W1_END/W2_END, KRANG_KICK_W1_MIN/MAX, KRANG_KICK_W2_MIN/MAX, KRANG_KICK_DY. Se sacan KRANG_KICK_HIT_T/REACH/BACK. krang.c: caso KRANG_KICK con las dos ventanas.
- Chispazo del laser contra el piso: el sprite krang_zap ya no es la chispa 32x16 de 2 cuadros sino los 3 cuadros del arcade (kl_lasers03): chispa 12x8, circulo chico 18x14 y circulo grande 34x30, centrados en celdas de 40x32. tools/gen_krang_zap.py los genera desde tools/krang_zap_src/kl_lasers03.png con la paleta PAL2 (blanco/cian -> 6, azules -> 9). final_bosses.res: krang_zap 5x4 tiles.
- krang.c: el chispazo sigue la secuencia del arcade (krang_laser_animations anim 3, 2 ticks por paso): chispa, vacio, chico, vacio, chico, vacio, grande, vacio, grande, vacio, grande, vacio, chico (26 ticks desde que el rayo toca el piso), y dura mas que el rayo (KRANG_BEAM_ZAP_T 26); el daño y los tramos del rayo siguen solo hasta KRANG_BEAM_LIFE. Posicion lx-20 / lane-24 por el cuadro mas grande.
- Costo: krang_zap pasa de 8 a 20 tiles de VRAM por sprite (el motor reserva el maximo de los cuadros). Si falta VRAM con 4 jugadores se puede dejar solo la chispa y el circulo chico (12 tiles menos).
- Solo chequeo de sintaxis (gcc -fsyntax-only de krang.c y level9_1.c) y rescomp con un .res temporal, NO probado en emulador. Mirar: que la patada pegue pegado al cuerpo y a 1-2 cuerpos de distancia pero no mas lejos, que el empujon/daño no se sienta injusto, y que el circulo contra el piso se vea en el lugar donde cae el rayo y no tape a las tortugas.

## 25/11 (74) - Seleccion de modo: arte nuevo, fondo con scroll diagonal infinito y flash del elegido
- Arte: res/images/mode_select/TMNT PAINEL PIXEL_MODELO_15 CORES.png (320x939, 15 colores + transparente): maqueta, dos fondos (TURTLES MD y TMNT) y las piezas sueltas (banner "MODE SELECT", paneles MEGA MODE y ARCADE MODE con su marco blanco). Se usa el fondo TMNT (el de las cabezas de tortuga). tools/gen_mode_select2.py corta la hoja en ms2_banner (208x32), ms2_mega y ms2_arcade (136x144) y ms2_bg (celda de 136x72); los tres primeros se amplian con transparencia para caer en la grilla de 8 px y quedar EXACTAMENTE donde estan en la maqueta (verificado: 0 pixeles distintos): banner en el tile (7,2), MEGA (2,7), ARCADE (21,7). Los ms_*.png anteriores y gen_mode_select.py quedan en el repo sin usar. res/mode_select.res y res/mode_select.h con los 4 IMAGE nuevos (150 + 67 + 211 + 221 = 649 tiles, antes ~770).
- Fondo en BG_B con scroll diagonal sin fin: el dibujo se repite cada 68 px en x, 36 en y y por el vector (34,18) (las filas se alternan medio periodo). La celda de 17x9 tiles se repite por el plano de 64x32 (se cargan los tiles una vez y se repite el mapa con VDP_setTileMapEx; el ultimo bloque se recorta a 5 filas para que no de la vuelta al plano). La posicion de la ventana se lleva en 1/16 px con esos periodos y se reduce con (34,18): el desfase vertical nunca pasa de 17 px, asi la ventana (320+67 x 224+17) entra siempre en el plano y nunca se ve el borde de su vuelta. Simulado en Python (3000 cuadros): lo que veria la VDP es identico al dibujo ideal desplazado. Direccion/velocidad: MS_BG_SPD_X / MS_BG_SPD_Y (1/16 px por cuadro; -8,-8 = 0,5 px/cuadro por eje, el dibujo baja y va a la derecha a 45 grados). msBgStep() corre justo despues de SYS_doVBlankProcess.
- Flash: el panel elegido pasa su paleta (PAL1 MEGA / PAL2 ARCADE, la de 16 colores del PNG) hacia el blanco en octavos (3,5,6,5,4,3,2,1) cada MS_FLASH_PERIOD = 48 cuadros, y arranca un flash apenas se cambia de opcion; el que deja de estar elegido vuelve a su paleta normal. Va por DMA_QUEUE y solo cuando el nivel cambia. Se saco el oscurecido del panel no elegido (la maqueta muestra los dos a pleno color). La confirmacion parpadea blanco/normal 6 veces. Banner y fondo en PAL0, texto en PAL3 (indice 15 blanco), igual que antes.
- scenes.c: showModeSelect reescrito (msShade/MS_DIM_* reemplazados por msFlashColor/msApply/msBgStep); las constantes de posicion cambian a las de la maqueta.
- Solo chequeo de sintaxis (gcc -fsyntax-only de scenes.c), rescomp con un .res temporal y simulacion del scroll en Python; NO probado en emulador. Mirar: que no haya costura ni salto cuando el fondo da la vuelta (cada 68 px / ~2 s), que el fondo no tiemble (el scroll se escribe en el VBlank), que el flash se note sin comerse el marco blanco, y que los textos de abajo (FULL ROUTE... / A/C/START) se lean sobre el fondo en movimiento.

## 25/11 (75) - Seleccion de modo: flash solo al mover el cursor, panel no elegido oscurecido y SFX
- El flash del panel elegido ya no se repite solo: se dispara una vez cada vez que se mueve el cursor (msFlashTab, 8 cuadros) y no al entrar a la pantalla.
- Vuelve el oscurecido del panel NO elegido al ~45% (MS_DIM_STEPS 4, MS_DIM_BASE 9, gradual, igual que antes del 25/11 (74)); msShade restaurada. msApply(panel, pal, brillo, flash) combina las dos cosas (primero el brillo, despues el acercamiento al blanco; el indice 0 no se toca) y solo se vuelve a aplicar a un panel cuando cambia su brillo o su nivel de flash. La confirmacion sigue parpadeando blanco/normal.
- Sonido al mover el cursor: refill_life_sfx (la barrita de vida que se rellena en los titulos de nivel, scenes.c titleHudStep), XGM2_playPCMEx en SOUND_PCM_CH3, prioridad 10, como alla. Solo suena cuando la opcion realmente cambia (no al apretar izquierda estando en MEGA).
- Solo chequeo de sintaxis (gcc -fsyntax-only de scenes.c), NO probado en emulador. Mirar: que el sonido no sea largo para un cursor (3584 bytes a 6650 Hz = ~0,54 s; si molesta se puede cortar o bajar el volumen/prioridad), que el flash se vea sobre el panel que se esta aclarando y que el oscurecido del otro no se coma el marco blanco.

## 25/11 (76) - Dojo: la puerta secreta del piso al derrotar a Shogun
- Arte: res/images/lvl_dojo/BURACO DOJO FINAL.png (798x128, paleta del nivel = los mismos indices que DOJO_FINAL.png): 8 cuadros de 104x41 del parche de piso que se abre hasta quedar un hueco negro. tools/gen_dojo_exit_hole.py los recorta por componente conexa (se pisan unos px en x por la inclinacion del paralelogramo) y arma res/images/lvl_dojo/dojo_exit_hole.png (8 celdas de 104x48, PAL0); res/level_dojo.res: SPRITE dojo_exit_hole 13x6 (66 tiles de VRAM), res/level_dojo.h con el extern.
- Ubicacion: se midio contra DOJO_FINAL.png y contra el mockup (que es el fondo a 2x desde x 2189): el cuadro 0 calza con el piso pintado en el mundo (2315, 156) con el 100 % de los pixeles, asi que al aparecer no se nota. Centro del hueco x 2367, lane de caida 176.
- level_dojo.c, dojoExitStep (despues del Cowabunga, en lugar del return TRUE de bossUpdateDojo): fase 1 DESPEJAR: las tortugas cuyos pies estan en la caja del hueco + 16 px de margen (y +-6 de lane) caminan afuera por el lado en que estan (playerCutsceneWalkTo; el resto queda quieta con playerCutsceneStand); tope 240 cuadros. Fase 2 ABRIR: aparece el sprite (SPR_MAX_DEPTH, detras de todo; si falta VRAM se reintenta unos 120 cuadros y sigue sin el) y recorre sus 8 cuadros a 4 ticks cada uno, con 14 cuadros de pausa. Fase 3 SALTAR, igual que la salida del 2-1 y del 7-1: cada tortuga camina (si esta a mas de 100 px del centro) hasta 76 px al costado, salta de a una (playerExitJumpStart, 44 cuadros, caen separadas 18 px) y se hunde (playerManholeEnter); con todas hundidas, 60 cuadros de sala vacia y termina el nivel. Invencibles todo el tiempo. Se libera en bossReleaseDojo.
- Solo chequeo de sintaxis (gcc -fsyntax-only de level_dojo.c) y rescomp con un .res temporal; NO probado en emulador. Mirar: que las tortugas que quedan encima salgan caminando antes de que se abra, que el sprite no se vea antes de tiempo ni corrido respecto del piso, que caigan en el centro del hueco (si la hundida se ve corrida: DEX_LAND_Y / DEX_SPREAD), que con 4 jugadores alcance la VRAM (66 tiles; ya no estan Shogun ni los soldiers) y si hace falta un sonido al abrirse.

## 25/11 (77) - Prueba: el fondo TMNT animado en la seleccion de cantidad de jugadores
- El fondo diagonal de la seleccion de modo (74) se saco a una seccion compartida de scenes.c (animBgReset / animBgLoad(tile, pal, tm) / animBgStep, mas las constantes MS_BG_*); showModeSelect pasa a usarla (mismo comportamiento).
- showPlayerSelect: con PLAYER_SELECT_ANIM_BG 1 (scenes.c, arriba de titleBgLoad; con 0 vuelve el celeste liso de antes) el logo (title_menu_bg, cuyo celeste es el indice 0 = transparente y es el mismo azul 0,119,206 que el fondo) se dibuja en BG_A y el fondo animado va en BG_B con su paleta en PAL3 (indices 1 y 2; PAL0 logo y cursor, PAL2 la fuente). Los tiles del fondo (150) van despues de los 373 del logo: 539 en total, por debajo del pozo de sprites (SPR_initEx(420)). animBgStep() al comienzo de cada cuadro del menu y durante la pausa del COWABUNGA al confirmar. El idle de 15 s hacia los perfiles no cambia.
- Cosas a mirar (solo chequeo de sintaxis, NO probado en emulador): legibilidad del texto del menu (title_font) y del "VERSION ..." sobre el fondo en movimiento; el menu no pisa celdas del logo (el arte ocupa las filas 1-15 y 24-27; el menu las 16-23), salvo el "VERSION ..." de la build TESTER, que es mas largo (empieza en la columna 7) y tapa las 2 columnas del logo de Konami de la fila 27; que el scroll no tiemble con el cursor (sprite) moviendose; y el costo de CPU (solo un par de escrituras al VDP por cuadro).

## 25/11 (78) - 1-1: sonido de apertura de los ascensores
- Al empezar a abrirse las dos puertas de los ascensores (scenes.c, elevPhase 0 -> 1) suena capsule_door_sfx, el mismo de la puerta de la capsula del taladro (SOUND_PCM_CH3, prioridad 15), una sola vez porque las dos puertas se abren juntas. La apertura dura ELEV_DOOR_ANIM_TIME = 32 cuadros (~0,53 s); el sfx arranca con ella.
- Solo chequeo de sintaxis (gcc -fsyntax-only de scenes.c), NO probado en emulador. Mirar: que el largo del sonido calce con la apertura y que no se pise con las voces/golpes de ese momento (comparte canal CH3 con los golpes).

## 25/11 (79) - Parquimetros y carteles: suenan como el golpe a Baxter de la cloaca
- Al golpear un parquimetro del 2-1 (level2_1.c, metersPlayerHits) y los carteles del garage (level4_1.c: "20 MPH" y "ONE WAY") suena baxter_hit_sfx (el golpe a Baxter de la Scene 3, res/audio/6650/baxter_hit.wav, 5120 bytes) en lugar de hit_turtles; mismo canal y prioridad (SOUND_PCM_CH3, 15). Conos y barriles del garage siguen con el golpe comun (sfxHit), igual que el resto de los golpes. El cartel colgante del 2-1 (street_2_1.c) no se golpea: se cae por guion, no se tocó.
- Solo chequeo de sintaxis (gcc -fsyntax-only de level2_1.c y level4_1.c; los warnings que salen ya estaban: -Wchar-subscripts en level2_1.c y hudHealSoon sin declarar en level4_1.c), NO probado en emulador. Mirar: que el sonido no se corte con el golpe del soldier que viene volando con el parquimetro, y si tambien lo querés en conos y barriles.

## 25/11 (80) - "Pizza time!" en las cajas de pizza que faltaban
- Revision de todos los niveles con pizza: 2-1, 3-1, 4-1 y 5-1 ya tenian el voice over (pizza_time_vo, SOUND_PCM_CH2, prioridad 15) junto con el globo "Pizza time!" cuando aparece la caja. Faltaba en 7-1 (las dos cajas de la pelea con Granitor) y en 8-1 (la caja de la pelea con Traag).
- level7_1.c: suena una vez, cuando se crea la primera de las dos cajas (pz71Voiced, se rearma en pizzaInit71). level8_1.c: suena cuando se crea la caja (aparece con la entrada de Traag; su "Crush the turtles!" recien llega a los 300 cuadros, asi que no se pisan en CH2). Solo el voice over: no se agrego el globo en estos dos niveles.
- Solo chequeo de sintaxis (gcc -fsyntax-only de level7_1.c y level8_1.c), NO probado en emulador. Mirar: que en 7-1 no se pise con las voces de la entrada de Granitor (tambien CH2) y que en 8-1 no se pise con el portazo de Traag.

## 25/11 (81) - La voz de entrada de Baxter ya no se pisa con "Pizza time!"
- Causa: "Pizza time!" (pizza_time_vo) y la voz de entrada de los jefes (boss_vo.c) usan el mismo canal PCM (CH2) con la misma prioridad (15), asi que si la caja de pizza aparecia justo antes/durante la entrada de Baxter (3-1 cloaca, 4-1 garage) una cortaba a la otra.
- boss_vo.c/.h: nuevo bossVoPizzaTime() (reemplaza al XGM2_playPCMEx directo en 2-1, 3-1, 4-1, 5-1, 7-1, 8-1): toca la frase y cuenta sus cuadros (pizzaLeft). Si bossVoStart() se llama mientras suena, queda diferido (bossVoActive() sigue en TRUE, asi el globo "Yippee" y la logica del nivel no cambian): ni el XGM2_stop ni la voz ni el tema del jefe arrancan hasta que termina "Pizza time!"; recien ahi corre la secuencia normal (stop -> voz -> tema). Si la voz del jefe ya esta sonando, "Pizza time!" no la pisa (se omite). bossVoReset/bossMusicDeath limpian el estado.
- baxter_fly.c: el insulto posterior a la entrada tambien espera a !bossVoPizzaBusy().
- Solo chequeo de sintaxis (gcc -fsyntax-only), NO probado en emulador. Mirar en 3-1 y 4-1: frenar justo en la caja de pizza y empujar el scroll para que aparezca Baxter enseguida: debe oirse "Pizza time!" completo, despues el grito de Baxter y recien ahi el tema del jefe.

## 25/11 (82) - Voice over "Shell shock!" al perder la ultima vida
- res/audio/shell_shock.wav (original: mono 16-bit 20000 Hz, 2,13 s, pico 64%, rms 14% sobre la voz) ajustado como los otros VO con tools/gen_shell_shock.py: puntas recortadas (10 ms antes / 20 ms despues), 6650 Hz (resample_poly kaiser), ganancia x1,49 hasta rms ~21% con la rodilla suave tanh desde el 60% hasta pico 77%, fade de 5 ms. Sale en res/audio/6650/shell_shock.wav (2,11 s, 14.080 B en ROM segun rescomp); el original no se toca.
- res/audio.res: WAV shell_shock_vo "audio/6650/shell_shock.wav" XGM2 6650 (despues de lost_life_turtles_vo). res/audio.h: extern agregado a mano (build lo regenera).
- res/player.c, playerEnterKO: si al perder la vida quedan 0 vidas suena shell_shock_vo (CH2, prio 12, igual que el grito comun) EN LUGAR de lost_life_turtles_vo; con vidas restantes todo igual.
- Solo chequeo de sintaxis (gcc -fsyntax-only de player.c) y rescomp del wav, NO probado en emulador. Mirar: que el "Shell shock!" entre completo (2,1 s) sobre la caida y no lo corte el jingle/musica de game over; si se prefiere que suene recien al quedar tirada (cuando aparece el game over) hay que moverlo a donde se setea p->gameOver.

## 25/11 (83) - Dojo: maximo 4 footsoldiers en pantalla jugando de a 1
- level_dojo.c: maxAlive1P 5 -> 4 (maxAlive2P ya era 4). El tope lo respetan tanto las oleadas (stage_level) como los soldiers que salen de los huecos y las paradas (dojo_props.c usa stageMaxAlive()), asi que no hace falta tocar nada mas.
- Solo chequeo de sintaxis (gcc -fsyntax-only), NO probado en emulador.

## 25/11 (84) - 2-1: goteo del fondo sin DMA forzado + entradas que esperan al goteo (ralentizacion del tramo inicial)
- Reporte (Gustavo): el 2-1 tiene ralentizaciones incluso de a 1 jugador, notorias al comienzo. Revisado por lectura de codigo (no hay emulador ni medidor aca): en los primeros ~60 cuadros no hay ningun soldier vivo, asi que no es la IA; el tramo inicial junta el goteo de la seccion 1 del fondo (camX ~194: 128 tiles = 4 KB por cuadro durante 2 cuadros), la tele (74 tiles), y las primeras entradas (E1 + boca 0).
- Hallazgo 1 (level2_1.c, lvl21BgUpdate): ante CUALQUIER columna o fila nueva del revelado (cada 8 px de camara) se terminaba de copiar la seccion en curso con DMA inmediato (lvl21FlushSection), aunque las celdas nuevas no usaran los tiles que faltaban. Con la camara a 4+3 px/cuadro eso pasaba casi siempre: el goteo de 128 tiles se anulaba y quedaba un DMA de hasta ~5 KB en pleno cuadro (frena a la 68000 y al Z80 / PCM). Ahora lvl21CellReady() mira si alguna celda nueva usa un tile >= loadDone de la seccion en curso; solo en ese caso se hace el flush (el mismo de antes, asi que el caso peor no cambia: nunca se dibuja una celda sin su tile).
- Hallazgo 2 (spawnGate): el primer cuadro de un soldier (2-3 KB de tiles) podia caer en el mismo cuadro que un chorro de 4 KB del fondo. spawnGate ahora tambien espera mientras lvl21Streaming() (maximo SPAWN_FORCE = 30 cuadros, como el tope de DMA, asi que no puede trabar el guion).
- Build de testers (TMNT_TESTER=1, src/cpu_meter.c): el medidor suma "D" (desfragmentaciones de VRAM de sprites, sprDefragCount, desde que arranco el juego) y "Q" (pico de DMA encolado en un cuadro, en cientos de bytes; el tope NTSC es 60): "C123 P187 D02 Q41". Con flag en 0 no cambia nada.
- NO toque: LVL21_LOAD_TILES_PER_FRAME / LVL21_PRELOAD_PX (generados por tools/gen_level2_1_bg.py, que verifica el ring con ese preload), MAX_ALIVE, SPAWN_GAP.
- Solo chequeo de sintaxis (gcc -fsyntax-only de level2_1.c, cpu_meter.c, level8_1.c y stage_level.c con TMNT_TESTER 0 y 1), NO probado en emulador ni consola. Mirar: que el fondo no muestre tiles equivocados al cruzar las secciones (camX ~194, 402, 610...) yendo rapido en diagonal hacia abajo-derecha; y con la build de testers, en los primeros 10 s del 2-1 anotar C/P/D/Q: si P pasa de 100 es CPU; si D sube justo al entrar los soldiers es la desfragmentacion de VRAM; si Q llega a 60 es DMA.

## 26/11 (85) - 2-1: menos trabajo de CPU por cuadro (ralentizaciones al empezar y en las peleas)
- Contexto: el 2-1 seguia con ralentizacion aun con 1 jugador. Esta vez se pudo MEDIR: se compilo el proyecto con un gcc m68k cruzado (sin LTO, mismos flags de SGDK) y se corrio en un emulador sin pantalla (PicoDrive via stable-retro) con un script fijo: 2-1, avanzar a la derecha, 900 cuadros logicos, lectura del medidor de CPU de SGDK por cuadro logico. Sin ningun soldier el nivel ya gasta ~50% de CPU; cada soldier suma ~8-10 puntos. Como pasar de 100% por poco hace que el cuadro tarde DOS vblanks (camara lenta a ~50%), recortar el trabajo fijo vale mas que tocar la cantidad de soldiers.
- Cambios (todos sin efecto en el juego, solo menos calculo por cuadro):
  - level2_1.c, cola de entradas: un pedido que no se podia ubicar (ventana todavia fuera de pantalla, VRAM justa, columna sin calle) se reintentaba CADA cuadro: hasta 16 pasadas de l21LaneAt (con una division de 32 bits) por pedido + la consulta de VRAM libre con interrupciones apagadas. Ahora tras un fallo la cola espera L21_RETRY (5) cuadros. Cola de 24 -> 32 entradas e indices con "&" en vez de "%" (division larga por acceso).
  - level2_1.c, eventos por camara: el barrido de los 21 eventos (consultas de 32 bits con desplazamiento variable) solo corre cuando la camara alcanzo al proximo evento sin disparar (l21NextCamX).
  - level2_1.c, clampToWalk: sale de inmediato si no hubo movimiento, y prueba primero el paso completo; solo si falla calcula si venia parado dentro de una base (antes hacia siempre 2 barridos de metersBlock/streetBlock por soldier y cuadro). Resultado identico.
  - level2_1.c: los barridos de soldiers contra golpe del jugador, tapas devueltas, chorros de hidrante y parquimetros voladores solo corren si hay algo activo (isPlayerAttackActive / lidAnyFriendly / streetAnySpray / metersAnyFlying, funciones nuevas en enemy.c, street_2_1.c y meters_2_1.c).
  - meters_2_1.c: metersBlock sale de entrada si la profundidad no esta en la franja de los parquimetros (los 5 comparten fila); metersPlayerHits y streetPlayerHits no prueban nada sin un golpe en curso (streetPlayerHits conserva el "mismo golpe" de cada hidrante).
  - enemy.c, separateEnemies: arma una vez la lista de soldiers separables (antes 8 + 28 llamadas por cuadro); con menos de 2 sale.
  - scenes.c, playerJoy: resultado en cache por cuadro y por jugador (vtimer). Se llamaba varias veces por cuadro (continue, pausa, entrada del P2) y cada llamada consultaba los puertos y los mandos: ~3% del CPU en TODOS los niveles.
- Medicion en el emulador (misma toolchain y mismo script, antes -> despues, medidor de CPU promedio): 105.7% -> 80.8%; cuadros por cuadro logico (1.0 = velocidad completa): 1.73 -> 1.14; ventana 100-200 (sin pelea) 66 -> 46%; peleas 110-125 -> 82-98%. OJO: es un build sin LTO y con el emulador PicoDrive, asi que los valores absolutos no son los de la ROM real (la ROM con LTO ya andaba mas rapida que mi build); lo que vale es la comparacion antes/despues. Eventos disparados por el guion y cola a los 900 cuadros: iguales en ambos builds.
- NO toque: LVL21_MAX_ALIVE_1P (sigue en 4), SPAWN_GAP, el streaming del fondo.
- Probado: compila sin warnings nuevos (m68k-linux-gnu-gcc -Wall -Wextra) y la ROM relinkeada corre en el emulador (1-1 -> menu de pausa -> 2-1 sin cuelgues). NO probado en consola ni en el emulador de Gustavo con la build real (LTO). Mirar en la build de testers: C/P de los primeros 10 s del 2-1 y de la primera pelea; deberian bajar claramente respecto de la build anterior.

## 26/11 (86) - Cloaca (2-2), Garage (3-2) y Nieve (3-1): medicion y recortes de CPU compartidos
- Pedido: seguir con la cloaca y chequear el garage y la nieve (ralentizaciones), con el mismo metodo del 85: medir en un build sin LTO (PicoDrive, misma toolchain antes/despues) y recortar solo lo que se vea en el perfil. No es la ROM real: valen las comparaciones antes/despues, no los valores absolutos.
- Que mostro la medicion (carga media del medidor, empezando el nivel desde el menu de pausa y caminando con ataques; los tres niveles pasan por stage_level.c):
  - Cloaca: ~79% promedio, solo ~2% de los cuadros por encima de 100%. El perfil es plano; los picos son los cuadros donde entra una columna nueva de fondo: ese cuadro cuesta ~+50% de un cuadro normal (35 muestras del perfilador de mas: tiles por CPU a VRAM, colLoad/colUnload, fgDrawCol, multiplicaciones de 32 bits, una llamada a SYS_getFarDataSafe por tile). Es el codigo de scroll, comun a todos los niveles de stage_level.
  - Garage: ~76-79% promedio, pero en las peleas grandes (varios soldiers) queda en ~92-98% con 1.3-1.5 cuadros de emulador por cuadro logico. Es costo por enemigo (updateEnemyN, purpleArcadeChase, golpes) + sprites; no hay un punto caliente unico.
  - Nieve: la escena VACIA ya esta en ~71%: los 28 copos (sprites, 1 jugador) cuestan ~0,8 puntos cada uno (0 copos 49%, 14 -> 60%, 20 -> 65%, 28 -> 71%). Con peleas pasa de 100% en tramos.
- Cambios (los cuatro verificados con un test en C del host contra la version anterior: mismas salidas):
  - stage_level.c, fgDrawCol: sin multiplicaciones de 32 bits por fila (puntero que baja de a una fila y el indice del overlay que suma ovW). 2.160.000 comparaciones columna a columna (con y sin overlay, camara vertical, mapas de cualquier tamano): identicas.
  - stage_bg.c, tileCpu: solo llama a FAR_SAFE (SYS_getFarDataSafe) si el tile esta pasado 0x300000; en NEAR no hace nada, antes costaba una llamada por tile. (Los fondos en FAR de la cloaca igual la necesitan; probe recordar el banco entre tiles y casi no ganaba, lo descarte para no depender de que nadie toque el mapper en el medio.)
  - res/player.c, playerAttackHitsBand: los rechazos que no dependen del alcance del frame (profundidad y "atras de la tortuga") van ANTES de attackReachNow (que recorre las franjas del arte). Mismo resultado: 30 millones de casos aleatorios identicos. Lo usan los soldiers, los props del garage, los carteles/tachos de la nieve, etc.
  - level_snow.c, copos: los corrimientos de camara y la base del vaiven se calculan una vez por cuadro y el bucle recorre con puntero. 180.000 cuadros de copos: estado, aleatorios y llamadas a SPR_setPosition/SetVisibility identicos.
- Efecto medido (mismo toolchain, antes -> despues): cuadro con columna nueva en la cloaca +35 -> +20 muestras sobre un cuadro normal; attackReachNow en el garage 2,1 -> 0,6 muestras/cuadro; copos en la nieve vacia 10,1 -> 9,2 muestras/cuadro (~-8%). OJO: el recorrido de cada build cambia (el azar y el momento de las peleas no son los mismos), asi que NO se pueden comparar los promedios de un nivel entero entre builds; esa comparacion global no vale.
- NO toque: la cantidad de copos, enemigos por pantalla, la IA de los soldiers, el streaming del fondo (la columna sigue costando ~+20: dividirla en dos cuadros tocaria sbgSetVariant/colUnload de todos los niveles).
- Quedan en pie (decision de Gustavo): copos (28 -> 20 ahorra ~8 puntos en la nieve; o mitad por cuadro), y en el garage/nieve las peleas con muchos soldiers siguen cerca de 95%.
- Probado: compila sin warnings nuevos (m68k-linux-gnu-gcc -Wall -Wextra; los 2 de player.c y los 2 de stage_level.c ya estaban) y la ROM relinkeada corre en el emulador en cloaca, garage y nieve (carga el nivel, avanza, pelea). NO probado en consola ni en el emulador de Gustavo con la build real (LTO).

## 26/11 (87) - REGRESION del 85: el intro del 1-1 se salteaba el fuego (heap) -> pool de enemigos compartido
- Reporte de Gustavo (build 02:22): el intro del 1-1 sale sin musica y se saltea la parte del fuego y el "Hang on April"; ademas, tras ganarle a Rocksteady, cuando Shredder salta por la ventana el juego queda trabado.
- Causa del intro (reproducida y medida): cinematic_fire.c reserva con MEM_alloc(ROOF_BUF_BYTES = 5888) (necesita 5890) el buffer de la escena A y, si devuelve NULL, SALTEA la escena sin avisar (y con ella la musica y la voz de "Hang on April"). El heap del juego es finisimo (~21 KB en total): con la build de testers del 00:29 al llegar a la escena A quedaban 5938 B (margen de +48 B); el 85 (bd21334) sumo ~64 B de BSS (spawn queue del 2-1 +35, cache de playerJoy +28) y el margen paso a -16 B: la reserva falla.
- Arreglo: un unico pool de enemigos compartido (enemy.c: enemyPoolAcquire(), lo deja en cero). Antes cada nivel tenia su propio `static Enemy enemies[MAX_ENEMIES]` (1136 B cada uno, BSS permanente, 5 en total: level2_1, level8_1, scenes.c 1-1 y 1-2, stage_level). Solo corre un nivel a la vez y cada uno ya reinicia state/sprite al entrar, asi que alcanza con uno. BSS -4544 B => heap libre en la escena A: 5874 -> ~10400 B (el minimo es 5890). Aprovecha tambien a cualquier otra reserva del juego.
- Medido en mi harness (build sin LTO, mismo link antes/despues): el BSS baja exactamente 4544 B; con la build anterior la escena A NO aparece (silencio hasta el nivel); con el pool compartido aparece el fuego, "Fire! me gotta get April out!" y suena la musica.
- Cuelgue de la ventana de Shredder: NO pude reproducirlo. Forcé la cutscene de victoria en el 1-2 (con y sin el cambio) y tambien el salto directo a la pantalla final: las dos corren y pasan a la escena siguiente; el mapa del heap no cambia durante la cutscene. No pude jugar la pelea real contra Rocksteady en el harness. Hipotesis: el mismo heap sin margen (alguna reserva interna que falla), que el pool compartido deja con ~4.5 KB de aire; pero no esta confirmado. Si vuelve a colgarse, avisar en que cuadro queda (fade negro, Shredder en el aire, pantalla final).
- Riesgo a mirar: los 4 niveles que usaban su pool propio ahora comparten el mismo; si al saltar entre niveles (pausa) algun enemigo aparece con datos raros, es porque quedo estado de otro nivel (el pool se pone en cero al entrar, pero no al salir).
- Probado: compila sin warnings nuevos (m68k-linux-gnu-gcc -Wall -Wextra) y la ROM relinkeada corre en el emulador headless (intro con fuego y musica, 1-1 -> pausa -> 1-2). NO probado en consola ni en el emulador de Gustavo con la build real (LTO), ni la pelea real contra Rocksteady.

## 26/11 (88) - Cuelgue de Shredder en la ventana: la pila se pasaba del limite y pisaba el fin del heap
- Reporte de Gustavo (build con el pool compartido del 87): al matar a Rocksteady y saltar Shredder por la ventana el juego queda congelado con Shredder en el aire.
- Reproducido con la ROM REAL (out/rom.bin, LTO) en PicoDrive headless: mate a Rocksteady poniendole la vida a 2 en RAM; el cuadro queda congelado y el audio en 0. El PC da vueltas dentro de MEM_pack (0xA4822-0xA484A).
- Causa (medida en la ROM real): el heap termina en una palabra en 0 (0xFFF5FE) y la pila (STACK_SIZE 0xA00) crece hacia abajo desde 0x1000000. Con un relleno de patron en la zona libre del heap, el pico de la pila llega a 0xFFF5C8: 56 B POR DEBAJO del limite (2616 B de pila usados de 2560). La palabra de fin cambia de valor varias veces durante el nivel (0xd0dc, 0x50, 0x8...). Al liberarse un bloque de 18 B (SPR_releaseSprite en la cutscene) MEM_pack recorre el heap, pasa del final, junta bloques con basura de la pila (el bloque libre queda con tamano 0x5810 y termina fuera de la RAM) y en la siguiente llamada queda en bucle infinito. Es EXACTAMENTE el bug que el comentario de scenes.c del (25/09) y heap_guard.h describen; volvio porque la pila ya estaba pegada al limite y le sume unos bytes (separateEnemies con u16 idx[16] = +32 B y lo del 85 en el camino del 1-2).
- En la ROM real showScene12 tiene un frame de 1044 B (showScene11, 956 B); casi todo son los 4 `Player p1..p4` (4 x 168 = 672 B).
- Arreglo: (1) scenes.c: `static Player p1, p2, p3, p4;` en showScene11 y showScene12 (igual que ya hace stage_level.c). Los inicializa initPlayer, no dependen de estar en cero. Pila: -672 B de frame en 1-1 y 1-2 contra 56 B de desborde. BSS +1344 B. (2) enemy.c: `idx` de separateEnemies pasa a static u8 (-32 B de pila, +16 B de BSS). (3) scenes.c: heapGuardFix() en cada cuadro de los bucles de 1-1 y 1-2 (antes solo se llamaba en cambios de escena y en stage_level): si alguna vez la pila vuelve a pasarse por unos bytes, el fin del heap se repara en el cuadro siguiente.
- Heap: con el pool compartido del 87 (-4544 B) y estos +1360 B quedan ~9 KB libres en la escena A (el minimo es 5890), mas que la build de testers del 00:29 (margen de 48 B).
- Probado: compila sin warnings nuevos; en mi ROM de prueba sin LTO (la pila alli NO se pasa, asi que no sirve para ver el desborde) matar a Rocksteady pasa la cutscene, el final y entra al 2-1. NO probado con LTO ni en consola: la verificacion fuerte es el calculo (-672 B vs +56 B de desborde). Si el cuelgue sigue, avisar.
- Ojo: otros niveles tambien tienen `Player p1..p4` en el stack (level2_1.c:1731, level8_1.c:665, level9_1.c:183); no se tocaron porque no hay reportes, pero la pila de esos niveles tambien esta cerca del limite.

## 26/11 (89) - Puertas de los ascensores del 1-1: sonido mas fuerte
- capsule_door.wav (el que sonaba al abrirse los ascensores del 1-1) es el mas bajo de todos los efectos: pico 4424/32767 (13%), rms 1300; el resto va en pico ~26000-32000 y rms 5000-9000.
- Cambio: archivo nuevo res/audio/6650/elevator_door.wav = el mismo sonido x5,88 (pico 26000, rms 7640, sin recorte), declarado como `elevator_door_sfx` en audio.res y usado SOLO en scenes.c (showScene11, apertura de los ascensores, mismo canal CH3 y prioridad 15). capsule_door_sfx no se toca: la capsula del taladro (1-2, 6-1, 8-1), la van del garage y la fabrica siguen como estaban. Si se quiere subir tambien esos, basta con cambiar el archivo de capsule_door.
- ROM: +14.408 B (5.003.470 usados de 5.242.880 en mi link sin LTO). Los .wav estan en .gitignore: elevator_door.wav existe en res/audio/6650/ pero no se commitea (igual que los demas).
- Probado: nada de audio escuchado; solo verifique el archivo (picos/rms) y que audio.res y scenes.c compilan con la misma sintaxis que las lineas vecinas. NO probado en consola ni en emulador.

## 26/11 (90) - Nieve (3-1): la oleada de antes del jefe, tope de 3 foots vivos (a falta de un arreglo mejor)
- Pedido de Gustavo (jugando de a 1): el slowdown de la nieve se da en la oleada de antes del jefe, cuando se juntan 4 foots y se ve parcialmente la esfera girando. Bajar el maximo en pantalla a 3 en esa oleada y que entre uno cada vez que se mata uno.
- Cambio: stage_level.h agrega al StageLevel el gancho opcional `waveAliveCap(waveIdx)` (0 = el tope del nivel; solo puede BAJARLO). stage_level.c lo usa en el bucle de oleadas (`waveMax`): los que sobran esperan y entran de a uno al caer uno (lo que ya hacia el tope del nivel). level_snow.c lo define: la ULTIMA oleada de wavesSnow (x 3060, 4 foots) -> 3 (LVLSNOW_LAST_WAVE_ALIVE). El resto de las oleadas y los demas niveles no cambian (waveAliveCap NULL).
- Medido en mi harness (build sin LTO, 1 jugador, PicoDrive; la oleada forzada al principio del nivel para llegar rapido, mismo bot antes/despues): soldiers vivos a la vez en esa oleada, sin el cambio 4 durante ~17 muestras; con el cambio maximo 3 y al caer uno entra el cuarto (3 -> 2 -> 3). Total de la oleada sigue siendo 4.
- Ojo: las alcantarillas de la nieve (x 314 y 423, solo al principio) y stageSpawnEnemyAt usan stageMaxAliveV (el tope del nivel, 4) y no este tope; no hay ninguna cerca de la ultima oleada. La oleada de 5 foots (x 2700, tope del nivel 4) no se tocó: si tambien da slowdown, es una linea mas (devolver 3 para ese indice en lvlSnowWaveAliveCap).
- NO medi si baja el slowdown en la consola (no tengo el medidor C/P de tu build real): la oleada de 4 pasa de 4 a 3 foots; mirar C/P ahi con la build de testers.
- Probado: compila sin warnings nuevos; corrio en el emulador headless como se describe. NO probado en consola ni con LTO.

## 26/11 (91) - Bebop (2-1 y garage): al morir, la pose tirada queda sobre su sombra
- Pedido de Gustavo: al morir Bebop queda mas alto que su sombra, como si estuviera recostado a media altura.
- Causa que encontre (en el dibujo, no en el codigo): la sombra de la hoja (boss_shadow) va siempre pegada al borde de abajo de la celda, que es la linea de pies de PARADO. El cuadro tirado (fila de golpes, frame 2, el que se muestra durante los 120 cuadros de BEBOP_DEAD) mide ~40 px de alto y solo la mano y la bota llegan a esa linea: el torso queda 8-10 px mas arriba y se veia flotando. El codigo (bebopRender: y - z - BEBOP_FOOT_OFFSET, z = 0 al morir) no mueve nada.
- Cambio: tools/gen_bebop_sheet.py agrega lying_shadow(): rearma la sombra SOLO de ese cuadro, centrada bajo el cuerpo acostado (centro 7 px sobre el borde, 9 filas de alto, ancho 64-88, mismo dithering). Regenerado res/sprites/bebop_boss_gen.png: cambia unicamente la celda (fila 6, frame 2); las otras 41 celdas quedan identicas byte a byte (regenerar sin el cambio daba el PNG anterior exacto).
- NO probado en juego: no pude llegar a Bebop con mi harness (el bot no llega al jefe del 2-1), asi que lo comprobe mirando el cuadro de la hoja antes/despues, no en pantalla. Si en tu build todavia se ve alto, el siguiente paso seria bajar el cuerpo mas (la mano y la bota ya tocan la fila 118 de 120, asi que habria que agrandar la celda) o subir mas la sombra (LYING_FLOOR_BACK / h en gen_bebop_sheet.py).

## 26/11 (92) - Bebop muerto: se dibuja 16 px (2 tiles) mas abajo, sin tocar la celda
- Pedido de Gustavo (la sombra del (91) mejoro un poco): bajar todo el sprite ~2 tiles al morir para dar el efecto de caer al piso, sin cambiar el tamano del sprite.
- Cambio en src/bebop.c: `BEBOP_DEAD_SINK 16`; bebopRender suma esos px a la Y de pantalla cuando state == BEBOP_DEAD y timer <= BEBOP_DEAD_HOLD - 12 (justo cuando pasa al frame tirado, el 2 de la fila de golpes; los primeros 12 cuadros, con el retroceso, no bajan). La celda, BEBOP_FOOT_OFFSET, y y/z de la logica no cambian (hitbox, clamp de carril y profundidad igual que antes). Vale tambien para el garage (mismo bebop.c).
- Ojo con la sombra: viene DIBUJADA dentro de la celda, asi que bajar el sprite la baja con el. Por eso en tools/gen_bebop_sheet.py `lying_shadow` ahora la pone mas arriba en esa celda (LYING_SHADOW_ROW = 110, 9 filas, ancho 64-96): al sumar los 16 px queda en la linea del piso de pantalla, debajo del cuerpo acostado. Cambia solo la celda (fila 6, frame 2) del PNG.
- Probado: bebop.c compila sin errores con mis flags (sin LTO); mire el cuadro bajado contra la linea de pies en una composicion (3 posiciones de sombra, elegi 110). NO probado en juego (mi harness no llega al jefe del 2-1) ni en consola. Si queda muy bajo/alto: BEBOP_DEAD_SINK (bebop.c) y LYING_SHADOW_ROW (gen_bebop_sheet.py; si se cambia uno, el otro = 126 - SINK).

## 26/11 (93) - Intro SEGA: efecto ola en el logo cuando Rocksteady lo golpea
- Pedido de Gustavo: usar la hoja nueva (res/images/title_scene/sega_logo_animated.png: 5 cuadros de 120x49, el 1 normal y del 2 al 5 una letra grande: S, E, G, A) para que la fuerza del golpe viaje por las letras.
- Recurso: tools/gen_sega_logo_wave.py arma res/sprites/sega_logo_wave_gen.png (600x56: rellena el alto 49 -> 56 porque rescomp pide multiplo de 8, sin mover el dibujo) y REINDEXA los 8 colores a la paleta del logo de la intro (logo_sega_14_5.png, 16 colores): son colores identicos (verificado: 2607 de 2607 pixeles del cuadro normal coinciden en RGB con el logo estatico actual), asi los dos sprites comparten PAL0 y no hay cambio de paleta. res/intro.res: `SPRITE sega_logo_wave_spr ... 15 7 FAST 0`.
- Codigo (showSegaIntro, src/scenes.c): el sprite de la ola se crea al principio, oculto, justo despues del logo (para conservar la capa respecto a Rocksteady); 2 cuadros antes del choque (rockX >= 34) se hace visible en el cuadro 0, ENCIMA del logo de la intro (mismo dibujo y paleta): un sprite recien visible tarda un cuadro en tener sus tiles en VRAM. En el golpe se libera el logo viejo y arranca la ola: S, E, G, A durante SEGA_WAVE_TICKS = 5 cuadros cada una (20 en total, justo lo que dura el estado de impacto), y despues vuelve al cuadro 0 (logo normal). Posicion (SEGA_WAVE_X/Y = 94/90): el cuadro normal cae EXACTO donde estaba el logo (dibujo en x 106..213, y 94..130). Ya no se usa la anim 1 (logo estatico) del sprite viejo; sigue en el recurso.
- Primer intento (descartado): cambiar la paleta en el golpe. Un cuadro de logo oscuro y rayado (paleta nueva sobre tiles viejos); por eso el reindexado y el cuadro de adelanto.
- Probado: rescomp compila intro.res sin errores, scenes.c compila, y la ROM de prueba (mis fuentes, build sin LTO) corrida en PicoDrive headless muestra: logo normal -> S (cuadros 78-82) -> E -> G -> A -> normal (98+), sin parpadeos en la transicion; revisado cuadro a cuadro en capturas. NO probado en consola ni con LTO; la velocidad (SEGA_WAVE_TICKS) y la posicion se ven bien en el emulador pero queda a tu criterio.

## 26/11 (94) - Logo de SGDK: hoja con el resplandor del logo de SEGA (todavia sin escena)
- Pedido de Gustavo: generar para res/images/title_scene/sgdk_logo.png una animacion como la del logo de SEGA (el movimiento interno de los pixeles de las letras), para ponerlo despues del logo animado de Konami y rehacer la escena de creditos.
- Analisis del logo de SEGA (res/sprites/logo_sega_14_5.png, 15 cuadros): el resplandor es una ROTACION DE PALETA. Cada franja diagonal recorre el ciclo de 6 colores azul oscuro (0,0,144) -> azul (0,0,216) -> negro (la raya) -> (0,72,216) -> (0,108,176) -> celeste (0,144,216), un paso por cuadro; el celeste destella a (0,180,216)/(0,219,255). El logo de Gustavo usa exactamente esos 6 colores y, igual que el de SEGA, las franjas vecinas estan a +-1 en el ciclo, asi que se le puede aplicar la misma rotacion.
- tools/gen_sgdk_logo_shine.py -> res/sprites/sgdk_logo_shine_gen.png (1440x32, 15 cuadros de 96x32 = 12x4 tiles; el dibujo queda en x 2..92, y 1..31 de la celda). Misma estructura que el SEGA: 0 silueta negra, 1 contorno gris, 2-3 relleno azul oscuro con la raya ya marcada, 4-14 el ciclo girando; el cuadro 14 coincide pixel por pixel con sgdk_logo.png (el script lo verifica). Esta indexado con la paleta del logo de SEGA (16 colores): misma PAL0 que la intro. Vista previa animada en out/sgdk_logo_shine_preview.gif (out/ no se versiona).
- NO se agrego a ningun .res (no hay escena que lo use): una linea para cuando se arme: `SPRITE sgdk_logo_shine_spr "sprites/sgdk_logo_shine_gen.png" 12 4 FAST 4` (rescomp la compila sin errores; ~12 KB de ROM). Velocidad y destello: CYCLE/GLINT al principio del script (con FAST 4 el ciclo completo dura 24 cuadros de pantalla; el SEGA tiene pausas y este no).
- Probado: el script corre y verifica el cuadro final; rescomp compila la hoja; revise los 15 cuadros en una hoja de contactos. NO probado en emulador (no hay escena todavia) ni en consola.

## 26/11 (95) - Fabrica (Mega Mode): Bebop y Rocksteady salen de la drill capsule como sub-jefes
- Pedido de Gustavo: en la fabrica, en Mega Mode, reemplazar los robots voladores de la capsula por Bebop y Rocksteady, que funcionen como sub-jefes del nivel.
- Mega Mode = dificultad != DIFICULTAD_ARCADE (se lee en levelInit71). En Arcade NO cambia nada: la capsula sigue soltando CAP_BEES abejas.
- src/factory_fx.c/.h: la capsula arranca con 0 abejas y termina sola (CAP_DONE) apenas se abre la puerta; nuevo ffxCapsuleOpened() (la puerta ya se abrio). Con abejas el comportamiento es el de siempre.
- src/level7_1.c (bloque sb71*): maquina SB_OFF -> SB_WAIT (espera la puerta) -> SB_FIGHT -> SB_DONE. Bebop sale saltando de la capsula (misma entrada que el techo del auto del garage 4-1: startOnCar), 70 cuadros despues sale Rocksteady por la puerta. Ambos con los mismos hooks del garage (bebopHits/rockHits, carga doble de a dos, bossVoStart, musica de jefe con bossMusicSetBosses(2), paleta "quemada" en PAL2). La arena se arma con la camara en el momento de abrirse la puerta. Vida por diffBossHp (40 en la prueba).
- Integracion con el motor: specialAlive71 y waveBusy71 cuentan el sub-jefe (camara clavada y la oleada de Rodney NO arranca hasta que mueren los dos). Al terminar: PAL3 vuelve a foot_soldier_white, PAL2 a enemySheetPalette() y se retoma la musica del nivel (stageResumeMusic).
- Carga doble: la primera a los 900 cuadros (en el garage son 1560, aca la pelea es mas corta), despues cada 2700.
- Proteccion contra cuelgues: Bebop espera VRAM libre (sprVramFits + SPR_getFreeVRAM) y, si no entra en 900 cuadros, se sigue SIN sub-jefes en vez de trabar el nivel. Rocksteady espera igual, sin limite (Bebop ya esta peleando).
- Probado en mi arnes sin cabeza (PicoDrive, build sin LTO, 1 jugador, bot): Mega Mode -> la capsula se abre, salen Bebop y Rocksteady con sus paletas, ambos corren su IA; con la vida de ambos en 1 (RAM) mueren, sb71St pasa a SB_DONE, siguen los Rodney, los soldados y Granitor. Arcade (forzado en el arnes) -> salen las abejas y no aparece ningun jefe. NO probado: en consola, con 2+ jugadores (margen de VRAM), el audio de la musica, ni el balance de dificultad real (la prueba usa hp 1).

## 26/11 (96) - Fabrica: Bebop sale por DELANTE de la capsula (y 6 px mas abajo)
- Reporte de Gustavo: al salir de la capsula Bebop aparece un instante "detras" de ella y no se siente que emerge.
- Causa real: en la entrada (BEBOP_FALL / ON_CAR / JUMP_DOWN) bebopRender le pone profundidad 1 (detras de TODO, para que no pase por delante de los marcos del HUD cuando cae desde arriba en el 2-1). La capsula tiene profundidad -CAP_BASE_Y, asi que lo tapaba: se veian solo los pies bajo la capsula.
- src/bebop.h: campo nuevo BebopArena.entryInFront (al final: las arenas del 2-1 y del garage, con inicializador posicional, quedan en 0 = igual que antes). src/bebop.c: si esta en 1, la entrada usa la profundidad por lane (-y). src/level7_1.c: entryInFront = TRUE y, como pidio Gustavo, Bebop aparece SB71_BEBOP_DROP = 6 px mas abajo que la puerta (carY = DOOR_Y + 6; Rocksteady no se mueve).
- Probado en mi arnes sin cabeza (Mega Mode, 1 jugador): en los cuadros de la salida Bebop ya se ve entero por delante de la capsula y salta al piso. El 2-1 y el garage no los corri: su arena no cambia (campo en 0), pero NO los probe. No probado en consola.

## 26/11 (97) - Version 0.6.2
- src/scenes.c: GAME_VERSION "0.6.1" -> "0.6.2" (el menu de titulo dice "VERSION 0.6.2 ...").
- Incluye desde la 0.6.1: sub-jefes Bebop y Rocksteady en la capsula de la fabrica (Mega Mode), Bebop muerto mas abajo, efecto ola del logo SEGA, hoja de brillo del logo SGDK (sin escena todavia) y demas cambios de los DEVLOG 68 a 96.
- Solo cambia una cadena de texto: no compile ni probe esta entrada.

## 26/11 (98) - Escena nueva despues del logo de Konami: "POWERED BY:" + logo animado de SGDK
- Pedido de Gustavo: una escena despues de la del logo de Konami, con la fuente del juego "POWERED BY:" y debajo el logo animado de SGDK.
- Orden de arranque ahora: SEGA -> KONAMI -> POWERED (nueva) -> SGDK (los creditos de texto de siempre) -> CREDITS. res/scenes.h: SCENE_POWERED entre SCENE_KONAMI y SCENE_SGDK (nada indexa tablas con SceneId: se busco), prototipo showPoweredByIntro(); src/main.c: el case; src/konami_logo.c: ahora devuelve SCENE_POWERED.
- res/intro.res: `SPRITE sgdk_logo_shine_spr "sprites/sgdk_logo_shine_gen.png" 12 4 FAST 0` (la hoja del DEVLOG 94; ~12 KB de ROM; los cuadros los pone el codigo).
- src/scenes.c, showPoweredByIntro() (antes de showSGDKIntro): fuente title_font en PAL0, logo en PAL1 con la paleta del propio sprite. "POWERED BY:" sale letra a letra (drawTextTypewriter, 3 cuadros por letra) en x=14,y=11 de tiles; el logo (96x32) en (112,120). Despues el logo recorre los 15 cuadros (silueta negra, contorno, relleno y resplandor; 4 cuadros de pantalla cada uno, ~1 s) y queda en el 14 (el logo tal cual) 3 s; fundido a negro. START corta en cualquier momento (la fuente se dibuja completa, el logo salta al cuadro final y el fundido dura 10 cuadros). Sin musica.
- Detalle: el texto mide 88 px y el logo 96 (dibujo de 90), asi que el centro del texto queda ~3 px a la izquierda del logo (11 columnas no se pueden centrar en 40).
- Probado en mi arnes sin cabeza (PicoDrive, build sin LTO) arrancando desde el boot: SEGA -> Konami -> la escena nueva (texto, logo, resplandor, fundido) -> los creditos de texto, que se ven bien; START a mitad del texto, durante el logo y durante la pausa corta la escena a los ~10 cuadros. Un primer intento tenia un bug (START durante la espera inicial del logo no cortaba la pausa de 3 s): corregido y reprobado. NO probado en consola, ni en PAL (el tiempo usa IS_PAL_SYSTEM), ni en el LITE.

## 26/11 (99) - Creditos de texto: equipo del port + agradecimientos especiales
- Pedido de Gustavo: cambiar el texto de la escena de creditos (showSGDKIntro, src/scenes.c) por el equipo del port y los agradecimientos; sin los ripeadores de sprites "por ahora".
- Nuevo texto (12 lineas, filas impares 1..25, la 15 vacia separa los bloques): MEGADRIVE PORT TEAM: / GUSTAVO VALENZUELA (SLASH BYTES) / LEAD DEVELOPER - GRAPHICS ADAPTATION / SANSENPAI35 / MUSIC / ROBSON RICARDO / COLOR MANAGEMENT - GRAPHIC ADAPTATION / SPECIAL THANKS TO: / RAY CASTELLO / CODE AND SCENE STRUCTURE HELP / STEPHANE DALLONGEVILLE / CREATOR OF SGDK (SEGA GENESIS DEV KIT). Cada x se calculo como (40 - largo) / 2.
- La lista de ripeadores (ENSCRIPTURE, NAPALM, MONFRIEZ, T0MISAURUS, SOMETHINGEVIL, EASTX, DEATHBRINGER) se saco de esta escena; sigue en el historial de git por si se la reincorpora.
- Ojo: el glifo "_" de la fuente esta en blanco, asi que el alias va como "SLASH BYTES" (con espacio). "managment" del pedido se escribio "MANAGEMENT". Si se quiere el guion bajo hay que dibujarlo en font_tmnt_arcade.png.
- Probado en mi arnes sin cabeza (PicoDrive, build sin LTO): captura de la escena completa, todas las lineas entran y se ven centradas. NO probado en consola.

## 27/11 (100) - Autopista: autos y motos con el arte nuevo (colores de la paleta de los foot soldiers)
- Pedido de Gustavo: reemplazar los autos y motos del nivel por los de res/images/lvl_5_freeway/carros e motos.png (los mismos dibujos con los colores pasados a la paleta de los foot soldiers; trae auto rojo, auto amarillo, moto normal, moto empinada "willie" y moto sola).
- tools/gen_level5_actors.py: la parte de autos y motos lee ahora "carros e motos.png" (la tira de paleta de arriba a la izquierda se ignora) y genera fw_car_l.png / fw_car_r.png (96x208: dos filas, anim 0 rojo y 1 AMARILLO; antes eran 3 con el azul), fw_moto.png (120x64) y fw_moto_alone-sheet.png (120x64: la moto sola, ahora generada de la misma hoja; misma X y pies abajo que la normal, asi al caer el soldier la moto no salta). Tambien deja fw_moto_wheelie.png (120x96).
- OJO del script: correrlo entero regenera otros PNG del nivel (fw_thrower, fw_tire, fw_missile, fw_bomb_boom, bg_freeway_far_p0); se restauraron de git, no cambian en este commit.
- res/level5_1.res: solo los comentarios (los SPRITE quedan iguales: 12x13 los autos, 15x8 la moto; rescomp calcula 2 anims en vez de 3).
- src/level5_1.c: la hoja no trae el auto AZUL (el de los martilleros, ola cam 1280). carStart lo arma con la hoja del ROJO y una paleta propia: los indices 10 y 11 (los dos rojos) pasan a azul (0000DA / 000091), copia de la paleta de la hoja en carPalBlue que sube a PAL3. carAnim[] = {0,0,1} traduce color -> fila de la hoja. Si se prefiere otro azul o un auto azul dibujado, se cambia ahi.
- La paleta sigue yendo a PAL3 desde fw_car_l.palette (el auto, las motos y la moto sola la comparten, como antes). La hoja es la paleta de los foot soldiers con los indices 1 y 3 intercambiados, asi que NO se pasaron a PAL2.
- fw_moto_wheelie (willie): en esta entrada todavia no estaba cableada; se usa desde la entrada 101 (como una animacion de fw_moto_ww).
- Probado en mi arnes sin cabeza (PicoDrive, sin LTO, 1 jugador, saltando a cada oleada): auto rojo (los morados saltan), amarillo + dos motos juntos, azul con los martilleros y las motos pasando y cayendo los soldiers; misma carga de VRAM que antes (los tamanos no cambian). Para la moto sola solo verifique la hoja (alineada con la normal); NO la vi en juego. El garabato de tiles de la moto al morir el soldier tambien sale con los assets viejos (no es de este cambio). NO probado en consola, ni con 2-4 jugadores.

## 27/11 (101) - Autopista: las motos de las oleadas de SOLO motos se empinan a mitad de camino
- Pedido de Gustavo: en la parte donde solo pasan motos (sin autos), que a mitad de carretera las motos se empinen (willie).
- Se aplica a las DOS oleadas de solo motos de waves51[] (res: SP_BIKES3W en la de cam 668 con la goma y el morado, SP_BIKES2W en la de cam 772). La oleada de auto + motos (SP_BIKES2, cam ~1000) NO se empina. Para dejarlo en una sola, volver B3W/B2W a B3/B2 en esa oleada.
- tools/gen_level5_actors.py genera res/images/lvl_5_freeway/fw_moto_ww.png (136x192): dos filas = dos animaciones de 136x96, 0 = moto normal (el dibujo a 13 px del borde izquierdo) y 1 = empinada (al borde). res/level5_1_far.res: `SPRITE fw_moto_ww ... 17 12 NONE 0 NONE SPRITE SLOW` (100 tiles, 8 sprites de VDP por moto; rescomp genera fw_moto_ww_opt.png). fw_moto_wheelie.png (el recorte suelto) queda sin usar.
- src/level5_1.c: SP_BIKES2W / SP_BIKES3W; bikesStart(n, camX, wheelie) usa fw_moto_ww en esas oleadas (si no, fw_moto de siempre). bikesWheelie(): cuando la moto que va primera llega a BIKE_WH_X (150 px, el centro de la moto en pantalla) TODAS las que llevan soldier pasan a la animacion 1 y siguen asi hasta salir. Se dibuja BIKE_WH_DX (-10) px a la izquierda y BIKE_WW_H (96) de alto, asi la normal queda donde estaba con fw_moto. Si le pegan a una empinada el soldier sale volando desde su lugar (RIDER_DX_WH 7) y la moto sigue sola con las ruedas abajo (fw_moto_alone), igual que antes.
- Dos cosas que descubri probando y que conviene recordar: (1) la primera idea era cambiar el sprite por otro (fw_moto_wheelie, 156 tiles pedidos): con la explosion de la goma a la vez las motos desaparecian ~35 cuadros: 3 empinadas de 12 sprites de VDP sumaban 83 > 80 (el tope de pantalla). Por eso ahora son 8 por moto (opt SPRITE) y no hay que pedir VRAM en medio del juego. (2) SGDK aplica el cambio de animacion diferido: s->frame sigue siendo el viejo hasta el SPR_update y los sprites que comparten tiles no suben nada; si se suben los tiles con s->frame se vuelven a subir los de la moto normal y se ven 6 cuadros de basura. Los tiles de la empinada se suben a mano (fw_moto_ww.animations[1]->frames[0]->tileset, DMA_QUEUE).
- Probado en mi arnes sin cabeza (PicoDrive, sin LTO, 1 jugador, saltando a la oleada): se ven las motos normales entrar, empinarse a mitad de pantalla y salir; con la goma explotando a la vez el cambio queda limpio; forzando un golpe cae el soldier y la moto queda sola; la oleada de auto + motos sigue con la moto normal. Queda 1 cuadro de basura cuando una explosion grande desfragmenta la VRAM justo en ese momento: pasa tambien con las motos normales (ya estaba). NO probado en consola real ni en tu emulador, ni con 2-4 jugadores; los ajustes finos (BIKE_WH_X, BIKE_WH_DX) son a ojo.

## 27/11 (102) - Cloaca: suena hydrant_water cuando los foot soldiers salen del agua
- Pedido de Gustavo: cuando los foot soldiers salen del agua en The Sewer tiene que sonar el SFX hydrant_water.wav.
- src/stage_level.c, spawnWaveEnemy (rama STAGE_IN_WATER, la que dibuja el salpicon; solo la usa el sewer, level3_1.c): junto al salpicon suena hydrant_water_sfx (el mismo que ya existia para el hidrante de 2-1: res/audio/6650/hydrant_water.wav, 11008 bytes, ~1,65 s) por CH2 con prioridad 10; si CH2 esta ocupado por algo mas fuerte (voces 15, explosiones 12) lo prueba por CH3, donde un golpe lo corta. Suena una vez por soldier que sale (los de una misma oleada salen en momentos distintos; si se solapan, el nuevo reinicia el sonido). No se agrego ningun recurso: el WAV ya estaba en res/audio.res.
- Solo compile src/stage_level.c con la toolchain cruzada del contenedor (sin errores); NO lo oi ni lo probe corriendo en el emulador ni en consola.

## 27/11 (103) - 1-1: la puerta que rompen los foot soldiers suena como una explosion
- Pedido de Gustavo: cuando los foot soldiers rompen las puertas para entrar al nivel en 1-1, que suene el mismo SFX que cuando explotan.
- src/scenes.c (nivel 1-1, 4b "Puertas como spawn points"): en el cuadro en que se dispara el spawn de la puerta (initEnemyDoorSpawn: el sprite de la puerta se suelta y arranca BREAK_DOOR) se llama sfxBoom(15), el mismo foot_soldier_explode de las explosiones (CH2 prio 12; si CH2 esta ocupado cae a CH3 prio 15). Una vez por puerta (son 3: cada una dispara una sola vez).
- No toca los ascensores de 1-1 (4c), que siguen con su sonido de ascensor.
- Solo compile src/scenes.c con la toolchain cruzada del contenedor (sin errores); NO lo oi ni lo probe en emulador ni en consola. Ojo: el sonido va junto con la desaparicion de la puerta, no con un cuadro concreto de la animacion del soldier.

## 27/11 (104) - Cloaca: chillido de las ratitas decorativas (little_mouse)
- Pedido de Gustavo: res/audio/little_mouse.wav (SFX nuevo) debe sonar cada cierto tiempo mientras estan las ratitas decorativas de The Sewer; adaptarlo a la convencion (6650 Hz, mono).
- Audio: llego MONO 16 bit 13300 Hz, 0,539 s, pico 7%. tools/gen_sfx_nov22.py (se agrego 'little_mouse' a NAMES; los otros 3 salen igual que antes): puntas recortadas, fade de 5 ms, pico 96,9%, pasa-bajos + resample a 6650 Hz, 16 bit mono -> res/audio/6650/little_mouse.wav (0,409 s, rms 17%). Como los demas, rescomp lo baja a 8 bit al armar la ROM (WAV XGM2 6650): probe esa conversion sola y da 2816 bytes. Los .wav estan en .gitignore: el original y el convertido quedan solo en tu carpeta.
- res/audio.res: `WAV little_mouse_sfx "audio/6650/little_mouse.wav" XGM2 6650`. En res/audio.h (se regenera al compilar y esta fuera de este commit) agregue a mano `extern const u8 little_mouse_sfx[2816];`.
- src/level3_1.c, swRatsUpdate: mientras haya al menos una ratita en pantalla suena el chillido: la primera vez ~0,5 s despues de que aparece y despues cada 2 a 4 s (120 + random 120 cuadros; SW_RAT_SQ_*). Sin ratas a la vista el contador se reinicia. CH2 con prioridad 4 (la mas baja): un golpe, voz o explosion lo corta, y si CH2 esta ocupado con algo mas fuerte no suena y reintenta a los 0,5 s. Son 3 ratas que cruzan al principio del nivel (camara 40, 170 y 320).
- Ojo: level3_1.c y audio.res tienen finales de linea CRLF (audio.res mezclado); se editaron conservandolos.
- Solo compile src/level3_1.c y converti el WAV con rescomp; NO lo oi ni lo probe corriendo (ni emulador ni consola). El volumen quedo al maximo de la convencion (pico 96,9%): si molesta, se baja con la ganancia del script.

## 27/11 (105) - Cloaca: mouser_landing cuando el Mouser de un hueco toca el piso
- Pedido de Gustavo: res/audio/mouser_landing.wav (SFX nuevo) debe sonar cada vez que los Mouser aterrizan en el suelo despues de salir de los huecos en The Sewer.
- Audio: llego MONO 16 bit 13300 Hz, 0,540 s, pico 18%. tools/gen_sfx_nov22.py ('mouser_landing' agregado a NAMES; mismo tratamiento de siempre): 6650 Hz mono, pico 96,9%, 0,345 s -> res/audio/6650/mouser_landing.wav. rescomp (probado solo con ese WAV): 2304 bytes. res/audio.res: `WAV mouser_landing_sfx "audio/6650/mouser_landing.wav" XGM2 6650`; en res/audio.h (regenerado al compilar, fuera del commit) el extern a mano. Los .wav estan en .gitignore.
- src/baxter.c: campo BaxterRat.landSfx; en RAT_FALL, cuando z llega a 0 (toca el piso) y landSfx esta puesto, suena mouser_landing_sfx una sola vez (ratLandSfx: CH2 prio 9; si CH2 esta ocupado con algo mas fuerte prueba por CH3). baxterRatSpawnAt (src/baxter.h) recibe un parametro nuevo `bool landSfx`: level3_1.c (los huecos del sewer) pasa TRUE; level7_1.c (los huecos de la fabrica, mismos Mousers) pasa FALSE. Las ratas de la nave de Baxter (ratSpawnFromShip) y el salto del jefe Mouser (baxterRatSpawnLeap) quedan en 0: no suenan. Si se lo quiere tambien en la fabrica, cambiar ese FALSE a TRUE.
- baxter.c, baxter.h y level3_1.c tienen finales de linea CRLF: se editaron conservandolos.
- Solo compile baxter.c, level3_1.c y level7_1.c con la toolchain cruzada del contenedor (sin errores) y converti el WAV con rescomp; NO lo oi ni lo probe corriendo (ni emulador ni consola). Pico 96,9% como todos: si resulta fuerte, bajar la ganancia en el script.

## 27/11 (106) - Cloaca: hydrant_water al salir el misil del agua; explosion de soldier cuando la reja toca el piso
- Pedido de Gustavo: (a) cuando el misil sale del agua en The Sewer debe sonar el mismo SFX que cuando salen los foot soldiers (hydrant_water); (b) cada vez que la reja sube y baja y golpea el piso debe sonar el SFX de cuando explota un soldier.
- src/level3_1.c, swFire: al crear el misil (arranca a emerger) suena hydrant_water_sfx (CH2 prio 10; si CH2 esta ocupado con algo de mas prioridad, CH3 prio 10; es la misma regla de spawnWaveEnemy en stage_level.c).
- src/level3_1.c, swPoleUpdate: en el aterrizaje de los postes (una vez por ciclo, cuando pasan a POLE_DOWN) ahora suena sfxBoom(SW_POLE_SFX_PRIO) (foot_soldier_explode: CH2 prio 12; fallback CH3 prio 15). REEMPLAZA a iron_ball_sfx, que sonaba ahi antes; si se quiere sumar los dos hay que volver a agregar la linea de iron_ball_sfx. Actualizado el comentario de cabecera.
- No hubo que tocar res/ ni tools/: los dos sonidos ya estaban en el juego.
- level3_1.c es CRLF: editado en binario conservandolos (diff de 6 lineas).
- Solo compile level3_1.c con la toolchain cruzada del contenedor (sin errores); NO lo oi ni lo probe corriendo (ni emulador ni consola).

## 27/11 (107) - Cloaca: SFX provisorio wall_crack (3 "tic") cuando la pared se raja antes de salir los Mouser
- Pedido de Gustavo: generar un SFX para cuando los Mouser rompen la pared antes de salir, porque no encuentra el real; corto, dos o tres "tic tic". Es PROVISORIO hasta que aparezca el verdadero.
- tools/gen_wall_crack.py (nuevo): sintetiza res/audio/wall_crack.wav (MONO 16 bit 13300 Hz, 0,40 s): 3 chasquidos secos (ruido pasa-banda 0,9-3,2 kHz con caida de 5-7 ms + un "toc" de seno que baja de tono), a los 0, 95 y 195 ms; el ultimo mas fuerte y con unas piedritas de escombro. El espaciado calza con SW_CRACK_T (6 cuadros por paso de la rajadura).
- tools/gen_sfx_nov22.py: 'wall_crack' agregado a NAMES -> res/audio/6650/wall_crack.wav (6650 Hz mono, pico 96,9%, 0,285 s, 3784 bytes). res/audio.res: linea wall_crack_sfx (CRLF conservados).
- src/level3_1.c, swHoleStart: al empezar a rajarse la pared (PATCH_CLOSED -> PATCH_CRACKING) suena wall_crack_sfx (CH2 prio 10; fallback CH3 prio 10). REEMPLAZA a la explosion generica sfxBoom(10) que sonaba ahi desde 1e2c2c8; si se quiere volver, es esa linea. Suena una sola vez por hueco (cada hueco se usa una vez).
- Para cambiarlo por el SFX real: pisar res/audio/wall_crack.wav (MONO 16 bit) y correr python3 tools/gen_sfx_nov22.py.
- Solo compile level3_1.c con la toolchain cruzada del contenedor (sin errores; el tamano 2048 de wall_crack_sfx en audio.h del contenedor lo deduje del redondeo a 256 que se vio con mouser_landing, NO corri rescomp sobre este WAV). NO lo oi ni lo probe corriendo (ni emulador ni consola): el sonido se juzgo solo por su envolvente (3 picos a ~0, 95 y 195 ms).

## 27/11 (108) - Cutscene del Technodrome: voz "There it is" (there_is.wav) de Leo
- Pedido de Gustavo: res/audio/there_is.wav (voice over nuevo) debe sonar durante la cutscene previa al Technodrome.
- Audio: llego MONO 16 bit 20000 Hz, 0,716 s, pico 63%, rms(voz) 20%. tools/gen_there_is.py (nuevo, copia de gen_shell_shock.py: mismo tratamiento que los demas VO): puntas recortadas (10 ms antes / 20 ms despues), 6650 Hz, rms ~21% sobre la voz con rodilla tanh desde el 60% hasta pico 78%, fade de 5 ms -> res/audio/6650/there_is.wav (0,604 s, 4.014 B; 4.096 en ROM por el redondeo a 256). res/audio.res: linea there_is_vo (CRLF conservados). El original queda intacto.
- src/cut_scenes.c, showCutTechnodrome: la voz suena (CH2, SPL_VO_PRIO 15, como los otros VO de cutscene) en el mismo cuadro en que aparece el globo de Leo (a los TCH_BUBBLE_SECS = 2 s); el globo dice "There it is". Si juega alguien sin Leo no hay globo y tampoco voz (se decidio asi porque la linea es de Leo; si se quiere que suene siempre, hay que sacarla del if (bubble...)). La musica de la cutscene (BGM15) no usa PCM, asi que no pelea el canal.
- Solo compile cut_scenes.c con la toolchain cruzada del contenedor (sin errores; el tamano 4096 de there_is_vo en el audio.h del contenedor lo deduje del redondeo a 256, NO corri rescomp sobre este WAV). NO lo oi ni lo probe corriendo (ni emulador ni consola): no se si la voz entra bien con el tiempo del globo ni como suena sobre la musica.

## 27/11 (109) - Granitor: SFX flame_thrower, varias veces seguidas durante el lanzallamas
- Pedido de Gustavo: res/audio/flame_thrower.wav debe sonar varias veces, una detras de otra, mientras Granitor usa su lanzallamas.
- Audio: llego MONO 16 bit 13300 Hz, 1,307 s, pico 12% (rms 3,5%): la misma situacion que la tanda del 22/11. tools/gen_sfx_nov22.py: 'flame_thrower' en NAMES (puntas recortadas, fade de 5 ms, 6650 Hz) -> res/audio/6650/flame_thrower.wav, 0,934 s, 6.217 B (6.400 en ROM). Nuevo dict PEAK_OF: este se normaliza a pico 60% y no a 96,9% porque es ruido con mucho cuerpo (rms 20,9% con pico 60%; a 96,9% seria ~33%) y suena 3 veces sobre la musica. Los otros cinco salen igual que antes. res/audio.res: linea flame_thrower_sfx (CRLF conservados).
- src/granitor.c, case GRAN_FIRE: la llama nace cada GRAN_FIRE_EVERY = 4 frames; ahora cada 3ra llama (GRAN_FIRE_SFX_EVERY = 3, o sea cada 12 frames) suena flame_thrower_sfx: en los frames 1, 13 y 25 de la rafaga (dura 36). Cada pasada CORTA a la anterior (misma prioridad), asi se oyen una detras de otra; la ultima termina de sonar durante el brazo abajo (16 frames) de despues. CH2 prio 8 (las explosiones, prio 12, y las voces, 15, la pisan); si CH2 esta ocupado, CH3 prio 8.
- Para mas o menos repeticiones: GRAN_FIRE_SFX_EVERY (1 = cada llama, 2 = 5 veces, 3 = 3 veces).
- Solo compile granitor.c con la toolchain cruzada del contenedor (sin errores; el tamano 6400 en el audio.h del contenedor lo deduje del redondeo a 256, NO corri rescomp sobre este WAV). NO lo oi ni lo probe corriendo (ni emulador ni consola): no se si el corte entre repeticiones suena bien (cada pasada se corta a los 0,2 s, cuando el sonido todavia esta fuerte) ni como queda sobre la musica.

## 27/11 (110) - boss_hit_v2 en todos los jefes; Granitor: grito de muerte (boss_scream_bebop) antes de las explosiones
- Pedido de Gustavo: (a) al morir Granitor debe sonar el voice over boss_scream_bebop antes de la explosion; (b) al recibir golpes (aereos y del suelo) debe sonar boss_hit_v2.wav, y ese mismo sonido en los golpes a Rocksteady, Bebop, Tora, Shogun, Granitor, Traag, Krang y Shredder, reemplazando los que sonaban.
- Audio: boss_hit_v2.wav llego MONO 16 bit 13300 Hz, 0,438 s, pico 14%. tools/gen_sfx_nov22.py ('boss_hit_v2' en NAMES, tratamiento de siempre) -> res/audio/6650/boss_hit_v2.wav: 0,307 s, pico 96,9%, rms 18,3%, 4.084 B (4.096 en ROM). res/audio.res: boss_hit_v2_sfx (CRLF conservados). boss_hit (el viejo) NO se borra: lo siguen usando los usos de abajo.
- Reemplazo (boss_hit / hit_turtles / mouser_hit_sfx -> boss_hit_v2_sfx, CH3 prio 15): Rocksteady (scenes.c, 4-1 level4_1.c, 7-1 level7_1.c), Bebop (level2_1.c, level4_1.c, level7_1.c), tora.c (2 sitios), shogun.c (4: golpe, la cabeza que se separa, la que se re-pega, el golpe de muerte), traag.c, krang.c y shredder_boss.c.
- DOS CASOS donde el sonido "de jefe" casi no se oia: el primer sonido del golpe iba con prio 15 y el segundo (boss_hit, prio 12, en el mismo canal CH3) lo rechazaba el driver mientras el primero sonaba. En Granitor y Traag el primero era mouser_hit_sfx (el de los robots del latigo, pedido del 22/10), en Krang y Shredder hit_turtles. Ahora el primero ES boss_hit_v2 y se quitaron los boss_hit prio 12 de Granitor, Traag y Shredder (no sonaban). En Krang el electric_shock prio 12 de despues sigue igual (pisado casi siempre, como antes).
- Granitor: los golpes aereos y los del suelo pasan por la misma funcion (granitorPlayerHits) y suenan igual. Al matarlo (granKill) suena boss_scream_bebop_vo por CH2 prio 15 y la cadena de explosiones arranca GRAN_DEATH_SCREAM_DELAY = 36 frames (0,6 s, granitor.h) despues, asi el grito se oye primero; las explosiones (CH2 prio 12) no lo cortan: caen a CH3. El grito dura 2,56 s y se solapa con ellas. Con la pila final (sfxBoom a los ~94 frames) pasa lo mismo.
- NO cambie (siguen con boss_hit viejo): baxter_fly.c (Baxter volando; el comentario dice "el de Bebop/Rocksteady"), el choque Bebop/Rocksteady en level4_1.c y level7_1.c, el golpe de la escama en level4_1.c (bxc) y el humo de fin de la nieve en level_snow.c. Cambiarlos es una linea cada uno.
- Solo compile los 10 .c tocados (granitor, shogun, tora, traag, krang, shredder_boss, level7_1, level4_1, level2_1, scenes) con la toolchain cruzada del contenedor (sin errores; el tamano 2048 de boss_hit_v2_sfx en el audio.h del contenedor lo deduje del redondeo a 256, NO corri rescomp sobre este WAV). NO lo oi ni lo probe corriendo (ni emulador ni consola): no se como suena el golpe nuevo ni si 0,6 s entre el grito y la primera explosion es lo que se busca.

## 27/11 (111) - Version 0.6.3
- src/scenes.c: GAME_VERSION "0.6.2" -> "0.6.3" (el menu de titulo dice "VERSION 0.6.3 ...").
- Incluye desde la 0.6.2 los DEVLOG 98 a 110, entre ellos: motos que se empinan en 5-1, hydrant_water al salir los foot soldiers del agua y los misiles en la cloaca, explosion al romper las puertas del 1-1, chillido de las ratitas decorativas, mouser_landing, reja de la cloaca con explosion al caer, wall_crack provisorio, voz there_is en la cutscene del Technodrome, flame_thrower de Granitor, boss_hit_v2 en los 8 jefes y el grito de muerte de Granitor.
- Solo cambia una cadena de texto: no compile ni probe esta entrada.

## 27/11 (112) - La ROM no cerraba: check_mapper (NEAR > 3 MB) y check_edition (> 5 MB); SFX nuevos recortados + 3 sprites a FAR
- Sintoma (Gustavo): "no esta terminando de compilar" (build_rom_ssf.bat). El enlazado terminaba (out/rom.bin de 5248 KB) pero fallaban los dos chequeos posteriores, que corri a mano sobre ese rom.bin: check_mapper.py -> "NEAR hasta 0x303D74 = 3087,4 KB (limite 3 MB: quedan -15,4 KB)" y ERROR porque la ROM pasa de 4 MB; check_edition.py -> la FULL usa 5127,9 KB (ultimo byte util 5.250.949) y "FULL pasa de 5 MB: no se puede rellenar" (FULL_PAD_SIZE = 5 MB = 5.242.880 B; hay que bajar >= 8.069 B).
- Causa: los SFX/VO nuevos de hoy (DEVLOG 104 a 110) entran en NEAR (audio.res) y dejaron las dos cuentas pasadas.
- Pedido de Gustavo: achicar SOLO los SFX nuevos y mover sprites a FAR (no tocar voice overs viejos).
- Recorte (tools/gen_sfx_nov22.py, dict CUT_OF; largos multiplos de 256 porque rescomp redondea cada WAV de XGM2 a 256 B; ROM antes -> despues): flame_thrower 6.400 -> 1.792 (0,934 s -> 0,269 s; pico 60% -> 42% porque al sacar la cola el rms subia a 31%), little_mouse 2.816 -> 1.024 (0,154 s), mouser_landing 2.304 -> 1.024 (0,154 s), wall_crack 2.048 -> 1.536 (0,231 s), boss_hit_v2 2.048 -> 1.536 (0,231 s). tools/gen_there_is.py: there_is 4.096 -> 3.840 (corta ~26 ms de cola casi muda; fade 15 ms). Total 8.960 B menos en ROM y en NEAR. El script avisa el nivel al que corta cada uno (flame 96% con fade de 45 ms: es una rafaga de 0,27 s; las repeticiones de granitor.c ya se cortaban a 0,2 s). Efecto audible esperado: el chorro del lanzallamas y el golpe de jefe son mas cortos; el chillido de las ratitas y el aterrizaje del Mouser pierden la cola.
- FAR (como la autopista, DEVLOG 0.5.5): iron_ball (res/level1.res -> NUEVO res/level1_far.res; scenes.c incluye level1_far.h), snow_trator_r (res/level_snow.res -> res/level_snow_far.res; level_snow.c ya incluia level_snow_far.h) y factory_bee (res/level7_1.res -> res/level7_1_far.res; factory_fx.c incluye level7_1_far.h). Los tres solo los carga SPR_addSprite y no se usan sus .palette ni tilesets sueltos (robot_whip, sparks e intro_turtles NO se pueden mover: usan .palette o carga manual). Los comentarios de las lineas viejas quedaron en su .res. rescomp (el de C:\SGDK) lee bien las tres lineas: 13,2 KB juntas (12.298 B de datos + metadatos), que pasan de NEAR a FAR.
- Cuentas estimadas (NO corri el build completo): NEAR 3087,4 KB - 13,2 (FAR) - 8,75 (audio) = ~3065 KB, queda ~6,5 KB bajo los 3072 KB. Total: 5.250.949 - 8.960 = 5.241.989 B contra 5.242.880 de limite: margen de solo ~890 B (mover a FAR no baja el total). Cualquier cosa nueva que sume ROM vuelve a pasarlo: el proximo paso seria recortar mas audio o subir FULL_PAD_SIZE / revisar que acepta el cartucho.
- Solo compile scenes.c y factory_fx.c con la toolchain cruzada del contenedor (sin errores) y probe las tres lineas con rescomp; NO corri el build de SGDK (ni check_mapper / check_edition sobre la ROM nueva), NO oi los sonidos ni probe los sprites FAR corriendo (iron_ball sale en el 1-1, snow_trator_r en la nieve y factory_bee en la fabrica: conviene mirar esos tres).

## 27/11 (113) - Cartel "COWABUNGA!" del 2-1 demasiado arriba; Sewer: la pizza sin globo "Pizza time!" ni voz
- Pedido de Gustavo: "El cartel de Cowabunga cuando se le gana a Bebop aparece demasiado arriba del escenario" y "en The Sewer cuando aparece la caja de pizza no suena ni aparece el globo 'Pizza time!' ni suena el voice over".
- COWABUNGA (res/player.c, res/player.h, src/level2_1.c): el globo se ubicaba con `p->y - p->jumpZ - stageCamY - ...`. En el 2-1 stageCamY vale 0 porque el nivel tiene su propia camara vertical (cameraY) y p->y es Y de MUNDO, asi que el globo salia en coordenadas de mundo (casi fuera de pantalla por arriba). Nuevo `playerCheerCamY` (extern en player.h, se pone a 0 en playerCheerReset); level2_1.c lo iguala a cameraY en cada cuadro de la salida (`if (outro) playerCheerCamY = cameraY;`) y cheerBubPlace lo resta. En el resto de los niveles queda en 0: no cambia nada.
- PIZZA DEL SEWER (src/level3_1.c, src/enemy.c, src/enemy.h). La voz estaba DENTRO del "si hay VRAM para el globo" (`sprVramFits(pizza_time_bubble.maxNumTile)`, 32 tiles), y el globo solo se intentaba en `camX >= SW_PZ_X - 240` (596). Dos causas posibles, NO reproducidas en emulador:
  1. El sewer tiene la VRAM de sprites justa (oleadas de enemigos vivos cerca de la pizza): si no entran 32 tiles, ni globo ni voz, porque iban atados.
  2. Las oleadas traban la camara en x=576 (<596): mientras dura la pelea el globo ni se intentaba.
  Cambios: (a) la voz suena en cuanto la camara llega al disparador, sin depender del globo (se reintenta hasta que bossVoPizzaBusy() confirma que arranco; swPzVo); (b) disparador 240 -> 264 (camX 572; el globo ocupa sx-56..sx+8 y entra entero en los 320 px); (c) si el globo no entra, `sprVramReserve` (NUEVA en enemy.c/h, 0 por defecto = sin efecto en los demas niveles) aparta 32 tiles de margen para todos los demas sprVramFits durante SW_PZ_RESERVE_T = 90 cuadros (los spawns esperan) y despues se sigue intentando sin reserva para no trabar la oleada; la reserva se limpia al crear el globo, al recoger la pizza, al alejarse, en swPizzaRelease y en swInit.
- Verificacion: compile res/player.c, src/level2_1.c, src/level3_1.c y src/enemy.c con la toolchain cruzada del contenedor (sin errores). Intente reproducirlo en el emulador headless (PicoDrive) pero no pude llegar a la pizza (la camara queda trabada en las oleadas y el jugador automatico no las despeja); NO hay prueba corriendo ni del cartel ni de la pizza, no linkee una ROM completa y no oi la voz. Si el globo sigue sin salir, la causa real es otra (hay que mirar con el emulador de Gustavo si la caja aparece antes del x=572 de camara).

## 27/11 (114) - Nuevo enemigo del Dojo: ESCORPION (4 en total, de a 2) + se saca a SLASH (arte y truco) para ganar ROM
- Pedido de Gustavo: sumar el spritesheet ESCORPIAO.png al nivel Dojo: 2 cuadros caminando, 1 golpeado (retrocede lo suficiente para quedar fuera del alcance del siguiente golpe: no se encadenan), 1 disparando con la cola (con la balita a la derecha), 3 cuadros del latigazo (tira volando a la tortuga). Entran dos por la derecha despues del 2do tigre / los foot soldiers, la pantalla se traba hasta matarlos, cada muerte repone otro, 4 en total. SFX de golpe = el de Baxter en la nave (boss_hit). SFX del disparo a eleccion.
- Arte: tools/gen_dojo_scorpion.py recorta la hoja (res/images/lvl_dojo/ESCORPIAO.png) a res/images/lvl_dojo/dojo_scorpion.png (celdas de 176x112, ancla de pies fija, una fila por animacion: 0 camina, 1 golpeado, 2 dispara, 3 latigazo) y dojo_scbullet.png (la bala). res/level_dojo.res: PALETTE pal_scorpion (NEAR). res/level_dojo_far.res: SPRITE dojo_scorpion (22x14 tiles) y dojo_scbullet (4x1), ambos FAR (solo se usan con SPR_addSprite).
- Codigo: src/dojo_scorpion.c/.h (actor propio, como el tigre: dojo_props.c lo inicia/actualiza/libera). Maquina de estados ENTER/WALK/WHIP/SHOOT/KNOCK/DYING, 2 vivos a la vez (carriles +-), 4 muertes en total, HP 4 golpes (2 con ataque especial), retroceso largo al ser golpeado e invulnerable un rato para que no se encadenen. Latigazo = playerHitBarsFly (tira volando). Disparo = bala por el carril (playerHitProjectile). Golpe: boss_hit. Disparo: flame_thrower_sfx (ya estaba en ROM, sin ROM extra). src/level_dojo.c: SP_SCORP + oleada en x=1800 (SCORP_WAVE_X, trabada en 1780) tras la ultima oleada de foot soldiers (STOP_WAVE 1659); trabada hasta que mueren los 4 (specialAlive).
- Bug encontrado en la prueba del emulador: con campos u8 contiguos el compilador junto dos escrituras de byte en una de palabra en direccion IMPAR (move.w #1,1(a0,d0.l)), pisando st/anim/look (en un 68000 real seria address error). Los campos de Scorp y ScBullet pasaron a 16 bits.
- SLASH (pedido de Gustavo: "prescindir del arte de Slash y desactivar su truco"): se saco SPRITE slash_player de res/chars.res (y su extern en res/chars.h; el PNG queda en res/sprites/players/, sin usar; medido con rescomp: 14.188 B de ROM). res/player.c: initPlayer ya no tiene el caso PLAYER_CHAR_SLASH y playerSheetPalette no usa su paleta. src/scenes.c: A B A C A B B ya no arma a Slash (slashMode queda siempre FALSE); la secuencia sigue habilitando las pistas extra del sound test y suena cowabunga_vo. El resto del codigo de Slash (isSlash, slashStep) queda inerte.
- ROM: el escorpion pesa unos 16-17 KB y Slash ahorraba 14,2 KB: casi se compensan. El margen de check_edition (5.242.880 B) ya era de ~1 KB tras la 112 y NO corri el build: hay que verificar con build_rom_ssf.bat (check_mapper / check_edition). Si no entra, hay que recortar algo mas.
- Verificacion: compile con la toolchain cruzada (sin errores) dojo_scorpion.c, dojo_props.c, level_dojo.c, scenes.c y player.c, y corri en un emulador headless (PicoDrive, ROM de prueba sin LTO con una oleada de prueba en x=120): vi entrar, caminar, latigazo, disparo, retroceso al ser golpeado, muerte con reposicion hasta 4 y la camara destrabada, y las capturas muestran el arte con su paleta. NO oi ningun sonido, NO probe la oleada real (x=1800), NO probe el build completo ni en tu consola.

## 27/11 (115) - Analisis de arte/SFX sin uso (para ganar ROM) + 2 sprites sin uso fuera del ROM
- Punto de restauracion: tag git `pre-limpieza-assets` (= commit 054ea49, antes de tocar nada). Volver: `git checkout pre-limpieza-assets -- <archivo>` o `git revert <commit>`.
- Metodo: 494 recursos de res/*.res (273 SPRITE, 74 WAV, 45 IMAGE, 29 XGM2, 29 BIN, 27 TILESET, 17 PALETTE). Para cada uno conte las referencias por nombre en src/*.c, res/*.c y headers a mano (sin comentarios ni los externs de los .h que genera rescomp), y los pesos salen de los simbolos *_size de los objetos de rescomp (out/res/*.o, algunos viejos).
- RESULTADO: solo 2 recursos no los usa NADIE: cut_leo (1.054 B) y traag_explosao (1.324 B). Comentados en res/cutscenes.res y res/traag_res.res (no borrados: se recupera descomentando la linea). Ahorro ~2,4 KB de ROM. Tambien saque sus externs de res/cutscenes.h y res/traag_res.h (rescomp los regenera).
- Todo lo demas SI tiene referencia: los 9 tipos de enemigo se spawnean en algun nivel (los *_mega son el modo MEGA), los 103 recursos de audio (74 WAV + 29 XGM2) tienen un punto de reproduccion (algunos solo en el sound test: music_scene_clear2, 1,8 KB), y las 32 animaciones de PlayerAnim se usan.
- Sin duplicados: ningun PNG/WAV/BIN esta repetido byte a byte ni en audio decodificado entre recursos.
- Los WAV son todos 6650 Hz salvo intro_vo_tmnt/heroes/power (13300 Hz, ~51 KB): bajarlos a 6650 ahorraria ~25 KB pero empeora la voz de la intro (NO hecho: Gustavo pidio no tocar los VO viejos).
- IMAGE (588 KB) y TILESET (242 KB) van todos sin comprimir (NONE) a proposito (DEVLOG 4503-4513, 4931, 5307, 5845: heap de VDP_loadTileSet, ventana del mapper LZ4W y DMA de FAR). NO se toco.
- Archivos de res/ que ningun .res lista (no cuestan ROM): 1.335 archivos / 27,5 MB (previews y hojas del rip arcade, WAV originales a 48k, secuencias del garage). 898 (14 MB) ni los nombra un script o fuente; de esos, 565 NO estan en git (borrarlos seria irreversible). NO se borro ninguno.
- Cuentas de ROM (estimadas, sin build): escorpion +16,6 KB (11,2 KB de arte + ~5 KB de codigo), Slash -14,2 KB, cut_leo/traag_explosao -2,4 KB: neto ~0. El margen que quedaba tras la 112 era ~0,9 KB: sigue al limite; hace falta correr build_rom_ssf.bat para saberlo.

## 27/11 (116) - Voces de la intro (intro_vo_tmnt / heroes / power) de 13300 Hz a 6650 Hz (-25 KB de ROM)
- Pedido de Gustavo: pasar las voces de la intro a 6650 Hz.
- Backup de los de 13300 Hz: res/audio/originales_pre6650/intro_voice_13300/{tmnt,heroes,power}.wav (los *.wav estan en .gitignore: el respaldo esta SOLO en disco, no en git). Tambien se regeneran con `python3 tools/gen_intro_voice.py 13300`.
- `python3 tools/gen_intro_voice.py 6650` (mismo script, mismo tempo/normalizacion, resample kaiser): res/audio/intro_voice/ queda en 6650 Hz 8 bit mono: tmnt 13.824 B (2,079 s), heroes 7.936 B (1,193 s), power 3.584 B (0,539 s). Misma duracion que antes, mitad de bytes.
- res/audio.res: las 3 lineas WAV pasan a `XGM2 6650`. src/intro_arcade.c: el XGM2_playPCMEx de introVo[] pasa halfRate de FALSE a TRUE (sin eso sonarian al doble de velocidad). Los tiempos de disparo (ms desde que arranca la musica) no cambian.
- ROM: 50.688 B -> 25.344 B = -25.344 B (rescomp, medido regenerando las 3 lineas).
- Calidad: a 6650 Hz el ancho de banda es ~3,3 kHz (antes ~6,6 kHz): la voz se entiende pero queda mas apagada ("sibilantes" perdidas). NO la oi.
- Verificacion: gcc -fsyntax-only de intro_arcade.c sin errores y rescomp de las 3 lineas. NO compile el juego completo, no probe la intro en emulador ni en consola.

## 27/11 (117) - Escorpion: camina mas rapido y el SFX de golpe es el de los robots del latigo
- Pedido de Gustavo: "Los escorpiones deben moverse un poco mas rapido cuando caminan. El SFX que debe sonar al golpearlos esta mal... Debe ser el mismo que el que suena cuando golpeas a los robots del latigo."
- SFX (src/dojo_scorpion.c): robot.c (robotDamage) toca `baxter_hit_sfx` (CH3, prio 15, halfRate), no `boss_hit`. Mi lectura anterior ("el de Baxter en su nave") fue mal: use `boss_hit` por error. Ahora el escorpion toca `baxter_hit_sfx` con los mismos parametros que robot.c. Sin ROM extra.
- Velocidad (src/dojo_scorpion.h): SC_WALK_Q 3 -> 4 (0,75 -> 1 px por cuadro, +33%) y SC_WALK_TICKS 9 -> 7 (la caminata de patas acompana). Medido en el emulador de prueba: 24 px en 24 cuadros. Si queda corto/largo, es solo SC_WALK_Q (5 = 1,25 px/cuadro).
- Verificacion: gcc -fsyntax-only sin errores y de nuevo la prueba en PicoDrive headless (ROM de prueba sin LTO, oleada en x=120): mismo flujo, 4 muertes y camara libre. NO oi el sonido ni probe en consola; no corri el build completo.

## 27/11 (118) - Version 0.6.4
- src/scenes.c: GAME_VERSION "0.6.3" -> "0.6.4".
- Incluye desde la 0.6.3: DEVLOG 112 a 117 (ROM al limite con los chequeos, Cowabunga del 2-1 y pizza del Sewer, nuevo enemigo Escorpion en el Dojo, Slash fuera, cut_leo/traag_explosao fuera, voces de la intro a 6650 Hz, ajustes del escorpion).
- Solo cambia una cadena de texto: no compile ni probe esta entrada.

## 27/11 (119) - Escorpion: al morir muestra la EXPLOSION GRANDE
- Pedido de Gustavo: "Cuando se derrota a los Escorpiones tiene que mostrarse la explosion grande". La grande del juego es la de Granitor (8 cuadros x 4 cuartos de 64x64), que ya usa el Shogun (dojo_boom_big) con la paleta del Shogun.
- Problema: esa paleta no sirve aca. El escorpion tiene su paleta en PAL3 (pal_scorpion) y siempre hay otro escorpion vivo mientras muere uno: cambiar PAL3 le recoloraria el otro. Solucion: tools/gen_dojo_scboom.py recolorea la explosion de Granitor (granitor_boom_gen.png) a los colores de pal_scorpion (blanco->crema idx 4, amarillo->ambar idx 7, naranja->rojo vivo idx 10, rojo->rojo oscuro idx 11) -> res/images/lvl_dojo/dojo_scboom.png; res/level_dojo_far.res: `SPRITE dojo_scboom ... 8 8 FAST 0` (FAR, como dojo_boom_big).
- src/dojo_scorpion.c: al morir (hp<=0) arranca boomStart(): 4 cuartos (2 maestros + 2 espejos, o 1 maestro + 3 espejos si no hay VRAM para dos; sin VRAM para ninguno, la muerte vuelve al parpadeo con llamas de antes), centrada 30 px sobre sus pies, 8 cuadros x 4 ticks (~0,5 s), al frente (SPR_MIN_DEPTH+1). El escorpion se esconde a los 10 cuadros (la explosion ya lo tapa) y la baja cuenta (killed++) cuando termina la explosion (34 cuadros), asi la camara no se libera antes. sprDefragLock = 1 mientras dura (los espejos apuntan a los tiles del maestro); se suelta al terminar la ultima explosion o en dojoScorpionRelease. Mantiene sfxBoom(12) de siempre; NO agregue temblor de pantalla (stageShake) porque no lo pediste.
- ROM: +7.832 B del sprite (rescomp) + ~1 KB de codigo = ~8,8 KB. Con los -25 KB de las voces de la intro (DEVLOG 116) el neto sigue a favor, pero hay que confirmar con build_rom_ssf.bat.
- Verificacion: gcc -fsyntax-only sin errores/warnings; en el emulador de prueba (PicoDrive headless, oleada en x=120) saque capturas cada 5 cuadros: la explosion crece (naranja), llega al pico crema, y se deshace en un anillo rojo; mueren los 4 y la camara se libera. NO oi nada, NO probe con la oleada real ni en consola, NO corri el build completo.

## 27/11 (120) - Intro SEGA: Rocksteady usa el sprite del juego (rocksteady_boss) y se saca rocksteady_spr (-6,7 KB)
- Pedido de Gustavo: reemplazar el Rocksteady que corre y choca con el logo de SEGA por la animacion del sprite que ya se usa en el juego, para poder eliminar ese sprite.
- res/intro.res: `SPRITE rocksteady_spr` (88x88, 352x264, paleta propia) comentado/QUITADO del ROM: 6.712 B (rescomp). El PNG (res/sprites/rocksteady_sprite.png) queda en disco, sin usar.
- src/scenes.c (showSegaIntro): ahora usa `rocksteady_boss` (level2_far.res, FAR, celda de 104x104). Corre con la fila de EMBESTIDA (anim 2, 4 cuadros, auto-animada). Al chocar pasa a la fila de GOLPEADO (anim 4) con los cuadros a mano: 1 (aturdido), 2 a los 7 cuadros, 3 a los 14 (cae hacia atras) y el 6 (tirado) al terminar el impacto, como los 3 estados de antes (corre / impacto 20 cuadros / KO). Todos los cuadros miran a la derecha como la corrida: no hace falta espejarlos.
- Paleta: la de rocksteady_boss (FAR) se lee con FAR_SAFE, se copia a RAM (u16 rockPal[16]) y va a PAL1, igual que en scenes.c para el nivel 2. El Rocksteady de la intro ahora es el del juego (chaleco amarillo, pantalon marron) y no el de la hoja vieja (piernas rosas).
- Posicion (ROCK_START_X -98, ROCK_HIT_X 32, ROCK_Y 56): el costado derecho del dibujo nuevo esta en rockX+81 (antes +73) y la celda es 16 px mas alta, asi que el choque queda en el mismo lugar del logo y los pies a la misma altura; el tiempo de carrera es el mismo (43 cuadros). Si no hay VRAM para el sprite (SPR_addSpriteSafe da NULL) la intro sigue sin Rocksteady (todo con if (rocksteady)).
- Verificacion: gcc -fsyntax-only de scenes.c sin errores; y en el emulador de prueba (PicoDrive headless, ROM con el showSegaIntro viejo adaptado en la misma forma, porque el arbol de prueba no es el actual) capturas cada 10 cuadros: corre, choca con el logo, cae y queda tirado. NO probe el efecto ola del logo con el sprite nuevo, ni la intro real con el build actual, ni en consola, ni oi nada; no corri el build completo.

### 121 - Musica de victoria: music_scene_clear2 desde el Cowabunga (28/11)
- Pedido: usar music_scene_clear2 (hasta ahora solo en el SOUND TEST, 1.792 B, ~4,2 s sin punto de loop) como musica de victoria: empieza cuando las tortugas saltan tras matar al jefe y gritan "Cowabunga!", y sigue sonando en la cutscene que viene.
- res/scenes.h + src/scenes.c: `victoryMusic` (flag), `victoryMusicStart()` (setLoopNumber(0) ANTES del play; playMusicVol(music_scene_clear2, 80)), `victoryMusicWait(maxSecs)` (espera a que termine, con tope) y `victoryMusicEnd()` (apaga el flag y vuelve el loop a -1). clearSceneEx(FALSE) tambien llama a victoryMusicEnd, asi cualquier escena que corta el audio deja el loop restaurado.
- res/player.c: playerCheerStep arranca la musica en el despegue (t == CHEER_CROUCH_T), justo ANTES de la voz del Cowabunga (XGM2_play reinicia el driver y cortaria el PCM si fuera despues). playerCheerReset (inicio de nivel) la cierra. Como el festejo solo existe en Mega Mode, en Arcade todo queda como estaba (jingle music_scene_clear de siempre).
- src/stage_level.c (3-1, 5-1, dojo, nieve): con victoryMusic activo no se toca el jingle ni se espera los 5 s, y clearSceneEx conserva el audio (igual que noClearMusic). src/level2_1.c y src/level9_1.c (final propio): no se pisa con el jingle; se deja terminar (tope LVL21_CLEAR_SECS / L9_CLEAR_SECS) y se sigue.
- src/cut_scenes.c: showCutShredderApril (despues de 3-1) conserva la musica y la apaga con el fundido final; showCutSkate (despues de 5-1) ya conservaba el audio. showCutTechnodrome (despues del dojo) y las pantallas provisorias (showPendingScene, despues de la nieve) NO pueden seguir con la musica porque la primera trae su propio tema: ahi se espera a que termine la musica de victoria (tope 5 s, sobre negro) y recien despues arranca la escena.
- Verificacion: compile de scenes.c, cut_scenes.c, stage_level.c, level2_1.c, level9_1.c y player.c (m68k-gcc sin LTO) sin errores y con los simbolos resueltos como esperaba (nm). NO la escuche, NO probe ningun nivel ni cutscene en emulador ni en consola, NO corri el build completo (build_rom_ssf.bat / check_mapper / check_edition). Por duracion (~4,2 s) es probable que en varios niveles termine antes o durante la cutscene.

### 122 - Musica de victoria: SOLO en The Sewer (3-1) (28/11)
- Correccion de la 121: el pedido era unicamente para The Sewer (3-1, cutscene Shredder/April) y yo lo habia enganchado en TODOS los festejos (2-1, 5-1, dojo, nieve, nivel 9). Los demas niveles vuelven a como estaban (jingle music_scene_clear).
- res/player.c/.h: `playerCheerVictory` (FALSE por defecto, lo baja playerCheerReset); playerCheerStep solo llama a victoryMusicStart() si esta en TRUE. src/level3_1.c lo sube antes de playerCheerStart. Para sumar otro nivel mas adelante basta con subirlo ahi.
- src/level2_1.c y src/level9_1.c restaurados tal cual estaban antes de la 121 (git show 2f54393). Se sacaron las esperas victoryMusicWait de showCutTechnodrome y showPendingScene. Queda en src/stage_level.c y showCutShredderApril el soporte generico (solo actua si victoryMusic esta activo, o sea solo en 3-1).
- Verificacion: compile de player.c, level3_1.c, cut_scenes.c y scenes.c sin errores. NO probado en emulador/consola, no oido, no corri el build completo.

### 123 - Musica de victoria: garage, carretera y factory (28/11)
- Ahora music_scene_clear2 suena en 4 niveles (The Sewer ya estaba, ver 122). Todos usan victoryMusicStart(): stage_level.c no pisa con el jingle ni espera, y la cutscene que sigue la deja terminar y la apaga con su fundido final.
- The Garage (src/garage_van.c, VS_SHAKE): arranca cuando termina la voz "Let's move it" (t == VAN_BUB_T + duracion de la voz), en Mega y en Arcade. Sigue por showCutKiss (clearSceneEx(victoryMusic) al entrar; fadeOutAndStop al salir).
- La carretera (src/level5_1.c, fin del nivel, estado 0 de mbEndSt): arranca cuando los Mousers gigantes ya murieron Y terminaron de explotar (es el mismo punto donde empiezan a asentarse las tortugas para el festejo). SOLO Mega Mode (gameMode != GAME_MODE_ARCADE): en Arcade sigue el jingle de siempre. Sigue por showCutSkate (ya conservaba el audio).
- The Factory (src/level7_1.c, splinterFree71, paso SPLR_CLEAR -> SPLR_DROP): arranca cuando Splinter empieza a bajar con la soga. Sigue por showCutSplinter (clearSceneEx(victoryMusic) al entrar; fadeOutAndStop al salir). Mega y Arcade.
- Aviso: el tema dura ~4,2 s sin loop; en la factory y la carretera lo mas probable es que termine antes de llegar a la cutscene.
- Verificacion: compile de garage_van.c, level5_1.c, level7_1.c y cut_scenes.c sin errores (m68k-gcc sin LTO). NO probado en emulador ni en consola, no oido, no corri el build completo.

### 124 - Temas de cutscene nuevos + Scene Clear Theme 2 renombrado (28/11)
- res/audio.res: music_scene_clear2 ahora apunta a "music/17 - Scene Clear Theme 2.vgm" (el archivo viejo "12 - ... (1).vgm" ya no existe; sin este cambio el build fallaba). Nuevos: music_splinter_thanks ("18 - Thank You My Turtles (Cutscene)", 2,6 s), music_spring ("13 - Spring is Here (Cutscene)", 6,9 s), music_turtle_soup ("11 - Tonight I dine on Turtle Soup (Cutscene)", 6,6 s). Los tres sin loop y sin PCM.
- src/cut_scenes.c: helpers cutThemeStart/cutThemeEnd (una pasada: setLoopNumber(0) antes del play; antes se deja terminar la musica de victoria que venga del nivel, tope 5 s sobre negro; al salir fadeOut y loop -1).
  - showCutShredderApril (Bebop, Rocksteady, Shredder y April atada): music_turtle_soup arranca justo antes del fundido de entrada, en Mega y Arcade (antes de las voces).
  - showCutSplinter (Thank you my turtles): music_splinter_thanks arranca junto con la voz, SOLO en Mega Mode. En Arcade queda como antes (sigue/termina la musica de victoria de la fabrica).
- src/scenes.c showPendingScene: la pantalla provisoria de despues de Central Park (SCENE_CUT_CITY, "THE CITY IS BACK TO NORMAL") suena con music_spring y dura lo que el tema (tope 10 s; START la salta) en lugar de los 3 s de siempre; con MUSIC OFF dura 3 s.
- Tamano compilado (xgm2tool): thanks 862 B, spring 1.112 B, turtle soup 1.126 B. OJO: el nuevo Scene Clear Theme 2 lleva 8 muestras PCM (18.944 B de datos): 20.334 B contra 1.792 B del tema viejo, o sea ~+18,5 KB en el ROM para un jingle de 4,4 s.
- Sound test: sin cambios (soundTracks sigue con clear2 como BGM12); los numeros de archivo nuevos (11, 13, 17, 18) chocan con la numeracion actual del sound test, asi que no se agregaron temas.
- Verificacion: compile de cut_scenes.c y scenes.c sin errores; los 4 VGM convertidos con xgm2tool sin errores. NO corri el build completo ni probe nada en emulador/consola, no oi los temas. La sincronizacion musica/voces (arranque junto con la voz, espera del jingle de victoria) es por lectura de codigo.

### 125 - Reemplazo de temas: Winter's Here y It's Technodrome (28/11)
- res/audio.res: music_winter -> "music/12 - Winter's Here (Scene 3-1).vgm" (cmp: byte a byte IDENTICO al "21 - Winter's Here.vgm" de antes, solo cambia el nombre; mismo tamano en ROM). music_techno_cutscene -> "music/20 - It's Technodrome (Cutscene).vgm".
- It's Technodrome NO es solo un renombre: el viejo duraba 9,8 s (loop de 5,6 s), FM+PSG sin PCM, 3.978 B compilado. El nuevo dura 5,8 s sin loop y trae 11 muestras PCM (30.208 B de datos): 32.364 B compilado, o sea ~+28,4 KB en el ROM. Como la cutscene lo toca una sola pasada (setLoopNumber(0)), ahora la musica termina antes que antes.
- Los archivos viejos (21 - Winter's Here.vgm, 15 - It's Technodrome.vgm) siguen en res/music, sin usar. Sound test sin cambios (mismos labels BGM15 / BGM21).
- Verificacion: xgm2tool convierte el nuevo sin errores; solo se toco audio.res (sin compilar codigo). NO corri el build completo ni escuche el tema.

### 126 - Version 0.6.5 (28/11)
- src/scenes.c: GAME_VERSION "0.6.5" (musica de victoria en The Sewer/garage/carretera/factory, temas de cutscene, VGM nuevos del musico). Solo cambia el texto de la version; no corri el build.

### 127 - ROM pasada de 3 MB NEAR / 5 MB: toda la musica en UN paquete XGM2 que comparte las baterias PCM (28/11)
- Sintoma (Gustavo): "varios graficos se ven mal". Causa: check_mapper sobre el out/rom.bin del build 0.6.5 -> "NEAR hasta 0x323608 = 3213,5 KB (limite 3 MB: quedan -141,5 KB)" + ROM de 5261 KB (pasa de 5 MB). Con el mapper, los datos NEAR que quedan pasados los 3 MB se leen de la ventana equivocada.
- Causa de fondo: el musico re-exporto casi todos los temas con baterias PCM (Fire +27,9 KB, April's Room +20,5, Choose +18,4, Profiles +4,1, April is Kidnapped +24,6, Fight +7,2, Scene Clear 1 +11,0, Scene Clear 2 +18,7, It's Technodrome cutscene +28,4, ...; ~+165 KB en total contra el build anterior). Cada tema lleva su propia copia de la bateria.
- Hallazgo: son LAS MISMAS muestras. En los 30 VGM hay ~282 KB de PCM crudo pero solo 32 muestras distintas (~72 KB). El XGM2 multi-pista de rescomp (`XGM2 nombre "a.vgm" "b.vgm" ...`) fusiona las muestras iguales ("Found duplicated sample ... merged").
- Cambio: los 30 temas de res/music pasan a UN recurso `music_pack` (295.936 B) en lugar de 30 recursos sueltos (suma 535.040 B en el ultimo build): ahorro ~239 KB. Estimado: NEAR 3213,5 -> ~2980 KB (margen ~92 KB bajo 3072) y ROM 5261 -> ~5028 KB (margen ~92 KB bajo 5120).
  - tools/music_pack.txt (lista nombre|archivo, el ORDEN es el indice de pista) + tools/gen_music_pack.py: reescriben el bloque `// MUSIC_PACK_BEGIN ... END` de res/audio.res (una sola linea XGM2 music_pack ...) y generan res/music_ids.h. Las lineas XGM2 individuales de audio.res quedaron comentadas con `//PACK ` (para volver atras: descomentar y sacar el bloque; o git revert). music_sega y golpe siguen sueltos.
  - res/music_ids.h: `#define music_<tema> ((const u8*)music_pack + indice)`: el codigo sigue escribiendo music_garage etc. y sirve en tablas estaticas (stage_level, soundTracks). res/scenes.h lo incluye (y declara musicPlayTrack).
  - src/scenes.c: musicPlayTrack(track): si el puntero cae dentro de music_pack hace XGM2_load(music_pack) + XGM2_playTrack(indice) (es lo que hace XGM2_play por dentro, con indice 0); si no, XGM2_play. playMusicRaw y el tema de CONTINUE lo usan; src/gameover.c tambien. No quedan XGM2_play(music_xxx) directos.
- Agregar/quitar un tema: editar tools/music_pack.txt y correr `python tools/gen_music_pack.py` (si se agrega al final no cambian los indices de los demas).
- Verificacion: rescomp (el de C:\SGDK) convierte el paquete sin errores: 295.936 B ("Found duplicated sample #10 (merged with #7)"); compile de los 22 .c que usan music_* sin errores (m68k-gcc sin LTO, con un audio.h armado a mano). NO corri el build completo ni check_mapper / check_edition con el paquete, NO oi ningun tema ni probe la reproduccion en emulador: el cambio de XGM2_play a XGM2_load + XGM2_playTrack es nuevo en este proyecto. Hay que probar que suenan todos (menu, niveles, jefes, cutscenes, game over/continue, sound test) y que los loops siguen bien.
128. (28/11) Fondo nuevo "TMNT PAINEL genesis.png" en la seleccion de jugadores y la seleccion de modo.
- res/mode_select.res: ms2_bg ahora apunta a res/images/mode_select/TMNT PAINEL genesis.png (320x224, misma paleta: indice 1 azul, 2 azul oscuro, 0 transparente). El ms2_bg.png anterior (celda 136x72) queda en disco sin usar.
- src/scenes.c: animBgLoad carga los tiles y pone el mapa completo (40x28) en BG_B, fijo; animBgStep y animBgReset quedan vacias para no tocar las llamadas de titleBgLoad / showModeSelect. titleBgLoad y showModeSelect no cambian.
- El fondo YA NO SE MUEVE: el dibujo se repite cada (130,0)/(65,50) px, que no cae en la grilla de 8 px; para scrollear en bucle haria falta una celda de 520x200 (no entra en el plano B de 64x32) o un plano de 456x224 con ~800 tiles unicos (no entra en VRAM junto a los paneles MEGA/ARCADE). Si se quiere movimiento: se puede hacer un ciclo de paleta o rehacer el arte con un periodo multiplo de 8 px.
- Costo: rescomp da 565 tiles / 20.388 B para el fondo (antes 150 tiles); ROM ~ +15 KB (FAR, no toca el limite NEAR de 3 MB). VRAM estimada: seleccion de modo ~1064 tiles (fondo 565 + banner 67 + paneles 211 + 221) y seleccion de jugadores ~938 (title_menu_bg 373 + 565), contado con dedupe de flips; sin verificar en consola.
- Verificacion: scenes.c compila en m68k-gcc sin LTO sin warnings; rescomp (jar de SGDK) procesa el PNG sin errores. NO corri build_rom_ssf.bat ni vi las pantallas en emulador/consola: falta mirar que los colores/paleta (PAL3 en jugadores, PAL0 en modo) y el texto sobre el fondo se vean bien.
129. (28/11) Cabecita de tortuga nueva (selector_turtle_new.png) como cursor del menu.
- res/images/title_scene/selector_turtle.png reemplazado por selector_turtle_new.png (21x16, paleta propia de 5 colores). OJO: ese PNG NO estaba declarado en ningun .res (el cursor real del menu es title_cursor, que lo reemplazo el 09/10), asi que cambiarlo solo no se ve en el juego.
- Por eso tambien se regenero res/images/intro_tmnt/genesis/title_cursor.png (el que usa SPRITE title_cursor, 3x2 tiles, FAST, comparte PAL0 con title_menu_bg) con el arte nuevo: centrado en el lienzo de 24x16 (1 px de margen a la izquierda, 2 a la derecha) y con los colores pasados a la paleta del titulo (negro->1, verde oscuro->2, rojo->14, blanco->13; el verde y el rojo coinciden exactamente con entradas ya existentes). No cambia el codigo (src/scenes.c sigue con MENU_CURSOR_X/DY).
- Para volver atras: git revert del commit (o git checkout <commit anterior> -- res/images/intro_tmnt/genesis/title_cursor.png). El PNG de 24x16 con paleta del titulo quedo ademas en res/images/title_scene/selector_turtle_new_24x16_paleta_titulo.png (sin declarar, sin commitear).
- Verificacion: rescomp (jar de SGDK) convierte title_cursor sin errores (224 B de tiles). NO lo vi en emulador/consola: falta mirar que la cabecita quede bien alineada con el texto de las opciones del menu de jugadores.
130. (28/11) Fondo TMNT PAINEL animado otra vez (scroll horizontal sin costura). Reemplaza al fondo fijo del punto 128.
- Idea: el dibujo original se repite cada (130,0)/(65,50) px (no alineado a la grilla de 8 px). tools/gen_mode_select_bg.py arma res/images/mode_select/ms2_bg_h.png (128x240 = 16x30 tiles, 231 tiles unicos) copiando pixel a pixel cada hilera de logos del PNG original y cambiando SOLO el paso horizontal 130 -> 128 px y el desfase entre hileras 65 -> 64 px (se sacan 2 columnas de aire entre logo y logo). La separacion vertical (50 px) y los logos quedan identicos (chequeado: misma cantidad de pixeles de tinta por hilera).
- res/mode_select.res: ms2_bg -> ms2_bg_h.png (rescomp: 8.420 B; el fondo fijo eran 20.388 B). El PNG original "TMNT PAINEL genesis.png" sigue en disco como fuente del generador.
- src/scenes.c: animBgLoad repite la celda 4 veces en BG_B (64 columnas = 512 px = 4 celdas: el plano da la vuelta justo en el borde de una celda, sin costura). animBgStep solo mueve el scroll horizontal (MS_BG_SPD_X = -12 -> 0,75 px por cuadro, hacia la derecha; MS_BG_PER_X = 128*16). Se sacaron el scroll vertical y las constantes de la diagonal. titleBgLoad / showModeSelect no cambian.
- Limite: NO hay movimiento vertical (el periodo vertical de 100 px no cae en la grilla de 8 px ni divide al plano de 256). Para diagonal harian falta logos con paso vertical de 64 px (mas aire entre hileras) o arte rehecho con periodo multiplo de 8.
- Verificacion: scenes.c compila (m68k-gcc sin LTO) y rescomp procesa el PNG sin errores. NO corri build_rom_ssf.bat ni lo vi en emulador/consola: falta mirar que el scroll sea continuo (sin salto cada 128 px), la velocidad, y los colores en ambas pantallas.
131. (28/11) Reporte de tester: chica en skate del nivel 2-1 (l21_skategirl), puntito verde / sombra.
- Reporte: (a) un artefacto chico (el tester lo marco con una flecha) en la cola de la tabla, que solo aparece cuando la chica esta parada y desaparece cuando se agacha; (b) su sombra se confunde con el color de la vereda y una parte de la tabla "desaparece"; no deberia tener sombra, asi se ve toda la tabla en blanco.
- Causa (a): en res/sprites/l21_skategirl.png, frame 0 (parada) tenia un fragmento suelto de rueda (rosa/gris, x 53..55, y 56..61 de la celda de 56x64) fuera de la tabla; el frame 1 (agachada) no lo tiene. Causa (b): la tabla traia pintada una franja gris 140 (indice 10, EL MISMO gris que la vereda) y 2 filas negras debajo (indice 1) como sombra.
- Arreglo: tools/fix_l21_skategirl.py (deja la copia res/sprites/l21_skategirl_orig.png) borra el fragmento, borra las filas negras de abajo y pasa el gris 140 de la tabla (y los negros sueltos sobre ella) al gris claro de la tabla (indice 13). En el frame agachado las piernas tapan parte de la tabla, ahi solo se tocan los pixeles fuera del tramo del cuerpo. Misma paleta, mismo tamano (7x8 tiles): no cambia ni res ni codigo. Antes/despues en tools/_prev_skategirl_antes_despues.png.
- Para volver atras: copiar l21_skategirl_orig.png sobre l21_skategirl.png (o git revert).
- Verificacion: rescomp procesa el sprite sin errores; comparacion visual antes/despues sobre gris 140. NO lo vi en el juego ni compile el ROM completo. Ojo: el tester dijo que la tabla se ve "blanca": ahora es el gris claro del arte (198); si se quiere mas blanco, pasar esos pixeles al indice 14 (222) de la misma paleta.
132. (28/11) Chica en skate 2-1: se REVIERTE el cambio de color de la tabla del punto 131 (no gusto).
- res/sprites/l21_skategirl.png vuelve a tener los colores originales de la tabla (el gris 140 y los negros sueltos sobre ella quedan como estaban). Se mantiene lo otro del punto 131: sin el fragmento suelto de rueda del frame 0 y sin las 2 filas negras de sombra debajo de la tabla. tools/fix_l21_skategirl.py se actualizo (sin el paso de color). El archivo tools/_prev_skategirl_antes_despues.png quedo desactualizado (muestra la version con el color cambiado).
- Diferencia con el original: 188 pixeles (fragmento + 2 filas negras). Para volver 100% al original: copiar res/sprites/l21_skategirl_orig.png sobre l21_skategirl.png. Si se quiere devolver tambien la sombra negra, hay que sacar el paso 2 del script.
- Verificacion: rescomp procesa el sprite sin errores. NO lo vi en el juego. Nota: sin el cambio de color, el reclamo (b) del tester (parte de la tabla se confunde con la vereda por ser del mismo gris) sigue en pie.
133. (28/11) Nivel 2-1: los jugadores podian salir de camara POR ABAJO (reporte con 2 capturas: en la diagonal de la vereda y en la calle del hidrante, la tortuga queda con los pies por debajo del borde inferior).
- Causa (por lectura del codigo, no reproducida en consola): setPlayerLane(LVL21_WALK_Y_MIN, LVL21_WALK_Y_MAX) deja caminar hasta el fondo del MAPA (634) y los limites contra la camara solo eran en X. camY baja siguiendo los pies, pero se puede quedar atras: el freno (camY no se adelanta a camX: camFloorX), la oleada que clava camX con l21HoldX, CAM_MAX_SPEED_Y. Mientras tanto los pies pasan el borde inferior de la pantalla.
- src/level2_1.c: en el bloque "Limites del jugador contra la camara" se escribe cada cuadro p->laneBottom = min(LVL21_WALK_Y_MAX, cameraY + LVL21_CAM_FEET_BOT) con LVL21_CAM_FEET_BOT = 222 (los pies a lo sumo en la fila 222 de la pantalla; es mayor que CAM_DEAD_ZONE_BOT = 218, asi la camara sigue bajando). Se escribe laneBottom directo y no setPlayerLane porque este ultimo recorta p->y de golpe (caidas de pozo / cornisa). Como camY nunca sube, el tope solo crece; en el tramo final (camY 416) no cambia nada (416 + 222 > 634).
- NO tocado: el borde de ARRIBA (la camara nunca sube, no se vio en las capturas) ni los enemigos (setEnemyBounds sigue igual).
- Verificacion: level2_1.c compila (m68k-gcc sin LTO; los warnings -Wchar-subscripts son de lineas viejas). NO lo probe en consola. A mirar: (1) que en las dos zonas de las capturas ya no se pueda bajar de la pantalla; (2) que en la diagonal / escalones del corredor la camara SIGA bajando y no se trabe (para bajar hay que pasar la fila 218 de pantalla y el tope deja llegar a 222; si se trabara, subir LVL21_CAM_FEET_BOT); (3) que no cambie nada al caer por pozo / bajar de la cornisa.
134. (29/11) Skate (nivel 6): el golpe a los helicopteros suena igual que el golpe a los robots del latigo.
- src/level6_1.c (golpes a los helicopteros, cop[i]): XGM2_playPCMEx(mouser_hit_sfx ...) -> baxter_hit_sfx, mismo canal/prioridad (CH3, 15). Es lo que suena en src/robot.c (Roadkill Rodney, robot del latigo) desde el 18/11; el comentario del 23/10 ya decia "el mismo que los robots del latigo", pero robot.c cambio despues y el helicoptero se quedo con el viejo.
- Solo cambia el golpe que RECIBE el helicoptero; los demas sonidos del nivel (sfxHit = hit_turtles cuando le pegan a la tortuga, explosiones) no se tocan. baxter_hit_sfx ya estaba en audio.h: no cambia la ROM salvo por la referencia.
- Verificacion: level6_1.c compila (m68k-gcc sin LTO). No lo escuche en consola.
135. (29/11) COLOR MODE en OPTIONS: NORMAL / IDW (variante C del preview). En IDW las bandanas y cintas de las cuatro tortugas van en el rojo de Raph.
- Sin hojas nuevas (cero ROM): cada hoja marca la bandana / munequeras / rodilleras con indices propios (Leo 9, Mike 15, Don 11 oscuro + 12 claro, Raph 14 oscuro + 15 claro) y todas comparten la paleta PAL1, asi que IDW solo cambia 4 entradas de esa paleta: 9 y 11 -> el rojo oscuro de Raph (indice 14), 12 y 15 -> un rojo mas vivo (RGB24 E61800; en el VDP queda R=7). Raph conserva sus dos tonos (oscuro + vivo).
- res/player.c: `u8 colorMode` (COLOR_MODE_NORMAL / COLOR_MODE_IDW en res/player.h) y playerSheetPalette() devuelve la paleta de ARCADE/NORMAL con esos cambios cuando colorMode == IDW (buffer estatico idwPal). Es el unico punto por el que los niveles / HUD cargan PAL1, asi que no hubo que tocar los niveles.
- src/scenes.c (showOptions): fila nueva COLOR MODE (NORMAL / IDW) entre MUSIC y EXIT (EXIT pasa a la fila de texto 24, y OPT_ROW_COUNT a 7); cambia con izquierda/derecha o A/C, como MUSIC. No se guarda al apagar (igual que las demas opciones, en RAM).
- Diferencia con el preview: en el preview el claro de Don (indice 12) era FF5700; ahora usa el mismo rojo vivo que el claro de Raph, para que Don y Raph queden igual.
- Limites (ver preview): el amarillo de las cintas de Mike es el indice 7 (el del plastron de todas), asi que a Mike le quedan esas partes amarillas. Los cuadros de efectos y el HUD que usan los indices 9/11/12/15 de PAL1 tambien pasan a rojo. NO cambia: seleccion de personaje, cabecitas de OPTIONS, retratos, el beso del final ni Slash (paletas / arte propios).
- Verificacion: res/player.c y src/scenes.c compilan (m68k-gcc sin LTO). NO lo probe en consola ni corri el build completo: falta mirar la fila nueva de OPTIONS (la ultima, fila de texto 24, sobre el degradado oscuro), que el modo se aplique al empezar partida en ARCADE y MEGA, y como quedan el HUD y los efectos en rojo.

### 136 - Especial de las tortugas mas cerca del arcade (29/11)
Pedido: "acercalo al arcade en cuanto a profundidad, alcance y cuadros; agrega unos pixeles al saltito". Comparado contra la decompilacion tmnt-port 1.0.5 y la ROM (check_attacks, frames de ataque de las animaciones 7/8).
- Profundidad: nuevo PLAYER_SPECIAL_TOL_Y 8 (res/player.h). En el arcade |dy| <= attack_depth 4 + depth 4 del foot soldier = 8; antes el especial usaba la tolerancia comun de 20. playerAttackHitsBand ahora elige la tolerancia segun el estado (especial = 8) y delega en hitsBandTol(); los jefes (playerAttackHitsBoss/BossBand) siguen con 20 + su propia lane, igual que antes.
- Alcance: specialReachArcade {Leo 64, Mike 64, Don 64, Raph 40} (res/player.c). attackReachNow() sigue mirando el arte para saber SI hay golpe a esa altura y en ese cuadro, pero cuando lo hay devuelve el numero del arcade (caja x32+w32 en Leo/Mike/Don, x20+w20 en Raph). Antes el arte daba Leo 56, Mike 54, Don 69, Raph 43 (y 31 en el giro del boton A); Don baja de 69 a 64, los demas suben. Vale tambien para la patada del giro de Raph (boton A).
- Cuadros: Leo/Mike/Don pegan en DOS cuadros seguidos (4 y 5 de la hoja, como los cuadros 2 y 3 del ataque 8 del arcade) en vez de solo el 5 (SPECIAL_HIT_FRAMES en tools/gen_player_hitbox.py; fila SPECIAL y bloque "frame 4" de src/player_hitbox.c actualizados a mano para no arrastrar otros 4 numeros de deriva del arte). Raph queda con un solo cuadro de golpe, como en el arcade.
- Saltito: PLAYER_SPECIAL_HOP 32 -> 40.
- Verificacion: res/player.c y src/player_hitbox.c compilan (m68k-gcc sin LTO, sin errores; solo 2 avisos -Wchar-subscripts que ya existian). NO lo probe en consola ni corri el build completo.
- Pendiente / no tocado: la altura del golpe sigue saliendo del arte (no de y/height del arcade); la patada de Raph dura 10 ticks vs 16 del arcade; los cuadros 4 y 5 pegan con el mismo alcance (en el arcade tambien comparten caja). Si ves que las tortugas "no pegan" a enemigos en otra lane, subir PLAYER_SPECIAL_TOL_Y (8 es el valor estricto del arcade).

### 137 - Combo de las tortugas = arcade: alcance, ventana de golpe, patada, tiempos y profundidad (29/11)
Pedido: aplicar lo comparado entre el arcade (ROM + decompilacion) y nuestro combo de armas. Solo vale con el control arcade y las hojas nuevas (el combo por arcSeq).
- Alcance + ventana (res/player.c, tabla arcWin[4][5][5], generada por tools/gen_arcade_atk.py): cada golpe pega solo en los cuadros del arcade que traen caja de ataque, con alcance attack_x + attack_width desde el centro, en ticks desde el inicio del golpe. Antes el alcance salia del arte (pixel mas adelantado de la pose, con el arma ya adelante desde el cuadro 0) y pegaba en todas las poses. El arte solo decide si hay golpe a la ALTURA del enemigo. Emparejamiento golpe -> estado del arcade: A1=0, A2=2, patada=6, A3=1, A4=4 (exacto por ticks solo en Leo A1/A2; el resto por orden). Ejemplos de alcance maximo: Leo 48/56/48/64, Mike 64/48/48/64, Don 64/64/56/56, Raph 72/32/40/42; la patada 64 para las cuatro (cuadros 8-12 a 40 px, 12-20 a 64 px). arcWindowReach() lo calcula con arcIdx/arcT; attackReachNow() lo usa cuando p->arcAtk.
- Tiempos: totales del arcade en las tablas AtkSeq (se ajusto la ultima pose, o la pose de la patada extendida): Leo A4 16->18, patada 20->24; Mike A1 16->15, A3 16->18, patada 24; Don A1 16->18, A3 16->18, patada 24; Raph A2 17->16, A4 16->17, patada 20->22. Totales por golpe (A1/A2/patada/A3/A4): Leo 16/17/24/16/18, Mike 15/17/24/18/16, Don 18/18/24/18/16, Raph 16/16/22/16/17 (verificado por script contra la ROM).
- Profundidad: PLAYER_COMBO_TOL_Y 8 (res/player.h) para el combo (antes 20). Jefes siguen con su lane y 20. Patadas en salto y Slash no se tocaron.
- Verificacion: res/player.c compila (m68k-gcc sin LTO; solo los 2 avisos -Wchar-subscripts de siempre). NO lo probe en consola ni corri el build.
- No tocado: el ataque hacia atras del arcade (estado 3) no existe en el port; el orden del combo sigue siendo el generico (A1/A2 -> patada/A3 -> A4) y no el propio de cada tortuga; las poses se estiran/acortan en la ultima pose sin cambiar el arte; el arma puede verse sin tocar al enemigo (o al reves) en Raph A1 (arte 25 px, ventana de hasta 72).
- Si algo se siente raro: tools/gen_arcade_atk.py regenera la tabla; los 8 px de profundidad se ajustan con PLAYER_COMBO_TOL_Y.

### 138 - Profundidad del combo y del especial: +-8 -> +-12 (29/11)
- PLAYER_COMBO_TOL_Y y PLAYER_SPECIAL_TOL_Y (res/player.h) pasan de 8 a 12 (el arcade es +-8; a pedido, un poco mas permisivo). Jefes, patadas en salto y Slash no cambian. Sin probar en consola.

### 139 - 2-1: el jingle de nivel completado suena apenas termina el Cowabunga (29/11)
- src/level2_1.c: antes music_scene_clear arrancaba cuando la ultima tortuga ya se habia hundido en la alcantarilla. Ahora arranca en cuanto una tortuga termina el festejo (playerCheerStep devuelve TRUE al fin del Cowabunga), con el mismo orden de siempre (XGM2_stop, setLoopNumber(0), playMusicVol). lvl21ClearJingleEarly() lo dispara una sola vez; clearEarlyT cuenta los frames desde entonces.
- Cierre de la escena: si el jingle ya arranco, se espera lo que falte de LVL21_CLEAR_SECS (5 s contados desde que arranco, no desde el fin de la salida) y hasta 2 s mas si todavia suena; despues XGM2_stop + setLoopNumber(-1) como antes.
- Arcade Mode no cambia (alli no hay festejo): el jingle sigue sonando al terminar la salida. Tampoco cambia la salida por pausa/game over (sin jingle).
- Verificacion: src/level2_1.c compila (m68k-gcc sin LTO; solo los avisos -Wchar-subscripts de siempre). NO lo probe en consola. A mirar: que el jingle entre justo al terminar la voz sin cortarla, que no se repita, y que la pantalla no quede congelada de mas o de menos al final.

### 140 - Version 0.6.6 (29/11)
- src/scenes.c: GAME_VERSION "0.6.6" (especial y combo de las tortugas al arcade, 2-1 con el jingle apenas termina el Cowabunga, COLOR MODE, fondo animado del menu). Solo cambia el texto de la version; no corri el build.

### 141 - Cutscene previa al Technodrome: espaldas de las tortugas de cada jugador + "There it is" siempre (29/11)
- Antes solo aparecia Leo (y su globo), y solo si lo manejaba alguien; la voz "There it is" tampoco sonaba sin Leo. Ahora (src/cut_scenes.c, showCutTechnodrome) sale la espalda de la tortuga que maneja CADA jugador, en una fila al pie (jugador 1 donde estaba Leo, x=194; los demas en x=150 / 238 / 106, con un escalon de altura), y la voz suena SIEMPRE, a los TCH_BUBBLE_SECS (2 s), haya o no globo.
- Arte: Mike, Don y Raph NO tienen rip de esta escena, asi que son PROVISORIOS derivados de Leo (tools/gen_cut_techno_turtles.py -> res/images/lvl_8_techno/cut_techno_mike/don/raph.png): mismo cuerpo, katanas borradas, bandana y munequeras en los indices reservados de cada una en PAL2 (Mike 15 naranja, Don 12 violeta, Raph 14 rojo; la sombra de Raph usa el indice 4 = rojo oscuro, que pone el codigo) y un arma dibujada a mano en la mano (nunchaku, bo, sai). Si hay rips de estas poses, se reemplazan los PNG. res/cutscenes.res/.h: 3 SPRITE nuevos (6 5 FAST 0).
- VRAM (justa): a los sprites les quedan como mucho 83 tiles (1424 de usuario - 881 - 460 de los planos); rescomp da Leo 22, Mike/Don/Raph 18 y el globo 32. 1-2 jugadores: tortugas + globo (<= 76). 3-4 jugadores: las 4 tortugas (76) pero SIN globo, no entra. SPR_initEx pide lo que hace falta (+6, tope 83). El globo va sobre la cabeza de la tortuga del jugador 1.
- Verificacion: src/cut_scenes.c compila (m68k-gcc sin LTO); los tiles los medi corriendo rescomp sobre los PNG; arme una imagen compuesta de la escena con las 4 tortugas para ver la fila. NO lo probe en consola: a mirar que no haya basura de VRAM (sobre todo con 3-4 jugadores), la posicion de cada tortuga y que el globo caiga bien sobre el jugador 1.

### 142 - Cutscene del Technodrome: las tortugas son su propio cuadro de "caminar hacia arriba", repartidas a los lados (29/11)
Reemplaza el arte derivado del punto 141 (a pedido: "si tenemos arte, usemos el primer cuadro de caminar hacia arriba de cada hoja, desde las rodillas, dos a la izquierda y dos a la derecha").
- src/cut_scenes.c, showCutTechnodrome: cada jugador aparece como el cuadro 0 de ANIM_WALK_BACK de SU hoja (leo/mike/don/raph_player), sin sprites nuevos. SPR en y=145 con el cuadro de 104x104, asi el borde inferior de la pantalla corta a la altura de las rodillas. Reparto por cantidad de jugadores (centros en x): 1 -> 160; 2 -> 125, 195; 3 -> 70, 125, 195; 4 -> 70, 125, 195, 250. Los de x < 160 miran a la derecha (arte tal cual); los de x > 160, a la izquierda (SPR_setHFlip). La paleta es playerSheetPalette() en PAL3 (respeta COLOR MODE); el globo pasa a PAL2 con su propia paleta. Con la paleta de las tortugas en PAL3 los 4 jugadores comparten una sola linea, como en los niveles.
- VRAM: cada cuadro son ~30-40 tiles (el sprite entero es de 13x13). Van con VRAM MANUAL (SPR_addSpriteEx con SPR_FLAG_AUTO_TILE_UPLOAD y sin AUTO_VRAM_ALLOC; la base es el indice del atributo): en el hueco de la ventana 0xD000-0xDFFF (128 tiles; la escena mueve la ventana a 0xE000 como cinematic_fire.c) y en 0xF700-0xFFFF (72 tiles, libres con el plano de 64x32: lista de sprites en 0xF400, hscroll en 0xF000). Al salir se devuelve la ventana a 0xD000 y se rellenan con 0 los dos huecos. El motor de sprites queda con solo el globo (SPR_initEx(36)). Gracias a eso el globo sale con 1 a 4 jugadores (antes, con 3-4, no entraba).
- La voz "There it is" sigue sonando siempre a los 2 s. El fundido ahora llama a SPR_update para que suban los tiles de las tortugas durante el fade.
- Se sacan del ROM los sprites cut_techno_leo/mike/don/raph (res/cutscenes.res y .h). Los PNG de Mike/Don/Raph y tools/gen_cut_techno_turtles.py del punto 141 pasan a _to_delete/techno_turtles_derivadas/; cut_techno_leo.png queda donde estaba (lo regenera gen_cut_techno.py).
- Verificacion: src/cut_scenes.c compila (m68k-gcc sin LTO). Arme una imagen compuesta de la escena (1, 2 y 4 jugadores) con los cuadros de las hojas, solo para ver el reparto. NO lo probe en consola: lo que hay que mirar es que no haya tiles corruptos (las tortugas usan direcciones de VRAM fuera del rango normal de sprites), que se vean todas completas desde el principio y que el fondo siga bien al volver.

### 143 · (29/11) VGM con nombres estandarizados + SOUND TEST con todas las pistas, sin codigo secreto
- Nombres: `NN - Titulo.vgm`, con NN UNICO y correlativo (00..28). Antes habia numeros repetidos (dos 11, dos 13, dos 17, dos 18, dos 20, dos 21...) porque los temas de cinematica heredaban el numero de otro. Quedan igual 00-11 y 27-28; el resto se corre: 12 Turtle Soup, 13 Winter's Here, 14 Highway Blockade, 15 Spring is Here, 16 Highway Chaser, 17 The Technodrome, 18 It's Technodrome (Cutscene), 19 Scene Clear Theme 2, 20 VS. Krank, 21 Thank You My Turtles, 22 VS. Shredder, 23 Konami Logo, 24 Shogun, 25 Epilogue, 26 Turtle Boogie. La variante tecnica "Opening Demo (FM6 libre)" pasa a `01b`.
- Sin uso, movidos a `res/music/_sin_usar/` (sin renombrar): "15 - It's Technodrome", "16 - The Technodrome (sin PCM)", "21 - Winter's Here" (copia identica del de la escena 3-1, comparado con cmp).
- Como los .vgm estan en .gitignore, el mapa viejo -> nuevo queda en `tools/music_rename_map.txt` (para volver atras).
- Se actualizaron tools/music_pack.txt (el ORDEN de pistas del paquete NO cambia: mismos indices), el bloque MUSIC_PACK y los //PACK de res/audio.res, res/music_ids.h (regenerado con tools/gen_music_pack.py) y los comentarios que citaban nombres viejos (ending.c, level5_1.c, level6_1.c, level8_1.c, konami_logo.c, tools/vgm_*.py). Lo que dice este DEVLOG sobre entradas anteriores queda con los nombres de su epoca.
- SOUND TEST: ahora lista las 29 pistas, BGM00..BGM28; el numero que se ve es el del archivo (= indice de `soundTracks`, se saco `soundNums`). Entran las que antes no estaban: 00 SanSenpai Credit, 12 Turtle Soup, 15 Spring is Here, 21 Thank You My Turtles, 23 Konami Logo, 25 Epilogue, 26 Turtle Boogie, 27 Continue, 28 Game Over (y 24 Shogun / 13 Winter's Here, que estaban bloqueadas). Quedan afuera la variante 01b y el jingle de SEGA (no es del paquete XGM2 y no se toca con playMusicRaw). Ojo: la numeracion BGM cambio respecto de las versiones anteriores (por ejemplo, Highway Blockade pasa de BGM13 a BGM14).
- Se elimino el codigo A B A C A B B (sndCodeSeq, soundExtra, sndLast, SOUND_TRACK_AVAIL/EXTRA) y con el el "COWABUNGA!" de ese truco. El COWABUNGA del codigo de 4 tortugas sigue. slashMode queda siempre FALSE (no hay nada que lo active); su codigo en player.c/scenes.c no se toco.
- Verificacion: src/scenes.c compila (m68k-gcc sin LTO) y el pack se regenero sin errores (existen los 30 archivos). NO corri rescomp ni build_rom_ssf.bat, ni probe el sound test en consola: a mirar que cada BGM suene el tema que dice el archivo y que el cambio rapido de pista no corrompa (el caso del Technodrome con PCM, ahora BGM17).

### 144 · (29/11) Versiones en español y portugués, paso 1: idioma de compilación y src/text.h
- Decisión: un SOLO proyecto y una sola rama; el idioma se elige al compilar con `-DTMNT_LANG=1` (español) o `=2` (portugués); sin el flag sale inglés, igual que siempre (`src/build_config.h`: TMNT_LANG_EN/ES/PT). Las ramas por idioma o un proyecto copiado obligarían a repetir cada arreglo dos o tres veces.
- `src/text.h` (nuevo): todos los textos del código, cada uno como `L3(ingles, espanol, portugues)`, así las tres versiones quedan juntas para el revisor. Reglas: solo MAYÚSCULAS; español sin tildes pero con Ñ, ¿ y ¡; portugués con sus acentos y la Ç. Los acentos se escriben con macros (`C_CED`, `A_TIL`, `N_TIL`, `Q_INV`...) porque las fuentes de las ROM ES/PT los traen en los lugares de las minúsculas (que el juego no usa); eso lo arma el paso 2 (fuentes). Largo máximo 40 columnas (se chequeó con un script: ninguna línea lo pasa; las descripciones de perfiles, 38).
- Pasados a text.h: HUD CONTINUE?, menú de jugadores, versión, selección de modo, OPCIONES (etiquetas, botones, ON/OFF), créditos de SGDK y de la música, carteles SCENE 1-6 y sus frases, pausa, tabla de puntajes (BEST 10 PLAYERS, ordinales, PTS), GAME OVER de respaldo, epílogo, cargos de los créditos del staff y perfiles de personajes (armas, oficios y descripciones). NO se traducen: nombres de personas, "5'01''" y "155 LBS" de los perfiles, el nombre de las versiones ("LITE"/"TESTER") ni las pantallas provisorias "COMING SOON" (sin uso).
- Centrado: con otro idioma el texto cambia de largo, así que donde antes había columnas a mano ahora `txtCenterX(texto, xIngles)` (en inglés devuelve el x de siempre). `titleSilBegin` leía el número de escena en `line1[6]`; ahora usa el último carácter (sirve en los tres idiomas).
- Verificación: los 6 archivos (scenes, ending, hiscore, gameover, pause_menu, scene_profiles) compilan en los 3 idiomas (m68k-gcc sin LTO). Con TMNT_LANG=0 comparé contra el commit anterior: ending, pause_menu y scene_profiles dan código idéntico; scenes, hiscore y gameover cambian instrucciones (x calculado en vez de constante, mismo valor en inglés) y los datos de solo lectura (todas las cadenas) son idénticos byte a byte en los 6. NO probé nada en consola ni armé la ROM. Las ROM ES/PT todavía se verían mal: faltan las fuentes con acentos, las imágenes con texto y los scripts de build (pasos 2 a 4).

### 145 · (29/11) Idiomas ES/PT, paso 2: fuentes con acentos, fondo "TURTLES MD", selector de imágenes por idioma y build
- **Fuentes** (`tools/gen_font_accents.py`): las 4 fuentes del juego (title_font, hud_font, option_font y la por defecto de SGDK) son ASCII y el dibujo de texto de SGDK no sabe más. Los acentos entran en los lugares de las minúsculas `a`..`o` (el juego no usa minúsculas: lo comprobé en las cadenas; `buildVersionDraw` ya pasa la fecha a mayúsculas), y `src/text.h` los escribe con macros: a=Á b=À c=Â d=Ã e=Ç f=É g=Ê h=Í i=Ó j=Ô k=Õ l=Ú m=Ñ n=¿ o=¡. Cada glifo sale de la mayúscula de la MISMA fuente (mismo trazo, colores y sombreado): el cuerpo se comprime en vertical sacando las filas más parecidas a su vecina para dejar 2 filas libres arriba (acentos) o abajo (cedilla); ¿ y ¡ son ? y ! dados vuelta; la Í va sin barras (con ellas se leía "f"). Salen en `res/images/lang/latin/` (las usan ES y PT); las fuentes originales no se tocan. Verifiqué el aspecto con imágenes de texto armadas con los tiles (no en consola).
- **Fondo del menú de jugadores con "TURTLES MD"** (lo pediste para ES y PT; inglés sigue con GENESIS): `tools/gen_title_menu_md.py` arma `lang/md/title_menu_bg.png` poniendo "TELA START _MD FINAL-sheet.png" (filas 0..146: banner + logo) sobre el title_menu_bg de siempre (el hueco del menú y el Konami de abajo quedan); comprueba que los índices de paleta coincidan con los del original (comparten PAL0 con el cursor). `tools/gen_mode_select_bg_md.py` arma `lang/md/ms2_bg_h.png` (la celda de 128x240 del fondo azul que se mueve) desde "TMNT PAINEL MD.png": el panel MD repite cada (120,0) y (±60,45) px, así que los logos (82x40) se copian tal cual y solo se agregan 8 columnas de aire (120 -> 128) y el desfase entre hileras pasa de 60 a 64, igual que hizo gen_mode_select_bg.py con el de Genesis. OJO: ms2_bg lo usan también la selección de modo y el menú de jugadores, así que en ES/PT el panel MD se ve en las dos pantallas (son las dos del mismo fondo animado).
- VRAM: el fondo MD pide unos 15 tiles más (logo) y 38 más (panel) que el de Genesis (cuenta sin dedup de espejos): 16 + 395 + 276 = 687 en el menú de jugadores, contra los 420 de sprites queda en ~1100 de los ~1536 libres del lado del plano 64x32.
- **Selector de idioma de las imágenes**: `tools/gen_lang_res.py en|es|pt` reescribe en los `res/*.res` las rutas de las imágenes que cambian (tabla LANG_ASSETS: hoy las 4 fuentes, title_menu_bg y ms2_bg_h). rescomp no tiene preprocesador y los símbolos no cambian, así que el código es el mismo en los tres idiomas. Los .res que van al repositorio son los de INGLÉS (compilar desde Genesis Code sigue funcionando igual). `--check` verifica que existan todos los PNG de la tabla. Lo probé con rescomp sobre level1.res, menus.res, mode_select.res y font_raw_far.res con las rutas ES: convierten bien (menus.res falla en Linux por la ruta "/images/hiscore/..." de hs_portraits, igual que en inglés: es de la plataforma, no del cambio).
- **Build**: `tools/mapper/build_rom_lang.bat es|pt [lite] [tester]` pone las imágenes del idioma, compila con `-DTMNT_LANG=1|2` (+ mapper SSF salvo `lite`, + `-DTMNT_TESTER=1` con `tester`), corre check_mapper y check_edition, y al final (salga como salga) vuelve a poner los .res en inglés. `check_edition.py` acepta `es|pt` (copia con sufijo `_es`/`_pt`, antes de `_tester`) y comprueba que la ROM traiga los textos del idioma pedido ("2 TORTUGAS" / "2 TARTARUGAS" y que no estén los de otro idioma); lo probé con ROM de mentira.
- Lo que falta (paso 3): las imágenes con texto (CONTINUE, PRESS START, SELECT YOUR TURTLES, GAME OPTION, MODE SELECT, globos de diálogo, GAME OVER). NO armé ninguna ROM ni probé nada en consola.

### 146 · (29/11) Idiomas ES/PT, paso 3a: imágenes con texto dibujado (menos los globos)
- `tools/gen_lang_images.py` (usa las fuentes con acentos de `lang/latin/`) genera en `res/images/lang/es|pt/`: **continue_label** (ES "SEGUIR" / PT "CONTINUA", fuente HUD centrada en las 8 casillas; en ES el HUD de texto dice "¿SEGUIR?"), **char_select_bg** (ES "ELIGE TU TORTUGA" / PT "ESCOLHA SUA TARTARUGA": se borra la franja de "SELECT YOUR TURTLES" y se escribe con la fuente HUD con los mismos índices que la línea original), **option_bg** (ES "OPCIONES" / PT "OPÇÕES": el título es la fuente de opciones ampliada ~1,5x en pasos de 10 px; Ç y Õ no usan los glifos acentuados de la fuente —quedaban achicados— sino la letra normal con la cedilla/tilde aparte; el subrayado queda) y **ms2_banner** ("MODE SELECT" → "MODO" en ES y PT: con solo las letras M, O, D ya dibujadas del banner —el degradado y el borde son los originales—, centradas). Se escriben con la paleta de la imagen original (los índices no cambian, así que no hay cambios de paleta/VRAM).
- `tools/gen_push_start.py` acepta `es|pt` (sin argumento sigue generando el de inglés): ES "PULSA START" (se agregaron las letras U y L con el mismo trazo de 5/4 px) y PT "APERTE START" (69 px + sombra, entra en los 72 del cuadro; queda ~2 px corrido a la derecha del centro del marco respecto del inglés).
- `tools/gen_lang_res.py`: la tabla suma estas 5 imágenes (11 en total). Probé con rescomp (rutas PT): gameover_res.res, mode_select.res, level1.res, font_raw_far.res y menus.res (con copia temporal, por la ruta absoluta de hs_portraits que falla en Linux también en inglés) convierten bien; después volví a poner los .res en inglés (git limpio).
- NO PROBADO en consola: ninguna de estas imágenes se vio todavía en el juego (solo en vistas previas armadas con PIL). "MODO" en vez de "SELECCIÓN DE MODO" es una decisión de espacio (las únicas letras disponibles eran M,O,D,E,S,L,C,T). GAME OVER, el logo "TURTLES GENESIS" de la intro, los paneles ARCADE/MEGA MODE y los globos de diálogo siguen en inglés por ahora.

### 147 · (29/11) Idiomas ES/PT: decisiones de Gustavo sobre imágenes
- "MODE SELECT" queda como "MODO" en ES y PT. El cartel de GAME OVER queda como está (imagen en inglés) y `TXT_GAME_OVER` (texto de respaldo) pasa a "GAME OVER" en los tres idiomas. El logo "TURTLES GENESIS" de la intro queda como está.
- PRESS START queda en inglés en ES/PT: se sacó push_start de la tabla de `gen_lang_res.py`, se quitaron del repo los PNG de `lang/es|pt/push_start.png` y se revirtió `tools/gen_push_start.py` a su versión anterior (sin soporte de idioma). Sin probar en consola.

### 148 · (29/11) Idiomas ES/PT, paso 3b: globos de diálogo
- `tools/gen_globos_lang.py` regenera los 15 globos de texto del juego (do_not_resist, pizza_time, youre_dead, any_prettier, watch_mouth, im_invincible, cork_screw, lets_move, hang_on_guys, tora_ice, final_insult, help, light_out, tonight_i_dinne, yippee) más el de April en la azotea (roof_baloon: "Fire!!" / "Hang on, April", 2 cuadros) en `res/images/lang/es|pt/`. Parte del globo en inglés, borra el texto y escribe con una fuente de pixel propia en el estilo de la del arcade (trazo de 1 px, mayúsculas de 7 filas, minúsculas de 5, esquinas con el índice 7): las letras que ya estaban en los globos del arcade se copiaron de ahí y las que faltaban (B C E F G J K L M N O Q R S U V W X Z, d j k q v x, ¿ ¡ : ?) las dibujé a mano con el mismo trazo; acentos de 2 filas sobre las minúsculas (á é í ó ú ã õ â ê ô ç ñ). Avisa si una línea se sale del globo. Mismos tamaños y paleta que los originales, así que no cambia nada de VRAM ni de código.
- **COWABUNGA queda igual en los tres idiomas** (decisión de Gustavo): no está en el script ni en la tabla.
- Frases (borrador mío, para revisión nativa): ES "¡Hora de ponerte en hielo!", "¡Es el insulto final!", "¡Y no se ponen más bonitos!", "¡Cuida esa boca, baboso!", "¡Oh no, otra vez ese sacacorchos gigante!", "Hoy: sopa de tortuga", "¡Ayuda!", "Eeeh, ¿quién apagó la luz?", "¡Vámonos!", "¡Sujétense!", "¡Hora de pizza!", "¡Muerto, cabezota!", "¡No se resistan!", "¡Soy invencible!", "¡Yuju!", "¡Fuego!" / "Fuerza, April". PT "Hora de te pôr no gelo!", "Esse é o insulto final!", "E eles não ficam mais bonitos!", "Olha essa boca, seu nojento!", "Ah não, de novo esse saca-rolhas gigante!", "Hoje: sopa de tartaruga", "Socorro!", "Eeeh, quem apagou a luz?", "Vamos nessa!", "Segurem aí!", "Hora da pizza!", "Tá morto, cabeça-oca!", "Não resista a nós!", "Sou invencível!", "Eba!", "Fogo!!" / "Força, April". Los textos largos se partieron/recortaron para entrar en los globos de 64 px ("Hoy: sopa de tortuga" en vez de "Esta noche ceno sopa de tortuga").
- `tools/gen_lang_res.py`: la tabla pasa a 26 imágenes. Probé rescomp (rutas PT) en baxter_res, final_bosses, level4_1_far, level6_1, level_snow_far, props_2_1 y roof_april_far (convierten bien); después restauré los .res a inglés. Solo vi los globos en vistas previas armadas con PIL (EN/ES/PT lado a lado), no en consola. Quedan en inglés: COWABUNGA (decisión), cartel GAME OVER, logo TURTLES GENESIS de la intro, paneles ARCADE/MEGA MODE, PRESS START, texto legal y 1UP..4UP.

### 149 · (29/11) Idiomas ES/PT: 5 globos que faltaban
- Gustavo avisó que "Say your prayers, toitles!" seguía en inglés en ES/PT. Causa: busqué los globos por el nombre "*_baloon" y este (y otros de cinemáticas) tiene otro nombre. Revisé los .res buscando "bubble|prayer" y encontré 5 más: **say_your_prayers** (sprites/, 96x32), **attack_bubble** ("Attaaaack!", sprites/), **cut_techno_bubble** ("There it is", lvl_8_techno), **cut_rock_bubble** ("Come and get'em, shell-brain", lvl_3_sewer) y **kiss_bubble** ("I owe you one", lvl_4_garage/kiss). Cada uno con sus colores (EXTRA en `tools/gen_globos_lang.py`: índices de texto/sombra/relleno), mismo motor y fuente que los otros.
- Frases (borrador): ES "¡Recen su plegaria, tortugas!", "¡Ataaaaque!", "¡Ahí está!", "¡Vengan por ellos, cabezota!", "¡Te debo una!"; PT "Façam suas preces, tartarugas!", "Ataaaaque!", "Aí está!", "Venham pegar, cabeça-oca!", "Te devo uma".
- `gen_lang_res.py`: 31 imágenes. rescomp (rutas PT) OK en level1, level2 y cutscenes. .res vueltos a inglés. Sin probar en consola.
- Pendiente de decisión: el cartel "HURRY!" (sprites/hurry_sheet.png, 5 cuadros de 32 px con flechas) sigue en inglés. Cartel "20 MPH" (garage) y 1UP..4UP no se tocan.

### 150 · (29/11) ES/PT: el logo "TURTLES MD" tapaba el menú de 4 jugadores
- Gustavo vio que en ES/PT el logo tapaba en parte "1 TORTUGA" / "2 TORTUGAS". Sí: el logo MD (`lang/md/title_menu_bg.png`) baja hasta y = 138 (con ~18 px más de alto que el de Genesis, que llega a y = 120) y el menú de 4 opciones (aparece al desbloquear "4 TURTLES") arrancaba en y = 128 (`MENU4_ROW` = 16). El de 3 opciones (y = 144) no se tocaba. Solución solo para ES/PT: `MENU4_ROW` = 18 (y = 144, igual que el de 3); el 4º renglón queda en y = 192..198, a 5 px del "(C) KONAMI 1989" (y >= 204) y sin pisar el logo de Konami (en y = 198..200 solo ocupa x 71..83, el texto empieza en x = 136). El cursor sale de `MENU4_ITEM_Y0`, así que acompaña. Inglés sin cambios (`#if TMNT_LANG == TMNT_LANG_EN`).
- Compilé scenes.c en EN/ES/PT (sin errores; los warnings de variables sin uso ya estaban). NO probado en consola: hay que mirar el menú con y sin el secreto de 4 jugadores en ES/PT.

### 151 · (29/11) ES/PT: el menú de jugadores borraba la mitad del "(C) KONAMI 1989"
- Con la fila de inicio del menú en 18 (DEVLOG 150), `menuDraw4P` limpiaba 8 filas del plano A (`MENU_ROWS_SPAN`) desde `MENU4_ROW`: filas 18..25. La fila 25 (y = 200..207) trae la mitad de arriba del "© KONAMI 1989" del arte (la fila 26 trae la de abajo, y = 208..215), y quedaba cortado. No tenía que ver con el tamaño del logo MD sino con ese borrado, que antes no llegaba (16..23). En ES/PT `MENU_ROWS_SPAN` pasa a 7 (filas 18..24; el 4º renglón del menú es la fila 24): el arte de las filas 25..27 queda entero. Inglés sin cambios.
- Se mantiene el logo MD a su tamaño (arte de Gustavo), no se achicó. (La alternativa si el 4º renglón queda muy cerca del Konami: reescalar el logo a 108 px de alto como el de Genesis, perdiendo detalle de pixel art.)
- Compilé scenes.c en EN/ES/PT. NO probado en consola. Observación pendiente: en la captura de Gustavo "OPÇÕES" del menú se lee como "OP98ES" (los acentos de 2 filas de la fuente arcade con 7 px de alto se confunden al tamaño real).

### 152 · (29/11) Versión 0.6.7
- `GAME_VERSION` pasa de 0.6.6 a 0.6.7 (src/scenes.c; la lee `check_edition.py` para nombrar la ROM). Incluye las ROM en español/portugués (build_rom_lang.bat), los globos y las imágenes traducidas.

### 153 · (29/11) Epílogo en español: sin ¿ de apertura y frases ajustadas
- Pedido de Gustavo: en el epílogo ES solo queda el signo de cierre de las preguntas (el ¿ se leía mal). Se sacó de EPI_5 ("KRANG ...?!"), EPI_6 ("QUEMADOS COMO TOSTADAS ?"), EPI_7 y EPI_8 ("O.. ESCAPARON A LA DIMENSION X ???"). EPI_7 pasa a "VAPORIZADOS COMO UN LICUADO ??" (se mantienen los ?? del original). EPI_9/EPI_10 pasan a "HASTA SABERLO, NADIE DORMIRA" / "TRANQUILO EN SU CAMA.. DIGO, CAPARAZON!" (39 columnas). Portugués e inglés sin cambios. El ¡ se mantiene. Quedan otros ¿ en el ES: "¿SEGUIR?" del HUD y "¿quién apagó la luz?" del globo; a confirmar si van igual.
- Compilé ending.c en EN/ES/PT. Sin probar en consola.

### 154 · (29/11) Cinemática del rescate de April: posiciones de la caída y orden de llegada al techo
- **Escena B (caída por el túnel, `roofSceneB`)**: el orden (Leo, Mike, Don, Raph = filas 0..3 de roof_tiny/far/near) estaba bien; cambian los lugares: `passDrift` pasa de `{ 0, 20, -16, 10 }` a `{ 0, 20, -36, 36 }`. Leo y Mike siguen cayendo casi al centro (Mike 20 px a la derecha); Don cae más a la izquierda (-36 px) y Raph más a la derecha (+36). El corrimiento se suma a todo el recorrido del sprite (abanico desde el punto de fuga hasta que sale de cuadro).
- **Escena C (azotea, `roofSceneCBody`)**: orden de llegada nuevo, el mismo de la B: Leo, Mike, Don, Raph (antes Leo, Don, Raph, Mike). Mike le cae ENCIMA a Leo (arranca 4 ticks después: Leo ya se movió ~15 px) y queda tirado (ANIM_HIT_BEHIND_2) mientras caen Don y Raph; cuando Raph ya aterrizó se levanta (ANIM_GET_UP_2) y es el último en cruzar el vano. Tiempos (ticks de 30 fps): `arriveStart = {4, 8, 24, 38}`, Mike tirado 34 ticks (`arriveDownT`), fin de cada uno: Leo 38, Don 62, Raph 68, Mike 84. Como Leo se suelta justo cuando arranca Raph, nunca hay más de 3 hojas de juego vivas a la vez (igual que antes; el presupuesto de sprites de la escena no cambia).
- Don aterriza 14 px a la izquierda del punto de Mike/Leo y 2 px más arriba (queda DETRÁS de Mike tirado); Raph 14 px a la derecha y 2 px más abajo (delante). Las caminatas tienen duración propia (`arriveWalkT = {22, 22, 26, 18}`) para mantener ~3,8 px por tick con la distancia distinta de cada una al vano (84/98/70 px) y que no patinen. `landDX/landDY/arriveWalkT` son nuevos; `T_C_DOWN` ya no se usa.
- Compilé cinematic_fire.c (sin errores ni warnings nuevos). NO probado en consola: hay que mirar la caída (B), que Mike quede sobre Leo y que los tiempos de la azotea se vean bien. Todos los valores son números sueltos al principio de cada escena, fáciles de retocar.

### 155 · (29/11) Cinemática de April: Mike se queda sentado y después se para
- Pedido de Gustavo: Mike tiene que quedarse en el frame en que está sentado y recién después pararse. Antes usaba la pose de tirado de ANIM_HIT_BEHIND_2 (frame 10 de su hoja, encogido de espaldas) y después los frames 0-1 de ANIM_GET_UP_2. Ahora: mientras está caído (34 ticks) se queda FIJO en ANIM_GET_UP_2 frame 0 (`C_SIT_FRAME`, sentado en el piso), luego 8 ticks en el frame 2 (`C_STAND_FRAME`, agachado incorporándose) y camina. Salté el frame 1 (recostado sobre el codo) porque entre sentado y agachado se vería como volver a acostarse. Mike tiene 3 frames en esa fila; si "sentado" era otro, es cambiar `C_SIT_FRAME`.
- Compilé cinematic_fire.c. NO probado en consola (los pies se anclan con el mismo PLAYER_FOOT_OFFSET: puede haber que bajar o subir un par de px al sentado).

### 156 · (29/11) Nivel de la nieve: 3 soldiers con estrellas junto al tacho + carita 1UP
- Pedido de Gustavo: en la parte del banco / tacho / cartel "LAP CLAP" entran 3 foot soldiers que tiran estrellas ninja (los naranjas, `ENEMY_TYPE_FOOT_SOLDIER_ORANGE`), y al romper el tacho aparece en su lugar la carita de tortuga (`selector_turtle_new_24x16_paleta_titulo.png`): quien la agarra gana 1 vida, suena el SFX de la pizza y el "Cowabunga!".
- `wavesSnow`: oleada nueva `{760, 580, 3, {O,O,O}, {+1,+1,-1}}` entre la de 450 y el tractor (1000). El tacho esta en x 790-838, asi que con la camara clavada en 580 se ve entero. Entran 2 por la derecha y 1 por la izquierda; el tope de vivos del nivel (4/3/3) sigue valiendo.
- Carita: `res/images/lvl_central_park/snow_1up.png` (copia del PNG de Gustavo, ya viene en la paleta de las tortugas = PAL1, igual que `pizza_box`) declarada en `res/level_snow_far.res` (`snow_1up` 3x2 tiles, FAR/FAST) y en `res/level_snow_far.h`. En `level_snow.c`: al primer golpe al tacho (`trashUpdate`, TR_IDLE -> TR_FLY) queda `up1` en su posicion original, el tacho sigue saliendo volando como antes. `up1Update`: flota con un vaiven de 3 px; la recoge cualquier jugador vivo (no KO / no game over) con los pies a <= 18 px en X y <= 14 px en Y de su base; `p->lives++` con tope `PLAYER_MAX_LIVES` (9, el HUD usa un solo digito); `get_pizza_sfx` en CH3 y `cowabunga_vo` en CH2 (como las voces). Si ya tiene 9 vidas igual se consume y suenan. Se queda en el piso hasta que la agarran; fuera de pantalla se libera el sprite y vuelve a crearse al regresar (si cabe en VRAM).
- Compilé level_snow.c en EN/ES/PT con el cross-compiler (sin errores ni warnings). NO probado: no corrí el juego ni un build completo / `check_mapper`; falta ver en consola que la oleada trabe bien la camara, que el soldier naranja use la paleta correcta en este nivel (PAL2) y que la carita se vea/suene bien. Valores sueltos (`UP1_*`, trigX/lockX 760/580) faciles de ajustar.

### 157 · (29/11) Dojo: huecos del piso rotos cuando aparecen los escorpiones
- Reporte de Gustavo (captura): al entrar los escorpiones, los sprites de los huecos del piso se ven corruptos (tiles de otro sprite).
- Causa probable (NO confirmada en consola, es por lo que muestra la captura y por lo que ya pasaba en el skate): el escorpion mide 22x14 = 308 tiles, entonces `sprVramFits` desfragmenta la VRAM (`SPR_defragVRAM`) para hacerle lugar. La mudanza sube de golpe los tiles de todos los sprites movidos y alguna subida se pierde. Los huecos abiertos quedan en un cuadro fijo (`SPR_setFrame` con el mismo cuadro no vuelve a subir nada), asi que se quedan con los tiles del sprite que ocupaba ese lugar antes.
- Arreglo en `dojo_props.c` (`propsHeal`, igual idea que `staticHeal` de level6_1.c): 4 cuadros despues de cada desfragmentacion (`sprDefragCount` cambio) y otra vez a los 40, si la cola de DMA tiene lugar, se sueltan los sprites fijos de huecos, puertas abiertas y canas; los bucles de siempre los recrean en el mismo cuadro con su cuadro actual y eso los sube de nuevo completos. Los candelabros y el escorpion se animan, se reparan solos.
- Compile dojo_props.c en EN/ES/PT (sin errores ni warnings). NO probado en consola ni emulador. Si todavia se ve roto: puede ser una subida perdida por cola de DMA llena sin desfragmentacion (habria que reparar tambien mientras `dojoScorpionAlive() > 0`), o el nuevo sprite de huecos recien creado; en ese caso avisame cuando pasa (apenas entran o cuando muere uno).

### 158 · (29/11) Dojo: puerta del tigre corrupta (misma causa que 157, ahora tambien periodica)
- Reporte de Gustavo (captura): en el cuadro del tigre de la derecha (la puerta pintada, antes de salir) se veian tiles basura; al hacer el tigre su animacion de salida se arreglo; el otro cuadro estaba bien.
- La puerta (`t->door`) y la silueta (`t->sil`) de `dojo_tiger.c` tambien son sprites de un solo cuadro: si una subida de tiles se pierde (desfragmentacion o cola de DMA llena, con las canas y los soldiers en pantalla) quedan rotos hasta que se sueltan. Antes de esto el arreglo del 157 no las tocaba.
- `dojoTigerHeal()` (dojo_tiger.c/.h) suelta puerta y silueta de los tigres dormidos / en el aviso; `dojoTigerUpdate` las recrea en el mismo cuadro. `propsHeal` (dojo_props.c) la llama despues de cada desfragmentacion y, nuevo, cada `PHEAL_PERIOD` = 150 cuadros (~2,5 s) junto con los huecos (cuando la cola de DMA tiene lugar), asi una subida perdida sin desfragmentacion dura como mucho ese tiempo. Puertas abiertas y canas quedan solo con la reparacion posterior a desfragmentar (se procesan despues del escorpion y podrian perder su lugar).
- Compile dojo_props.c y dojo_tiger.c en EN/ES/PT (sin errores ni warnings). NO probado en consola: hay que verificar que no se note un parpadeo cada ~2,5 s en huecos / puerta del tigre (deberia ser invisible: se recrean en el mismo cuadro) y que la rotura ya no aparezca. Si aparece un parpadeo, subir `PHEAL_PERIOD`.

### 159 · (29/11) Fabrica (5-1): tope de 2 lanzas vivas a la vez
- Reporte de Gustavo: ralentizacion en la fabrica cuando todos los foots son los de la lanza.
- Medicion (emulador sin pantalla PicoDrive, ROM de testers del 28/11 sin LTO, el personaje avanza solo golpeando; solo sirve para comparar): la fabrica gasta 60-70% de CPU sin enemigos (el 2-1 ~50%), cada soldier suma ~8-13 puntos; en el tramo de las lanzas (con 2 Mousers vivos que el script no mataba) promedia 96-100% con picos de 110-128% (1,4-1,5 cuadros por cuadro logico). El primer tramo (morados + Mousers + dinamita) da casi lo mismo, asi que no es solo la lanza. No se aislo el costo propio de la lanza (cuadro de caminata ~36 tiles contra ~27 del morado y ~30 del fusil; la lanza tirada es un sprite de 96 px).
- Arreglo (level7_1.c): `waveAliveCap71` (StageLevel.waveAliveCap, el mismo mecanismo de la nieve) limita a `W71_SPEAR_ALIVE` = 2 los vivos en las oleadas de lanzas (waves71 indices 3, 4 y 5: x 356 con 2, x 411 y x 507 con 3); la tercera lanza entra cuando cae una. Solo baja el tope del nivel. Los demas tramos no cambian.
- Compile level7_1.c en EN/ES/PT (sin errores; un warning de `victoryMusicStart` que sale de la copia vieja de headers de mi entorno, no del codigo). NO probado en consola: mirar C/P en la build de testers en ese tramo (x ~411-700 de camara) y que no se sienta vacio con solo 2 lanzas. Si sigue lento, el siguiente paso es recortar el trabajo fijo del nivel (columnas, laseres, capa del frente).

### 160 · (29/11) Version 0.7.0
- `GAME_VERSION` (src/scenes.c) 0.6.7 -> 0.7.0, pedido de Gustavo. Incluye desde la 0.6.7: oleada de 3 soldiers con estrellas y carita 1UP en la nieve (156), reparacion de sprites fijos del Dojo tras desfragmentar la VRAM (157, 158) y tope de 2 lanzas en la fabrica (159). Cambio de una constante, no se compilo aparte (el texto solo se dibuja en el menu).

### 161 · (29/11) Creditos: 9 nombres nuevos en los agradecimientos
- Pedido de Gustavo: sumar a los agradecimientos de los creditos (sin repetir) a editorandyd, dcordobaa12345, Rompking, robf228, sartuzzo, wodahseht, trevor.delicata, thsalvo, omar.fonseca y segajohn99. segajohn99 ya estaba (tester y special thanks), asi que no se agrego. Ninguno de los otros 9 estaba.
- `crEntries` (src/ending.c): EDITORANDYD ocupa el lugar libre de la ultima pantalla (la de PGRASS24); pantallas nuevas: DCORDOBAA12345 / ROMPKING / ROBF228 / SARTUZZO y WODAHSEHT / TREVOR.DELICATA / THSALVO / OMAR.FONSECA (4 nombres cada una, todo en mayusculas, el punto existe en la fuente). Se pasa de 27 a 29 pantallas.
- El tiempo por pantalla se reparte solo segun lo que queda de musica (CR_MUSIC_LEN), asi que cada pantalla de la comunidad se queda un poco menos; el minimo por pantalla es 0,5 s. Las pantallas de nombres son iguales en EN/ES/PT.
- Compile ending.c en EN/ES/PT (sin errores; los warnings de campo `more` faltante son de las entradas que ya estaban). NO probado en consola: mirar que las 2 pantallas nuevas y la ultima con 5 nombres entren en 32 columnas y que la musica termine con la ultima.

### 162 · (29/11) PRUEBA: intro cantada como PCM a 6650 Hz (reemplaza al vgm en la intro y en la cinematica del 1-1)
- Pedido de Gustavo (idea de un usuario: usar el DAC, o sea FM6 en modo PCM, para el tema original despues de "Hang on, April"): volver a la prueba del 18/11, ahora a 6650 Hz, y que suene SOLO eso (sin el vgm) en la intro y en la cinematica antes del 1-1.
- `tools/gen_title_pcm.py 6650` -> res/audio/intro_title_pcm.wav (83.712 B = 12,59 s en ROM, mitad de los 167 KB de 13300 Hz; pico 116/127) y res/audio/intro_title_preview.wav (8 bit 6650 Hz para oirlo en la PC). OJO: res/music/title.wav (el original de 20 kHz) ya no esta en el proyecto, asi que el script parte del PCM de 13300 Hz del 18/11 (respaldado en res/audio/originales_pre6650/intro_title_pcm_13300.wav y ..._preview_13300.wav): se filtra, re-muestrea y re-cuantiza a 8 bit, o sea un poco mas de ruido que si saliera del original. Los .wav estan en .gitignore: viven solo en disco.
- res/audio.res: `WAV intro_title_pcm "audio/intro_title_pcm.wav" XGM2 6650` (activo). res/scenes.h: `INTRO_TITLE_PCM 1`. src/intro_arcade.c (intro, CH2) y src/cinematic_fire.c (cinematica "Fire!!" + titulo del 1-1, CH3 porque CH2 lleva "Hang on, April"): `XGM2_playPCMEx(..., halfRate TRUE)` (sin eso sonaria al doble de velocidad). Con INTRO_TITLE_PCM 1 no se dispara ni el vgm "Opening Demo" ni las 3 voces sueltas (INTRO_VOICE exige XGM2_isPlaying). El vgm sigue en el pack de musica (SOUND TEST) y volver atras es `INTRO_TITLE_PCM 0` + los dos halfRate no importan. res/audio.h: agregue a mano `intro_title_pcm[83712]` (rescomp lo regenera igual en el build; no va en el commit porque ese archivo tiene cambios generados del build de Gustavo).
- Compile intro_arcade.c y cinematic_fire.c en EN/ES/PT (sin errores). scenes.c (title11StopMusic, rama PCM ya existente) no se pudo recompilar en mi entorno por headers viejos de otro cambio (colorMode), sin tocar nada de ahi. NO probado en consola. ROM: +83,7 KB (a 13300 Hz eran +167 KB): hay que correr el build y check_mapper porque la zona NEAR tiene poco margen. Mirar: velocidad/tono correctos, que arranque con el "Fire!!" (cinematica) y con la intro, y que el titulo del 1-1 corte antes de music_level1.

### 163 · (30/11) Intro con PCM a 6650 Hz confirmada: se sacan las 3 voces sueltas y el vgm "FM6 libre"
- Gustavo escucho la prueba del 162 (intro_title_preview a 6650 Hz) y quedo bien: el PCM cantado se queda.
- Recortes (ROM): `INTRO_VOICE 0` (src/intro_arcade.c); las 3 lineas WAV `intro_vo_tmnt / heroes / power` de res/audio.res quedan comentadas (-25.344 B); `music_intro_arcade_vo` ("01b - Opening Demo (FM6 libre)") sale de tools/music_pack.txt y se corrio tools/gen_music_pack.py (pack de 30 a 29 pistas, regenera el bloque XGM2 de audio.res y res/music_ids.h: los indices posteriores se corren un lugar, el codigo usa las macros asi que no cambia). Se estima otros ~4-6 KB; rescomp da la cifra exacta.
- Se queda "01 - Opening Demo" (music_intro_arcade): lo usa el SOUND TEST (BGM01) y es el respaldo con `INTRO_TITLE_PCM 0`. Los archivos (tools/gen_intro_voice.py, res/audio/intro_voice, el vgm 01b) siguen en disco por si se quiere volver; ver el comentario en audio.res.
- Neto de la prueba: +83,7 KB (PCM) -25,3 KB (voces) -~5 KB (vgm 01b) = ~+53 KB.
- Compile intro_arcade.c en EN/ES/PT (sin errores ni warnings), tambien con INTRO_TITLE_PCM 0 + INTRO_VOICE 0. NO probado en consola ni build completo: correr el build y check_mapper (la zona NEAR tiene poco margen) y verificar que el SOUND TEST siga mostrando todas las pistas en su lugar (los indices del pack cambiaron).

### 164 · (30/11) Paso 1 de liberar NEAR: los tiles de fondo de 6-1, Dojo y nieve pasan a la zona FAR
- Pedido (Gustavo): evaluar mover recursos NEAR a FAR y hacer el paso 1. Medido sobre el out/rom.bin de las 00:07 (ya con los recortes del 163): NEAR hasta 0x2F781C = 3038,0 KB, quedan 34 KB de 3 MB. Los tiles de fondo streameados eran lo mas grande que stage_bg.c ya sabe leer desde FAR.
- stage_bg.c es el unico que lee estos BIN y solo en dos lugares (tileCpu y el VDP_loadTileData de slotAcquire), los dos con FAR_SAFE desde el 18/11 (cloaca, garaje, freeway). Los tres niveles usan sbgInitRaw (1D): los tiles nuevos van por CPU, no por la cola de DMA, asi que no cambia el camino de subida. NO se toca stage_bg.c.
- Se mudan: skate_tiles (71.840 B) -> res/level6_1_far.res (nuevo), bg_dojo_tiles (60.864 B) -> res/level_dojo_far.res, bg_snow_tiles (40.000 B) -> res/level_snow_far.res. Los mapas, skate_cols/coloff y las bandas siguen NEAR. Se ajustaron a mano res/*.h (rescomp los regenera) y se agrego el #include del header FAR en level6_1.c y level_dojo.c (level_snow.c ya incluia level_snow_far.h).
- Libera 172.704 B = 168,7 KB de NEAR. Proyeccion (mismo orden de enlace): NEAR ~2869 KB, margen ~203 KB (hoy 34); el valor real lo da check_mapper. Con el paso 2 (sprites FAST, ~155 KB mas) se llegaria a ~358 KB.
- Compile level6_1.c, level_dojo.c y level_snow.c en EN/ES/PT con -DENABLE_BANK_SWITCH=1 (sin errores ni warnings). NO se corrio rescomp, ni el build completo, ni check_mapper, ni se probo en consola. A mirar: que check_mapper muestre el margen nuevo y, en 6-1 (skate), Dojo y nieve, que el fondo no tenga tiles rotos o negros al scrollear (sobre todo en hardware / Everdrive) ni caidas de velocidad.
- Para volver atras: mover las 3 lineas BIN de nuevo a level6_1.res / level_dojo.res / level_snow.res y sacar el extern del *_far.h.

### 165 · (30/11) Paso 2, tanda A: 14 sprites de level1.res pasan a la zona FAR (level1_far.res)
- Probado el paso 1 en consola (6-1, Dojo y nieve de punta a punta sin problemas); check_mapper: NEAR 2869,5 KB, margen 202,5 KB. Sigue el paso 2: sprites FAST que solo carga SPR_addSprite (y su paleta, que queda NEAR). Se hace por tandas para probar de a una.
- Tanda A (level1.res -> level1_far.res, que ya tenia iron_ball): robot_whip, whip_waves, final_turtles, floor_fire, hud4_outline, hud4_label, turtle_portrait, push_start, hurry_sheet, door_lvl_1, ascensor_door, attack_bubble, light_out_bubble, robot_resist_bubble. Ninguno sube sus tiles a mano (revisado: solo SPR_addSprite/SPR_addSpriteEx, sprVramFits(maxNumTile) y palette->data, todo de la estructura NEAR). Se quedan NEAR los que si: sparks, spark_ascensor (sparksLoadFrame), hud_1p/hud_2p, fire_tiles, hp_bar, fuentes. Los comentarios de cada sprite se mudaron con su linea; en level1.res queda un marcador.
- Includes: robot.h (lo usan robot.c, level5_1.c y scenes.c), dojo_props.c, level2_1.c, level7_1.c, level8_1.c y level_snow.c ahora incluyen level1_far.h (scenes.c ya lo incluia). res/level1.h y level1_far.h editados a mano (rescomp los regenera).
- Libera ~49,6 KB de NEAR (solo los *_data de tiles; robot_whip ~33,9 KB). Proyeccion: margen ~252 KB.
- Compile (EN/ES/PT, -DENABLE_BANK_SWITCH=1) de dojo_props, level2_1, level5_1, level7_1, level8_1, level_snow, robot y scenes: sin errores. NO se corrio rescomp, el build completo ni check_mapper; NO probado en consola. A mirar: 1-1 completo (HUD de 1P y 4P, retrato de la tortuga, puertas rompibles, ascensores, fuego del piso, HURRY, globo Attack!!), el robot del latigo (5-1, 7-1, 8-1 y la escena final: cuerpo, laser y globo), globo "who put the light out" (2-1, Dojo, nieve), tortugas del final, PRESS START del P2.

### 166 · (30/11) Paso 2, tanda B: 31 sprites mas pasan a la zona FAR (intro, 1-2, cloaca, garaje, freeway)
- La tanda A (14 sprites de level1) se probo en consola: todo bien. Sigue la B, mismo criterio: solo sprites FAST que cargan SPR_addSprite / SPR_addSpriteEx, sprVramFits(maxNumTile) y palette->data (estructuras y paletas quedan NEAR); los comentarios de cada sprite se mudaron con su linea.
- intro_tmnt.res -> intro_tmnt_far.res (nuevo): intro_turtles, intro_nube_chica, intro_tapa. level2.res -> level2_far.res: shredder_lvl1, april, say_your_prayers, boss_bullet. level3_1.res -> level3_1_far.res: sewer_mouser, sewer_mouser_boom, sewer_mouser_latch, sewer_mis_splash, sewer_hole_0..3, sewer_explosao, sewer_gator, sewer_rat, sewer_missil, sewer_fg_top, sewer_pole. level4_1.res -> level4_1_far.res: april_garage, garage_barrel, garage_car_l/r, garage_oneway, garage_sign20, garage_sign20_fly. level5_1.res -> level5_1_far.res: fw_car_l, fw_car_r, fw_valla.
- Se quedan NEAR a proposito: garage_cone (garage_van.c copia su SpriteDefinition para el sprite "hold" de la camioneta), fw_moto, sk_*, techno_*, sparks, factory_capsule, taladro_capsula (suben tiles a mano o con cola de DMA).
- Includes: intro_arcade.c (intro_tmnt_far.h), factory_fx.c, level7_1.c, mouser_boss.c (level3_1_far.h). baxter.c declara sewer_mouser/_latch con extern propio; scenes.c, rocksteady.h, level3_1.c, level4_1.c y level5_1.c ya incluian su _far.h.
- Libera ~66 KB de NEAR (solo los *_data de tiles). Proyeccion: margen ~318 KB.
- Compile EN/ES/PT (-DENABLE_BANK_SWITCH=1) de baxter, factory_fx, intro_arcade, level3_1, level4_1, level5_1, level7_1, mouser_boss, rocksteady y scenes: sin errores (level4_1.c avisa hudHealSoon implicita en mi arbol de pruebas: no lo toque, ya estaba). NO se corrio rescomp, el build completo ni check_mapper; NO probado en consola. A mirar: intro del arcade (tortugas, nubes, tapa), 1-2 (Shredder, April, "Say your prayers", balas de Rocksteady), 2-1/3-1 cloaca (Mousers, agujeros que se rompen, cocodrilo, rata, misil, caños), 4-1 garaje (carteles, autos, barril, April), 5-1 freeway (autos y vallas) y los Mousers del 7-1 y de factory_fx.

### 167 · (30/11) Version 0.7.1 y pase a main
- `GAME_VERSION` (src/scenes.c) 0.7.0 -> 0.7.1, pedido de Gustavo. Incluye desde la 0.7.0: intro cantada como PCM a 6650 Hz (sin las 3 voces sueltas ni el vgm "FM6 libre"), y la liberacion de la zona NEAR (paso 1: tiles de fondo de 6-1, Dojo y nieve; paso 2, tandas A y B: 45 sprites a FAR). check_mapper sobre la ROM construida: NEAR 2753,7 KB, margen 318,3 KB (antes 34,0 KB). Las tres etapas se probaron en consola (6-1, Dojo, nieve, 1-1, robot del latigo, intro, 1-2, cloaca, garaje, freeway) sin problemas.
- Rama fondo-2-1-detalle pasada a main (avance rapido: main era ancestro, sin conflictos).

### 168 · (30/11) 2-1: el cartel "HIT BUTTONS" del agarre por la espalda salia encima de la tortuga
- Reporte de un usuario: en el 2-1, cuando un foot soldier agarra a la tortuga por la espalda, el cartel hit_buttons aparece sobre el sprite de la tortuga y no arriba de la cabeza.
- Causa: res/player.c, hitButtonsUpdate, ubicaba el cartel con `p->y - HITBTN_HEAD - HITBTN_H - stageCamY`. En el 2-1 (y 8-1 / 9-1) la camara vertical es propia del nivel y stageCamY vale 0, asi que quedaba en coordenadas de mundo: se desplazaba tanto como la camara vertical. Mismo problema que ya tuvieron la sombra del salto (14/11) y el globo del Cowabunga (27/11).
- Arreglo: nuevo hitButtonsFollow(p, sx, sy), llamado desde playerSetSpritePos (como jumpShadowFollow): los pies en pantalla son `sy + PLAYER_FOOT_OFFSET + playerDrawZ(p)` con cualquier camara, y el cartel va a HITBTN_HEAD + HITBTN_H por encima. En los niveles con stageCamY normal da el mismo valor de antes (sy = p->y - FOOT_OFFSET - z - stageCamY); en el 2-1, 8-1 y 9-1, que llaman a playerSetSpritePos con su propia camara despues de updatePlayer, ahora queda bien.
- Compile de res/player.c en EN/ES/PT (-DENABLE_BANK_SWITCH=1) sin errores. NO probado en consola. A mirar: 2-1 agarrado por un foot morado (cartel arriba de la cabeza, con la camara vertical arriba y abajo), 1-1 y un nivel con camara normal (que no cambie), y 2 jugadores.

### 169 · (30/11) Fabrica (7-1): voz + globo "We gotta save Splinter" al entrar las tortugas (EN/ES/PT)
- Pedido: poner res/audio/we_got_to_save_splinter.wav como voice over, que suene cuando el player entra al nivel de la fabrica, con su globo, y los globos en espanol y portugues.
- Audio: tools/gen_we_got_to_save_splinter.py (copia de gen_shell_shock.py) lo deja como los demas VO: puntas recortadas (10 ms antes / 20 ms despues), 6650 Hz, ganancia a rms ~21 % con rodilla tanh desde el 60 % (pico 73 %), fade de 5 ms. 1,274 s, ~8,5 KB en la ROM (NEAR: lo lee el Z80). Linea nueva en res/audio.res: `WAV we_got_to_save_splinter_vo "audio/6650/we_got_to_save_splinter.wav" XGM2 6650`. El original queda en res/audio/.
- Globo: la captura que paso Gustavo es un globo de 64x32 ampliado ~3,2x. Se rehizo a tamano real con la fuente del proyecto sobre el contorno/cola de hang_on_guys (EN_TEMPLATES / make_en_templates en tools/gen_globos_lang.py -> res/sprites/we_got_to_save_splinter_baloon.png, paleta de las tortugas PAL1). ES: "¡Salvemos a / Splinter!"; PT: "Vamos salvar / o Splinter!" (las frases literales no entraban en 64 px). Salida ES/PT en res/images/lang/<es|pt>/ (mismo script) y fila nueva en LANG_ASSETS de tools/gen_lang_res.py (--check: 32 imagenes x 3 idiomas, faltan 0).
- Sprite `we_got_to_save_splinter_bubble` (8x4 tiles, FAST) en res/level7_1_far.res (FAR: solo lo carga SPR_addSprite).
- src/level7_1.c: saveSplinterUpdate71, llamada desde levelUpdate71. La primera vez que corre (el bucle del nivel arranca cuando termino la intro de los Mousers y las tortugas empiezan a caer) toca la voz en SOUND_PCM_CH2 (prio 15, halfRate) y crea el globo (si sprVramFits); el globo sigue la cabeza de P1 (pies - Z - 66 px - 32 px de globo, con la punta de la cola en la columna 38) y se saca cuando termino la voz + 6 cuadros. Se clampa a la pantalla y a y>=4 mientras cae. Una vez por entrada al nivel (levelInit71 reinicia el estado; levelRelease71 libera el sprite). Con 2 jugadores el globo va sobre P1.
- Compile de src/level7_1.c en EN/ES/PT (-DENABLE_BANK_SWITCH=1) sin errores ni warnings; los PNG se revisaron en una vista ampliada. NO probado en consola (no hice build completo ni rescomp). A mirar: que la voz suene una sola vez al entrar y no se pise con la musica del nivel, posicion del globo sobre la cabeza de P1 mientras cae y despues de aterrizar, legibilidad de ES/PT, 2 jugadores, y NEAR en check_mapper (se espera ~8,5 KB menos de margen por el PCM).

### 170 · (30/11) Vidrios que caen cuando se rompe una ventana (2-1 y fabrica)
- Pedido: con res/sprites/glass_falen.png (sprite simple de Gustavo, 44x42, dos grises) que aparezcan brevemente vidrios cuando se rompe una ventana y se muevan hacia donde sale el foot soldier.
- Paleta: los sprites de las ventanas se dibujan con PAL0 (la del fondo), asi que el gris tiene que ser un INDICE de la paleta de cada fondo. El gris claro 222 esta en el indice 14 de lvl21_pal (2-1) y en el 5 de bg_factory (fabrica): son indices distintos, por eso hay dos PNG. tools/gen_glass_fall.py (nuevo) parte de glass_falen.png (que queda como fuente), lo centra en 48x48 (6x6 tiles; rescomp pide multiplos de 8), pasa los dos grises (206 / 222, el segundo es un solo pixel) al gris claro del fondo y escribe res/sprites/glass_fall_21.png (indice 14) y glass_fall_71.png (indice 5). Verifica con un assert que ese indice sea (222,222,222).
- Sprites: l21_glass_fall en res/props_2_1_far.res y factory_glass_fall en res/level7_1_far.res (6x6, FAST; FAR: solo los carga SPR_addSprite).
- src/glass_fall.c/.h (nuevo, compartido): glassFallStart(def, cx, cy, dir) / glassFallUpdate(camX, camY) / glassFallRelease. Hasta 2 a la vez; el sprite arranca en el centro de la ventana, va en la direccion del soldier (dir -1 = izquierda, como initEnemyKickSpawn) a 2 px/f, cae con la misma gravedad que la patada de la ventana (Q8 64, ~84 px en 28 cuadros), parpadea los ultimos 8 cuadros y se libera. Profundidad SPR_MAX_DEPTH-1: delante de la ventana rota (pegada a la pared) y detras de soldiers y tortugas. Si no hay VRAM (sprVramFits) simplemente no sale.
- 2-1: streetBreakWindow (street_2_1.c) lo dispara una sola vez por ventana, junto al sonido, desde el centro de la ventana (winDef); streetUpdate lo mueve y streetReleaseAll lo libera. Fabrica: window71Spawn (level7_1.c) lo dispara la primera vez que se rompe cada ventana (centro del cristal, y=28); window71Update lo mueve y levelRelease71 lo libera.
- Compile de glass_fall.c, street_2_1.c y level7_1.c en EN/ES/PT (-DENABLE_BANK_SWITCH=1) sin errores ni warnings. NO probado en consola ni con rescomp (no corri el build completo). A mirar: que el gris se vea (en ambos fondos) y no un color raro, que arranque centrado en el cristal y vaya hacia donde sale el soldier, duracion/velocidad, las ventanas laterales en diagonal del 2-1 (Robodyne / edificio K), varias ventanas seguidas, y que no falte VRAM en 2-1.

### 171 · (30/11) Reportes de testers v0.7.0: April 1-2, moto del freeway, sombras Yellow, volumen SFX y cuelgue epilogo -> creditos
Cinco reportes (v0.7.0 ingles, dos testers; anteriores a los cambios de ahorro de espacio):
- **April (1-2) mas amarilla**: tools/gen_april_l12.py ahora "amarillea" el mono (indice 7 naranja -> 6 amarillo del soldado/April de niveles posteriores) y deja el indice 8 (marron dorado) solo en el borde, para que no pierda contorno. Regenera res/sprites/april_l12.png (solo la imagen; paleta sin tocar). Hecho a ojo con comparativas, no visto en consola.
- **Motos del freeway (5-1) sin sonido**: res/audio/6650/gen/motorcycle.wav (tools/gen_motorcycle_sfx.py) es un SONIDO SINTETICO PROVISIONAL, a reemplazar por una muestra real (mismo nombre de archivo, 6650 Hz mono 8 bit). audio.res: WAV motorcycle_sfx. level5_1.c: suena una vez por tanda de motos (bikeSfx, cuando la primera moto entra a pantalla), CH2 prio 13 y, si esta ocupado, CH3 prio 14. .wav esta ignorado por git: hay que copiar el archivo a mano en cada checkout.
- **Sombras del soldier Yellow**: la sombra va horneada en el arte; los frames de patada voladora (fila 13, cols 1-3 de Foot_Soldier_Yellow_boomerang.png) no la tenian. tools/gen_yellow_shadow.py (idempotente) dibuja una elipse indice 13 bajo los pies solo sobre pixeles transparentes. NO toque los frames de pared, de salto de cornisa ni los fx (no corresponde sombra). Nota: el soldier Purple tiene los mismos frames aereos sin sombra; lo dejo igual porque nadie lo reporto.
- **Efectos mas bajos que la musica**: scenes.c playMusicRaw aplica MUSIC_MASTER_PCT = 75 al volumen FM/PSG (100 = comportamiento anterior). Un solo numero para afinar.
- **Pantalla negra + sin sonido tras el epilogue (Mega Mode con Raph), nunca llega a creditos**: NO resuelto, causa no encontrada. Sospecha: la familia de corrupcion stack/heap (DEVLOG 23/11 y 24/11; showScene91 usa ~944 B de locales y level9_1/8_1/2_1 aun tienen Player p1..p4 en stack) que se manifiesta en MEM_pack/SPR_end del cambio epilogo->creditos. No cambie nada a ciegas: en builds con -DTMNT_TESTER=1, ending.c dibuja un codigo de 2 caracteres abajo a la izquierda (E1-E4 en showEpilogue, C0-C9 en showStaffCredits; se borra al terminar el fade de creditos). Si se cuelga, el ultimo codigo visible indica el paso. Pendiente: pedir a los testers un build TESTER y el codigo.
- Compile de level5_1.c, scenes.c y ending.c en EN/ES/PT sin errores (warnings preexistentes). NO probado en consola ni con rescomp/build completo.
- (30/11, tarde) Primer test del tester-build en consola (Gustavo, Mega Mode): el epilogo pasa por E1/E2, aparece C0 y despues carga bien el cartel de Game Over: NO se colgo (no reproducido). El cuelgue de los testers sigue sin explicacion: puede que ya no ocurra en el build actual (ahorro de espacio / heap) o que dependa de algo que este test no repitio; hay que seguir pidiendo reportes. Efecto colateral mio: endTrace forzaba a blanco los colores 1..3 de PAL0 (la fuente usa 1..3: cara/medio/sombra), por eso en el epilogo la sombra azulada de las letras se veia blanca. Ahora solo los fuerza si la paleta esta en negro (fundido). Compila EN/ES/PT; sin probar en consola.
- (30/11) Hipotesis de Gustavo: el cuelgue viene de la carga de iniciales (hiscore.c). Encaja: su prueba salto directo al epilogo, sin puntaje de la partida (s_finalPlayed vacio, m = 0), asi que showHiscoreEntry no entro en hsEntryAll; un tester con partida real SI (puntaje -> iniciales); y showHiscoreEntry arranca con XGM2_stop() (sin sonido) y hsSceneBegin deja la pantalla negra. Sin embargo los testers dicen "nunca llego a creditos": si saltaron epilogo y creditos con START cuadra; si vieron/escucharon creditos, no. No tengo evidencia directa. Agregue marcas TESTER en hiscore.c (fila 0, arriba a la izquierda): H0 entrada, H1 tras hiscoreLoad, "H2 n m" (jugadores / los que entran en la tabla), H3 antes de hsEntryAll, A1-A3 dentro (SPR/gfx/portraits), A5 fin del tiempo, A6-A7 hsSceneEnd, H4 vuelta, H5 tras guardar SRAM. Para probar: jugar un nivel y sumar puntos (para que haya puntaje) y llegar al epilogo con el atajo de test; saltar creditos. Compila EN/ES/PT; sin probar en consola.

### 172 · (30/11) ILLEGAL INSTRUCTION en el ascensor del Technodrome (8-1): heapGuardFix en los bucles propios
Reporte (Gustavo, build tester): en el ascensor del Technodrome, antes de que baje, con los foots saliendo, tiro uno hacia la pantalla -> pantalla "ILLEGAL INSTRUCTION, Offset A10002", la musica sigue (el Z80 vive). Lectura del volcado:
- PC = 0x88A10002: salto por una direccion de retorno pisada con datos de PIXELES (la pila sobre SP es 8889 19A0 6689... = tiles). a0 = 0x296CBA = inicio exacto de techno_pillar_head_animation0_frame6_tileset_data (symbol.txt), a1 = E0FFF7B4 y d2 = E0FFF5B4: un bloque de 512 bytes en 0xFFF5B4-0xFFF7B4, o sea sobre la pila viva (SP = 0xFFF766: 2201 de 2560 B usados). Es EXACTAMENTE la firma de DEVLOG 23/11 y 24/11 (a1=E0FFF7CA, d2=E0FFF5CA): un pico de pila pisa el centinela del heap (0xFFF5FE) y el siguiente MEM_alloc (descompresion de tiles) entrega como libre un bloque que pisa la pila.
- Por que en 8-1: showScene81 usa 1068 B de pila solo en sus locales (Player p1..p4 en la pila; medido con -fstack-usage), y a eso se suman bucle principal + SPR_update + unpack. El lanzamiento hacia la pantalla (sprite grande foot_scale_throw) es un camino mas profundo/pesado. heapGuardFix() corria en los cambios de escena y en stage_level.c / scenes.c (cada cuadro), pero NO en los bucles propios de level8_1.c, level9_1.c y level2_1.c.
- Cambio: heapGuardFix() cada cuadro justo antes de SPR_update en esos tres bucles (+ #include "heap_guard.h"). Es barato (una comparacion) y no usa heap. NO evita el pico de pila en si: repara el centinela antes del siguiente MEM_alloc. Compila EN/ES/PT; no probado en consola, y no se si cubre todos los casos (si el pico y el MEM_alloc ocurren en el mismo cuadro, no).
- Pendiente (decision): bajar de verdad la pila de 8-1/9-1/2-1 (Player p1..p4 -> static: libera ~1 KB de pila pero lo toma del heap; necesita probar en consola cuanto heap libre queda en cada nivel) o subir STACK_SIZE.

### 173 · (30/11) El aterrizaje del Mouser (mouser_landing_sfx) suena en TODOS los Mousers que caen
Pedido de Gustavo: los SFX de los Mouser de The Sewer, tambien en todas sus otras apariciones, incluidos los Mousers de otro color que suelta la nave de Baxter al final de la cloaca. El golpe (mouser_hit_sfx) y la explosion (sfxBoom 12) ya salian de la misma rata (baxter.c), asi que valian en todos los niveles; lo unico que era solo de los huecos de la cloaca era el golpe al aterrizar (landSfx, 27/11). Ahora:
- baxter.c ratSpawnFromShip (nave de Baxter, final de la cloaca; tambien la nave en 5-1): landSfx = 1.
- baxter.c baxterRatSpawnLeap (salto del jefe Mouser, Mega Mode): landSfx = 1 (antes "no suena").
- level7_1.c (huecos de la fabrica): baxterRatSpawnAt(..., TRUE) (antes FALSE).
- Mismo canal/prioridad que antes (CH2 prio 9, cae a CH3). El chillido de las ratitas chicas (little_mouse_sfx, 3-1) NO se toco: no son Mousers. Compile de baxter.c y level7_1.c en EN/ES/PT sin errores; no probado en consola. A oir: que no sature en el jefe Mouser (varios saltos seguidos) ni tape otros efectos.

### 174 · (30/11) April (1-2): se vuelve a los colores de antes
El "amarilleado" de DEVLOG 171 (tools/gen_april_l12.py yellowize + res/sprites/april_l12.png) no quedo bien. Se restauran la imagen y el script tal como estaban antes (commit 06e8c74). El reporte del tester ("April needs to be more yellow like later levels") queda pendiente: se lo encarga Gustavo al artista.

### 175 · (30/11) Garaje (4-1): las tortugas de arriba bajan solas antes de que entre la camioneta
Reporte de un tester (v0.7.0, Everdrive, con capturas): "al vencer al jefe, las tortugas de la parte de arriba deben bajar solas a la altura de la flecha roja para que no se superpongan los sprites". La camioneta entra por la izquierda sobre el piso de arriba (mundo y ~128-160) y la tortuga que se quedo ahi quedaba encima de la camioneta (en la captura, Leo parado sobre la carroceria).
- garage_van.c, VS_ENTER: antes de mover la camioneta, cada tortuga con p->y < VAN_CLEAR_Y (200, la altura de la flecha: punta a ~y 200 en la captura de 320x224 escalada) camina derecho hacia abajo hasta VAN_CLEAR_Y con playerCutsceneWalkTo (x sin cambiar); las que ya estan mas abajo no se mueven. Recien cuando bajaron todas (o a los VAN_CLEAR_MAX = 150 cuadros, por si alguna se traba) entra la camioneta.
- El sonido de la camioneta (car_sfx) se movio de "fin del SETTLE" a "arranca la entrada", para que no suene ~1 s antes de que se vea.
- Despues, el abordaje de siempre (VS_BOARD: caminan a VAN_WAIT_Y y saltan adentro).
- Compile de garage_van.c en EN/ES/PT sin errores ni warnings. NO probado en consola. A mirar: que la altura 200 coincida con la flecha, que bajen sin traba (con 1-4 tortugas, una de ellas muerta/game over), que la camioneta no las tape al entrar, y que el abordaje siga igual de bien desde ese piso.

### 176 · (30/11) Vida extra cada 200 puntos (antes 100)
Pedido de Gustavo: "cambiemos la condicion para ganar vidas, que sea a los 200 puntos". res/player.h: PLAYER_EXTRA_LIFE_PTS 100 -> 200 (addPlayerScore cuenta por "multiplo cruzado": una vida al pasar 200, 400, 600...). Sigue valiendo solo en DIFICULTAD_NORMAL (en ARCADE no hay vidas extra) y con el tope de 9 vidas (PLAYER_MAX_LIVES, el HUD usa un digito). Es un #define de player.h: todos los .c que lo incluyen recompilan. Compile de player.c sin errores; no probado en consola. Ojo: las vidas extra ya ganadas en una partida no se tocan; el puntaje total de la partida no cambia, solo cuantas vidas da.

### 177 · (30/11) Codigo de prueba A B A C A B B: sin dano y todo muere de un golpe
Pedido de Gustavo (para testear mas rapido, como el codigo de antes): en la pantalla de cantidad de jugadores, A B A C A B B prende el modo de prueba; tipearlo de nuevo lo apaga (Cowabunga al prenderlo, sonido de pausa al apagarlo). Es un global (cheatGod, res/player.c / player.h): vale hasta apagar la consola y NO se guarda.
- Sin dano: playerCanBeHit / playerCanBeHitAir devuelven FALSE; playerEnterKO no hace nada (repone la barra); el agarre de foot (damagePlayer) no resta barra; updatePlayer repone la barra llena cada cuadro (cubre lo que no pasa por playerCanBeHit: la caida a la boca de tormenta etc. no se tocan).
- Muere de un golpe: macro CHEAT_DMG(d) (player.h: 999 con el modo prendido) en cada resta de vida: enemy.c (todos los foot soldiers), baxter.c (nave de Baxter), baxter_fly.c, bebop.c, rocksteady.c, krang.c, granitor.c, shredder_boss.c, shogun.c, tora.c, traag.c, mouser_boss.c, robot.c, frosty.c, dojo_tiger.c, dojo_scorpion.c. Los Mousers/ratas ya morian de un golpe.
- Lo que sigue valiendo: los jefes conservan sus ventanas de invulnerabilidad / fases (si no se los puede golpear en ese momento, no se los puede golpear); el codigo solo hace que UN golpe que conecta alcance. El codigo vive en scenes.c (showPlayerSelect), junto al Konami.
- Compile de player.c, scenes.c y los 16 .c de enemigos/jefes en EN/ES/PT sin errores. NO probado en consola. El cambio es en player.h: hay que recompilar todo. Nota: como el codigo es publico (no esta detras de TMNT_TESTER), los testers podrian descubrirlo; si no se quiere, se puede envolver con #if TMNT_TESTER.


### 178 · (30/11) Puntos de los props: reglas del arcade (feedback de testers)
- Regla: golpear un objeto da +1 (cono, barril, parquimetro / cartel 20 MPH, hidrante, tacho de nieve, candelabro del dojo, misil de la cloaca, chica del skate que ya lo daba); matar foot soldiers con esos objetos NO da puntos.
- level4_1.c: +1 al golpear cono / barril / cartel 20 MPH (el cartel ONE WAY no); se saca el punto de las muertes por explosion del barril, cartel volando y cono volando.
- level2_1.c / street_2_1.c / meters_2_1.c: +1 por cada golpe al hidrante y al parquimetro; sin punto al matar con el chorro del hidrante ni con el parquimetro volando.
- level_snow.c: +1 al golpear el tacho; sin punto al matar con el tacho volando. dojo_props.c: lo mismo con los candelabros.
- level3_1.c: los misiles de la cloaca ahora se destruyen con un golpe de la tortuga (misma lane, a la altura del misil): explotan y dan +1. Antes solo se esquivaban.
- Sin cambios: las tapas de alcantarilla devueltas siguen dando +1 por kill; el +1 por kill normal de la tortuga tambien. No existe un farol interactivo en el codigo (los de la nieve son fondo), asi que queda pendiente.
- Compile de los 7 .c en EN/ES/PT sin errores. NO probado en consola.

### 179 · (30/11) Cloaca: la reja lastima al tocarla y el hueco 3 llega sano
- Feedback de testers (arcade): la reja de la cloaca no se puede tocar sin lastimarse, y el hueco de donde salen los Mousers (el de despues de las rejas) ya estaba abierto al llegar.
- level3_1.c swPoleUpdate: antes la reja solo pegaba al caer cerca del piso y 8 cuadros despues de clavarse; ahora, en TODO momento (cayendo, clavada y subiendo; arriba esperando pasa por encima) pega a la tortuga que la toca: |dx|<=14 del eje, |dy|<=10 de la punta y punta a menos de SW_POLE_HIT_OFF + salto de la tortuga del piso. Mismo golpe duro (3 barras, derriba). Sin hitMask: la protege la invulnerabilidad normal (playerCanBeHit). SW_POLE_HIT_T quedo sin uso (se saco el define).
- Hueco 3 ({861,71}, 5 Mousers en la oleada x 844): era el unico hueco de las oleadas sin parche de pared sana, por eso se veia roto desde que se llegaba. Parche nuevo res/images/lvl_3_sewer/sewer_hole_4.png (caja 848,88 48x40 del fondo, generado con tools/gen_sewer_holes.py, BOXES ahora tiene 5 cajas; los 4 PNG anteriores salen identicos), declarado en level3_1_far.res (6x5 tiles) y en swPatchDef (SW_PATCH_N 5, x 848, y 56). Se raja como los demas cuando arranca la oleada.
- Compile de level3_1.c en EN/ES/PT sin errores (con el extern de sewer_hole_4 puesto a mano en el header generado). NO se corrio rescomp ni la consola: hay que recompilar todo.

### 180 · (30/11) Bebop (2-1) no podia pegarle a las tortugas arriba ni abajo de la calle
- Feedback de testers: Bebop no le pega a las tortugas cuando estan arriba o abajo.
- Causa: BEBOP_LANE_TOP/BOTTOM (500 / 620) recortaban la lane de Bebop (bebopClampLane) mas adentro de lo que puede pisar la tortuga (lvl21WalkTop da 488 en X 2400-2460 y el piso llega a 634). En los bordes quedaban 12-14 px de diferencia de lane y sus tolerancias son -5..+7 (contacto: golpe, embestida) y 3 (aro), asi que nunca conectaba.
- bebop.h: BEBOP_LANE_TOP 480 (el tope real lo sigue dando la tabla del nivel) y BEBOP_LANE_BOTTOM 634 (= LVL21_WALK_Y_MAX). La arena del 4-1 (arena41) no cambia: ahi la diferencia maxima es de 4 px y entra en la tolerancia.
- Compile de bebop.c, level2_1.c y level4_1.c en EN/ES/PT sin errores. NO probado en consola. A mirar: que Bebop no se pase del borde de la pantalla al seguir a una tortuga pegada al fondo.

### 181 · (30/11) Los restos de Granitor, Traag y Shredder se quedan en pantalla
- Feedback de testers (capturas del arcade): despues de vencer a esos jefes queda en el piso el montoncito de rocas de Granitor, los restos de Traag (con la paleta un poco menos brillante / dorada) y, de Shredder, un solo sprite: el verdadero tirado.
- granitor.c: al terminar la muerte ya no suelta el sprite; en GRAN_GONE sigue dibujando el cuadro GRAN_DMG_PILE y lo reposiciona con la camara (granitorUpdate). Lo suelta granitorRelease (fin del nivel).
- traag.c: idem con el cuadro del montoncito (TRAAG_ANIM_DEFEAT 1), reposicionado con camX/camY (el 8-1 tiene camara vertical). Paleta nueva traagPalHeap (30 % hacia el gris y 80 % de luz, calculada de traagPal en traagSpawn) que se carga en PAL3 cuando aparece el montoncito. PAL3 es solo de Traag y sus misiles; las explosiones van en PAL2.
- shredder_boss.c: el verdadero (no la copia) termina el desvanecimiento con el sprite de la caida de la copia (SHRED_ANIM_B_DEATH, cuadro 2, tirado) en vez de soltarlo. level9_1.c: despues de GONE el sprite se mantiene L9_CORPSE_SECS (2 s) antes de que explote el tecnodromo y se lo suelta ahi, porque PAL2 (la paleta de Shredder) pasa a ser la de las explosiones y lo pintaria de naranja. Las copias se sueltan al instante como antes.
- Compile de granitor.c, traag.c, shredder_boss.c y level9_1.c en EN/ES/PT sin errores ni warnings. NO probado en consola. Pendiente a mirar: que el sprite de Shredder tirado quede bien ubicado (usa el mismo anclaje que el cuadro de la copia) y cuanto dura en pantalla.

### 182 · (30/11) 9-1: contra Krang las tortugas suben hasta el mismo tope que contra Shredder
- Feedback de testers (capturas con una linea verde = tope contra Krang, 172, y una azul = tope contra Shredder, 148): el tope de arriba contra Krang tiene que llegar hasta la linea azul.
- level9_1.c: L9_KRANG_LANE_T 172 -> L9_LANE_T (148). Se usa tanto para el tope de las tortugas (setPlayerLane) como para la lane de Krang (krangSpawn): con Krang en 172 y una tortuga arriba de todo la diferencia de lane (24 px) quedaba fuera de lo que sus golpes toleran (mismo fallo que Bebop, DEVLOG 180). Efecto: la cabeza de Krang (es alto) puede pasar por detras del HUD cuando esta arriba.
- Compile de level9_1.c en EN/ES/PT sin errores. NO probado en consola.

### 183 · (30/11) Bebop y Rocksteady: la patada voladora gana a la embestida
- Feedback de testers: cuando Bebop o Rocksteady embisten, la patada voladora no les hacia dano y encima la tortuga salia volando por el choque.
- Causa: en cada cuadro el jefe se mueve y resuelve el choque (bebopContact / rsContact) ANTES de que el nivel pruebe el golpe de la tortuga, y el choque alcanzaba a la tortuga en pleno salto (playerCanBeHit), asi que la mandaba a volar sin que la patada llegara a conectar.
- bebop.c / rocksteady.c: bebopContact y rsContact reciben kickWins. En la EMBESTIDA (y el amague) se salta a la tortuga que esta en patada voladora (isPlayerJumpKicking): no se come el choque y la patada le saca vida al jefe como cualquier golpe (armadura / invulnerabilidad de la embestida sin cambios: sigue sin cortarla). La patada y el uppercut / patada del jefe siguen pegando como antes. Vale para el 2-1, 4-1 y 7-1 (el choque doble tambien).
- Compile de bebop.c y rocksteady.c en EN/ES/PT sin errores. NO probado en consola. A mirar: que en la embestida la patada reste vida (la armadura da un golpe cada BEBOP_CHARGE_HIT_CD / chargeHitCD cuadros) y que no se vuelva demasiado facil esquivar la embestida saltando con patada.

### 184 · (30/11) 8-1: la puerta que tira Traag lastima a las tortugas
- Feedback de testers: la puerta que sale volando cuando entra Traag no hacia dano (era solo un sprite).
- level8_1.c: la puerta volando (techno_door_fly, 64x96) ahora pega a las tortugas que cruza: lane L8_DOORFLY_LANE 2740 (el borde de abajo de la puerta, donde pisa Traag) +-L8_DOORFLY_TOL_Y 20, |dx| del centro de la puerta al centro de la tortuga <= L8_DOORFLY_REACH (38). Golpe duro de L8_DOORFLY_BARS 2 barras con playerHitBarsKnockdownAir (tambien derriba a la que esta saltando), sale hacia donde va la puerta (izquierda), con hit_turtles, una sola vez por tortuga (doorHitMask). Los numeros (lane, alcance, 2 barras) son a ojo, no del arcade.
- Compile de level8_1.c en EN/ES/PT sin errores ni warnings. NO probado en consola. A mirar: que la lane/alcance peguen a una tortuga parada en la linea de la puerta y no a las que estan lejos, y la cantidad de barras.

### 185 · (30/11) Beso de April: la "sombra" negra en hardware real
- Reporte de tester (Mega Drive 2 VA0 PAL, Everdrive): aparece una "sombra" (franja negra por el borde de afuera del pelo / campera de April) cuando April besa a la tortuga. Las fuentes y los .bin estaban bien (los 24 cuadros se reconstruyen pixel a pixel), asi que no era el arte.
- Causa mas probable: kissApply aplicaba el delta con VDP_setTileMapXY + `pos % 40` + `pos / 40` por entrada (~450 ciclos). Los cuadros 11 (inclinarse) y 17 (el beso) cambian ~400 entradas (110-123 de BG_B + 281 de BG_A): ~180.000 ciclos = mas de un cuadro de video, fuera del vblank, con la pantalla ya dibujandose. BG_B (la silueta negra de April, indice 15) se escribia ENTERA antes que BG_A (April): durante ese cuadro se veia la silueta de la pose nueva sin los tiles de April encima = la franja negra del lado de afuera (justo hacia donde se mueve April). En emulador pasa igual de rapido y casi no se nota; en hardware se ve.
- tools/gen_cut_kiss.py: kiss_delta.bin pasa a TANDAS: por plano, n tandas de (desplazamiento = fila * 64 + columna en el plano de 64 de ancho, largo, largo x entrada u16); una tanda = entradas contiguas de una misma fila. 3664 B -> 2614 B. La verificacion decodifica el formato nuevo y reconstruye los 24 cuadros pixel a pixel (OK). res/cut_kiss_near.h: kiss_delta[2614].
- cut_scenes.c: kissApply escribe directo al VDP (VDP_setAutoInc(2) una vez; un cambio de direccion por tanda, sin divisiones, de a dos entradas por escritura de 32 bits, ~24 ciclos por entrada): ~400 entradas = ~10.000 ciclos, entran en el vblank (se llama justo al volver de SYS_doVBlankProcess). Recibe la direccion del plano (VDP_BG_B / VDP_BG_A).
- Compile de cut_scenes.c en EN/ES/PT sin errores (los 2 warnings de la linea 693 son anteriores); sin divisiones en showCutKiss. NO probado en consola ni en emulador y no puedo reproducirlo desde aca. A mirar en hardware: que la franja negra no aparezca en el cuadro del beso (y que no haya parpadeo al inclinarse). Si sigue, el siguiente paso seria sacar la silueta negra de BG_B donde April la tapa.

### 186 · (30/11) 8-1: las bolas del ascensor le pegan a la tortuga de abajo
- Feedback de testers: las bolas no pegan a las tortugas si estan abajo del todo del piso del ascensor.
- Causa: techno_hazards.c sacaba las bolas por 5 lineas de profundidad (ly 10, 32, 54, 76, 98, +-3 al azar) y el golpe tiene alcance vertical +-BALL_DY (10): lo mas bajo cubierto era ly ~111, y el piso llega a L8_FLOOR_B = 120 (los pies bajan hasta ahi). En las ultimas filas la bola pasaba por arriba sin tocar.
- BALL_LINES 5 -> 6, ballLines = { 8, 30, 52, 74, 96, 116 } (cada ~21 px; la ultima cubre hasta ~129): no queda fila del piso sin cubrir. El ciclo de salida pasa a 6 + BALL_RAND (3) = 9 bolas. Sin otros cambios (daño, alcance horizontal, pique).
- Compile de techno_hazards.c en EN/ES/PT sin errores ni warnings. NO probado en consola. A mirar: que la bola de la linea de abajo pique dentro de la pantalla (arranca a z0 = 56 + ly/2) y que le pegue a la tortuga pegada al borde de abajo.

### 187 · (30/11) 5-1: los motoqueros del auto amarillo ya no desaparecen al pegarles
- Feedback de testers: los dos motoqueros foot soldier que siguen al auto amarillo desaparecen cuando les pega una patada voladora, en vez de caer al asfalto y explotar.
- Causa (por VRAM medida con rescomp, NO reproducido): en la oleada WT + B2 + CY (auto amarillo + 2 motos) la VRAM de sprites esta casi llena (auto fw_car_l 137 + fw_car_r 119 tiles, motos 79, mas los soldiers que saltan del auto, 53-62 c/u). Al pegarle al de la moto hacian falta foot_soldier (56 tiles, el que cae y explota) + fw_moto_alone (84, la moto sola): riderFall fallaba en silencio (sprVramFits) y bikeGoAlone devolvia FALSE, que mandaba la moto a `dead` = desaparecian moto y soldier sin explosion. En las demas oleadas de motos sobra VRAM y andaba.
- level5_1.c: el golpe queda anotado (bike[i].hurt: suena el golpe, suma el punto, no se vuelve a golpear) y el cambio se hace en bikeResolve, que se reintenta cada cuadro hasta que hay VRAM para los DOS (SPR_getFreeVRAM >= 84 + 56): crea la moto sola (reemplaza a la de con soldier en el mismo cuadro) y lanza al soldier que cae y explota (riderFall ahora devuelve bool; si la moto ya es sola y falta el soldier, solo reintenta ese). Nunca mas pasa a `dead`. Mientras falte, la moto sigue con el soldier (y pega como siempre) y bikesUpdate pone sprVramReserve = lo que falta (140, o 56) para que las altas nuevas de sprites (soldiers que saltan del auto) no se lo coman; bikeResolve la apaga mientras pide y bikesRelease la deja en 0.
- Compile de level5_1.c en EN/ES/PT sin errores (el warning de la linea 68, SbgRaw, es anterior). NO probado en consola. A mirar en la oleada del auto amarillo: que al pegarle al motoquero (con patada voladora) caiga y explote y la moto siga sola; que no tarde demasiado (si la VRAM no se libera antes de que la moto salga de pantalla, sigue viendose entera y se va con el soldier) y que el auto no deje de soltar soldiers mucho tiempo (la reserva solo vive mientras hay una moto golpeada pendiente).

### 188 · (30/11) Hiscore: la SRAM no se guardaba en BlastEm ni en la Everdrive X7 (cabecera SEGA SSF)
- Reporte de un usuario del canal de YouTube (v0.7.0): en BlastEm sale "KDEBUG MESSAGE: hiscore: the SRAM did not save the data (is it not mapped?)" y en una Mega EverDrive X7 tampoco guarda; en Ares anda (crea un .srm de 32 KB). Sospechaba un conflicto entre la cabecera "SEGA SSF" y el mapeo de la SRAM.
- Causa (por documentacion y codigo de BlastEm, NO reproducido): la FULL lleva "SEGA SSF" en la cabecera. Con esa cabecera BlastEm implementa un subconjunto del mapper EXTENDIDO de la Mega Everdrive (log de sega_mapper.c: "implements a subset of the extended Sega mapper from the Mega Everdrive when 'SEGA SSF' is present") y las Everdrive X / Pro hacen lo mismo: el registro clasico 0xA130F1 (SRAM_enable de SGDK) deja de valer. Ahi los registros son de 16 bits desde 0xA130F0 (CTRL0 = desbloqueo: bit 15 "P" en cada escritura, bit 13 "W" para escribir a lo mapeado; CTRLn = ventana de 512 KB n) y la SRAM es el BANCO 31 de cualquier ventana (la X en la mitad de arriba: 0x240000 en la ventana 4; la Pro en toda). hsSramIO escribia por 0xA130F1, la relectura fallaba (3 intentos) y salia el KLog.
- hiscore.c: dos modos de SRAM (hsSramMode: 0 sin determinar / 1 clasica / 2 extendida). Clasica = como antes (A130F1, bytes impares desde 0x200001: LITE, Ares, flash carts con SSF "de verdad"). Extendida (solo TMNT_FULL, hsMedIO): ints apagadas + Z80 frenado, CTRL0 = 0x8000, REGION 6 (0x300000: solo datos FAR, el codigo esta todo en NEAR < 0x300000, asi que no se pisa el que corre) -> banco 31 con el byte 0xA130FD (igual que SYS_setBank), CTRL0 = 0xA000 al escribir, palabras de 16 bits desde 0x340000 (66 bytes = 33 palabras, big-endian; verificadas con 3 reintentos), CTRL0 = 0x8000 y la region 6 vuelve al banco que tenia (SYS_getBank(6)). hiscoreLoad prueba la clasica y, si no hay tabla valida (TMNT + version + suma), la extendida; el primero que da una tabla valida fija el modo (no pisa una tabla ya guardada). hsSramSave sin modo prueba clasica y despues extendida. El KLog de "no guardo" de la clasica se calla en FULL mientras no se sabe el modo; si no anda ninguna sale uno solo.
- Compile de hiscore.c en FULL (EN/ES/PT) y LITE sin errores ni warnings. NO probado en BlastEm, en una X7 ni en otra consola. Incertidumbres: (1) la base 0x340000 en la ventana 6 sale del articulo de la X-series/Pro (CTRL4) y de que BlastEm trata las ocho ventanas igual (hay write_med_ram0..7); si en BlastEm el banco 31 es solo de 256 KB en otro lugar, no guarda y sigue el KLog; (2) en la X7 hay que cargar la ROM desde la SD (por USB no usa SRAM); (3) NO se toco la cabecera de la ROM (la Everdrive necesita "SEGA SSF" para el bank switch). A mirar: en BlastEm que el KLog no salga y que la tabla sobreviva a cerrar y abrir (el .sram de BlastEm); en la X7 que al volver al menu se grabe el .srm.

### 189 (01/12) 2-1: la patada voladora mata de una en la diagonal
- Reporte: en el 2-1, desde donde empieza la diagonal, la patada voladora del arcade mata al foot soldier de un golpe y lo manda contra la pared de la derecha; al llegar al final del tramo (los dos amarillos con boomerang) vuelve a la fuerza normal. Antes aca eran 3 patadas (1/3 de la vida y derribo, ENEMY_KICK_HITS).
- Port de PC (tmnt-port-1.0.5, states.c enemy_hit 3098/3127): es la variable diagonal_scroll (061107), -1 solo en el escenario 2 con scroll_segment == 4. Con ella, cuando un golpe le agota la barra al enemigo NUNCA entra en la rama del derribo (move 0x10/0x14, que se levanta): siempre muere volando (move 0x20/0x24). Tambien cambia limites de las tortugas y empuja el scroll a la derecha.
- enemy.c/h: enemySetKickKills(bool)/enemyKickKills(); con el interruptor prendido enemyPlayerDamage devuelve ENEMY_HP a la patada voladora (arranca apagado; los demas niveles no lo tocan). level2_1.c: lo prende cada cuadro con cameraX >= LVL21_DIAG_KICK_X0 (1289, donde nace la recta de la camara camX = 0,803 camY + 1289) y cameraY < LVL21_CAM_Y_MAX (la camara todavia baja); lo apaga al salir del nivel. El soldier muerto por la patada sale con el empuje fuerte (el del especial) para que llegue a la pared (la sonda lvl21EnemyWall ya existia).
- Compile de enemy.c y level2_1.c en FULL (EN/ES/PT) y LITE sin errores; los warnings que salen ya estaban. NO probado en consola/emulador. Incertidumbre: los limites del tramo (el segmento 4 del arcade no esta en el port, salen del recorrido: 1289 y camY = 416). Si el cambio a "normal" no cae en los amarillos hay que mover LVL21_DIAG_KICK_X0 o la condicion de camY. Tambien vale para los amarillos que salen en la diagonal (E15/E16), no solo para los morados.

### 190 (01/12) check_edition.py: FULL de mas de 5 MB ya no corta el build
- Sintoma (Gustavo): el build FULL (ES) terminaba el enlazado pero fallaba con "ERROR: FULL pasa de 5 MB (5248 KB): no se puede rellenar". La ROM real medida con check_mapper: 5129,4 KB (9,4 KB sobre los 5120; el rom.bin de 5248 KB es esa medida alineada a 128 KB por sizebnd). NEAR sin problema (2779,9 KB, quedan 292 KB). Sumaron: codigo de las ultimas tandas (~+2,4 KB; kiss_delta -1 KB) y una version sin commitear de foot_soldier_purple_13x13.png (+13 celdas, +289 tiles, ~4 KB comprimidos; restaurada al commit, la version de trabajo quedo en res/sprites/orig/foot_soldier_purple_13x13_wip.png).
- Los 5 MB no son un limite del mapper: salen de la decision del 04/11 (el _full.bin se publica rellenado a 5 MB para el Everdrive MD v2.6, que solo activa el mapper con ROMs de mas de 4 MB). Ya la ROM pasa de 4 MB sola.
- Cambio: si la ROM pasa de 5 MB, check_edition.py avisa ("AVISO: FULL pasa de 5 MB ...") y deja SOLO out\tmnt_megadrive_port_<ver>_full[_idioma].bin (la ROM tal cual); no genera _pad5mb. Hasta 5 MB sigue igual (los dos archivos). Probado corriendo el script sobre el rom.bin de 5248 KB: sale rc 0 y el archivo. NO probado en una Everdrive v2.6 con un archivo de mas de 5 MB; si los testers con esa flashera avisan que no arranca, hay que volver a entrar en 5 MB (comprimir lvl21Map o bajar algun audio).

### 191 (01/12) Nivel 1-2 (sala de April): arte nuevo del artista (colores nuevos)
- Pedido (Gustavo): el artista paso una version nueva "Arcade---Teenage-Mutant-Ninja-Turtles---Backgrounds---Stage-1_PARTE-2_15-CORES.png" y hay que reemplazar los assets que tenemos con ella. Es la sala de April (Stage 1, parte 2 = nivel 1-2; el pedido decia "2-1", tomado como 1-2 porque el collage es el de la sala, el humo del techo y el taladro/capsula).
- El archivo nuevo (749x312) ya viene en formato de juego: indice 0 transparente, los 15 colores en 1..15, y arriba una tira de 8 px con los 15 swatches de la paleta, asi que todo el collage baja 15 px respecto del anterior (nivel1_2_collage_artista.png, 749x297, indices 0..14, queda en el repo). Mismas piezas y mismos tamanos: fondo 448x224, 3 frames de humo de 128x64, 8 frames del taladro y capsula cerrada/abierta de 83x143.
- tools/gen_nivel1_2_artista.py: lee el collage nuevo si esta (COLLAGE_NEW; si no, el viejo) llevandolo al formato interno (indice-1, transparente = -1 = el gris de antes, violeta del humo = indice 0, paleta desde la entrada 1) y suma COLLAGE_DY = 15 a todas las coordenadas. Regenerados: res/images/lvl_1_scene/bg_nivel1_2.png (440x224), res/sprites/smoke_lvl1_2.png, res/sprites/taladro_capsula_v2.png (864x240). src/smoke_lvl1_2.h sale igual que antes (mismo mapa del humo; solo cambiaria el fin de linea, se dejo el del commit).
- Medido antes de aplicar: el fondo nuevo calza con el viejo sin desplazamiento (mejor alineacion dx=0, dy=0: 19358 de 21744 bordes coinciden), asi que las coordenadas del nivel (paredes, sofa, April, capsula, Rocksteady) siguen valiendo. Tiles unicos del fondo 460 (antes 470); humo 40/42/40 (SMOKE2_TILES 42 como antes); tiles por celda de la capsula igual o menos (maximo 130 como antes). Posiciones de mundo: taladro (294,102), capsula (291,16), como antes.
- NO compilado con rescomp ni probado en consola/emulador (solo se regenero con el script y se compararon numeros y se miro la vista previa). A mirar en el 1-2: que los colores se vean como en el collage del artista, que el humo (animado) no deje bordes ni huecos, y que la capsula y el taladro no muestren cuadrados de fondo al temblar.

### 192 (01/12) 1-2 (sala de April): la oleada B entra con la camara clavada mas adelante (los blancos ya no pisan el sillon)
- Pedido (Gustavo, con captura; la escena la llamo "2-1" pero es la sala de April = nivel 1-2, scenes.c showScene12): al eliminar los primeros foots, que el juego haga avanzar hasta el punto de la captura, se bloquee la camara y recien ahi entren los blancos de la izquierda y el naranja de la derecha, para que no parezca que los blancos caminan sobre el sillon.
- Causa: la camara estaba en 0 (cameraLockX = 0) en la sala A y en la oleada B; los blancos nacen en camL - ancho (borde izquierdo de la sala) y el sillon llega hasta x ~95 del fondo, asi que entraban encima de el.
- Medida de la captura: calzada contra bg_nivel1_2.png (escala a 320x224, filas 52..128) la camara esta en X = 70 (correlacion 0,82; el siguiente mejor, 71, 0,66). L12_WAVEB_CAM_X = 70.
- Cambio (scenes.c): al caer la oleada A (phase 0, sin enemigos) ya no pasa directo a la B: waveBGo = TRUE y cameraLockX = L12_WAVEB_CAM_X (la camara se suelta hasta 70; el que va adelante tiene que avanzar, como siempre con la zona muerta de la derecha y, con 2 jugadores, el tope por el rezagado). Cuando cameraX >= L12_WAVEB_CAM_X pasa a phase 1 (oleada B, mismas tablas l12WaveB, misma cola de 3) con la camara clavada en 70. Durante la oleada B tampoco se puede retroceder la camara (antes si: con la camara de vuelta en 0 los blancos de la cola entraban sobre el sillon). Al terminar la B sigue todo igual (cameraLockX = -1, sala libre, ultimo morado, Rocksteady).
- No hay flecha "GO" en este nivel (no existe en el juego): si el jugador no avanza, la sala queda vacia hasta que lo haga. Si molesta, se puede agregar un aviso.
- Compile de scenes.c en FULL (EN/ES/PT) y LITE sin errores (los warnings que salen ya estaban). NO probado en consola/emulador. A mirar: que despues de los 2 morados la camara se pueda llevar hasta ~70 y ahi entren los blancos por la izquierda ya sin el sillon a la vista, que no se pueda volver atras durante la oleada B, y con 2 jugadores que el rezagado no frene para siempre el avance.

### 193 (01/12) Capsula del 1-2: se recupera la punta del taladro (se habia perdido al regenerar con el arte nuevo)
- Sintoma (Gustavo): la capsula sale bien pero no se ve la punta del taladro "como nos pasaba antes". Causa: el arte del artista trae los frames 4..7 del taladro CORTADOS PLANOS (fila 62 de la celda). La punta se la habiamos completado a mano con tools/fix_taladro_tip.py (22/10), pero el generador de la entrada 191 reescribio taladro_capsula_v2.png desde el collage y esa correccion se perdio.
- Arreglo: tools/fix_taladro_tip.py ahora usa los indices de la paleta nueva (grises 9,10,12,13 + marrones/rojo oscuro 7,8 de la espiral; con TIP_GRAY se pisan, el collage viejo usaba 1,2,6,11,13) y gen_nivel1_2_artista.py lo llama solo al terminar de guardar la hoja, asi no se vuelve a perder al regenerar. Resultado: puntas de 12/16/36/47 px (frames 4..7; tope en las filas 50/46/26/15 de la celda). Original sin punta (paleta nueva) guardado en res/sprites/orig/taladro_capsula_v2_sin_punta.png.
- Verificado solo el PNG (preview). NO probado en consola. Ojo: el frame 7 sube hasta la fila 15 de la celda (y de pantalla ~55); el humo opaco llega a ~45, asi que la punta no deberia quedar tapada, pero hay que mirarlo.
- PENDIENTE: la puerta. El arte nuevo solo trae 2 frames (cerrada/abierta); hasta el 22/09 eran 4 (CAPSULA_DOOR_FRAMES 4 a 14 f cada uno), por eso hoy pasa de cerrada a abierta de golpe. Faltan los frames intermedios (Gustavo ofrecio capturas del arcade).

### 194 (01/12) Capsula del 1-2: la puerta se hunde en el piso como en el arcade (cuadros intermedios)
- Pedido (Gustavo, 7 capturas del arcade): la puerta pasaba de cerrada a abierta en un frame. Hasta el 22/09 tenia 4 cuadros; el arte nuevo del artista solo trae 2 (cerrada y abierta).
- Lo que muestran las capturas: la puerta NO se abre de costado, se HUNDE hacia el piso (arco con el ojo de buey bajando, recortada al hueco) y deja ver el interior donde esta Rocksteady, que ya esta de pie adentro y despues sale.
- Hoja (gen_nivel1_2_artista.py): la fila 1 pasa de 2 a 6 cuadros: cerrada, 4 intermedios y abierta. Los intermedios se arman con el mismo arte: la puerta cerrada corrida 16/32/48/64 px hacia abajo y recortada al hueco de la abierta (el hueco se saca por relleno desde un punto interior, limitado a x<=52 para no agarrar el borde rojo de la derecha). Mismo silueta que la cerrada: 130 tiles por cuadro, igual que antes, asi que no sube la VRAM del sprite.
- scenes.c: CAPSULA_DOOR_FRAMES = 6. En el stage 2 la puerta baja de a un cuadro entre el tick 64 (cuando arranca capsule_door_sfx, el temblor termina) y el 112 (~9,6 f por cuadro); a los 112 queda la abierta y sigue todo igual (stage 3, Rocksteady).
- Compile: NO se pudo compilar scenes.c en esta sesion (el cloud no tiene el toolchain de SGDK); el cambio son ~10 lineas con tipos y variables ya existentes. Solo se verifico la hoja (preview del PNG). NO probado en consola. Ojo: en el arcade Rocksteady se ve ADENTRO mientras baja la puerta; aca aparece recien con la puerta abierta (stage 3). Se podria adelantar con su sprite detras de la capsula, pero toca la secuencia del jefe: no se hizo.

### 195 (01/12) Codigo de invencibilidad: los soldiers vuelven a perseguir a la tortuga
- Sintoma (Gustavo): con el codigo de invencibilidad (cheatGod, entrada del 30/11) los foot soldiers no lo van a buscar, quedan fuera de alcance y no puede avanzar.
- Causa: el codigo corta el dano haciendo que playerCanBeHit() y playerCanBeHitAir() devuelvan siempre FALSE. Pero la IA arcade de los soldiers (paTurtleDown en enemy.c) usa playerCanBeHitAir() para saber si la tortuga esta CAIDA/intocable: si lo esta no se acerca, pasa a "retroceder" (paApp = 3, PA_MV_BACKOFF) y no ataca. Con el codigo la tortuga estaba "caida" para siempre. Lo mismo en Krang (isDown) y en las ratas del jefe Baxter (ratArcadeMove: canHit -> down -> se retiran).
- Arreglo: playerCanBeHitRaw() y playerCanBeHitAirRaw() (player.c/.h): el mismo chequeo de estado SIN el codigo de prueba. playerCanBeHit/Air = (cheatGod ? FALSE : Raw). Las decisiones de IA (paTurtleDown, Krang isDown, ratArcadeMove) usan Raw; todo lo que APLICA dano sigue usando las de siempre, asi que el dano sigue cortado. Ahora los soldiers te rodean y atacan (los golpes no conectan).
- Ademas el agarre por la espalda del morado (enemy.c, 2 lugares) se intenta solo si playerCanBeHit(p): con el codigo playerFootGrab no hace nada y el soldier habria quedado repitiendo el gesto de agarre un cuadro tras otro. Sin el codigo no cambia nada.
- NO compilado (el cloud no tiene el toolchain de SGDK) ni probado en consola; cambio chico, con las funciones nuevas declaradas en player.h. A mirar: con el codigo prendido los soldiers te siguen en todos los niveles, y sin el codigo el juego se comporta igual que antes. Otros enemigos con IA propia podrian tener el mismo problema si alguno usa playerCanBeHit* para decidir si perseguir (revise: solo estos 3).

### 196 (01/12) Pila: los 4 Player de 2-1, 8-1 y 9-1 pasan a un pool compartido en RAM fija (ADDRESS ERROR en la pelea con Shredder)
- Reporte de un tester (Mega Drive 2 VA0 PAL, Everdrive Evergenesis V3, build 0.7.1 de hoy 10:41; el ROM se identifico porque la pila del volcado reproduce su codigo): modo Mega, pelea con Shredder -> "ADDRESS ERROR", Address FFFA2B, Offset 0AB4CC, la musica sigue. (Modo Arcade, tras vencer a Traag y entrar por la puerta: pantalla negra sin sonido: sin volcado, no analizado.)
- Lectura: PC = arranque de MEM_alloc (0xAB4C8) llamado desde 0xBD25A, la rutina de SGDK que reserva el buffer para descomprimir un cuadro de sprite (16 tiles = 0x208 B; d0=0x208, mismos registros guardados en la pila). SP = 0xFFF778: 2184 de los 2560 B de pila (STACK_SIZE 0xA00). La direccion FFFA2B cae en la pila. Misma familia y misma profundidad que 23/11, 24/11 y la entrada 172 (SP F766): un pico de pila pisa el centinela del heap (0xFFF5FE) y el siguiente MEM_alloc recorre basura. heapGuardFix() cada cuadro (172) no cubre el caso del pico y el MEM_alloc en el MISMO cuadro. Es una lectura, no esta confirmada con una prueba en consola.
- Pila de locales de las escenas (link a6, de rom.bin): showScene91 1044 B, showScene81 988 B, showScene21 912 B (mas 40 B de registros); 4 Player = 672 B de eso. showScene11 288 B, showScene12 372 B.
- Cambio: src/scene_players.h declara `Player scenePlayers[MAX_PLAYERS]` (definido una vez en level9_1.c). level2_1.c, level8_1.c y level9_1.c ya no declaran `Player p1..p4` en la pila: usan el pool (memset a 0 al arrancar la escena; initPlayer inicializa los que juegan, igual que antes). Se reemplazaron &p1/&p2/p1.x/p1.y por scenePlayers[..]. Las escenas nunca corren a la vez, asi que comparten un solo juego: cuesta 672 B de heap en total (no 3 x 672) y libera 672 B de pila en cada una. Mismo criterio que scenes.c / stage_level.c, que ya usaban `static Player`.
- Verificado: gcc de la PC (-fsyntax-only -m32, con los headers de SGDK) acepta los 3 archivos. NO se compilo con el toolchain m68k ni se probo en consola. A mirar: 9-1 (pelea con Shredder, 1 y 2 jugadores, con y sin continue), 8-1 (ascensor) y 2-1 sin cambios de comportamiento; que sobre heap en esos niveles (el heap pierde 672 B para todos); ojo con el 2-1 en 2 jugadores con muchos enemigos.
- Pendiente: nada de esto cubre otras escenas con locales grandes (si vuelve a pasar, medir con -fstack-usage); el pico real de pila no se midio.

### 197 (01/12) Krang: glitch sobre la cabeza al lanzar los rayos oculares (los sprites del rayo se crean antes)
- Prueba de Gustavo: Mega Mode y Arcade de punta a punta sin el ADDRESS ERROR ni la pantalla negra (no se repitieron, aunque eso no prueba que esten resueltos). Captura de un glitch grafico en la 9-1: sobre la cabeza de Krang, 3 barras celestes horizontales (~18 px de ancho) con un hilo vertical gris/celeste hasta la cabeza, mientras sale el rayo (la diagonal del rayo se ve bien).
- Hipotesis (NO confirmada, falta ver si se repite): en el cuadro KRANG_BOLT_AT (24) del ataque KRANG_LASER coinciden (1) Krang pasa al cuadro 2 de la pose de laser (celda 144x144 = hasta 324 tiles por cuadro, FAST), (2) beamFire CREA con SPR_addSprite los 3 tramos (krang_eyebeam, 20 tiles c/u) y el chispazo (krang_zap, 20 tiles) la primera vez, y (3) se cambia el cuadro de los tramos. Si la subida por DMA de ese cuadro no entra, el cuadro nuevo se ve un par de cuadros con tiles viejos o ajenos (mismo mecanismo que la capsula del 1-2, entrada del 19/10). Los celestes de la captura son los de la paleta del rayo.
- Cambio (krang.c): beamPreload(n) crea los 3 tramos y el chispazo ESCONDIDOS, uno por cuadro, en los ticks 2, 4, 6 y 8 del ataque (el cuadro del disparo es el 24); en BOLT_AT beamFire solo los muestra (sigue creando los que falten, por si no habia VRAM). Mismos sprites, misma VRAM, pero reservada unos cuadros antes y repartida.
- Verificado solo con gcc -fsyntax-only (headers de SGDK); NO compilado con el toolchain m68k ni probado en consola. Si el glitch sigue, la siguiente medida es bajar el costo del cuadro 2 de la pose de laser (o subirlo desde el cuadro anterior) y mirar la cola de DMA con el medidor de CPU.

### 198 (02/12) Intro: escena de las tortugas como en el arcade (haz parpadeante, vuelo mas alto y abierto) y logo TURTLES con "Turtle power!"
- Pedido de Gustavo (captura del arcade, captura del port y mp4): (1) al salir de la alcantarilla el haz PARPADEA y las tortugas llegan mas arriba y mas separadas que en el port; (2) el logo de Turtles Genesis debe entrar cuando la letra dice "Turtle power".
- Medicion sobre el mp4 del arcade (30 fps = 2 ticks por cuadro; pozo y haz usados para la escala: 4.97 px de video por px): el haz se apaga y prende con un patron fijo (encendido en los cuadros 58-61, 65-66, 70-71, 74-76 y 80-83; apagado el resto y apagado de f.84 al corte). Las tortugas salen en f.58, suben juntas hasta ~126 px sobre el centro del pozo y desde f.72 se abren: izq->der Don, Leo, Mike, Raph (centroides X 32/95/159/223 al final; antes el port las cortaba en pleno vuelo, a ~65% del camino lateral, y en otro orden). La escena C del arcade dura 87 ticks; el port la tenia en 33.
- intro_arcade.c, escena C: INTRO_T_JUMP 33 -> 64 (cuadros f.55..f.86). Ya no hay arco parabolico con destino fijo: tablas turtleKeyY / turtleKeyX (29 cuadros medidos, interpolados entre cuadros) + turtleCX/turtleCY (centroide verde de cada celda de la hoja, para anclar el sprite por el mismo punto que se midio). Haz: BEAM_FLICKER_MASK (1 bit por cuadro de video), apagado con VDP_clearTileMapRect sobre las 8 columnas del haz y encendido con beamDraw(BEAM_ROWS_TOTAL). Se sacaron turtleDstX/Y, turtleDelay, turtleTime, TURTLE_APEX y TURTLE_LAND_FRAME.
- Logo: "Turtle power!" en intro_title_pcm NO esta en los 9.8 s de la tabla vieja de voces (esos tiempos eran de la version anterior del tema): en el espectro del PCM hay un corte seco en 10.55-10.65 s y el grito sostenido de 10.65 a ~11.3 s (golpe de bombo en 11.1 s), y es lo ultimo que se canta. Nueva constante INTRO_LOGO_TICK 639 (= 10.65 s a 60 Hz): el wipe de TURTLES arranca en ese tick. INTRO_T_QUAD_HOLD pasa a calcularse (639 - 2 - suma de las demas escenas) y queda en 117 (antes 120), asi que alargar la escena C no mueve el logo. Antes el logo arrancaba en el tick 609 (10.15 s): ~0.5 s antes de la frase. INTRO_T_LOGO_HOLD 125 -> 100 para que la intro siga terminando junto con el PCM (12.59 s = tick ~755; el hold termina en el 752).
- Verificado con la cuenta de ticks y gcc -fsyntax-only (headers de SGDK); NO compilado con el toolchain m68k ni probado en consola. El tick 639 supone que el PCM arranca en el tick 0 de la escena A: si en consola el logo entra algo antes/despues de la voz, se corrige tocando solo INTRO_LOGO_TICK (cada 6 ticks = 0.1 s).

### 199 (02/12) Baxter: nave mas lenta y con rodeos antes de ir a por el jugador
- Pedido de Gustavo: en la pelea contra Baxter su "mira" (el seguimiento del jugador) debia ser un poco mas lenta y dar algunos rodeos antes de apuntar; la batalla se hacia muy dificil. Interpretacion: es el movimiento de la nave en bxSteer (el rumbo gira hacia la tortuga elegida cada 64 cuadros y avanza 2 px/f en X, hasta 3 px/f en profundidad).
- baxter.h/baxter.c: (1) BAXTER_SPEED_Q4 12: todo el desplazamiento de la nave (rumbo + 1 px/f de profundidad) va al 75% de la velocidad del arcade. (2) Rodeo: en cada cambio de objetivo (cada 64 cuadros) hay BAXTER_DETOUR_PCT (60%) de probabilidad de que durante 24..55 cuadros (siempre menos que el ciclo) la nave apunte a un punto señuelo desplazado 40..89 px en X y 16..39 px en profundidad del jugador elegido (lado al azar); despues va a por el jugador. Campos nuevos en Baxter: detourT, detourDx, detourDd (se reinician al crear la pelea y al pasar de ENTER a FLY). El suelte de Mousers, la garra, el golpe y la salida a los 3600 cuadros no cambian.
- Se ajusta con BAXTER_SPEED_Q4 (16 = arcade) y BAXTER_DETOUR_PCT (0 = sin rodeos). No depende de la dificultad.
- Verificado solo con gcc -fsyntax-only; NO compilado con el toolchain m68k ni probado en consola.
- (02/12, mismo dia) REVERTIDO: Gustavo aclaro que ese Baxter (The Sewer) estaba bien; la mira que apunta a la tortuga es la del Baxter del Garage en Mega Mode (fase 1). baxter.c/baxter.h vuelven a como estaban (6f263c5); el ajuste va en el archivo del Garage (entrada 200).

### 200 (02/12) Baxter-mosca (Garage, Mega Mode): la mira de las fases de vuelo, mas lenta y con rodeos
- Aclaracion de Gustavo: el ajuste de la entrada 199 era para el Baxter equivocado (The Sewer, ya revertido); el dificil es el del Garage en Mega Mode, que apunta a la tortuga. Se dio vuelta el ataque apuntado en baxter_fly.c (BXF_APPROACH con phase 0 = rafaga en diagonal y phase 1 = mano aerea): antes iba al punto exacto frente a la tortuga a 3/3/2 px/f y la seguia cuadro a cuadro.
- (1) Mas lenta: aimStepOk() saltea el movimiento de 1 de cada 4 cuadros en el primer tercio de vida (75% de velocidad), 1 de cada 8 en el segundo (87%) y nada en el ultimo.
- (2) Rodeos: al elegir rafaga o mano aerea, rollDetour() da 70% / 45% / 25% (primer / segundo / ultimo tercio) de probabilidad de que durante 24..47 cuadros apunte a un punto senuelo desplazado 55..99 px en X, 8..29 en altura y 6..19 en lane (lado al azar, recortado a la arena, a la lane y al techo); no ataca hasta terminar el rodeo y despues va al punto real. Sigue mirando a la tortuga todo el tiempo. Campos nuevos en BaxterFly: detour, detDx, detDz, detDg (bxfInit los pone en 0).
- Tambien: en la rafaga el tz del punto de ataque ahora se recalcula cada cuadro con la misma formula de chooseAttack (sigue el techo de la lane si la tortuga cambia de lane); y el corte de seguridad de BXF_APPROACH sube de 150 a 260 cuadros (va mas lento y puede hacer el rodeo antes).
- NO tocados: cruce de lado a lado (FLY), picada, aterrizaje y caminata, balas, mano, danio y vida.
- Ajuste fino: bxfDetourPct[3] (cero = sin rodeos) y aimStepOk() (mascara del timer).
- Verificado solo con gcc -fsyntax-only; NO compilado con el toolchain m68k ni probado en consola.
- (02/12, mismo dia) REVERTIDO tambien el ajuste de la entrada 200 (baxter_fly.c/h vuelven a a4c7312): Gustavo aclaro que la pelea es la PANTALLA DE CONTROL DE BAXTER (level4_1.c, bxc_*), antes de Baxter-mosca: Baxter de espaldas, soldiers que se arrojan a la pantalla (6 impactos) y la mira (bxc_mira) que persigue a la tortuga, cambia de color y dispara. El ajuste va en la entrada 201.

### 201 (02/12) Garage (Mega Mode), pantalla de control de Baxter: la mira, mas lenta y con rodeos
- Aclaracion de Gustavo (tras dos intentos sobre el Baxter equivocado, entradas 199 y 200, ya revertidos): la pelea dificil es la PANTALLA DE CONTROL DE BAXTER (level4_1.c, bxc_*): Baxter de espaldas en primer plano, soldiers que se arrojan contra la pantalla (6 impactos) y la mira (bxc_mira) que persigue a la tortuga, cambia de color al posarse y dispara (la esfera que lastima).
- level4_1.c, bxcMira_update: (1) Velocidad de la mira ~75%: BXC_MIRA_QX 480 -> 360 (1,9 -> 1,4 px/f) y BXC_MIRA_QY 352 -> 264 (1,4 -> 1,0 px/f). (2) Rodeos: cada vez que empieza a buscar (al arrancar la fase y despues de cada disparo) hay BXC_DETOUR_PCT (60%) de probabilidad de que durante 30..59 cuadros vaya a un punto senuelo corrido 50..99 px en X y 16..31 en lane del jugador mas cercano (lado al azar, recortado a la pantalla y a la lane); mientras dura no se posa ni dispara (el cierre de LOCK usa la posicion REAL de la tortuga) y despues la persigue de verdad. Estado nuevo: bxcDetour, bxcSeekNew, bxcDetDx, bxcDetDy (se reinician en el arranque de la fase).
- NO tocados: tiempo encima antes de disparar (BXC_LOCK_T 20), pausa (55), vuelo de la esfera, danio (BXC_MIRA_DMG 2), soldiers, los 6 impactos y las explosiones del final.
- Ajuste fino: BXC_MIRA_QX/QY (velocidad), BXC_DETOUR_PCT (0 = sin rodeos), BXC_DETOUR_MIN/VAR/DX/DY.
- Verificado solo con gcc -fsyntax-only; NO compilado con el toolchain m68k ni probado en consola.

### 202 (02/12) Mega Mode: correr, embestida con el cuerpo, especial solo B+C y giro de Raph con doble toque
- Pedido de Gustavo: 4 cuadros nuevos al final de la primera fila de cada hoja de las tortugas (los 3 primeros = correr, el 4to = golpe con el cuerpo). Correr = el boton que hoy es la especial (A) mientras se camina; la especial pasa a ser SOLO salto + golpe a la vez; la voltereta con patada de Raph (giro) pasa a ser doble toque a derecha o izquierda; el golpe con el cuerpo sale al golpear (B) corriendo. SOLO Mega Mode (dificultad != DIFICULTAD_ARCADE): el modo Arcade queda igual (A sigue siendo la especial / el giro de Raph).
- Arte: la fila 0 (ANIM_IDLE) la reproduce sola la auto-animacion en varios lugares, asi que los 4 cuadros se MUEVEN a una fila nueva, la 32 (ANIM_RUN): tools/add_run_row.py (idempotente; columnas en la fila 0: Leo 6-9, Mike 4-7, Don 5-8, Raph 3-6). Hojas ahora de 3432 px de alto; la fila 0 y las demas quedan como estaban (comparado pixel a pixel). Antes, en la hoja de Mike se pasaron 40 pixeles del indice 16 al 1 (rescomp no admite mas de 16 colores). rescomp de las 4 hojas: OK, 33 animaciones, la 32 con 4 cuadros. Para retocar esos cuadros: editar la fila 32.
- player.h: ANIM_RUN = 32, playerHasRunAnim(), constantes PLAYER_RUN_* (velocidad 3,0 px/f en X y 1,75 en Y; 4 frames por pose; embestida de 24 frames, pega 18, avanza 3 px/f, alcance 32 px) y PLAYER_DTAP_WINDOW 15 frames; campos running, runStrike, runT, tapDir, tapTimer en Player.
- player.c: (1) IDLE/WALKING: A mantenido + direccion = p->running (walkStep usa las velocidades PLAYER_RUN_*, runAnim reproduce los cuadros 0-2 en loop); (2) B corriendo = startRunStrike / runStrikeStep (cuadro 3, avanza, 1 barra de daño como un golpe comun; alcance fijo porque la fila 32 no tiene tabla de hitbox: isPlayerAttackActive y attackReachNow lo contemplan, profundidad +-8 como el combo); (3) el boton A recien apretado ya NO dispara la especial / el giro de Raph en Mega Mode (la especial es B+C, ya existia); (4) Raph: dos toques a la misma direccion dentro de la ventana = startRaphSpin; (5) running/runStrike se limpian solos en updatePlayer cuando el estado ya no es el suyo (golpe recibido, salto, agarre).
- Sin cambios: el golpe en el aire sigue con A o B; combos, especial B+C, salto y Arcade.
- Ajuste fino: PLAYER_RUN_* (velocidad), PLAYER_RUN_STRIKE_* (duracion, avance, alcance), PLAYER_DTAP_WINDOW.
- Verificado con gcc -fsyntax-only (headers de SGDK) y rescomp de las 4 hojas; NO compilado con el toolchain m68k ni probado en consola.
- (02/12, mismo dia) Gustavo probo y funciona; ajuste pedido: correr se activa al APRETAR A mientras se camina, sin mantenerlo. p->running queda en 1 hasta soltar la direccion (o hasta salto/golpe/agarre, que lo limpian). Despues de la embestida hay que volver a apretar A.

### 203 (02/12) Version 0.7.2
- GAME_VERSION (src/scenes.c) 0.7.1 -> 0.7.2: incluye la carrera / embestida / doble toque de Raph (Mega Mode), la mira mas lenta con rodeos de la pantalla de control de Baxter y los cambios de la intro. Sin compilar con el toolchain m68k.

### 204 (02/12) Foot que sujeta a la tortuga por la espalda: ahora es un sprite aparte (como el Mouser), ya no va dibujado en la hoja de la tortuga
- Pedido de Gustavo: el foot estaba dibujado DENTRO de la fila ANIM_HELD de las hojas de las tortugas (con una pequeña variacion de colores y condicionando la paleta de las tortugas). Quiere combinarlos como con los Mouser: el foot como sprite propio y la hoja de la tortuga sin foot. Decisiones: brazos en la tortuga (ver abajo, al final no hizo falta), el MISMO foot para las 4 tortugas.
- Hoja nueva: res/sprites/foot_soldier_purple_13x13-sheet.png (catalogo con mas animaciones; NO se usa entera: sus filas tienen cuadros extra al final que rescomp metería en las animaciones del juego). De ahi sale solo el grupo "Holding_Raph" (fila 2, columnas 8-11: 3 cuadros del agarre + el del golpe en pleno agarre, sin el rotulo de texto) -> tools/add_foot_held_row.py lo agrega como FILA 24 (ENEMY_ANIM_HELD) de foot_soldier_purple_13x13.png (idempotente; las filas 0-23 no cambian; rescomp: 25 animaciones, la 24 con 4 cuadros).
- Esas piezas son las partes VISIBLES del foot y calzan EXACTO sobre los cuadros viejos de ANIM_HELD (fila 18) de las 4 tortugas: tools/strip_foot_from_held.py las busca (desplazamiento con mas colores iguales; cobertura 100% y el segundo mejor, a la mitad de aciertos; dy = 7 siempre, dx por tortuga/cuadro: Leo -9,-9,-9,7 | Mike -6,-6,-6,1 | Don -3,-3,-2,6 | Raph -6,-6,-6,-6) y BORRA esos pixeles de la fila 18. Los huecos que quedan en la tortuga (donde el foot estaba por delante, los brazos) los rellena el foot, que va DETRAS: recompuesto da la misma silueta que antes (Leo, Don, Raph: 0 pixeles de diferencia; Mike: 2 por cuadro y 28 en el del golpe, pixeles del foot donde su cuadro viejo no tenia nada). Asi que NO hizo falta dejar brazos en la hoja de la tortuga. Para retocar: editar la fila 18 (tortuga) y la 24 del foot; la tabla de corrimientos es la misma en el script y en player.c (heldFootOX).
- Codigo: (1) player.c: heldFootFollow, llamado desde playerSetSpritePos (como el cartel hit_buttons, asi sigue a quien ubique a la tortuga con cualquier camara): ubica el sprite del foot en la celda de la tortuga (corrida por playerFrameDX) + heldFootOX[tortuga][cuadro], dy +7, con el mismo cuadro (frameInd de la tortuga, que ya cambia con el loop 0-2 y el golpe 3) y el mismo espejo (con espejo el corrimiento cambia de signo), un nivel de profundidad detras. playerHeldFootOn() lo registra (puntero + 2 cuadros de validez, lo refresca enemy.c cada cuadro). (2) enemy.c: enemyHeldStart al empezar el agarre (anim ENEMY_ANIM_HELD a mano en vez de ENEMY_ANIM_GRAB, que ya no se usa); en el cuadro final del GRAB el morado ya no se oculta ni se posiciona: lo hace la tortuga; si ella no se hace cargo, se oculta como antes. (3) La logica del agarre, el mash, el cartel y el daño no cambian.
- Paleta: el foot se ve con SU paleta (colores exactos, y la del modo Arcade). Ningun indice de la paleta de las tortugas queda libre solo por esto (los purpuras 11/12 son tambien la mascara de Don y todos los indices de HELD se usan en otras filas); queda sin foot en ANIM_HELD para poder retocarla.
- Riesgos / sin probar: alineacion en consola, sprite extra de 104x104 junto al de la tortuga durante el agarre (limite de sprites por linea), y que algun nivel con camara propia reubique a la tortuga sin pasar por playerSetSpritePos. Verificado con gcc -fsyntax-only y rescomp (hoja del foot y las 4 de tortugas); NO compilado con el toolchain m68k ni probado en consola.

### 205 (02/12) Los otros foot soldiers atacan a la tortuga sujetada por un foot
- Reporte de Gustavo (probando 204): mientras un foot la sujeta, los demas se acercan y se quedan "chocando" con la tortuga y el foot sin atacar hasta que se zafa. No era de 204 (el agarre no toca la IA): en la IA del arcade (enemy.c, ataques de purpleArcadeChase, 08/11) cada rama de ataque del morado, espada, cuchillo, lanza, martillo y pistola exigia `!playerIsGrabbed(p)`; solo el naranja no lo exigia. playerCanBeHit ya permite pegarle a la tortuga agarrada y damagePlayer resuelve ese golpe (1 barra, cuadro 3 de ANIM_HELD, sin soltarla, KO si llega a 0), pero esa condicion los dejaba sin atacar.
- Fix: `atkOk = !playerIsGrabbed(p) || playerIsFootGrabbed(p)` en las 6 ramas. Con el latigo del robot o un Mouser (otro tipo de agarre, que no resuelve el golpe igual) sigue como antes. Ademas, si el morado sortea el AGARRE (80% en la franja cercana) y la tortuga ya esta sujetada, pega con el swing en vez de no hacer nada (no hay agarre doble).
- Ojo al probar: la tortuga sujetada no tiene i-frames entre golpes (como el arcade), asi que varios soldiers la pueden bajar rapido; si queda muy duro se ajusta con la tabla de ataques o con una ventana de invulnerabilidad corta al recibir el golpe en pleno agarre (player.c damagePlayer).
- Verificado solo con gcc -fsyntax-only; NO compilado con el toolchain m68k ni probado en consola.

### 206 (02/12) Foot soldier morado: animacion de rodeo y caminata hacia arriba (de espaldas a la camara)
- Pedido de Gustavo: de la hoja nueva con mas animaciones (foot_soldier_purple_13x13-sheet.png, fila 0), usar "enemy_circle_start" (cuando el soldier rodea a la tortuga) y "up_walking" (cuando camina hacia arriba, de espaldas a la camara).
- Arte: tools/add_foot_circle_up_rows.py (idempotente, siempre desde la hoja fuente): borra los rotulos de texto, baja cada cuadro hasta que su pixel mas bajo (la sombra) quede en y = 100, como la caminata de frente (las celdas del catalogo traian los pies y la sombra mas arriba: 97-98 el rodeo, 87-91 la caminata hacia arriba), y centra cada animacion en X con un solo corrimiento (promedio del centro de la zona de los pies = el de la caminata de frente; salio 0 en las dos, se conserva el vaiven natural de los pies). Escribe la fila 25 (ENEMY_ANIM_CIRCLE, nueva, 6 cuadros) y REEMPLAZA la fila 4 (ENEMY_ANIM_WALK_UP, 8 cuadros: antes repetia la caminata de frente, "el arcade no tiene otra"). Hoja de 2704x2704; rescomp OK (fila 4: 8 cuadros, 24: 4, 25: 6). guard_walk (fila 0, cols 0-2 de la fuente) no se uso: no se pidio.
- Codigo (enemy.c, purpleArcadeChase): con PA_MV_CIRCLE el morado usa ENEMY_ANIM_CIRCLE (antes la carrera ENEMY_ANIM_RUN, que sigue para CHARGE y RUN); el naranja y los de hojas propias no cambian. La caminata hacia arriba no necesito codigo: el selector (paVy < 0 y mas fuerte que paVx) ya pedia ENEMY_ANIM_WALK_UP, ahora con los cuadros de espaldas.
- Pendiente de ojo en consola: el alineado horizontal fino (el torso de la caminata hacia arriba queda ~5 px a la izquierda del de la caminata de frente: las piernas estan centradas), y que el rodeo no se vea muy "parado" con la velocidad de FAST 4.
- Verificado con gcc -fsyntax-only y rescomp; NO compilado con el toolchain m68k ni probado en consola.

### 207 (02/12) Foot soldier morado: 5 animaciones nuevas (bomba en la carretera, guardia alta, levantarse x2, ventana de frente)
- Pedido de Gustavo: usar de foot_soldier_purple_13x13-sheet.png (a) la bomba sobre la cabeza del nivel de la carretera (para no tener otro sprite con colores que no matchean), (b) la caminata con la guardia alta, (c) levantarse si cayo de espaldas, (d) levantarse si cayo de frente, (e) cruzar ventanas DE FRENTE sin patada (en el arcade la patada de entrada es solo en las ventanas laterales, como la diagonal del 2-1).
- Arte: tools/add_foot_extra_rows.py (idempotente, desde la hoja fuente; borra rotulos y restos sueltos, pies/sombra a y = 100, centrado en X por animacion) agrega las filas 26 MISSILE (4: 0-2 marcha, 3 apunta), 27 GUARD_WALK (3), 28 GETUP_BACK (5), 29 GETUP_FRONT (5), 30 JUMP_ENTER (3; un solo corrimiento vertical para conservar la altura del salto). Hoja de 2704x3224; rescomp OK (31 filas).
- enemy.h/enemy.c: constantes ENEMY_ANIM_MISSILE..JUMP_ENTER (26..30), campos knockFD y winFront, enemyPurpleHasRow (si la hoja no trae la fila, todo sigue como antes).
  * GUARD_WALK (purpleArcadeChase): el morado camina con la guardia alta cuando acomoda (PA_MV_SIDE/KEEP/BACKOFF/SHUFFLE/ACROSS) o cuando se acerca esperando su turno mientras otro ataca (PA_MV_WALK con enemiesAttacking > 0). El avance directo, la carrera, el rodeo y la caminata hacia arriba no cambian.
  * Levantarse (enemyKnockdown/knockStep, derribo por patada voladora): si el morado miraba hacia donde sale volando (de espaldas a la tortuga) cae BOCA ABAJO (cuadros 0-1 de WALL_SLIDE en el aire, tirado = 1er cuadro de GETUP_FRONT) y se levanta con GETUP_FRONT; si miraba a la tortuga cae de espaldas (como antes) y se levanta con GETUP_BACK. Tirado 22 ticks (antes 40) + 5 cuadros x ENEMY_GETUP_TICKS (6); intocable todo ese tiempo y despues ENEMY_KNOCK_RISE_INV como antes.
  * Ventana de frente: initEnemyFrontWindowSpawn (el morado usa JUMP_ENTER con cuadros a mano: agachado 4 ticks, brazos arriba en el aire, cuadro de aterrizaje a menos de 14 px; misma gravedad que la patada, sin avance en X); los otros tipos siguen con la patada. Usada en la ventana L21W_FRONT del 2-1 y en las del 7-1; las 5 de la diagonal del 2-1 (L21W_ROBO_*, L21W_K_*) conservan la patada.
- level5_1.c: el que tira el misil / la goma ya no usa fw_thr_body (rip del arcade) sino foot_soldier (hoja comun, PAL2) con la fila MISSILE: marcha con cuadros 0,1,2,1; apunta con el 3; al soltar mantiene el 3 seis ticks y pasa a STANCE; camina vacio con WALK. El objeto (fw_thr_rocket/fw_thr_tire) sigue siendo un sprite aparte, ahora anclado a la mano de cada cuadro (tablas thrHandXL/thrHandUp, medidas del dorado mas alto de cada cuadro, con los mismos corrimientos mano->objeto que tenia). El resto de la logica (alcance, tiempos, proyectiles) no cambia. fw_thr_body queda sin uso (el recurso sigue en level5_1_far.res; se puede sacar para ganar ROM cuando se confirme en consola).
- Pendiente de ojo en consola: posicion del misil/goma respecto de la mano (los corrimientos salen de la hoja vieja: puede pedir 1-3 px de ajuste), que el sprite de 104x104 del tirador (era 64x72) entre en VRAM (sprVramFits ya lo protege: si no entra, el tirador espera), el cuadro de aterrizaje de la ventana, y el ritmo de GUARD_WALK a FAST 4.
- Verificado con gcc -fsyntax-only (enemy.c, level2_1.c, level7_1.c, level5_1.c) y rescomp; NO compilado con el toolchain m68k ni probado en consola.

### 208 (02/12) Foot morado: rodeo siempre por debajo, guardia alta menos frecuente, agarre desfasado en el 2-1
- Reporte de Gustavo (captura del 2-1): (1) el rodeo debe hacerse siempre por DEBAJO de la tortuga (por arriba le daria la espalda); (2) la guardia alta al caminar salia demasiado; (3) en el 2-1 el foot que sujeta queda desfasado (arriba y a la izquierda de la tortuga), "lo que nos paso siempre con el alineamiento en ese nivel".
- (3) CAUSA: el 2-1 (y el 8-1 y stage_level) reubican a mano el sprite de cada soldier despues de updateEnemyN (SPR_setPosition con la X/Y logicas del enemigo y la camara vertical). El foot que sujeta se dibuja como sprite pegado a la tortuga (player.c heldFootFollow, desde playerSetSpritePos), asi que ese reposicionamiento lo pisaba y lo dejaba en la posicion logica del enemigo (que no coincide con la de la tortuga agarrada). FIX: enemyHeldFootDrawn(e) (enemy.c/h; TRUE si el foot esta siendo dibujado por la tortuga que lo sujeta) y esos tres bucles (level2_1.c, level8_1.c, stage_level.c) saltean el SPR_setPosition de ese soldier. El 9-1 usa el bucle de stage_level.
- (1) PA_MV_CIRCLE (enemy.c): si el giro lo llevaria hacia arriba estando el soldier arriba de la tortuga (dys > 6), invierte el sentido; asi recorre solo la mitad de abajo (de un costado, por debajo, al otro costado) y vuelve. Si la tortuga esta en el borde de abajo de la lane no hay "por debajo" posible: oscila de costado.
- (2) GUARD_WALK: ahora solo con PA_MV_KEEP (guarda distancia) y PA_MV_SHUFFLE (pasitos); ya no con SIDE / BACKOFF / ACROSS ni al acercarse esperando turno.
- Verificado con gcc -fsyntax-only (enemy, level2_1, level8_1, stage_level, level5_1); NO compilado con el toolchain m68k ni probado en consola.

### 209 (02/12) The Sewer: oleaje del agua (scroll horizontal por fila de tile)
- Pedido de Gustavo: probar un movimiento chico y corto de lado a lado por fila horizontal de tiles en la parte del agua del sewer, con sentidos intercalados que despues se revierten, para imitar oleaje.
- stage_level.h: campos nuevos de StageLevel waveBgY (fila de la IMAGEN donde empieza el agua) y waveAmp (px maximos, 1..2; 0 = sin oleaje, valor de todos los demas niveles).
- stage_level.c (applyScroll, rama del fondo normal: sin far ni bandas): a las filas de pantalla que ya son agua se les suma al scroll de BG_B un corrimiento sacado de un seno de +-2 px en 32 pasos (waveTab, un paso cada 2 cuadros: ciclo de ~64 cuadros), con el signo invertido fila por medio (pares a un lado, impares al otro; se revierte solo con el ciclo) y las parejas de filas desfasadas de a 3 pasos para que no se vea una rejilla. La primera fila de agua se recalcula cada cuadro con el scroll vertical de la camara (vs = stageCamY - camYMin: con la camara arriba solo la ultima fila de pantalla es agua; abajo del todo, 5 filas); se toleran 4 px de la orilla. Solo mueve el fondo: los sprites (tortugas, soldiers, caiman) no se tocan; BG_A (los caños) tampoco. El HUD no se ve afectado.
- level3_1.c: .waveBgY = 214 (el agua morada va de la fila 214 a la 255 de bg_sewer_md.png), .waveAmp = 2.
- Costo: un lazo de 28 filas que ya existia + una suma por fila de agua; la tabla de scroll ya se mandaba por DMA cada cuadro.
- Para ajustar sin tocar logica: waveAmp (1 = mas suave), la velocidad (el >> 1 de waveT) y el desfase por pareja (* 3) en applyScroll.
- Verificado con gcc -fsyntax-only (stage_level.c, level3_1.c) y una simulacion en Python del corrimiento sobre el fondo (el agua tiene mucha textura horizontal, asi que el efecto se lee como un titilar suave); NO compilado con el toolchain m68k ni probado en consola.

### 210 (02/12) Musica: versiones nuevas del musico, "Enter Your Name" en la carga de iniciales, "Continue" nuevo
- Gustavo agrego en res/music/nuevas la tanda nueva del musico (27 vgm). Comparados por md5 con los que usa el juego: 17 son IDENTICOS (Fire, April's Room, Choose Your Turtle, Character Profiles, April is Kidnapped, Downtown, Scene Clear 1 y 2, Turtle Soup, Winter's Here, Spring, Garage, Highway Blockade, Highway Chaser, It's Technodrome, Thank You My Turtles, Shogun) y NO se tocaron. CAMBIAN y se copiaron sobre el archivo de siempre (mismo nombre, asi no cambia music_pack.txt ni las referencias): 00 SanSenpai Credit (<- "01 - SanSenpai Theme", 2,98 s), 10 The Sewers, 17 The Technodrome (<- "21 - The Technodrome (Scene 6-1)"), 20 VS. Krank, 22 VS. Shredder, 25 Epilogue, 26 Turtle Boogie, 27 Continue, 28 Game Over (<- "26 - Game Over"). Los viejos quedan en el historial de git. La carpeta nuevas/ NO se agrego al repo (son copias) y res/music/*.vgm esta en .gitignore: los vgm cambiados/nuevos NO van en el commit (quedan en la carpeta de Gustavo).
- NUEVO: "28 - Enter Your Name" -> res/music/29 - Enter Your Name.vgm (el 28 del proyecto ya era el Game Over), ultima pista de music_pack (tools/music_pack.txt + python tools/gen_music_pack.py: audio.res y music_ids.h regenerados, music_hiscore = pista 29). Loop de 17,07 s. hiscore.c (showHiscoreEntry): suena music_hiscore en loop mientras se cargan las iniciales (antes: music_profiles). Tambien entra al SOUND TEST (scenes.c soundTracks: BGM29).
- CONTINUE: music_continue ya estaba enganchado (scenes.c contMusic: suena durante la cuenta grande del continue, un solo jugador; con 2 jugadores la cuenta del HUD sigue con la musica del nivel, como antes); ahora es la version nueva (35,9 s, sin loop; la cuenta arranca en 15 y lo corta, sin dependencia de duracion).
- Duraciones atadas a cuadros, actualizadas: ending.c EPI_MUSIC_LEN 2304/1920 -> 2316/1930 (38,60 s) y CR_MUSIC_LEN 4767/3972 -> 4773/3977 (79,55 s) (NTSC/PAL); la escena de creditos y el epilogo duran lo que el vgm. scenes.c CREDITS_HOLD_SECS 2 -> 3 (el jingle de SanSenpai dura 2,98 s; con 2 s se cortaba, ya pasaba con el viejo de 2,8). gameover.c no cambia (cartel 4..6 s, el jingle nuevo dura 3,9 s).
- Verificado: los 27 vgm convierten bien con xgm2tool via rescomp (paquete music_pack de 30 pistas: 261.120 B, antes 293.888 B con 29 pistas: baja ~32 KB aunque suma una pista, el Technodrome ya no trae la bateria cruda); gcc -fsyntax-only (hiscore.c, ending.c, scenes.c). NO compilado con el toolchain m68k ni escuchado en consola.
- A probar en consola: TODOS los temas nuevos traen muestras PCM de bateria (comandos de stream; antes solo Sewers, Technodrome y Fire/Fight de las pruebas). Ver el comentario de audio.res sobre PCM mudos: con Krank/Shredder (voice over y SFX en CH2/CH3), Epilogue/Creditos, Continue, Game Over y la carga de iniciales hay que confirmar que los SFX/voces siguen sonando y que no reaparece el audio corrupto al cambiar de tema (reporte 0.5.6).

### 211 (02/12) Sewer: los dos morados de los canos entran COLGADOS de las tuberias (anim TUBE_HANG)
- Arte: fila 31 TUBE_HANG (2 cuadros) en res/sprites/foot_soldier_purple_13x13.png, generada por tools/add_foot_extra_rows.py desde el catalogo (fila 22, cols 2-3; mismo alineado al piso que JUMP_ENTER: pie a y=100). Hoja 2704x3328 = 32 filas. rescomp la acepta (32 animaciones). ENEMY_ANIM_TUBE_HANG = 31 (enemy.h).
- enemy.c: initEnemyPipeHangSpawn(e, x, y, dir, pal, type, z, tgtX) + pipeHangStep() dentro del bloque SPAWNING (campos nuevos pipeHang/pipeT/pipeAcc/pipeTgtX, se limpian en initEnemySpawn y al terminar el SPAWNING). Fase 1: colgado a la altura z = y - 96 (las manos quedan a la altura de la tuberia, y de mundo ~38), avanza ENEMY_PIPE_SPEED_Q (384 = 1,5 px/cuadro) hacia tgtX alternando los 2 cuadros cada 8 ticks. Fase 2: se suelta y cae con la gravedad de las ventanas (cuadro de brazos arriba de JUMP_ENTER y, cerca del piso, el de aterrizaje). Fase 3: ENEMY_PIPE_LAND_T (8) cuadros de aterrizaje y CHASE. No se lo puede golpear mientras entra (SPAWNING). Sin la fila (otra hoja) cae derecho como la patada de ventana.
- stage_level.h/.c: lados nuevos STAGE_PIPE_L (9, nace pasado el borde izquierdo y avanza a la derecha) y STAGE_PIPE_R (10). x[] = X de mundo del centro donde se suelta (0 = 1/3 de la pantalla del lado de donde vino: pantalla 128 / 192). Carril de aterrizaje al azar en y 114..138 (ledgeSnap). Los tipos que no son el morado entran caminando desde ese borde (initEnemyWalkInSpawn). stageSpawnEnemyAt reposiciona el sprite al nacer tambien con estos lados.
- level3_1.c (CRLF conservado): oleada 5 {540,368} -> {568,396}, con los dos morados de los canos = STAGE_PIPE_R (4to) y STAGE_PIPE_L (5to); camara trabada en 396 para que las tuberias del FG (x 385..721 de la imagen) cubran toda la pantalla mientras cruzan.
- Verificado: gcc -fsyntax-only (enemy.c, stage_level.c, level3_1.c) y rescomp de la hoja. NO compilado con el toolchain m68k ni probado en consola.
- A probar en consola: altura del colgado respecto de las tuberias (si las manos quedan arriba/abajo del tubo, tocar STAGE_PIPE_Z_OFF), si las tuberias (BG_A, prioridad alta) tapan las manos o las agarran bien, velocidad (ENEMY_PIPE_SPEED_Q), punto donde se sueltan, y que el cambio de trigger/lock de la oleada 5 (568/396) se sienta bien.

### 212 (02/12) Foot purple: cuadro JUMP_UP en el aire al saltar a una plataforma y al salir del agua (sin patada)
- Arte: fila 32 JUMP_UP (1 cuadro) en res/sprites/foot_soldier_purple_13x13.png, generada por tools/add_foot_extra_rows.py desde el catalogo (fila 13, col 1: el cuadro que Gustavo marco; la hoja del motor solo traia el 1ro de esa fila). Hoja 2704x3432 = 33 filas; rescomp OK. ENEMY_ANIM_JUMP_UP = 32.
- Salto a plataforma/escalon (stage_level.c ledgeJumpStep): en el vuelo (cuadro 2 de la anim 18) el morado muestra JUMP_UP en vez de los brazos arriba; el parado, el despegue agachado y el aterrizaje no cambian. Aplica a todo salto de escalon del morado (enemyJumpUpAvail).
- Salida del AGUA (STAGE_IN_WATER, ondulaciones del sewer): el morado ya no patea: initEnemyWaterJumpSpawn (enemy.c) usa el mismo arco que la patada (jumpZ/jumpVel del nivel) con JUMP_UP, avanza 16 ticks a 3 px como antes, y al tocar el piso muestra 8 ticks el cuadro agachado (JUMP_ENTER cuadro 1) y pasa a CHASE (el timer real lo pone el aterrizaje, no el de la patada). Los otros tipos de foot y las hojas sin la fila siguen igual. STAGE_FROM_BACK (garage) NO se tocó: sigue con la patada.
- Verificado: gcc -fsyntax-only (enemy.c, stage_level.c, level3_1.c, level2_1.c) y rescomp de la hoja. NO compilado con el toolchain m68k ni probado en consola.
- A probar en consola: que el cuadro se vea bien alineado en el aire y al salir del agua (altura/avance), y el aterrizaje agachado.

### 213 (02/12) Version 0.7.3
- GAME_VERSION (src/scenes.c) 0.7.2 -> 0.7.3: incluye las animaciones nuevas del foot purple (puntapie/guardia/levantarse/rodeo/sujetar, entrada colgado de las tuberias del sewer, cuadro JUMP_UP al saltar a plataformas y salir del agua), la ola del agua del sewer y la musica nueva (Enter Your Name, Continue). Sin compilar con el toolchain m68k.

### 214 (02/12) Fabrica (4-1): la cinta transportadora del fondo se mueve (rayas a la derecha, 20 px/s)
- Pedido de Gustavo: que lo que simula ser una cinta de linea de produccion (arriba de la plataforma NFP-1, entre los pilares rojos) tenga movimiento constante, hacia la derecha, a 20 px/s.
- Analisis del arte (bg_factory.png): las rayas diagonales son de periodo 12 px y viven en UNA fila de tiles (fila 4, y 32..39), tx 66..79 = el triple de tiles que se repite cada 24 px y dos tiles de extremo (tx 65 y 80, con el marco). rescomp (NONE ALL) los deja en 5 tiles unicos (569/570/571 y 568/572), sin flips y usados SOLO ahi (verificado con la salida de rescomp: indices de color del PNG = indices del tileset). Descartados: HScroll por linea (moveria los pilares y maquinas de las mismas lineas), ciclo de paleta (no hay indices libres), sprite encima (VRAM).
- tools/gen_factory_belt.py -> src/level7_1_belt.h (generado): 12 fases (corrimiento de 0..11 px a la derecha) de los 5 tiles; en los extremos solo se corren las columnas de rayas (tx 65 cols 5-7, tx 80 cols 0-1, y solo los pixeles que coinciden con el patron) para no mover el marco. Verifica que el tramo sea periodico y que la fase 0 sea identica al arte. --preview deja .tmp_claude/belt_phases.png.
- stage_bg.c/.h: sbgPokeCell(col, row, data): reescribe en VRAM (por CPU, 8 u32, como tileCpu) el tile de esa celda si esta dibujado (busca su slot en el cache en cada llamada; copia 'data' a RAM antes por si esta en FAR).
- level7_1.c: beltStep71() al principio de levelUpdate71: acumulador Q8 (85 por cuadro NTSC / 102 PAL = 20 px/s en ambas normas); al cambiar de fase (1 px cada 3 cuadros NTSC) reescribe los 5 tiles (160 bytes de VRAM por cambio). Si el cache recarga un tile con el arte original (la columna sale y vuelve a entrar), se corrige en el siguiente cambio de fase (<= 3 cuadros).
- Verificado: gcc -fsyntax-only (stage_bg.c, level7_1.c, stage_level.c), rescomp del fondo y comparacion de tiles/tilemap con el PNG, vista previa de las 12 fases. NO compilado con el toolchain m68k ni visto en consola.
- A probar en consola: que la cinta se vea moverse a la derecha sin parpadeos al scrollear (tiles recargados), los extremos (marco quieto) y la velocidad. Para cambiarla: BELT_STEP_Q8_NTSC/PAL en level7_1.c (px/s * 256 / Hz); para invertir el sentido, (u - k) -> (u + k) en el generador.

### 215 (03/12) Reporte de tester: tras terminar el juego, en la partida nueva faltan las voces de Splinter y la musica de la intro (PCM)
- Reporte (tester, v0.7.1a, Mega Drive 2 VA0 PAL + Everdrive Evergenesis V3): jugo entero en Mega y Arcade sin cuelgues ni pantallas negras. Unico problema: despues de terminar el juego una vez (esperando que terminen los creditos, volver al menu y empezar una partida nueva), faltan el dialogo de Splinter y la musica de introduccion de la cinematica; lo mismo si espera la musica de la intro de las cuatro tortugas saliendo de la alcantarilla.
- Que es: tanto las voces de la cinematica (fire_vo / hang_on_april_vo, CH2) como la "musica" de la intro y de la cinematica (intro_title_pcm, PCM a 6650 Hz por CH2/CH3) son XGM2_playPCMEx. O sea que despues de terminar el juego el PCM queda mudo hasta apagar la consola; no falla en el primer arranque. El flujo tras los creditos es creditos -> game over -> iniciales -> tabla -> SCENE_SEGA -> Konami -> Powered -> SGDK -> intro/titulo -> partida, o sea que se repite el arranque completo pero con el Z80 ya cargado.
- Hipotesis (NO reproducido, sin hardware): en el arranque el driver del Z80 se carga de cero con el primer XGM2_* (Z80_loadDriverInternal: YM2612_reset, PSG_reset, Z80_clear y subida del driver), pero despues de una partida entera el driver queda con estado viejo y nada lo resetea: Z80_loadDriver(XGM2) no hace nada si ya esta cargado (incluso el Z80_loadDriver "forzado" de intro_arcade.c es un no-op), y XGM2_playPCMEx tambien lo llama por dentro. Sospechosos del estado: temas con streams de PCM de bateria cortados con XGM2_stop a mitad (el audio.res documenta que ese tipo de temas deja mudos los canales PCM mientras suenan), y la SRAM de las iniciales (hiscore.c: Z80 frenado con el driver cargado, mapper extendido de la Everdrive). Descartado: bank switching (el audio es NEAR, intro_title_pcm 0x10EC00, fire_vo 0x149B00, music_pack 0x19FB00, todo < 0x300000), bgmEnabled (solo lo cambia OPTIONS) y los registros del YM de los vgm (los temas del epilogo/creditos escriben 2B=0x80 como los demas).
- Cambio (scenes.c, showSegaIntro): Z80_unloadDriver() al principio de la escena de SEGA, que es por donde pasa todo el juego al volver al arranque (tras iniciales/tabla y tras cualquier game over). Descarga el driver (carga el NULL: resetea YM2612 y PSG y limpia la RAM del Z80) y el primer XGM2_* de la escena lo recarga de cero, o sea el MISMO estado de audio que en el primer arranque. En el primer arranque no cambia nada (driver NULL ya cargado). Costo: unos ms en el logo de SEGA.
- Verificado: gcc -fsyntax-only (scenes.c). NO compilado con el toolchain m68k ni probado en hardware: es una correccion defensiva de una causa NO confirmada.
- Si el tester sigue sin PCM despues de un juego completo: (1) probar sin guardar iniciales (puntaje 0 / sin entrar en la tabla) para descartar la SRAM; (2) ver si tambien faltan los SFX de los niveles (golpes) en esa partida (si si, el PCM esta muerto en general); (3) probar tras un game over normal en vez de tras los creditos. La siguiente opcion seria resetear tambien despues de hsSramSave y no tocar CTRL0 (hiscore.c, hsMedIO) si la Everdrive no es la X/Pro.

### 216 (03/12) Salto del escalon (subir a una plataforma): el blanco de espada y el del cuchillo usan el cuadro de "subiendo" de su patada voladora
- Gustavo marco un cuadro (66x81, el blanco con el cuerpo subiendo, sin espada a la vista) que el foot de la espada tiene que mostrar al saltar desde abajo a una plataforma, y lo mismo en el del cuchillo si hay uno parecido. Buscado en las hojas por colores: es el 2o cuadro de la patada voladora (WHITE_ANIM_KICK, fila 10, cuadro 1; la silueta coincide en los 815 pixeles, solo cambian los tonos porque el que marco es el de la hoja Mega) y en el cuchillo el 2o cuadro de KNIFE_ANIM_FLYKICK (fila 8). No hizo falta arte nuevo ni tocar las hojas arcade/mega: los dos cuadros ya estaban.
- enemy.c/h: enemyLedgeAirPose(e, &anim, &frame): morado -> JUMP_UP/0 (como en el 212), blanco -> WHITE_ANIM_KICK/1, cuchillo -> KNIFE_ANIM_FLYKICK/1; FALSE para otros tipos o si la hoja no tiene la fila/cuadro. stage_level.c, ledgeJumpStep: el aire del salto (cuadro 2) usa esa pose; ojo que el blanco de 3 cuadros remapeaba el cuadro (fr3) antes de la pregunta, por eso ahora se guarda inAir antes del remapeo. Parado/inicio/aterrizaje siguen con los cuadros agachados de siempre (fila 14 blanco, 10 cuchillo).
- Igual que el morado: se usa en cualquier salto del escalon (subir y bajar), no solo al subir. Si se quiere solo al subir, hay que guardar el sentido en ledgeJumpStart (ljPeak distingue pero no esta guardado).
- Alineacion: el cuadro de la patada tiene los pies en y=92 de la celda (el idle en 93), asi que la altura queda casi igual; en X el cuerpo queda ~5 px a la izquierda del cuadro agachado (es como esta dibujado en la patada).
- Verificado: gcc -fsyntax-only (enemy.c, stage_level.c). NO compilado con el toolchain m68k ni probado en consola.

### 217 (03/12) Menu de OPCIONES: el boton "SPECIAL" pasa a decir RUN / CORRER / CORRER
- El boton que antes era el especial ahora corre, asi que la etiqueta del menu CONTROL PAD (tipos A..D) cambia: SPECIAL -> RUN (ingles), ESPECIAL -> CORRER (espanol), ESPECIAL -> CORRER (portugues). text.h: TXT_BTN_SPECIAL renombrada a TXT_BTN_RUN; scenes.c: sus 4 usos (tabla de los tipos de control). Las demas apariciones de "SPECIAL"/"ESPECIAL" (SPECIAL THANKS de los creditos) no se tocan.
- Verificado: gcc -fsyntax-only de scenes.c con los 3 idiomas (TMNT_LANG 0/1/2). NO compilado con el toolchain m68k ni visto en pantalla. La etiqueta nueva es mas corta que la vieja, asi que no deberia pasarse del ancho del menu.

### 218 (03/12) Creditos: 8 nombres mas de la comunidad (itch.io) en los Special Thanks
- Pedido: agregar los que faltaran de danevansjackson, justin122122122, otterpopdotorg, lucasdosanjos, gwsand3rs, hector.len12, gtburns48215, editorandyd y "Arley Laurindo de Oliveira". EDITORANDYD ya estaba (pantalla del 23/11): no se repite. Los otros 8 no estaban.
- ending.c (crEntries): los tres primeros ocupan los lugares libres que quedaban en las pantallas de DENZILLA, DCORDOBAA12345 y WODAHSEHT (más[2] estaba en NULL); los otros cinco (LUCASDOSANJOS, GWSAND3RS, HECTOR.LEN12, GTBURNS48215, ARLEY LAURINDO DE OLIVEIRA, 26 caracteres) forman una pantalla nueva al final. Todas en mayusculas y con glifos de la fuente arcade (letras, digitos y punto); ninguna pasa de 32 caracteres.
- Tiempo: la musica dura fija 4773 cuadros NTSC (3977 PAL) y el tiempo de cada pantalla sale de repartir lo que queda (CR_W_ARCADE 2 / CR_W_OTHER 3). Con una pantalla mas (30 en total) cada una pierde ~0,1-0,2 s. Una pantalla de 5 nombres se escribe en ~2,3 s y despues queda ~1,5 s con todo a la vista.
- Verificado: gcc -fsyntax-only (ending.c). NO compilado con el toolchain m68k ni visto en pantalla (ni en PAL).

### 219 (03/12) Creditos: escena de agradecimientos con los nombres subiendo en vertical
- Motivo: los Special Thanks eran 11 pantallas tipeadas de 5 nombres que se repartian la musica (79,5 s fijos) con el resto; cada nombre nuevo recortaba a todas y una pantalla de 5 nombres quedaba solo ~1,5 s con todo a la vista (DEVLOG 218).
- ending.c: las 11 entradas tipeadas de la comunidad salen de crEntries (queda el "SPECIAL THANKS M, INOUE" del staff del arcade) y sus 55 nombres pasan a crThanks[] (mismos nombres y orden, con los 8 de la 218). Nueva crThanksScene(), que corre despues de la ultima pantalla del staff (la del tester) dentro de showStaffCredits, con la misma musica y el mismo fondo:
  1. El texto de la ultima pantalla se borra y las tortugas salen aceleradas (CR_EXIT_SPEED 4 px/cuadro, 104 cuadros como maximo).
  2. Se limpia BG_A, scroll horizontal en 0 y se escriben las lineas virtuales 0..31 (anillo de VDP_getPlaneHeight() filas; la fila de cada linea es linea % filas).
  3. Scroll vertical de plano (VDP_setVerticalScrollVSync, valor positivo = el contenido sube): "SPECIAL THANKS" (amarillo, PAL2) entra por abajo y despues un nombre cada 2 filas (verde, PAL3). pos = recorrido * cuadro / total, suave y exacto: 1008 px en CR_TH_SECS = 30 s (33,6 px/s; cada nombre se ve ~6,7 s). El ultimo nombre queda en la fila 13 hasta que termina la musica (menos el fundido). Las filas nuevas se escriben una por vez, 2 por delante de lo visible.
  4. START corta todo, como antes.
- Reparto de tiempo: el reservado para la escena (CR_TH_SECS + CR_LAST_SECS, mas la salida de las tortugas) se resta del reparto de las pantallas del staff. Resultado calculado (NTSC, caracteres estimados): arcade ~2,1 s por pantalla, port ~3,2 s (antes ~1,6 s y ~4,5 s). Para dar mas o menos tiempo al scroll: CR_TH_SECS.
- Para agregar un nombre: una linea en crThanks[] (mayusculas, glifos de la fuente, hasta 32 caracteres). No hace falta tocar nada mas: el scroll se reparte solo (solo cambia la velocidad).
- crStep sale temprano con crPanelOn = FALSE (el fundido final ya no redibuja las tortugas).
- Verificado: gcc -fsyntax-only de ending.c con TMNT_LANG 0/1/2 (sin avisos propios). NO compilado con el toolchain m68k ni probado en consola/emulador. A mirar: que el scroll suba (si bajara, hay que invertir el signo), que no haya saltos al entrar cada fila, la salida de las tortugas, que el ultimo nombre quede centrado, y en PAL la duracion total contra la musica (3977 cuadros).

### 220 (03/12) 2-1: los foot soldiers usan la animacion del salto del escalon al subir y bajar de la cornisa
- Reporte: en el 2-1, al subir o bajar de la plataforma (la cornisa sobre los portones), los foot soldiers no usaban la animacion que corresponde. Causa: el 2-1 tiene su propia trepada (level2_1.c, eClimb: interpola e->y a LVL21_CLIMB_SPEED px por cuadro, ~13 cuadros) y nunca cambiaba el cuadro: caminaban mientras subian. La animacion del salto (ledgeJumpStep, DEVLOG 212/216) solo existe en el motor generico de niveles (stage_level.c).
- enemy.c/h: nueva enemyLedgeJumpPose(e, phase) (0 parado, 1 inicio, 2 aire, 3 aterrizaje) con la logica que estaba en ledgeJumpStep: remapeo del blanco de espada de 3 cuadros y cuadro de aire de cada tipo (enemyLedgeAirPose: morado JUMP_UP, blanco y cuchillo el 2o cuadro de la patada voladora). stage_level.c, ledgeJumpStep, ahora la llama (mismo resultado que antes, una sola copia).
- level2_1.c: al arrancar la trepada se calcula cuantos cuadros dura (distancia / LVL21_CLIMB_SPEED, eClimbN) y se lleva la cuenta (eClimbT). Durante la trepada, subiendo o bajando: los 2 primeros cuadros el inicio (agachado), despues el cuadro de aire y los ultimos 3 el aterrizaje. Solo si el soldier esta en CHASE o PATROL, en el piso y sin golpe; si ataca, lo golpean o lo tiran, se deja como esta. Los tipos sin fila de salto (enemyLedgeJumpAnim = -1) siguen caminando. La posicion (e->y, el desplazamiento visual LVL21_PLAT_FOE_UP) no cambia.
- Verificado: gcc -fsyntax-only de enemy.c, stage_level.c y level2_1.c (solo avisos que ya estaban). NO compilado con el toolchain m68k ni probado en consola. A mirar: que al subir se vea agachado -> aire -> aterrizaje y no se corte, que al bajar tambien, que no queden con el cuadro del salto despues de llegar (la caminata se reanuda en el cuadro siguiente), y la altura del sprite (el recorrido es lineal, sin arco, igual que antes).

### 221 (03/12) Salto del escalon: el cuadro de "subiendo" solo al SUBIR; al bajar, el cuadro de aire de la fila del salto (2-1 y niveles con escalon)
- Reporte: en el 2-1 la subida a la cornisa estaba bien, pero la bajada tenia que ser la misma que usan para bajar el escalon en The Sewer.
- Causa: en la 212/216 puse el cuadro de "subiendo" (morado JUMP_UP; blanco y cuchillo, el 2o cuadro de la patada voladora) en el aire del salto en los DOS sentidos, y la 220 lo copio al 2-1. Pero ese cuadro es solo para subir a una plataforma (el pedido de la 212); al bajar corresponde el cuadro de aire de la propia fila del salto (el de siempre).
- enemy.c/h: enemyLedgeJumpPose(e, phase, up): en el aire usa enemyLedgeAirPose solo si up; si no, el cuadro 2 de la fila del salto (remapeado en el blanco de 3 cuadros). stage_level.c: ljUp[] se fija en ledgeJumpStart (step < 0 = sube); level2_1.c: up = eClimb > 0. Efecto tambien en The Sewer y los demas niveles con escalon: al bajar vuelven a mostrar el cuadro de aire de la fila del salto, al subir queda el de "subiendo".
- Verificado: gcc -fsyntax-only (enemy.c, stage_level.c, level2_1.c). NO compilado con el toolchain m68k ni probado en consola. Si en The Sewer se queria el cuadro de "subiendo" tambien al bajar, es cambiar `up` por TRUE en esa llamada.

### 222 (03/12) Shredder: comportamiento del arcade (armadura, rayo por temporizador, retroceso, esperas por dificultad, velocidad) y hitbox ajustada a la hoja
- Pedido: comparar el Shredder con el del port de PC (tmnt-port-1.0.5, logica del arcade; tablas ROM leidas del desensamblado de MAME) y aplicar las diferencias; despues revisar la hitbox.
- Correccion al analisis previo: en el arcade el rayo solo existe mientras `health_bars < 0`, o sea la fase CON ARMADURA (vida 112..192 de un total ~85%); tras romperse (2 barras chicas, 10..16 c/u) no hay rayo. Tablas: ray_wait 600/600/600/540/480/420/360/300 frames, attack_wait 6,6,6,6,5,4,3,2, guard_wait 8,8,8,7,6,5,4,3, clone_limits 0/3/6/9/12.
- shredder_boss.c/.h:
  - Armadura: el VERDADERO suelta la pieza (helmetOff + estado nuevo SHRED_LOSEBAR, 12 frames parpadeando, no golpeable) al bajar de SHRED_ARMOR_HP (5 de 35 = ~15%); sin armadura `canRay` da FALSE, asi que el rayo queda solo para la fase armada. La copia sigue con el casco a SHRED_HELMET_HP como antes.
  - Rayo por temporizador (rayWait, SHRED_RAY_WAIT 540 escalado con diffCooldown segun jugadores/arcade) en vez de "rayReady tras un golpe / 50% cerca". Al cumplirse: SHRED_RAYLINE (golpeable): a menos de 80 px se aleja de lado a 2,5 px/f (si topa con el borde, va por la fila); si no, va a la fila de la tortuga; dispara con |dy|<3 o a los 240 frames. Reserva rayOwner desde el inicio (un solo rayo). Un golpe durante RAYLINE o RAY (ahora golpeables) lo cancela y deja rayWait=1 (reintenta enseguida).
  - Retroceso: cada tercer golpe (contador knockHits propio, independiente del de contraataque) lo empuja SHRED_KNOCK_T=16 frames a 2 px/f hacia atras dentro del HURT. Si ese golpe dispara el contraataque (3 consecutivos) no hay empuje.
  - Esperas: SHRED_STANCE_T y SHRED_WALK_REACT pasan por diffCooldown (100/80/70/60%): mas dificultad = reacciona antes.
  - Velocidad: SHRED_WALK_Q 288 -> 384 (1,5 px/f, arcade 0x180), SHRED_WALK_FRAME 6 -> 5.
  - Hitbox (medida con el bbox de cada cuadro de shredder_boss_gen.png): hurtbox de las tortugas sobre el: centro desplazado SHRED_BODY_DX=4 hacia donde mira, semiancho 14 -> 16, alto 72 -> 76, lane 5 -> SHRED_BODY_DY 8 (arcade +-8). Alcance de sus ataques por cuadro (atkReachF = punta de la espada + 8): estocada 81/87 (antes 64 fijo, la punta dibujada llega a 73/79), tajo arriba 57/43, tajo 51/36, barrida 42/49 (antes 46/46/50 fijos).
- NO cambie: golpe solo de frente (el arcade permite de espalda con otra animacion), vida/clones (el limite de clones del arcade por cantidad de tortugas no esta portado), tablas de ataque por distancia (no volcadas).
- Verificado: gcc -fsyntax-only (shredder_boss.c, level9_1.c). NO compilado con el toolchain m68k ni probado en consola: equilibrio de rayo (frecuencia, alineacion), empuje y alcance de la estocada a probar.

### 223 (03/12) Shredder: recibe golpes por la espalda (como en el arcade)
- Pedido: que pueda recibir golpes por la espalda. En el arcade existe enemy_shredder_flinch_from_behind (otra animacion y el empuje del tercer golpe hacia adelante).
- shredder_boss.c: se saco el filtro "la tortuga lo tiene que estar mirando" de shredderPlayerHits; la geometria del golpe (alcance en la direccion de la tortuga y hurtbox) ya decide si conecta. El empuje del tercer golpe va ahora LEJOS de quien pego (knockDir nuevo en el .h): de frente lo manda hacia atras, de espalda hacia adelante. Si el golpe dispara el contraataque (3 seguidos), se da vuelta hacia la tortuga antes de la estocada (antes atacaba hacia donde miraba).
- No hay animacion propia de "golpeado de espalda" en la hoja: usa la de siempre (HURT). Con la hoja nueva se podria sumar en SHRED_HURT segun el lado.
- Verificado: gcc -fsyntax-only (shredder_boss.c, level9_1.c). NO compilado con m68k ni probado en consola.

### 224 (03/12) Shredder: casco con 4 cuadros girando (hoja nueva) y nace mas arriba, dentro del portal
- Pedido: (1) en res/sprites/shredder_boss.png se agregaron cuadros del casco (la pieza de armadura que sale volando) y retoques; (2) la primera fila de la hoja (materializacion) es la salida del portal del fondo: tiene que nacer mas arriba para dar la ilusion de que lo atraviesa.
- tools/gen_final_bosses.py: el casco toma ahora los 4 cuadros (x 336, 379, 426 y 468 de la fila de muerte; 12x12 c/u, solo indices 3/5/6/9/11 de la paleta de Shredder) -> shredder_helmet_gen.png 64x16 (antes 1 cuadro 16x16). Regeneradas shredder_boss_gen.png (con los retoques de la hoja, ~2400 px distintos) y shredder_helmet_gen.png. El generador tambien reescribe las hojas de Krang y del rayo: son identicas pixel a pixel a las del commit (solo cambia la codificacion del PNG) salvo krang_zap_gen.png, que ahora es el chispazo del arcade hecho a mano (ad59c89) y el generador lo pisaba con el viejo: se restauro el de HEAD y la generacion del zap quedo comentada en el script.
- shredder_boss.c/.h: el casco gira por sus 4 cuadros (SPR_setFrame a mano, helmT, cambia cada 2 ticks; antes 1 cuadro quieto). res/final_bosses.res: comentario (el SPRITE sigue 2x2 tiles; la hoja pasa a 4 cuadros en una fila).
- Portal: L9_BOSS_Y 170 -> 132 (el borde de abajo de la abertura del portal en final_room.png esta en y~130; Shredder mide ~78, asi la materializacion queda dentro). shredderSpawn deja nacer al verdadero hasta SHRED_PORTAL_RISE=24 px por arriba del tope de la lane (148) -> nace en y=132; al terminar de aparecer pasa a WALK (sale caminando) y el clamp de lane lo baja 1 px/frame mas lo que camina, en vez de pegarle un salto a la lane. La copia sigue naciendo en la lane.
- Verificado: gcc -fsyntax-only (shredder_boss.c, level9_1.c); la hoja nueva y el casco inspeccionados por tamanio/pixeles (4 cuadros de 96 px). NO compilado con m68k ni visto en consola: altura de la materializacion contra el portal y el descenso a probar (se ajusta con L9_BOSS_Y / SHRED_PORTAL_RISE).


### 225 (03/12) The Sewer: ratas cruzando el agua y el Rey Rata antes de cortar la escena
Pedido: al saltar las tortugas fuera del nivel, por el agua entran desde la derecha muchas ratas (las decorativas) por varias lineas y despues entra el Rey Rata (ratking.png) hasta quedar a la derecha, subiendo y bajando un poco como si flotara; despues se pasa de escena como antes. Es estetico.
- level3_1.c: nuevo estado XT_RATS entre XT_JUMP y XT_HOLD de bossExit31 (bloque xr*). 8 sprites sewer_rat reciclados (XR_RAT_N; los 320 px/linea del VDP alcanzan para ~8 de 32 px), 4 carriles superpuestos con el borde de abajo en y de mundo 212/216/220/224 (el agua violeta empieza en la fila 214 y la pantalla llega a 223), profundidad por carril, velocidad 2,5 a 3,5 px/f, una nueva cada 8-16 cuadros durante 300 cuadros (~35 ratas), chillido little_mouse_sfx cada 30-70 cuadros mientras haya alguna. La hoja mira a la izquierda: no se espeja.
- Rey Rata: nuevo SPRITE sewer_ratking (res/level3_1_far.res, 7x12 tiles, PAL3 con su paleta propia de 15 colores, la carga xrBegin; Baxter ya no esta). El arte es 55x90: tools/gen_sewer_ratking.py lo pasa a ratking_pad.png (56x96, pies abajo). Se pide primero (84 tiles); si no entra en VRAM la escena sigue solo con las ratas. Entra a los 240 cuadros (todavia pasan ratas) a 1 px/f, se detiene a 12 px del borde derecho y flota XR_KING_HOLD=180 cuadros con un vaiven de hasta 3 px hacia arriba (tabla xrBob, un paso cada 2 cuadros); su borde de abajo queda 3 px bajo la pantalla para que el vaiven no deje hueco. Despues XT_HOLD (30) y corte como antes.
- stage_level.c/.h: nueva stageCamYForce (STAGE_CAMY_FREE por defecto): si no es FREE, camYTarget devuelve ese valor. El final del Sewer la pone en 0 (si una tortuga terminaba arriba en la vereda la camara quedaba subida y el agua se salia de pantalla) y bossInit31/bossRelease31 la sueltan. Los demas niveles no cambian.
- res/level3_1_far.h: agregada la linea extern de sewer_ratking (generado por rescomp; el build la regenera igual).
- Verificado: gcc -fsyntax-only de level3_1.c y stage_level.c (sin warnings nuevos); ratking_pad.png 56x96 con la misma paleta. NO compilado con m68k ni visto en consola: a probar la altura de los carriles sobre el agua, la cantidad/velocidad de ratas (XR_*), el color del Rey Rata en PAL3 y que entre en VRAM.


### 226 (03/12) Baxter (The Sewer): los Mousers no se retiran cuando la tortuga salta
Sintoma: en la pelea con Baxter, cuando la tortuga salta los Mousers dejan de perseguirla y se quedan quietos; como la pelea pide saltar todo el tiempo, estaban casi siempre parados.
Causa: la IA del arcade (ratArcadeMove) trata "tortuga que no se puede golpear" (saltando, invulnerable, especial) como `down`: la rata retrocede 32 cuadros y se sienta esperando. La excepcion para no retirarse solo existia para `fierce` (los del jefe Mouser). Ademas las ratas de la nave de Baxter reciclan los cupos de los Mousers de los huecos y heredan `arcade = 1` (ratSpawnFromShip no lo pone en 0), asi que corren esa misma IA sin la excepcion.
- baxter.c/.h: nuevo baxterRatNoRetreat(bool) (global ratNoRetreat). Con el modo prendido `noRetreat = fierce || ratNoRetreat`: nunca hay `down` (no retroceden ni se sientan) y no inician la mordida cuando la tortuga no se puede golpear (igual que los fierce). Apagado por defecto: el resto de los niveles no cambia.
- level3_1.c: bossStart31 lo prende; bossInit31 y bossRelease31 lo apagan.
- Verificado: gcc -fsyntax-only (baxter.c, level3_1.c). NO compilado con m68k ni probado en consola. No toque level7_1 (misma IA, otro jefe): si pasa lo mismo ahi, basta llamar baxterRatNoRetreat(TRUE) en su inicio de jefe.


### 227 (03/12) Central Park (nieve): los dos carteles de Pizza Hut pasan a "pizza hut white.png"
- tools/gen_level_snow.py: PIZZA = [('pizza hut white.png', 1100), ('pizza hut white.png', 2440)] (antes el dorado y el blanco, los dos "com neve"). Misma posicion, misma paleta (el PNG nuevo, 100x100, usa los mismos 10 indices; sin nieve sobre el marco). Regenerados bg_snow_md.png / bg_snow_map.bin / bg_snow_tiles.bin / bg_snow_preview.png y src/level_snow_bg.h (LVLSNOW_BG_TILES 1250 -> 1230; peor caso 376 igual).
- Las patas de los carteles llegan a y 128 (>= OBST_Y0 126) y el generador las contaba como obstaculo (pared hasta 156 en 3 columnas por cartel). El header commiteado no las tenia; ahora una mascara (pizzaMask) las excluye de la deteccion: lvlSnowWalkTop queda identico al de HEAD.
- Verificado: el generador corre sin asserts y el fondo se inspecciono a mano (ambos carteles, nuevos). NO compilado con m68k ni visto en consola.


### 228 (03/12) Bebop y Rocksteady (garage 4-1 y fabrica 7-1): los foot soldiers vivos ya no cambian de colores
Feedback de un tester (v0.7.1a, Everdrive): los dos foot soldiers que siguen vivos cuando llegan Rocksteady y Bebop pasan a tener los colores "revueltos" (blanco/rojo del jefe) y vuelven a la normalidad al vencer a los jefes. En el modo donde entran los dos jefes (los de las capturas); en el otro modo no pasa.
Causa: al salir Bebop se carga la paleta del jefe "quemada" (parpadeo de vida baja) en PAL2, que es la linea de los foot soldiers (el comentario decia "ya sin soldiers", pero nada lo garantizaba). Al terminar los jefes PAL2 se recarga y los soldiers vuelven. En la fabrica (7-1) ademas PAL3 es compartida con los soldiers blancos, los Mousers y los Rodney.
- level4_1.c: Bebop espera en la puerta abierta del ascensor hasta que stageAliveEnemies() == 0 (la oleada ya no avanza; la camara sigue clavada); red de seguridad BEBOP_CLEAR_GIVEUP=1800 cuadros (30 s): los que sobren se sacan sin explosion (stageDismissEnemies) para no trabar el nivel.
- level7_1.c: igual en sb71Update (SB_WAIT): espera a que no queden soldiers + Mousers (baxterRatAliveCount) + Rodney (rod71Active) antes de entrar Bebop; waveBusy71 ya frena las oleadas mientras sb71Busy. SB71_CLEAR_GIVEUP=1800 -> stageDismissEnemies + baxterRatReleaseAll + rod71Release.
- Verificado: gcc -fsyntax-only (level4_1.c, level7_1.c; el unico warning, hudHealSoon, ya estaba). NO compilado con m68k ni probado en consola. Efecto de juego a mirar: los jefes ya no entran con soldiers en pantalla (hay que matarlos primero, o pasan 30 s).


### 229 (03/12) Bebop/Rocksteady: en vez de esperar con la puerta abierta, el ascensor / la capsula no salen hasta matar a los soldiers
Mejora de 228 (idea de Gustavo): la causa se corta antes, en el disparador, y no queda la puerta abierta sin nadie.
- level4_1.c: bossStart41 ya no abre la persiana: marca doorPending y bossUpdate41 la abre (DOOR_OPENING) cuando stageAliveEnemies() == 0; red de seguridad DOOR_CLEAR_GIVEUP = 1800 cuadros -> stageDismissEnemies. Se saco la espera de Bebop de 228.
- level7_1.c: special71 / SP_CAPSULE (Mega Mode) devuelve FALSE mientras haya soldiers vivos: stage_level reintenta (con alive > 0 espera sin limite, no entra en el salteo por VRAM). En sb71Update queda la espera de 228 solo como respaldo para Mousers de los huecos y Rodney (PAL3), sin la parte de soldiers.
- Verificado: gcc -fsyntax-only (level4_1.c, level7_1.c; solo el warning hudHealSoon que ya estaba). NO compilado con m68k ni probado en consola.


### 230 (03/12) Sin voltereta de pared al caer de un escalon (reporte de tester: "The Spinning Effect")
Reporte (v0.7.1a): al bajar de una plataforma alta a otra baja cercana (escalon del Sewer, plataforma NFP-1 de la fabrica), si se aprieta arriba (y hacia la pared) mientras cae, la tortuga empieza a girar en el aire; en ese estado los soldiers no la lastiman (en el Sewer solo la tocan los misiles).
Causa: la voltereta de pared del arcade (14/11) se engancha con jumpZ >= 64 empujando hacia una pared que toca la sonda del nivel. playerFallTo (caer del escalon) deja a la tortuga en STATE_JUMPING con jumpZ = la altura del escalon, y apretando arriba la lane (y) vuelve a quedar por encima del tope del frente (pared segun playerWallBySpans), asi que la caida de un escalon la enganchaba. La voltereta ademas es aerea (intocable) y dura: 8 cuadros apoyada + la caida con gravedad desde 0.
- player.h/.c: nuevo campo ledgeFall. playerFallTo lo pone en 1; los saltos de las tortugas (los dos arranques de salto) y el reset lo ponen en 0; el enganche de la voltereta exige !ledgeFall. La voltereta sigue igual con saltos hechos con el boton C (donde el arcade la tiene).
- Verificado: gcc -fsyntax-only (player.c). NO compilado con m68k ni probado en consola. No cambie la regla "en el aire no se recibe dano" (es del arcade); solo se corta el atajo de caida + voltereta. Si el tester la encuentra tambien saltando con C contra la pared del escalon, eso es el arcade: se puede acotar mas (PLAYER_FLIP_MIN_Z).


### 231 (03/12) Se revierte 230: la voltereta de pared queda como en el arcade (tambien al caer de un escalon)
Revisado el port de PC (tmnt-port-1.0.5, src/objects/turtles.c): turtle_jump_top evalua el enganche de la voltereta en el estado de salto, subiendo y tambien cayendo (rama turtle.falling), con altura >= 0x40 sobre el piso, empujando hacia la pared y con el bit de contacto del mapa del piso; no distingue si el salto vino del boton o de caer de un escalon. turtle_wall_jump no deja controlar (inputs en 0) y en el aire no se recibe dano. Lo que reporto el tester ("Spinning Effect", Sewer 1127-1187 y fabrica 1956-2001) es el comportamiento del arcade en las mismas zonas medidas de las capturas.
- Revertido c1bc998 en res/player.c/.h (campo ledgeFall y su chequeo). Queda identico al arcade. Si hiciera falta acotarlo, la perilla es PLAYER_FLIP_MIN_Z.
- Verificado: gcc -fsyntax-only (player.c). NO compilado con m68k.


### 232 (03/12) Sewer: el escalon (piso de arriba seco / piso de abajo con agua) sigue durante la pelea con Baxter
Reporte de tester (v0.7.1a): al empezar la pelea con Baxter los dos pisos se unen y la franja queda plana. Gustavo mando la captura del arcade (rotulada "top step" / "bottom step"): ahi los dos pisos siguen durante la pelea.
Causa: stage_level apagaba el escalon (ledgeOff) al arrancar cualquier jefe (commit d4faaa4, 29/09, pedido de entonces: "el escalon no tiene que afectar la pelea del jefe").
- stage_level.h/.c: nuevo StageLevel.ledgeInBoss (false por defecto: el resto de los niveles igual, incluida la fabrica) y stageLedgeOff() para apagarlo a mano.
- level3_1.c: .ledgeInBoss = TRUE. Al caer Baxter (bossExit31, XT_OFF) se llama stageLedgeOff(): la escena de salida (caminar al borde izquierdo, salto, ratas y Rey Rata) va sobre una franja sola como antes.
- Lo que cambia en la pelea: las tortugas vuelven a necesitar saltar/bajar el escalon para cambiar de piso (se baja caminando desde el borde, se sube saltando). Las ratas de la nave y Baxter siguen usando todo el rango de lanes (no usan la logica del escalon; las ratas de la nave pueden quedar en la cara del escalon, como ya pasaba con los Mousers de los huecos antes del jefe).
- Verificado: gcc -fsyntax-only (stage_level.c, level3_1.c; solo los warnings ex/ey que ya estaban). NO compilado con m68k ni probado en consola: a mirar la pelea con Baxter en los dos pisos (ratas que aterrizan en la cara del escalon, sombra de la nave) y que la escena de salida arranque bien.


### 233 (03/12) CO-OP CPU: la segunda tortuga la maneja la consola (primera version: soldiers y oleadas)
Pedido de Gustavo (con consejos de Gemini): poder jugar cooperativo con un solo mando.
- Menu: sobre "2 TURTLES", DERECHA cambia el texto a "CO-OP CPU" (IZQUIERDA lo vuelve; TXT_MENU_COOP en text.h). Solo vale si se confirma esa opcion (scenes.c: coopCpu, menuDraw4P, showPlayerSelect).
- Seleccion de tortuga: el P1 elige libre (la CPU no ocupa ninguna); al confirmar, la CPU toma otra al azar (cpuAllyPickChar).
- Entrada: la IA es un JOYPAD VIRTUAL. Player.cpu (initPlayer lo pone si coopCpu y joyId == playerJoy(1)); updatePlayer lee cpuAllyJoy(p) en vez del mando (botones logicos del TYPE A, sin remapeo). Caminata, combo, salto, escalon, voltereta: las de siempre. level2_1.c lee cpuAllyHeld (la ultima entrada, sin avanzar la IA) en el "subirse" de la plataforma.
- src/cpu_ally.c/.h (nuevo): decide cada 4 cuadros y mantiene la entrada. SEGUIR (a 56..90 px del P1 y su carril) / ADQUIRIR (soldier mas cercano; penaliza el que el P1 esta golpeando y los que estan en HURT; solo los que estan en pantalla) / ATACAR (a <=36 px y carril <=6: se da vuelta y aprieta B, soltando entre golpes) / agarrada por un soldier: machaca B / atascada: salta (con ARRIBA si el P1 esta en un carril mas alto) y a los 2 s se TELETRANSPORTA detras del P1 (parpadea e intocable 60 cuadros); tambien si queda a mas de 220 px del P1 por 3 s. Con el P1 fuera de juego avanza a la derecha.
- Pizza: cpuAllyMayEat en los 6 sitios de recogida (2-1, 3-1, 4-1, 5-1, 7-1, 8-1): la CPU solo agarra con la barra en 3 o menos. OJO: no va a buscar la pizza, solo no la toma de paso.
- Continue: si el P1 sigue en juego la CPU aprieta START sola (gasta un continue como una persona); si el P1 tambien esta fuera no hace nada. Tabla de puntajes: el puntaje de la CPU no entra (hiscore.c).
- enemy.c: enemyPool() (NULL si el nivel en curso no pidio el pool: los niveles sin soldiers no dejan fantasmas del anterior; initPlayer lo suelta, enemyPoolAcquire lo reactiva, revivePlayer lo conserva).
- No incluido (a proposito): inmunidad a trampas (la CPU las recibe), logica contra jefes (se queda cerca del P1 y no pega), que vaya a buscar la pizza, especial (A).
- Verificado: gcc -fsyntax-only (cpu_ally.c, player.c, enemy.c, hiscore.c, scenes.c, level2_1/3_1/4_1/5_1/7_1/8_1.c, street_2_1.c) sin errores ni warnings nuevos. NO compilado con m68k ni probado en consola: los numeros (36 px de alcance, 30 de parada, 56/90 de seguimiento, 2 s de atasco) son estimados y hay que afinarlos jugando.


### 234 (03/12) Co-op CPU: ataca a todo (jefes, Mousers, voladores) y hace patadas voladoras
Pedido de Gustavo (la 233 anda bien): que la CPU no se limite a los foots y que salte y patee.
- Registro de objetivos (cpu_ally.h/.c): cpuAllyTarget(cx, feetY, flags), que cada modulo llama desde su update, un cuadro por cada uno vivo y golpeable (vale 3 cuadros). La IA elige entre los soldiers del pool y lo registrado con el mismo costo (distancia + 2 x carril, penaliza lo que el P1 esta golpeando). Un modulo que no llama simplemente no es objetivo.
- Registrados (solo estados en que se los puede golpear): Bebop, Rocksteady, Krang, Traag, Granitor, Tora, Shogun, Shredder, Robot (latigo), Mouser Boss, Baxter volador (BaxterFly), ratas/Mousers (baxter.c), Frosty, Scorpions y Tigres del dojo. La nave de Baxter y Baxter volador en el aire entran con CPU_T_AIR.
- Patada voladora: con un objetivo alineado de carril a 58..110 px, 1 de cada ~3 decisiones (y con 2,5 s de espera entre saltos) salta hacia el (C + direccion); en el aire vuela hacia el y aprieta B una vez al llegar a la altura de la patada media (PLAYER_AJ_KICK_LOW_Z). El salto es el del jugador (misma funcion): en el aire no recibe dano.
- Voladores (CPU_T_AIR): no pega en el suelo; se para debajo (a 14 px) y salta + patea cuando esta alineada con su sombra.
- Los registros se agregan en 15 archivos con un bloque switch de 1 linea cada uno (bebop, rocksteady, krang, traag, granitor, tora, shogun, robot, mouser_boss, baxter_fly, baxter, shredder_boss, frosty, dojo_scorpion, dojo_tiger).
- Verificado: gcc -fsyntax-only (cpu_ally.c y los 15 modulos) sin errores ni warnings nuevos. NO compilado con m68k ni probado en consola. A mirar: que la patada llegue a los jefes (distancia de salida 58..110 px es un estimado), que contra la nave de Baxter la altura del salto la alcance, y que no se "enamore" de un objetivo inalcanzable (el atasco la teletransporta a los 2 s).


### 235 (03/12) Co-op CPU: los saltos salian cortos y sin patada (hay que mantener C durante la subida)
Reporte de Gustavo (video): la CPU daba tres saltitos en el lugar y no pateaba.
Causa: el salto del jugador es de altura variable (como el arcade): si C se suelta antes de PLAYER_AJ_RISE_F (14) cuadros, jumpCut corta la subida. La CPU apretaba C solo 4 cuadros (una decision) y en el aire devolvia solo direcciones: saltito de ~30 px que nunca llegaba a PLAYER_AJ_KICK_LOW_Z (56), la altura a la que aprieta B. Los tres saltos seguidos eran los saltos del detector de atasco (uno cada 24 cuadros hasta el teletransporte a los 120).
- cpu_ally.c: en STATE_JUMPING la CPU mantiene C mientras jumpT < PLAYER_AJ_RISE_F (y no haya empezado la patada): salto completo (~80 px), que ademas sirve para subir escalones. Con el salto completo la patada (B a los 56 px de altura) ahora si llega.
- El salto del atasco, si hay objetivo, termina en patada hacia el (s_airKick).
- Verificado: gcc -fsyntax-only (cpu_ally.c). NO compilado con m68k ni probado en consola. Queda por ver por que se atasca (los tres saltos en el lugar indican que quiso moverse sin avanzar): si sigue pasando, hace falta saber contra que objetivo/enemigo.


### 236 (03/12) The Sewers: tema propio de Mega Mode ("10 - The Sewers (Scene 2-2) (Mega Mode)")
Pedido de Gustavo: el tema nuevo del musico suena solo en el Sewer y solo en Mega Mode (Arcade Mode sigue con "10 - The Sewers").
- res/music/30 - The Sewers (Mega Mode).vgm (copia de res/music/nuevas/..., 59 KB, VGM 1.60 YM2612+SN76489 con el mismo flujo DAC que el resto: va por la misma tuberia). Numero 30 = BGM30 del SOUND TEST (los vgm estan en .gitignore: no entra al repo).
- tools/music_pack.txt: music_level3_mega|music/30 - The Sewers (Mega Mode).vgm (pista 30, al final: no cambia el indice de ninguna otra); regenerados res/audio.res (bloque MUSIC_PACK) y res/music_ids.h con tools/gen_music_pack.py (31 pistas).
- stage_level.h/.c: StageLevel.musicMega (opcional) y levelMusic(): si el nivel lo tiene y gameMode == GAME_MODE_MEGA se usa ese tema, tanto al arrancar como en stageResumeMusic (despues de cutscenes/jefe). Los demas niveles no lo definen: igual que antes.
- level3_1.c: .musicMega = music_level3_mega. scenes.c: SOUND TEST suma BGM30.
- Revision pedida por el musico ("no se escuchan los arreglos nuevos"): comparados byte a byte los 28 temas de res/music/nuevas contra res/music: son IDENTICOS a los del paquete (ninguno quedo sin pasar). Lo que no hay en nuevas: "Fight!" (el tema de jefe, music_boss; su numeracion salta del 05 al 07), ni arreglos nuevos de Parking Garage/Factory ni de Highway: los de nuevas son los mismos archivos que ya suenan. Hay que pedirle esos archivos nuevos.
- Verificado: gcc -fsyntax-only (stage_level.c, level3_1.c, scenes.c). NO compilado con m68k ni convertido con rescomp/xgm2tool: el pack se reconstruye al compilar (ROM sube por las muestras PCM nuevas que no compartan con las demas). A mirar: tamano de ROM y que suene en el Sewer en Mega Mode y no en Arcade.


### 237 (03/12) Tema de jefes ("06 - Fight!") reemplazado por el arreglo nuevo del musico
El musico mando "06 - Fight! (Boss Fight).vgm" (carpeta res/music/nuevas, bajada completa de nuevo). Recomparados los 29 temas de nuevas contra res/music por contenido: el unico distinto a lo que ya sonaba es este (62.643 bytes contra 44.400; mismas muestras totales y mismo loop, VGM 1.60 YM2612+SN76489, pero con mas flujo de PCM: 211 comandos DAC contra 48). Parking Garage - The Factory (14), Highway Blockade (15) y Highway Chaser (16) siguen IDENTICOS a los del juego: de esos no hay arreglos nuevos en la carpeta.
- res/music/06 - Fight!.vgm = el nuevo (md5 igual al de nuevas). El anterior queda en res/music/_sin_usar/06 - Fight! (anterior).vgm. Sin cambios de codigo ni de music_pack.txt: music_boss ya apuntaba a ese nombre. Suena en todas las peleas de jefe que usan music_boss (Bebop/Rocksteady 2-1/4-1/7-1, Baxter, Tora, Shogun, Traag...); Krang y Shredder siguen con los suyos.
- Los VGM estan en .gitignore: este asiento y el DEVLOG son el unico rastro.
- NO compilado ni convertido con rescomp. A mirar: ROM (mas PCM propio) y volumen: music_boss se toca a 80 (VOL_MUSIC_BOSS) y el tema nuevo lleva mucha mas bateria PCM; si satura o tapa los efectos, bajar ese volumen.


### 238 (03/12) Co-op CPU: menos agresiva y sin rafagas de patadas voladoras
Reporte de Gustavo: tira tres patadas voladoras seguidas y busca al enemigo con demasiada agresividad.
Causas probables: (1) el enfriamiento del salto (150) bajaba 4 por DECISION y las decisiones solo corren en el suelo, asi que en el aire no descontaba y el tiempo real era otro; (2) el salto del detector de atasco terminaba en patada y se repetia cada 24 cuadros; (3) iba por cualquier enemigo de la pantalla.
- Relojes por CUADRO (tambien en el aire): enfriamiento del salto de ataque 300 cuadros (5 s), y solo 1 de cada 8 decisiones salta cuando se dan las condiciones (alineada, 58..110 px).
- El salto del atasco es solo para destrabarse (sin patada), con 50 cuadros de espera entre uno y otro (comparte el reloj con el de ataque).
- Correa: solo va por enemigos a menos de 120 px del P1 o que ya le caen encima (a menos de 50 px de ella); el resto lo ignora y sigue al P1. Vale para soldiers y para los registrados (jefes, Mousers...). Con el P1 fuera de juego no hay correa.
- Reaccion: al ver un enemigo nuevo se queda quieta 30 cuadros antes de moverse.
- Ritmo de golpes: combos de 3 B y descansa 45 cuadros (antes B sin parar).
- Ajustes en cpu_ally.c (JUMP_CD, JUMP_CHANCE, ENGAGE_LEAD_R, ENGAGE_NEAR_R, REACT_FRAMES, COMBO_HITS, COMBO_REST).
- Verificado: gcc -fsyntax-only (cpu_ally.c) sin errores ni warnings. NO compilado con m68k ni probado en consola. Valores estimados: si queda floja o pasiva, subir ENGAGE_LEAD_R / bajar REACT_FRAMES y COMBO_REST.


### 239 (03/12) Co-op CPU: la rafaga de tres patadas voladoras era el C del despegue que quedaba "apretado" al aterrizar
Reporte de Gustavo: seguia dando tres saltos con patada seguidos cada cierto tiempo (aun con el enfriamiento de 5 s: o sea que no eran decisiones nuevas).
Causa: la IA guarda la entrada decidida (s_joy, con C + direccion para el salto) y la mantiene entre decisiones, pero think() solo corre con la tortuga en el suelo; en el aire no se actualiza. Al aterrizar, hasta la proxima decision (0..3 cuadros) cpuAllyJoy devolvia el s_joy viejo con C: salto nuevo; y como s_airKick seguia prendido, tambien con patada. Ese aterrizaje volvia a dejar el s_joy viejo: cadena hasta que una decision (1 de cada 4 cuadros) caia justo en el suelo.
- cpu_ally.c: en STATE_JUMPING s_joy se reduce a las direcciones (sin C ni B) y s_tick = 0, asi la primera decision corre en el primer cuadro de suelo y no hay entrada vieja.
- Verificado: gcc -fsyntax-only (cpu_ally.c). NO compilado con m68k ni probado en consola.


### 240 (03/12) Se repone 230: sin voltereta de pared al caer de un escalon (Gustavo no pudo reproducirla en el arcade)
Gustavo fue a comprobar en el arcade la caida con giro apretando arriba (que la tortuga quede girando) y no pudo reproducirla, asi que se vuelve a la version de 230 (antes de la reversion de 231).
- res/player.h/.c: otra vez el campo ledgeFall: playerFallTo lo pone en 1 (caida de un escalon), los dos arranques de salto y el reset lo ponen en 0, y el enganche de la voltereta de pared exige !ledgeFall. La voltereta con saltos hechos con C queda igual. Es el contrario exacto de 192bd16 (git apply -R de ese parche sobre res/player.c y res/player.h; DEVLOG sin tocar).
- Verificado: gcc -fsyntax-only (player.c). NO compilado con m68k ni probado en consola.


### 241 (04/12) Final de The Sewer: Rey Rata nuevo (74x90) y chillidos que aceleran hasta ser constantes
Pedido de Gustavo: cambio res/images/lvl_3_sewer/ratking.png por uno un poco mas grande y quiere que el SFX de las ratas se vaya repitiendo cada vez mas rapido hasta quedar constante antes de que termine la escena.
- Sprite: el arte ahora es 74x90 (antes 55x90), misma paleta de 15 colores + transparente (PAL3). tools/gen_sewer_ratking.py ya no tiene el lienzo fijo: redondea a multiplo de 8 (80x96, pies abajo, 6 columnas vacias a la derecha) y regenera ratking_pad.png. res/level3_1_far.res: sewer_ratking 7x12 -> 10x12 tiles (84 -> 120 tiles de VRAM; sprVramFits ya se consulta antes de pedirlo, si no entra la escena sigue solo con ratas). level3_1.c: XR_KING_W 56 -> 80 y XR_KING_STOP 12 -> 6 (el arte queda a ~12 px del borde derecho como antes).
- Chillidos (xrUpdate): antes cada 30..70 cuadros y solo mientras hubiera una rata en pantalla. Ahora el intervalo baja linealmente de 80 cuadros (xrT=0) a 10 (xrT=XR_SQ_CONST_T=380) con +/-3 de azar, y de ahi queda fijo en 10: el chillido (little_mouse.wav) dura ~9 cuadros, asi que suena encadenado. Ya no depende de que haya ratas a la vista: sigue hasta el corte (el rey entra ~240..326 y se queda 180 cuadros, la escena corta ~500: ~2 s de sonido continuo). Canal ocupado: reintenta a los 2 cuadros. Constantes XR_SQ_START/END/CONST_T/JIT al lado de las otras XR_*.
- Ojo: las ratas dejan de salir en el cuadro 300 (XR_RATS_T) y las ultimas se van ~410; el sonido constante de 380 al corte coincide con el rey solo en pantalla. Si se quiere que sigan cruzando ratas hasta el final, subir XR_RATS_T.
- Verificado: python3 tools/gen_sewer_ratking.py (80x96, 15 colores) y gcc -fsyntax-only de level3_1.c (sin errores; 7 warnings previos). NO compilado con m68k, NO rescomp, NO probado en consola: mirar que el rey entre sin cortarse, que no falte VRAM (ratas + rey) y que el crescendo se oiga bien.


### 242 (04/12) Co-op CPU: agresividad como en la primera version
Pedido de Gustavo: dejar la agresividad de la IA coop como estaba cuando se implemento.
- Se deshacen los frenos agregados en 238, solo cambiando constantes de cpu_ally.c (la logica queda): ENGAGE_LEAD_R 120 -> 30000 (sin correa al P1: va por cualquier enemigo en pantalla), REACT_FRAMES 30 -> 0 (sin pausa al ver uno nuevo), COMBO_REST 45 -> 0 (B sin descanso entre combos), STUCK_JUMP_CD 50 -> 24 (el salto de destrabe se repite cada 24 cuadros), JUMP_CD 300 -> 150 y JUMP_CHANCE 8 -> 3 (la patada voladora vuelve a los valores de 234: 1 de cada 3 decisiones, cada ~2,5 s).
- Se CONSERVAN las correcciones de bugs: relojes por cuadro tambien en el aire (238) y sin entrada vieja al aterrizar (239, la rafaga de 3 patadas era un bug, no agresividad), mantener C en la subida (235) y la patada voladora/objetivos de 234.
- Para volver a frenarla: subir/bajar esas mismas constantes (valores de 238 entre parentesis en los comentarios de cada #define).
- Verificado: gcc -fsyntax-only -Wall -Wextra (cpu_ally.c) sin errores ni warnings. NO compilado con m68k ni probado en consola.


### 243 (04/12) Version 0.7.5
- GAME_VERSION (src/scenes.c) 0.7.3 -> 0.7.5, pedido de Gustavo (se salta la 0.7.4). Incluye desde la 0.7.3: foot purple con animaciones nuevas y cinta de la fabrica (214-216), RUN en las opciones y creditos con escena de agradecimientos (217-219), saltos del escalon de los foot soldiers (220-221), Shredder con comportamiento del arcade (222-224), ratas y Rey Rata nuevo con chillidos que aceleran en el final de The Sewer (225, 241), Mousers que no se retiran (226), carteles de Central Park (227), Bebop/Rocksteady y sus soldiers (228-229), sin voltereta de pared al caer de un escalon (240), escalon del Sewer durante la pelea con Baxter (232), CO-OP CPU (233-235, 238-239, 242) y la musica nueva (236-237). Cambio de una constante, no se compilo aparte (el texto solo se dibuja en el menu).


### 244 (04/12) Se saca el tema viejo de la intro ("01 - Opening Demo") de la ROM
Pedido de Gustavo: el viejo tema de intro seguia dentro del soundtrack (venia en la carpeta de vgm del musico); sacarlo para ganar espacio.
- Ya no se usaba para jugar: la intro y la cinematica antes del 1-1 cantan con intro_title_pcm (INTRO_TITLE_PCM 1). Solo quedaba en el paquete XGM2 y en el SOUND TEST.
- tools/music_pack.txt: sale music_intro_arcade (era la pista 8); gen_music_pack.py regenero res/audio.res (el paquete pasa de 31 a 30 pistas) y res/music_ids.h (MUSIC_PACK_COUNT 30; las pistas siguientes bajan un indice, nadie usa los indices a mano: todo va por music_<nombre>). El vgm se movio a res/music/_sin_usar (los *.vgm estan en .gitignore, no es parte del commit).
- scenes.c: sale de soundTracks[]; para que BGM mantenga el numero del archivo (los tester citan BGM16, etc.) optDrawSound suma 1 desde la 2da pista: el sound test salta de BGM00 a BGM02 y el resto conserva su numero (ahora llega a BGM30 con 30 pistas). Comentarios actualizados.
- Queda sin definir music_intro_arcade: solo lo nombran las ramas #else de intro_arcade.c y cinematic_fire.c (INTRO_TITLE_PCM 0, apagadas). Para volver al vgm hay que reponer la linea en music_pack.txt (instrucciones en ese archivo).
- Ahorro: sin medir (no hay build aca); el vgm pesa 13 KB y rescomp comparte las muestras PCM iguales entre temas, asi que el ahorro real es chico. Mirar el tamano de la ROM al compilar.
- Verificado: gcc -fsyntax-only de scenes.c sin errores. NO compilado con m68k, NO rescomp, NO probado en consola: mirar el SOUND TEST (BGM00 -> BGM02, y que cada numero siga siendo su tema) y que la intro y la cinematica del 1-1 sigan cantando.


### 245 (04/12) Con 2 jugadores, hasta 3 foot soldiers vivos a la vez (antes 2 en el 2-1, el Sewer y el Technodrome)
Pedido de Gustavo: en el modo 2 jugadores subir el maximo de foot soldiers en camara a la vez a 3.
- Los niveles de stage_level ya tenian 2P en 3 o 4 (3-2/4-1 garage 4, 5-1 3, 6-1 3, 7-1 4, dojo 4, nieve 3). Los que estaban por debajo: level2_1.c (LVL21_MAX_ALIVE_2P 2 -> 3), level8_1.c (Technodrome, L8_MAX_ALIVE_2P 2 -> 3) y el Sewer (level3_1.c no declaraba maxAlive2P y usaba el STAGE_MAX_ALIVE_2P = 2 de stage_level.c: ahora .maxAlive2P = 3).
- Con 3-4 jugadores NO sube (sigue en 2: modo liviano, el limite ahi es el parpadeo por linea): en level2_1.c y level8_1.c nuevas LVL21_MAX_ALIVE_4P / L8_MAX_ALIVE_4P = 2 (maxAlive = nPl > 2 ? 4P : dos ? 2P : 1P); en el Sewer se dejo el default de maxAlive4P. NO toque STAGE_MAX_ALIVE_2P porque tambien es el tope por defecto de 3-4 jugadores de todos los niveles de stage_level.
- Tambien vale para el CO-OP CPU (cuenta como 2 jugadores).
- Ojo: el 2-1 bajo de 3 a 2 el 17/11 por ralentizacion con 2 jugadores (CPU/DMA, no VRAM; la VRAM alcanzaba: pico estimado ~490 de 572). Despues se recorto trabajo de CPU (85) y se midio mejor, pero no se probo con 3 vivos y 2 tortugas: mirar el 2-1 con 2 jugadores en las peleas grandes (ralentizacion, parpadeo de sprites). Si vuelve, la perilla es LVL21_MAX_ALIVE_2P.
- Verificado: gcc -fsyntax-only (level2_1.c, level8_1.c, level3_1.c) sin errores. NO compilado con m68k ni probado en consola.


### 246 (04/12) Fabrica (7-1): maximo 3 foot soldiers vivos con 2 jugadores
Pedido de Gustavo: con 4 vivos y 2 jugadores la fabrica tiene algo de ralentizacion.
- level7_1.c: .maxAlive2P 4 -> 3 (con 1 jugador sigue en 4; con 3-4 el default del modo liviano). Cambio de una constante en un campo de StageLevel; no compilado aparte. Si sigue lenta con 2 jugadores, el cuello no es la cantidad de foots (mirar lasers/tubos/cinta de la fabrica o bajar a 2).


### 247 (04/12) Opciones: el modo de color "IDW" pasa a llamarse "COMIC"
Pedido de Gustavo. scenes.c: el valor de COLOR MODE se dibuja como "COMIC" (antes "IDW"; entra de sobra en OPT_VALUE_W = 11) y se actualizaron los comentarios. Los identificadores internos (COLOR_MODE_IDW, IDW_RED_LIGHT en player.c/.h) NO se renombraron: son solo nombres de codigo y no cambian nada de lo que se ve. Solo cambio de texto, no compilado aparte.


### 248 (04/12) The Sewer: pelea con SLASH entre Baxter y la escena final
Pedido de Gustavo (con el video de la pelea de SNES como referencia de patrones, no copia): al caer Baxter entra una sombra nadando por el agua desde la derecha, va emergiendo, sale con un salto y cae en el centro de la plataforma. Es Slash (hoja `res/sprites/players/slash_new_13x13.png`, ya modificada: fila 0 emerge, 1 idle, 2 espada, 3 brazo, 4 bola, 5 caminar, 6 bloqueo, 7 golpeado). Pelea solo en la plataforma; si una tortuga se queda en el agua tira granadas que no se esquivan. Despues sigue la escena final de siempre.
- **src/slash_boss.c/.h (nuevos)**, modulo con el mismo esquema que mouser_boss.c (un solo jefe, estado en un static). El nivel solo hace slInit / slSpawn / slUpdate / slIsGone / slRelease. Sprite `slash_boss` en PAL3 (la de Baxter, libre), 104x104, ~75 tiles el cuadro mas grande; granada `slash_grenade` 16x16 de 4 cuadros.
- **Entrada:** SWIM (silueta oscura por PAL3, cuadros 0..3 de la fila 0 segun avanza, a mitad de camino recupera el color) -> EMERGE (14 cuadros) -> LEAP_IN (salto en bola del carril 204 del agua al carril medio de la plataforma, 46 cuadros) -> pelea. La musica del jefe (music_boss) se reinicia al entrar (Baxter la corto al morir).
- **Plataforma:** Slash se mueve entre X 972 y 1128 (la plataforma del 3-1 termina en una diagonal: el tope de caminata sube a 192 desde x 1184) y carriles 104..160 (respeta swWalkTop). Nunca baja al agua. Con el jefe, el escalon sigue (ledgeInBoss); stageLedgeOff recien en la escena final.
- **Ataques:** espada (fila 2: cuadro 0 aviso 18 cuadros, tajo con avance, derriba, 2 barras, alcance 76), brazo (fila 3: rapido y corto, 1 barra), bola rodante (fila 4: se alinea con el carril y cruza la plataforma a 5 px/cuadro; 2 barras y vuela; se esquiva saltando), bola desde arriba (sube fuera de pantalla, su sombra sigue a la tortuga y se clava; onda de choque que derriba a los del piso; queda tirado 22 cuadros, se lo puede golpear). Caminar: 4 cuadros de 10 tics y avanza 3 de cada 5 cuadros (~0,6 px/cuadro) para que no se vea rapido.
- **Bloqueo:** al recibir un golpe, 45% de cubrirse (fila 6, 26 cuadros, sin dano; despues contraataca con el brazo si hay alguien cerca); enfriamiento de 130 cuadros. **Golpeado:** fila 7, 16 cuadros. **Dos golpes seguidos dentro de 80 cuadros:** huye rodando hacia el otro lado (no se lo puede trabar).
- **Granadas:** si hay una tortuga en el agua (pies >= 190) levanta el brazo con la granada en la mano (frame 0 de la fila 3 + sprite de la granada) y la tira en el cuadro 1 de esa fila. Vuela 44 cuadros en arco y SIGUE a la tortuga mientras siga en el agua (la posicion de impacto se recalcula cada cuadro), asi que no se esquiva caminando ni saltando; la explosion (3 `sewer_explosao` escalonadas, PAL2) derriba a todas las tortugas del agua en 30 px (playerHitBarsKnockdownAir, 2 barras). La unica salida es subir a la plataforma (si se va a mitad de vuelo, la granada cae sin dano). Una granada cada ~110 cuadros (diffCooldown).
- **Vida:** SL_HP 40 (diffBossHp/diffBossTrack como los otros jefes), parpadeo quemado con poca vida (boss_flash). CPU co-op: cpuAllyTarget cuando se lo puede golpear. Sin barra de vida en pantalla (como el resto).
- **Muerte:** queda golpeado y parpadeando 72 cuadros, salta al agua hecho bola, y se hunde (la entrada al reves, a silueta). Musica cortada con bossMusicDeath. +5 puntos al que da el ultimo golpe.
- **level3_1.c:** fases del jefe slPhase (0 Baxter, 1 espera de VRAM, 2 Slash, 3 escena final). bossDying31: Baxter muriendo / Slash muriendo / escena final (con Slash peleando los continues SI se evaluan). Si no hay VRAM despues de 240 cuadros se salta la pelea (no cuelga el nivel). bossRelease31 libera a Slash.
- **Recursos:** res/level3_1_far.res + .h (slash_boss, slash_grenade). `tools/gen_slash_boss.py` genera `res/images/lvl_3_sewer/slash_grenade.png`: si existe `res/images/lvl_3_sewer/granade.png` (<= 16x16) lo cuantiza a la paleta de Slash y arma 4 cuadros girando; si no, dibuja una granada PLACEHOLDER (piña verde). **granade.png NO estaba en el proyecto: la granada actual es el placeholder.** Para usar la de Gustavo: copiar granade.png a esa carpeta y correr `python tools/gen_slash_boss.py`.
- Verificado: rescomp de level3_1_far.res OK (8 filas, 4/3/3/3/4/4/1/1 cuadros, como se esperaba); slash_boss.c y level3_1.c compilan con m68k-linux-gnu-gcc -O2 sin errores ni warnings nuevos (objeto de ~25 KB sin enlazar). NO se enlazo la ROM entera, NO se probo en consola/emulador: todos los tiempos y distancias (HP 40, alcances, 110 cuadros entre granadas, 45% de bloqueo, centro de la plataforma, altura del salto de entrada) son estimados del video y hay que ajustarlos jugando. Sin medir: VRAM real con 4 jugadores (slVramFits pide el cuadro mas grande + 96 tiles).


### 249 (04/12) Slash: temblor de camara al caer en picada y el sonido de golpe de Rocksteady
Pedido de Gustavo sobre la pelea de Slash (248).
- slash_boss.c: al clavarse la bola que cae desde arriba (SL_DIVE_DOWN, z <= 0) suma `stageShakeAmp(18, 4)` (18 cuadros, 4 px; el stageShake normal es de 3 px) junto con la explosion y la onda de choque que ya tenia.
- Al recibir un golpe (dano real, no el bloqueo) suena `boss_hit` ("Ow", el mismo de Bebop/Rocksteady) en vez de baxter_hit_sfx. El bloqueo sigue con mouser_hit_sfx.
- Verificado: slash_boss.c compila con m68k-linux-gnu-gcc -O2 sin errores ni warnings. NO enlazado ni probado en consola: la amplitud y duracion del temblor son a ojo (SL_DIVE_SHAKE_T / SL_DIVE_SHAKE_AMP).


### 250 (04/12) Sewer, escena final: con el Rey Rata en pantalla siguen saliendo ratitas
Pedido de Gustavo: cuando sale el Ratking que sigan saliendo ratitas corriendo.
- level3_1.c, xrUpdate: las ratas nuevas dejaban de salir a los XR_RATS_T (300) cuadros, antes de que el rey terminara de entrar (entra desde el 240 y llega a ~326) y mientras se queda flotando (180 cuadros mas). Ahora, si el rey esta cargado (xrKing), siguen saliendo hasta que corta la escena; el limite de 300 queda solo para el caso sin rey (no entro en VRAM), donde la escena termina cuando se fue la ultima rata.
- Mismo ritmo de aparicion (XR_SPAWN_MIN/RAND) y mismo tope de 8 ratas en pantalla (XR_RAT_N); el chillido ya seguia sonando todo el tiempo.
- Verificado: level3_1.c compila con m68k-linux-gnu-gcc -O2 sin errores ni warnings nuevos. NO enlazado ni probado en consola.


### 251 (04/12) Caida de escalon: sin giro ni rebotes con ARRIBA apretado; sombra simple (negra, dithering total) de Slash
Pedido de Gustavo: al bajar del escalon apretando ARRIBA la tortuga queda girando en el lugar; ni siquiera deberia mostrar la animacion de girar en esa caida, solo el frame de aterrizar. Y la sombra de Slash al salir de pantalla se ve doble: tiene que ser simple, en lo posible negra y con dithering total.
- **Causa del giro en el lugar (stage_level.c, ledgePlayer):** en el aire el carril se devuelve a ledgeBot cada cuadro (12/11), pero en el cuadro del ATERRIZAJE el movimiento de ARRIBA ya sube el carril unos px antes de que se detecte el piso; ledgePlayer lo veia dentro de la banda y llamaba otra vez a playerFallTo (nuevo saltito + caida) y asi en bucle mientras se mantuviera ARRIBA. Ahora, si venia cayendo (`*fall`), al aterrizar en la banda se lo deja en ledgeBot (`p->y = lb`) sin otra caida. Lo mismo en level2_1.c (aterrizaje contra los portones con plFall: queda en la calle en vez de otro playerFallTo).
- **Solo el frame de aterrizar (res/player.c, playerFallTo):** una caida de escalon ahora pone `dropHold = 1` (el congelado del ultimo frame de ANIM_JUMP que ya usaba la entrada cayendo, playerDropInHold) y fija ese frame, en vez de recorrer las poses de la vuelta. Se apaga solo al aterrizar o al arrancar un salto. Vale para todos los niveles con escalon (Sewer, 2-1, fabrica); la caida por la alcantarilla y los saltos normales no cambian.
- **Sombra de Slash (slash_boss.c):** antes eran 2 ovalos grises de jump_shadow (PAL1) y se veian como una sombra doble. Ahora UNA elipse negra (indice 1 de la paleta de Slash, PAL3) con dithering total (tablero de ajedrez), 4 tamanos que se achican con la altura (sprite `slash_shadow`, 4 cuadros de 64x16, 16 tiles el mayor). tools/gen_slash_boss.py la genera (res/images/lvl_3_sewer/slash_shadow.png); res/level3_1_far.res/.h con el SPRITE.
- Verificado: rescomp de level3_1_far.res OK; gcc -fsyntax-only de slash_boss.c, player.c, stage_level.c y level2_1.c sin errores (solo warnings que ya estaban). NO enlazado, NO probado en consola: probar bajar del escalon del Sewer (y de la cornisa del 2-1) con ARRIBA apretado todo el tiempo, y la sombra de la bola de Slash.
