# Silakka Mod / Silakka View – Firmware ZMK

[English](../../README.md) · [简体中文](README.zh-CN.md) · [日本語](README.ja.md) · [Deutsch](README.de.md) · [Français](README.fr.md) · [Español](README.es.md) · [Português (Brasil)](README.pt-BR.md) · [한국어](README.ko.md) · **Italiano** · [Русский](README.ru.md) · [Polski](README.pl.md)

`main` è per Silakka Mod R2 (2026-11-07), con 54 tasti MX, un selettore a cinque direzioni a sinistra e un EC11 con pulsante a destra. Usa controller compatibili con nice!nano v2. La metà destra si collega al computer via USB o Bluetooth.

[Disposizione predefinita](#default-keymap) · [Download e installazione](#download-firmware) · [Modifica con Studio](#studio)

<a name="download-firmware"></a>

## Download e installazione

Apri una build `main` riuscita in Actions e scarica `silakka-view-firmware`. Premi Reset due volte su ciascun controller e copia il relativo UF2 nell’unità visualizzata. I file seguenti includono tutte le funzioni. Il touchpad è facoltativo. [Build di Actions](https://github.com/PandaKBLab/silakka-view-zmk-config/actions/workflows/build.yml?query=branch%3Amain+is%3Asuccess)

- Sinistra — `silakka-mod-left-full.uf2`
- Destra — `silakka-mod-right-full.uf2`

Usa i file full anche senza accessori. Il TPS43 viene rilevato all’avvio. Il display può solo ricevere dati. Con il connettore vuoto la tastiera si avvia e continua a inviare le immagini.

Un aggiornamento normale conserva le assegnazioni dei tasti e gli abbinamenti. Per cancellarli, installa `silakka-mod-settings-reset.uf2`, poi reinstalla i file normali.

<a name="studio"></a>

## Modifica con Studio

Collega la metà destra con un cavo USB dati. In ZMK Studio o nell’editor tasti di DYA Studio scegli la porta seriale della tastiera, modifica e salva. La modifica è abilitata senza sblocco. Restore Stock Settings in ZMK Studio ripristina la disposizione di fabbrica. [ZMK Studio](https://zmk.studio/) · [DYA Studio](https://studio.dya.cormoran.works/keymap)

Usa un solo editor alla volta. DYA permette di configurare fino a 8 combinazioni, 8 macro e 16 azioni Tap Dance, oltre ai due sensi di rotazione della manopola per ogni livello. Riserva la combinazione dei tasti Spazio e Invio sotto i pollici al cambio del tema.

<a name="default-keymap"></a>

## Disposizione predefinita

**GUI · LAlt · Space**　|　**Enter · Adjust · Del**

| [0 · QWERTY](../keymap/layer-0.svg) | ↑ ↓ ← → · Enter | RGB · Swirl · 18% |
| --- | --- | --- |
| [1 · Lower](../keymap/layer-1.svg) | Space (tenere premuto, 200 ms) | Simboli |
| [2 · Raise](../keymap/layer-2.svg) | Enter (tenere premuto, 200 ms) | Navigazione e modifica · I/J/K/L · F1–F12 |
| [3 · Adjust](../keymap/layer-3.svg) | Adjust (KEY53 · MO 3) | Impostazioni · BT · RGB |
| [4](../keymap/layer-4.svg) · [5](../keymap/layer-5.svg) · [6](../keymap/layer-6.svg) · [7](../keymap/layer-7.svg) | Studio | Riserva trasparente |

**Adjust**　1–5 → BT1–5 · 6 → USB · 7 → BLE · LShift → RGB · D/H → FX +/−

## Test della matrice

Rilascia tutti i tasti e aspetta 100 ms. Per entrare o uscire premi i quattro tasti insieme entro 160 ms e rilasciali.

**Esc + Space + Enter + Backspace**

A sinistra verifica i 27 tasti e le cinque posizioni del selettore. A destra verifica i 27 tasti, premi la manopola e ruotala in entrambi i sensi. Il giallo indica un tasto premuto e il verde uno già verificato. Al rilascio entrambi gli schermi devono indicare DONE.

**LEFT 32/32** · **RIGHT 30/30** · [English](../../README.md#factory-matrix-test)

<a name="combos"></a>

## Combinazioni

Tieni premuti insieme Spazio + Invio e premi Sinistra o Destra sul selettore a cinque direzioni per scorrere i sette [temi Color View](https://pandakblab.github.io/color-view/) sui due schermi collegati. La scelta viene memorizzata. I tasti singoli mantengono la funzione; la combinazione non invia Spazio, Invio o frecce.

<a name="macros"></a>

## Macro

La configurazione predefinita non include macro ZMK.

## Altri comandi e periferiche

In QWERTY il selettore sinistro invia le frecce e Invio. L’encoder destro regola il volume e il suo pulsante disattiva l’audio. Con le impostazioni di fabbrica, RGB si accende al 18%. I valori salvati hanno priorità. Lo schermo sinistro mostra il collegamento tra le metà e la sua batteria. Lo schermo destro mostra il collegamento al computer e la sua batteria. Il tema predefinito è Neon Rally, con animazioni sincronizzate. A sinistra compaiono numero e nome del livello attivo, a destra la velocità di digitazione in WPM. Aggiorna insieme le due metà. Il TPS43 supporta il tocco, il trascinamento dopo pressione prolungata e lo scorrimento a due dita.

[Hardware e cablaggio](../hardware.md) · [MIT](../../LICENSE)

## Standby e sospensione profonda

- Dopo **30 secondi** senza input da nessuna delle due metà collegate, entrambe le animazioni si fermano. I display mantengono l’immagine statica, l’RGB si spegne e il Bluetooth rimane connesso.
- Dopo **3 ore** senza input, la metà destra entra in sospensione profonda se va a batteria. Prima della sospensione, ciascuna metà cancella il display, se presente, e interrompe l’alimentazione delle periferiche. Dopo la perdita del collegamento, la metà sinistra lascia circa cinque secondi per la riconnessione e si sospende quando scade anche il proprio tempo di inattività.
- Premi prima un tasto sulla metà destra, poi uno sulla sinistra se anche quella metà è in sospensione profonda. Attendi la riconnessione Bluetooth. La metà destra alimentata tramite USB resta attiva, così come la metà sinistra collegata.
