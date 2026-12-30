# Silakka Mod / Silakka View – Oprogramowanie ZMK

[English](../../README.md) · [简体中文](README.zh-CN.md) · [日本語](README.ja.md) · [Deutsch](README.de.md) · [Français](README.fr.md) · [Español](README.es.md) · [Português (Brasil)](README.pt-BR.md) · [한국어](README.ko.md) · [Italiano](README.it.md) · [Русский](README.ru.md) · **Polski**

Gałąź `main` obsługuje Silakka Mod R2 (2026-11-07) z 54 klawiszami MX, przełącznikiem pięciokierunkowym po lewej, wciskanym enkoderem EC11 po prawej i kontrolerami zgodnymi z nice!nano v2. Prawa połowa łączy się z komputerem przez USB lub Bluetooth. Pierwotna płytka używa gałęzi [`old`](https://github.com/PandaKBLab/silakka-view-zmk-config/tree/old).

[Domyślny układ klawiszy](#default-keymap) · [Pobieranie i instalacja](#download-firmware) · [Edycja w Studio](#studio)

<a name="download-firmware"></a>

## Pobieranie i instalacja

Otwórz udaną kompilację `main` w Actions i pobierz `silakka-view-firmware`. Naciśnij Reset dwa razy na każdym kontrolerze i skopiuj właściwy UF2 na wyświetlony dysk. Poniżej są pliki z pełnym zestawem funkcji. Panel dotykowy jest opcjonalny. [Kompilacje w Actions](https://github.com/PandaKBLab/silakka-view-zmk-config/actions/workflows/build.yml?query=branch%3Amain+is%3Asuccess)

- Lewa — `silakka-mod-left-full.uf2`
- Prawa — `silakka-mod-right-full.uf2`

| Wariant | Czynność |
| --- | --- |
| `core` | Klawisze, przełącznik pięciokierunkowy i enkoder |
| `rgb` | Dodaje RGB |
| `display-rgb` | Dodaje Color View i RGB |
| `tps-rgb` | Dodaje TPS43 i RGB |
| `full` | Dodaje Color View, TPS43 i RGB |

Zwykła aktualizacja zachowuje zapisane przypisania i parowania. Aby je usunąć, wgraj `silakka-mod-settings-reset.uf2`, a potem zwykłe pliki obu połówek.

<a name="studio"></a>

## Edycja w Studio

Podłącz prawą połowę kablem USB do transmisji danych. W ZMK Studio lub edytorze klawiszy DYA Studio wybierz port szeregowy klawiatury i zapisz zmiany. Edycja nie wymaga odblokowania. Restore Stock Settings w ZMK Studio przywraca układ fabryczny. [ZMK Studio](https://zmk.studio/) · [DYA Studio](https://studio.dya.cormoran.works/keymap)

Korzystaj z jednego edytora naraz. W DYA możesz ustawić do 8 kombinacji klawiszy, 8 makr i 16 akcji Tap Dance oraz przypisać oba kierunki obrotu pokrętła na każdej warstwie. Zostaw kombinację klawiszy kciukowych Spacja i Enter do zmiany motywu.

<a name="default-keymap"></a>

## Domyślny układ klawiszy

Bazą jest QWERTY, a wszystkie osiem warstw ma przypisania. Schematy przedstawiają 54 klawisze, pięć styków lewego przełącznika i wciśnięcie prawego enkodera.

### Szybki start

| Czynność | Klawisze |
| --- | --- |
| Klawisze funkcyjne | Przytrzymaj Fn, środkowy klawisz prawego kciuka, i naciśnij odpowiedni klawisz górnego rzędu. |
| Wpisywanie symboli | Przytrzymaj Fn i lewe Q, a potem naciśnij klawisz symbolu. |
| Przesuwanie kursora | Przytrzymaj Fn i lewe W. Prawe I/J/K/L to góra/lewo/dół/prawo. |
| Blok numeryczny | Przytrzymaj Fn i lewe E, a następnie użyj prawego bloku numerycznego. |
| Wybór profilu Bluetooth | Przytrzymaj Fn i lewe T, a następnie naciśnij 1–5 po lewej. |
| Priorytet USB lub Bluetooth | Przytrzymaj Fn i lewe T, a następnie naciśnij prawe 6 dla USB lub 7 dla Bluetooth. |
| Włączanie lub wyłączanie RGB | Przytrzymaj Fn i lewe R, a następnie naciśnij LCtrl na zewnętrznym końcu lewego środkowego rzędu. |
| Wejście lub wyjście z warstwy gier | Przytrzymaj Fn i naciśnij lewe G. Aby wyjść, naciśnij środkowy klawisz prawego kciuka. |

[0 · Bazowa (QWERTY)](#layer-0) · [1 · Funkcje](#layer-1) · [2 · Symbole](#layer-2) · [3 · Nawigacja](#layer-3) · [4 · Blok numeryczny](#layer-4) · [5 · Multimedia i RGB](#layer-5) · [6 · Bluetooth i ustawienia](#layer-6) · [7 · Gry](#layer-7) · [Kombinacje](#combos) · [Makra](#macros)

`Hold Lx` aktywuje warstwę na czas przytrzymania. Turkus oznacza zmianę warstwy, fiolet RGB, a `—` brak przypisania. ↻ i ↺ oznaczają kierunki obrotu enkodera.

<a name="layer-0"></a>

### 0 · Bazowa (QWERTY)

Aktywna po włączeniu. Modyfikatory mają osobne klawisze.

![Bazowa (QWERTY) · 0](../keymap/layer-0.svg)

<a name="layer-1"></a>

### 1 · Funkcje

Przytrzymaj Fn, środkowy klawisz prawego kciuka.

![Funkcje · 1](../keymap/layer-1.svg)

<a name="layer-2"></a>

### 2 · Symbole

Przytrzymaj Fn i lewe Q. Symbole odpowiadają amerykańskiemu QWERTY na komputerze.

![Symbole · 2](../keymap/layer-2.svg)

<a name="layer-3"></a>

### 3 · Nawigacja

Przytrzymaj Fn i lewe W.

![Nawigacja · 3](../keymap/layer-3.svg)

<a name="layer-4"></a>

### 4 · Blok numeryczny

Przytrzymaj Fn i lewe E. Enter pod prawym kciukiem staje się zerem bloku numerycznego.

![Blok numeryczny · 4](../keymap/layer-4.svg)

<a name="layer-5"></a>

### 5 · Multimedia i RGB

Przytrzymaj Fn i lewe R. W `core` sześć fioletowych klawiszy nie ma przypisań.

![Multimedia i RGB · 5](../keymap/layer-5.svg)

<a name="layer-6"></a>

### 6 · Bluetooth i ustawienia

Przytrzymaj Fn i lewe T. Backspace usuwa parowanie bieżącego profilu.

![Bluetooth i ustawienia · 6](../keymap/layer-6.svg)

<a name="layer-7"></a>

### 7 · Gry

Przytrzymaj Fn i naciśnij lewe G. Środkowy klawisz prawego kciuka przywraca warstwę bazową.

![Gry · 7](../keymap/layer-7.svg)

<a name="combos"></a>

## Kombinacje

Przytrzymaj jednocześnie Spację + Enter i naciśnij lewo lub prawo przełącznika pięciokierunkowego, aby zmieniać sześć [motywów Color View](https://pandakblab.github.io/color-view/) na obu połączonych ekranach. Wybór jest zapisywany. Pojedyncze klawisze działają normalnie; kombinacja nie wysyła spacji, Enter ani strzałek. Dostępne są dwa obrazy diagnostyczne USB.

<a name="macros"></a>

## Makra

Układ fabryczny nie zawiera makr ZMK.

## Inne klawisze i urządzenia

W QWERTY lewy przełącznik wysyła strzałki i Enter. Prawy enkoder reguluje głośność, a jego wciśnięcie wycisza dźwięk. Przy ustawieniach fabrycznych RGB włącza się z jasnością 18%. Zapisane ustawienia mają pierwszeństwo. Lewy ekran pokazuje połączenie połówek i lewy akumulator, a prawy połączenie z komputerem i prawy akumulator. Obie pandy poruszają się synchronicznie. Po lewej widać numer i nazwę aktywnej warstwy, a po prawej szybkość pisania w WPM. Zaktualizuj obie połówki jednocześnie. TPS43 obsługuje stuknięcia, przeciąganie po przytrzymaniu i przewijanie dwoma palcami.

[Sprzęt i okablowanie](../hardware.md) · [MIT](../../LICENSE)

## Tryb czuwania i głębokie uśpienie

- Po **30 sekundach** bez aktywności na obu połączonych połówkach obie animacje zatrzymują się. Wyświetlacze zachowują nieruchomy obraz, oświetlenie RGB gaśnie, a Bluetooth pozostaje połączony.
- Po **3 godzinach** bez aktywności prawa połówka przechodzi w głębokie uśpienie, gdy jest zasilana z baterii. Każda połówka przed uśpieniem czyści zainstalowany ekran i odcina zasilanie urządzeń peryferyjnych. Po utracie łącza lewa połówka czeka około pięciu sekund na ponowne połączenie i zasypia, gdy upłynie także jej własny czas bezczynności.
- Najpierw naciśnij klawisz po prawej stronie. Jeżeli lewa połówka też jest uśpiona, naciśnij na niej klawisz i poczekaj na wznowienie połączenia Bluetooth. Prawa połówka zasilana przez USB pozostaje aktywna razem z połączoną lewą połówką.
