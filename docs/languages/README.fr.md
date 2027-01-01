# Silakka Mod / Silakka View – Micrologiciel ZMK

[English](../../README.md) · [简体中文](README.zh-CN.md) · [日本語](README.ja.md) · [Deutsch](README.de.md) · **Français** · [Español](README.es.md) · [Português (Brasil)](README.pt-BR.md) · [한국어](README.ko.md) · [Italiano](README.it.md) · [Русский](README.ru.md) · [Polski](README.pl.md)

`main` cible Silakka Mod R2 (2026-11-07), avec 54 touches MX, un contacteur à cinq directions à gauche et un EC11 avec bouton à droite. Les contrôleurs sont compatibles nice!nano v2. Le côté droit se connecte à l’ordinateur en USB ou Bluetooth.

[Disposition par défaut](#default-keymap) · [Téléchargement et installation](#download-firmware) · [Édition avec Studio](#studio)

<a name="download-firmware"></a>

## Téléchargement et installation

Ouvrez une compilation Actions réussie de `main` et récupérez `silakka-view-firmware`. Appuyez deux fois sur Reset sur chaque contrôleur, puis copiez la bonne image UF2 sur son lecteur. Les fichiers ci-dessous activent toutes les fonctions. Le pavé tactile reste facultatif. [Compilations Actions](https://github.com/PandaKBLab/silakka-view-zmk-config/actions/workflows/build.yml?query=branch%3Amain+is%3Asuccess)

- Gauche — `silakka-mod-left-full.uf2`
- Droite — `silakka-mod-right-full.uf2`

Utilisez les fichiers full avec ou sans accessoires. Le clavier détecte le TPS43 au démarrage. L’écran ne peut pas signaler sa présence. Si le connecteur est vide, le clavier démarre et continue à envoyer les images.

Une mise à jour habituelle conserve les affectations et les jumelages. Pour effacer les deux, flashez `silakka-mod-settings-reset.uf2`, puis les images normales.

<a name="studio"></a>

## Édition avec Studio

Branchez le côté droit avec un câble USB de données. Dans ZMK Studio ou l’éditeur de DYA Studio, sélectionnez le port série du clavier et enregistrez vos modifications. L’édition est déjà déverrouillée. Restore Stock Settings dans ZMK Studio restaure la disposition d’origine. [ZMK Studio](https://zmk.studio/) · [DYA Studio](https://studio.dya.cormoran.works/keymap)

Utilisez un seul éditeur à la fois. DYA permet de configurer jusqu’à 8 combinaisons, 8 macros et 16 actions Tap Dance, ainsi que les deux sens de rotation de la molette sur chaque couche. Réservez les touches de pouce Espace et Entrée au changement de thème.

<a name="default-keymap"></a>

## Disposition par défaut

**GUI · LAlt · Space**　|　**Enter · Adjust · Del**

| [0 · QWERTY](../keymap/layer-0.svg) | ↑ ↓ ← → · Enter | RGB · Swirl · 18% |
| --- | --- | --- |
| [1 · Lower](../keymap/layer-1.svg) | Space (maintenir, 200 ms) | Symboles |
| [2 · Raise](../keymap/layer-2.svg) | Enter (maintenir, 200 ms) | Navigation et édition · I/J/K/L · F1–F12 |
| [3 · Adjust](../keymap/layer-3.svg) | Adjust (KEY53 · MO 3) | Réglages · BT · RGB |
| [4](../keymap/layer-4.svg) · [5](../keymap/layer-5.svg) · [6](../keymap/layer-6.svg) · [7](../keymap/layer-7.svg) | Studio | Réserve transparente |

**Adjust**　1–5 → BT1–5 · 6 → USB · 7 → BLE · LShift → RGB · D/H → FX +/−

## Test de la matrice

Relâchez toutes les touches et attendez 100 ms. Pour entrer ou sortir, appuyez sur les quatre touches ensemble en moins de 160 ms puis relâchez-les.

**Esc + Space + Enter + Backspace**

À gauche, testez les 27 touches et les cinq positions du sélecteur. À droite, testez les 27 touches, appuyez sur la molette et tournez-la dans les deux sens. Le jaune indique un appui et le vert un contact testé. Vérifiez que les deux écrans indiquent DONE après relâchement.

**LEFT 32/32** · **RIGHT 30/30** · [English](../../README.md#factory-matrix-test)

<a name="combos"></a>

## Combinaisons

Maintenez simultanément Espace + Entrée et appuyez sur Gauche ou Droite du contacteur à cinq directions pour parcourir les sept [thèmes Color View](https://pandakblab.github.io/color-view/) sur les deux écrans connectés. Le thème est mémorisé. Les touches seules gardent leur fonction ; la combinaison n’envoie ni Espace, ni Entrée, ni flèche.

<a name="macros"></a>

## Macros

La configuration d’origine ne définit aucune macro ZMK.

## Autres commandes et périphériques

En QWERTY, le contacteur gauche envoie les flèches et Entrée. L’encodeur droit règle le volume et son bouton coupe le son. Avec des réglages neufs, le RGB démarre à 18 %. Les valeurs enregistrées restent prioritaires. L’écran gauche affiche la liaison entre les moitiés et sa batterie, l’écran droit la liaison à l’ordinateur et sa batterie. Le thème par défaut est Neon Rally, avec des animations synchronisées. Le numéro et le nom de la couche active apparaissent à gauche, la vitesse de frappe en WPM à droite. Mettez à jour les deux moitiés ensemble. Le TPS43 gère le tapotement, le glisser après un appui prolongé et le défilement à deux doigts.

[Matériel et câblage](../hardware.md) · [MIT](../../LICENSE)

## Veille et veille profonde

- Après **30 secondes** sans saisie sur les deux moitiés connectées, les deux animations s’arrêtent. Les écrans conservent leur image fixe, le RGB s’éteint et Bluetooth reste connecté.
- Après **3 heures** sans saisie, la moitié droite passe en veille profonde si elle est sur batterie. Chaque moitié efface son écran s’il est installé et coupe l’alimentation des périphériques avant de passer en veille profonde. Une fois la liaison coupée, la moitié gauche laisse environ cinq secondes à la reconnexion et attend que son propre délai d’inactivité soit écoulé.
- Appuyez d’abord sur une touche à droite, puis sur une touche à gauche si cette moitié est aussi en veille profonde. Attendez la reconnexion Bluetooth. La moitié droite alimentée par USB reste éveillée, ainsi que la moitié gauche qui lui est reliée.
