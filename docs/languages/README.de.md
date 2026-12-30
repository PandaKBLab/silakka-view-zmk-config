# Silakka Mod / Silakka View – ZMK-Firmware

[English](../../README.md) · [简体中文](README.zh-CN.md) · [日本語](README.ja.md) · **Deutsch** · [Français](README.fr.md) · [Español](README.es.md) · [Português (Brasil)](README.pt-BR.md) · [한국어](README.ko.md) · [Italiano](README.it.md) · [Русский](README.ru.md) · [Polski](README.pl.md)

`main` ist für Silakka Mod R2 (2026-11-07) mit nice!nano-v2-kompatiblen Controllern, 54 MX-Tasten, einem Fünfwegeschalter links und einem EC11 mit Drucktaste rechts. Die rechte Hälfte verbindet sich per USB oder Bluetooth mit dem Computer. Die ursprüngliche Platine gehört zum Zweig [`old`](https://github.com/PandaKBLab/silakka-view-zmk-config/tree/old).

[Standardbelegung](#default-keymap) · [Download und Installation](#download-firmware) · [Mit Studio bearbeiten](#studio)

<a name="download-firmware"></a>

## Download und Installation

Öffne einen erfolgreichen `main`-Build in Actions und lade `silakka-view-firmware` herunter. Drücke Reset an jedem Controller zweimal und kopiere die passende UF2-Datei auf das eingeblendete Laufwerk. Die folgenden Dateien enthalten alle Funktionen. Das Touchpad ist optional. [Actions-Builds](https://github.com/PandaKBLab/silakka-view-zmk-config/actions/workflows/build.yml?query=branch%3Amain+is%3Asuccess)

- Links — `silakka-mod-left-full.uf2`
- Rechts — `silakka-mod-right-full.uf2`

| Variante | Aktion |
| --- | --- |
| `core` | Tasten, Fünfwegeschalter und Drehgeber |
| `rgb` | zusätzlich RGB |
| `display-rgb` | zusätzlich Color View und RGB |
| `tps-rgb` | zusätzlich TPS43 und RGB |
| `full` | zusätzlich Color View, TPS43 und RGB |

Ein normales Update behält Tastenbelegungen und Kopplungen. Wenn du beides löschen willst, verwende `silakka-mod-settings-reset.uf2` und installiere danach die regulären Dateien.

<a name="studio"></a>

## Mit Studio bearbeiten

Verbinde die rechte Hälfte über ein USB-Datenkabel. Wähle den seriellen Anschluss in ZMK Studio oder im Tastenbelegungseditor von DYA Studio und speichere deine Änderungen. Das Bearbeiten ist ohne Entsperren möglich. Restore Stock Settings in ZMK Studio stellt die Standardbelegung wieder her. [ZMK Studio](https://zmk.studio/) · [DYA Studio](https://studio.dya.cormoran.works/keymap)

Öffne immer nur einen Editor. In DYA kannst du bis zu 8 Tastenkombinationen, 8 Makros und 16 Tap-Dance-Aktionen anlegen und beide Drehrichtungen pro Ebene belegen. Lass die beiden Daumentasten für Leertaste und Eingabe für den Themenwechsel frei.

<a name="default-keymap"></a>

## Standardbelegung

QWERTY ist die Basisebene. Alle acht Ebenen sind belegt. Die Diagramme enthalten 54 Tasten, die fünf Kontakte des Fünfwegeschalters und die Drucktaste des Drehgebers.

### Schnellstart

| Aktion | Tasten |
| --- | --- |
| Funktionstasten | Mittlere rechte Daumentaste Fn halten und die entsprechende Taste der oberen Reihe drücken. |
| Symbole | Fn und linkes Q halten, dann das Symbol drücken. |
| Cursor bewegen | Fn und linkes W halten. Rechts I/J/K/L für hoch/links/runter/rechts verwenden. |
| Ziffernblock | Fn und linkes E halten und rechts den Ziffernblock verwenden. |
| Bluetooth-Profil wählen | Fn und linkes T halten, dann links 1–5 drücken. |
| USB oder Bluetooth bevorzugen | Fn und linkes T halten, dann rechts 6 für USB oder 7 für Bluetooth drücken. |
| RGB schalten | Fn und linkes R halten, dann links außen in der Grundreihe LCtrl drücken. |
| Spielebene ein- oder ausschalten | Mit gehaltenem Fn links G drücken. Zum Verlassen die mittlere rechte Daumentaste drücken. |

[0 · Basis (QWERTY)](#layer-0) · [1 · Funktion](#layer-1) · [2 · Symbole](#layer-2) · [3 · Navigation](#layer-3) · [4 · Ziffernblock](#layer-4) · [5 · Medien und RGB](#layer-5) · [6 · Bluetooth und Einrichtung](#layer-6) · [7 · Spielen](#layer-7) · [Tastenkombinationen](#combos) · [Makros](#macros)

`Hold Lx` aktiviert eine Ebene beim Halten. Cyan kennzeichnet Ebenensteuerung, Violett RGB und `—` unbelegte Tasten. ↻ und ↺ geben die Drehrichtung an.

<a name="layer-0"></a>

### 0 · Basis (QWERTY)

Beim Start aktiv. Modifikatortasten sind separat.

![Basis (QWERTY) · 0](../keymap/layer-0.svg)

<a name="layer-1"></a>

### 1 · Funktion

Die mittlere rechte Daumentaste Fn halten.

![Funktion · 1](../keymap/layer-1.svg)

<a name="layer-2"></a>

### 2 · Symbole

Fn und links Q halten. Die Symbole beziehen sich auf US-QWERTY am Computer.

![Symbole · 2](../keymap/layer-2.svg)

<a name="layer-3"></a>

### 3 · Navigation

Fn und links W halten.

![Navigation · 3](../keymap/layer-3.svg)

<a name="layer-4"></a>

### 4 · Ziffernblock

Fn und links E halten. Die rechte Enter-Daumentaste sendet Ziffernblock-0.

![Ziffernblock · 4](../keymap/layer-4.svg)

<a name="layer-5"></a>

### 5 · Medien und RGB

Fn und links R halten. Die sechs violetten Positionen sind in `core` unbelegt.

![Medien und RGB · 5](../keymap/layer-5.svg)

<a name="layer-6"></a>

### 6 · Bluetooth und Einrichtung

Fn und links T halten. Backspace löscht die aktuelle Bluetooth-Kopplung.

![Bluetooth und Einrichtung · 6](../keymap/layer-6.svg)

<a name="layer-7"></a>

### 7 · Spielen

Fn halten und links G drücken. Mit der mittleren rechten Daumentaste kommt man zurück.

![Spielen · 7](../keymap/layer-7.svg)

<a name="combos"></a>

## Tastenkombinationen

Halte die beiden Daumentasten Leertaste + Enter gleichzeitig und drücke Links oder Rechts am Fünfwegeschalter, um die sechs [Color-View-Themen](https://pandakblab.github.io/color-view/) auf beiden verbundenen Displays zu wechseln. Die Auswahl wird gespeichert. Einzeltasten funktionieren normal; die Kombination unterdrückt Leertaste, Enter und die Pfeiltasten. Bei Verbindungsfehlern stehen zwei USB-Diagnose-Images bereit.

<a name="macros"></a>

## Makros

Es sind keine ZMK-Makros vorkonfiguriert.

## Weitere Tasten und Geräte

Auf QWERTY sendet der linke Fünfwegeschalter Pfeiltasten und Enter. Der rechte Drehgeber regelt die Lautstärke, ein Druck schaltet stumm. Bei frischen Einstellungen startet RGB mit 18 %. Gespeicherte Einstellungen haben Vorrang. Links erscheinen die Verbindung zur rechten Hälfte und der lokale Akkustand. Rechts erscheinen die Hostverbindung und der rechte Akkustand. Die beiden Pandas laufen synchron. Links stehen die aktive Ebene und ihr Name, rechts die Tippgeschwindigkeit in WPM. Aktualisiere beide Hälften zusammen. TPS43 unterstützt Tippen, Ziehen nach Halten und Scrollen mit zwei Fingern.

[Hardware und Verdrahtung](../hardware.md) · [MIT](../../LICENSE)

## Bereitschaft und Tiefschlaf

- Nach **30 Sekunden** ohne Eingabe auf einer der verbundenen Hälften stoppen beide Animationen. Die Displays behalten ihr Standbild, RGB schaltet ab und Bluetooth bleibt verbunden.
- Nach **3 Stunden** ohne Eingabe geht die batteriebetriebene rechte Hälfte in den Tiefschlaf. Vor dem Einschlafen löscht jede Hälfte ihr vorhandenes Display und schaltet die Versorgung der Peripherie ab. Die linke Hälfte wartet nach dem Verbindungsabbruch noch etwa fünf Sekunden auf eine Wiederverbindung und schläft ein, sobald ihre eigene Leerlaufzeit erreicht ist.
- Zum Aufwecken zuerst rechts eine Taste drücken und bei Bedarf auch links eine Taste drücken. Anschließend auf die Bluetooth-Verbindung warten. Am USB-Anschluss bleibt die rechte Hälfte wach, ebenso die mit ihr verbundene linke Hälfte.
