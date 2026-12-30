# Silakka Mod / Silakka View – Micrologiciel ZMK

[English](../../README.md) · [简体中文](README.zh-CN.md) · [日本語](README.ja.md) · [Deutsch](README.de.md) · **Français** · [Español](README.es.md) · [Português (Brasil)](README.pt-BR.md) · [한국어](README.ko.md) · [Italiano](README.it.md) · [Русский](README.ru.md) · [Polski](README.pl.md)

`main` cible Silakka Mod R2 (2026-11-07), avec 54 touches MX, un contacteur à cinq directions à gauche et un EC11 avec bouton à droite. Les contrôleurs sont compatibles nice!nano v2. Le côté droit se connecte à l’ordinateur en USB ou Bluetooth. La branche [`old`](https://github.com/PandaKBLab/silakka-view-zmk-config/tree/old) correspond au premier PCB.

[Disposition par défaut](#default-keymap) · [Téléchargement et installation](#download-firmware) · [Édition avec Studio](#studio)

<a name="download-firmware"></a>

## Téléchargement et installation

Ouvrez une compilation Actions réussie de `main` et récupérez `silakka-view-firmware`. Appuyez deux fois sur Reset sur chaque contrôleur, puis copiez la bonne image UF2 sur son lecteur. Les fichiers ci-dessous activent toutes les fonctions. Le pavé tactile reste facultatif. [Compilations Actions](https://github.com/PandaKBLab/silakka-view-zmk-config/actions/workflows/build.yml?query=branch%3Amain+is%3Asuccess)

- Gauche — `silakka-mod-left-full.uf2`
- Droite — `silakka-mod-right-full.uf2`

| Variante | Action |
| --- | --- |
| `core` | Touches, contacteur à cinq directions et encodeur |
| `rgb` | Ajoute le RGB |
| `display-rgb` | Ajoute Color View et le RGB |
| `tps-rgb` | Ajoute TPS43 et le RGB |
| `full` | Ajoute Color View, TPS43 et le RGB |

Une mise à jour habituelle conserve les affectations et les jumelages. Pour effacer les deux, flashez `silakka-mod-settings-reset.uf2`, puis les images normales.

<a name="studio"></a>

## Édition avec Studio

Branchez le côté droit avec un câble USB de données. Dans ZMK Studio ou l’éditeur de DYA Studio, sélectionnez le port série du clavier et enregistrez vos modifications. L’édition est déjà déverrouillée. Restore Stock Settings dans ZMK Studio restaure la disposition d’origine. [ZMK Studio](https://zmk.studio/) · [DYA Studio](https://studio.dya.cormoran.works/keymap)

Utilisez un seul éditeur à la fois. DYA permet de configurer jusqu’à 8 combinaisons, 8 macros et 16 actions Tap Dance, ainsi que les deux sens de rotation de la molette sur chaque couche. Réservez les touches de pouce Espace et Entrée au changement de thème.

<a name="default-keymap"></a>

## Disposition par défaut

La base est en QWERTY. Les huit couches sont configurées. Les schémas couvrent les 54 touches, les cinq contacts du sélecteur gauche et le bouton de l’encodeur droit.

### Prise en main

| Action | Touches |
| --- | --- |
| Touches de fonction | Maintenez Fn, la touche centrale du pouce droit, et pressez la touche correspondante du rang supérieur. |
| Symboles | Maintenez Fn et Q à gauche, puis tapez le symbole. |
| Déplacer le curseur | Maintenez Fn et W à gauche. Utilisez I/J/K/L à droite pour haut/gauche/bas/droite. |
| Pavé numérique | Maintenez Fn et E à gauche, puis utilisez le pavé droit. |
| Choisir un profil Bluetooth | Maintenez Fn et T à gauche, puis pressez une touche 1–5 à gauche. |
| Préférer USB ou Bluetooth | Maintenez Fn et T à gauche, puis pressez 6 pour USB ou 7 pour Bluetooth, à droite. |
| Activer ou couper le RGB | Maintenez Fn et R à gauche, puis pressez LCtrl à l’extrémité du rang de repos gauche. |
| Entrer en mode jeu ou en sortir | Pressez G à gauche en maintenant Fn. Appuyez sur la touche centrale du pouce droit pour quitter. |

[0 · Base (QWERTY)](#layer-0) · [1 · Fonctions](#layer-1) · [2 · Symboles](#layer-2) · [3 · Navigation](#layer-3) · [4 · Pavé numérique](#layer-4) · [5 · Média et RGB](#layer-5) · [6 · Bluetooth et paramètres](#layer-6) · [7 · Jeu](#layer-7) · [Combinaisons](#combos) · [Macros](#macros)

`Hold Lx` active la couche tant que la touche reste enfoncée. Le cyan indique les commandes de couche, le violet le RGB et `—` une touche sans affectation. ↻ et ↺ indiquent le sens de rotation.

<a name="layer-0"></a>

### 0 · Base (QWERTY)

Cette couche est active au démarrage. Les modificateurs ont leurs propres touches.

![Base (QWERTY) · 0](../keymap/layer-0.svg)

<a name="layer-1"></a>

### 1 · Fonctions

Maintenez Fn, au centre du pouce droit.

![Fonctions · 1](../keymap/layer-1.svg)

<a name="layer-2"></a>

### 2 · Symboles

Maintenez Fn et Q à gauche. Les symboles correspondent au QWERTY US de l’ordinateur.

![Symboles · 2](../keymap/layer-2.svg)

<a name="layer-3"></a>

### 3 · Navigation

Maintenez Fn et W à gauche.

![Navigation · 3](../keymap/layer-3.svg)

<a name="layer-4"></a>

### 4 · Pavé numérique

Maintenez Fn et E à gauche. La touche Entrée du pouce droit devient le 0 du pavé.

![Pavé numérique · 4](../keymap/layer-4.svg)

<a name="layer-5"></a>

### 5 · Média et RGB

Maintenez Fn et R à gauche. Les six touches violettes restent sans affectation sur `core`.

![Média et RGB · 5](../keymap/layer-5.svg)

<a name="layer-6"></a>

### 6 · Bluetooth et paramètres

Maintenez Fn et T à gauche. Retour arrière efface le jumelage du profil courant.

![Bluetooth et paramètres · 6](../keymap/layer-6.svg)

<a name="layer-7"></a>

### 7 · Jeu

Pressez G à gauche en maintenant Fn. Pressez la touche centrale du pouce droit pour revenir.

![Jeu · 7](../keymap/layer-7.svg)

<a name="combos"></a>

## Combinaisons

Maintenez simultanément Espace + Entrée et appuyez sur Gauche ou Droite du contacteur à cinq directions pour parcourir les six [thèmes Color View](https://pandakblab.github.io/color-view/) sur les deux écrans connectés. Le thème est mémorisé. Les touches seules gardent leur fonction ; la combinaison n’envoie ni Espace, ni Entrée, ni flèche. Deux images de diagnostic USB sont disponibles.

<a name="macros"></a>

## Macros

La configuration d’origine ne définit aucune macro ZMK.

## Autres commandes et périphériques

En QWERTY, le contacteur gauche envoie les flèches et Entrée. L’encodeur droit règle le volume et son bouton coupe le son. Avec des réglages neufs, le RGB démarre à 18 %. Les valeurs enregistrées restent prioritaires. L’écran gauche affiche la liaison entre les moitiés et sa batterie, l’écran droit la liaison à l’ordinateur et sa batterie. Les deux pandas sont synchronisés. Le numéro et le nom de la couche active apparaissent à gauche, la vitesse de frappe en WPM à droite. Mettez à jour les deux moitiés ensemble. Le TPS43 gère le tapotement, le glisser après un appui prolongé et le défilement à deux doigts.

[Matériel et câblage](../hardware.md) · [MIT](../../LICENSE)

## Veille et veille profonde

- Après **30 secondes** sans saisie sur les deux moitiés connectées, les deux animations s’arrêtent. Les écrans conservent leur image fixe, le RGB s’éteint et Bluetooth reste connecté.
- Après **3 heures** sans saisie, la moitié droite passe en veille profonde si elle est sur batterie. Chaque moitié efface son écran s’il est installé et coupe l’alimentation des périphériques avant de passer en veille profonde. Une fois la liaison coupée, la moitié gauche laisse environ cinq secondes à la reconnexion et attend que son propre délai d’inactivité soit écoulé.
- Appuyez d’abord sur une touche à droite, puis sur une touche à gauche si cette moitié est aussi en veille profonde. Attendez la reconnexion Bluetooth. La moitié droite alimentée par USB reste éveillée, ainsi que la moitié gauche qui lui est reliée.
