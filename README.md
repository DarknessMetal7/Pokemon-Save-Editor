# Pokemon Save Editor — V2.1.0 (PKSM-Core)

Editor de saves de Pokémon para Nintendo 3DS, por **Darkness Metal**.

> **Som da logo (2026-12-29):** a logo Team Darkness Metal entra com fade-in suave, zoom sutil centrado sem cortar, leve pulso de brilho e fade-out; junto dela toca o riff de guitarra metal oficial aprovado pelo Guigo, embutido em 22050 Hz e volume seguro; pular a logo corta o som, a BGM só começa depois e falha de áudio nunca impede o app de abrir. No teste em aparelho, confira efeito e som na logo, corte ao pular/HOME e BGM sem sobreposição.

Edite o save do seu jogo Pokémon **direto no 3DS**, sem PC: dinheiro
máximo, nível 100, trocar shiny e **clonar Pokémon pré-montados**
para o time ou para a caixa — **grade estilo PKSM (Opção A)** com
todos os 1025 Pokémon e, para cada espécie legítima em cada um dos
**16 grupos de jogos Gen 1–7, 3 variações competitivas + 3 de
história** prontas e legais naquele jogo, que você pode **editar**
(golpes, habilidade, nature e item) antes de clonar. Quem não injeta
no jogo do contexto aparece igual aos demais, só com **contorno
vermelho**. Tudo em português brasileiro, com enciclopédia dentro do
app, **sprites embutidos** e **música de fundo** própria (stoner
rock; o remix do Mewmore continua como reserva).

> **Aviso importante:** esta é a versão 2 e **não foi testada em um
> save real nem em um 3DS**. O motor de saves agora é o PKSM-Core
> (o mesmo do PKSM, testado por milhares de pessoas), mas a nossa
> integração (shim + interface) nunca rodou num console. **Faça
> backup no Checkpoint antes de usar** e teste primeiro num save
> descartável. Se o jogo recusar o save, restaure o `.bak` com o
> botão Y do app (ou o backup do Checkpoint).

## Versão 2.1.0 (2026-12-29) — logo Team Darkness Metal

- **Logo da desenvolvedora na abertura**: a logo aprovada da
  **Team Darkness Metal** (`romfs/logo_team.png`, 400×240) aparece
  em tela cheia na tela de cima por ~2,4 s (144 quadros), **logo
  após montar o romfs e antes do áudio, da procura de saves e da
  interface**, igual aos outros projetos. **Qualquer botão ou
  toque pula** (a tecla que pula não vaza para a interface). Este
  app não tem `gfx`/tex3ds: a logo vai no romfs e carrega pelo
  loader existente (`sprite_carregar_caminho` em
  `source/sprite.c`, via lodepng), liberada com `sprite_liberar`
  após sincronizar a GPU. Se a logo não carregar, o app abre
  normal — ela nunca impede o uso nem toca em save. Fechar pelo
  **HOME** durante a logo sai limpo, sem iniciar áudio nem
  procurar saves.
- **Correção do crash ao sair** (reportado de novo em 2026-12-22;
  a correção de 2026-12-15 não bastou): GPU sincronizada antes de
  apagar texturas/targets, sessão do core fechada antes do
  `free`, `textBuf` apagado antes do `romfsExit`, NDSP pausado
  antes de limpar os wavebufs, thread de áudio sem liberar
  buffers/arquivo se o `threadJoin` falhar (use-after-free), base
  3+3 fechada e romfs desmontado (só se montou) antes do
  `C2D_Fini`, targets apagados entre `C2D_Fini` e `C3D_Fini`. A
  correção já estava no código local; esta versão é a que a leva
  para teste. **Ainda falta o teste no 3DS real** — não é
  "pronto" antes disso.
- Versão visível no menu principal e na tela da logo (**V2.1.0**),
  na descrição do `.smdh` e no `.cia` (makerom 2.1.0).

### Como testar esta versão

1. **Desinstale a versão antiga e instale a nova** (`.cia` pelo
   FBI) — **nunca instale por cima**. Para o `.3dsx`, substitua o
   `.3dsx` + `.smdh` na pasta `3ds/` do SD.
2. **Save descartável + Checkpoint primeiro**: faça backup no
   Checkpoint e teste num save descartável, **nunca no save
   principal**. Se o jogo recusar o save, restaure o `.bak` (Y)
   ou o backup do Checkpoint.
3. Abra e confira a **logo Team Darkness Metal**; aperte um botão
   para pular e confira que a tecla não vaza para a interface.
4. Teste a saída nos dois formatos (`.cia` e `.3dsx`): **START
   duas vezes** (na grade/página o START abre o menu do contexto;
   nas outras telas, START pede confirmação e START de novo sai)
   e **fechar pelo HOME** — inclusive durante a logo. Não pode
   crashar em nenhum deles.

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
  ├─ sprite.c/.h + lodepng.c/.h (sprite embutido no romfs, com sobrescrita opcional no SD)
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

## Jogos suportados (Gen 1–7)

O editor abre saves de **todas as gerações que o 3DS aceita**:
Virtual Console (GB/GBC), GBA VC (inject), cartucho DS e cartucho
3DS. O save é reconhecido **pelo conteúdo** (o PKSM-Core decide se
o arquivo é um save válido e de qual jogo/geração) — o tamanho do
arquivo e o nome da pasta do Checkpoint são só dicas para exibir o
nome do jogo, nunca motivo de rejeição. A lista completa de Title
IDs e códigos está em `docs/deteccao-multigeracao.md`.

| Geração | Jogos | Como obter o save | Tamanho do `main` |
|---|---|---|---|
| Gen 1 | Red / Green / Blue / Yellow (VC do 3DS) | Checkpoint (backup do título VC) | 32 KiB |
| Gen 2 | Gold / Silver / Crystal (VC do 3DS) | Checkpoint (backup do título VC) | 32 KiB (Crystal JPN: a confirmar, 32 ou 64 KiB) |
| Gen 3 | Ruby / Sapphire / Emerald / FireRed / LeafGreen (GBA VC **inject**) | Checkpoint recente (backup do inject); se não listar, extrair o `.sav` com GodMode9/GBAVCSM | 128 KiB (save 1024kbit) |
| Gen 4 | Diamond / Pearl / Platinum / HeartGold / SoulSilver (DS) | Checkpoint (backup do cartucho DS) | 512 KiB |
| Gen 5 | Black / White / Black 2 / White 2 (DS) | Checkpoint (backup do cartucho DS) | 512 KiB |
| Gen 6 | X / Y (0004000000055D00 / 0004000000055E00), Omega Ruby / Alpha Sapphire (000400000011C400 / 000400000011C500) | Checkpoint | X/Y: 0x65600; ORAS: 0x76000 |
| Gen 7 | Sun / Moon (0004000000164800 / 0004000000175E00), Ultra Sun / Ultra Moon (00040000001B5000 / 00040000001B5100) | Checkpoint | SM: 0x6BE00; USUM: 0x6CC00 |

### Como pegar o save de VC, DS ou hack ROM via Checkpoint

1. Abra o **Checkpoint** no 3DS, escolha o jogo (título VC, cartucho
   DS ou jogo 3DS) e faça o backup.
2. O arquivo se chama **`main`** e fica em
   `sdmc:/3ds/Checkpoint/saves/<jogo>/<slot>/main` — o editor lista
   **todo** arquivo `main` nessa pasta, sem filtrar por Title ID.
3. Para **hack ROMs**: se a hack mantém o formato do save original,
   o core reconhece normalmente e o editor funciona como num save
   normal. Se a hack mudou o formato do save, o core não reconhece
   — ver "Save não reconhecido" abaixo.
4. Para **GBA VC (inject)**: o Checkpoint precisa ser recente (as
   versões antigas não suportavam saves de GBA VC). O save precisa
   ser do tipo **1024kbit (128 KiB)**.

> **GBA VC oficial de Pokémon NÃO existe.** Os jogos de GBA (Ruby,
> Sapphire, Emerald, FireRed, LeafGreen) nunca foram lançados no
> Virtual Console do 3DS — o que existe são **injects** (um VC de
> GBA genérico com a ROM Pokémon injetada, com Title IDs
> arbitrários). Por isso não há tabela de Title IDs para Gen 3: a
> identificação é 100% pelo conteúdo do save.

### O que fazer se o save não for reconhecido

Ao abrir, se aparecer **"Save nao reconhecido. Nao editei nada."**,
o PKSM-Core não entendeu o formato do arquivo (ex.: hack ROM que
mudou o layout do save, ou um save de Gen 8/9 / LGPE, que o app não
cobre). **Nada foi editado**: o arquivo em disco continua igual e
nenhum byte foi escrito. Restaure o backup no Checkpoint e não
tente forçar — o app nunca adivinha o formato nem escreve às
cegas. Se o jogo for um inject Gen 3, confira se o save é 1024kbit
(128 KiB) e se o Checkpoint é recente.

### Dinheiro máximo por geração

| Gerações | Máximo |
|---|---|
| Gen 1–5 | 999.999 |
| Gen 6–7 | 9.999.999 |

O botão SELECT (dinheiro MAX) escreve o cap da geração do save
carregado e verifica contra esse mesmo cap.

### Ressalvas por geração (Gen 1/2/3)

- **Gen 1:** não tem **shiny** (um build shiny clonado nasce
  normal), não tem **habilidade**, não tem **nature** e não tem
  **item segurado** (o byte é o catchRate — o item do build é
  descartado). IVs viram DVs (IV 31 → DV 15) e EVs viram stat exp.
  O core não distingue Red/Blue/Yellow — o nome exibido é o do
  formato ("Pokemon Red").
- **Gen 2:** não tem **habilidade**; o **shiny vem dos DVs** e a
  **nature vem da EXP** (o editor calcula a EXP para a nature
  escolhida — se ela subiria o nível, o build é vitrine naquele
  nível). Itens precisam de equivalente em Gen 2 (sem equivalente,
  vitrine). O core distingue Gold/Silver/Crystal (e INT/JPN/KOR).
- **Gen 3:** **sem habilidade oculta** (slot 2 é vitrine); itens
  precisam de equivalente em Gen 3; não há data de encontro (o jogo
  não guarda). O core não distingue Ruby/Sapphire nem
  FireRed/LeafGreen — os nomes saem combinados ("Pokemon
  Ruby/Sapphire", "Pokemon FireRed/LeafGreen").
- **Gen 4:** **habilidade oculta A CONFIRMAR** — até confirmar o
  que o core devolve para o slot 2 em Gen 4, ela é tratada como
  vitrine. Evite HMs nas builds Gen 4 (travam transferência futura).
- **Gen 1–3, físico ou especial:** não existe a divisão por golpe —
  o que decide é o **tipo** do golpe (Fire, Water, Electric, Grass,
  Ice, Psychic, Dragon e Dark são especiais; os demais são físicos).
- **Checksums em Gen 1/2:** o `checksumsValid()` do core verifica
  pouco nessas gerações (só a soma principal / só o checksum
  primário), então um save legítimo pode chegar com checksum
  "inválido" — o app só **avisa** e não recusa; a segurança vem da
  verificação pós-escrita por releitura + do `.bak`.
- **Nada disso foi testado num 3DS real nem com saves reais de
  Gen 1–5** (ver "O que NÃO é verificado / riscos" e
  `docs/deteccao-multigeracao.md` §7).

## Requisitos

- Nintendo 3DS com **Luma3DS** (CFW) e **Homebrew Launcher** (para o
  `.3dsx`) ou **FBI** (para instalar o `.cia`).
- **Checkpoint** instalado: abra o jogo nele e faça o backup do save
  antes de editar. O editor lê o arquivo `main` descriptografado que
  o Checkpoint cria em `3ds/Checkpoint/saves/` — vale para títulos
  VC (Gen 1/2), injects GBA VC (Gen 3), cartuchos DS (Gen 4/5) e
  jogos 3DS (Gen 6/7). Para GBA VC, use um Checkpoint recente.

## Instalação

1. Baixe o artefato `PokemonSaveEditor` na aba **Actions** deste
   repositório (tem `.cia`, `.3dsx` e `.smdh`).
2. `.cia`: copie para o SD e instale pelo FBI.
   `.3dsx` + `.smdh`: copie para `3ds/PokemonSaveEditor/` no SD e
   abra pelo Homebrew Launcher.
3. Abra o Checkpoint, escolha o jogo Pokémon e faça o backup.
4. Abra o Pokemon Save Editor.

## Controles

Na grade e na página os botões são **os mesmos da Pokédex 3DS
Edition aprovada** (estilo PKSM): D-pad/Circle Pad move, **A** abre a
página / edita a variação, **B** volta, **L/R** rola a grade de
página (na página, troca a variação focada), **X** troca
espécies/formas na grade e **clona** na página (aperte 2x), **Y**
busca por letra, **START** abre o menu do contexto, **SELECT
segurado** mostra a ajuda da tela. Nas outras telas, START sai.
Pesquisa original dos controles do PKSM: `docs/controles-pksm.md`.

### Tela tátil
- A tela de baixo é a interativa; a de cima mostra o selecionado
  grande e o detalhe da variação focada.
- **Grade 6×5**: 1º toque seleciona, 2º toque no mesmo Pokémon abre
  a página. Botões **Buscar / Jogo / Formas / Ajuda** e **barrinha
  lateral** tocável/arrastável para rolar as páginas.
- **Página**: 6 cards de variação (3 competitivas em cima, 3 de
  história embaixo); 1º toque foca, 2º edita. Botões **Editar /
  Clonar / Voltar** executam ao tocar.
- O toque complementa os botões, nunca os substitui.

### Menu principal
- **D-pad**: escolher — **A**: abrir — **START**: sair
- Opções: Meus Saves / Pokémon (grade e variações 3+3) /
  Enciclopédia / Música: ligada/desligada (A muta/desmuta)

### Meus Saves (time)
- **D-pad**: escolher o slot do time — **A**: nível 100 (aperte 2x)
- **X**: trocar shiny (aperte 2x) — **SELECT**: dinheiro MAX (aperte 2x)
- **B**: voltar — **Y**: restaurar o backup `.bak` — **START**: sair

### Grade e página (variações 3+3)
- **Sem save**: navegue escolhendo o jogo no menu **START** (ou no
  botão Jogo). Nada é escrito.
- **Com save**: o jogo do contexto é o **do save**, pela versão que
  o PKSM-Core lê do conteúdo — nunca adivinhado pelo nome da pasta.
  Se a versão exata não for reconhecida, nada é injetado.
- A grade mostra **todos** por padrão; o menu START pode filtrar
  "só os deste jogo". Quem não injeta no contexto tem **contorno
  vermelho** na célula e nos cards, sem texto de selo na tela. Na
  página dele, as variações mostradas são as do primeiro jogo em
  que ele é legítimo (o cabeçalho diz qual), só para consulta.
- Na página: **A** edita a variação focada (precisa de save
  carregado), **X** (2x) clona. Destino: **Time** (escolhe o slot —
  quem estiver lá é **substituído**) ou **Caixa** (primeiro livre).
  Sem save, o app pede para escolher o save e **revalida** espécie
  e variação no jogo daquele save antes de liberar a escrita.
- Origem honesta em cada card: **curado**, **curado adaptado** ou
  **sugestão** (gerada por modelo, nunca fingindo curadoria).

### Tela de edição (A na página)
- **D-pad**: escolher o campo (Golpe 1–4, Habilidade, Nature, Item)
  — **A**: abrir o seletor — **B**: voltar à página mantendo as
  edições — **Y**: restaurar a variação original.
- No seletor: **D-pad** navega, **Y** busca por letra, **A** escolhe.
  Opção incompatível com o jogo carregado tem **contorno vermelho**
  e **não pode ser escolhida**.

### Enciclopédia / Ajuda
- Tópicos: Nature, Ability, Itens segurados, TM e HM, Key Items,
  Shiny, Pokérus, Sobre / Créditos, Gerações (Gen 1–7), **Grade e
  variações 3+3**, além da lista de TMs (TM01–TM100).
- **D-pad**: rolar — **B**: voltar.

## Todos os Pokémon + contorno vermelho

A grade lista **todas as 1025 espécies (Gens 1–9)** e as 289 formas
(X alterna). A base embutida `romfs/builds/builds.bin` (~1,07 MiB,
CRC32 `c05cf56a`, lida sob demanda por `source/builds_db.c`) traz
**46.728 variações**: para cada uma das **7.788 combinações
espécie × jogo legítimas** nos 16 grupos Gen 1–7 (Red/Blue, Yellow,
Gold/Silver, Crystal, Ruby/Sapphire, Emerald, FireRed/LeafGreen,
Diamond/Pearl, Platinum, HeartGold/SoulSilver, Black/White,
Black 2/White 2, X/Y, Omega Ruby/Alpha Sapphire, Sun/Moon,
Ultra Sun/Ultra Moon), 3 competitivas + 3 de história no nível 100,
só com golpes do learnset daquele grupo, habilidade/nature/item
legais na geração (Gen 1 sem nature/habilidade/item; Gen 2 sem
nature/habilidade; habilidade oculta só da Gen 5 em diante; Mega
Stone só em X/Y e ORAS). Ex.: o Umbreon de Black 2/White 2 tem
Foul Play e Heal Bell; em X/Y e Sun/Moon a versão adaptada sai sem
esses golpes. Deoxys fica com contorno vermelho em Emerald e
FireRed/LeafGreen (a forma base não é a forma desses jogos).
As formas continuam com o build único de `listas_full.c` (só
Rotom-Wash é clonável). Se `builds.bin` faltar ou estiver
corrompido, o app avisa e cai para os builds antigos
competitivo+história — os gates de escrita não mudam.

### A trava (o app não deixa injetar o que o jogo não aceita)

A recusa acontece em camadas, sempre **antes de qualquer backup ou
escrita**: a página não edita/clona variação com contorno vermelho;
`doClone()` confere legalidade na geração e legitimidade da espécie
no grupo do save; o **gate do PKSM-Core** (dry-run) valida espécie,
golpes, forma, habilidade, item e bola nas tabelas do próprio core;
só então vem backup `.bak`, escrita com `finishEditing()` +
`checksumsValid()`, verificação por releitura e restauração do
`.bak` em qualquer falha. Save de formato desconhecido é recusado
na abertura, sem escrever nada.

## Builds semi-prontos e tela de edição

Toda variação já vem com **4 golpes + habilidade + nature + item**
(semi-prontos). Na edição, cada campo abre um seletor com **só
opções legais para o Pokémon e o jogo carregado**:

- **Golpes:** só os que o Pokémon aprende de verdade (learnset por
  espécie e geração, incluindo pré-evoluções e o Hydro Pump do
  Rotom-Wash). Os 3 golpes dos outros slots não aparecem. Golpe de
  jogo posterior tem contorno vermelho e não pode ser escolhido.
- **Habilidade:** só as possíveis do Pokémon e legais na geração
  (oculta não existe em Gen 3/4; em Gen 1/2 o campo nem aparece).
- **Nature:** as 25 (só Gen 3+). **Item:** só os do jogo carregado
  (em Gen 1 o campo nem aparece), mais "Nenhum".

As edições valem só para a sessão: **B** volta à página mantendo,
**Y** restaura a variação original, trocar de variação/espécie
descarta. Nota: o Gengar muda de habilidade conforme a geração
(Levitate em Gen 6, Cursed Body em Gen 7) — a habilidade do clone
vem do slot, pela tabela Personal do save.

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

### Sprites embutidos — zero configuração

Os sprites das **1.025 espécies vão EMBUTIDOS no `.cia`/`.3dsx`**,
em `romfs:/sprites/%04d.png` — **não precisa copiar nada para o
SD nem configurar nada**: instale o app e os sprites já aparecem.
O pacote tem **1.025 PNGs 96x96** (de `0001.png` = Bulbasaur a
`1025.png` = Pecharunt), **1.085.946 bytes (~1,1 MB)** no total,
incluindo as espécies de **Gen 8 e Gen 9 (#808–#1025)** que o PKSM
não tem. Junto vão os **sprites das formas** em
`romfs:/sprites/formas/%03d.png`: **289 PNGs 96x96 (377.807 bytes)**,
os mesmos da Pokédex — de 297 formas, faltam só as 8 montarias/modos
de Koraidon/Miraidon (índices 284–291), sem sprite na fonte. Na grade
de formas, a célula e o sprite grande mostram **o sprite da forma**
(Mega, Alola, Galar, Hisui, Gigantamax, Rotom-Wash etc.); forma sem
sprite próprio mostra o da espécie base, com o aviso
"(sprite da espécie base)" na tela. As 289 entradas de formas do
Editor não estão na mesma ordem nem com os mesmos nomes das 297 da
Pokédex, então o mapa entre elas fica em `source/formas_sprites.h`
(gerado por `tools/gerar_mapa_formas_sprites.py`): **250 formas com
sprite próprio e 39 com o da base** — dessas, 24 são evoluções novas
de Hisui e Paradoxos, cuja espécie base já é o sprite certo. O app carrega só o sprite do Pokémon exibido, na hora
(**no máximo 1 textura viva por vez** — o cache guarda só o
sprite atual), para continuar leve e funcionar no Old 3DS — o
pacote inteiro nunca é carregado na VRAM.

**Impacto no tamanho:** o pacote de sprites soma ~1,1 MB ao
artefato. O `.cia`/`.3dsx` passa de ~7,8 MB (com o MP3 de 3 MB da
música do PKSM) para **~8,9 MB**. O `romfs/` total fica em
~4,2 MB (sprites 1,1 MB + música 3,0 MB + tabelas Personal).

### Sobrescrita opcional no SD

Quer usar um sprite personalizado? Coloque o PNG em:

```
sdmc:/3ds/PokemonSaveEditor/sprites/%04d.png
```

Ex.: `0197.png` = Umbreon, `0025.png` = Pikachu. Forma também aceita
sobrescrita, em `sdmc:/3ds/PokemonSaveEditor/sprites/formas/%03d.png`
(índice global da forma na Pokédex; ex.: `131.png` = Rotom-Wash).
O app procura **primeiro no SD** e, se não achar o arquivo lá, usa o
sprite embutido — o SD é só sobrescrita, nunca obrigação.

**Sem o sprite em nenhum dos dois lugares, o app funciona
normal** — mostra um placeholder (bola + "?") no lugar do sprite,
com todas as informações em texto. O app funciona 100% offline.

### De onde vêm os sprites

**Fonte:** os sprites são os sprites do jogo, redistribuídos pelo
projeto **PokeAPI/sprites**
(https://raw.githubusercontent.com/PokeAPI/sprites/master/sprites/pokemon/{dex}.png,
96x96) — os mesmos que o PKSM mostra, incluindo Gen 8/9. A fonte
padrão do `tools/download_sprites.py` é a PokeAPI justamente por
isso: os PNGs têm o mesmo tamanho exibido pelo app (96 px) e o
pacote inteiro pesa só ~1,1 MB. A fonte alternativa `--source
official` usa a arte oficial da Pokédex
(https://assets.pokemon.com, 475x475) — cada arquivo é muito
maior e o pacote passaria de dezenas de MB à toa, por isso ela
**não** é usada no pacote embutido.

Para baixar (ou baixar de novo) o pacote, rode na pasta do projeto:

```
python3 tools/download_sprites.py --dex all --dest romfs/sprites
python3 tools/download_sprites.py --check --dex all --dest romfs/sprites  # lista os que faltam
```

O pacote pronto `sprites-pokemon-save-editor.zip` (51 PNGs) cobre
só as espécies curadas das listas — ele era o pacote do SD quando
os sprites ainda não eram embutidos; hoje só serve como referência
ou para sobrescrita no SD.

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

## Música de fundo e som do banner

A faixa embutida principal é o **stoner rock nosso** (2026-12-12):
WAV PCM16 mono 22050 Hz em `romfs/bgm.wav` (~16 s, ~700 KB), em
**loop sem corte** — a leitura volta ao início dentro do mesmo
buffer do NDSP, e cada amostra é convertida para os 44100 Hz do
canal por interpolação linear. Ela começa sozinha depois que o app
abre (tela de título, menus e dentro do app).

O remix eletrônico de Pokémon do artista **Mewmore** — a música de
fundo do PKSM 6.0.0–6.2.1, `romfs/audio.mp3` — **continua embutido
como reserva**: só toca se o `bgm.wav` faltar ou estiver inválido.

O **som do banner** (menu HOME do 3DS) é o `banner.wav` na raiz do
repositório (WAV mono 22050 Hz, ~2,8 s), embutido no `.cia` pelo
`bannertool makebanner` no workflow; sem o arquivo, o build cai
para 1 s de silêncio. Ele só toca com o `.cia` instalado, não pelo
`.3dsx`.

- **Mutar/desmutar:** opção **"Música: ligada/desligada"** no menu
  principal (item 5, **A** alterna). A escolha fica salva em
  `sdmc:/3ds/PokemonSaveEditor/config.txt` (`musica=1/0`) e vale na
  próxima abertura. Mutar não para a música no meio: o som some e,
  ao desmutar, ela continua de onde parou.
- **Arquivos embutidos:** o `romfs/bgm.wav` (principal) e o MP3
  original do PKSM (`romfs/audio.mp3`, mono, 44.1 kHz, 96 kbps,
  4min17s, ~3 MB, reserva) vão embutidos no `.cia`/`.3dsx` (pasta
  `romfs/`), então a música toca mesmo sem nada no SD.
- **Suas músicas:** MP3s seus em `sdmc:/3ds/PokemonSaveEditor/songs/`
  têm **prioridade** sobre a embutida: se a pasta tiver MP3s, o app
  toca eles em ordem alfabética, em loop. **Só MP3s de 44.1 kHz
  tocam** (outros são pulados em silêncio); estéreo é convertido
  para mono.
- **Como funciona por dentro:** o WAV é lido em streaming (com
  volta ao início no fim, sem corte) e o MP3 é decodificado em
  tempo real com o **minimp3** (single-header, domínio público, em
  `source/minimp3.h`); os dois tocam pelo **NDSP** (canal 0, PCM16
  mono, 44.1 kHz) numa thread própria, com 4 buffers de ~186 ms
  cada. O
  mapeamento DSP necessário ao `.cia` está declarado no RSF
  (`PokemonReal.rsf`, entradas `dsp::DSP` e `MemoryMapping`
  `1ff50000-1ff57fff` / `1ff70000-1ff77fff`).
- **Não atrapalha nada:** a música roda numa thread separada e não
  trava a UI, não atrasa a abertura do save e não interfere na
  escrita do save. Se o áudio falhar ao iniciar, **o app continua
  normal sem música** (sem erro fatal).
- **Tamanho adicionado:** ~700 KB do WAV + ~3 MB do MP3 de reserva + ~20 KB de código
  (minimp3 + `source/audio.c`); ~70 KB de RAM em uso. O limite de
  64 MB do SystemMode não é afetado.

**Crédito da faixa de reserva:** "Mewmore for the default background music" — como o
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
- **Nenhum clone real em Gen 1/2/3/4/5.** Os ramos Gen 1/2/4/5 do
  shim foram adaptados do Pokémon Cloner (também nunca testado em
  3DS real) e o ramo Gen 3 é novo e nunca rodou. Protocolo de
  teste por geração/jogo: save descartável, um build simples na
  caixa, restore no Checkpoint, abrir o jogo e conferir — só depois
  repetir no save principal. Ver `docs/deteccao-multigeracao.md`
  §7 para a lista completa do que não foi validado (tamanho do
  `main` DS, Crystal JPN 32 vs 64 KiB, tabelas Personal Gen 3,
  habilidade oculta em Gen 4, `.bak` ao lado do `main`).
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
   identifica o jogo/versão/geração **pelo conteúdo, via PKSM-Core**
   (o core decide se o arquivo é um save válido e de qual jogo). A
   pasta do Checkpoint (Title ID) e o tamanho do arquivo `main` são
   só dicas para exibir o nome antes de abrir. **Sem reconhecimento
   do core, o clone é bloqueado** — inclusive para pastas sem Title
   ID conhecido (injects Gen 3 e hack ROMs com formato original
   passam, porque o core validou o save ao abrir). A lista, os
   golpes, as habilidades e os itens oferecidos dependem desse jogo
   — a lição do Tomodachi vale aqui: conteúdo errado para o jogo ou
   a região corrompe o save, então o app **não oferece nada fora do
   jogo carregado**.
2. **Só conteúdo legal naquele jogo.** Os builds vêm das tabelas
   geradas a partir dos dados oficiais (veekun/PokeAPI + tabelas
   Personal do próprio jogo, via PKSM-Core): só golpes que o Pokémon
   aprende de verdade, só habilidades possíveis, só itens do jogo.
   A edição só deixa escolher entre essas opções legais.
3. **Trava de vitrine.** Antes de qualquer backup ou escrita, o
   clone verifica se o build é showcase na geração atual
   (`build_legal_em_gen()`) e recusa sem escrever nada — e depois
   roda o **gate do PKSM-Core** (`pksmcore_gate_build()`), que
   valida espécie, golpes, forma, habilidade, item e bola com as
   tabelas do próprio core e devolve o motivo exato da recusa.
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
romfs/builds/builds.bin  (base 3+3 por jogo, 46.728 variacoes, ~1,07 MiB, CRC32 c05cf56a)
romfs/logo_team.png      (400x240: logo Team Darkness Metal da abertura, via sprite.c/lodepng)
romfs/bgm.wav            (stoner rock nosso, WAV mono 22050 Hz — musica de fundo principal, loop, ~700 KB)
romfs/audio.mp3          (MP3 do PKSM 6.x, Mewmore — musica de fundo de reserva, ~3 MB)
banner.wav               (som do banner no menu HOME, WAV mono 22050 Hz ~2,8 s; bannertool no build do .cia)
tools/populate-romfs.sh  (copia core/personals/* p/ romfs/personal/ localmente)
tools/gerar_listas_full.py + tools/gerar_listas_full_report.json (gera source/listas_full.* a partir dos CSVs do pksmfull + veekun/PokeAPI)
source/main.c            (interface pt-BR Opcao A: grade 6x5, pagina com 6 cards, contexto, edicao legal)
source/builds_db.h/.c    (leitor sob demanda da base 3+3: magic/CRC, legitimidade, variacoes)
source/sprite.h/.c       (sprites embutidos romfs:/sprites/%04d.png + formas/%03d.png, cor corrigida bswap32, cache da grade)
source/formas_sprites.h  (mapa forma do Editor -> sprite da forma; gerado, ver tools/gerar_mapa_formas_sprites.py)
source/lodepng.h/.c      (LodePNG oficial, zlib — decodifica os PNGs do SD)
source/database.h/.c     (tabelas: 721 especies, 621 golpes, natures, itens, habilidades)
source/pksmcore_wrap.h/.cpp (shim C++ sobre o PKSM-Core)
source/savefile.h/.c     (leitura/escrita do "main", edicoes, backup .bak)
source/listas_full.h/.c  (tabelas completas: 1025 especies, 289 formas, learnsets, itens, habilidades — geradas)
source/listas.h/.c       (listas antigas 30+30 — LEGADO, sem uso; as listas atuais sao listas_full.*)
source/audio.h/.c + source/minimp3.h (musica de fundo: NDSP + decodificador minimp3)
source/enciclopedia.h    (textos de ajuda em pt-BR + tabela TM01-TM100, inclui o tópico Gerações Gen 1-7)
tools/download_sprites.py (baixa os sprites p/ sdmc:/3ds/PokemonSaveEditor/sprites/; --dex all = 1025)
tools/check_sintaxe.sh   (gcc -fsyntax-only com stubs + teste da base 3+3 + check_sprites.py)
tools/test_builds_db.c   (teste no PC do leitor da base: CRC, contagens, Umbreon, 46.728 leituras)
tools/check_sprites.py   (confere sprite <-> especie e a logica de backup/clone)
tools/check_formas_sprites.py (confere mapa/arquivos/zip dos sprites de formas)
tools/gerar_mapa_formas_sprites.py (gera source/formas_sprites.h a partir das listas do Editor e da Pokedex)
tools/stubs/             (headers 3ds.h/citro2d.h/ndsp/ndsp.h/ndsp/channel.h falsos, so p/ checagem no PC)
.github/workflows/build.yml
```
