# Detecção multi-geração — Pokémon Save Editor V2

**Data:** 2026-12-05. **Idioma:** pt-BR.
**Escopo:** Gen 1–7 (Gen 1/2 Virtual Console, Gen 3 GBA VC inject, Gen 4/5 DS,
Gen 6/7 3DS). Motor: PKSM-Core, pin
`05f1be33c86d98ab379b7f0ae3db455e7782e50f` (o mesmo do Cloner).
**Arquivos:** `source/pksmcore_wrap.cpp`, `source/pksmcore_wrap.h`,
`source/savefile.c`, `source/savefile.h`.
**Método:** pesquisa na web (fontes citadas no §8) + leitura direta dos headers
e fontes do PKSM-Core nesse pin (via arquivos raw no GitHub). Nada foi
compilado no 3DS, nenhum save real foi testado — ver §7.

> **Regra deste documento:** só está afirmado aqui o que foi confirmado nas
> fontes citadas ou no código lido. O que não pôde ser confirmado está
> marcado como **A CONFIRMAR** na seção 7 — nunca trate esses itens como
> fato na implementação.

---

## 1. Resumo — o que mudou

Antes, o editor V2 só abria saves Gen 6/7: `savefile_load()` rejeitava
qualquer arquivo cujo tamanho não fosse um dos 4 tamanhos de "main" do 3DS
(erro `-2`), e `pksmcore_clone_build()` recusava qualquer geração diferente
de 6/7.

Agora:

1. **Detecção por conteúdo.** `savefile_load()` carrega qualquer arquivo e
   deixa o core decidir: `Sav::getSave()` reconhece o save pelo tamanho
   exato + marcadores internos (e tolera embrulho de emulador/flash cart
   via `recognizeSaveLayout()`). O tamanho do arquivo e o nome da pasta do
   Checkpoint viraram só **dicas** para exibir o nome do jogo — nunca mais
   motivo de rejeição.
2. **Shim multi-geração.** `pksmcore_wrap.cpp` ganhou um construtor de PKX
   por geração (adaptado do Pokémon Cloner, + ramo novo de Gen 3) e um gate
   de vitrine (`pksmcore_gate_build()` + `pksmcore_reason_text()`), com as
   mesmas constantes `CLONE_*` do Cloner.
3. **GAME_LIST completa.** Title IDs de VC Gen 1/2 (todas as línguas),
   códigos de cartucho DS Gen 4/5 e uma entrada genérica Gen 3.
4. **Regras por geração.** Dinheiro, shiny, nível 100 e clone respeitam o
   que cada jogo aceita (ver §5). O clone agora registra o Pokémon na
   Pokédex (`sav->dex()`), que o V2 não fazia.

---

## 2. Title IDs — Virtual Console Gen 1/2

Fonte principal: lista de títulos Pokémon para 3DS (gist, com Title ID e
código do produto de cada versão). Os títulos VC de Gen 1/2 foram vendidos
no eShop do 3DS até o fechamento da loja em 27/03/2023; quem comprou antes
ainda pode baixar e jogar.

### 2.1 Gen 1 — Red / Green / Blue / Yellow

| Title ID | Jogo | Região / língua |
|---|---|---|
| `0004000000171000` | Pokémon Red (VC) | ENG (USA/EUR) |
| `0004000000171100` | Pokémon Blue (VC) | ENG (USA/EUR) |
| `0004000000171200` | Pokémon Yellow (VC) | ENG (USA/EUR) |
| `0004000000170C00` | Pokémon Red (VC) | JPN |
| `0004000000170D00` | Pokémon Green (VC) | JPN |
| `0004000000170E00` | Pokémon Blue (VC) | JPN |
| `0004000000170F00` | Pokémon Yellow (VC) | JPN |
| `0004000000171300` | Pokémon Red (VC) | GER |
| `0004000000171400` | Pokémon Blue (VC) | GER |
| `0004000000171500` | Pokémon Yellow (VC) | GER |
| `0004000000171600` | Pokémon Red (VC) | FRA |
| `0004000000171700` | Pokémon Blue (VC) | FRA |
| `0004000000171800` | Pokémon Yellow (VC) | FRA |
| `0004000000171900` | Pokémon Red (VC) | ESP |
| `0004000000171A00` | Pokémon Blue (VC) | ESP |
| `0004000000171B00` | Pokémon Yellow (VC) | ESP |
| `0004000000171C00` | Pokémon Red (VC) | ITA |
| `0004000000171D00` | Pokémon Blue (VC) | ITA |
| `0004000000171E00` | Pokémon Yellow (VC) | ITA |

Notas:

- O Japão é a única região com **Green** no VC (o Green nunca saiu do
  Japão). O Blue japonês (`0004000000170E00`) é um título separado do Blue
  internacional.
- Os títulos ENG são os mesmos nos EUA e na Europa: a eShop europeia
  vendia a versão em inglês com esses Title IDs (a lista os coloca em
  "ALL REGIONS").
- Não existe VC de Gen 1 em coreano (a Coreia só recebeu Gold/Silver no VC).

### 2.2 Gen 2 — Gold / Silver / Crystal

| Title ID | Jogo | Região / língua |
|---|---|---|
| `0004000000172600` | Pokémon Gold (VC) | ENG (USA/EUR) |
| `0004000000172700` | Pokémon Silver (VC) | ENG (USA/EUR) |
| `0004000000172800` | Pokémon Crystal (VC) | ENG (USA/EUR) |
| `0004000000172300` | Pokémon Gold (VC) | JPN |
| `0004000000172400` | Pokémon Silver (VC) | JPN |
| `0004000000172500` | Pokémon Crystal (VC) | JPN |
| `0004000000172900` | Pokémon Gold (VC) | GER |
| `0004000000172A00` | Pokémon Silver (VC) | GER |
| `0004000000172B00` | Pokémon Crystal (VC) | GER |
| `0004000000172C00` | Pokémon Gold (VC) | FRA |
| `0004000000172D00` | Pokémon Silver (VC) | FRA |
| `0004000000172E00` | Pokémon Crystal (VC) | FRA |
| `0004000000172F00` | Pokémon Gold (VC) | ESP |
| `0004000000173000` | Pokémon Silver (VC) | ESP |
| `0004000000173100` | Pokémon Crystal (VC) | ESP |
| `0004000000173200` | Pokémon Gold (VC) | ITA |
| `0004000000173300` | Pokémon Silver (VC) | ITA |
| `0004000000173400` | Pokémon Crystal (VC) | ITA |
| `0004000000173500` | Pokémon Gold (VC) | KOR |
| `0004000000173600` | Pokémon Silver (VC) | KOR |

Notas:

- Gold/Silver VC saíram em 22/09/2017 e Crystal em 26/01/2018 (fontes:
  pokemon.com e Wikipedia — lista de jogos de VC do 3DS na América do
  Norte).
- **Crystal JPN tem tamanho a confirmar** (ver §3.2 e §7.4): o cartucho
  japonês de Crystal usa SRAM de 64 KiB, e o "main" do Checkpoint pode
  vir com 32 KiB ou 64 KiB. A entrada correspondente em `GAME_LIST` usa
  `size = -1` ("tamanho desconhecido, o core decide").

---

## 3. Títulos DS e tamanhos de save

### 3.1 DS Gen 4/5 — códigos de cartucho e pastas do Checkpoint

O Checkpoint monta a pasta do backup como
`sdmc:/3ds/Checkpoint/saves/<identificador> <nome do jogo>/` (fonte:
GameBrew — página do Checkpoint; PKSM Wiki — FAQs, tabela "What backup
folder corresponds to which game"). Para cartuchos DS o identificador é o
**código de 4 letras do cartucho** (o `X` varia com a região: `E` = USA,
`P` = EUR, `J` = JPN, etc.); para títulos 3DS/VC é o Title ID de 16 hex.

| Código (USA/EUR) | Jogo | Gen | Pasta do Checkpoint (exemplo) |
|---|---|---|---|
| `ADAE` | Pokémon Diamond | 4 | `ADAE POKEMON D` |
| `APAE` | Pokémon Pearl | 4 | `APAE POKEMON P` |
| `CPUE` | Pokémon Platinum | 4 | `CPUE POKEMON PL` |
| `IPKE` | Pokémon HeartGold | 4 | `IPKE POKEMON HG` |
| `IPGE` | Pokémon SoulSilver | 4 | `IPGE POKEMON SS` |
| `IRBO` | Pokémon Black | 5 | `IRBO POKEMON B` |
| `IRAO` | Pokémon White | 5 | `IRAO POKEMON W` |
| `IREO` | Pokémon Black 2 | 5 | `IREO POKEMON B2` |
| `IRDO` | Pokémon White 2 | 5 | `IRDO POKEMON W2` |

Notas:

- Os códigos foram confirmados em duas fontes independentes (Game Verifying
  — lista de títulos Pokémon; DWC Network Server Emulator Wiki — lista de
  Game IDs). `APAE` é Pearl **USA** (a Pearl europeia é `APAP`); `IRBO` /
  `IRAO` / `IREO` / `IRDO` valem para USA **e** Europa; `IPKE` / `IPGE`
  são HeartGold/SoulSilver USA.
- `GAME_LIST` guarda só o código de 4 letras (`title_id = "ADAE"` etc.) e
  `game_by_title()` casa por **prefixo** do nome da pasta — é isso que faz
  `"ADAE POKEMON D"` identificar Diamond. Atenção: antes desta mudança
  `game_by_title()` usava `strcmp()` do nome inteiro, que **nunca casava**
  com o sufixo `" POKEMON D"` (e nem com `" Pokémon X"` nos títulos 3DS);
  na prática o V2 sempre caía no `game_by_size()`. O prefixo corrige isso.
- Outras regiões (JPN/KOR/DEU/FRA/...) usam o mesmo padrão com a letra
  final trocada (ex.: Diamond JPN = `ADAJ`, Platinum EUR = `CPUP`). Como
  o core identifica o jogo pelo conteúdo, essas pastas caem no fallback
  por geração+tamanho ou na entrada genérica — o nome exato vem do core
  (ver §4). Se um dia for preciso, basta acrescentar as linhas em
  `GAME_LIST`; nada no código precisa mudar.

### 3.2 Tamanhos do arquivo "main" por geração/jogo

| Geração / jogo | Tamanho do "main" | Fonte / como o core reconhece |
|---|---|---|
| Gen 1 VC (Red/Green/Blue/Yellow) | 32 KiB (`0x8000`) | `SaveSize::GB_INT` / `GB_JPN` (`Sav::buildSave`); `checkGBType()` valida as listas de time/caixa |
| Gen 2 VC (Gold/Silver/Crystal) | 32 KiB (`0x8000`) | idem; `Sav2::getVersion()` distingue Gold/Silver/Crystal e INT/JPN/KOR |
| Gen 2 VC Crystal JPN | **a confirmar** (32 ou 64 KiB) | `size = -1` em `GAME_LIST`; ver §7.4 |
| Gen 3 GBA VC inject (R/S/E/FR/LG) | 128 KiB (`0x20000`, .sav 1024kbit) | `SaveSize::GBA` (`Sav::buildSave`); `Sav3::isValid()` (14 setores) + `Sav3::getVersion()` (RS/E/FRLG) |
| Gen 4/5 DS (D/P/Pt/HG/SS/B/W/B2/W2) | 512 KiB (`0x80000`) | `SaveSize::DS` (`Sav::buildSave`); `checkDSType()` (identificadores de bloco DP/Pt/HGSS nas duas cópias, ou checksums CCITT-16 de BW/B2W2) |
| Gen 6 XY | `0x65600` | `Sav::buildSave` → `SavXY` |
| Gen 6 ORAS | `0x76000` | `Sav::buildSave` → `SavORAS` |
| Gen 7 SM | `0x6BE00` | `Sav::buildSave` → `SavSUMO` |
| Gen 7 USUM | `0x6CC00` | `Sav::buildSave` → `SavUSUM` |

Notas:

- O tamanho é o do arquivo **`main`** que o Checkpoint escreve em
  `sdmc:/3ds/Checkpoint/saves/<jogo>/<slot>/main` — confirmado pelo guia
  do Checkpoint (Project Pokémon): o arquivo **tem** que se chamar `main`
  e a pasta de import **não pode conter outros arquivos** (nada de
  `main.bak` na mesma pasta — o `.bak` do V2 continua indo para o lado do
  `main`, como antes; ver §7.6).
- O guia do Checkpoint cobre explicitamente "3DS cartridges, 3DS eShop
  titles (including GB and GBC virtual console), and NDS cartridges" —
  ou seja, o arquivo se chama `main` também para VC e DS. É o mesmo
  comportamento que o `scanSaves()` do Cloner já usa (lista todo arquivo
  `main` em `sdmc:/3ds/Checkpoint/saves/<jogo>/<slot>/main`, sem filtro
  por Title ID).
- **GBA VC é o caso diferente** (ver §4.2): o Checkpoint mais recente
  entrega o `.sav` puro (512 B a 128 KB); versões antigas não suportavam
  GBA VC. O tamanho 128 KiB vale para saves 1024kbit (o tipo que o PKSM
  exige para injects GBA VC).

---

## 4. Como a detecção funciona

### 4.1 Fluxo (`savefile_load()`)

```
arquivo "main" (qualquer tamanho)
        |
        v
le o arquivo inteiro p/ o buffer (malloc)
        |
        v
pksmcore_open() -> Sav::getSave(buf, tamanho)
        |
        +-- nullptr --------> erro -5 ("Save nao reconhecido pelo
        |                     PKSM-Core"): NADA foi escrito, o buffer
        |                     e liberado, o arquivo em disco nao muda.
        |
        +-- Sav construído -> pksmcore_generation()
                              |
                              +-- fora de 1-7 (LGPE, Gen 8/9)
                              |   -> erro -6, sessao fechada, NADA escrito.
                              |
                              +-- 1-7 -> identifica o jogo p/ exibir:
                                  1) Title ID/codigo da pasta
                                     (game_by_title, por prefixo)
                                  2) geracao + tamanho
                                     (game_by_gen_size)
                                  3) entrada generica: gen do core +
                                     nome de pksmcore_game_name()
                                     (sempre exato — vem do Sav)
```

Pontos importantes:

- **O tamanho não rejeita mais nada.** O erro `-2` ("tamanho
  desconhecido") some como rejeição — nenhum arquivo é recusado por
  ter um tamanho fora da tabela. Ele continua documentado em
  `savefile.h` como legado (o `main.c` ainda tem um ramo para `-2`, que
  agora nunca ocorre).
- **A pasta não decide nada.** O nome da pasta só vira o rótulo exibido
  antes de abrir. A fonte da verdade sobre "qual jogo é este save" é o
  `Sav` construído (`generation()` + `version()`). Dois saves com o
  mesmo tamanho (ex.: X e Y, ambos `0x65600`) nunca são confundidos
  depois de abertos — o core distingue pelo conteúdo.
- **Limites do core que o app herda:**
  - Gen 1: `version()` é sempre `RD` (o core admite que nem o PKHeX
    tenta distinguir Red/Blue/Yellow: *"not even PKHeX tries to do
    better"*). O nome exibido é "Pokemon Red" — é o nome do formato,
    não do jogo exato. O mesmo vale para o OT/nickname (idioma INT/JPN
    é detectado, o jogo não).
  - Gen 3: `version()` devolve `S` para Ruby **e** Sapphire, `E` para
    Emerald, `FR` para FireRed **e** LeafGreen (`Sav3::version()`).
    O nome exibido sai combinado: "Pokemon Ruby/Sapphire" e
    "Pokemon FireRed/LeafGreen".
  - Gen 2: o core distingue Gold/Silver/Crystal (e INT/JPN/KOR).
  - Gen 4/5: o core distingue D/P/Pt/HG/SS e B/W/B2/W2 pelos
    identificadores de bloco e checksums.

### 4.2 GBA VC — não existe Pokémon GBA VC oficial

Os jogos de GBA (Ruby, Sapphire, Emerald, FireRed, LeafGreen) **nunca
foram lançados no Virtual Console do 3DS** (fontes: PKSM Wiki — FAQs;
GBAtemp; o próprio catálogo do eShop, que só teve GB/GBC VC de Pokémon).
O que existe são **injects**: um VC de GBA genérico (ex.: de um jogo
de GBA do programa Ambassador) com a ROM Pokémon injetada. Consequências:

- **Injects usam Title IDs arbitrários** (o Title ID é o do VC base, não
  o do jogo Pokémon). Não há tabela de Title IDs para Gen 3 — e não pode
  haver. Por isso `GAME_LIST` tem uma única entrada Gen 3, com
  `title_id = NULL`: a identificação é 100% por conteúdo
  (`Sav3::isValid()` + `Sav3::getVersion()`).
- O PKSM oficial suporta Gen 3 "through VC injects (via custom Title
  IDs)" — o usuário informa o Title ID do inject nas configurações do
  PKSM. O nosso editor não precisa disso: ele lê o `main` do Checkpoint,
  não o título instalado.
- O save do inject tem que ter sido criado com o tipo **1024kbit**
  (128 KiB); outro tipo de save não é reconhecido pelo core (o
  `Sav3` espera `0x20000`).
- **Checkpoint e GBA VC:** versões antigas do Checkpoint não suportavam
  saves de GBA VC ("Checkpoint doesn't support GBA VC saves at the
  moment" — GBAtemp, 2021). A versão atual (GameBrew — changelog do
  Checkpoint) entrega o save puro: "A backup is now the bare save file,
  the same 512 B to 128 KB `.sav` an emulator or GodMode9 reads". Se o
  Checkpoint do usuário for antigo e não listar o inject, a saída é
  atualizar o Checkpoint (ou extrair o `.sav` com GodMode9/GBAVCSM).
  Ver §7.5.

### 4.3 Hack ROMs

O usuário pediu que o editor funcione "até com hack ROMs, pegando o save
de algum jeito (via pastas do Checkpoint)". O comportamento implementado:

- **Hack de ROM que mantém o formato do save original** (ex.: ROM hack
  de FireRed com o mesmo layout de save 128 KiB, ou de HeartGold com o
  mesmo layout DS): o core reconhece normalmente — `getSave()` valida
  estrutura, não ROM. Funciona como um save normal.
- **Hack que muda o formato do save** (tamanho diferente, blocos
  reorganizados, checksums próprios): `getSave()` retorna `nullptr`
  (ou `recognizeSaveLayout()` não encontra o miolo) → erro `-5`,
  mensagem "Save nao reconhecido pelo PKSM-Core", **nada é escrito** e
  o arquivo em disco não é tocado. O usuário continua podendo restaurar
  o backup no Checkpoint.
- **Regra geral:** se o core não reconhece, o app recusa — nunca tenta
  "adivinhar" o formato nem escrever às cegas. Um save não reconhecido
  nunca é um save corrompido pelo app: ele só não é aberto.

---

## 5. Regras de clone por geração

O construtor é um por geração (`buildPkx()` em `pksmcore_wrap.cpp`) —
**nunca conversão entre gerações**: `transfer()`/`convertToG*()` destrói
a build (gera PID aleatório, sorteia IVs, força habilidade oculta etc.).
O gate (`pksmcore_gate_build()`) constrói o PKX em memória (dry-run) e
valida com os conjuntos do próprio core
(`availableSpecies/Moves/Items/Abilities/Balls()`, `formCount()`) +
`invalidTransferReason()` como segunda confirmação. Recusa = vitrine:
mensagem com o motivo exato, **nenhum byte do save é tocado** (sem `.bak`,
sem `finishEditing()`, sem gravação).

Códigos de retorno (`pksmcore_wrap.h`, iguais aos do Cloner):

| Código | Significado |
|---|---|
| `CLONE_OK` (0) | pode clonar |
| `CLONE_VITRINE_ESPECIE` (1) | espécie não existe neste jogo |
| `CLONE_VITRINE_GOLPE` (2) | golpe não existe neste jogo |
| `CLONE_VITRINE_FORMA` (3) | forma não existe neste jogo |
| `CLONE_VITRINE_HABILIDADE` (4) | habilidade não existe neste jogo |
| `CLONE_VITRINE_ITEM` (5) | item não existe neste jogo |
| `CLONE_VITRINE_BOLA` (6) | bola não existe neste jogo |
| `CLONE_VITRINE_OCULTA_GEN4` (7) | habilidade oculta não confirmada em Gen 4 |
| `CLONE_VITRINE_NATURE_GEN2` (8) | nature impossível naquele nível (Gen 2) |
| `CLONE_ERRO_ARGS` (9) | build inválida |
| `CLONE_ERRO_FINALIZAR` (10) | falha ao finalizar o save |
| `CLONE_ERRO_PERSONAL` (11) | falta a tabela Personal desta geração |
| `CLONE_ERRO_GERACAO` (12) | geração não suportada |

### 5.1 Gen 1 (PK1, 33 bytes caixa / 44 time; limite Mew, 151)

- Sem habilidade, sem nature, sem PID/SID, sem Ball, sem item, sem met.
- **IVs viram DVs:** `DV = IV*15/31` (IV 31 → DV 15, o máximo). IVs da
  build são validados (0–31); maior que 31 é `CLONE_ERRO_ARGS`.
- **EVs viram stat exp:** EV > 0 → `0xFFFF`, senão 0 (252 de stat exp
  seria quase nada — nunca copiar o número 252 para o campo).
- **Shiny e nature NÃO são aplicados:** o jogo não os usa. Uma build
  shiny clonada para Gen 1 nasce não-shiny no jogo (os DVs não codificam
  shiny em Gen 1). A UI deve mostrar "não existe nesta geração", não
  fingir que foi aplicado. Atenção: a verificação pós-clone do `main.c`
  confere o shiny — ver §7.7.
- **Item descartado:** em Gen 1 o byte é o `catchRate`, não um item.
- Gênero e forma (só forma 0 existe — `formCount` é 1) são definidos
  DEPOIS dos DVs (os setters ajustam os DVs).
- `currentHandler` é sempre OT; OT/TID/idioma herdados do save;
  `version()` do save é sempre `RD` no core.

### 5.2 Gen 2 (PK2, 32 bytes caixa / 48 time; limite Celebi, 251)

- Sem habilidade/PID/SID/Ball. Nature, shiny, item e met são especiais:
- **Nature = EXP % 25.** O construtor calcula a EXP final direto:
  `EXP = expTable(nível-1) + ((nature - expTable(nível-1)) % 25 + 25) % 25`
  e verifica `level()` depois. Se a EXP calculada subiria o nível, a
  build é vitrine para aquele nível (`CLONE_VITRINE_NATURE_GEN2`).
  Nunca chamar `level()` e depois `nature()`: `nature(v)` reescreve a
  EXP e pode derrubar o nível em 1.
- **Shiny = DVs fixos.** `shiny(true)` força DEF/SPD/SPATK = 10 e
  ATK = 7; `shiny(false)` põe ATK = 8. Um build shiny em Gen 2 tem os
  DVs travados — os DVs shiny vencem os DVs da lista.
- **Item:** converte nacional → Gen 2 (`ItemConverter::nationalToG2`);
  sem equivalente (`ITEM_NOT_CONVERTIBLE` = 128) → vitrine. O ID Gen 2
  vai para `heldItem2()`.
- **Met:** `metLevel` é truncado em 6 bits pelo core (`& 0x3F`): um
  clone nível 100 guarda met level 36. É cosmético.
- Tamanho do PKX depende do idioma do save (JP 63 / INT 73 bytes).

### 5.3 Gen 3 (PK3, 80 bytes caixa / 100 time; limite Deoxys, 386) — RAMO NOVO

- Formato moderno reduzido: nature OK, shiny via PID OK, IVs 0–31,
  EVs 0–252 por stat e total ≤ 510 (validados — fora disso é
  `CLONE_ERRO_ARGS`).
- **Habilidade slot 0/1 apenas.** Habilidade oculta (slot 2) NÃO existe
  em Gen 3 → vitrine (`CLONE_VITRINE_HABILIDADE`). O slot resolve a
  habilidade pela tabela `PersonalRSFRLGE` e o resultado é conferido
  contra o ID da build (`applyAbility()`); divergiu → vitrine.
- **Item via `nationalToG3`:** 128 = sem equivalente → vitrine. O ID
  Gen 3 vai para `heldItem3()`. Detalhe verificado no core
  (`Sav::invalidTransferReason()`): `availableItems()` de Gen 3 está
  na **numeração Gen 3** — por isso o pré-gate NÃO checa o item pelo
  ID nacional em Gen 3 (ele checaria o número errado); o item Gen 3
  só é validado depois da conversão, no ramo + na segunda confirmação.
- **Ball:** sempre Poké Ball.
- **SEM metDate:** `metYear/metMonth/metDay` são no-ops em PK3
  (sempre 1900/1/1) — a data de encontro não existe em Gen 3 e o shim
  nem chama `metDate()`.
- **SEM country/region:** não existem em PK3 nem em Sav3 (retornam 0,
  setters no-ops). **SEM cast PK6/PK7.**
- Gênero/forma vão ANTES de ability/shiny (o PID usa os dois).
- `partyCount` é ajustado pelo shim ao clonar para o time
  (`Sav3::pkm(slot)` NÃO ajusta sozinho — verificado em
  `source/sav/Sav3.cpp`, diferente de Gen 1/2, onde o setter ajusta).
- O save Gen 3 tem **duas cópias** (slots de 14 setores em `0x0` e
  `0xE000`); o core edita só a ativa (maior contador) e o `resign()`
  recalcula os checksums só dela — é normal e seguro (o jogo carrega
  a cópia de maior contador). O `.bak` continua sendo a única rede de
  segurança.
- O core **não distingue Ruby/Sapphire nem FireRed/LeafGreen**
  (`Sav3::version()` devolve `S`/`E`/`FR`); o nome exibido sai
  combinado (§4.1).

### 5.4 Gen 4 (PK4, 136 bytes; limite Arceus, 493)

- Como Gen 6/7, mas **sem country/region/consoleRegion** (não existem
  em PK4 nem em Sav4) e com **habilidade oculta (slot 2) RECUSADA**
  (`CLONE_VITRINE_OCULTA_GEN4`) — **A CONFIRMAR** o que
  `PersonalDPPtHGSS::ability(espécie, 2)` devolve e se `setAbility(2)`
  produz uma habilidade válida no jogo (mesma ressalva do Cloner,
  `docs/seguranca.md` §7.2).
- Golpes HM no clone funcionam no save, mas travam transferência futura
  (o core lista 8 HMs banidos). Não é risco de corrupção; é restrição
  de lista — evitar HMs nas builds Gen 4.
- O save tem duas cópias (ativa por contadores); só a ativa é editada
  e re-assinada (2 checksums CCITT-16).

### 5.5 Gen 5 (PK5, 136 bytes; limite Genesect, 649)

- Como Gen 6/7, sem country/region; **habilidade oculta OK**.
- `resign()` recalcula 70 blocos CCITT-16 (com espelho).

### 5.6 Gen 6/7 (PK6/PK7, 232 bytes; limites 721/807)

- Igual ao V2 original (OT/TID/SID/idioma/país/região herdados do save,
  cast PK6/PK7 para country/region/consoleRegion), com duas mudanças:
  **limite de espécie por geração** (721 em Gen 6, 807 em Gen 7 — antes
  era 807 fixo) e **registro na Pokédex** (`sav->dex(pk)` depois de
  injetar — o V2 não fazia; o PKSM original faz em `sav_inject_pkx()`).

### 5.7 Limites de espécie e de caixa

| Gen | Limite de espécie | Caixas × slots |
|---|---|---|
| 1 | 151 (Mew) | INT 12 × 20; JPN 8 × 30 |
| 2 | 251 (Celebi) | INT 14 × 20; JPN 9 × 30 |
| 3 | 386 (Deoxys) | 14 × 30 |
| 4 | 493 (Arceus) | 18 × 30 |
| 5 | 649 (Genesect) | 24 × 30 |
| 6 | 721 | 31 × 30 |
| 7 | 807 | 32 × 30 |

`pksmcore_find_free_box()` / `box_species()` / `read_box()` usam
`maxSlot()/maxBoxes()` do core (20 INT / 30 JPN em Gen 1/2) em vez do
30 fixo do V2 original — em Gen 1/2 o setter de caixa **falha em
silêncio** fora do limite, então validar antes é obrigatório.

---

## 6. Dinheiro, shiny e nível 100 — por geração

| Ação | Gen 1 | Gen 2 | Gen 3 | Gen 4/5 | Gen 6/7 |
|---|---|---|---|---|---|
| Dinheiro máximo | 999.999 | 999.999 | 999.999 | 999.999 | 9.999.999 |
| `pksmcore_set_money` | limita ao cap | limita ao cap | limita ao cap | limita ao cap | limita ao cap |
| Alternar shiny | **recusa (-2)** — não existe shiny no jogo | via DVs (setter do core) | via PID | via PID | via PID |
| Nível 100 | via core (`level`+`partyLevel`+`updatePartyData`) | idem | idem | idem | idem |

### 6.1 Por que o V2 só AVISA de checksum inválido (e não recusa como o Cloner)

`savefile_open_checksums_ok()` continua só informativo e `savefile_load()`
não recusa um save com checksums inválidos na abertura — diferente do
Cloner, que recusa. Motivo, verificado no core:

- **Gen 1:** `checksumsValid()` verifica **só** a soma dos dados
  principais — as somas das caixas (bancos 2/3) não entram ("Only the
  main data sum determines validity; the bank box sums are not part of
  it", `source/sav/Sav1.cpp`).
- **Gen 2:** verifica **só** o checksum primário — o secundário "routinely"
  fica desatualizado em cartuchos reais ("Primary checksum only; real
  carts routinely carry a stale secondary copy", `source/sav/Sav2.cpp`).
- Ou seja: em Gen 1/2 um save legítimo pode ter `checksumsValid() == false`
  por um detalhe que o jogo aceita, e um save com problema numa caixa
  pode ter `checksumsValid() == true`. Recusar por checksum em Gen 1/2
  seria recusar saves bons e aceitar saves ruins.

Por isso o V2 mantém o comportamento original (aviso amarelo
"checksums invalidos no save original", edição liberada) e a segurança
vem da **verificação pós-escrita por releitura** (espécie/nível/shiny
do clone conferidos no arquivo relido do disco) + do `.bak` — não do
checksum de abertura. Em Gen 3–7 o `checksumsValid()` cobre os blocos
(CCITT-16/CRC-16 + SHA-256 + memecrypto em Gen 7), mas a regra é a
mesma para todas as gerações: **avisar, não recusar**.

---

## 7. O que NÃO foi validado (sem saves reais, sem 3DS)

Nada abaixo foi testado: não há saves reais de Gen 1/2/3/4/5 neste
ambiente e não há 3DS para rodar o build. O que foi feito foi verificação
estática (headers/fontes do core no pin + pesquisa) e revisão manual dos
símbolos usados (ver relatório da entrega).

1. **Nenhum clone real em Gen 1/2/3/4/5.** O ramo Gen 3 é novo e nunca
   rodou; os ramos Gen 1/2/4/5 foram adaptados do Cloner (que também
   nunca foi testado em 3DS real). O protocolo de teste é o do Cloner
   (`docs/seguranca.md` §5): save descartável por geração/jogo, um build
   simples na caixa, restore no Checkpoint, abrir o jogo e conferir —
   só depois repetir no save principal.
2. **Tabelas Personal Gen 3.** O ramo Gen 3 usa `PersonalRSFRLGE`
   (`personal3` no romfs). O `build.yml` já copia `core/personals/*`
   (inclui `personal1-5`) para `romfs/personal/` — nada precisou mudar
   — mas ninguém confirmou que o `personal3` copiado é o arquivo certo
   nem que ele carrega no 3DS. Sem ele, o clone Gen 3 falha com
   `CLONE_ERRO_PERSONAL` (nada é escrito; o save não corrompe).
3. **Sprite/orientação e UI de Gen 1/2/3/4/5.** Fora do escopo (só shim
   + savefile): a UI do `main.c` ainda trata tudo como Gen 6/7 (ver §7.8).
4. **Tamanho do "main" DS.** 512 KiB (`0x80000`) é o tamanho do save DS
   no core (`SaveSize::DS`), mas nenhum "main" DS real do Checkpoint foi
   medido aqui. Se o Checkpoint entregar outro tamanho, o core decide
   mesmo assim (o tamanho não rejeita mais) — só o "palpite" de
   `game_by_size()` ficaria errado.
5. **Checkpoint com GBA VC.** Ver §4.2: depende da versão do Checkpoint
   do usuário. Se o Checkpoint dele não listar o inject, o fluxo via
   Checkpoint não existe e o save precisa vir por outro caminho
   (GodMode9/GBAVCSM) — fora do app.
6. **`.bak` ao lado do `main`.** O V2 guarda o `.bak` na mesma pasta do
   `main` (`savefile_backup()` faz `main.bak` na pasta). O guia do
   Checkpoint exige que a pasta de import contenha **somente o `main`** —
   um `main.bak` na pasta pode atrapalhar o restore no Checkpoint. O
   Cloner já resolveu isso (backup em pasta própria); o V2 ainda não
   (fora do escopo desta tarefa — `savefile_backup()` não foi tocado).
   Na prática: antes de restaurar no Checkpoint, remover/apagar o
   `main.bak` da pasta (ou mover o `.bak` para outro lugar).
7. **Verificação pós-clone de shiny em Gen 1.** Uma build shiny clonada
   para Gen 1 nasce não-shiny (o jogo não tem shiny) e a verificação
   pós-clone do `main.c` (`doClone()`) compara `shiny != (b->shiny != 0)`
   — vai falhar e restaurar o backup, com mensagem de "Verificacao
   falhou". É um fracasso **seguro** (nada errado foi escrito), mas
   confuso: o certo seria a UI marcar builds shiny como vitrine em
   Gen 1, ou pular a checagem de shiny quando a geração é 1 (ver §7.8).
8. **Pendências no `main.c` (fora do escopo — `main.c` NÃO foi tocado):**
   - `jogo_atual_gen()` retorna 7 para qualquer jogo que não seja
     Gen 6/7 — a trava de vitrine do `main.c` (`build_e_vitrine()`)
     trata todo save Gen 1–5 como Gen 7. Precisa usar
     `savefile_generation()` (novo) para a geração real.
   - `doClone()` bloqueia o clone quando `!versionKnown` (pasta sem
     Title ID conhecido). Injects Gen 3 nunca têm Title ID conhecido →
     o clone Gen 3 fica bloqueado até o `main.c` aceitar jogos
     identificados por conteúdo (ex.: aceitar quando
     `savefile_generation()` é válido). DS/VC agora passam (o
     `game_by_title()` por prefixo casa `ADAE...` e
     `0004000000171000...`).
   - `doMoneyMax()` verifica o dinheiro contra `MONEY_MAX` = 9999999:
     em Gen 1–5 o cap é 999999, então o dinheiro máximo seria escrito
     certo pelo shim e **reprovado** na verificação do `main.c`
     ("Verificacao falhou. Backup restaurado."). Precisa comparar com
     o cap da geração (ex.: via `pksmcore_money_max()`).
   - `loadSave()` usa `saves[idx].game` (palpite da varredura) e ignora
     o `*out_game` devolvido por `savefile_load()`: o nome exato do
     core (ex.: "Pokemon Gold" em vez de "Pokemon Red (VC)") só aparece
     na UI se o `main.c` passar a usar o retorno (`curGame = g`).
   - `doToggleShiny()` em Gen 1 recebe `-2` do shim e mostra a mensagem
     genérica de falha — o ideal seria "Nao existe shiny em Gen 1".

### Itens A CONFIRMAR (herdados do Cloner + novos)

1. `PK1::nature()` / `PK1::shiny()` — o jogo não usa nenhum dos dois em
   Gen 1; só importa para transferência futura e para a UI não prometer
   o que não existe. (Cloner §7.1.)
2. `PersonalDPPtHGSS::ability(espécie, 2)` / `PK4::setAbility(2)` — o
   que acontece com habilidade oculta em Gen 4? Regra segura até
   confirmar: slot 2 = vitrine em Gen 4. (Cloner §7.2.)
3. Nome e layout exatos dos arquivos que o Checkpoint produz para VC
   (Gen 1/2) e para cartucho de DS (Gen 4/5) no console do usuário: o
   arquivo se chama `main`? Há outros arquivos na pasta? (Cloner §7.3.
   O guia do Checkpoint diz que sim — `main`, pasta só com ele — mas
   falta ver no console do usuário.)
4. Tamanho exato do save VC (32 KiB) e se o Checkpoint entrega o save
   "pelado" ou com embrulho (o core tolera embrulho via
   `recognizeSaveLayout()`). (Cloner §7.4.)
5. **NOVO — Crystal JPN:** o "main" do Checkpoint para Crystal JPN
   (`0004000000172500`) tem 32 KiB ou 64 KiB? O cartucho japonês de
   Crystal usa SRAM de 64 KiB (Bulbapedia — Save data structure Gen II).
   A entrada em `GAME_LIST` usa `size = -1` até confirmar.
6. **NOVO — `availableItems()` Gen 3:** confirmado no código que
   `invalidTransferReason()` compara `heldItem3` com `availableItems()`
   (numeração Gen 3). O pré-gate foi ajustado para não checar o item
   nacional em Gen 3 — mas falta um teste real com um item cujo ID
   nacional difira do ID Gen 3, para confirmar que o gate não recusa
   (nem aceita) errado.
7. **NOVO — `Sav3::pkm(box, slot)` com slot dividido entre setores:**
   o core concatena o PKM quando ele cruza o fim de um setor
   (`boxOffset % 0x1000 + 80 > 0xF80`). O shim usa o setter do core,
   que trata isso — falta teste real com um clone num slot dividido.
8. Versão mínima do Checkpoint com suporte a DS e a VC no console do
   usuário, e se o `.cia` é obrigatório para DS (para WarioWare D.I.Y.
   o `.cia` é obrigatório; para os jogos Pokémon de DS, confirmar).
   (Cloner §7.8.)

---

## 8. Fontes

**PKSM-Core — pin `05f1be33c86d98ab379b7f0ae3db455e7782e50f`
(FlagBrew/PKSM-Core), lido via arquivos raw no GitHub em 2026-12-05:**

- `include/sav/Sav.hpp` — `Sav` base: `getSave()`, `buildSave()`,
  `checkGBType()`/`checkGBAType()`/`checkDSType()`,
  `invalidTransferReason()`, `availableSpecies/Moves/Items/Abilities/
  Balls()`, `formCount()`, `maxBoxes()`, `maxSlot()`, `pkm()`, `dex()`,
  `emptyPkm()`, `BadTransferReason`.
- `source/sav/Sav.cpp` — `getSave()`/`buildSave()` (tamanhos → classes),
  `checkGBType()`/`checkDSType()`/`checkGBAType()`,
  `invalidTransferReason()` (MOVE/SPECIES/FORM/ABILITY/ITEM/BALL; ramo
  Gen ≤2 com `heldItem2`, ramo Gen 3 com `heldItem3` vs
  `availableItems()`, ramo Gen 4+ com `heldItem()` nacional).
- `include/sav/Sav3.hpp` — `generation() = THREE`, `maxBoxes() = 14`,
  `isValid()`, `getVersion()`, `resign()`, `checksumsValid()`,
  `validItems3()`, `dex()`, `pkm` nas 4 formas, `cryptBoxData`;
  `country/subRegion/consoleRegion` retornam 0, setters no-ops.
- `source/sav/Sav3.cpp` — `Sav(dt, 0x20000)`; `loadBlocks()` (dois slots
  em `0x0`/`0xE000`); `version()` devolve `S` p/ RS, `E` p/ E, `FR` p/
  FRLG; `resign()` (checksums por setor + Hall of Fame);
  `checksumsValid()`; `pkm(slot)` (partyClone + encrypt, **sem**
  ajuste de `partyCount`); `pkm(box, slot)` (encrypt, PKM dividido
  entre setores); `dex()` (visto + capturado, Unown/Spinda com PID).
- `include/pkx/PK3.hpp` — `BOX_LENGTH 80`, `PARTY_LENGTH 100`,
  `FORMAT_SPECIES_LIMIT = Deoxys`, `metYear/metMonth/metDay` no-ops
  (1900/1/1), `currentHandler` sempre OT, `hiddenAbility()`,
  `heldItem3()`, `maxIV 31`, `maxEV 252`, `maxEVTotal 510`,
  `baseFriendship()` via `PersonalRSFRLGE`.
- `include/pkx/PK1.hpp` / `PK2.hpp` — `BOX_LENGTH 33/32`,
  `PARTY_LENGTH 44/48`, `JP/INT_LENGTH_WITH_NAMES 59/69` e `63/73`,
  `maxIV 0xF`, `maxEV 0xFFFF`, `heldItem2()`, `partyLevel()`/
  `updatePartyData()`, `baseFriendship()` (PK2 = 70).
- `include/enums/GameVersion.hpp` — valores: S 1, R 2, E 3, FR 4, LG 5,
  HG 7, SS 8, D 10, P 11, Pt 12, W 20, B 21, W2 22, B2 23, X 24, Y 25,
  AS 26, OR 27, SN 30, MN 31, US 32, UM 33, RD 35, GN 36, BU 37,
  YW 38, GD 39, SV 40, C 41.
- `include/enums/Generation.hpp` — `THREE = 6` (valores internos;
  comparações usam as constantes nomeadas).
- `include/utils/ValueConverter.hpp` — `ItemConverter::nationalToG2`,
  `nationalToG3`, `ITEM_NOT_CONVERTIBLE = 128`.
- `include/utils/VersionTables.hpp` — `availableItems/Moves/Species/
  Abilities/Balls()`, `formCount()`, `maxItem/Move/Species/Ability/Ball()`.

**Arquivos locais (projeto, lidos em 2026-12-05):**

- `~/workspace/pokemon-clone-homebrew/source/pksmcore_wrap.cpp` (1092
  linhas) e `pksmcore_wrap.h` — shim multi-geração Gen 1/2/4/5
  (`buildPkx`, `speciesLimit`, `boxLength`, `applyAbility`, gate via
  conjuntos do core + `invalidTransferReason`).
- `~/workspace/pokemon-clone-homebrew/source/main.c` linhas 200–280
  (`scanSaves`: lista todo `main` em
  `sdmc:/3ds/Checkpoint/saves/<jogo>/<slot>/main`, sem filtro por
  Title ID).
- `~/workspace/pokemon-clone-homebrew/docs/seguranca.md` §0–1 e §7 —
  desenho do clone por geração, `checksumsValid()` por geração,
  itens A CONFIRMAR.
- `~/workspace/pokemon-save-editor-pksmcore/source/main.c` — `loadSave()`,
  `scanSaves()`, `doClone()`, `doMoneyMax()`, `doLevel100()`,
  `doToggleShiny()`, `jogo_atual_gen()`, `build_e_vitrine()` (lidos
  para não quebrar a integração; `main.c` NÃO foi alterado).

**Web (pesquisa de 2026-12-05):**

- Lista de títulos Pokémon para 3DS (Title IDs + códigos de produto) —
  <https://gist.github.com/Bl4ckSh4rk/256ed3b857c9677310837d5180121f35>
  (fonte dos Title IDs de VC Gen 1/2 e dos Title IDs 3DS Gen 6/7).
- PKSM Wiki — FAQs (FlagBrew/PKSM) —
  <https://github.com/FlagBrew/PKSM/wiki/FAQs> (tabela de pastas de
  backup PKSM/Checkpoint por jogo; Gen 3 via VC injects com Title IDs
  customizados; "For official VC games in non-English languages PKSM
  may fail to automatically recognize them").
- PKSM — site oficial — <https://pksm.app/> (Gen 1/2 via VC, Gen 3 via
  injects/Extra Saves; "Generation I and II Virtual Console titles are
  normally detected automatically").
- Managing 3DS Saves: Using Checkpoint (Project Pokémon) —
  <https://projectpokemon.org/home/forums/topic/45131-managing-3ds-saves-using-checkpoint/?do=findComment&comment=254053>
  (Checkpoint cobre "3DS cartridges, 3DS eShop titles (including GB and
  GBC virtual console), and NDS cartridges"; backup em
  `/3ds/Checkpoint/saves/<jogo>/<slot>`; "Your file in the folder MUST
  be named `main`"; "There cannot be other files in the same folder
  your import from (such as `main.bak`)").
- Checkpoint 3DS (GameBrew) — <https://www.gamebrew.org/wiki/Checkpoint_3DS>
  (pastas `sdmc:/3ds/Checkpoint/saves/<unique id> <game title>`; "GBA
  Virtual Console saves now move between consoles... A backup is now
  the bare save file, the same 512 B to 128 KB `.sav`").
- Game Verifying — List of Pokemon Titles —
  <https://gameverifying.com/wiki/lists/pokemon> (códigos DS: `ADAE`
  Diamond USA, `APAE` Pearl USA, `CPUE` Platinum USA, `IPKE` HeartGold
  USA, `IPGE` SoulSilver USA, `IRBO` Black USA/EUR, `IRAO` White
  USA/EUR, `IREO` Black 2 USA/EUR, `IRDO` White 2 USA/EUR).
- Nintendo DS Download Content (DWC Wiki) —
  <https://github.com/barronwaffles/dwc_network_server_emulator/wiki/Nintendo-DS-Download-Content>
  (confirmação independente dos códigos DS, ex.: `NTR-CPUE-USA`,
  `IRBO` Black USA/Europe, `IRDO` White 2 USA/Europe).
- Gen 1 Pokémon VC — NTR Overlay (GBAtemp) —
  <https://gbatemp.net/goto/post?id=7125568/page-22> (pastas de plugin
  `SD/plugin/0004000000171000` Red ENG, `...171100` Blue ENG,
  `...171200` Yellow ENG — confirmação independente dos Title IDs ENG).
- Pokémon Gold/Silver VC (pokemon.com) —
  <https://www.pokemon.com/us/pokemon-video-games/pokemon-gold-version-and-pokemon-silver-version>
  (lançamento VC em 22/09/2017).
- List of Virtual Console games for Nintendo 3DS (North America)
  (Wikipedia) —
  <https://en.wikipedia.org/wiki/List_of_Virtual_Console_games_for_Nintendo_3DS_(North_America)>
  (Yellow 27/02/2016; Gold/Silver 22/09/2017; Crystal 26/01/2018).
- Save data structure (Generation II) (Bulbapedia) —
  <https://bulbapedia.bulbagarden.net/wiki/Save_data_structure_(Generation_II)>
  (save Gen 2 = 32 KiB `0x8000`; Japanese Crystal usa 64 KiB).
- Is there a way to edit/change save files for 'fake' virtual console
  titles? (GBAtemp) —
  <https://gbatemp.net/threads/is-there-a-way-to-edit-change-save-files-for-fake-virtual-console-titles.568416/>
  ("Checkpoint doesn't support GBA VC saves at the moment"; GBA VC
  precisa de save type 1024kbit; PKSM com Title IDs customizados).
