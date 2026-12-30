# Silakka Mod / Silakka View – Firmware ZMK

[English](../../README.md) · [简体中文](README.zh-CN.md) · [日本語](README.ja.md) · [Deutsch](README.de.md) · [Français](README.fr.md) · [Español](README.es.md) · [Português (Brasil)](README.pt-BR.md) · [한국어](README.ko.md) · **Italiano** · [Русский](README.ru.md) · [Polski](README.pl.md)

`main` è per Silakka Mod R2 (2026-11-07), con 54 tasti MX, un selettore a cinque direzioni a sinistra e un EC11 con pulsante a destra. Usa controller compatibili con nice!nano v2. La metà destra si collega al computer via USB o Bluetooth. Il PCB originale usa il ramo [`old`](https://github.com/PandaKBLab/silakka-view-zmk-config/tree/old).

[Disposizione predefinita](#default-keymap) · [Download e installazione](#download-firmware) · [Modifica con Studio](#studio)

<a name="download-firmware"></a>

## Download e installazione

Apri una build `main` riuscita in Actions e scarica `silakka-view-firmware`. Premi Reset due volte su ciascun controller e copia il relativo UF2 nell’unità visualizzata. I file seguenti includono tutte le funzioni. Il touchpad è facoltativo. [Build di Actions](https://github.com/PandaKBLab/silakka-view-zmk-config/actions/workflows/build.yml?query=branch%3Amain+is%3Asuccess)

- Sinistra — `silakka-mod-left-full.uf2`
- Destra — `silakka-mod-right-full.uf2`

| Variante | Operazione |
| --- | --- |
| `core` | Tasti, selettore a cinque direzioni ed encoder |
| `rgb` | Aggiunge RGB |
| `display-rgb` | Aggiunge Color View e RGB |
| `tps-rgb` | Aggiunge TPS43 e RGB |
| `full` | Aggiunge Color View, TPS43 e RGB |

Un aggiornamento normale conserva le assegnazioni dei tasti e gli abbinamenti. Per cancellarli, installa `silakka-mod-settings-reset.uf2`, poi reinstalla i file normali.

<a name="studio"></a>

## Modifica con Studio

Collega la metà destra con un cavo USB dati. In ZMK Studio o nell’editor tasti di DYA Studio scegli la porta seriale della tastiera, modifica e salva. La modifica è abilitata senza sblocco. Restore Stock Settings in ZMK Studio ripristina la disposizione di fabbrica. [ZMK Studio](https://zmk.studio/) · [DYA Studio](https://studio.dya.cormoran.works/keymap)

Usa un solo editor alla volta. DYA permette di configurare fino a 8 combinazioni, 8 macro e 16 azioni Tap Dance, oltre ai due sensi di rotazione della manopola per ogni livello. Riserva la combinazione dei tasti Spazio e Invio sotto i pollici al cambio del tema.

<a name="default-keymap"></a>

## Disposizione predefinita

La base è QWERTY e tutti gli otto livelli sono configurati. I diagrammi mostrano i 54 tasti, i cinque contatti del selettore sinistro e il pulsante dell’encoder destro.

### Guida rapida

| Operazione | Tasti |
| --- | --- |
| Usare i tasti funzione | Tieni premuto Fn, il tasto centrale del pollice destro, e premi la posizione corrispondente della riga superiore. |
| Digitare simboli | Tieni premuti Fn e Q a sinistra, poi premi il simbolo. |
| Spostare il cursore | Tieni premuti Fn e W a sinistra. Usa I/J/K/L a destra per su/sinistra/giù/destra. |
| Usare il tastierino numerico | Tieni premuti Fn ed E a sinistra, poi usa il tastierino a destra. |
| Selezionare il profilo Bluetooth | Tieni premuti Fn e T a sinistra e premi 1–5 a sinistra. |
| Preferire USB o Bluetooth | Tieni premuti Fn e T a sinistra, poi premi 6 per USB o 7 per Bluetooth a destra. |
| Accendere o spegnere RGB | Tieni premuti Fn e R a sinistra, quindi premi LCtrl all’estremità della riga centrale sinistra. |
| Entrare o uscire dalla modalità gioco | Tieni premuto Fn e premi G a sinistra. Premi il tasto centrale del pollice destro per uscire. |

[0 · Base (QWERTY)](#layer-0) · [1 · Funzione](#layer-1) · [2 · Simboli](#layer-2) · [3 · Navigazione](#layer-3) · [4 · Tastierino numerico](#layer-4) · [5 · Media e RGB](#layer-5) · [6 · Bluetooth e impostazioni](#layer-6) · [7 · Gioco](#layer-7) · [Combinazioni](#combos) · [Macro](#macros)

`Hold Lx` attiva un livello mentre il tasto è premuto. Il ciano indica i comandi dei livelli, il viola quelli RGB e `—` le posizioni senza assegnazione. ↻ e ↺ indicano il verso dell’encoder.

<a name="layer-0"></a>

### 0 · Base (QWERTY)

Attivo all’accensione. I modificatori hanno tasti separati.

![Base (QWERTY) · 0](../keymap/layer-0.svg)

<a name="layer-1"></a>

### 1 · Funzione

Tieni premuto Fn, il tasto centrale del pollice destro.

![Funzione · 1](../keymap/layer-1.svg)

<a name="layer-2"></a>

### 2 · Simboli

Tieni premuti Fn e Q a sinistra. I simboli corrispondono al QWERTY statunitense del computer.

![Simboli · 2](../keymap/layer-2.svg)

<a name="layer-3"></a>

### 3 · Navigazione

Tieni premuti Fn e W a sinistra.

![Navigazione · 3](../keymap/layer-3.svg)

<a name="layer-4"></a>

### 4 · Tastierino numerico

Tieni premuti Fn ed E a sinistra. L’Invio del pollice destro diventa lo 0 del tastierino.

![Tastierino numerico · 4](../keymap/layer-4.svg)

<a name="layer-5"></a>

### 5 · Media e RGB

Tieni premuti Fn e R a sinistra. I sei tasti viola non sono assegnati su `core`.

![Media e RGB · 5](../keymap/layer-5.svg)

<a name="layer-6"></a>

### 6 · Bluetooth e impostazioni

Tieni premuti Fn e T a sinistra. Backspace rimuove l’abbinamento del profilo attivo.

![Bluetooth e impostazioni · 6](../keymap/layer-6.svg)

<a name="layer-7"></a>

### 7 · Gioco

Tieni premuto Fn e premi G a sinistra. Premi il tasto centrale del pollice destro per tornare.

![Gioco · 7](../keymap/layer-7.svg)

<a name="combos"></a>

## Combinazioni

Tieni premuti insieme Spazio + Invio e premi Sinistra o Destra sul selettore a cinque direzioni per scorrere i sei [temi Color View](https://pandakblab.github.io/color-view/) sui due schermi collegati. La scelta viene memorizzata. I tasti singoli mantengono la funzione; la combinazione non invia Spazio, Invio o frecce. Sono disponibili due immagini diagnostiche USB.

<a name="macros"></a>

## Macro

La configurazione predefinita non include macro ZMK.

## Altri comandi e periferiche

In QWERTY il selettore sinistro invia le frecce e Invio. L’encoder destro regola il volume e il suo pulsante disattiva l’audio. Con le impostazioni di fabbrica, RGB si accende al 18%. I valori salvati hanno priorità. Lo schermo sinistro mostra il collegamento tra le metà e la sua batteria. Lo schermo destro mostra il collegamento al computer e la sua batteria. I due panda sono sincronizzati. A sinistra compaiono numero e nome del livello attivo, a destra la velocità di digitazione in WPM. Aggiorna insieme le due metà. Il TPS43 supporta il tocco, il trascinamento dopo pressione prolungata e lo scorrimento a due dita.

[Hardware e cablaggio](../hardware.md) · [MIT](../../LICENSE)

## Standby e sospensione profonda

- Dopo **30 secondi** senza input da nessuna delle due metà collegate, entrambe le animazioni si fermano. I display mantengono l’immagine statica, l’RGB si spegne e il Bluetooth rimane connesso.
- Dopo **3 ore** senza input, la metà destra entra in sospensione profonda se va a batteria. Prima della sospensione, ciascuna metà cancella il display, se presente, e interrompe l’alimentazione delle periferiche. Dopo la perdita del collegamento, la metà sinistra lascia circa cinque secondi per la riconnessione e si sospende quando scade anche il proprio tempo di inattività.
- Premi prima un tasto sulla metà destra, poi uno sulla sinistra se anche quella metà è in sospensione profonda. Attendi la riconnessione Bluetooth. La metà destra alimentata tramite USB resta attiva, così come la metà sinistra collegata.
