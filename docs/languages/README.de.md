# Silakka Mod / Silakka View – ZMK-Firmware

[English](../../README.md) · [简体中文](README.zh-CN.md) · [日本語](README.ja.md) · **Deutsch** · [Français](README.fr.md) · [Español](README.es.md) · [Português (Brasil)](README.pt-BR.md) · [한국어](README.ko.md) · [Italiano](README.it.md) · [Русский](README.ru.md) · [Polski](README.pl.md)

`main` ist für Silakka Mod R2 (2026-11-07) mit nice!nano-v2-kompatiblen Controllern, 54 MX-Tasten, einem Fünfwegeschalter links und einem EC11 mit Drucktaste rechts. Die rechte Hälfte verbindet sich per USB oder Bluetooth mit dem Computer.

[Standardbelegung](#default-keymap) · [Download und Installation](#download-firmware) · [Mit Studio bearbeiten](#studio)

<a name="download-firmware"></a>

## Download und Installation

Öffne einen erfolgreichen `main`-Build in Actions und lade `silakka-view-firmware` herunter. Drücke Reset an jedem Controller zweimal und kopiere die passende UF2-Datei auf das eingeblendete Laufwerk. Die folgenden Dateien enthalten alle Funktionen. Das Touchpad ist optional. [Actions-Builds](https://github.com/PandaKBLab/silakka-view-zmk-config/actions/workflows/build.yml?query=branch%3Amain+is%3Asuccess)

- Links — `silakka-mod-left-full.uf2`
- Rechts — `silakka-mod-right-full.uf2`

Beide Full-Dateien funktionieren mit und ohne Zubehör. Das TPS43 wird beim Start erkannt. Der Bildschirmanschluss kann keine Anwesenheit melden. Bei leerer Buchse startet die Tastatur normal und sendet weiterhin Bilddaten.

Ein normales Update behält Tastenbelegungen und Kopplungen. Wenn du beides löschen willst, verwende `silakka-mod-settings-reset.uf2` und installiere danach die regulären Dateien.

<a name="studio"></a>

## Mit Studio bearbeiten

Verbinde die rechte Hälfte über ein USB-Datenkabel. Wähle den seriellen Anschluss in ZMK Studio oder im Tastenbelegungseditor von DYA Studio und speichere deine Änderungen. Das Bearbeiten ist ohne Entsperren möglich. Restore Stock Settings in ZMK Studio stellt die Standardbelegung wieder her. [ZMK Studio](https://zmk.studio/) · [DYA Studio](https://studio.dya.cormoran.works/keymap)

Öffne immer nur einen Editor. In DYA kannst du bis zu 8 Tastenkombinationen, 8 Makros und 16 Tap-Dance-Aktionen anlegen und beide Drehrichtungen pro Ebene belegen. Lass die beiden Daumentasten für Leertaste und Eingabe für den Themenwechsel frei.

<a name="default-keymap"></a>

## Standardbelegung

**GUI · LAlt · Space**　|　**Enter · Adjust · Del**

| [0 · QWERTY](../keymap/layer-0.svg) | ↑ ↓ ← → · Enter | RGB · Swirl · 18% |
| --- | --- | --- |
| [1 · Lower](../keymap/layer-1.svg) | Space (halten, 200 ms) | Symbole |
| [2 · Raise](../keymap/layer-2.svg) | Enter (halten, 200 ms) | Navigation und Bearbeitung · I/J/K/L · F1–F12 |
| [3 · Adjust](../keymap/layer-3.svg) | Adjust (KEY53 · MO 3) | Einstellungen · BT · RGB |
| [4](../keymap/layer-4.svg) · [5](../keymap/layer-5.svg) · [6](../keymap/layer-6.svg) · [7](../keymap/layer-7.svg) | Studio | Frei, transparent |

**Adjust**　1–5 → BT1–5 · 6 → USB · 7 → BLE · LShift → RGB · D/H → FX +/−

## Matrixtest

Alle Tasten loslassen und 100 ms warten. Diese vier Tasten innerhalb von 160 ms gemeinsam drücken und loslassen, um den Test zu starten oder zu beenden.

**Esc + Space + Enter + Backspace**

Links 27 Tasten und fünf Schalterpositionen prüfen. Rechts 27 Tasten prüfen, den Drehgeber drücken und in beide Richtungen drehen. Gelb bedeutet gedrückt, Grün geprüft. Nach dem Loslassen müssen beide Anzeigen DONE melden.

**LEFT 32/32** · **RIGHT 30/30** · [English](../../README.md#factory-matrix-test)

<a name="combos"></a>

## Tastenkombinationen

Halte die beiden Daumentasten Leertaste + Enter gleichzeitig und drücke Links oder Rechts am Fünfwegeschalter, um die sieben [Color-View-Themen](https://pandakblab.github.io/color-view/) auf beiden verbundenen Displays zu wechseln. Die Auswahl wird gespeichert. Einzeltasten funktionieren normal; die Kombination unterdrückt Leertaste, Enter und die Pfeiltasten.

<a name="macros"></a>

## Makros

Es sind keine ZMK-Makros vorkonfiguriert.

## Weitere Tasten und Geräte

Auf QWERTY sendet der linke Fünfwegeschalter Pfeiltasten und Enter. Der rechte Drehgeber regelt die Lautstärke, ein Druck schaltet stumm. Bei frischen Einstellungen startet RGB mit 18 %. Gespeicherte Einstellungen haben Vorrang. Links erscheinen die Verbindung zur rechten Hälfte und der lokale Akkustand. Rechts erscheinen die Hostverbindung und der rechte Akkustand. Neon Rally ist das Standardthema. Die Animationen laufen synchron. Links stehen die aktive Ebene und ihr Name, rechts die Tippgeschwindigkeit in WPM. Aktualisiere beide Hälften zusammen. TPS43 unterstützt Tippen, Ziehen nach Halten und Scrollen mit zwei Fingern.

[Hardware und Verdrahtung](../hardware.md) · [MIT](../../LICENSE)

## Bereitschaft und Tiefschlaf

- Nach **30 Sekunden** ohne Eingabe auf einer der verbundenen Hälften stoppen beide Animationen. Die Displays behalten ihr Standbild, RGB schaltet ab und Bluetooth bleibt verbunden.
- Nach **3 Stunden** ohne Eingabe geht die batteriebetriebene rechte Hälfte in den Tiefschlaf. Vor dem Einschlafen löscht jede Hälfte ihr vorhandenes Display und schaltet die Versorgung der Peripherie ab. Die linke Hälfte wartet nach dem Verbindungsabbruch noch etwa fünf Sekunden auf eine Wiederverbindung und schläft ein, sobald ihre eigene Leerlaufzeit erreicht ist.
- Zum Aufwecken zuerst rechts eine Taste drücken und bei Bedarf auch links eine Taste drücken. Anschließend auf die Bluetooth-Verbindung warten. Am USB-Anschluss bleibt die rechte Hälfte wach, ebenso die mit ihr verbundene linke Hälfte.
