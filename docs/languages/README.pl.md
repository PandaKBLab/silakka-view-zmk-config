# Silakka Mod / Silakka View – Oprogramowanie ZMK

[English](../../README.md) · [简体中文](README.zh-CN.md) · [日本語](README.ja.md) · [Deutsch](README.de.md) · [Français](README.fr.md) · [Español](README.es.md) · [Português (Brasil)](README.pt-BR.md) · [한국어](README.ko.md) · [Italiano](README.it.md) · [Русский](README.ru.md) · **Polski**

Gałąź `main` obsługuje Silakka Mod R2 (2026-11-07) z 54 klawiszami MX, przełącznikiem pięciokierunkowym po lewej, wciskanym enkoderem EC11 po prawej i kontrolerami zgodnymi z nice!nano v2. Prawa połowa łączy się z komputerem przez USB lub Bluetooth.

[Domyślny układ klawiszy](#default-keymap) · [Pobieranie i instalacja](#download-firmware) · [Edycja w Studio](#studio)

<a name="download-firmware"></a>

## Pobieranie i instalacja

Otwórz udaną kompilację `main` w Actions i pobierz `silakka-view-firmware`. Naciśnij Reset dwa razy na każdym kontrolerze i skopiuj właściwy UF2 na wyświetlony dysk. Poniżej są pliki z pełnym zestawem funkcji. Panel dotykowy jest opcjonalny. [Kompilacje w Actions](https://github.com/PandaKBLab/silakka-view-zmk-config/actions/workflows/build.yml?query=branch%3Amain+is%3Asuccess)

- Lewa — `silakka-mod-left-full.uf2`
- Prawa — `silakka-mod-right-full.uf2`

Pliki full działają z akcesoriami i bez nich. TPS43 jest wykrywany przy uruchomieniu. Złącze ekranu jest jednokierunkowe. Bez ekranu klawiatura uruchamia się i nadal wysyła obraz.

Zwykła aktualizacja zachowuje zapisane przypisania i parowania. Aby je usunąć, wgraj `silakka-mod-settings-reset.uf2`, a potem zwykłe pliki obu połówek.

<a name="studio"></a>

## Edycja w Studio

Podłącz prawą połowę kablem USB do transmisji danych. W ZMK Studio lub edytorze klawiszy DYA Studio wybierz port szeregowy klawiatury i zapisz zmiany. Edycja nie wymaga odblokowania. Restore Stock Settings w ZMK Studio przywraca układ fabryczny. [ZMK Studio](https://zmk.studio/) · [DYA Studio](https://studio.dya.cormoran.works/keymap)

Korzystaj z jednego edytora naraz. W DYA możesz ustawić do 8 kombinacji klawiszy, 8 makr i 16 akcji Tap Dance oraz przypisać oba kierunki obrotu pokrętła na każdej warstwie. Zostaw kombinację klawiszy kciukowych Spacja i Enter do zmiany motywu.

<a name="default-keymap"></a>

## Domyślny układ klawiszy

**GUI · LAlt · Space**　|　**Enter · Adjust · Del**

| [0 · QWERTY](../keymap/layer-0.svg) | ↑ ↓ ← → · Enter | RGB · Swirl · 18% |
| --- | --- | --- |
| [1 · Lower](../keymap/layer-1.svg) | Space (przytrzymaj, 200 ms) | Symbole |
| [2 · Raise](../keymap/layer-2.svg) | Enter (przytrzymaj, 200 ms) | Nawigacja i edycja · I/J/K/L · F1–F12 |
| [3 · Adjust](../keymap/layer-3.svg) | Adjust (KEY53 · MO 3) | Ustawienia · BT · RGB |
| [4](../keymap/layer-4.svg) · [5](../keymap/layer-5.svg) · [6](../keymap/layer-6.svg) · [7](../keymap/layer-7.svg) | Studio | Rezerwa, klawisze przezroczyste |

**Adjust**　1–5 → BT1–5 · 6 → USB · 7 → BLE · LShift → RGB · D/H → FX +/−

## Test matrycy

Zwolnij wszystkie klawisze i odczekaj 100 ms. Aby rozpocząć lub zakończyć test, wciśnij razem cztery klawisze w ciągu 160 ms i zwolnij je.

**Esc + Space + Enter + Backspace**

Po lewej sprawdź 27 klawiszy i pięć pozycji przełącznika. Po prawej sprawdź 27 klawiszy, wciśnij pokrętło i obróć je w obie strony. Żółty oznacza wciśnięty klawisz, a zielony sprawdzony. Po zwolnieniu obu stron sprawdź napis DONE na obu ekranach.

**LEFT 32/32** · **RIGHT 30/30** · [English](../../README.md#factory-matrix-test)

<a name="combos"></a>

## Kombinacje

Przytrzymaj jednocześnie Spację + Enter i naciśnij lewo lub prawo przełącznika pięciokierunkowego, aby zmieniać siedem [motywów Color View](https://pandakblab.github.io/color-view/) na obu połączonych ekranach. Wybór jest zapisywany. Pojedyncze klawisze działają normalnie; kombinacja nie wysyła spacji, Enter ani strzałek.

<a name="macros"></a>

## Makra

Układ fabryczny nie zawiera makr ZMK.

## Inne klawisze i urządzenia

W QWERTY lewy przełącznik wysyła strzałki i Enter. Prawy enkoder reguluje głośność, a jego wciśnięcie wycisza dźwięk. Przy ustawieniach fabrycznych RGB włącza się z jasnością 18%. Zapisane ustawienia mają pierwszeństwo. Lewy ekran pokazuje połączenie połówek i lewy akumulator, a prawy połączenie z komputerem i prawy akumulator. Domyślny motyw Neon Rally wyświetla zsynchronizowane animacje. Po lewej widać numer i nazwę aktywnej warstwy, a po prawej szybkość pisania w WPM. Zaktualizuj obie połówki jednocześnie. TPS43 obsługuje stuknięcia, przeciąganie po przytrzymaniu i przewijanie dwoma palcami.

[Sprzęt i okablowanie](../hardware.md) · [MIT](../../LICENSE)

## Tryb czuwania i głębokie uśpienie

- Po **30 sekundach** bez aktywności na obu połączonych połówkach obie animacje zatrzymują się. Wyświetlacze zachowują nieruchomy obraz, oświetlenie RGB gaśnie, a Bluetooth pozostaje połączony.
- Po **3 godzinach** bez aktywności prawa połówka przechodzi w głębokie uśpienie, gdy jest zasilana z baterii. Każda połówka przed uśpieniem czyści zainstalowany ekran i odcina zasilanie urządzeń peryferyjnych. Po utracie łącza lewa połówka czeka około pięciu sekund na ponowne połączenie i zasypia, gdy upłynie także jej własny czas bezczynności.
- Najpierw naciśnij klawisz po prawej stronie. Jeżeli lewa połówka też jest uśpiona, naciśnij na niej klawisz i poczekaj na wznowienie połączenia Bluetooth. Prawa połówka zasilana przez USB pozostaje aktywna razem z połączoną lewą połówką.
