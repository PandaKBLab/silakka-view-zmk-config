# Silakka Mod / Silakka View ZMK ファームウェア

[English](../../README.md) · [简体中文](README.zh-CN.md) · **日本語** · [Deutsch](README.de.md) · [Français](README.fr.md) · [Español](README.es.md) · [Português (Brasil)](README.pt-BR.md) · [한국어](README.ko.md) · [Italiano](README.it.md) · [Русский](README.ru.md) · [Polski](README.pl.md)

`main` は Silakka Mod R2（2026-11-07）向けです。54 個の MX キー、左の 5 方向スイッチと右のプッシュ付き EC11 を備え、nice!nano v2 互換コントローラーを使用します。PC には右側を USB または Bluetooth で接続します。旧 PCB 用は [`old`](https://github.com/PandaKBLab/silakka-view-zmk-config/tree/old) ブランチです。

[既定のキーマップ](#default-keymap) · [ダウンロードと書き込み](#download-firmware) · [Studio で変更する](#studio)

<a name="download-firmware"></a>

## ダウンロードと書き込み

Actions で `main` の成功したビルドを開き、`silakka-view-firmware` を取得します。左右それぞれの Reset を 2 回押し、対応する UF2 を表示されたドライブへコピーします。以下は左右のフル機能版です。タッチパッドは省略できます。 [Actions ビルド](https://github.com/PandaKBLab/silakka-view-zmk-config/actions/workflows/build.yml?query=branch%3Amain+is%3Asuccess)

- 左 — `silakka-mod-left-full.uf2`
- 右 — `silakka-mod-right-full.uf2`

| ビルド | 操作 |
| --- | --- |
| `core` | キー、5 方向スイッチ、エンコーダー |
| `rgb` | RGB を追加 |
| `display-rgb` | Color View と RGB を追加 |
| `tps-rgb` | TPS43 と RGB を追加 |
| `full` | Color View、TPS43、RGB を追加 |

通常の更新では保存済みのキーマップとペアリングを引き継ぎます。設定とペアリングを消去する場合は `silakka-mod-settings-reset.uf2` を書き込んだ後、各側の通常版を書き込みます。

<a name="studio"></a>

## Studio で変更する

データ対応の USB ケーブルで右側を接続し、ZMK Studio または DYA Studio のキーマップエディターからキーボードのシリアルポートを選択します。アンロック操作なしで変更・保存できます。初期配列に戻すには ZMK Studio の Restore Stock Settings を使用します。 [ZMK Studio](https://zmk.studio/) · [DYA Studio](https://studio.dya.cormoran.works/keymap)

エディターは一度に 1 つだけ開いてください。DYA ではコンボを最大 8 個、マクロを最大 8 個、タップダンスを最大 16 個設定できます。ノブの左右の回転動作もレイヤーごとに変更できます。親指の Space と Enter の組み合わせはテーマ切り替え用に空けてください。

<a name="default-keymap"></a>

## 既定のキーマップ

基本配列は QWERTY で、8 レイヤーすべてを使用できます。図には 54 キー、5 方向スイッチの各接点、右エンコーダーの押し込みを示します。

### クイックスタート

| 操作 | 押し方 |
| --- | --- |
| ファンクションキー | 右親指の中央キー Fn を押しながら上段の対応キーを押します。 |
| 記号 | Fn と左 Q を押しながら記号キーを押します。 |
| カーソル移動 | Fn と左 W を押しながら右 I/J/K/L（上／左／下／右）を使います。 |
| テンキー | Fn と左 E を押しながら右側のテンキーを使います。 |
| Bluetooth プロファイル | Fn と左 T を押しながら左 1〜5 を押します。 |
| USB／Bluetooth 出力の優先 | Fn と左 T を押しながら右 6（USB）または右 7（Bluetooth）を押します。 |
| RGB の切り替え | Fn と左 R を押しながら左ホーム段の外端（LCtrl）を押します。 |
| ゲームレイヤーの切り替え | Fn を押しながら左 G を押すと開始し、右親指中央で終了します。 |

[0 · 基本（QWERTY）](#layer-0) · [1 · ファンクション](#layer-1) · [2 · 記号](#layer-2) · [3 · ナビゲーション](#layer-3) · [4 · テンキー](#layer-4) · [5 · メディアと RGB](#layer-5) · [6 · Bluetooth と設定](#layer-6) · [7 · ゲーム](#layer-7) · [コンボ](#combos) · [マクロ](#macros)

`Hold Lx` は押している間だけレイヤーを有効にします。シアンの枠はレイヤー操作、紫は RGB、`—` は割り当てなしです。↻／↺ はエンコーダーの回転方向です。

<a name="layer-0"></a>

### 0 · 基本（QWERTY）

起動時のレイヤーです。修飾キーは独立しています。

![基本（QWERTY） · 0](../keymap/layer-0.svg)

<a name="layer-1"></a>

### 1 · ファンクション

右親指の中央の Fn を長押しします。

![ファンクション · 1](../keymap/layer-1.svg)

<a name="layer-2"></a>

### 2 · 記号

Fn と左 Q を長押しします。記号は US QWERTY 配列に対応します。

![記号 · 2](../keymap/layer-2.svg)

<a name="layer-3"></a>

### 3 · ナビゲーション

Fn と左 W を長押しします。

![ナビゲーション · 3](../keymap/layer-3.svg)

<a name="layer-4"></a>

### 4 · テンキー

Fn と左 E を長押しします。右親指の Enter がテンキーの 0 になります。

![テンキー · 4](../keymap/layer-4.svg)

<a name="layer-5"></a>

### 5 · メディアと RGB

Fn と左 R を長押しします。`core` では紫の 6 キーは未割り当てです。

![メディアと RGB · 5](../keymap/layer-5.svg)

<a name="layer-6"></a>

### 6 · Bluetooth と設定

Fn と左 T を長押しします。Backspace は現在の Bluetooth ペアリングを消去します。

![Bluetooth と設定 · 6](../keymap/layer-6.svg)

<a name="layer-7"></a>

### 7 · ゲーム

Fn を押しながら左 G を押します。右親指中央キーで基本配列へ戻ります。

![ゲーム · 7](../keymap/layer-7.svg)

<a name="combos"></a>

## コンボ

親指の Space と Enter を同時に押しながら左の五方向スイッチの左右を押すと、接続中の左右画面で [Color View の6テーマ](https://pandakblab.github.io/color-view/) を切り替えます。選択は保存されます。単独のキーは通常どおり動作し、組み合わせでは Space、Enter、矢印キーを送信しません。接続診断用の USB ログ版も2種類用意しています。

<a name="macros"></a>

## マクロ

既定の ZMK マクロはありません。

## その他の操作

QWERTY では左の 5 方向スイッチが矢印と Enter、右のエンコーダーが音量とミュートを操作します。RGB は初期設定でオン、明るさ 18% です。保存済み設定が優先されます。左画面は分割接続と左の電池、右画面は PC 接続と右の電池を表示します。左右のパンダが連動し、左下に現在のレイヤー番号と名前、右下に入力速度（WPM）が表示されます。左右とも同じビルドに更新してください。TPS43 はタップ、長押しドラッグ、2 本指スクロールに対応します。

[ハードウェアと配線](../hardware.md) · [MIT](../../LICENSE)

## 待機とディープスリープ

- 左右が接続されている状態で **30 秒間**どちらにも入力がないと、左右のアニメーションが止まります。画面は静止画を保持し、RGB は消灯します。Bluetooth 接続は維持されます。
- 電池駆動時、右側は **3 時間**入力がないとディープスリープに入ります。各側はディープスリープに入る前に、画面があれば消去し、周辺機器への給電を停止します。左側は接続が切れてから再接続を約 5 秒待ち、自身の無操作時間も設定時間に達していればスリープします。
- まず右側のキーを押して復帰させます。左側もスリープしていた場合は、左側のキーも押して、Bluetooth の再接続を待ちます。右側が USB 給電中は、右側と接続中の左側はディープスリープに入りません。
