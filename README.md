# MATrainer Android — v0.1.1-beta

MA Trainer 7.0 (CLEO, de M. Akmarullah) reescrito como plugin `.so` AML
táctil para GTA SA Android 2.10 (arm64). Menú ImGui en partida, sin CLEO.

**v0.1.1:** táctil corregido (el mapeo de `AND_TouchEvent` estaba al revés:
type 2 = pulsar, 3 = mover, 1/4 = soltar, como en ARCX/VHudRadio), botón
MA y panel siempre visibles (ya no dependen de que el tick detecte a CJ),
letra y botones más grandes.

**Crédito:** el MA Trainer 7.0 original es de **M. Akmarullah**.
Publicar esta adaptación requiere su permiso. Uso personal por ahora.

## Instalación

1. Compila en GitHub Actions (workflow `MATrainer Android v1`) y baja el
   artefacto `MATrainer` (`libMATrainer64.so`).
2. Copia `libMATrainer64.so` a la carpeta de mods AML del teléfono
   (la misma donde van los demás `.so`, p. ej. `Android/data/com.rockstargames.gtasa/files/aml/`).
3. Inicia el juego. El mod crea `MATrainer/MATrainer.ini` y
   `MATrainer/MATrainerLog.txt` junto a los archivos del juego.

## Uso

- En partida aparece un botón flotante azul **MA** arriba a la derecha
  (bajo la franja del dinero/reloj, para no tapar el minimapa ni los
  botones del juego). Tócalo para abrir el panel.
- Mientras el panel está abierto el juego queda en pausa
  (`CTimer::m_UserPause`) y los toques no llegan al juego. Tocar fuera
  del panel no cierra el juego ni el panel: ciérralo con el botón
  **MA** o con **Cerrar [X]**.
- El panel tiene secciones plegables: Personaje, Vehículos, Armas,
  Búsqueda, Teletransporte, Tiempo y Clima.

## Qué hace la v0.1 (núcleo)

- **Personaje:** salud llena, chaleco 100, modo dios (refill de salud y
  chaleco cada frame — NO usa el flag debug sin verificar), correr sin
  cansarse, dinero +$100000 / -$100000 / mín. $0 / máx. $999999999.
- **Vehículos:** generar por categoría (15 categorías, 184 modelos),
  delante de CJ o con CJ junto a la puerta del conductor ("Entrar y
  reemplazar"), reparar el vehículo actual, modo dios del vehículo.
- **Armas:** dar cualquiera de las 42 armas (munición 9999), packs 1–4,
  habilidad pobre/gangster/sicario, quitar todas las armas.
- **Búsqueda:** nunca buscado, bloquear búsqueda (congela el nivel
  actual), fijar nivel 0–6.
- **Teletransporte:** Los Santos (Grove St), San Fierro, Las Venturas,
  Liberty City (interior 1) con botón "Volver a Los Santos".
- **Tiempo:** presets 06:00/12:00/18:00/23:00, hora y minuto, detener
  tiempo, reloj rápido.
- **Clima:** los 23 climas (IDs 0–22) y "Local" (quita el clima forzado).

## Qué queda pendiente (filas apagadas en el panel)

- **Super salto / super golpe:** sin multiplicador verificado. No se
  inventó ningún efecto.
- **Nunca hambriento:** stat de hambre sin verificar en 2.10.
- **Nunca quemarse / Pesado (vehículo):** sin símbolo directo.
- **Sin recarga:** sin símbolo de munición infinita en 2.10.
- **Al marcador:** el símbolo del marcador no está confirmado en 2.10
  (la fila no finge que funciona).
- **"Entrar y reemplazar":** `CPed::WarpPedIntoVehicle` **no existe** en
  libGTASA.so 2.10 (verificado por `nm -D`). El modo genera el vehículo
  y deja a CJ junto a la puerta del conductor; entra con el botón del
  juego.
- **Dinero (`CPlayerInfo::Score` @0xF0):** inferido por layout, sin
  probar en vivo. El log registra el valor antes/después de cada cambio.
- **Detener tiempo / reloj rápido** (vía `ms_nMillisecondsPerGameMinute`
  = 0 / 100) y **Liberty City** (`m_areaCode` @0x4B + `CGame::currArea`
  = 1): candidatos del RE, sin probar en teléfono.
- **Día de la semana** y **nivel máximo de búsqueda**: fuera de la v0.1.
- **Pack 4 de armas:** contenido propuesto (especiales: dildos,
  vibrador, flores, caña, visión nocturna, infrarrojo, paracaídas,
  cámara, detonador, Minigun), porque el original no lo define en el
  `.fxt` y el `.csa` no se pudo descompilar.
- Los 95 interiores, cambiar personaje, ropa/tatuajes, neón y
  velocímetro van en fases posteriores.

## Prueba en teléfono (antes de dar nada por hecho)

1. Botón MA visible en partida; abrir/cerrar pausa y reanuda el juego.
2. Dar un arma (p. ej. Deagle, ID 24) y quitarla con "Quitar todas".
3. Dinero +$100000: mirar el HUD y el log (antes/después).
4. Modo dios: recibir daño y comprobar que la salud se mantiene.
5. Generar un vehículo (p. ej. Landstalker, 400) delante y con
   "Entrar y reemplazar".
6. Teletransporte a Grove Street y a Liberty City (y volver).
7. Clima lluvia (ID 8), hora 12:00, nivel de búsqueda 0.
8. Mandar `MATrainer/MATrainerLog.txt` si algo no hace lo que dice.

## Archivos

- `MATrainer.cpp` — todo el mod (ImGui + hooks + acciones).
- `Android.mk` / `Application.mk` — build NDK (arm64-v8a, android-24).
- `.github/workflows/build.yml` — GitHub Actions.
- `DATOS-NUCLEO.md` — tablas del núcleo (vehículos, armas, climas).
- `RE-SIMBOLOS-2.10.md` — símbolos verificados en libGTASA.so 2.10
  (única fuente de símbolos/offsets; no se usan offsets de PC 1.0).
