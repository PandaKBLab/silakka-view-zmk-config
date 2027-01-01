# Silakka Mod / Silakka View ZMK ファームウェア

[English](../../README.md) · [简体中文](README.zh-CN.md) · **日本語** · [Deutsch](README.de.md) · [Français](README.fr.md) · [Español](README.es.md) · [Português (Brasil)](README.pt-BR.md) · [한국어](README.ko.md) · [Italiano](README.it.md) · [Русский](README.ru.md) · [Polski](README.pl.md)

`main` は Silakka Mod R2（2026-11-07）向けです。54 個の MX キー、左の 5 方向スイッチと右のプッシュ付き EC11 を備え、nice!nano v2 互換コントローラーを使用します。PC には右側を USB または Bluetooth で接続します。

[既定のキーマップ](#default-keymap) · [ダウンロードと書き込み](#download-firmware) · [Studio で変更する](#studio)

<a name="download-firmware"></a>

## ダウンロードと書き込み

Actions で `main` の成功したビルドを開き、`silakka-view-firmware` を取得します。左右それぞれの Reset を 2 回押し、対応する UF2 を表示されたドライブへコピーします。以下は左右のフル機能版です。タッチパッドは省略できます。 [Actions ビルド](https://github.com/PandaKBLab/silakka-view-zmk-config/actions/workflows/build.yml?query=branch%3Amain+is%3Asuccess)

- 左 — `silakka-mod-left-full.uf2`
- 右 — `silakka-mod-right-full.uf2`

周辺機器の有無にかかわらず左右の full 版を使います。TPS43 は起動時に自動検出されます。画面端子は送信専用です。画面がなくても起動し、画像の送信は続きます。

通常の更新では保存済みのキーマップとペアリングを引き継ぎます。設定とペアリングを消去する場合は `silakka-mod-settings-reset.uf2` を書き込んだ後、各側の通常版を書き込みます。

<a name="studio"></a>

## Studio で変更する

データ対応の USB ケーブルで右側を接続し、ZMK Studio または DYA Studio のキーマップエディターからキーボードのシリアルポートを選択します。アンロック操作なしで変更・保存できます。初期配列に戻すには ZMK Studio の Restore Stock Settings を使用します。 [ZMK Studio](https://zmk.studio/) · [DYA Studio](https://studio.dya.cormoran.works/keymap)

エディターは一度に 1 つだけ開いてください。DYA ではコンボを最大 8 個、マクロを最大 8 個、タップダンスを最大 16 個設定できます。ノブの左右の回転動作もレイヤーごとに変更できます。親指の Space と Enter の組み合わせはテーマ切り替え用に空けてください。

<a name="default-keymap"></a>

## 既定のキーマップ

**GUI · LAlt · Space**　|　**Enter · Adjust · Del**

| [0 · QWERTY](../keymap/layer-0.svg) | ↑ ↓ ← → · Enter | RGB · Swirl · 18% |
| --- | --- | --- |
| [1 · Lower](../keymap/layer-1.svg) | Space (長押し, 200 ms) | 記号 |
| [2 · Raise](../keymap/layer-2.svg) | Enter (長押し, 200 ms) | 移動と編集 · I/J/K/L · F1–F12 |
| [3 · Adjust](../keymap/layer-3.svg) | Adjust (KEY53 · MO 3) | 設定 · BT · RGB |
| [4](../keymap/layer-4.svg) · [5](../keymap/layer-5.svg) · [6](../keymap/layer-6.svg) · [7](../keymap/layer-7.svg) | Studio | 予備（透過） |

**Adjust**　1–5 → BT1–5 · 6 → USB · 7 → BLE · LShift → RGB · D/H → FX +/−

## マトリクステスト

すべてのキーを離して 100 ms 待ちます。以下の 4 キーを 160 ms 以内に同時に押して離すと、テストを開始または終了します。

**Esc + Space + Enter + Backspace**

左は 27 キーと五方向スイッチの各接点、右は 27 キーとノブの押下・左右の回転を確認します。黄色は押下中、緑は確認済みです。すべて離して両画面に DONE が出ることを確認します。

**LEFT 32/32** · **RIGHT 30/30** · [English](../../README.md#factory-matrix-test)

<a name="combos"></a>

## コンボ

親指の Space と Enter を同時に押しながら左の五方向スイッチの左右を押すと、接続中の左右画面で [Color View の7テーマ](https://pandakblab.github.io/color-view/) を切り替えます。選択は保存されます。単独のキーは通常どおり動作し、組み合わせでは Space、Enter、矢印キーを送信しません。

<a name="macros"></a>

## マクロ

既定の ZMK マクロはありません。

## その他の操作

QWERTY では左の 5 方向スイッチが矢印と Enter、右のエンコーダーが音量とミュートを操作します。RGB は初期設定でオン、明るさ 18% です。保存済み設定が優先されます。左画面は分割接続と左の電池、右画面は PC 接続と右の電池を表示します。初期テーマは「Neon Rally」です。左右のアニメーションが連動し、左下に現在のレイヤー番号と名前、右下に入力速度（WPM）が表示されます。左右とも同じビルドに更新してください。TPS43 はタップ、長押しドラッグ、2 本指スクロールに対応します。

[ハードウェアと配線](../hardware.md) · [MIT](../../LICENSE)

## 待機とディープスリープ

- 左右が接続されている状態で **30 秒間**どちらにも入力がないと、左右のアニメーションが止まります。画面は静止画を保持し、RGB は消灯します。Bluetooth 接続は維持されます。
- 電池駆動時、右側は **3 時間**入力がないとディープスリープに入ります。各側はディープスリープに入る前に、画面があれば消去し、周辺機器への給電を停止します。左側は接続が切れてから再接続を約 5 秒待ち、自身の無操作時間も設定時間に達していればスリープします。
- まず右側のキーを押して復帰させます。左側もスリープしていた場合は、左側のキーも押して、Bluetooth の再接続を待ちます。右側が USB 給電中は、右側と接続中の左側はディープスリープに入りません。
