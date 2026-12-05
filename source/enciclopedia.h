#pragma once

#include <3ds.h>

/* Enciclopedia e ajuda dentro do app (tudo em pt-BR).
 * Cada topico e um texto com quebras de linha; a tela de ajuda
 * rola o texto com Cima/Baixo. Linhas com no maximo 40 colunas. */

#define AJUDA_N_TOPICOS 8

static const char* const AJUDA_TITULOS[AJUDA_N_TOPICOS] = {
    "O que e Nature?",
    "O que e Ability?",
    "Itens segurados",
    "TM e HM",
    "Key Items",
    "O que e Shiny?",
    "O que e Pokerus?",
    "Sobre / Creditos"
};

static const char* const AJUDA_TEXTOS[AJUDA_N_TOPICOS] = {
    /* 0 - Nature */
    "NATURE (natureza)\n"
    "\n"
    "Toda especie tem uma nature.\n"
    "Ela aumenta UM stat em 10%\n"
    "e reduz OUTRO em 10%.\n"
    "\n"
    "Exemplo: Adamant\n"
    "+Ataque, -Atq. Especial.\n"
    "Otima para quem bate fisico.\n"
    "\n"
    "Timid: +Velocidade,\n"
    "-Ataque. Boa para quem\n"
    "ataca com golpe especial.\n"
    "\n"
    "5 natures sao neutras:\n"
    "Hardy, Docile, Serious,\n"
    "Bashful e Quirky.\n"
    "Elas nao mudam nada.\n"
    "\n"
    "Na lista de builds, a nature\n"
    "ja vem escolhida para o\n"
    "papel do Pokemon.\n"
    "\n"
    "Veja a descricao de cada\n"
    "nature na tela de detalhes\n"
    "do Pokemon clonado.",
    /* 1 - Ability */
    "ABILITY (habilidade)\n"
    "\n"
    "E um poder passivo do\n"
    "Pokemon, sempre ativo em\n"
    "batalha.\n"
    "\n"
    "Exemplos:\n"
    "- Levitate: imune a Ground.\n"
    "- Intimidate: reduz o\n"
    "  Ataque do oponente.\n"
    "- Protean: muda o tipo\n"
    "  para o tipo do golpe.\n"
    "- Prankster: golpes de\n"
    "  status agem primeiro.\n"
    "\n"
    "Cada especie tem 1 ou 2\n"
    "habilidades normais e, as\n"
    "vezes, uma HIDDEN ABILITY\n"
    "(habilidade oculta), mais\n"
    "rara e mais forte.\n"
    "\n"
    "Nas builds, a habilidade\n"
    "ja vem escolhida. A tela de\n"
    "detalhes mostra a descricao\n"
    "de cada habilidade usada.\n"
    "\n"
    "Algumas habilidades mudam\n"
    "de geracao em geracao:\n"
    "Gengar tem Levitate em\n"
    "X/Y/OR/AS e Cursed Body\n"
    "em Sun/Moon/Ultra. O clone\n"
    "usa a habilidade da geracao\n"
    "do save carregado.",
    /* 2 - Itens */
    "ITENS SEGURADOS\n"
    "\n"
    "Um Pokemon pode segurar\n"
    "1 item por vez. O item\n"
    "afeta a batalha.\n"
    "\n"
    "Os mais usados:\n"
    "- Leftovers: cura HP\n"
    "  todo turno.\n"
    "- Life Orb: +30% de poder,\n"
    "  perde HP ao atacar.\n"
    "- Choice Band/Scarf/Specs:\n"
    "  +50% num stat, mas voce\n"
    "  so usa um golpe.\n"
    "- Focus Sash: sobrevive\n"
    "  com 1 HP a um golpe fatal.\n"
    "- Rocky Helmet: machuca\n"
    "  quem te ataca com contato.\n"
    "- Air Balloon: imune a\n"
    "  Ground ate levar dano.\n"
    "- Mega Stone: permite a\n"
    "  Mega Evolucao em batalha.\n"
    "\n"
    "A descricao de cada item\n"
    "usado aparece na tela de\n"
    "detalhes da build.",
    /* 3 - TM e HM */
    "TM E HM\n"
    "\n"
    "TM (Technical Machine) e\n"
    "HM (Hidden Machine) ensinam\n"
    "golpes ao Pokemon.\n"
    "\n"
    "TM: pode usar quantas vezes\n"
    "quiser (a partir da Gen 5).\n"
    "Ex: TM26 Earthquake,\n"
    "TM13 Ice Beam, TM06 Toxic.\n"
    "\n"
    "HM: golpes fora de batalha\n"
    "(cortar arvore, voar,\n"
    "surfar). So pode apagar\n"
    "com o Move Deleter.\n"
    "Ex: HM01 Cut, HM02 Fly,\n"
    "HM03 Surf, HM05 Waterfall.\n"
    "\n"
    "Em Sun/Moon NAO ha HM:\n"
    "usa-se o Ride Pager\n"
    "(Charizard, Lapras etc.).\n"
    "\n"
    "A lista completa de TMs\n"
    "esta no topico seguinte\n"
    "desta enciclopedia.",
    /* 4 - Key Items */
    "KEY ITEMS\n"
    "\n"
    "Itens importantes que ficam\n"
    "na bolsa, nao podem ser\n"
    "segurados nem vendidos.\n"
    "\n"
    "- Bicycle: anda mais rapido.\n"
    "- Exp. Share: todo o time\n"
    "  ganha EXP (Gen 6 em diante\n"
    "  ele e key item).\n"
    "- Mega Ring: permite a Mega\n"
    "  Evolucao em batalha.\n"
    "- Super Rod / Good Rod /\n"
    "  Old Rod: pescar Pokemon.\n"
    "- Dowsing Machine: acha\n"
    "  itens escondidos.\n"
    "- Town Map: mapa da regiao.\n"
    "- Vs. Seeker: revanche\n"
    "  contra treinadores.\n"
    "- Holo Caster: mensagens\n"
    "  e ligacoes em Kalos.\n"
    "- Z-Ring (SM/USUM): usa\n"
    "  Z-Moves em batalha.\n"
    "\n"
    "Key items nao entram nas\n"
    "builds: eles nao sao itens\n"
    "segurados.",
    /* 5 - Shiny */
    "O QUE E SHINY?\n"
    "\n"
    "Um Pokemon shiny tem cor\n"
    "diferente e brilha com\n"
    "estrelas ao entrar em\n"
    "batalha.\n"
    "\n"
    "Chance normal: 1 em 4096.\n"
    "Com Shiny Charm: 1 em 1365.\n"
    "Com Masuda Method (criar\n"
    "com Pokemon de outro pais):\n"
    "1 em 683.\n"
    "\n"
    "Shiny NAO e mais forte:\n"
    "so muda a cor. E raridade\n"
    "e colecao.\n"
    "\n"
    "Neste editor, o shiny e\n"
    "decidido pelo PID e pelo\n"
    "TID/SID do treinador.\n"
    "A funcao de trocar o shiny\n"
    "muda o PID do Pokemon.\n"
    "\n"
    "Nas builds, voce escolhe\n"
    "clonar shiny ou normal.",
    /* 6 - Pokerus */
    "O QUE E POKERUS?\n"
    "\n"
    "Pokerus e um virus bom e\n"
    "raro (chance 3 em 65536\n"
    "apos uma batalha).\n"
    "\n"
    "Ele DOBRA os EVs ganhos\n"
    "em batalha. Ou seja: o\n"
    "Pokemon treina 2x mais\n"
    "rapido.\n"
    "\n"
    "Ele passa para os Pokemon\n"
    "do lado no time apos\n"
    "batalhas, e some (fica\n"
    "imune) depois da meia-noite.\n"
    "\n"
    "Um Pokemon curado fica com\n"
    "uma carinha no status e\n"
    "mantem o bonus de EVs.\n"
    "\n"
    "Este editor NAO coloca\n"
    "Pokerus: as builds ja vem\n"
    "com os EVs prontos.",
    /* 7 - Sobre / Creditos */
    "SOBRE / CREDITOS\n"
    "\n"
    "Pokemon Save Editor V2\n"
    "por Darkness Metal.\n"
    "\n"
    "Motor de saves: PKSM-Core\n"
    "(FlagBrew, GPL-3.0).\n"
    "\n"
    "Musica de fundo: Mewmore\n"
    "(remix eletronico de Pokemon,\n"
    "a mesma do PKSM 6.x).\n"
    "\n"
    "Mutar/desmutar: menu principal,\n"
    "item \"Musica\".\n"
    "\n"
    "MP3s proprios em:\n"
    "3ds/PokemonSaveEditor/songs/"
};

/* TM01-TM100 -> ID do golpe (lista Gen 6: X/Y/ORAS). */
static const u16 TM_MOVES[101] = {
    0,
    468,337,473,347,46,92,258,339,474,237,
    241,269,58,59,63,113,182,240,355,219,
    218,76,479,85,87,89,216,91,94,247,
    280,104,115,482,53,188,201,126,317,332,
    259,263,488,156,213,168,490,496,497,315,
    211,411,412,206,503,374,451,507,510,511,
    261,512,373,153,421,371,514,416,397,148,
    444,521,86,360,14,522,244,523,524,157,
    404,525,611,398,138,447,207,214,369,164,
    430,433,528,57,555,267,399,612,605,590
};

/* HM01-HM07 -> ID do golpe. HM06/HM07 so existem em ORAS. */
static const u16 HM_MOVES[8] = { 0, 15, 19, 57, 70, 127, 249, 291 };
