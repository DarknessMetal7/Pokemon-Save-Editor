# Pokemon Save Editor — V2 (PKSM-Core)

Editor de saves de Pokémon para Nintendo 3DS, por **Darkness Metal**.

Edite o save do seu jogo Pokémon **direto no 3DS**, sem PC: dinheiro
máximo, nível 100, trocar shiny e **clonar Pokémon pré-montados**
para o time ou para a caixa — **todos os 1025 Pokémon (Gens 1–9)**,
cada um com um build competitivo semi-pronto e um build de história,
que você pode **editar** (golpes, habilidade, nature e item) antes de
clonar. Tudo em português brasileiro, com enciclopédia dentro do app,
**sprites dos Pokémon** nas telas de lista, detalhes e time — como
no PKSM original — e **música de fundo** (a mesma do PKSM 6.x).

> **Aviso importante:** esta é a versão 2 e **não foi testada em um
> save real nem em um 3DS**. O motor de saves agora é o PKSM-Core
> (o mesmo do PKSM, testado por milhares de pessoas), mas a nossa
> integração (shim + interface) nunca rodou num console. **Faça
> backup no Checkpoint antes de usar** e teste primeiro num save
> descartável. Se o jogo recusar o save, restaure o `.bak` com o
> botão Y do app (ou o backup do Checkpoint).

## Licença (GPL-3.0) e créditos

**Este projeto é GPL-3.0** (ver o arquivo `LICENSE`). A mudança
aconteceu na V2 porque o motor de saves passou a ser o
**PKSM-Core**, do **FlagBrew** (https://github.com/FlagBrew/PKSM-Core),
licenciado em GPL-3.0. Ao usar código GPL, o projeto inteiro passa a
seguir a GPL-3.0: o código-fonte (inclusive este repositório) tem que
permanecer público e com os créditos mantidos.

Créditos do motor (do README do PKSM-Core):

- **Bernardo Giordano** — código original de edição do PKSM
- **Admiral Fish** e **piepie62** — reescrita para C++
- **kwsch** — PKHeX, do qual a maior parte do código é traduzida
- **SciresM** — pesquisa de formato e o memecrypto
- **Epicpkmn11** — por convencer a separar o core e o conteúdo de Gen 3

Nossas partes (listas de builds, enciclopédia, interface em pt-BR,
ícone e banner) são nossas, mas como o programa como um todo usa o
PKSM-Core, ele é distribuído sob a GPL-3.0. A V1 era código escrito
do zero sem nenhuma licença formal; a partir da V2 a licença é a
GPL-3.0.

## O que é o PKSM-Core e como ele entra aqui

O PKSM-Core é a biblioteca C++ de edição de saves do PKSM (FlagBrew):
classes `PK1`–`PK7`, `SavXY`/`SavORAS`/`SavSUMO`/`SavUSUM`,
criptografia de PKM, recálculo de checksum e re-assinatura do save
(`finishEditing`) e verificação (`checksumsValid`).

Ele **não é copiado** para dentro deste repositório: ele entra como
pasta `core/` (ver `.gitmodules` — aponta para
https://github.com/FlagBrew/PKSM-Core, branch `master`).
**Atenção: o repositório NÃO tem um submódulo git de verdade.**
O upload via interface web do GitHub não cria a entrada `core`
(gitlink) na árvore — só o arquivo `.gitmodules` existe — então
o checkout do Actions não baixa nada. Por isso o workflow baixa
o core com `git clone` no passo "Clonar PKSM-Core" (ver
`.github/workflows/build.yml`), fixado no commit de
`docs/pin-core.md`. Os submódulos do próprio core (`memecrypto`
e `pcg-cpp`) vêm junto com o clone recursivo. O download
acontece no GitHub Actions; para build local, clone o core
manualmente para a pasta `core/` antes do `make` (ver a seção
"Build (GitHub Actions)" abaixo).

Arquitetura da V2:

```
main.c (interface pt-BR, menus, confirmacoes, .bak, sprites)
  ├─ sprite.c/.h + lodepng.c/.h (sprite do SD sob demanda)
  └─ savefile.c (adaptador: API antiga -> shim; arquivo/.bak)
       └─ pksmcore_wrap.cpp/.h (shim C++ fino, extern "C")
            └─ core/ = PKSM-Core (Sav, PKX, crypto, checksums)
```

- `source/pksmcore_wrap.h` — API em C puro que o nosso código C
  chama (abrir save, dinheiro, ler/escrever time e caixa, nível 100,
  shiny, clonar build). O header lista as assinaturas exatas do core
  usadas, com as fontes.
- `source/pksmcore_wrap.cpp` — traduz entre as nossas structs e as
  classes do core. O buffer do save continua sendo um `malloc` do
  lado C: o shim o referencia com um `shared_ptr` de deleter vazio
  (não é dono do buffer) e o `Sav` do core edita esse buffer em
  place; o C continua gravando o buffer no disco como antes. A
  sessão do shim é fechada (`savefile_close()`) antes do `free()`.
- `source/savefile.c` — mesma API externa da V1 (o `main.c` quase
  não mudou); por dentro, delega tudo ao shim.
- `source/listas_full.h/.c` — as TABELAS completas: 1025 espécies
  com builds competitivo + história, 289 formas, learnsets por
  geração, itens e habilidades editáveis. Geradas por
  `tools/gerar_listas_full.py` a partir dos CSVs do pacote pksmfull
  (ver "Todos os Pokémon + aura vermelha"). A construção do PKM
  (`build_pkm()` da V1) foi para dentro do shim.
- `source/listas.c` — **legado, sem uso**: as tabelas antigas de
  30+30. Continua no projeto só porque `tools/check_sintaxe.sh` o
  compila; nenhuma parte do app lê mais essas tabelas.
- `source/audio.h/.c` + `source/minimp3.h` — música de fundo
  (NDSP + minimp3, ver "Música de fundo").
- `source/pkcrypto.c/.h` — **apagados**. Criptografia de PKM,
  checksums e shiny agora são do core.
- `include/PKSMCORE_CONFIG.h` — config do core:
  `_PKSMCORE_LANG_FOLDER` e `_PKSMCORE_PERSONAL_FOLDER`
  (a pasta personal é obrigatória — ver a seção acima);
  `_PKSMCORE_EXTRA_LANGUAGES` não é usado.

## Jogos suportados

| Jogo | Title ID | Tamanho do `main` |
|---|---|---|
| Pokémon X | 0004000000055D00 | 0x65600 |
| Pokémon Y | 0004000000055E00 | 0x65600 |
| Pokémon Omega Ruby | 000400000011C400 | 0x76000 |
| Pokémon Alpha Sapphire | 000400000011C500 | 0x76000 |
| Pokémon Sun | 0004000000164800 | 0x6BE00 |
| Pokémon Moon | 0004000000175E00 | 0x6BE00 |
| Pokémon Ultra Sun | 00040000001B5000 | 0x6CC00 |
| Pokémon Ultra Moon | 00040000001B5100 | 0x6CC00 |

## Requisitos

- Nintendo 3DS com **Luma3DS** (CFW) e **Homebrew Launcher** (para o
  `.3dsx`) ou **FBI** (para instalar o `.cia`).
- **Checkpoint** instalado: abra o jogo nele e faça o backup do save
  antes de editar. O editor lê o arquivo `main` descriptografado que
  o Checkpoint cria em `3ds/Checkpoint/saves/`.

## Instalação

1. Baixe o artefato `PokemonSaveEditor` na aba **Actions** deste
   repositório (tem `.cia`, `.3dsx` e `.smdh`).
2. `.cia`: copie para o SD e instale pelo FBI.
   `.3dsx` + `.smdh`: copie para `3ds/PokemonSaveEditor/` no SD e
   abra pelo Homebrew Launcher.
3. Abra o Checkpoint, escolha o jogo Pokémon e faça o backup.
4. Abra o Pokemon Save Editor.

## Controles

### Menu principal
- **D-pad**: escolher — **A**: abrir — **START**: sair
- Opções: Meus Saves / Lista COMPETITIVO / Lista HISTÓRIA / Enciclopédia / Música: ligada/desligada (A muta/desmuta; a escolha fica salva)

### Meus Saves (time)
- **D-pad**: escolher o slot do time — **A**: nível 100 (aperte 2x)
- **X**: trocar shiny (aperte 2x) — **SELECT**: dinheiro MAX (aperte 2x)
- **B**: voltar — **Y**: restaurar o backup `.bak` — **START**: sair

### Listas de builds (todos os Pokémon)
- **D-pad**: navegar (10 por página) — **A**: ver detalhes
- **L/R**: pular de geração — **Y**: busca por letra — **SELECT**: alternar espécies/formas
- Na tela de detalhes: **A** (2x) clona o Pokémon — **X**: editar o build (só se for clonável e houver save carregado)
- Depois escolha o destino: **Time** (escolhe o slot — o Pokémon que
  estiver lá é **substituído**) ou **Caixa** (primeiro espaço livre).
- Se nenhum save estiver carregado, o app pede para escolher o save.
- Pokémon de jogos posteriores (só de vitrine) têm **aura vermelha**
  ao redor do quadro e **não podem ser clonados** — o app recusa e
  não escreve nada (ver "Todos os Pokémon + aura vermelha" abaixo).

### Tela de edição (X nos detalhes)
- **D-pad**: escolher o campo (Golpe 1–4, Habilidade, Nature, Item) — **A**: abrir o seletor de opções — **B**: voltar aos detalhes mantendo as edições — **Y**: restaurar o build original
- No seletor: **D-pad** navega (10 por página), **Y** busca por letra, **A** escolhe. Opções incompatíveis com o jogo carregado aparecem em vermelho com "(vitrine)" e **não podem ser escolhidas**.

### Enciclopédia / Ajuda
- Tópicos: Nature, Ability, Itens segurados, TM e HM, Key Items,
  Shiny e Pokérus, além da lista completa de TMs (TM01–TM100) e do
  tópico Sobre / Créditos (música de fundo e como mutar).
- **D-pad**: rolar — **B**: voltar.

## Todos os Pokémon + aura vermelha

As listas antigas de **30 competitivos + 30 de história deixaram de
existir como limite do editor** ("esquece esses 30"): o editor agora
lista **todas as 1025 espécies (Gens 1–9)**, cada uma com dois builds
clonáveis — um **competitivo** (variação 1 do pacote pksmfull) e um
de **história/pós-game**. Os builds curados do pksmfull que caem na
variação 1 (7 competitivos e 30 de história) continuam marcados como
**[curado]** nos detalhes; os demais builds foram gerados a partir
dos dados oficiais e marcados como **[gerado]**.

Contagens (conferidas contra os CSVs do pacote pksmfull):

| Jogo carregado | Espécies clonáveis | Só de vitrine |
|---|---|---|
| Gen 6 (X/Y, ORAS) | 721 | 304 |
| Gen 7 (SM/USUM) | 807 | 218 |

- **Formas:** 289 entradas próprias (SELECT alterna espécies/formas).
  Só **1 forma é clonável: Rotom-Wash** (forma 2, com build próprio).
  As outras 288 são só de vitrine — incluindo Landorus-Therian, cuja
  entrada de espécie #645 **já é** a forma Therian (por isso não há
  entrada de forma separada para ela).
- **Sem save carregado**, a lista abre na visão Gen 7 (a mais
  permissiva) e avisa na tela de baixo.

### O que é "só de vitrine" (showcase)

Pokémon de **jogos posteriores ao save carregado** (ex.: espécies de
Gen 8/9 num save de Sun/Moon) **não existem naquele jogo** e não
podem ser clonados. Eles continuam **visíveis com todas as
informações** (tipos, jogos, golpes, habilidade, item) — só não
podem entrar no save. A regra vale também para formas, itens,
natures e habilidades de jogos posteriores, e **incompatibilidade
não confirmada = vitrine por padrão**.

### A aura vermelha

O Pokémon showcase-only tem uma **aura vermelha ao redor do quadro**
(o cartão com o sprite e o nome): 3 contornos concêntricos vermelhos
(externo translúcido, meio, interno vivo), nas telas de **lista** e
de **detalhes/confirmação de clone**. É um marcador visual a mais,
além do texto "[VITRINE]" na lista e "SO DE VITRINE — nao pode
clonar neste jogo" nos detalhes. Os Pokémon clonáveis continuam com
o visual normal, sem aura. No seletor de opções da tela de edição
não há quadro de sprite — lá o equivalente é a linha em vermelho
com "(vitrine)" (ver a seção de edição abaixo).

### A trava de vitrine (o app não deixa clonar)

A recusa acontece em **dois lugares**: a tela de detalhes recusa o
A de um Pokémon showcase ("So de vitrine neste jogo. Nao pode
clonar."), e a função de clone (`doClone()`) tem uma **trava no
início, antes de qualquer backup ou escrita**: se o build for
vitrine no jogo atual, ela retorna erro e **não escreve nada** no
save. Nenhum caminho do app chega a escrever um Pokémon showcase.

## Builds semi-prontos e tela de edição

Todo Pokémon escolhido no editor **já vem com os 4 golpes +
habilidade + nature + item**, semi-prontos para competitivo (base:
os builds competitivos do pksmfull, variação 1 de cada espécie).
Você pode usar o build como está ou **modificar tudo** na tela de
edição (**X** na tela de detalhes — só para builds clonáveis e com
save carregado).

Na tela de edição, cada campo abre um seletor com **só opções
legais para o Pokémon e o jogo carregado**:

- **Golpes:** só os que o Pokémon **aprende de verdade naquele
  jogo** (tabela de learnset por espécie e geração — 79.704 entradas,
  construída a partir dos dados oficiais da veekun/PokeAPI, unindo o
  learnset da espécie com o das suas pré-evoluções, porque um Pokémon
  aprende golpes como pré-evolução e evolui mantendo-os). Os 3 golpes
  dos outros slots não aparecem como opção. Golpes de jogos
  posteriores aparecem em vermelho com "(vitrine)" e **não podem ser
  escolhidos**.
- **Habilidade:** só as habilidades possíveis do Pokémon (hab1, hab2
  e oculta); formas só têm a habilidade do próprio build.
- **Nature:** as 25 existentes, todas selecionáveis.
- **Item:** só itens existentes no jogo carregado (62 itens editáveis,
  todos de Gen 6 e Gen 7), mais "Nenhum".

As edições valem **só para a sessão** (o build original não é
alterado nas tabelas): **B** volta aos detalhes mantendo as edições,
**Y** restaura o build original. Ao trocar de espécie, as edições
são descartadas.

**Ressalva conhecida — Rotom-Wash:** o seletor de golpes usa o
learnset da espécie base (Rotom), então o **Hydro Pump** (golpe
exclusivo da forma Wash) **não aparece** como opção na edição — o
build curado do Rotom-Wash já vem com os golpes corretos, mas não
dá para (re)escolher o Hydro Pump ali. Para corrigir, o gerador
(`tools/gerar_listas_full.py`) precisaria incluir os golpes de
forma no learnset — ficou para depois.

**Nota — Gengar muda de habilidade conforme a geração:** em
X/Y/ORAS o slot 0 é Levitate; em Sun/Moon/Ultra Sun/Moon o slot 0
é Cursed Body (a Levitate foi removida no Gen 7). A habilidade do
clone vem do slot, pela tabela Personal do save — e a tela de
detalhes mostra a habilidade certa para o save carregado (sem save
carregado, mostra a da lista, Levitate). A enciclopédia (tópico
Ability) explica a diferença. Gengar é o único Pokémon das listas
cuja habilidade mudou entre Gen 6 e Gen 7.

**Como as listas são geradas:** os dados completos vivem em
`source/listas_full.c` / `source/listas_full.h`, gerados por
`tools/gerar_listas_full.py` a partir dos CSVs do pacote pksmfull
(`lista_competitiva.csv` variação 1, `lista_historia.csv`,
`data/especies.csv`, `data/formas.csv`) e dos dados de learnset da
veekun/PokeAPI. O relatório da geração está em
`tools/gerar_listas_full_report.json` (4.020 golpes foram trocados
por equivalentes legais na geração — 2 correções foram em builds
curados do Glaceon de história: Freeze-Dry e Focus Blast, que o
Glaceon não aprende em Gen 6/7, viraram Blizzard e Hyper Beam). O
arquivo antigo `source/listas.c` (30+30) **não é mais a fonte das
listas** — ele continua no projeto sem uso (só porque
`tools/check_sintaxe.sh` o compila); para mudar um build, edite o
CSV de origem e rode o gerador de novo. **Não invente dados de
builds competitivos que você não conhece** — só inclua sets que
você conferiu (Smogon, Serebii ou o próprio jogo).

## Sprites dos Pokémon

O app mostra o **sprite do Pokémon selecionado** na tela de cima,
como o PKSM original:

- **Lista de builds:** sprite do Pokémon selecionado, à direita.
- **Detalhes do clone:** sprite grande, ao lado dos dados do build.
- **Destino do clone (time/caixa):** sprite do Pokémon a clonar.
- **Time:** sprite do Pokémon do slot selecionado.

A interface era de console de texto na V2; para mostrar os sprites
ela virou **gráfica (citro2d)**, com fundo escuro e textos em
pt-BR — os menus, os controles e o fluxo de clone são os mesmos
de antes. Na tela de detalhes, as descrições de nature e item
ficaram só na enciclopédia (não cabiam com o sprite); a descrição
da habilidade e a da build continuam na tela.

### De onde vêm os sprites

Os sprites **não vão embutidos no `.cia`/`.3dsx`**: ficam no cartão
SD e o app carrega só o do Pokémon exibido, na hora (**no máximo
1 textura viva por vez** — o cache guarda só o sprite atual), para
o app continuar leve e funcionar no Old 3DS. O caminho é:

```
sdmc:/3ds/PokemonSaveEditor/sprites/%04d.png
```

Ex.: `0197.png` = Umbreon, `0025.png` = Pikachu. Formas usam o
sprite da espécie base (ex.: Rotom-Wash mostra o Rotom).

Para baixar os sprites, rode na pasta do projeto:

```
python3 tools/download_sprites.py            # --dex auto: só as 51 espécies curadas
python3 tools/download_sprites.py --dex all  # todas as 1025 espécies
python3 tools/download_sprites.py --dex 1-151
python3 tools/download_sprites.py --dex 1,25,150 --source official
python3 tools/download_sprites.py --check    # lista os que faltam
```

O pacote pronto `sprites-pokemon-save-editor.zip` (51 PNGs) cobre
só as espécies curadas; para ver sprites de todas as 1025 espécies
no editor, baixe com `--dex all`. Depois copie a pasta `sprites/`
para o SD, em `sdmc:/3ds/PokemonSaveEditor/sprites/`.

**Sem os arquivos no SD, o app funciona normal** — mostra um
placeholder (bola + "?") no lugar do sprite, com todas as
informações em texto. O app funciona 100% offline e sem sprites.

**Fonte:** os sprites são os sprites do jogo, redistribuídos pelo
projeto **PokeAPI/sprites**
(https://raw.githubusercontent.com/PokeAPI/sprites/master/sprites/pokemon/{dex}.png,
96x96) — os mesmos que o PKSM mostra. A fonte alternativa
`--source official` usa a arte oficial da Pokédex
(https://assets.pokemon.com, 475x475, também funciona, mas a
textura fica maior — prefira a PokeAPI).

**E o PKSM, como faz?** O PKSM original **não** usa PNGs soltos:
ele usa uma única folha de sprites tex3ds (`pkm_spritesheet.t3x`,
354 KB), baixada para `sdmc:/3ds/PKSM/assets/` do repositório
**piepie62/PKResources** (commit
`0ae3c9850fb338ad03cce656b55b7fcd63d5993e`, com hash SHA-256
conferido em `3ds/source/AssetStore.cpp` do PKSM) e carregada com
`C2D_SpriteSheetLoad`. Uma folha `.t3x` não pode ser fatiada em
PNGs por espécie pelo app — por isso este editor usa os mesmos
sprites do jogo como PNGs individuais (PokeAPI/sprites), no mesmo
padrão do Pokémon Comparator (`source/sprite.c` + `lodepng.c`).

## O que mudou da V1 para a V2 (motor PKSM-Core)

1. **Checksums e assinatura do save inteiro.** A V1 corrigia só o
   checksum do bloco editado (time, caixa ou Misc). A V2 chama
   `Sav::finishEditing()` (resign) a cada edição: re-criptografa as
   caixas, recalcula os checksums de **todos** os blocos e, em
   Sun/Moon/USUM, **re-assina o save** (memecrypto). Depois o app
   verifica com `Sav::checksumsValid()` antes de confirmar; se
   falhar, restaura o `.bak`.
2. **Criptografia e checksum de PKM do core.** A V1 tinha sua própria
   implementação (LCRNG + shuffle + `Add16`). Agora é o `PK6`/`PK7`
   do core (construtor descriptografa sozinho; `encrypt()` recalcula
   o checksum do PKM antes de criptografar).
3. **EXP do nível 100 sempre conhecido.** A V1 recusava nível 100 e
   clone para espécies cuja taxa de crescimento não estava verificada
   em `database.c`. O core calcula o EXP pela taxa da tabela
   Personal dele (`PKX::level(100)`), então não há mais essa recusa.
4. **Shiny correto pelo core.** A V1 ajustava o PID à mão. Agora é
   `PKX::shiny(bool)`, que gera um PID válido via `getRandomPID`
   (em Gen 6/7 o PID só precisa do estado shiny certo; gênero,
   nature e habilidade são bytes separados no PKM).
5. **Habilidade vem do slot, não do ID.** A V1 escrevia o ID da
   habilidade e o slot (0/1/2) direto nos bytes do PKM — e o byte do
   slot estava errado (o PKHeX espera 1/2/4). Agora o shim chama
   `PKX::setAbility(slot)`, que busca a habilidade na tabela Personal
   do core e escreve o slot certo. O campo `ability` da lista ficou
   como referência; se a habilidade derivada divergir do ID da
   lista, vale a do core.
6. **Versão do jogo (ORAS) corrigida.** A tabela da V1 tinha os bytes
   de versão de Omega Ruby e Alpha Sapphire trocados (OR=26, AS=27;
   o PKHeX usa OR=27, AS=26). Agora a versão do PKM clonado vem do
   próprio save (`Sav::version()`), então o erro sumiu.
7. **OT/idioma/país herdados do save.** A V1 copiava OT/TID/SID do
   primeiro Pokémon do time (e bloqueava o clone com o time vazio)
   e fixava idioma inglês e país/região em 0. Agora o shim lê tudo
   do save (`Sav::TID/SID/otName/language/country/subRegion/
   consoleRegion`), então **o clone funciona mesmo com o time vazio**
   e o Pokémon clonado herda o idioma e o país do treinador.
8. **Apelido.** A V1 escrevia o apelido com o nome da espécie em
   inglês e marcava "nicknamed". A V2 deixa o Pokémon sem apelido
   (`nicknamed = false`): o jogo mostra o nome da espécie no idioma
   do save. O resultado na tela é o mesmo, sem depender dos arquivos
   de idioma do core (que nem existem em português — ver abaixo).
9. **PP dos golpes pelo core.** A V1 usava a tabela de PP de
   `database.c`. Agora é `PKX::healPP()` (PP máximo da tabela de
   golpes do core).
10. **Stats do time calculados.** A V1 zerava HP/stats de batalha do
    clone ("o jogo recalcula ao carregar"). O core calcula esses
    valores ao clonar para o time (`partyClone()` +
    `updatePartyData()`).
11. **Verificação do clone na caixa.** A V1 só verificava o clone
    para o time. A V2 verifica também o da caixa (espécie, nível e
    shiny no slot).
12. **Aviso de save já corrompido.** Ao abrir, o app verifica os
    checksums do save original e avisa se já estavam inválidos antes
    de qualquer edição.
13. **O que NÃO mudou:** interface, menus, enciclopédia, ícone,
    banner, `PokemonReal.rsf`, fluxo de backup `.bak` e verificação
    relendo o save do disco. (As listas eram 30+30 na V2; hoje o
    editor lista as 1025 espécies — ver "Todos os Pokémon + aura
    vermelha".)

## Música de fundo (a do PKSM 6.x)

O app toca a **música de fundo do PKSM 6.0.0–6.2.1** — um remix
eletrônico de Pokémon do artista **Mewmore** — igual ao PKSM
original. Ela começa sozinha depois que o app abre (tela de
título, menus e dentro do app) e toca **em loop**.

- **Mutar/desmutar:** opção **"Música: ligada/desligada"** no menu
  principal (item 5, **A** alterna). A escolha fica salva em
  `sdmc:/3ds/PokemonSaveEditor/config.txt` (`musica=1/0`) e vale na
  próxima abertura. Mutar não para a música no meio: o som some e,
  ao desmutar, ela continua de onde parou.
- **Arquivo embutido:** o MP3 original do PKSM (`romfs/audio.mp3`,
  mono, 44.1 kHz, 96 kbps, 4min17s, ~3 MB) vai embutido no
  `.cia`/`.3dsx` (pasta `romfs/`), então a música toca mesmo sem
  nada no SD.
- **Suas músicas:** MP3s seus em `sdmc:/3ds/PokemonSaveEditor/songs/`
  têm **prioridade** sobre a embutida: se a pasta tiver MP3s, o app
  toca eles em ordem alfabética, em loop. **Só MP3s de 44.1 kHz
  tocam** (outros são pulados em silêncio); estéreo é convertido
  para mono.
- **Como funciona por dentro:** o MP3 é decodificado em tempo real
  com o **minimp3** (single-header, domínio público, em
  `source/minimp3.h`) e tocado pelo **NDSP** (canal 0, PCM16 mono,
  44.1 kHz) numa thread própria, com 4 buffers de ~186 ms cada. O
  mapeamento DSP necessário ao `.cia` está declarado no RSF
  (`PokemonReal.rsf`, entradas `dsp::DSP` e `MemoryMapping`
  `1ff50000-1ff57fff` / `1ff70000-1ff77fff`).
- **Não atrapalha nada:** a música roda numa thread separada e não
  trava a UI, não atrasa a abertura do save e não interfere na
  escrita do save. Se o áudio falhar ao iniciar, **o app continua
  normal sem música** (sem erro fatal).
- **Tamanho adicionado:** ~3 MB do MP3 + ~20 KB de código
  (minimp3 + `source/audio.c`); ~70 KB de RAM em uso. O limite de
  64 MB do SystemMode não é afetado.

**Crédito:** "Mewmore for the default background music" — como o
PKSM fazia. O crédito também está na enciclopédia do app (tópico
"Sobre / Créditos").

## Arquivos personal do core (romfs:/personal/) — OBRIGATÓRIO

O PKSM-Core lê as tabelas Personal em tempo de execução, da pasta
definida em `_PKSMCORE_PERSONAL_FOLDER` (`romfs:/personal/`, ver
`include/PKSMCORE_CONFIG.h`). **Diferente da pasta de idiomas
(acima), esta pasta é obrigatória**: sem ela, o clone e o nível 100
não funcionam. O core usa as tabelas Personal para derivar a
habilidade do slot (`setAbility`), calcular o EXP do nível
(`level()`), a amizade base (`baseFriendship()`) e os dados de
PK6/PK7. Se os arquivos faltarem, o core lança exceção ao abrir a
tabela; o shim captura, retorna erro e o app restaura o `.bak` —
o app não quebra, mas nada é clonado.

São 12 arquivos (`personal1`, `personal2`, `personal3`,
`personal4`, `personal5`, `personal6`, `personal7`, `personal7b`,
`personal8`, `personal8a`, `personal9`, `personal9a`), que vêm da
pasta `personals/` do repositório do PKSM-Core (a nossa pasta
`core/`). Eles **não ficam no repositório**: o workflow do GitHub
Actions os copia para `romfs/personal/` antes do `make` (ver
`.github/workflows/build.yml`) e o `Makefile` empacota o `romfs/`
no `.3dsx` (`--romfs`) e no `.cia` (o `makerom` monta o RomFS
sozinho a partir do diretório `romfs/`, via `RomFs.RootPath`
em `PokemonReal.rsf` — nunca com `romfs.bin` do `mkromfs3ds`,
que o makerom rejeita). Localmente, clone o core antes
(`git clone --recursive https://github.com/FlagBrew/PKSM-Core core`
na raiz do repo) e rode `./tools/populate-romfs.sh`.
Detalhes em `romfs/personal/README.md`.

## Arquivos de idioma (strings do core)

O PKSM-Core carrega nomes (espécies, golpes, habilidades etc.) de
arquivos de texto em tempo de execução, da pasta definida em
`_PKSMCORE_LANG_FOLDER` (`romfs:/strings/`, ver
`include/PKSMCORE_CONFIG.h`). **Nosso app não usa essas strings**:
nomes de espécies e golpes vêm de `source/database.c` e a interface
é toda em pt-BR. Por isso **nenhum arquivo de idioma é empacotado**
e nada precisa existir em `romfs:/strings/` hoje.

Se um dia alguma função do core que precise de strings for usada
(ex.: `i18n::species`), copie a pasta `strings/` do repositório do
PKSM-Core para `romfs:/strings/` (pastas por idioma: `eng`, `fre`,
`ger`, `ita`, `jpn`, `kor`, `spa`, `chs`, `cht`). **Não existe pasta
de português no core** — nesse caso cairia para o inglês.
(A pasta de idiomas é opcional — diferente da pasta `personal/`,
que é obrigatória; ver a seção acima.)

## O que NÃO é verificado / riscos

- **Não testado em save real nem no 3DS.** O build do GitHub
  Actions compila, mas nada garante que o editor funciona no
  console ou que o jogo aceita o save editado. A integração nunca
  foi compilada localmente (não há devkitARM aqui): includes,
  assinaturas e regras do Makefile foram revisados à mão contra a
  documentação do core — o primeiro build no Actions é o teste
  real dessa integração.
- O local de encontro (`MetLocation`) do Pokémon clonado é 0
  (desconhecido), como na V1.
- Nome do treinador: só caracteres ASCII são copiados para o clone;
  nomes com acento ou caracteres japoneses saem incompletos.
- A data de encontro do clone é a data atual do 3DS.
- O editor não coloca Pokérus (as builds já vêm com os EVs prontos)
  e não edita a caixa além do clone (sem edição de Pokémon da caixa).
- **Orientação dos sprites não confirmada:** os sprites podem
  aparecer de cabeça para baixo no 3DS (conserto de 1 linha em
  `source/sprite.c` se precisar).
- **Não use em saves online/competitivos oficiais**: Pokémon
  gerados podem ser considerados ilegais pelo jogo em torneios e
  podem ser bloqueados no online. Use por sua conta e risco.

## Segurança: garantia (conteúdo oficial, sem risco de brick)

**O app só escreve dentro do arquivo de save, via PKSM-Core.**
Ele **nunca** escreve fora do save, **nunca** toca em firmware,
títulos de sistema ou qualquer coisa que possa brickar o console.
E só oferece **conteúdo oficial existente no jogo carregado**:
espécies, formas, golpes, habilidades, natures e itens que existem
de verdade naquele jogo — nada fora do jogo, nada impossível de
obter legitimamente. O que não existe no jogo fica só de vitrine
(ver "Todos os Pokémon + aura vermelha") e **não pode ser
selecionado nem clonado**.

Como a segurança funciona, passo a passo:

1. **Detectar o jogo antes de escrever.** Ao carregar o save, o app
   identifica o jogo/versão/região pela pasta do Checkpoint (Title
   ID) e pelo tamanho do arquivo `main`. Sem jogo identificado, o
   clone é bloqueado. A lista, os golpes, as habilidades e os itens
   oferecidos dependem desse jogo — a lição do Tomodachi vale aqui:
   conteúdo errado para o jogo ou a região corrompe o save, então o
   app **não oferece nada fora do jogo carregado**.
2. **Só conteúdo legal naquele jogo.** Os builds vêm das tabelas
   geradas a partir dos dados oficiais (veekun/PokeAPI + tabelas
   Personal do próprio jogo, via PKSM-Core): só golpes que o Pokémon
   aprende de verdade, só habilidades possíveis, só itens do jogo.
   A edição só deixa escolher entre essas opções legais.
3. **Trava de vitrine.** Antes de qualquer backup ou escrita, o
   clone verifica se o build é showcase no jogo atual e recusa sem
   escrever nada.
4. **Backup antes de escrever.** Antes de qualquer edição o app
   copia o save para `main.bak` na mesma pasta. Se o backup falhar,
   **nada é editado**.
5. **Escrita só pelo core.** Toda mutação passa pelo PKSM-Core e
   termina com `Sav::finishEditing()` (re-criptografa, recalcula os
   checksums de todos os blocos e re-assina o save) + verificação
   com `Sav::checksumsValid()`. O app nunca escreve bytes à mão no
   save.
6. **Verificação depois.** Depois de editar, o app **relê o save do
   disco e confere** se a mudança entrou (dinheiro, nível, shiny ou
   espécie clonada).
7. **Restore do `.bak` em falha.** Se qualquer passo falhar — escrita,
   verificação ou checksum — o app **restaura o `.bak` de verdade**
   e avisa, sem deixar o save em estado parcial. A mensagem só diz
   "restaurado" quando a restauração realmente aconteceu — se nem
   ela funcionar, a mensagem diz "Falhou e NÃO restaurei o .bak!" e
   você deve restaurar o backup do Checkpoint manualmente.

**Mesmo assim, faça backup no Checkpoint antes de usar e teste
primeiro num save descartável** — o editor nunca foi testado num
3DS real (ver "O que NÃO é verificado / riscos").

## Falhas da V1 (corrigidas na V2)

Além das mudanças acima, a V1 tinha estes problemas herdados do
projeto original (a lista completa está no histórico; os principais):

1. `save_load`/`save_write` ignoravam o retorno de `fread`/`fwrite`
   e não conferiam o tamanho do arquivo.
2. `pokemon_get_name` retornava um **buffer estático compartilhado**.
3. `move_get_name` retornava `"Move"` para 614 dos 621 golpes.
4. Tabelas de nomes cobriam só 16 Pokémon e 7 golpes. Agora: 721
   espécies (Gen 1–6) e 621 golpes.
5. **IDs de golpes errados no original**: Sucker Punch 389, Dark
   Pulse 399, Night Slash 400, Power Whip 438.
6. Nenhum tratamento de checksum, nenhum offset por jogo, nenhuma
   criptografia de PKM — o editor nem existia como app (sem
   `main.c`, sem `Makefile`, sem CI, sem ícone/banner, sem README).

## Referências

- **PKSM-Core** (`FlagBrew/PKSM-Core`, GPL-3.0) — motor de saves
  desta V2, baixado para a pasta `core/` no build (o repo não tem
  submódulo de verdade — ver `docs/pin-core.md`). Créditos acima.
- **PKSM** (`FlagBrew/PKSM`, GPL-3.0) — o app completo do FlagBrew.
- **PKHeX** (`kwsch/PKHeX`, MIT) — referência de offsets, PKM,
  checksums e criptografia (a V1 foi verificada contra ele).
- **veekun/pokedex** — tabelas de golpes, habilidades e itens.

## Build (GitHub Actions)

O workflow `.github/workflows/build.yml` baixa o PKSM-Core com
`git clone --recursive` no passo "Clonar PKSM-Core" (o repo não
tem submódulo de verdade — o upload web não cria gitlink; o pin
é o hash nesse passo, ver `docs/pin-core.md`), verifica os
arquivos (`core/` = PKSM-Core + `memecrypto` + `pcg-cpp`),
copia os dados `personal` do core para `romfs/personal/` **antes**
do `make`, compila com `devkitpro/devkitarm` (`make` gera `.3dsx` +
`.smdh`, com o `romfs/` embutido), faz o `.cia` com `bannertool` +
`makerom` (a partir de `PokemonReal.rsf`, `icon.png` e `banner.png`,
com o romfs montado pelo próprio `makerom` a partir do diretório
`romfs/`, via `RomFs.RootPath` no RSF) e publica
o artefato `PokemonSaveEditor` com os 3 arquivos. `bannertool` e
`makerom` ficam em cache entre builds (`actions/cache`, pasta
`tools/bin/`).

### Fixando o PKSM-Core

O core **não é um submódulo de verdade** neste repositório (o
upload web não cria gitlink — ver `docs/pin-core.md`). O pin é
o hash no passo "Clonar PKSM-Core" do workflow
(`.github/workflows/build.yml`): atualmente
`05f1be33c86d98ab379b7f0ae3db455e7782e50f` ("clang-format",
2026-09-06), o commit verificado em `docs/pin-core.md`. Para
mudar o pin, edite o hash nesse passo do workflow. Não altere
o `.gitmodules` às cegas — ele é só um registro de origem.

Para build local, clone o core manualmente para a pasta `core/`:

```
git clone --recursive https://github.com/FlagBrew/PKSM-Core core
git -C core checkout 05f1be33c86d98ab379b7f0ae3db455e7782e50f
./tools/populate-romfs.sh
make
```

## Arquivos

```
.gitmodules              (registro de origem do core/ -> FlagBrew/PKSM-Core; NAO e submodulo de verdade)
.gitignore               (build/, artefatos, personal*, tools/bin/)
LICENSE                  (GPL-3.0)
Makefile                 (build 3DS; compila o core + o shim C++; ROMFS := romfs)
PokemonReal.rsf          (dados do .cia: CTR-P-PKSE, UniqueId 0xFF400)
README.md                (este arquivo)
icon.png                 (48x48: Ultra Ball + 3 estrelas, fundo escuro)
banner.png               (256x128: "Pokemon Save Editor" + "DarknessMetal7")
docs/pin-core.md         (hash verificado do PKSM-Core + como fixar o submodulo)
include/PKSMCORE_CONFIG.h (config do core: _PKSMCORE_LANG_FOLDER e _PKSMCORE_PERSONAL_FOLDER)
romfs/personal/          (tabelas Personal do core, copiadas no build — ver README la dentro)
romfs/audio.mp3          (MP3 do PKSM 6.x, Mewmore — musica de fundo embutida, ~3 MB)
tools/populate-romfs.sh  (copia core/personals/* p/ romfs/personal/ localmente)
tools/gerar_listas_full.py + tools/gerar_listas_full_report.json (gera source/listas_full.* a partir dos CSVs do pksmfull + veekun/PokeAPI)
source/main.c            (interface em pt-BR: menu, saves, time, listas, ajuda; agora grafica com sprites)
source/sprite.h/.c       (sprite do SD sob demanda: %04d.png, max 1 textura, placeholder)
source/lodepng.h/.c      (LodePNG oficial, zlib — decodifica os PNGs do SD)
source/database.h/.c     (tabelas: 721 especies, 621 golpes, natures, itens, habilidades)
source/pksmcore_wrap.h/.cpp (shim C++ sobre o PKSM-Core)
source/savefile.h/.c     (leitura/escrita do "main", edicoes, backup .bak)
source/listas_full.h/.c  (tabelas completas: 1025 especies, 289 formas, learnsets, itens, habilidades — geradas)
source/listas.h/.c       (listas antigas 30+30 — LEGADO, sem uso; as listas atuais sao listas_full.*)
source/audio.h/.c + source/minimp3.h (musica de fundo: NDSP + decodificador minimp3)
source/enciclopedia.h    (textos de ajuda em pt-BR + tabela TM01-TM100)
tools/download_sprites.py (baixa os sprites p/ sdmc:/3ds/PokemonSaveEditor/sprites/; --dex all = 1025)
tools/check_sintaxe.sh   (gcc -fsyntax-only com stubs + check_sprites.py)
tools/check_sprites.py   (confere sprite <-> especie e a logica de backup/clone)
tools/stubs/             (headers 3ds.h/citro2d.h/ndsp/ndsp.h/ndsp/channel.h falsos, so p/ checagem no PC)
.github/workflows/build.yml
```
