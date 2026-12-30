# Silakka Mod / Silakka View – Firmware ZMK

[English](../../README.md) · [简体中文](README.zh-CN.md) · [日本語](README.ja.md) · [Deutsch](README.de.md) · [Français](README.fr.md) · [Español](README.es.md) · **Português (Brasil)** · [한국어](README.ko.md) · [Italiano](README.it.md) · [Русский](README.ru.md) · [Polski](README.pl.md)

`main` atende à Silakka Mod R2 (2026-11-07), com 54 teclas MX, chave de cinco direções à esquerda e encoder EC11 com clique à direita. Usa controladores compatíveis com nice!nano v2. A metade direita se conecta ao computador via USB ou Bluetooth. A placa original usa a branch [`old`](https://github.com/PandaKBLab/silakka-view-zmk-config/tree/old).

[Mapa de teclas padrão](#default-keymap) · [Download e gravação](#download-firmware) · [Edição no Studio](#studio)

<a name="download-firmware"></a>

## Download e gravação

Abra uma compilação bem-sucedida de `main` no Actions e baixe `silakka-view-firmware`. Pressione Reset duas vezes em cada controlador e copie o UF2 correspondente para a unidade que aparecer. As imagens abaixo incluem todos os recursos. O touchpad é opcional. [Compilações no Actions](https://github.com/PandaKBLab/silakka-view-zmk-config/actions/workflows/build.yml?query=branch%3Amain+is%3Asuccess)

- Esquerda — `silakka-mod-left-full.uf2`
- Direita — `silakka-mod-right-full.uf2`

| Variante | Ação |
| --- | --- |
| `core` | Teclas, chave de cinco direções e encoder |
| `rgb` | Adiciona RGB |
| `display-rgb` | Adiciona Color View e RGB |
| `tps-rgb` | Adiciona TPS43 e RGB |
| `full` | Adiciona Color View, TPS43 e RGB |

Uma atualização normal mantém as teclas salvas e os pareamentos. Para apagá-los, grave `silakka-mod-settings-reset.uf2` e depois grave os arquivos normais.

<a name="studio"></a>

## Edição no Studio

Conecte um cabo USB de dados à metade direita. Selecione a porta serial do teclado no ZMK Studio ou no editor de teclas do DYA Studio e salve as alterações. A edição já está desbloqueada. Restore Stock Settings no ZMK Studio restaura o mapa de fábrica. [ZMK Studio](https://zmk.studio/) · [DYA Studio](https://studio.dya.cormoran.works/keymap)

Use um editor por vez. No DYA, você pode configurar até 8 combinações, 8 macros e 16 ações Tap Dance, além dos dois sentidos de rotação do botão em cada camada. Reserve a combinação das teclas de polegar Espaço e Enter para alternar os temas.

<a name="default-keymap"></a>

## Mapa de teclas padrão

A camada base é QWERTY. Todas as oito camadas estão configuradas. Os diagramas mostram as 54 teclas, os cinco contatos da chave esquerda e o clique do encoder direito.

### Início rápido

| Ação | Como fazer |
| --- | --- |
| Teclas de função | Segure Fn, a tecla central do polegar direito, e pressione a posição correspondente na fileira superior. |
| Digitar símbolos | Segure Fn e Q à esquerda, depois pressione o símbolo. |
| Mover o cursor | Segure Fn e W à esquerda. Use I/J/K/L à direita para cima/esquerda/baixo/direita. |
| Usar o teclado numérico | Segure Fn e E à esquerda e use o teclado numérico à direita. |
| Selecionar um perfil Bluetooth | Segure Fn e T à esquerda e pressione 1–5 à esquerda. |
| Preferir USB ou Bluetooth | Segure Fn e T à esquerda e pressione 6 para USB ou 7 para Bluetooth à direita. |
| Ligar ou desligar o RGB | Segure Fn e R à esquerda e pressione LCtrl na ponta externa da fileira central esquerda. |
| Entrar ou sair do modo de jogo | Segure Fn e pressione G à esquerda. Pressione a tecla central do polegar direito para sair. |

[0 · Base (QWERTY)](#layer-0) · [1 · Função](#layer-1) · [2 · Símbolos](#layer-2) · [3 · Navegação](#layer-3) · [4 · Teclado numérico](#layer-4) · [5 · Mídia e RGB](#layer-5) · [6 · Bluetooth e configuração](#layer-6) · [7 · Jogo](#layer-7) · [Combinações](#combos) · [Macros](#macros)

`Hold Lx` ativa uma camada enquanto a tecla estiver pressionada. Ciano indica controle de camada, roxo indica RGB e `—` indica uma posição sem atribuição. ↻ e ↺ indicam o sentido do encoder.

<a name="layer-0"></a>

### 0 · Base (QWERTY)

Ativa ao ligar. Os modificadores têm teclas próprias.

![Base (QWERTY) · 0](../keymap/layer-0.svg)

<a name="layer-1"></a>

### 1 · Função

Segure Fn, a tecla central do polegar direito.

![Função · 1](../keymap/layer-1.svg)

<a name="layer-2"></a>

### 2 · Símbolos

Segure Fn e Q à esquerda. Os símbolos seguem o QWERTY dos EUA no computador.

![Símbolos · 2](../keymap/layer-2.svg)

<a name="layer-3"></a>

### 3 · Navegação

Segure Fn e W à esquerda.

![Navegação · 3](../keymap/layer-3.svg)

<a name="layer-4"></a>

### 4 · Teclado numérico

Segure Fn e E à esquerda. O Enter do polegar direito vira o 0 numérico.

![Teclado numérico · 4](../keymap/layer-4.svg)

<a name="layer-5"></a>

### 5 · Mídia e RGB

Segure Fn e R à esquerda. As seis teclas roxas ficam sem atribuição no `core`.

![Mídia e RGB · 5](../keymap/layer-5.svg)

<a name="layer-6"></a>

### 6 · Bluetooth e configuração

Segure Fn e T à esquerda. Backspace limpa o pareamento do perfil atual.

![Bluetooth e configuração · 6](../keymap/layer-6.svg)

<a name="layer-7"></a>

### 7 · Jogo

Segure Fn e pressione G à esquerda. Pressione a tecla central do polegar direito para voltar.

![Jogo · 7](../keymap/layer-7.svg)

<a name="combos"></a>

## Combinações

Segure Espaço + Enter simultaneamente e pressione Esquerda ou Direita no seletor de cinco direções para alternar entre os seis [temas Color View](https://pandakblab.github.io/color-view/) nas telas conectadas. A escolha é salva. As teclas isoladas funcionam normalmente; a combinação não envia Espaço, Enter nem setas. Há duas imagens de diagnóstico USB.

<a name="macros"></a>

## Macros

O mapa padrão não contém macros ZMK.

## Outros controles e periféricos

Em QWERTY, a chave esquerda envia as setas e Enter. O encoder direito ajusta o volume e seu clique ativa o mudo. Com as configurações de fábrica, o RGB liga a 18%. Os valores salvos têm prioridade. A tela esquerda mostra o link entre as metades e a bateria local. A direita mostra a conexão ao computador e a bateria local. Os dois pandas se movem em sincronia. À esquerda aparecem o número e o nome da camada ativa e à direita a velocidade de digitação em WPM. Atualize as duas metades juntas. O TPS43 aceita toques, arraste após pressionar e rolagem com dois dedos.

[Hardware e ligações](../hardware.md) · [MIT](../../LICENSE)

## Espera e suspensão profunda

- Após **30 segundos** sem atividade nas duas metades conectadas, as duas animações param. As telas mantêm a imagem estática, o RGB apaga e o Bluetooth continua conectado.
- Após **3 horas** sem atividade, a metade direita entra em suspensão profunda se estiver usando a bateria. Antes de suspender, cada metade limpa a tela, se instalada, e desliga a alimentação dos periféricos. A metade esquerda aguarda cerca de cinco segundos após a perda do enlace para permitir a reconexão e entra em suspensão quando o próprio tempo de inatividade também é atingido.
- Pressione primeiro uma tecla na metade direita. Se a esquerda também estiver suspensa, pressione uma tecla nela e aguarde a reconexão do Bluetooth. A metade direita alimentada por USB permanece ativa, assim como a esquerda enquanto estiver conectada a ela.
