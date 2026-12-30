# Cristales del Cielo GBA
RPG por turnos original para Game Boy Advance, hecho por zakponeck.
Ciudad Aurora explorable estilo Pokemon/FF clasico: camina con scroll suave,
NPCs que se mueven, posada, tienda, campo con hierba alta, batallas por
turnos con 4 waifus (Aria, Lyra, Sana, Kaede), jefe Guardian del Cristal
y guardado SRAM. Controles: cruceta caminar, A hablar/entrar, START equipo.
Compilar: ./build.sh (clang armv4t + ld.lld). Probar: pip install unicorn pillow && python3 tools/smoke.py. Creditos: zakponeck,
vargvikernes05@gmail.com. 100% original.

## v2.2.0 - Correccion sonido/personaje/clases
- Musica PCM: DMA1 usa sus registros reales (BC/C0/C4/C6) hacia FIFO A.
- Personaje/NPC visibles: tiles OBJ con base 512 en modo bitmap.
- Pantalla de clases legible: retratos mini completos y textos sin encimar.

## v2.1.0 - Archipielago (funciones de la ROM de referencia)
- **Diario del Archipielago (SELECT):** capitulo, objetivo, isla objetivo,
  reliquias/sellos/runas, coronas y equipo; paginas Diario / Minimapa /
  **Rutas del Archipielago** con barco a las islas desbloqueadas.
- **9 islas, 9 puertos:** Ciudad Aurora y Campo/Cueva Cristal mas 7 islas
  nuevas explorables (Coral, Fulgor, Loto, Bruma, Ruinas, Nube y Celeste),
  cada una con puerto de regreso, guia, cofre (reliquia/sello/runa),
  encuentros propios y jefe de altar (Leviatan Coral, Dragon de Fulgor,
  Titan de Loto, Bruja de Bruma, Reina de Ruinas, Caballero Carmesi y
  Oraculo de Cristal). Se desbloquean avanzando los capitulos.
- **3 reliquias, 3 sellos y 3 runas** repartidos en cofres y jefes de isla.
- **Elige clase por heroe:** 8 roles con habilidades unicas (Espadachina,
  Maga, Sanadora, Arquera, Paladina, Druida, Invocadora y Ladrona) al crear
  partida y cambiables en la posada; pasivas en batalla (critico de la
  Ladrona, aguante de la Paladina, regeneracion de MP de la Druida,
  curacion reforzada de la Sanadora, invocaciones baratas de la Invocadora).
- **Invocaciones (12 MP)** en el menu de batalla: Luna, Tormenta, Eco,
  Raices Vitales, Muro Sagrado, Llamado Astral y Danza de Sombras.
- **Equipo 4 activos / hasta 6:** Izan (Isla Coral) y Dario (Isla Fulgor)
  se unen al grupo; en Equipo, SELECT cambia la formacion.
- **Buscar (L):** tesoros ocultos en hierba alta y flores.
- Guardado `CCG8`; sigue cargando `CCG7` y anteriores. ROM sigue en 4 MB.

## v2.0.0 - Edicion comercial (4 MB)
- **ROM de 4 MB** como las comerciales de GBA (antes 256 KB), y el peso es
  contenido real, no relleno: fondos pintados + musica muestreada.
- **13 fondos pintados de pantalla completa** (240x160, RGB555) en
  `assets/bg/*.png`: titulo, campo, cueva, bosque, torre, desierto, lago,
  volcan, niebla, castillo, santuario, cafe y pasarela. Se usan en el titulo,
  en batalla segun la zona, en posada/tienda/cafe/pasarela y en el final.
- **Musica PCM DirectSound**: 8 temas muestreados a 16384 Hz (pueblo, batalla,
  titulo, cueva/torre, desierto/volcan, cafe/lago, pasarela y tema final del
  Santuario), de 13 a 25 segundos en bucle, con melodia, arpegio, pad de
  acordes, bajo y bateria. DMA1 alimenta el FIFO A; los efectos siguen en PSG.
- **Clima y detalles por zona**: lluvia en Lago Luna, brasas en Volcan Rubi,
  bancos de niebla en Ruinas, nieve en Castillo Cielo, hojas en el Bosque y
  arena en el Desierto.
- Generador reproducible: `python3 tools/make_media.py` (pillow + numpy)
  regenera fondos, temas, `src/media.bin`, `src/media.h` y `src/media.s`.
- Guardado `CCG7` sin cambios; compatible con partidas anteriores.

## v1.9.0 - 8 capitulos (FINAL)
- **Capitulo 4 - Lago Luna:** portal este del Desierto Sol (tras el Rey de Arena). Enemigos Pez Luna, Ninfa Lago y Tortuga Coral; jefe **Sirena Luna** (1050 HP); cofre nuevo.
- **Capitulo 5 - Volcan Rubi:** Lagarto Lava, Murcielago Ceniza y Golem Magma; jefe **Dragon Rubi** (1350 HP).
- **Capitulo 6 - Ruinas Niebla:** Sombra Niebla, Buho Ruina y Espectro Gris; jefe **Reina Niebla** (1700 HP).
- **Capitulo 7 - Castillo Cielo:** Guardia Cielo, Gargola Eclipse y Mago Tormenta; jefe **Caballero Eclipse** (2150 HP).
- **Capitulo 8 FINAL - Santuario Final:** Angel Caido, Serafin Prisma y Eco del Cristal; jefe final **Madre Cristal** (2800 HP) y final del juego.
- Cada zona: mapa 30x20, guia waifu con pista, cofre (2 pociones G + pluma + eter + oro creciente), portal este sellado hasta vencer al jefe y regreso oeste. La pista del minimapa (SELECT) sigue el progreso hasta el final.
- Guardado `CCG7` (jefes/cofres caps 4-8); sigue cargando `CCG6` y anteriores.

## v1.8.0
- **Jardin Aurora (nueva zona):** puerta este de Ciudad Aurora; estanque, flores, petalos, cofre (pocion grande + pluma + 300G) y Kaede de guia.
- **Cafe Cristal (zona chill):** entra por la puerta C del jardin. Cafe cristal (MP +15 a todas, 20G), Te aurora (afinidad +1, 15G), Pastel estrella (HP +40 a todas, 25G), charlar gratis, guardar partida, vapor animado y musica tranquila propia.
- **Pasarela Prisma (peleas por la moda):** entra por la puerta M del jardin, elige Estilo Rosa/Azul/Dorado y pelea contra la **Diva Prisma** en una pasarela con luces; ganar da corona, afinidad +1 y revancha mas fuerte cada vez.
- **Graficos:** brillos/petalos en el mundo, vapor en el cafe, luces de pasarela en mapa y batalla, fondo de batalla de moda.
- Guardado `CCG6` (coronas, bebidas y cofre del jardin); sigue cargando `CCG5` y anteriores.

## v1.7.0
- **Estilo Pokemon GBA:** movimiento por casillas (giras con un toque, avanzas manteniendo; **B = correr**), NPCs que caminan casilla a casilla y encuentros por paso.
- **Ciudad Aurora grande (40x28):** casas con techos rojo/azul/verde, vallas, estanque, jardin de flores y carteles (A para leerlos).
- **Interiores:** entra por las puertas a la Posada, la Tienda y dos casas; habla con la posadera/tendero o con el mostrador; sal por el felpudo.
- **Tiles redibujados** en estilo GBA (contornos, arboles, tejados, madera, mostradores, estanterias) y un bioma nuevo de interiores. Mapas de tamano variable, minimapa escalado.
- `tools/make_maps.py` genera `src/maps.h`. Guardado `CCG5` sin cambios.

## v1.6.1
- **Interfaz sin texto cortado** (revisado con capturas en el emulador de pruebas): menu de batalla de 7 opciones (ya no se sale del cuadro), submenu de magia (nombres largos y costo se pisaban; nombres acortados a 11 letras), tienda con 12 articulos (la lista tapaba la linea de oro y Salir), pantalla de Equipo (objetos en dos lineas), minimapa, campamento de la posada, y varios mensajes que pasaban de 26 letras.

## v1.6.0
- **Sprites reales en la ROM:** heroinas (4 direcciones x 2 frames), heroinas de
  batalla/titulo, retratos, 14 enemigos y atlas de tiles de 3 biomas, como datos
  indexados con paleta y transparencia. Ya no se dibujan con circulos/rectangulos.
- **Jugador y NPCs como sprites OBJ de hardware** (16x32, 4bpp, paleta por
  heroina) sobre el fondo bitmap; el resto de pantallas apaga el OBJ.
- **Editor/conversor:** los PNG editables viven en `assets/` (heroines, girls,
  portraits, enemies, tiles). Editalos en pixel art y regenera con
  `python3 tools/make_sprites.py --assets`; sin `--assets` se redibujan.
  `python3 tools/png2gba.py imagen.png NOMBRE` convierte cualquier PNG suelto.
- **Musica 4 canales:** melodia + bajo + percusion + canal 3 de onda muestreada
  propia como armonia. Honesto: no es PCM/DirectSound ni reescritura completa a
  fondos de tiles de hardware; el fondo sigue bitmap con atlas de tiles y el
  scroll es por software, pero el pueblo bajo a ~130k instrucciones/frame.
- Guardado `CCG5` sin cambios; compatible con partidas anteriores.

## v1.5.0
- **Capitulo 3:** al sur del Bosque Este (tras la Reina Sombra) esta el **Desierto Sol**: hierba con encuentros, cofre (2 pociones grandes + pluma + 400G) y jefe **Rey de Arena** (820 HP).
- **Enemigos nuevos:** Coyote Sol, Nomada Arena y Escorpion Rey, con estados alterados.
- **Graficos con mas detalle:** textura pixel a pixel en tiles, brillos en pelo/ropa y sprites nuevos del desierto (sigue dibujado por codigo, sin reescritura a tiles de hardware).
- **Musica en varios canales:** melodia + bajo (canal cuadrado 2) + percusion de ruido, con tema propio del desierto.
- **Mision secundaria:** Lyra pide vencer 6 enemigos; premio 300G + 1 pluma.
- **Afinidad:** campamento en la posada sube la afinidad (max 10); con afinidad 2+ se desbloquea **Ataque en pareja** en batalla (10 MP).
- **Minimapa con SELECT:** mapa de la zona, posicion y pista de mision.
- **Equipo por heroina:** arma individual en la tienda (300G por nivel, max 3, ATK +3 DEF +1), ademas del equipo cristal general.
- Guardado `CCG5`; sigue cargando `CCG4`, `CCG3`, `CCG2` y `CCG1`.

## v1.4.0
- **Capitulo 2:** tras vencer al Guardian, el sendero al este del Campo Cristal lleva al **Bosque Este** (hierba alta, cofre con 2 pociones grandes + pluma + 250G) y a la **Torre Sombra**, con encuentros propios y jefe final **Reina Sombra** (560 HP).
- **Enemigos nuevos:** Lobo Luna (veneno), Bruja Bosque (sueno) y Caballero Sombra (aturdimiento), dibujados y con estados alterados.
- **Equipo cristal** en la tienda: 250G por nivel (max 3), ATK +2 y DEF +1 a las 4 heroinas.
- Guardado `CCG4` (jefe/cofre del capitulo 2 y nivel de equipo); sigue cargando `CCG3`, `CCG2` y `CCG1`.

## v1.3.0
- **Paquete facil:** accion **Defender** (mitad de dano), **orden de turno por velocidad** (heroinas y enemigos mezclados), **estados alterados** (veneno, sueno, aturdimiento: los enemigos de la cueva los aplican, Sana los cura con Purificar/Especial y el Antidoto tambien).
- **Objetos nuevos** en tienda y menu Objeto: Antidoto (20G), Pocion grande +110 HP (60G) y Pluma de vida (120G, revive a una caida con mitad de HP).
- **Magias por nivel:** cada heroina aprende hechizo nuevo en Nv 3, 5 y 8, con aviso al subir de nivel; menu Magia con lista y coste en MP.
- **Extras del titulo:** pasos, batallas y tiempo de juego guardados en SRAM (formato `CCG3`, sigue cargando `CCG2` y `CCG1`).

## v1.2.0
- **Arreglo critico de la division por software (`src/div.c`):** `__aeabi_uidivmod` devolvia una struct por puntero oculto en vez de cociente/resto en r0/r1; segun la version de clang el juego se colgaba en cualquier `%`. Ahora cumple la ABI EABI (y sale antes de la division cuando n < d).
- **Las puertas de la Posada y la Tienda ahora se pueden usar:** estaban rodeadas de muro (no se podia llegar a ellas) y por eso era imposible comprar, dormir o guardar en el pueblo. La puerta paso a la fila de abajo de cada casa.
- **Rendimiento ~3x:** tiles del mapa en cache (se dibujan una vez y se copian), `rect` con escritura de 32 bits y recorte, circulos/elipses por tramos, ROM con prefetch (WAITCNT). Pixel a pixel identico al anterior en el pueblo.
- **Guardado de 16 bits (formato `CCG2`):** HP/MP/XP ya no se truncan a 255 (con el nivel 9+ el XP se corrompia). Sigue cargando partidas v1.0/v1.1 (`CCG1`).
- **Objetos:** menu Objeto en batalla (Pocion / Eter) y, en la pantalla de Equipo (START), A usa Pocion y R usa Eter sobre la heroina elegida con la cruceta.
- **Subida de nivel con aviso** ("Aria sube a Nv 2!") y XP/oro ganados en la victoria; nivel maximo 40, oro maximo 9999.
- **Cueva del Cristal con encuentros** (Golem, Zorro Igneo, Hada Sombria) y musica propia, mas tranquila.
- Dialogos con ajuste de linea (los textos largos se salian de pantalla), NPC con frases nuevas tras vencer al Guardian, tienda/posada y menu de batalla sin texto cortado, fuente con "i", "l", "I" centradas.
- Pruebas: `tools/smoke.py` arranca la ROM en un emulador minimo (Unicorn) y recorre titulo, posada, guardado, batalla y Continuar; corre en GitHub Actions (`build.yml`).

## v1.1.0
Musica y efectos PSG originales (titulo, pueblo/campo, batalla), agua
animada, flores brillantes, sombras de nubes sobre el mapa, casas con
detalle, retratos mejorados, dano flotante en batalla, transiciones con
fade, Cueva del Cristal explorable con cofre (2 pociones + 120G), jefe
dentro de la cueva, mision e inventario en pantalla de equipo (START).
Guardado SRAM compatible con v1.0.0.
