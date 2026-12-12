# Controles do PKSM — pesquisa e mapeamento

Como os controles do Pokémon Save Editor V2 se comparam aos do PKSM
(FlagBrew/PKSM), botão por botão e toque por toque. Pesquisa feita por
leitura do repositório `FlagBrew/PKSM` (branch `master`, era v10.4.x),
em 2026-12-06. Nada aqui foi inventado: cada linha da tabela tem a
fonte no repo; o que não foi achado está marcado como "não achado".

> **Atualização 2026-12-12 (reformulação Opção A):** a grade e a
> página usam os mesmos botões da Pokédex aprovada — D-pad/Circle
> Pad move, A abre/edita, B volta, L/R rola a grade de página (na
> página troca a variação), X espécies/formas na grade e clona na
> página, Y busca, START menu do contexto, SELECT segurado ajuda.
> A pesquisa abaixo é o registro histórico do mapeamento anterior
> (X = Ver todos, SELECT = espécies/formas, L/R = geração).

## 1. Como o PKSM lê controles (regras globais)

| Regra | Fonte no repo PKSM |
|---|---|
| O loop principal lê `hidTouchRead(&touch)` a cada frame e chama `currentScreen->doUpdate(&touch)` | `3ds/source/gui/gui.cpp`, `Gui::mainLoop` (L2185–2189) |
| SELECT segurado conta frames (`selectHelpFrames`); mais de 15 frames mostra o overlay de ajuda (Instructions) nas duas telas; enquanto a ajuda está visível, `update` (incluindo o toque) é pulado | `3ds/source/gui/gui.cpp` (L2089–2147) |
| O toque é só na tela de baixo (320x240); a tela de cima não tem toque | `3ds/source/gui/gui.cpp` + todas as telas (elementos interativos desenhados na tela de baixo) |
| Texto de ajuda do carregador: `"D-pad: Move   SELECT: Help"` | `assets/gui_strings/eng/controls.json`, chave `LOADER_INSTRUCTIONS_BOTTOM` |
| `Clickable::update`: dispara o callback a cada frame enquanto o toque está dentro do retângulo | `common/source/gui/Clickable.cpp` |
| `Button`: herda `Clickable::update` | `common/source/gui/Button.cpp` |
| `ClickButton::update`: edge-triggered — dispara 1x por toque (latch `isClicked`) | `common/source/gui/ClickButton.cpp` |
| `AccelButton::update`: dispara na hora e repete acelerando enquanto segurado (`slowTime`/`fastTime`) | `common/source/gui/AccelButton.cpp` |
| Listas (`Hid`): D-pad + L/R para paginar, com delay de repetição `DELAY_TICKS=50000000` | `common/include/gui/Hid.hpp`, `common/include/gui/IHid.hpp`, `common/include/gui/IHid.tcc`, `3ds/include/gui/Hid.hpp` |
| O `Hid` **não tem toque** — nas listas do PKSM o toque só existe nos botões/slots, nunca nas linhas da lista | `common/include/gui/IHid.tcc` (sem nenhuma leitura de toque) |
| Não há arrastar-para-rolar em lugar nenhum do PKSM (não achado) | — |

Textos de ajuda em inglês (verificados em
`assets/gui_strings/eng/controls.json`):

| Chave | Texto |
|---|---|
| `A_PICKUP` | "A: Pick up" |
| `A_SELECT` | "A: Select" |
| `B_BACK` | "B: Back" |
| `L_BOX_PREV` | "L: Previous box" |
| `R_BOX_NEXT` | "R: Next box" |
| `L_PAGE_PREV` | "L: Previous page" |
| `R_PAGE_NEXT` | "R: Next page" |
| `X_CLONE` | "X: Clone" |
| `X_SAVE` | "X: Save" |
| `X_SETTINGS` | "X: Settings" |
| `Y_ABSENT` | "Y: Absent games" |
| `Y_CURSOR_MODE` | "Y: Cursor mode" |
| `Y_SAVE_AND_LAUNCH` | "Y: Save & Launch" |
| `START_EXIT` | "START: Exit" |
| `START_EXTRA_FUNC` | "START: Extra functions" |
| `EDITOR_INST` | "Press A to select, B to go back" |
| `A_BOX_NAME` | "A: Box Name" |
| `BOX_SWAP` | "Swap boxes" |
| `GPSS_BROWSE` | "Browse GPSS" |

## 2. O que cada tela do PKSM faz (pesquisa)

### 2.1 Seleção de jogo/save — `TitleLoadScreen`

Fonte: `3ds/source/gui/screen/TitleLoadScreen.cpp`. Corroborado pela
página do PKSM no GameBrew ("D-Pad rola jogos/saves, A seleciona,
B desseleciona, X settings, Y absent, SELECT segurado = ajuda,
START = sair").

| Ação | PKSM |
|---|---|
| D-pad | Move entre ícones de jogos e linhas de save |
| A | Seleciona o jogo, depois o save |
| B | Desseleciona o jogo |
| X | Configurações (Settings) |
| Y | Jogos ausentes (SaveLoadScreen) |
| L / R | Aba 3DS / aba VC |
| START | Sair do PKSM |
| SELECT segurado | Ajuda |
| Toque | Abas (ToggleButton), linhas de save (ClickButton/AccelButton), botão LOAD, botão de wireless |

### 2.2 Menu principal — `MainMenu`

Fonte: `3ds/source/gui/screen/MainMenu.cpp`.

| Ação | PKSM |
|---|---|
| Toque | 6 botões grandes: Storage, Editor, Events, Scripts, Bag, Settings (MainMenuButton) + botão salvar + botão reboot |
| B | Voltar (com checagem de save) |
| X | Salvar |
| Y | Salvar e lançar o jogo |
| D-pad | **Não existe** — o menu do PKSM é só toque |

### 2.3 Caixas — `StorageScreen`

Fonte: `3ds/source/gui/screen/StorageScreen.cpp`. Corroborado pela
wiki do PKSM (Storage).

| Ação | PKSM |
|---|---|
| D-pad (com repetição) | Move o cursor na grade; índice 0 = nome da caixa |
| A | Pegar/soltar o Pokémon; na barra do nome da caixa = renomear |
| X | Clonar (com Pokémon selecionado); senão mostra o resumo (viewer) |
| Y | Cicla o modo do cursor (3 modos) |
| L / R | Caixa anterior/próxima (com repetição `hidKeysDownRepeat`) |
| ZL / ZR | Caixa do banco anterior/próxima |
| START | Menu extra (Sort/Filter/Storage group) |
| B | Voltar (trava `backHeld` anti-duplo) |
| Toque | Grade de ClickButtons (1º toque seleciona, 2º toque no mesmo slot = pegar = A), botões laterais VIEW/CLEAR/RELEASE/DUMP/CLONE/BACK, botão trocar caixas, setas prev/next (AccelButton), botão GPSS, barra do nome = renomear |

### 2.4 Escolher Pokémon para editar — `EditSelectorScreen`

Fonte: `3ds/source/gui/screen/EditSelectorScreen.cpp`.

| Ação | PKSM |
|---|---|
| D-pad (com repetição) | Move na grade + time |
| A | Abre o menu do viewer (botões EDIT/RELEASE/CLONE rotulados "A: EDIT", "Y: RELEASE", "X: CLONE"); no menu: A=Editar, X=Clonar, Y=Soltar, B=fechar |
| X | Clona direto |
| L + R juntos | Scanner QR |
| L / R | Caixa anterior/próxima |
| B | Voltar |
| Toque | ClickButton por slot (1º toque seleciona, 2º abre o menu), barra do nome, setas AccelButton, botão BACK (283,211,34,28), botão QR |

### 2.5 Editor do Pokémon — `EditorScreen`

Fonte: `3ds/source/gui/screen/EditorScreen.cpp`.

| Ação | PKSM |
|---|---|
| Toque | **Quase tudo é toque**: espécie, bola, forma, gênero, nível −/+, nature, habilidade, item, shiny toggle, Pokérus toggle, OT, apelido, amizade −/+, hex edit; botões grandes STATS/MOVES/MISC/SAVE; botão BACK. Nível/amizade −/+ são AccelButtons (segurar repete) |
| B | Voltar (confirma se não salvou) |
| Y | Tela Misc |
| START | Copiar TID/SID/OT do save |
| L / R | Pokémon anterior/próximo (`advanceMon`; não no modo emergência) |
| D-pad | **Não existe** no editor |

### 2.6 Editor de golpes — `MoveEditScreen`

Fonte: `3ds/source/gui/screen/MoveEditScreen.cpp`.

| Ação | PKSM |
|---|---|
| Toque | ClickButton por linha de golpe (4 golpes y=30+20i, 4 relearn y=140+20i); botão BACK |
| A | Trocar golpe (abre MoveOverlay) |
| Cima/Baixo | Move a seleção 0–7 (só `hidKeysDown`, sem repetição) |
| B | Voltar |

### 2.7 Seletores (espécie/golpe/nature/item) — `SearchableOverlay`

Fonte: `3ds/include/gui/overlay/SearchableOverlay.hpp`,
`3ds/include/gui/overlay/ListPickerOverlay.hpp`.

| Ação | PKSM |
|---|---|
| D-pad + L/R | Navega na lista (Hid, com repetição) |
| A | Confirmar |
| B | Cancelar |
| X | Busca por teclado (swkbd) |
| Toque | Tocar na barra de busca (ClickButton 75,30,170,23) abre a busca; filtro por substring, case-insensitive |

### 2.8 Wonder cards — `InjectSelectorScreen`

Fonte: `3ds/source/gui/screen/InjectSelectorScreen.cpp`.

| Ação | PKSM |
|---|---|
| D-pad + L/R | Lista Hid de 10 entradas, 2 colunas; L/R = página anterior/próxima |
| A | Selecionar/injetar (com aviso de não lançado) |
| X | Modo dump |
| L + R | QR |
| B | Voltar |
| Toque | Botão QR, filtros de idioma (ToggleButton), filtros de tipo |

## 3. Mapeamento — nossas telas × PKSM

O toque COMPLEMENTA os botões físicos, nunca os substitui. A tela de
cima não tem toque (igual ao PKSM): a tela de baixo desenha linhas e
botões tocáveis que espelham a seleção da tela de cima. O toque é
edge-triggered (só no frame em que `KEY_TOUCH` entra em
`hidKeysDown`), como o `ClickButton` do PKSM. 1º toque numa linha =
seleciona; 2º toque na linha já selecionada = a ação primária da
tela (geralmente A) — igual ao `clickIndex`/`clickBottomIndex` do
PKSM (`EditSelectorScreen.cpp`, `StorageScreen.cpp`). Os fluxos de
dupla confirmação (A 2x), as travas de vitrine/sem-save e o
backup/restore do `.bak` continuam valendo: o toque sintetiza a
tecla e o handler existente roda sem mudança.

### 3.1 Menu

Equivalente PKSM: `MainMenu`.

| Ação | Nosso botão/toque | Equivalente no PKSM | Fonte |
|---|---|---|---|
| Escolher item | Cima/Baixo; tocar na linha | Só toque nos botões (sem D-pad no PKSM) | `MainMenu.cpp` |
| Abrir | A; 2º toque na linha | Toque no botão | `MainMenu.cpp` |
| Alternar música | A na linha "Música" | Não existe no PKSM | — |
| Sair | START | START = Exit | `controls.json` (`START_EXIT`) |

### 3.2 Lista de saves

Equivalente PKSM: `TitleLoadScreen`.

| Ação | Nosso botão/toque | Equivalente no PKSM | Fonte |
|---|---|---|---|
| Escolher save | Cima/Baixo; tocar na linha | D-pad entre saves | `TitleLoadScreen.cpp` |
| Abrir o time | A; 2º toque na linha | A seleciona o save | `TitleLoadScreen.cpp` |
| Atualizar lista | X; botão [Atualizar] | Não existe (o PKSM escaneia ao abrir) | — |
| Voltar | B; botão [Voltar] | B desseleciona o jogo | `TitleLoadScreen.cpp` |
| Sair | START | START = Exit | `controls.json` (`START_EXIT`) |
| Trocar aba 3DS/VC | Não existe (só saves do SD) | L = aba 3DS, R = aba VC | `TitleLoadScreen.cpp` |

> Limite: a janela tocável da tela de baixo mostra 10 linhas (a de
> cima mostra 13). As linhas 11–13 só aparecem no topo até rolar —
> não cabem 13 linhas + botões + ajuda + mensagem em 240 px.

### 3.3 Time (editar Pokémon do save)

Equivalente PKSM: `EditSelectorScreen` + `StorageScreen`.

| Ação | Nosso botão/toque | Equivalente no PKSM | Fonte |
|---|---|---|---|
| Escolher slot | Cima/Baixo; tocar na linha | D-pad na grade + time | `EditSelectorScreen.cpp` |
| Nível 100 (2x) | A; botão [Nv 100]; 2º toque na linha | A = pegar/soltar (Storage); não existe "Nv 100" no PKSM | `StorageScreen.cpp` |
| Trocar Shiny (2x) | X; botão [Shiny] | X = Clonar (Storage) — função diferente, ver §4 | `StorageScreen.cpp` |
| Dinheiro MAX (2x) | SELECT; botão [$ MAX] | Não existe no PKSM | — |
| Restaurar .bak | Y | Não existe no PKSM | — |
| Voltar | B; botão [Voltar] | B = Back | `controls.json` (`B_BACK`) |
| Sair | START | START = Exit | `controls.json` (`START_EXIT`) |

### 3.4 Lista de Pokémon (Competitivo / História)

Equivalente PKSM: `InjectSelectorScreen` (lista Hid) +
`SearchableOverlay` (busca).

| Ação | Nosso botão/toque | Equivalente no PKSM | Fonte |
|---|---|---|---|
| Escolher Pokémon | Cima/Baixo; tocar na linha | D-pad na lista Hid (10 entradas, 2 colunas) | `InjectSelectorScreen.cpp` |
| Ver detalhes | A; 2º toque na linha | A = selecionar/injetar | `InjectSelectorScreen.cpp` |
| Pular geração | L/R | L/R = página anterior/próxima — função diferente, ver §4 | `InjectSelectorScreen.cpp` |
| Espécies/formas | SELECT | Não existe no PKSM | — |
| Busca por letra | Y; botão [Busca] (modal A–Z tocável) | X = busca por teclado (swkbd); tocar na barra de busca | `SearchableOverlay.hpp` |
| Alternar lista (Ver todos) | X; botão [Ver todos]/[Só do jogo] | X = modo dump (InjectSelector); X = Clonar (Storage) — ver §4 | `InjectSelectorScreen.cpp` |
| Voltar | B; botão [Voltar] | B = Back | `controls.json` (`B_BACK`) |
| Sair | START | START = Exit | `controls.json` (`START_EXIT`) |

### 3.5 Detalhes / confirmação de clone

Equivalente PKSM: `PkmSummary` / `ViewOverlay` (resumo do Pokémon).

| Ação | Nosso botão/toque | Equivalente no PKSM | Fonte |
|---|---|---|---|
| Clonar (2x) | A; botão [Clonar] | A = confirmar no viewer; X = Clonar (Storage) — ver §4 | `StorageScreen.cpp`, `EditSelectorScreen.cpp` |
| Editar build | X; botão [Editar] | A = EDIT no menu do viewer | `EditSelectorScreen.cpp` |
| Voltar | B; botão [Voltar] | B = Back | `controls.json` (`B_BACK`) |
| Sair | START | START = Exit | `controls.json` (`START_EXIT`) |

### 3.6 Tela de edição (build)

Equivalente PKSM: `EditorScreen`.

| Ação | Nosso botão/toque | Equivalente no PKSM | Fonte |
|---|---|---|---|
| Escolher campo | Cima/Baixo; tocar na linha | Só toque nos campos (sem D-pad no editor do PKSM) | `EditorScreen.cpp` |
| Abrir seletor do campo | A; 2º toque na linha | Tocar no campo (botão) | `EditorScreen.cpp` |
| Restaurar build original | Y; botão [Restaurar] | Não existe no PKSM | — |
| Voltar (mantém edições) | B; botão [Voltar] | B = voltar (confirma se não salvou) | `EditorScreen.cpp` |
| Sair | START | START = copiar TID/SID/OT do save — ver §4 | `EditorScreen.cpp` |
| Campo escondido (outra geração) | Tocar mostra "Este campo nao existe nesta geracao." | O editor do PKSM só mostra os campos do jogo carregado | `EditorScreen.cpp` |

### 3.7 Seletor de golpes / habilidade / nature / item

Equivalente PKSM: `SearchableOverlay` (+ `MoveEditScreen` para golpes).

| Ação | Nosso botão/toque | Equivalente no PKSM | Fonte |
|---|---|---|---|
| Escolher opção | Cima/Baixo; tocar na linha | D-pad na lista Hid | `SearchableOverlay.hpp` |
| Confirmar | A; 2º toque na linha | A = confirmar | `SearchableOverlay.hpp` |
| Cancelar | B; botão [Voltar] | B = cancelar | `SearchableOverlay.hpp` |
| Busca por letra | Y; botão [Busca] (modal A–Z tocável) | X = busca por teclado (swkbd) | `SearchableOverlay.hpp` |
| Limpar filtro | X; botão [Limpar] | Não existe no PKSM | — |
| Sair | START | START = Exit | `controls.json` (`START_EXIT`) |

### 3.8 Destino e slot do clone

Equivalente PKSM: `DecisionScreen` / `StorageOverlay` (escolha de destino).

| Ação | Nosso botão/toque | Equivalente no PKSM | Fonte |
|---|---|---|---|
| Escolher destino/slot | Cima/Baixo; tocar na linha | D-pad na grade | `EditSelectorScreen.cpp` |
| Confirmar / Clonar (2x) | A; 2º toque na linha | A = confirmar | `EditSelectorScreen.cpp` |
| Voltar | B; botão [Voltar] | B = Back | `controls.json` (`B_BACK`) |

### 3.9 Enciclopédia / Ajuda / Lista de TMs

Equivalente PKSM: `ConfigScreen` (lista) + `ScrollingTextScreen`
(texto rolável).

| Ação | Nosso botão/toque | Equivalente no PKSM | Fonte |
|---|---|---|---|
| Escolher tópico/TM | Cima/Baixo; tocar na linha | D-pad na lista | `ConfigScreen` / `Hid` |
| Ler | A; 2º toque na linha | A = confirmar | `SearchableOverlay.hpp` |
| Rolar o texto | Cima/Baixo | D-pad rola | `ScrollingTextScreen` |
| Voltar | B; botão [Voltar] | B = Back | `controls.json` (`B_BACK`) |
| Sair | START | START = Exit | `controls.json` (`START_EXIT`) |

> Na lista de TMs o toque só seleciona (não há ação de A nessa
> tela, igual aos botões).

### 3.10 Modal de busca por letra

Equivalente PKSM: busca do `SearchableOverlay` (teclado swkbd).

| Ação | Nosso botão/toque | Equivalente no PKSM | Fonte |
|---|---|---|---|
| Escolher letra | Cima/Baixo; tocar na célula A–Z | Teclado swkbd (X) | `SearchableOverlay.hpp` |
| Aplicar filtro | A; botão [Aplicar]; 2º toque na mesma letra | A = confirmar | `SearchableOverlay.hpp` |
| Limpar filtro | X; botão [Limpar] | Não existe no PKSM | — |
| Cancelar | B; botão [Cancelar] | B = cancelar | `SearchableOverlay.hpp` |

## 4. Diferenças do PKSM (decididas pelo usuário, mantidas)

1. **X não é Clonar.** No PKSM, X = Clonar (Storage/EditSelector) e
   X = modo dump (InjectSelector). Aqui X = alternar lista (Ver
   todos, Opção B, decisão do usuário 2026-12-05), Shiny no time e
   Editar no build. Clonar aqui é A (com dupla confirmação).
2. **L/R não paginam a lista.** No PKSM, L/R = página anterior/
   próxima nas listas Hid e caixa anterior/próxima nas caixas. Aqui
   L/R = pular geração (decisão do usuário). A paginação aqui é
   automática: a seleção passa de página ao chegar ao fim.
3. **SELECT não abre ajuda.** No PKSM, SELECT segurado (>15 frames)
   abre o overlay de ajuda e pausa a tela. Aqui SELECT =
   espécies/formas (lista) e dinheiro MAX (time), por decisão do
   usuário. A ajuda completa vive neste documento; a tela de baixo
   mostra a ajuda condensada de cada tela.
4. **START não tem função por tela.** No PKSM, START = sair (tela de
   título), funções extras (Storage) ou copiar TID/SID/OT (editor).
   Aqui START = minimizar/sair em todas as telas (decisão do usuário).
5. **Y tem outras funções.** No PKSM, Y = jogos ausentes (título),
   modo do cursor (Storage), salvar e lançar (menu) ou Misc (editor).
   Aqui Y = busca por letra (lista/seletor), restaurar .bak (time)
   e restaurar build original (edição).
6. **Menu e editor têm D-pad.** O `MainMenu` e o `EditorScreen` do
   PKSM são só toque (sem D-pad). Aqui Cima/Baixo também navegam —
   o toque complementa, nunca substitui.
7. **Linhas de lista são tocáveis.** As listas Hid do PKSM não têm
   toque nas linhas — só D-pad/L/R, e o toque só existe em botões e
   filtros. Aqui tocar numa linha seleciona (e o 2º toque confirma),
   por exigência da tarefa. É uma extensão além do PKSM, anotada
   aqui de propósito.
8. **Dupla confirmação (A 2x).** O PKSM não tem esse padrão; aqui
   clonar, Nível 100, Shiny e dinheiro MAX pedem A duas vezes
   (segurança do save, decisão do usuário). O toque respeita: o 2º
   toque arma, o 3º executa.
9. **Sem ZL/ZR e sem C-stick/C-pad.** O PKSM usa ZL/ZR para trocar
   de caixa do banco; aqui não há ZL/ZR (Old 3DS/2DS não têm esses
   botões — regra de compatibilidade com todos os modelos 3DS).
   Não foi achado uso do C-pad/C-stick para navegação nas telas
   lidas do PKSM.
10. **Sem arrastar-para-rolar.** Não existe no PKSM e não foi
    implementado aqui: o toque é só tap (selecionar/executar).
11. **Busca por letra, não teclado.** O PKSM usa o teclado do
    sistema (swkbd) com filtro por substring. Aqui a busca é um
    modal A–Z (grade tocável 13×2) com filtro por inicial.
12. **Editor edita build, não o Pokémon vivo.** O `EditorScreen` do
    PKSM edita o Pokémon que está no save. Aqui a tela de edição
    edita uma cópia (build) que depois é clonada para o save — por
    isso não existem "pegar/soltar/mover" nem grade de caixas.

## 5. O que não foi possível replicar

- **Overlay de ajuda por SELECT segurado** (`gui.cpp`): não
  implementado — SELECT já é espécies/formas e dinheiro MAX por
  decisão do usuário. A ajuda condensada está sempre na tela de
  baixo e a completa neste documento.
- **Abas 3DS/VC (L/R no título)**: não se aplica — só lemos saves
  do SD, sem lista de títulos instalados.
- **Grade de caixas com pick up / mover / trocar caixas**: não
  existe no app — o clone vai para o time ou para o primeiro
  espaço livre da caixa.
- **Scanner QR (L+R)**: não existe no app.
- **GPSS / Eventos / Scripts / Bag**: fora do escopo deste editor.
- **Salvar e lançar o jogo (Y no menu)**: não existe no app.
- **Teclado swkbd**: substituído pelo modal A–Z (ver §4 item 11).
- **Toque com repetição (AccelButton)**: os botões −/+ de nível e
  amizade do editor do PKSM repetem enquanto segurados; aqui não há
  botões −/+ (o nível é fixo no build) e o toque é só edge-triggered.

## 6. Implementação (resumo técnico)

- `source/main.c`:
  - Geometria compartilhada: `TCH_Y0 8`, `TCH_H_LISTA 13`,
    `TCH_H_CURTA 15`, `TCH_X 8`, `TCH_W 304`,
    `TCH_H_BOTAO 20`, `TCH_BOTOES_Y(n, step)`.
  - Helpers: `touchDentro()`, `touchLinha()`,
    `drawTouchButton()`.
  - `drawBottomTouch()`: desenha as linhas/botões tocáveis de cada
    tela na tela de baixo e devolve a próxima y livre.
  - `drawBottom()`: grade A–Z + botões no modal de letra; nas
    demais telas chama `drawBottomTouch()` e depois a ajuda
    condensada (2–3 linhas), a linha de confirmação e a mensagem.
    O título `--- CONTROLES ---` e as duas linhas estáticas de
    backup saíram da tela de baixo (a info de backup já está na
    tela de cima, no time e no destino do clone; cada
    backup/restore aparece na linha de mensagem).
  - `handleTouch()`: lê o toque e devolve bits de `hidKeysDown()`
    a sintetizar (ex.: `KEY_A` no 2º toque na linha selecionada)
    ou só muda a seleção (`*acted = 1`).
  - Loop principal: `hidTouchRead` só no frame em que `KEY_TOUCH`
    entra em `hidKeysDown()`; `kDown |= handleTouch(...)`.
- `tools/stubs/3ds.h`: acrescentados `touchPosition` e
  `hidTouchRead` (assinaturas reais da libctru).
- Verificação: `sh tools/check_sintaxe.sh` (zero warnings) e
  `python3 tools/check_sprites.py` (OK).
- Não mexido: `README.md`, `source/sprite.c`, música NDSP,
  filtro Opção B, aura vermelha, multi-geração Gen 1–7, backup/
  verificação/restore do `.bak`, RSF 64MB.
