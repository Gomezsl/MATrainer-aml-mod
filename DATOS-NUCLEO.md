# MA Trainer táctil — DATOS DEL NÚCLEO (v0.1)

**Proyecto:** MA Trainer 7.0 (CLEO, M. Akmarullah) → plugin .so AML táctil para GTA SA 2.10, C++ / ImGui.
**Repo previsto:** `Gomezsl/MATrainer-aml-mod` (lo crea Daniel; la App no puede crear repos).
**Fecha:** 2026-11-27. **Alcance de este documento:** solo el núcleo v0.1.
**Base técnica:** TrueMenu 0.2.5 (`TrueMenu.cpp`, 642 líneas, ImGui + AML probado en 2.10) como esqueleto.

## Fuentes y método

| Fuente | Qué es | Qué se pudo sacar |
|---|---|---|
| `MA-Trainer 7.fxt` (817–833 líneas, 15.656 bytes) | Textos del menú en español | ✅ Nombres de menús, funciones, armas, climas, interiores. **No trae ningún ID, modelo ni coordenada.** |
| `MA-Trainer 7.csa` (481.300 bytes) | Script CLEO compilado (bytecode SCM) | ❌ **No se pudo descompilar.** Ver §9. Solo se verificó la cabecera: autor `M.Akmarullah // (Okt/01/2022)`, `https://youtube.com/c/MAkmarullah`, y símbolos nativos incrustados (`_ZN6CCheat17m_aCheatFunctionsE`, `_ZN10CTimeCycle…`, `_ZN11CTheScripts11ScriptSpaceE`). |
| `MA-Modification.csa` (82.964 bytes) | Script de modificación de vehículos | ✅ Trae su fuente descompilada dentro (SASCM.ini / Seemann, 14.12.2013, 2.859 líneas). Es solo **modificación de coches + cámaras** — fuera del núcleo v0.1. |
| `Config.ini` (`M Akmarullah/Config.ini`, 940 bytes) | Config del trainer original | ✅ Defaults, colores, activación (toque 2 y 7), god mode ON por defecto. Ver §8. |
| Estándar GTA SA (web, verificado 2026-11-27) | `vehicles.ide` / MTA Vehicle IDs, lista de armas MTA/SA-MP, `timecyc.dat` / MTA Weather, coordenadas publicadas (GameShark / foros) | ⚠️ IDs, modelos y coordenadas. Son del juego, **no del .csa de MA**. Hay que probarlos en el teléfono en v0.1. |

## Leyenda de origen (léela antes de usar una tabla)

- **FXT** — verificado en el `.fxt`: el nombre/función existe en el menú original.
- **ESTÁNDAR** — dato estándar de GTA SA (MTA / SA-MP / timecyc / vehicles.ide). Correcto para el juego, **no verificado en el .csa de MA** (MA podía usar otro valor).
- **PUBLICADO** — coordenada publicada fuera de MA (GameShark / GTAForums / SA-MP Forum). Útil como punto de partida, **no es la coordenada de MA**.
- **NO VERIFICADO EN .CSA** — no hay forma de saberlo desde los archivos entregados; falta confirmarlo en el teléfono o en el vídeo.
- **PROPUESTA** — lo propongo yo para v0.1 porque el original no lo define en el `.fxt`; Daniel decide.

## Resumen — qué se verificó y qué no

| Apartado v0.1 | Entradas en FXT | Verificado en FXT | IDs/coords en este doc | Origen de los IDs/coords |
|---|---|---|---|---|
| Personaje (núcleo) | 7 funciones + dinero | ✅ nombres | — | No hay IDs; son flags del jugador (ver §1) |
| Vehículos (generar) | 15 categorías | ✅ nombres de categoría | 184 modelos listados | ESTÁNDAR (vehicles.ide / MTA) |
| Armas | 42 armas + 4 packs | ✅ 42 nombres | 42 IDs de arma + modelo | ESTÁNDAR (MTA/SA-MP) |
| Búsqueda | 4 ítems | ✅ nombres | nivel 0–6 | ESTÁNDAR |
| Teletransporte | 5 destinos (4 ciudades + marcador) | ✅ nombres | 4 XYZ + interior LC | PUBLICADO (ver §5) |
| Tiempo | 4 presets + día/hora/min | ✅ nombres y horas | 06:00 / 12:00 / 18:00 / 23:00 | FXT |
| Clima | 24 climas | ✅ 24 nombres | IDs 0–22 (+ 1 ambiguo) | ESTÁNDAR (timecyc) |
| **Total núcleo** | **~100 ítems de menú** | **✅** | **~250 datos** | **0 datos numéricos vienen del .csa** |

**Lo importante:** ningún número de este documento (ID de arma, modelo de vehículo, ID de clima, coordenada) salió del `MA-Trainer 7.csa`. Todos son del juego o publicados. Si un valor de MA era distinto (p. ej. el pack 4 o el destino exacto de "Los Santos"), solo se sabrá probándolo en el teléfono.

---

## 1. Personaje — núcleo v0.1

FXT: `MAPO0 personaje`, `MAPO5`–`MAPO11`, `MAPO22` / `MN0`–`MN5`.

| FXT | Función (ES) | Efecto | Cómo se implementa en .so (pendiente de RE en 2.10) | Dato que falta |
|---|---|---|---|---|
| `MAPO5` | modo dios | CJ invulnerable | Toggle cada frame: salud al máximo y/o flag de invulnerabilidad de `CPlayerPed`. Pista en .csa: el binario referencia `_ZN6CCheat17m_aCheatFunctionsE` — MA probablemente lo hacía vía cheats. En .so hay que localizar el símbolo equivalente en 2.10. | Símbolo/offset de invulnerabilidad en 2.10. ¿Basta con reponer salud o hay flag propio? |
| `MAPO6` | salud llena | Salud = 100 | `FindPlayerPed()->m_fHealth = 100.0f` (salud máx. normal 100). Acción única, no toggle. | Nada (solo confirmar que 100 es el máx. sin misiones de paramédico). |
| `MAPO7` | Chaleco | Chaleco = 100 | `FindPlayerPed()->m_fArmour = 100.0f`. Acción única. | Nada. |
| `MAPO8` | correr sin cansarse | Sprint infinito | Toggle: stamina / `bSprint` siempre. Config.ini original: `[Player Mod] bSprint = 1` (ON por defecto). | Símbolo de stamina/cansancio en 2.10. |
| `MAPO9` | nunca hambriento | No baja el hambre | Toggle: mantener el stat de hambre / no perder grasa. | **El stat exacto no está en el FXT ni en el .csa.** En SA es un stat de jugador; hay que localizarlo (RE) o usar el cheat equivalente. |
| `MAPO10` | super salto | Salto muy alto | Toggle: multiplicador de velocidad de salto / cheat "mega jump". | **Valor no verificado.** No hay número en FXT/.csa. Hay que probar un multiplicador en el teléfono (p. ej. ×3–×5) y ajustar. |
| `MAPO11` | super golpe | Puñetazo muy fuerte | Toggle: multiplicador de daño cuerpo a cuerpo / cheat "mega punch". | **Valor no verificado.** Igual que el salto: probar y ajustar. |
| `MN1` | -$100000 | Quitar $100.000 | Restar 100.000 al dinero del jugador. | Nada (cantidad en FXT). |
| `MN2` | +$100000 | Dar $100.000 | Sumar 100.000 al dinero del jugador. | Nada (cantidad en FXT). |
| `MN3` | Min dinero | Dinero al mínimo | Poner dinero al mínimo. | **Valor del mínimo NO VERIFICADO.** ¿$0? Probable, pero no está en FXT/.csa. |
| `MN4` | MAx dinero | Dinero al máximo | Poner dinero al máximo. | **Valor del máximo NO VERIFICADO.** En SA el dinero es int32; el máximo práctico del juego es $999.999.999. Confirmar en el teléfono (overflow si se pasa). |
| `MN5` | `donero: $~1~` | Muestra el dinero actual | Solo texto del menú (placeholder `~1~`). | Nada. |

**Decisión pendiente (Config.ini):** en el original, modo dios de jugador y sprint vienen **ON por defecto** (`bGodMode = 1`, `bSprint = 1`). Para v0.1 propongo toggles con **default OFF** (que Daniel active lo que quiera), para no arrancar invulnerable sin pedirlo. Daniel decide.

### Fuera de v0.1 (Personaje, NO en este documento en detalle)
Cambiar personaje (267 actores normales `MANA1`–`MANA267` + 34 especiales `MASA1`–`MASA34`), Apariencia/ropa/tatuajes (`MAPOA…`), generar actor, guardaespaldas, cámara aérea (`MAPO4`), reclutar, ignorado, guerra de pandillas, desbloquear interiores/ciudades, suicidarse, flaco/musculoso/gordo, estilo de pelea (`FG0`–`FG11`), peatones y tráfico (`PD0`–`PD15`), cámara zoom (`CZ0`–`CZ2`), guardar partida. Los IDs de actor (modelo de ped) no se extrajeron aquí: son 301 modelos y van en la fase 2.

---

## 2. Búsqueda — núcleo v0.1

FXT: `MAWAN0 busqueda`, `MAWAN1`–`MAWAN4`.

| FXT | Función | Efecto | Valor | Origen |
|---|---|---|---|---|
| `MAWAN1` | nunca buscado | Quitar búsqueda y no subir | Nivel buscado = 0, mantenido a 0 mientras esté activo | FXT + ESTÁNDAR |
| `MAWAN2` | Bloquear busqueda | Congelar el nivel actual | Fija el nivel buscado (no sube ni baja) | FXT + ESTÁNDAR |
| `MAWAN3` | nivel de busqueda: | Poner nivel 0–6 | **0–6 estrellas** (6 = máx. del juego) | ESTÁNDAR |
| `MAWAN4` | max nivel busqueda: | Límite máximo de búsqueda | 0–6 (tope que el juego puede alcanzar) | FXT + ESTÁNDAR |

**Dato que falta:** "Bloquear" es ambiguo en el FXT: ¿congela el nivel actual, o lo fija a 0? En v0.1 se implementa como **congelar el nivel actual** (el comportamiento más común en trainers) y se confirma en el teléfono. Si MA lo hacía distinto, se cambia con un dato, no con código nuevo.

**Implementación:** `FindPlayerPed` → `CPlayerPed::m_pWanted` / `CWanted` (`SetWantedLevel`, `ClearWantedLevel`). Símbolos a localizar en 2.10 (RE pendiente).

---

## 3. Tiempo — núcleo v0.1

FXT: `MATI0`–`MATI10`, `DA1`–`DA7`.

| FXT | Función | Valor | Origen |
|---|---|---|---|
| `MATI1` | mediodia (12:00) | 12:00 | FXT |
| `MATI2` | tarde (18:00) | 18:00 | FXT |
| `MATI3` | noche (23:00) | 23:00 | FXT |
| `MATI4` | manana (06:00) | 06:00 | FXT |
| `MATI5` | dia: | Día de la semana (ver tabla) | FXT |
| `MATI6` | hora: | 0–23 | FXT |
| `MATI7` | minuto: | 0–59 | FXT |
| `MATI8` | juego rapido | Reloj más rápido (toggle) | FXT |
| `MATI9` | reloj veloz | Reloj más rápido (toggle, distinto de MATI8) | FXT |
| `MATI10` | detener tiempo | Congelar el reloj (toggle) | FXT |

Día de la semana (`DA1`–`DA7`):

| FXT | Día | Valor en `CClock` |
|---|---|---|
| `DA1` | domingo | **NO VERIFICADO** — probablemente 0 o 1 |
| `DA2` | lunes | NO VERIFICADO |
| `DA3` | martes | NO VERIFICADO |
| `DA4` | miercoles | NO VERIFICADO |
| `DA5` | jueves | NO VERIFICADO |
| `DA6` | viernes | NO VERIFICADO |
| `DA7` | sabado | NO VERIFICADO |

**Dato que falta:** el mapeo día→número de `CClock` y si `MATI8` y `MATI9` son dos velocidades distintas o el mismo toggle duplicado en el menú original. En v0.1: presets + hora/minuto + detener tiempo sí; `MATI8`/`MATI9` se dejan como un solo "reloj rápido" hasta confirmar en el teléfono. Implementación: `CClock::ms_nGameClockHours/Minutes`, `CClock::ms_nGameClockDays` (símbolos 2.10 a localizar).

---

## 4. Clima — núcleo v0.1

FXT: `MAWE0 clima`, `MAWE1`–`MAWE24` (24 entradas). IDs estándar de `timecyc.dat` / MTA.

| FXT | Clima (ES, FXT) | ID | Nombre timecyc | Origen |
|---|---|---|---|---|
| `MAWE1` | Extrasoleado La | 0 | EXTRASUNNY_LA | FXT + ESTÁNDAR |
| `MAWE2` | Soleado La | 1 | SUNNY_LA | FXT + ESTÁNDAR |
| `MAWE3` | Extrasoleado Smog La | 2 | EXTRASUNNY_SMOG_LA | FXT + ESTÁNDAR |
| `MAWE4` | Soleado Smog La | 3 | SUNNY_SMOG_LA | FXT + ESTÁNDAR |
| `MAWE5` | nublado La | 4 | CLOUDY_LA | FXT + ESTÁNDAR |
| `MAWE6` | Soleado Sf | 5 | SUNNY_SF | FXT + ESTÁNDAR |
| `MAWE7` | Extrasoleado Sf | 6 | EXTRASUNNY_SF | FXT + ESTÁNDAR |
| `MAWE8` | nublado Sf | 7 | CLOUDY_SF | FXT + ESTÁNDAR |
| `MAWE9` | lluvioso Sf | 8 | RAINY_SF | FXT + ESTÁNDAR |
| `MAWE10` | neblina Sf | 9 | FOGGY_SF | FXT + ESTÁNDAR |
| `MAWE11` | Soleado Vegas | 10 | SUNNY_VEGAS | FXT + ESTÁNDAR |
| `MAWE12` | Extrasoleado Vegas | 11 | EXTRASUNNY_VEGAS | FXT + ESTÁNDAR |
| `MAWE13` | nublado Vegas | 12 | CLOUDY_VEGAS | FXT + ESTÁNDAR |
| `MAWE14` | Extrasoleado Campo | 13 | EXTRASUNNY_COUNTRYSIDE | FXT + ESTÁNDAR |
| `MAWE15` | Soleado Campo | 14 | SUNNY_COUNTRYSIDE | FXT + ESTÁNDAR |
| `MAWE16` | nublado Campo | 15 | CLOUDY_COUNTRYSIDE | FXT + ESTÁNDAR |
| `MAWE17` | lluvioso Campo | 16 | RAINY_COUNTRYSIDE | FXT + ESTÁNDAR |
| `MAWE18` | Extrasoleado Desierto | 17 | EXTRASUNNY_DESERT | FXT + ESTÁNDAR |
| `MAWE19` | Soleado Desierto | 18 | SUNNY_DESERT | FXT + ESTÁNDAR |
| `MAWE20` | tormenta de arena | 19 | SANDSTORM_DESERT | FXT + ESTÁNDAR |
| `MAWE21` | submarino | 20 | UNDERWATER | FXT + ESTÁNDAR |
| `MAWE22` | Extracolores 1 | 21 | EXTRACOLOURS_1 | FXT + ESTÁNDAR |
| `MAWE23` | Extracolores 2 | 22 | EXTRACOLOURS_2 | FXT + ESTÁNDAR |
| `MAWE24` | local | **¿?** | — | **NO VERIFICADO — ver nota** |

**Nota MAWE24 "local":** el juego solo define 23 climas (IDs 0–22). Los IDs 23–26 son variantes naranja pálido no nombradas en timecyc, no "local". Lo más probable es que "local" en MA signifique **volver al clima de la zona** (quitar el clima forzado), no un ID. **Propuesta v0.1:** implementar `MAWE24` como "clima de la zona / quitar forzado" (dejar que el juego decida), no como ID 23. Si Daniel quiere el ID 23, se cambia en una línea.

**Implementación:** `CWeather::ForceWeatherNow(id)` / `CWeather::SetWeather(id)` (símbolos 2.10 a localizar; el .csa referencia `_ZN10CTimeCycle…`, no el símbolo de clima, así que no hay pista directa).

---

## 5. Armas — núcleo v0.1

FXT: `MAWEA0 Armas`, `MAWEA1 sacar arma >`, `MASPW0`–`MASPW42`, `MAWEA2`–`MAWEA10`.

### 5.1 Corrección importante: los IDs NO son 0–46 seguidos

La lista de armas de GTA SA (MTA / SA-MP, la que usa el juego) **tiene huecos**: no existen las IDs 19, 20, 21, y la Tec-9 es la 32 (no la 29). El orden del menú de MA (`MASPW1`–`MASPW42`) es el orden del menú, **no** el ID del juego. La tabla siguiente da el ID real de cada una.

| FXT | Arma (ES, FXT) | ID arma (juego) | Modelo (objeto) | Slot | Munición típica* | Origen |
|---|---|---|---|---|---|---|
| `MASPW1` | nudillo (brass knuckle) | 1 | 331 | 0 | — | FXT + ESTÁNDAR |
| `MASPW2` | palo de golf | 2 | 333 | 1 | — | FXT + ESTÁNDAR |
| `MASPW3` | palo de policia (nightstick) | 3 | 334 | 1 | — | FXT + ESTÁNDAR |
| `MASPW4` | cuchillo | 4 | 335 | 1 | — | FXT + ESTÁNDAR |
| `MASPW5` | Bate | 5 | 336 | 1 | — | FXT + ESTÁNDAR |
| `MASPW6` | pala | 6 | 337 | 1 | — | FXT + ESTÁNDAR |
| `MASPW7` | Palo de billar | 7 | 338 | 1 | — | FXT + ESTÁNDAR |
| `MASPW8` | Katana | 8 | 339 | 1 | — | FXT + ESTÁNDAR |
| `MASPW9` | motosierra | 9 | 341 | 1 | — | FXT + ESTÁNDAR |
| `MASPW10` | Colt 45 | 22 | 346 | 2 | 17 | FXT + ESTÁNDAR |
| `MASPW11` | Slinciador (silenciada) | 23 | 347 | 2 | 17 | FXT + ESTÁNDAR |
| `MASPW12` | Deagle | 24 | 348 | 2 | 7 | FXT + ESTÁNDAR |
| `MASPW13` | escopeta | 25 | 349 | 3 | 1 | FXT + ESTÁNDAR |
| `MASPW14` | Sawed-Off | 26 | 350 | 3 | 2 | FXT + ESTÁNDAR |
| `MASPW15` | escopeta de combate | 27 | 351 | 3 | 7 | FXT + ESTÁNDAR |
| `MASPW16` | Uzi | 28 | 352 | 4 | 50 | FXT + ESTÁNDAR |
| `MASPW17` | Mp5 | 29 | 353 | 4 | 30 | FXT + ESTÁNDAR |
| `MASPW18` | Tec-9 | 32 | 372 | 4 | 50 | FXT + ESTÁNDAR |
| `MASPW19` | AK-47 | 30 | 355 | 5 | 30 | FXT + ESTÁNDAR |
| `MASPW20` | M4 | 31 | 356 | 5 | 50 | FXT + ESTÁNDAR |
| `MASPW21` | Rifle | 33 | 357 | 6 | 1 | FXT + ESTÁNDAR |
| `MASPW22` | Sniper | 34 | 358 | 6 | 1 | FXT + ESTÁNDAR |
| `MASPW23` | lanzacohetes | 35 | 359 | 7 | 1 | FXT + ESTÁNDAR |
| `MASPW24` | lanzacohetes HS | 36 | 360 | 7 | 1 | FXT + ESTÁNDAR |
| `MASPW25` | lanzallamas | 37 | 361 | 7 | 50 | FXT + ESTÁNDAR |
| `MASPW26` | Minigun | 38 | 362 | 7 | 50 | FXT + ESTÁNDAR |
| `MASPW27` | Granada | 16 | 342 | 8 | 1 | FXT + ESTÁNDAR |
| `MASPW28` | gas lacrimogeno | 17 | 343 | 8 | 1 | FXT + ESTÁNDAR |
| `MASPW29` | Molotov | 18 | 344 | 8 | 1 | FXT + ESTÁNDAR |
| `MASPW30` | Satchel | 39 | 363 | 8 | 1 | FXT + ESTÁNDAR |
| `MASPW31` | Sprycan (spray) | 41 | 365 | 9 | 500 | FXT + ESTÁNDAR |
| `MASPW32` | extintor | 42 | 366 | 9 | 500 | FXT + ESTÁNDAR |
| `MASPW33` | Camara | 43 | 367 | 9 | 36 | FXT + ESTÁNDAR |
| `MASPW34` | Dildo | 10 | 321 | 10 | — | FXT + ESTÁNDAR |
| `MASPW35` | Dildo | 11 | 322 | 10 | — | FXT + ESTÁNDAR |
| `MASPW36` | Vibrador | 12 | 323 | 10 | — | FXT + ESTÁNDAR |
| `MASPW37` | Flores | 14 | 325 | 10 | — | FXT + ESTÁNDAR |
| `MASPW38` | Cana | 15 | 326 | 10 | — | FXT + ESTÁNDAR |
| `MASPW39` | vision nocturna | 44 | 368 | 11 | — | FXT + ESTÁNDAR |
| `MASPW40` | Infrarrojo | 45 | 369 | 11 | — | FXT + ESTÁNDAR |
| `MASPW41` | paracaidas | 46 | 371 | 11 | — | FXT + ESTÁNDAR |
| `MASPW42` | Bomba | **40** | 364 | 12 | — | FXT + **PROPUESTA, ver nota** |

\* Munición típica = tamaño de cargador / cantidad por defecto en el juego. En v0.1 se dará munición generosa (p. ej. 9999 o 500) al "sacar arma", no el cargador mínimo.

**Conteo exacto:** 42 entradas en el FXT (`MASPW1`–`MASPW42`). El puño (ID 0) no está en la lista porque CJ ya lo tiene. Total de armas del juego: 43 IDs válidas (0–46 con huecos en 13, 19, 20, 21). La ID 13 no corresponde a ningún arma.

**Nota MASPW42 "Bomba":** el FXT dice solo "Bomba". Lo más probable es el **detonador (ID 40, modelo 364)**, que es lo que detona el Satchel (`MASPW30`). Podría ser también la "bomba de caída libre" (modelo 345, sin ID propia de arma). **Marcado como PROPUESTA: implementar como detonador (40) y confirmar en el teléfono.** Si MA daba otra cosa, se cambia un número.

**Nota MASPW34/35:** los dos dicen "Dildo" en el FXT porque son dos modelos distintos: Dildo 1 (ID 10, morado) y Dildo 2 (ID 11, blanco). En el menú v0.1 conviene distinguirlos ("Dildo 1 / Dildo 2").

**Implementación:** dar arma = `CPlayerPed::GiveWeapon(id, ammo)` (o `CPed::GiveWeapon`), con `RequestModel(modelo)` + espera de carga antes. Símbolos 2.10 a localizar.

### 5.2 Packs de armas (MAWEA2–MAWEA5)

El FXT solo trae los nombres ("armas 1" … "armas 4"). **El contenido de ningún pack está en el FXT ni se pudo verificar en el .csa.** Los packs 1–3 coinciden con los 3 sets de trucos del juego; el pack 4 no tiene equivalente en los trucos.

| FXT | Pack | Contenido propuesto para v0.1 | Origen |
|---|---|---|---|
| `MAWEA2` | armas 1 | Set 1 del juego ("Thugs Armoury"): nudillo 1, bate 5, Colt 45 (22), escopeta 25, Uzi 28, AK-47 (30), rifle 33, lanzacohetes 35, Molotov 18, spray 41 | PROPUESTA (set de trucos del juego) |
| `MAWEA3` | armas 2 | Set 2 ("Professional"): cuchillo 4, Deagle 24, Sawed-Off 26, Tec-9 (32), M4 (31), sniper 34, lanzallamas 37, granada 16, extintor 42 | PROPUESTA (set de trucos del juego) |
| `MAWEA4` | armas 3 | Set 3 ("Nutter"): motosierra 9, silenciada 23, escopeta combate 27, MP5 (29), M4 (31), sniper 34, lanzacohetes HS 36, Satchel 39 | PROPUESTA (set de trucos del juego) |
| `MAWEA5` | armas 4 | **Sin equivalente conocido. Propuesta:** todas las especiales/regalos: Dildo 10, Dildo 11, vibrador 12, flores 14, caña 15, visión nocturna 44, infrarrojo 45, paracaídas 46, cámara 43, detonador 40, Minigun 38 | **PROPUESTA — Daniel decide el contenido** |

**Dato que falta:** el contenido real del pack 4 de MA. Es el único pack que no se puede reconstruir desde los trucos del juego. Opciones: (a) la propuesta de arriba, (b) "todas las armas" (42 de una vez). Daniel elige.

### 5.3 Otras funciones de Armas

| FXT | Función | Efecto | Dato que falta |
|---|---|---|---|
| `MAWEA6` | sin recarga | Munición infinita / no recargar | Símbolo en 2.10 (flag de munición infinita o reponer munición cada frame). El cheat del juego es el mismo efecto; en .so hay que localizar el flag. |
| `MAWEA7` | habilidad pobre | Nivel de habilidad 0 (Poor) en todas las armas | Valor estándar: 0 = Poor. Confirmar que aplica a todas. |
| `MAWEA8` | habilidad gangster | Nivel 1 (Gangster) | Valor estándar: 1 = Gangster. |
| `MAWEA9` | habilidad sicario | Nivel 2 (Hitman) | Valor estándar: 2 = Hitman. |
| `MAWEA10` | remover armas | Quitar todas las armas | `ClearWeapons()` del jugador. Nada que falte. |

---

## 6. Vehículos — núcleo v0.1

FXT: `MAVEH0 Vehiculos`, `MAVEH1 generar vehiculo >`, `VT0`–`VT15`, `SPWM1`–`SPWM2`, `MAVEH5`–`MAVEH8`.

### 6.1 Funciones del vehículo actual

| FXT | Función | Efecto | Dato que falta |
|---|---|---|---|
| `MAVEH5` | modo dios | Vehículo invulnerable | Toggle cada frame (salud del vehículo al máximo / flag). Config.ini original: `[Vehicle Mod] bGodMode = 1` (ON por defecto). Símbolo 2.10 a localizar (`CVehicle::m_fHealth`, flags de daño). |
| `MAVEH6` | Nunca quemarse | El vehículo no se incendia / no explota por daño | Toggle: evitar el estado "en llamas". Símbolo a localizar. |
| `MAVEH7` | Reparar | Reparar el vehículo actual | `CVehicle::Fix()` / salud = 1000. Acción única. Nada que falte salvo el símbolo. |
| `MAVEH8` | pesado | Vehículo pesado (no lo empujan / no vuelca fácil) | Toggle: masa del vehículo aumentada. Config.ini: `[Vehicle Mod] bCarHeavy = 1`. **Valor del multiplicador NO VERIFICADO** — probar ×3–×5 en el teléfono. |
| `SPWM1` | `<Entrar & Reemplazar>` | Generar el vehículo y poner a CJ dentro, quitando el actual | Modo de spawn (opción al generar). FXT. |
| `SPWM2` | `<generar en frente>` | Generar el vehículo delante de CJ | Modo de spawn (opción al generar). FXT. |

**Fuera de v0.1 (Vehículos):** Neón (`MAVEH2`, `NEON1`–`NEON4`), Modificación (`MAVEH3` — es el `MA-Modification.csa`), Velocímetro (`MAVEH4`), deslizar, permanecer en bici, carro en agua, presiona y flota, carro volador, apuntar en auto, autos transparentes, explotar carros, puertas (`VD0`–`VD7`), aceleración/detención instantánea, Jetpack, Nitro (`ON0`–`ON3`), Car Color.

### 6.2 Generar vehículo por categoría — modelos (ESTÁNDAR, vehicles.ide / MTA)

**Advertencia de agrupación:** el FXT trae solo los nombres de las 15 categorías, no qué modelo va en cada una. La agrupación siguiente es la estándar de MTA/vehicles.ide. MA podía tener un modelo en otra categoría o repetirlo en varias. **La pertenencia exacta a cada categoría NO está verificada en el .csa**; en v0.1 se prueba que cada modelo aparezca y se genera, y si Daniel echa en falta un modelo en una categoría, se mueve con un dato.

**Motos** (`VT1`, 12 modelos): BF-400 581, Bike 509, BMX 481, Faggio 462, FCR-900 521, Freeway 463, Mountain Bike 510, NRG-500 522, PCJ-600 461, Pizzaboy 448, Sanchez 468, Wayfarer 586.

**2 puertas** (`VT2`, 19 modelos): Alpha 602, Blista Compact 496, Bravura 401, Buccaneer 518, Cadrona 527, Club 589, Esperanto 419, Euros 587, Feltzer 533, Fortune 526, Hermes 474, Hustler 545, Majestic 517, Manana 410, Picador 600, Previon 436, Stallion 439, Tampa 549, Virgo 491.

**4 puertas** (`VT3`, 20 modelos): Admiral 445, Glendale 466, Glendale dañado 604, Elegant 507, Emperor 585, Greenwood 492, Intruder 546, Merit 551, Nebula 516, Oceanic 467, Premier 426, Primo 547, Sentinel 405, Stafford 580, Stretch 409, Sunrise 550, Tahoma 566, Vincent 540, Washington 421, Willard 529.

**Servicio civil** (`VT4`, 9 modelos): Baggage 485, Bus 431, Cabbie 438, Coach 437, Sweeper 574, Taxi 420, Tow Truck 525, Trashmaster 408, Utility Van 552.

**Vehículos del gobierno** (`VT5`, 16 modelos): Ambulance 416, Barracks 433, Enforcer 427, FBI Rancher 490, FBI Truck 528, Fire Truck 407, Fire Truck LS 544, HPV1000 523, Patriot 470, Police LS 596, Police LV 598, Police Ranger 599, Police SF 597, Rhino 432, S.W.A.T. 601, Securicar 428.

**Camiones pesados** (`VT6`, 19 modelos): Benson 499, Boxville 498, Boxville (misión) 609, Cement Truck 524, Combine Harvester 532, DFT-30 578, Dozer 486, Dumper 406, Dune 573, Flatbed 455, Hotdog 588, Linerunner 403, Mr Whoopee 423, Mule 414, Packer 443, Roadtrain 515, Tanker 514, Tractor 531, Yankee 456.

**Vans** (`VT7`, 14 modelos): Berkley's RC Van 459, Bobcat 422, Burrito 482, Sadler dañado 605, Forklift 530, Moonbeam 418, Mower 572, News Van 582, Pony 413, Rumpo 440, Sadler 543, Tug 583, Walton 478, Yosemite 554.

**Lowriders** (`VT8`, 7 modelos): Blade 536, Broadway 575, Remington 534, Savanna 567, Slamvan 535, Tornado 576, Voodoo 412.

**Muscle cars** (`VT9`, 4 modelos): Buffalo 402, Clover 542, Phoenix 603, Sabre 475.

**Carreras** (`VT10`, 14 modelos): Banshee 429, Bloodring Banger 504, Bullet 541, Cheetah 415, Comet 480, Elegy 562, Hotring Racer 494, Hotring Racer A 502, Hotring Racer B 503, Infernus 411, Jester 559, Stratum 561, Sultan 560, Super GT 506. *(Hotring/Bloodring: agrupación aproximada — MTA los lista aparte como "race".)*

**Recreacional** (`VT11`, 11 modelos): Bandito 568, BF Injection 424, Caddy 457, Camper 483, Kart 571, Monster 444, Monster A 556, Monster B 557, Quad 471, Sandking 495, Vortex 539. *(Solapa con Todoterreno; es normal que MA repita modelos.)*

**Todoterreno** (`VT12`, 9 modelos): Landstalker 400, BF Injection 424, Monster 444, Rancher 489, Rancher Lure 505, Sandking 495, Bandito 568, Dune 573, Huntley 579. *(Agrupación aproximada; solapa con Recreacional y SUV.)*

**Aviones** (`VT13`, 11 modelos): Andromada 592, AT-400 577, Beagle 511, Cropduster 512, Dodo 593, Hydra 520, Nevada 553, Rustler 476, Shamal 519, Skimmer 460, Stuntplane 513.

**Barcos** (`VT14`, 10 modelos): Coastguard 472, Dinghy 473, Jetmax 493, Launch 595, Marquis 484, Predator 430, Reefer 453, Speeder 452, Squallo 446, Tropic 454.

**Helicópteros** (`VT15`, 9 modelos): Cargobob 548, Hunter 425, Leviathan 417, Maverick 487, News Chopper 488, Police Maverick 497, Raindance 563, Seasparrow 447, Sparrow 469.

### 6.3 Entradas especiales del FXT (nombres sueltos dentro de las categorías)

| FXT | Entrada | Modelo (ESTÁNDAR) | Nota |
|---|---|---|---|
| `DMG1` | glendale descompuesto | Glendale dañado 604 | Aparece bajo la sección 2-puertas en el FXT, pero el modelo es un 4-puertas dañado. Se deja en 4-puertas; si MA lo tenía en 2-puertas, se mueve. |
| `DMG2` | Demaged Salder | Sadler dañado 605 | En Vans. |
| `TNK1` | petrolero | Tanker 514 | En Camiones pesados (duplicado destacado). |
| `CMN1` | camion de cemento | Cement Truck 524 | En Camiones pesados (duplicado destacado). |
| `BRVAN` | Berkley's RC Van | 459 | En Vans. |
| `LAND` | Landstalker | 400 | En Todoterreno. |
| `NEWSC` | Helicoptero | News Chopper 488 | En Helicópteros (duplicado destacado). |

### 6.4 Modelos sin categoría asignada en esta reconstrucción

Unos ~20 modelos de `vehicles.ide` no caen con claridad en ninguna de las 15 categorías de MA: los SUV (Perennial 404, Regina 479, Romero 442, Solair 458), Hotknife 434, los RC (RC Bandit 441, RC Baron 464, RC Goblin 501, RC Raider 465, RC Tiger 564), los remolques (606–611, 435, 450, 591, 594) y los especiales (Rhino ya está en Gobierno; Hydra en Aviones). **No se inventó una categoría para ellos:** en v0.1 se decide si van en Todoterreno / Recreacional o si MA simplemente no los tenía. Hay que revisarlo con el vídeo o en el teléfono.

**Implementación del spawn:** `RequestModel(id)` → esperar carga → `CVehicle::CreateVehicle(id, pos)` delante del jugador o con CJ dentro según `SPWM1`/`SPWM2` → `CWorld::Add(vehicle)`. Símbolos 2.10 a localizar. Los remolques (606–611) no se generan como vehículo conducible normal: se excluyen del spawn en v0.1 salvo que Daniel los pida.

---

## 7. Teletransporte — núcleo v0.1

FXT: `MATE0 Teletransportacion`, `MATE1`–`MATE5`. **Los 95 interiores (`MAINT1`–`MAINT93`) quedan FUERA de la v0.1** (ver §10).

| FXT | Destino | X | Y | Z | Interior | Origen |
|---|---|---|---|---|---|---|
| `MATE2` | Los Santos (Grove Street, casa de CJ) | 2495.0 | -1678.0 | 13.0 | 0 | PUBLICADO (código GameShark de teletransporte a Grove Street, decodificado) |
| `MATE3` | San Fierro (Cluckin' Bell) | -1808.69 | 942.0 | 25.0 | 0 | PUBLICADO (código GameShark de teletransporte a SF) |
| `MATE4` | Las Venturas (Pizza Stack) | 2365.0 | 2060.0 | 10.8 | 0 | PUBLICADO (código GameShark de teletransporte a LV) |
| `MATE5` | Liberty City (Marco's Bistro, Saint Mark's) | -794.91 | 493.36 | 1376.20 | **1** | PUBLICADO (foro SA-MP; interior 1, ver nota) |
| `MATE1` | Al marcador | — | — | — | — | Ver nota |

**Notas de teletransporte (importantes para v0.1):**

- **Ninguna de estas coordenadas salió del .csa de MA.** Son puntos publicados y seguros (calles / restaurantes, no dentro de paredes). El destino exacto que usaba MA ("Los Santos" podía ser Grove, el ayuntamiento o el aeropuerto) **no se pudo verificar**. En la prueba de v0.1 hay que confirmar que cada punto cae en calle y no dentro de un edificio, y ajustar si hace falta.
- **Liberty City es un interior, no una ciudad normal.** Está en el interior 1, a Z ≈ 1376, muy por encima del mapa. **Si se teletransporta sin poner interior = 1, CJ cae al vacío / no se ve nada.** La implementación debe poner `SetPlayerInterior(1)` + la XYZ de arriba, y el ángulo ~0°. Punto alternativo (fuera del bistro, Saint Mark's): -756.20, 500.96, 1371.80, interior 1 (GTAForums).
- **Falta el regreso:** el FXT no trae "volver a San Andreas". Si Daniel se va a Liberty City, necesita un botón de vuelta (propuesta v0.1: al usar Liberty City, el menú ofrece "Volver a Los Santos" → Grove Street). Sin esto, el jugador queda atrapado en el interior 1.
- **"Al marcador" (`MATE1`):** teletransporta al marcador que el jugador puso en el mapa. **Falta el símbolo en 2.10** para leer la posición del marcador objetivo (`CRadar` / blip objetivo). En v0.1: si no hay marcador puesto, mostrar "Pon un marcador en el mapa"; si no se encuentra el símbolo en la RE, esta función queda como pendiente y se marca en el menú, no se finge que funciona.
- **Si CJ va en vehículo:** el teletransporte debe mover también el vehículo (o sacarlo de él). Decisión de implementación: mover jugador + vehículo juntos si va conduciendo; si no, solo al jugador. A confirmar en la prueba.
- **Altura Z:** las Z de arriba son de suelo (13.0 / 25.0 / 10.8). Al implementar, conviene sumar +1.0 a Z para no aparecer dentro del suelo.

---

## 8. Config.ini original — qué se hereda y qué no

Archivo: `copiar dentro de files/M Akmarullah/Config.ini`. No es código, son defaults del menú CLEO original.

| Sección | Valor original | Para v0.1 (.so) |
|---|---|---|
| `[Main] bEnable = 1` | Trainer activado | El .so siempre activo; el menú se abre/cierra con su botón propio (no toque 2 y 7 como CLEO). |
| `[Position] Posx = -65.0, posy = 4.0` | Posición del menú CLEO | No aplica: el menú ImGui se posiciona solo (patrón TrueMenu). |
| `[Color]` Interfaz 0,100,200,200; fondo 0,0,0,100; selección 255,255,255,150; texto 255,255,255,255 | Colores azul/negro/blanco | Se hereda como tema por defecto del menú ImGui (azul 0,100,200). |
| `[Font]` Título estilo 4, menú estilo 2 | Fuentes del juego | No aplica en ImGui (se usa la fuente del mod, como TrueMenu). |
| `[Player Mod] bGodMode = 1, bSprint = 1` | Dios y sprint ON al arrancar | **Propuesta: default OFF en v0.1** (ver §1). Daniel decide. |
| `[Ped Trafik] iPed = -1, iTrafik = -1` | Densidad peatones/tráfico (-1 = off) | Fuera de v0.1 (es `MAPO23`, no núcleo). |
| `[Camera Zoom] iCameraZoom = 70, iCameraLock = 0` | Zoom de cámara 70 | Fuera de v0.1 (`MAPO24`). |
| `[Vehicle Mod] bGodMode = 1, bCarHeavy = 1, bStayOnBike = 1` | Dios/pesado/quedarse en bici ON | Dios y pesado: en v0.1 como toggles, **propuesta default OFF**. "Quedarse en bici" fuera de v0.1. |
| `[SpeedMeter] bEnable = 1` | Velocímetro ON | Fuera de v0.1 (`MAVEH4`). |
| `[Neon] bEnable = 1, bFlash = 0, fNeonSize = 3.0`, color 0,100,200 | Neón ON | Fuera de v0.1 (`MAVEH2`). |

---

## 9. Por qué no se pudo descompilar el .csa (dicho plainly)

1. `MA-Trainer 7.csa` es **bytecode SCM compilado** (481.300 bytes), sin fuente. Solo hay 7 tramos de texto legible ≥30 caracteres en todo el archivo; el resto es binario. La única cabecera legible es el comentario del autor.
2. La herramienta que descompila estos archivos es **Sanny Builder (Seemann), solo para Windows**; no hay versión Linux ni CLI disponible en esta VM. Se buscó y se confirmó que no hay descompilador SCM de línea de comandos instalable aquí.
3. Se intentó un escaneo de floats en el bytecode (triples XYZ plausibles): salieron 107 triples, pero casi todos son **falsos positivos** (bytes de opcode interpretados como float, p. ej. valores repetidos 33.76 / 49.08 / 193.30 que son parámetros, no coordenadas). Ningún triple se pudo atribuir con seguridad a un destino de teletransporte. No se usó ninguno.
4. `MA-Modification.csa` sí trae su fuente descompilada incrustada (2.859 líneas, SASCM.ini 2013), pero es otro script (modificación de coches) y no contiene el menú principal.
5. Consecuencia: **todo lo numérico de este documento es estándar del juego o publicado, no de MA.** La única forma de recuperar los valores exactos de MA sería descompilar con Sanny Builder en Windows o probar el CLEO original en el teléfono y anotar qué hace cada opción. Para v0.1 no hace falta: se implementa con los datos estándar y se corrige lo que la prueba del teléfono diga.

---

## 10. Fuera de v0.1 — interiores (95, NO extraídos en detalle)

`MAINT1`–`MAINT93` + `MAINT0 Interior`: 24-7 (×5), No Man's Land, ShaMAl, Plane Cargo, casas, Airport Interior, Ammu-Nation (×5), Jefferson Motel, Inside Track Betting, Sex Shop, Sindacco Abattoir, Zero's RC Shop, gasolineras, Catigula's Basement, tiendas (Binco, Didier Sachs, Pro-Laps, Sub Urban, Victim, Zip), Club, Bar, Wardrobe, Lil' Probe Inn, restaurantes (×3), The Welcome Pump, Burger Shot, Cluckin' Bell, Pizza Stack, Rusty Brown's Donuts, habitaciones de novias (Denise, Katie, Helena, Michelle, Barbara, Millie), Generator Hall, Planning Department, Inside Area 69, CJ House, gimnasios (Ganton, Cobra Marital Arts, Below The Belt), casas (Madd Dogg, OG Loc, Ryder, Sweet), Crack Factory, Strip Clubs (×3), Fanny Batter's, Brothel, Jizzy Pleasure Domes, Liberty City Bar, Vagos Gang House, Colonel Fuhrberger's, Crack Den, Warehouses (×2), Safe House, Abandoned AC Tower, barberías (×3), Tattoo Parlors (×3), LSPD/SFPD/LVPD HQ, Driving School, estadios (Race, War, Dirt Track ×2), Whitewood Warehouse, Atrium, Bike School, SF Garage.

Cada interior necesita **XYZ + interior ID** (los interiores están en mundos paralelos, a gran altura, como Liberty City). **Ninguna coordenada de interior está en el FXT y ninguna se pudo sacar del .csa.** Van en la fase 2, con su propia tabla, desde la lista estándar de interiores de GTA SA.

---

## 11. Qué falta para implementar cada función del núcleo

Checklist para el programador (el .cpp viene después, con el repo creado por Daniel):

| Función | Dato listo | Falta |
|---|---|---|
| Personaje: salud, chaleco, dinero ±100k | ✅ Valores en FXT | Símbolos 2.10: `FindPlayerPed`, `m_fHealth`, `m_fArmour`, dinero del jugador |
| Personaje: modo dios, sprint, nunca hambriento | ⚠️ Efecto en FXT, sin valor | Símbolos/flags en 2.10; stat de hambre sin localizar; decidir defaults (OFF propuestos) |
| Personaje: super salto / super golpe | ⚠️ Solo el nombre | **Valores (multiplicadores) sin fuente.** Probar en teléfono y ajustar. |
| Personaje: dinero mín./máx. | ⚠️ Solo el nombre | **Valores mín./máx. sin fuente.** Propuesta: $0 / $999.999.999; confirmar. |
| Vehículos: generar (15 categorías) | ✅ 184 modelos (ESTÁNDAR) | Símbolos 2.10: `RequestModel`, `CVehicle::CreateVehicle`, `CWorld::Add`; confirmar pertenencia de cada modelo a su categoría en el teléfono; decidir los ~20 modelos sin categoría |
| Vehículos: dios / no quemarse / reparar / pesado | ⚠️ Efecto en FXT | Símbolos 2.10 (`CVehicle::m_fHealth`, `Fix()`); **multiplicador de "pesado" sin fuente** (probar ×3–×5) |
| Armas: 42 armas | ✅ IDs + modelos (ESTÁNDAR) | Símbolos 2.10: `GiveWeapon`; confirmar "Bomba" = detonador (40) en el teléfono |
| Armas: packs 1–4 | ⚠️ Packs 1–3 = sets del juego; **pack 4 sin fuente** | **Daniel elige el contenido del pack 4** (propuesta en §5.2) |
| Armas: sin recarga, habilidad, remover | ✅ Efecto en FXT | Símbolo de munición infinita en 2.10; valores de habilidad 0/1/2 (estándar) |
| Búsqueda: nunca / bloquear / nivel | ✅ Rango 0–6 | Símbolos 2.10 (`CWanted`); confirmar qué hace "Bloquear" en el teléfono |
| Teletransporte: 4 ciudades | ✅ XYZ publicadas | Confirmar en el teléfono que caen en calle; botón "volver" desde Liberty City; símbolo del marcador para `MATE1` |
| Teletransporte: al marcador | ❌ Sin símbolo | **RE pendiente:** símbolo 2.10 de la posición del marcador objetivo |
| Tiempo: presets, hora/min | ✅ Horas en FXT | Símbolos `CClock` en 2.10; mapeo día→número sin verificar; aclarar MATI8 vs MATI9 |
| Clima: 24 climas | ✅ IDs 0–22 (ESTÁNDAR) | Símbolo `CWeather` en 2.10; decidir `MAWE24 "local"` (propuesta: quitar forzado) |
| General | — | Repo `Gomezsl/MATrainer-aml-mod` (lo crea Daniel); permiso de M. Akmarullah para publicar; prueba en el teléfono de cada función |

**Conteo final:** ~100 ítems de menú del núcleo verificados en el FXT; ~250 datos (IDs, modelos, coordenadas, valores) reunidos; **0 de esos datos numéricos verificados en el .csa** (ver §9); **8 datos sin fuente** que necesitan decisión o prueba en el teléfono: contenido del pack 4, "Bomba" (detonador), dinero mín./máx., multiplicadores de super salto / super golpe / pesado, qué hace "Bloquear" búsqueda, MAWE24 "local", y el símbolo del marcador.
