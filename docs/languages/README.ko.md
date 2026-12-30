# Silakka Mod / Silakka View ZMK 펌웨어

[English](../../README.md) · [简体中文](README.zh-CN.md) · [日本語](README.ja.md) · [Deutsch](README.de.md) · [Français](README.fr.md) · [Español](README.es.md) · [Português (Brasil)](README.pt-BR.md) · **한국어** · [Italiano](README.it.md) · [Русский](README.ru.md) · [Polski](README.pl.md)

`main`은 Silakka Mod R2(2026-11-07)용입니다. MX 키 54개, 왼쪽 5방향 스위치, 오른쪽 누름식 EC11과 nice!nano v2 호환 컨트롤러를 사용합니다. 오른쪽이 컴퓨터에 USB 또는 Bluetooth로 연결됩니다. 초기 PCB용은 [`old`](https://github.com/PandaKBLab/silakka-view-zmk-config/tree/old) 브랜치입니다.

[기본 키맵](#default-keymap) · [다운로드 및 설치](#download-firmware) · [Studio에서 편집](#studio)

<a name="download-firmware"></a>

## 다운로드 및 설치

Actions에서 성공한 `main` 빌드를 열고 `silakka-view-firmware`를 받습니다. 각 컨트롤러의 Reset을 두 번 눌러 나타나는 드라이브에 해당 UF2를 복사합니다. 아래는 양쪽 기능을 모두 포함한 파일입니다. 터치패드는 선택 사항입니다. [Actions 빌드](https://github.com/PandaKBLab/silakka-view-zmk-config/actions/workflows/build.yml?query=branch%3Amain+is%3Asuccess)

- 왼쪽 — `silakka-mod-left-full.uf2`
- 오른쪽 — `silakka-mod-right-full.uf2`

| 버전 | 작업 |
| --- | --- |
| `core` | 키, 5방향 스위치, 인코더 |
| `rgb` | RGB 추가 |
| `display-rgb` | Color View 및 RGB 추가 |
| `tps-rgb` | TPS43 및 RGB 추가 |
| `full` | Color View, TPS43 및 RGB 추가 |

일반 업데이트는 저장된 키 설정과 페어링을 유지합니다. 둘 다 지우려면 `silakka-mod-settings-reset.uf2`를 넣은 다음 일반 펌웨어를 다시 설치합니다.

<a name="studio"></a>

## Studio에서 편집

데이터용 USB 케이블을 오른쪽에 연결합니다. ZMK Studio 또는 DYA Studio의 키맵 편집기에서 키보드 직렬 포트를 선택하고 변경한 뒤 저장합니다. 편집 잠금은 비활성화되어 있습니다. ZMK Studio의 Restore Stock Settings로 기본 배열을 복원할 수 있습니다. [ZMK Studio](https://zmk.studio/) · [DYA Studio](https://studio.dya.cormoran.works/keymap)

편집기는 한 번에 하나만 여세요. DYA에서 콤보 최대 8개, 매크로 최대 8개, 탭 댄스 최대 16개를 설정하고 레이어마다 노브의 양쪽 회전 동작을 바꿀 수 있습니다. 엄지로 누르는 Space와 Enter 조합은 테마 전환용으로 남겨 두세요.

<a name="default-keymap"></a>

## 기본 키맵

기본 배열은 QWERTY이며 8개 레이어가 모두 설정되어 있습니다. 그림에는 키 54개, 왼쪽 5방향 스위치의 접점과 오른쪽 인코더 누름이 포함됩니다.

### 빠른 시작

| 작업 | 누르는 방법 |
| --- | --- |
| 기능 키 사용 | 오른쪽 엄지 중앙 키 Fn을 누른 채 위쪽 열의 해당 위치를 누릅니다. |
| 기호 입력 | Fn과 왼쪽 Q를 누른 채 기호를 누릅니다. |
| 커서 이동 | Fn과 왼쪽 W를 누른 채 오른쪽 I/J/K/L로 위/왼쪽/아래/오른쪽으로 이동합니다. |
| 숫자 패드 사용 | Fn과 왼쪽 E를 누른 채 오른쪽 숫자 패드를 사용합니다. |
| Bluetooth 프로필 선택 | Fn과 왼쪽 T를 누른 채 왼쪽 1–5를 누릅니다. |
| USB 또는 Bluetooth 우선 | Fn과 왼쪽 T를 누른 채 오른쪽 6은 USB, 7은 Bluetooth를 선택합니다. |
| RGB 켜기 또는 끄기 | Fn과 왼쪽 R을 누른 채 왼쪽 홈 행 바깥쪽 LCtrl을 누릅니다. |
| 게임 레이어 전환 | Fn을 누른 채 왼쪽 G를 누릅니다. 오른쪽 엄지 중앙 키를 누르면 돌아옵니다. |

[0 · 기본(QWERTY)](#layer-0) · [1 · 기능](#layer-1) · [2 · 기호](#layer-2) · [3 · 탐색](#layer-3) · [4 · 숫자 패드](#layer-4) · [5 · 미디어 및 RGB](#layer-5) · [6 · Bluetooth 및 설정](#layer-6) · [7 · 게임](#layer-7) · [동시 입력](#combos) · [매크로](#macros)

`Hold Lx`는 해당 레이어를 누르는 동안 활성화합니다. 청록색은 레이어 제어, 보라색은 RGB, `—`는 할당 없음입니다. ↻ 및 ↺는 인코더 회전 방향입니다.

<a name="layer-0"></a>

### 0 · 기본(QWERTY)

전원을 켜면 활성화됩니다. 수정 키는 개별 키입니다.

![기본(QWERTY) · 0](../keymap/layer-0.svg)

<a name="layer-1"></a>

### 1 · 기능

오른쪽 엄지 중앙의 Fn을 길게 누릅니다.

![기능 · 1](../keymap/layer-1.svg)

<a name="layer-2"></a>

### 2 · 기호

Fn과 왼쪽 Q를 누릅니다. 기호 표기는 컴퓨터의 미국식 QWERTY를 기준으로 합니다.

![기호 · 2](../keymap/layer-2.svg)

<a name="layer-3"></a>

### 3 · 탐색

Fn과 왼쪽 W를 누릅니다.

![탐색 · 3](../keymap/layer-3.svg)

<a name="layer-4"></a>

### 4 · 숫자 패드

Fn과 왼쪽 E를 누릅니다. 오른쪽 엄지 Enter는 숫자 패드 0이 됩니다.

![숫자 패드 · 4](../keymap/layer-4.svg)

<a name="layer-5"></a>

### 5 · 미디어 및 RGB

Fn과 왼쪽 R을 누릅니다. `core`에서 보라색 키 6개는 할당되지 않습니다.

![미디어 및 RGB · 5](../keymap/layer-5.svg)

<a name="layer-6"></a>

### 6 · Bluetooth 및 설정

Fn과 왼쪽 T를 누릅니다. Backspace는 현재 프로필의 페어링을 삭제합니다.

![Bluetooth 및 설정 · 6](../keymap/layer-6.svg)

<a name="layer-7"></a>

### 7 · 게임

Fn을 누른 채 왼쪽 G를 누릅니다. 오른쪽 엄지 중앙 키를 누르면 돌아옵니다.

![게임 · 7](../keymap/layer-7.svg)

<a name="combos"></a>

## 동시 입력

엄지 Space + Enter 키를 동시에 누른 채 왼쪽 5방향 스위치의 좌우를 누르면 연결된 두 화면의 [Color View 테마 6종](https://pandakblab.github.io/color-view/)을 전환합니다. 선택은 저장됩니다. 개별 키는 원래 기능을 유지하고 조합 중에는 Space, Enter 및 방향 키 입력이 전송되지 않습니다. 연결 진단용 USB 로그 펌웨어도 두 종류 제공됩니다.

<a name="macros"></a>

## 매크로

기본 ZMK 매크로는 없습니다.

## 기타 조작과 장치

QWERTY에서 왼쪽 5방향 스위치는 화살표와 Enter를 보냅니다. 오른쪽 인코더는 볼륨을 조절하고, 누르면 음소거합니다. 초기 RGB 밝기는 18%이고 기본으로 켜집니다. 저장된 값이 우선합니다. 왼쪽 화면은 분할 연결 및 왼쪽 배터리, 오른쪽 화면은 컴퓨터 연결 및 오른쪽 배터리를 표시합니다. 두 판다의 움직임이 동기화됩니다. 왼쪽에는 현재 레이어 번호와 이름이, 오른쪽에는 타이핑 속도(WPM)가 표시됩니다. 양쪽을 같은 빌드로 업데이트하세요. TPS43은 탭, 길게 눌러 끌기, 두 손가락 스크롤을 지원합니다.

[하드웨어 및 배선](../hardware.md) · [MIT](../../LICENSE)

## 대기 및 절전 모드

- 연결된 양쪽에서 **30초** 동안 입력이 없으면 양쪽 화면의 애니메이션이 멈춥니다. 화면은 정지 이미지를 유지하고 RGB 조명은 꺼지며 블루투스 연결은 유지됩니다.
- 배터리 전원으로 동작하는 오른쪽은 **3시간** 동안 입력이 없으면 깊은 절전 모드에 들어갑니다. 양쪽 모두 절전에 들어가기 전에 장착된 화면을 지우고 주변 장치의 전원을 차단합니다. 왼쪽은 연결이 끊긴 뒤 재연결을 위해 약 5초간 기다리며, 왼쪽의 무입력 시간도 기준을 충족하면 절전에 들어갑니다.
- 먼저 오른쪽 키를 눌러 깨웁니다. 왼쪽도 깊은 절전 상태라면 왼쪽 키도 누른 뒤 블루투스가 다시 연결될 때까지 기다립니다. 오른쪽에 USB 전원이 공급되면 오른쪽과 연결된 왼쪽은 깊은 절전에 들어가지 않습니다.
