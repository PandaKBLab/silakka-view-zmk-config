# Silakka Mod / Silakka View – Firmware ZMK

[English](../../README.md) · [简体中文](README.zh-CN.md) · [日本語](README.ja.md) · [Deutsch](README.de.md) · [Français](README.fr.md) · **Español** · [Português (Brasil)](README.pt-BR.md) · [한국어](README.ko.md) · [Italiano](README.it.md) · [Русский](README.ru.md) · [Polski](README.pl.md)

`main` corresponde a Silakka Mod R2 (2026-11-07), con 54 teclas MX, un mando de cinco direcciones a la izquierda y un EC11 pulsable a la derecha. Usa controladores compatibles con nice!nano v2. La mitad derecha se conecta al ordenador por USB o Bluetooth.

[Distribución predeterminada](#default-keymap) · [Descarga e instalación](#download-firmware) · [Edición con Studio](#studio)

<a name="download-firmware"></a>

## Descarga e instalación

Abre una compilación correcta de `main` en Actions y descarga `silakka-view-firmware`. Pulsa dos veces Reset en cada controlador y copia su UF2 a la unidad que aparece. Estas son las imágenes completas. El panel táctil es opcional. [Compilaciones en Actions](https://github.com/PandaKBLab/silakka-view-zmk-config/actions/workflows/build.yml?query=branch%3Amain+is%3Asuccess)

- Izquierda — `silakka-mod-left-full.uf2`
- Derecha — `silakka-mod-right-full.uf2`

Usa los archivos full con o sin accesorios. Al arrancar se detecta el TPS43. La pantalla solo recibe datos. Con el conector vacío, el teclado arranca y sigue enviando imágenes.

Las actualizaciones normales conservan las asignaciones y los emparejamientos. Para borrarlos, instala `silakka-mod-settings-reset.uf2` y luego vuelve a instalar las imágenes normales.

<a name="studio"></a>

## Edición con Studio

Conecta la mitad derecha mediante un cable USB de datos. Selecciona el puerto serie en ZMK Studio o en el editor de teclas de DYA Studio, edita y guarda. La edición está desbloqueada. Restore Stock Settings en ZMK Studio restaura la configuración de fábrica. [ZMK Studio](https://zmk.studio/) · [DYA Studio](https://studio.dya.cormoran.works/keymap)

Usa un solo editor a la vez. DYA permite configurar hasta 8 combinaciones, 8 macros y 16 acciones Tap Dance, además de los dos sentidos de giro del mando en cada capa. Reserva las teclas de pulgar Espacio y Enter para cambiar el tema.

<a name="default-keymap"></a>

## Distribución predeterminada

**GUI · LAlt · Space**　|　**Enter · Adjust · Del**

| [0 · QWERTY](../keymap/layer-0.svg) | ↑ ↓ ← → · Enter | RGB · Swirl · 18% |
| --- | --- | --- |
| [1 · Lower](../keymap/layer-1.svg) | Space (mantener, 200 ms) | Símbolos |
| [2 · Raise](../keymap/layer-2.svg) | Enter (mantener, 200 ms) | Navegación y edición · I/J/K/L · F1–F12 |
| [3 · Adjust](../keymap/layer-3.svg) | Adjust (KEY53 · MO 3) | Ajustes · BT · RGB |
| [4](../keymap/layer-4.svg) · [5](../keymap/layer-5.svg) · [6](../keymap/layer-6.svg) · [7](../keymap/layer-7.svg) | Studio | Reserva transparente |

**Adjust**　1–5 → BT1–5 · 6 → USB · 7 → BLE · LShift → RGB · D/H → FX +/−

## Prueba de matriz

Suelta todas las teclas y espera 100 ms. Para entrar o salir, pulsa estas cuatro teclas juntas en un intervalo de 160 ms y suéltalas.

**Esc + Space + Enter + Backspace**

A la izquierda, prueba 27 teclas y las cinco posiciones del interruptor. A la derecha, prueba 27 teclas, pulsa el mando y gíralo en ambos sentidos. El amarillo indica pulsación y el verde una prueba realizada. Al soltar todo, comprueba que ambas pantallas indiquen DONE.

**LEFT 32/32** · **RIGHT 30/30** · [English](../../README.md#factory-matrix-test)

<a name="combos"></a>

## Combinaciones

Mantén pulsadas a la vez las teclas de pulgar Espacio + Enter y pulsa Izquierda o Derecha del mando de cinco direcciones para recorrer los siete [temas Color View](https://pandakblab.github.io/color-view/) en ambas pantallas conectadas. La selección se guarda. Las teclas individuales mantienen su función; la combinación no envía Espacio, Enter ni flechas.

<a name="macros"></a>

## Macros

La configuración predeterminada carece de macros ZMK.

## Otros controles y periféricos

En QWERTY, el mando izquierdo envía las flechas y Enter. El codificador derecho controla el volumen y su pulsación silencia. Con ajustes nuevos, RGB se enciende al 18 %. Los valores guardados tienen prioridad. La pantalla izquierda muestra el enlace entre mitades y su batería, y la derecha la conexión al equipo y su batería. El tema predeterminado es Neon Rally, con animaciones sincronizadas. La izquierda indica el número y el nombre de la capa activa y la derecha, la velocidad en WPM. Actualiza las dos mitades juntas. TPS43 admite toques, arrastre con pulsación prolongada y desplazamiento con dos dedos.

[Hardware y conexiones](../hardware.md) · [MIT](../../LICENSE)

## Reposo y suspensión profunda

- Tras **30 segundos** sin entrada en ninguna de las mitades conectadas, se detienen ambas animaciones. Las pantallas conservan su imagen fija, se apaga el RGB y Bluetooth sigue conectado.
- Tras **3 horas** sin entrada, la mitad derecha entra en suspensión profunda si funciona con batería. Antes de suspenderse, cada mitad borra su pantalla, si está instalada, y corta la alimentación de los periféricos. La izquierda espera unos cinco segundos tras perder el enlace para dar tiempo a que se restablezca y entra en suspensión cuando se cumple su propio plazo de inactividad.
- Pulsa primero una tecla en la mitad derecha y, si la izquierda también está suspendida, pulsa una tecla en ella. Espera a que Bluetooth se reconecte. La mitad derecha alimentada por USB permanece activa, al igual que la izquierda mientras siga enlazada.
