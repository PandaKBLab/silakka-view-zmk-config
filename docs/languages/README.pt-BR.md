# Silakka Mod / Silakka View – Firmware ZMK

[English](../../README.md) · [简体中文](README.zh-CN.md) · [日本語](README.ja.md) · [Deutsch](README.de.md) · [Français](README.fr.md) · [Español](README.es.md) · **Português (Brasil)** · [한국어](README.ko.md) · [Italiano](README.it.md) · [Русский](README.ru.md) · [Polski](README.pl.md)

`main` atende à Silakka Mod R2 (2026-11-07), com 54 teclas MX, chave de cinco direções à esquerda e encoder EC11 com clique à direita. Usa controladores compatíveis com nice!nano v2. A metade direita se conecta ao computador via USB ou Bluetooth.

[Mapa de teclas padrão](#default-keymap) · [Download e gravação](#download-firmware) · [Edição no Studio](#studio)

<a name="download-firmware"></a>

## Download e gravação

Abra uma compilação bem-sucedida de `main` no Actions e baixe `silakka-view-firmware`. Pressione Reset duas vezes em cada controlador e copie o UF2 correspondente para a unidade que aparecer. As imagens abaixo incluem todos os recursos. O touchpad é opcional. [Compilações no Actions](https://github.com/PandaKBLab/silakka-view-zmk-config/actions/workflows/build.yml?query=branch%3Amain+is%3Asuccess)

- Esquerda — `silakka-mod-left-full.uf2`
- Direita — `silakka-mod-right-full.uf2`

Use os arquivos full com ou sem acessórios. O TPS43 é detectado ao iniciar. A conexão da tela é unidirecional. Sem a tela, o teclado inicia e continua enviando imagens.

Uma atualização normal mantém as teclas salvas e os pareamentos. Para apagá-los, grave `silakka-mod-settings-reset.uf2` e depois grave os arquivos normais.

<a name="studio"></a>

## Edição no Studio

Conecte um cabo USB de dados à metade direita. Selecione a porta serial do teclado no ZMK Studio ou no editor de teclas do DYA Studio e salve as alterações. A edição já está desbloqueada. Restore Stock Settings no ZMK Studio restaura o mapa de fábrica. [ZMK Studio](https://zmk.studio/) · [DYA Studio](https://studio.dya.cormoran.works/keymap)

Use um editor por vez. No DYA, você pode configurar até 8 combinações, 8 macros e 16 ações Tap Dance, além dos dois sentidos de rotação do botão em cada camada. Reserve a combinação das teclas de polegar Espaço e Enter para alternar os temas.

<a name="default-keymap"></a>

## Mapa de teclas padrão

**GUI · LAlt · Space**　|　**Enter · Adjust · Del**

| [0 · QWERTY](../keymap/layer-0.svg) | ↑ ↓ ← → · Enter | RGB · Swirl · 18% |
| --- | --- | --- |
| [1 · Lower](../keymap/layer-1.svg) | Space (segure, 200 ms) | Símbolos |
| [2 · Raise](../keymap/layer-2.svg) | Enter (segure, 200 ms) | Navegação e edição · I/J/K/L · F1–F12 |
| [3 · Adjust](../keymap/layer-3.svg) | Adjust (KEY53 · MO 3) | Ajustes · BT · RGB |
| [4](../keymap/layer-4.svg) · [5](../keymap/layer-5.svg) · [6](../keymap/layer-6.svg) · [7](../keymap/layer-7.svg) | Studio | Reserva transparente |

**Adjust**　1–5 → BT1–5 · 6 → USB · 7 → BLE · LShift → RGB · D/H → FX +/−

## Teste da matriz

Solte todas as teclas e aguarde 100 ms. Para iniciar ou encerrar o teste, pressione as quatro teclas juntas em até 160 ms e solte todas.

**Esc + Space + Enter + Backspace**

À esquerda, verifique 27 teclas e as cinco posições do seletor. À direita, verifique 27 teclas, pressione o botão giratório e gire nos dois sentidos. Amarelo indica tecla pressionada e verde indica tecla testada. Ao soltar tudo, confira se as duas telas mostram DONE.

**LEFT 32/32** · **RIGHT 30/30** · [English](../../README.md#factory-matrix-test)

<a name="combos"></a>

## Combinações

Segure Espaço + Enter simultaneamente e pressione Esquerda ou Direita no seletor de cinco direções para alternar entre os sete [temas Color View](https://pandakblab.github.io/color-view/) nas telas conectadas. A escolha é salva. As teclas isoladas funcionam normalmente; a combinação não envia Espaço, Enter nem setas.

<a name="macros"></a>

## Macros

O mapa padrão não contém macros ZMK.

## Outros controles e periféricos

Em QWERTY, a chave esquerda envia as setas e Enter. O encoder direito ajusta o volume e seu clique ativa o mudo. Com as configurações de fábrica, o RGB liga a 18%. Os valores salvos têm prioridade. A tela esquerda mostra o link entre as metades e a bateria local. A direita mostra a conexão ao computador e a bateria local. O tema padrão é Neon Rally, com animações sincronizadas. À esquerda aparecem o número e o nome da camada ativa e à direita a velocidade de digitação em WPM. Atualize as duas metades juntas. O TPS43 aceita toques, arraste após pressionar e rolagem com dois dedos.

[Hardware e ligações](../hardware.md) · [MIT](../../LICENSE)

## Espera e suspensão profunda

- Após **30 segundos** sem atividade nas duas metades conectadas, as duas animações param. As telas mantêm a imagem estática, o RGB apaga e o Bluetooth continua conectado.
- Após **3 horas** sem atividade, a metade direita entra em suspensão profunda se estiver usando a bateria. Antes de suspender, cada metade limpa a tela, se instalada, e desliga a alimentação dos periféricos. A metade esquerda aguarda cerca de cinco segundos após a perda do enlace para permitir a reconexão e entra em suspensão quando o próprio tempo de inatividade também é atingido.
- Pressione primeiro uma tecla na metade direita. Se a esquerda também estiver suspensa, pressione uma tecla nela e aguarde a reconexão do Bluetooth. A metade direita alimentada por USB permanece ativa, assim como a esquerda enquanto estiver conectada a ela.
