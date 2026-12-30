# Silakka Mod / Silakka View – Firmware ZMK

[English](../../README.md) · [简体中文](README.zh-CN.md) · [日本語](README.ja.md) · [Deutsch](README.de.md) · [Français](README.fr.md) · **Español** · [Português (Brasil)](README.pt-BR.md) · [한국어](README.ko.md) · [Italiano](README.it.md) · [Русский](README.ru.md) · [Polski](README.pl.md)

`main` corresponde a Silakka Mod R2 (2026-11-07), con 54 teclas MX, un mando de cinco direcciones a la izquierda y un EC11 pulsable a la derecha. Usa controladores compatibles con nice!nano v2. La mitad derecha se conecta al ordenador por USB o Bluetooth. La placa original usa la rama [`old`](https://github.com/PandaKBLab/silakka-view-zmk-config/tree/old).

[Distribución predeterminada](#default-keymap) · [Descarga e instalación](#download-firmware) · [Edición con Studio](#studio)

<a name="download-firmware"></a>

## Descarga e instalación

Abre una compilación correcta de `main` en Actions y descarga `silakka-view-firmware`. Pulsa dos veces Reset en cada controlador y copia su UF2 a la unidad que aparece. Estas son las imágenes completas. El panel táctil es opcional. [Compilaciones en Actions](https://github.com/PandaKBLab/silakka-view-zmk-config/actions/workflows/build.yml?query=branch%3Amain+is%3Asuccess)

- Izquierda — `silakka-mod-left-full.uf2`
- Derecha — `silakka-mod-right-full.uf2`

| Variante | Acción |
| --- | --- |
| `core` | Teclas, mando de cinco direcciones y codificador |
| `rgb` | Añade RGB |
| `display-rgb` | Añade Color View y RGB |
| `tps-rgb` | Añade TPS43 y RGB |
| `full` | Añade Color View, TPS43 y RGB |

Las actualizaciones normales conservan las asignaciones y los emparejamientos. Para borrarlos, instala `silakka-mod-settings-reset.uf2` y luego vuelve a instalar las imágenes normales.

<a name="studio"></a>

## Edición con Studio

Conecta la mitad derecha mediante un cable USB de datos. Selecciona el puerto serie en ZMK Studio o en el editor de teclas de DYA Studio, edita y guarda. La edición está desbloqueada. Restore Stock Settings en ZMK Studio restaura la configuración de fábrica. [ZMK Studio](https://zmk.studio/) · [DYA Studio](https://studio.dya.cormoran.works/keymap)

Usa un solo editor a la vez. DYA permite configurar hasta 8 combinaciones, 8 macros y 16 acciones Tap Dance, además de los dos sentidos de giro del mando en cada capa. Reserva las teclas de pulgar Espacio y Enter para cambiar el tema.

<a name="default-keymap"></a>

## Distribución predeterminada

La capa base es QWERTY y las ocho capas están configuradas. Los diagramas muestran las 54 teclas, los cinco contactos del mando izquierdo y la pulsación del codificador derecho.

### Inicio rápido

| Acción | Teclas |
| --- | --- |
| Teclas de función | Mantén Fn, la tecla central del pulgar derecho, y pulsa la posición de la fila superior. |
| Escribir símbolos | Mantén Fn y Q izquierda, y pulsa un símbolo. |
| Mover el cursor | Mantén Fn y W izquierda. Usa I/J/K/L en la mitad derecha para arriba/izquierda/abajo/derecha. |
| Usar el teclado numérico | Mantén Fn y E izquierda y usa el teclado numérico derecho. |
| Elegir un perfil Bluetooth | Mantén Fn y T izquierda, y pulsa 1–5 a la izquierda. |
| Preferir USB o Bluetooth | Mantén Fn y T izquierda, y pulsa 6 para USB o 7 para Bluetooth a la derecha. |
| Encender o apagar RGB | Mantén Fn y R izquierda, y pulsa LCtrl, en el extremo exterior de la fila central izquierda. |
| Entrar o salir del modo de juego | Mantén Fn y pulsa G izquierda para entrar. Pulsa la tecla central del pulgar derecho para salir. |

[0 · Base (QWERTY)](#layer-0) · [1 · Función](#layer-1) · [2 · Símbolos](#layer-2) · [3 · Navegación](#layer-3) · [4 · Teclado numérico](#layer-4) · [5 · Multimedia y RGB](#layer-5) · [6 · Bluetooth y ajustes](#layer-6) · [7 · Juego](#layer-7) · [Combinaciones](#combos) · [Macros](#macros)

`Hold Lx` activa la capa mientras se mantiene pulsada la tecla. El cian señala controles de capa, el violeta RGB y `—` una posición sin asignar. ↻ y ↺ indican el sentido del codificador.

<a name="layer-0"></a>

### 0 · Base (QWERTY)

Activa al encender. Los modificadores tienen teclas independientes.

![Base (QWERTY) · 0](../keymap/layer-0.svg)

<a name="layer-1"></a>

### 1 · Función

Mantén Fn, la tecla central del pulgar derecho.

![Función · 1](../keymap/layer-1.svg)

<a name="layer-2"></a>

### 2 · Símbolos

Mantén Fn y Q izquierda. Los símbolos corresponden a QWERTY estadounidense en el ordenador.

![Símbolos · 2](../keymap/layer-2.svg)

<a name="layer-3"></a>

### 3 · Navegación

Mantén Fn y W izquierda.

![Navegación · 3](../keymap/layer-3.svg)

<a name="layer-4"></a>

### 4 · Teclado numérico

Mantén Fn y E izquierda. Enter del pulgar derecho pasa a ser el 0 numérico.

![Teclado numérico · 4](../keymap/layer-4.svg)

<a name="layer-5"></a>

### 5 · Multimedia y RGB

Mantén Fn y R izquierda. Las seis teclas violetas quedan sin asignar en `core`.

![Multimedia y RGB · 5](../keymap/layer-5.svg)

<a name="layer-6"></a>

### 6 · Bluetooth y ajustes

Mantén Fn y T izquierda. Retroceso borra el emparejamiento del perfil actual.

![Bluetooth y ajustes · 6](../keymap/layer-6.svg)

<a name="layer-7"></a>

### 7 · Juego

Mantén Fn y pulsa G izquierda. Pulsa la tecla central del pulgar derecho para volver.

![Juego · 7](../keymap/layer-7.svg)

<a name="combos"></a>

## Combinaciones

Mantén pulsadas a la vez las teclas de pulgar Espacio + Enter y pulsa Izquierda o Derecha del mando de cinco direcciones para recorrer los seis [temas Color View](https://pandakblab.github.io/color-view/) en ambas pantallas conectadas. La selección se guarda. Las teclas individuales mantienen su función; la combinación no envía Espacio, Enter ni flechas. Hay dos imágenes de diagnóstico USB para los problemas de conexión.

<a name="macros"></a>

## Macros

La configuración predeterminada carece de macros ZMK.

## Otros controles y periféricos

En QWERTY, el mando izquierdo envía las flechas y Enter. El codificador derecho controla el volumen y su pulsación silencia. Con ajustes nuevos, RGB se enciende al 18 %. Los valores guardados tienen prioridad. La pantalla izquierda muestra el enlace entre mitades y su batería, y la derecha la conexión al equipo y su batería. Los dos pandas se animan en sincronía. La izquierda indica el número y el nombre de la capa activa y la derecha, la velocidad en WPM. Actualiza las dos mitades juntas. TPS43 admite toques, arrastre con pulsación prolongada y desplazamiento con dos dedos.

[Hardware y conexiones](../hardware.md) · [MIT](../../LICENSE)

## Reposo y suspensión profunda

- Tras **30 segundos** sin entrada en ninguna de las mitades conectadas, se detienen ambas animaciones. Las pantallas conservan su imagen fija, se apaga el RGB y Bluetooth sigue conectado.
- Tras **3 horas** sin entrada, la mitad derecha entra en suspensión profunda si funciona con batería. Antes de suspenderse, cada mitad borra su pantalla, si está instalada, y corta la alimentación de los periféricos. La izquierda espera unos cinco segundos tras perder el enlace para dar tiempo a que se restablezca y entra en suspensión cuando se cumple su propio plazo de inactividad.
- Pulsa primero una tecla en la mitad derecha y, si la izquierda también está suspendida, pulsa una tecla en ella. Espera a que Bluetooth se reconecte. La mitad derecha alimentada por USB permanece activa, al igual que la izquierda mientras siga enlazada.
