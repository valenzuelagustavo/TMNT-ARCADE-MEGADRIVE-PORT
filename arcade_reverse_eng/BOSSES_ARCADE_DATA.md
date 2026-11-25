# Jefes del arcade: datos exactos para el port de Mega Drive

Fuente: la decompilacion en C `tmnt-port-1.0.5` (`src/objects/rock_soldiers.c`, `krang.c`, `helpers.c`,
`src/engine/sprites.c`, `symbols.txt`), que su autor verifica cuadro a cuadro contra MAME, mas los datos que ese codigo
lee de `tmnt.zip` (World 4 Players). Las tablas y animaciones de este documento las extrae
`tools/extract_boss_data.py` directamente de la ROM (programa 68000, 0x000000-0x05FFFF).
No se corrio MAME para confirmarlas una por una: lo que sigue es lectura de codigo + ROM.

Convenciones del arcade que hay que tener presentes:

- Todo corre un tick por cuadro de video (60 Hz). Los `frame_time`, `timer`, `move_time` son cuadros.
- Posiciones y velocidades son punto fijo de 8 bits: `256 = 1 px`. Alturas: `height >> 8` en px.
- `flags & 2` = "se le puede pegar". Un ataque de tortuga solo pega si ese bit esta en 1 y, al pegar, lo pone en 0
  (`check_attacks`, `engine/sprites.c`). El jefe revisa los golpes cada 2 cuadros (`frame_count & 1`).
- Cada golpe recibido le saca EXACTAMENTE 1 a `hits_left`, sea patada, voladora o especial. El dano de la tortuga no
  entra en la cuenta. Un especial o una patada voladora son un golpe mas, y nada mas.

## 1. Cuantos golpes aguanta cada jefe

| Jefe | Rutina del arcade | `health_bars` (ROM) | + por jugador en juego | Golpes totales con 1 / 2 / 4 jugadores |
|---|---|---|---|---|
| Granitor (obra, kind 0x1E) | `rock_soldier_site_*` | 0x28 = 40 | +2 | 42 / 44 / 48 |
| Traag (Technodrome, kind 0x1D) | `rock_soldier_technodrome_*` | 0x28 = 40 | +1 | 41 / 42 / 44 |
| Krang (androide) | `krang_*` | 0x34 = 52 | +2 | 54 / 56 / 60 |

No hay escalado por dificultad en estas rutinas: solo por cantidad de jugadores.
Efectos segun `hits_left`: `< 0x14 (20)` el jefe parpadea con color de "debil"; `< 0x0A (10)` parpadea mas rapido;
Granitor/Traag: mascara de parpadeo 0x1C (>=0x1C sin parpadeo), 8 (<20), 1 (<10); Krang: 0x3C (<30), 8 (<20), 1 (<10).
Al ultimo golpe (`hits_left == 1` antes de restar) entra la derrota.

## 2. Ventana en la que NO se le puede pegar tras un golpe (lo que reporta la comunidad)

Granitor y Traag (`rock_soldier_struck` -> `rock_soldier_recover` -> `rock_soldier_weak_flash`):

1. Se le pega: `flags &= ~2`, rutina 4 (struck).
2. `struck`: `hits_left--`, `blows = 0`, `timer = 0x1C (28)`, anim de golpe, sonido 0x82, rutina 5 (recover).
3. `recover`: espera 28 cuadros (no hace nada mas). Al terminar: `hit_delay = 8` y elige la proxima movida
   (`next_move(6)`), o sea se mueve/ataca ya.
4. `hit_delay` baja 1 por cuadro en `weak_flash`, que corre dentro de think/walk/stand/fire/finish_attack. Al llegar a
   0 vuelve `flags |= 2`.

Protegido = 28 + 8 = **36 cuadros** (0,6 s). Los ultimos 8 el jefe ya esta caminando o atacando.

Krang (`krang_struck` -> `krang_recoil` -> `krang_count_down`):

1. Se le pega: `flags &= ~2`, anim 8 (8 frames de 4 ticks = 32 cuadros).
2. `recoil` espera a que termine esa animacion (`frame_time == 0`): 32 cuadros. Luego `hit_delay = 12` y elige movida.
3. `hit_delay` baja en `krang_count_down` (corre en walk/melee/lasers). Al llegar a 0 vuelve `flags |= 2`.

Protegido = 32 + 12 = **44 cuadros**.

Otras situaciones en que no se le puede pegar (bit 2 en 0):

| Jefe | Cuando | Vuelve a ser golpeable |
|---|---|---|
| Granitor | Al empezar el salto (`rock_soldier_site_jump_start`) | `move_time = 0x28 = 40` baja 1 por cuadro, primero en el aire (~16 cuadros) y despues ya aterrizado (con temblor de pantalla); al llegar a 0 vuelve `flags \|= 2`: ~40 cuadros sin poder pegarle |
| Krang | Al disparar los 5 rayos (`krang_lasers_fire`) | Cuando el ultimo rayo salio (`krang_lasers_waiting == 0`), `timer = 0x14 = 20`, `flags \|= 2` |
| Krang | Mientras el puño esta volando (`krang_punch_throw`) | Cuando el puño sale de pantalla (`krang_fist_flying == 0`) |
| Cualquiera | Derrota | nunca (`flags &= ~6`) |

IMPORTANTE: en el culatazo y en el lanzallamas/misil el bit 2 NO se baja. Granitor y Traag se pueden interrumpir con un
golpe en cualquier cuadro de su culatazo, de su rafaga o del misil: el golpe los manda a `struck` y el ataque se corta.
No existe en el arcade un "culatazo sin interrupcion" ni un contador de golpes seguidos (rachas): esas son reglas del
port de MD.

## 3. Decision de movimiento

### 3.1 Cercania (culatazo) — Granitor y Traag

`rock_soldier_find_close_turtle` (cada cuadro, antes de cada movida): una tortuga viva y en juego, con `|dy| < 0x0C (12)`
y `|dx| < 0x3C (60)` (pantalla). Con tortuga cerca, cada cuadro se tira un dado `random_below(0x40)` y ataca si
`dado < chance`. La tortuga mas cerca fija hacia donde mira.

`chance` (de 64) = `reaches[ blows*2 + enfrenta + turtles_in_play*4 ]` para Granitor;
`reaches[ blows + turtles_in_play*4 ]` para Traag (`reaches_2` cuando `hits_left < 20`).
`blows` sube 1 por culatazo (tope 3) y vuelve a 0 con CADA golpe recibido (`struck`).
`enfrenta` = 1 si el jefe ya mira hacia la tortuga cercana, 0 si la tiene a la espalda.

Granitor, `rock_soldier_site_attack_reaches` (0x01175A), 40 bytes en bruto, indice = `blows*2 + enfrenta + turtles_in_play*4`:

```
idx  0..7   : 32 16 32 16 32 16 32 16
idx  8..15  : 36 16 24 12  8  8  8  8
idx 16..23  : 48 24 40 20 24 16  8  8
idx 24..31  : 52 28 48 20 40 16 32 12
idx 32..39  : 56 32 52 24 48 24 40 16
```
Con `turtles_in_play = 1..4` el desplazamiento es 4, 8, 12, 16 y `blows*2 + enfrenta` (0..7) se suma encima, asi que las
"filas" por cantidad de tortugas se solapan: es exactamente lo que hace la ROM, no un error de lectura.
Ejemplo, 1 tortuga, 0 golpes y de espaldas a ella: `idx 4 = 32` -> 32/64 = 50% por cuadro; mirandola: `idx 5 = 16` -> 25%.

Traag, `rock_soldier_technodrome_reaches` (0x012338) y `reaches_2` (0x01234C, con `hits_left < 20`); indice = `blows + turtles*4`:

```
reaches   : 0 0 0 0 | 16 16  8  8 | 30 30 16  8 | 40 40 32 16 | 48 48 32 16
reaches_2 : 0 0 0 0 | 36 24 16  8 | 48 40 32  8 | 52 48 44 16 | 56 52 48 16
```

Animaciones de culatazo que elige (`moves[turtles*4 + blows]`, valores = indice de animacion):

```
Granitor: 5 5 5 5 | 5 9 9 10 | 5 5 9 10 | 5 5 9 10 | 5 5 5 10     (5 = culatazo corto, 9/10 = largos)
Traag   : 5 5 5 5 | 11 8 9 10 | 11 5 9 10 | 5 5 8 10 | 5 5 5 10
```

### 3.2 Siguiente movida (probabilidad por 16, segun la movida anterior)

`move_chances[last_move*4 + k]`; se tira `0..15` y se recorre k = 3,2,1,0 restando cada chance hasta que el dado queda
menor. Columnas k = 0 caminar-hacia, 1 seguir-caminando, 2 parado, 3 (Granitor: salto / Traag: burla). Se muestran como
`[k0,k1,k2,k3]` para last_move = 0 (entrada), 1 (camino), 2 (siguio), 3 (parado), 4 (salto/burla), 5 (tras ataque), 6 (tras golpe):

```
Granitor (0x011C42): [10,0,6,0] [4,10,4,0] [6,6,4,0] [8,0,3,5] [10,0,6,0] [12,0,4,0] [10,0,6,0]
Traag    (0x012486): [ 0,0,16,0] [4,10,4,0] [6,6,4,0] [8,0,3,5] [10,0,6,0] [12,0,4,0] [10,0,6,0]
Krang    (0x00E4FE): [16,0,0,0] [5,11,0,0] [6,4,6,0] [8,0,3,5] [12,0,0,4] [14,0,0,2] [16,0,0,0] [16,0,0,0]
   Krang k = 0 caminar, 1 seguir, 2 correr (charge), 3 pose
```

Duraciones (`move_times`, indice al azar 0..7 para caminar/seguir, 0..3 para parado) — iguales en los tres:

```
caminar/seguir: 24 32 40 48 56 64 96 128 cuadros
Granitor/Traag parado: los 4 primeros: 24 32 40 48 (dado 0..3)
Granitor, rafaga (site_waits): dura 32, 48, 64 u 80 cuadros (dado 0..3), con una llama cada 4 cuadros
   (timer & 3 == 0); se corta antes si una llama dio a una tortuga (shot_hit) pasados los primeros 32 cuadros.
   Al terminar queda 16 cuadros con el arma abajo (anim 4) y recien ahi elige movida.
```

### 3.3 Distancias de decision

| Jefe | Cerca (culatazo / patada) | "Adelante" (rafaga o misil / lasers o puño) |
|---|---|---|
| Granitor | `|dy|<12`, `|dx|<60` | `|dy|<11`, solo hacia donde mira, `dx` 0..139 (`<0x8C`) -> rafaga |
| Traag | `|dy|<12`, `|dx|<60` | `|dy|<11`, `dx >= 70` (0x46), hacia donde mira -> misil (4 de 16 al terminar una movida, un misil a la vez) |
| Krang | `|dy|<11`, `|dx|<58` (0x3A) -> 9/16 ataca de cerca, 7/16 sigue caminando | `|dy|<11`, `dx >= 62` (0x3E), mirando hacia ella -> dado 0..7: 0,3,6 lasers medios; 1,4,7 lasers lejos; 2,5 puño |

Krang de cerca (9/16): 50% patada (anim 4), 50% lasers empinados (anim 5, o 15 si `hits_left < 30`). La pose no sale por
esta via (el codigo la tiene pero el dado 0..1 nunca llega a ella); sale por la tabla de movidas (k = 3).

### 3.4 Velocidades

Se recalcula la direccion (16 direcciones) cada 16 cuadros (`frame_count & 0xF == 0`) y solo se mueve en cuadros
pares (caminar: `phase & 1 == 0`) o con `(frame_count & 2) == 0` al "seguir". En promedio, mitad de los cuadros.

| Movimiento | x max por paso | y max por paso | Promedio por cuadro |
|---|---|---|---|
| Granitor caminar (`site_speeds`) | 512 = 2 px | 512 = 2 px | 1 px/cuadro |
| Traag caminar (`boss_speeds`) | 256 = 1 px | 768 = 3 px | 0,5 px en x, 1,5 px en lane |
| Krang caminar (`krang_walk_speeds`) | 512 = 2 px | 512 = 2 px | 1 px |
| Krang correr (`krang_charge_speeds`) | 768 = 3 px | 768 = 3 px | 1,5 px |

Tablas completas (x,y) por direccion 0..15 (0 = derecha, 4 = abajo, 8 = izquierda, 12 = arriba):

```
site/Krang walk : (512,0) (474,196) (362,362) (196,474) (0,512) (-196,474) (-362,362) (-474,196) (-512,0) ... simetrico
Traag boss_speeds: (256,0) (237,294) (181,543) (98,711) (0,768) (-98,711) (-181,543) (-237,294) (-256,0) ... simetrico
Krang charge     : (768,0) (711,294) (543,543) (294,711) (0,768) ... simetrico
```
Limites de y: Granitor/Traag `0x1000 <= y <= 0x7800` (16..120 px); Krang `0x1000 <= y <= 0x8000` (16..128 px).

Salto de Granitor: `height_speed = 0x400`, gravedad `-0x80` por cuadro, `move_time = 0x28`. Aterriza cuando `height < 0`
(~16 cuadros), sonido 0x3F, y recien despues baja el temblor/`move_time` (`rock_soldier_site_shake_screen`).
Al caer se pone otra vez `flags |= 2`.

## 4. Estadisticas de objetos (registro ROM de 10 bytes; orden de bytes: attack, hit, health_bars, health, damage(2), depth(2), hit_sound(2))

| Objeto | health_bars | damage | depth | attack | hit_sound |
|---|---|---|---|---|---|
| Granitor (0x0181CC) | 0x28 | 0x0203 | 10 | 0 | 0x84 |
| Traag (0x018226) | 0x28 | 0x0210 | 10 | 0 | 0x84 |
| Krang (0x0182D0) | 0x34 | 0x0310 | 9 | 0 | 0x84 |
| Rafaga de Granitor / Traag, "gun blast" (0x0181D6) | – | 0x0310 | 8 | 0x0B | 0xC4 |
| Laser de Krang (0x0182DA) | – | 0x0310 | 8 | 0x07 | 0xE8 |
| Puño de Krang (0x0182E4) | – | 0x0410 | 8 | 0x87 | 0x00 |
| Misil de Traag (0x018230) | 1 | 0x0310 | 9 | 0x87 | 0x0C |
| Placa de pared de Traag (0x01823A) | – | 0x0510 | 12 | 0x07 | 0xE0 |
| Barras de descarga de Traag (0x018244) | – | 0x0210 | 0 | 0x0A | 0xC0 |

(El byte alto del `damage` es el tipo de dano/barras y el bajo el valor; la lectura exacta del dano a la tortuga esta en
`check_attacks`: resta `damage` de las barras de la tortuga. No se re-interpreto aqui.)

## 5. Cajas de ataque de los jefes (animaciones de la ROM)

Formato: `(desde, hasta cuadro de la animacion, x, y_altura, ancho, alto, profundidad)`; x relativo al centro, positivo
hacia adelante. Profundidad 7 => alcance en lane `7 + 4` de la tortuga.

Granitor (`rock_soldier_site_animations`, 0x014DA0):

| Anim | Uso | Duracion total | Cajas de ataque |
|---|---|---|---|
| 1 | salto | 48 (loop) | – |
| 2 | caminar | 48 (loop) | – |
| 3 | parado | 32 (loop) | – |
| 4 | rafaga / arma arriba | 16 | – |
| 5 | culatazo corto | 38 | (2,4,-45,84,25,15,7) (4,8,-42,63,21,22,7) (8,14,5,32,24,16,7) |
| 6 | golpeado | 8 | – |
| 7 | derrota | 173 | – |
| 9 | culatazo largo | 46 | (5,9) (9,14) (14,22), mismas 3 cajas |
| 10 | culatazo largo 2 | 47 | (6,9) (9,14) (14,23), mismas 3 cajas |

(La anim 8 del sitio no la usa ninguna movida de Granitor: `site_moves` solo elige 5, 9 y 10.)

Traag (`rock_soldier_technodrome_animations`, 0x0153D8):

| Anim | Uso | Duracion | Cajas de ataque (x,y,ancho,alto,prof=7) |
|---|---|---|---|
| 3 | burla | 76 | – |
| 4 | misil | 80 | – |
| 5 | culatazo corto | 32 | (3,6,-45,84,23,8) (6,10,-43,61,22,22) (10,16,6,37,29,15) |
| 6 | golpeado | 8 | – |
| 7 | derrota | 173 | – |
| 8 | culatazo | 34 | (4,8) (8,12) (12,18) |
| 9 | culatazo | 50 | (20,24) (24,28) (28,34) |
| 10 | culatazo | 55 | (24,28) (28,32) (32,39) |
| 11 | culatazo | 30 | (2,4) (4,8) (8,14) |

Krang (`krang_animations`, 0x00EC98):

| Anim | Uso | Duracion | Caja de ataque |
|---|---|---|---|
| 3 | caminar | 80 (loop) | – |
| 4 | patada | 30 | (2,6,-12,56,9,24,8) y (6,14,-40,60,12,26,8) |
| 5 / 15 | apuntar lasers (15 si `hits_left < 30`) | 12 / 8 | – |
| 6 | prepara puño | 14 | – |
| 7 | pose | 44 | – |
| 8 | golpeado | 32 | – |
| 13 | derrota (ultimo golpe) | 24 | – |
| 14 | brazo extendido tras lanzar el puño | 8 | – |

Laser de Krang: 5 rayos con `delay = 8,6,4,2,0` cuadros entre si (`count*2`, `count = 4..0`). Nacen a 22 px (5632)
delante del centro y 102 px de altura (26112) en el angulo 0, 94 px (24064) en los angulos 1 y 2, y 2 px (0x200) mas
cerca de la camara (lane). Velocidades por angulo 0,1,2 (mirando a la izquierda; a la derecha se invierte x):
x = -2034, -1629, -1089 (-7,9 / -6,4 / -4,3 px/cuadro) y altura = -1089, -1629, -2034 (bajan 4,3 / 6,4 / 7,9 px/cuadro).
Cada rayo vuela hasta tocar el piso; el ultimo del chorro deja la chispa (anim 3 de la tabla de lasers, 24 cuadros).
Puño: `x_speed = 0x680` = 6,5 px/cuadro, nace a 0x4500 = 69 px delante y 0x3200 = 50 px de altura y atraviesa la pantalla.

## 6. Comparacion con el port de Mega Drive (revision del 14/11)

| Dato | Arcade (ROM) | MD actual | Diagnostico |
|---|---|---|---|
| Granitor: proteccion tras golpe | 28 + 8 = 36 cuadros | `GRAN_HURT_TICKS 12` + `invuln 12` (se solapan) = 12 | Muy corta: se lo golpea 3 veces mas seguido que en el arcade |
| Granitor/Traag/Krang: dano por golpe | siempre 1 (especial y voladora tambien) | especial 5, voladora 2 (`*_SPECIAL_DMG`, `*_JUMPKICK_DMG`) | Un especial o una voladora le sacan 5 o 2 golpes: la pelea dura menos |
| Krang: vida | 52 (+2 por jugador) | `KRANG_HP 40` | Falta |
| Granitor/Traag/Krang: golpes por jugador | +2 / +1 / +2 | `diffBossHp` escala por dificultad, no por jugadores | Ver `bossHpPct` |
| Krang: proteccion tras golpe | 32 + 12 = 44 | `KRANG_HURT_TICKS 30` + `invuln 12` (se solapan) = 30 | Corta |
| Traag: proteccion | 28 + 8 = 36 | `TRAAG_STRUCK_T 28` + `TRAAG_HIT_DELAY 8` = 36 | Coincide |
| Rachas anti-trabado (`GRAN_STREAK_MAX 2`, `TRAAG_STREAK_MAX 3`, `KRANG_STREAK_MAX 2`) | no existen | existen | NO son del arcade; con cada racha el jefe absorbe el golpe y contraataca |
| Culatazo de Traag solo golpeable "en el paso 0" | siempre golpeable (bit 2 no se baja) | `traagCanBeHit`: solo paso 0 | No es del arcade |
| Velocidad de Granitor | 1 px/cuadro (2 px cada 2 cuadros) | `GRAN_WALK_Q 149` = 0,58 | Mas lento; ver si es por la escala del MD |
| Velocidad de Krang | 1 px (caminar), 1,5 px (correr) | `KRANG_WALK_Q 256` = 1 (25/11: igualada al arcade); correr (charge) no esta implementado | Caminar OK; falta correr |
| Puño de Krang | 6,5 px/cuadro | `KRANG_FIST_Q 1664` = 6,5 (25/11: igualado al arcade) | OK |
| Salto de Granitor | arranque 0x400 (4 px/cuadro), gravedad 0x80 | `GRAN_JUMP_VQ 507`, `GRAN_GRAV_Q 27` (~38 cuadros en el aire) | Mucho mas largo que los ~16 cuadros del arcade |

Nota sobre las escalas: el port de MD ya trae su propia conversion de velocidades (el resultado de pantalla es mas chico
que el arcade) y varias constantes en px/cuadro estan puestas a ojo; el unico dato de tiempo que no depende de ninguna
escala es la cantidad de cuadros (proteccion, esperas, duraciones de animaciones), asi que ahi la comparacion es directa.

## 7. Que cambia con todo esto (por orden de impacto en "kitear")

1. Quitar las rachas anti-trabado de los tres jefes (o limitarlas a 0), porque con ellas el jefe nunca esta quieto la
   ventana completa y contraataca a la 3ª.
2. Dano por golpe siempre 1.
3. Granitor: 28 + 8 de proteccion (hoy 12). Krang: 32 + 12 (hoy 30).
4. Jefes interrumpibles en cualquier cuadro del culatazo / rafaga / misil (salvo el salto de Granitor, los lasers y el puño
   de Krang).
5. Vida de Krang = 52 (+2/jugador); Granitor 40 (+2/jugador); Traag 40 (+1/jugador).
6. Opcional: velocidades y salto a las proporciones del arcade.
