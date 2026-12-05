# Pokemon Save Editor — V2 (PKSM-Core)

Editor de saves de Pokémon para Nintendo 3DS, por **Darkness Metal**.

Edite o save do seu jogo Pokémon **direto no 3DS**, sem PC: dinheiro
máximo, nível 100, trocar shiny e **clonar Pokémon pré-montados**
(listas de Competitivo e de História/Pós-game) para o time ou para a
caixa. Tudo em português brasileiro, com enciclopédia dentro do app
e **sprites dos Pokémon** nas telas de lista, detalhes e time — como
no PKSM original.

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
- `source/listas.c` — só as TABELAS (30 competitivos + 30 história).
  A construção do PKM (`build_pkm()` da V1) foi para dentro do shim.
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
- Opções: Meus Saves / Lista COMPETITIVO / Lista HISTÓRIA / Enciclopédia

### Meus Saves (time)
- **D-pad**: escolher o slot do time — **A**: nível 100 (aperte 2x)
- **X**: trocar shiny (aperte 2x) — **SELECT**: dinheiro MAX (aperte 2x)
- **B**: voltar — **Y**: restaurar o backup `.bak` — **START**: sair

### Listas de builds
- **D-pad**: navegar (10 por página) — **A**: ver detalhes
- Na tela de detalhes: **A** (2x) clona o Pokémon.
- Depois escolha o destino: **Time** (escolhe o slot — o Pokémon que
  estiver lá é **substituído**) ou **Caixa** (primeiro espaço livre).
- Se nenhum save estiver carregado, o app pede para escolher o save.

### Enciclopédia / Ajuda
- Tópicos: Nature, Ability, Itens segurados, TM e HM, Key Items,
  Shiny e Pokérus, além da lista completa de TMs (TM01–TM100).
- **D-pad**: rolar — **B**: voltar.

## Listas de Pokémon prontos

- **Competitivo: 30 builds** prontas (nível 100, nature, habilidade,
  item, 4 golpes, IVs e EVs de competitivo). Ex.: Umbreon, Tyranitar,
  Houndoom, Krookodile, Greninja, Absol, Weavile, Zoroark, Bisharp,
  Hydreigon, Yveltal, Darkrai, Sableye, Honchkrow, Garchomp,
  Dragonite, Gengar, Salamence, Metagross, Ferrothorn, Rotom-Wash,
  Talonflame, Aegislash, Landorus-Therian, Heatran, Lucario, Venusaur,
  Charizard (Mega X), Blastoise (Mega) e Pikachu.
- **História / Pós-game: 30 builds** (nível 100, IVs 31, EVs
  252/252/4 simples): os 18 iniciais finais (Venusaur a Greninja),
  Pikachu, as 8 Eevoluções (Vaporeon, Jolteon, Flareon, Espeon,
  Umbreon, Leafeon, Glaceon, Sylveon), Lucario, Dragonite e Garchomp.

**Nota — Gengar muda de habilidade conforme a geração:** em
X/Y/ORAS o slot 0 é Levitate; em Sun/Moon/Ultra Sun/Moon o slot 0
é Cursed Body (a Levitate foi removida no Gen 7). A habilidade do
clone vem do slot, pela tabela Personal do save — e a tela de
detalhes mostra a habilidade certa para o save carregado (sem save
carregado, mostra a da lista, Levitate). A enciclopédia (tópico
Ability) explica a diferença. Gengar é o único Pokémon das listas
cuja habilidade mudou entre Gen 6 e Gen 7.

**Como completar o resto:** as listas são tabelas em
`source/listas.c` (estrutura `BuildPokemon` em `source/listas.h`).
Para adicionar um Pokémon, copie uma linha existente e ajuste
espécie, forma, nature, habilidade (e o slot: 0, 1 ou 2 = oculta),
item, golpes, IVs, EVs, shiny e a descrição em pt-BR. **Não invente
dados de builds competitivos que você não conhece** — só inclua
sets que você conferiu (Smogon, Serebii ou o próprio jogo).
O limite prático é o tamanho do binário; 721 espécies × formas
cabem, mas cada build precisa ser revisada uma a uma.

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
python3 tools/download_sprites.py            # só as 51 espécies das listas
python3 tools/download_sprites.py --dex 1-151
python3 tools/download_sprites.py --dex 1,25,150 --source official
python3 tools/download_sprites.py --check    # lista os que faltam
```

Depois copie a pasta `sprites/` para o SD, em
`sdmc:/3ds/PokemonSaveEditor/sprites/`.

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
13. **O que NÃO mudou:** interface, menus, listas (30+30),
    enciclopédia, ícone, banner, `PokemonReal.rsf`, fluxo de backup
    `.bak` e verificação relendo o save do disco.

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
- **Não use em saves online/competitivos oficiais**: Pokémon
  gerados podem ser considerados ilegais pelo jogo em torneios e
  podem ser bloqueados no online. Use por sua conta e risco.

## Segurança: backup

- **Antes de qualquer edição o app copia o save para `main.bak`**
  na mesma pasta. Se o backup falhar, **nada é editado**.
- Depois de editar, o app **relê o save do disco e confere** se a
  mudança entrou (dinheiro, nível, shiny ou espécie clonada).
- Se a verificação falhar, o app **restaura o `.bak` de verdade** e
  avisa. A mensagem só diz "restaurado" quando a restauração
  realmente aconteceu — se nem ela funcionar, a mensagem diz
  "Falhou e NÃO restaurei o .bak!" e você deve restaurar o backup
  do Checkpoint manualmente.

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
tools/populate-romfs.sh  (copia core/personals/* p/ romfs/personal/ localmente)
source/main.c            (interface em pt-BR: menu, saves, time, listas, ajuda; agora grafica com sprites)
source/sprite.h/.c       (sprite do SD sob demanda: %04d.png, max 1 textura, placeholder)
source/lodepng.h/.c      (LodePNG oficial, zlib — decodifica os PNGs do SD)
source/database.h/.c     (tabelas: 721 especies, 621 golpes, natures, itens, habilidades)
source/pksmcore_wrap.h/.cpp (shim C++ sobre o PKSM-Core)
source/savefile.h/.c     (leitura/escrita do "main", edicoes, backup .bak)
source/listas.h/.c       (listas Competitivo e Historia — so os dados)
source/enciclopedia.h    (textos de ajuda em pt-BR + tabela TM01-TM100)
tools/download_sprites.py (baixa os sprites das listas p/ sdmc:/3ds/PokemonSaveEditor/sprites/)
tools/check_sintaxe.sh   (gcc -fsyntax-only com stubs + check_sprites.py)
tools/check_sprites.py   (confere sprite <-> especie e a logica de backup/clone)
tools/stubs/             (headers 3ds.h/citro2d.h falsos, so p/ checagem no PC)
.github/workflows/build.yml
```
