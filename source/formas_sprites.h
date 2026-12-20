/* Mapa forma do Editor -> sprite da forma (GERADO — NAO EDITE
 * A MAO: rode tools/gerar_mapa_formas_sprites.py).
 *
 * FORMAS_SPRITE_IDX[i] e o indice GLOBAL da forma na Pokedex
 * (POKE_FORMAS de pokedex-3ds-edition/source/formas.c), que e o
 * nome do arquivo embutido romfs/sprites/formas/%03d.png
 * (289 arquivos de 297 formas; faltam 284-291, montarias/modos
 * de Koraidon/Miraidon, sem sprite na fonte). As 289 entradas
 * FORMAS_FULL do Editor NAO estao na mesma ordem nem com os
 * mesmos nomes das 297 da Pokedex — este mapa e a traducao,
 * conferida entrada a entrada pelo gerador.
 *
 * -1 = sem sprite proprio da forma (entrada agregada, evolucao
 * nova ou Paradoxo, cuja especie base ja e o sprite certo, ou
 * forma que a Pokedex nao lista): o app mostra o sprite da
 * especie base e avisa "(sprite da especie base)" na tela.
 * Agregadas com representante claro (Castform, Minior,
 * Squawkabilly) apontam para um sprite da forma. */
#pragma once

#include <3ds.h>

#define FORMAS_SPRITE_COUNT 289

static const s16 FORMAS_SPRITE_IDX[FORMAS_SPRITE_COUNT] = {
       1, /*   0 dex    3 "Mega Venusaur"                    -> Venusaur Mega */
       3, /*   1 dex    6 "Mega Charizard X"                 -> Charizard Mega X */
       4, /*   2 dex    6 "Mega Charizard Y"                 -> Charizard Mega Y */
       6, /*   3 dex    9 "Mega Blastoise"                   -> Blastoise Mega */
       8, /*   4 dex   15 "Mega Beedrill"                    -> Beedrill Mega */
       9, /*   5 dex   18 "Mega Pidgeot"                     -> Pidgeot Mega */
      29, /*   6 dex   65 "Mega Alakazam"                    -> Alakazam Mega */
      38, /*   7 dex   80 "Mega Slowbro"                     -> Slowbro Mega */
      44, /*   8 dex   94 "Mega Gengar"                      -> Gengar Mega */
      51, /*   9 dex  115 "Mega Kangaskhan"                  -> Kangaskhan Mega */
      54, /*  10 dex  127 "Mega Pinsir"                      -> Pinsir Mega */
      58, /*  11 dex  130 "Mega Gyarados"                    -> Gyarados Mega */
      61, /*  12 dex  142 "Mega Aerodactyl"                  -> Aerodactyl Mega */
      67, /*  13 dex  150 "Mega Mewtwo X"                    -> Mewtwo Mega X */
      68, /*  14 dex  150 "Mega Mewtwo Y"                    -> Mewtwo Mega Y */
      72, /*  15 dex  181 "Mega Ampharos"                    -> Ampharos Mega */
      75, /*  16 dex  208 "Mega Steelix"                     -> Steelix Mega */
      77, /*  17 dex  212 "Mega Scizor"                      -> Scizor Mega */
      78, /*  18 dex  214 "Mega Heracross"                   -> Heracross Mega */
      82, /*  19 dex  229 "Mega Houndoom"                    -> Houndoom Mega */
      83, /*  20 dex  248 "Mega Tyranitar"                   -> Tyranitar Mega */
      84, /*  21 dex  254 "Mega Sceptile"                    -> Sceptile Mega */
      85, /*  22 dex  257 "Mega Blaziken"                    -> Blaziken Mega */
      86, /*  23 dex  260 "Mega Swampert"                    -> Swampert Mega */
      89, /*  24 dex  282 "Mega Gardevoir"                   -> Gardevoir Mega */
      90, /*  25 dex  302 "Mega Sableye"                     -> Sableye Mega */
      91, /*  26 dex  303 "Mega Mawile"                      -> Mawile Mega */
      92, /*  27 dex  306 "Mega Aggron"                      -> Aggron Mega */
      93, /*  28 dex  308 "Mega Medicham"                    -> Medicham Mega */
      94, /*  29 dex  310 "Mega Manectric"                   -> Manectric Mega */
      95, /*  30 dex  319 "Mega Sharpedo"                    -> Sharpedo Mega */
      96, /*  31 dex  323 "Mega Camerupt"                    -> Camerupt Mega */
      97, /*  32 dex  334 "Mega Altaria"                     -> Altaria Mega */
     101, /*  33 dex  354 "Mega Banette"                     -> Banette Mega */
     103, /*  34 dex  359 "Mega Absol"                       -> Absol Mega */
     105, /*  35 dex  362 "Mega Glalie"                      -> Glalie Mega */
     106, /*  36 dex  373 "Mega Salamence"                   -> Salamence Mega */
     107, /*  37 dex  376 "Mega Metagross"                   -> Metagross Mega */
     108, /*  38 dex  380 "Mega Latias"                      -> Latias Mega */
     109, /*  39 dex  381 "Mega Latios"                      -> Latios Mega */
     112, /*  40 dex  384 "Mega Rayquaza"                    -> Rayquaza Mega */
     119, /*  41 dex  428 "Mega Lopunny"                     -> Lopunny Mega */
     120, /*  42 dex  445 "Mega Garchomp"                    -> Garchomp Mega */
     123, /*  43 dex  448 "Mega Lucario"                     -> Lucario Mega */
     125, /*  44 dex  460 "Mega Abomasnow"                   -> Abomasnow Mega */
     126, /*  45 dex  475 "Mega Gallade"                     -> Gallade Mega */
     142, /*  46 dex  531 "Mega Audino"                      -> Audino Mega */
     198, /*  47 dex  719 "Mega Diancie"                     -> Diancie Mega */
      13, /*  48 dex   26 "Mega Raichu X"                    -> Raichu Mega X */
      14, /*  49 dex   26 "Mega Raichu Y"                    -> Raichu Mega Y */
      18, /*  50 dex   36 "Mega Clefable"                    -> Clefable Mega */
      31, /*  51 dex   71 "Mega Victreebel"                  -> Victreebel Mega */
      52, /*  52 dex  121 "Mega Starmie"                     -> Starmie Mega */
      66, /*  53 dex  149 "Mega Dragonite"                   -> Dragonite Mega */
      69, /*  54 dex  154 "Mega Meganium"                    -> Meganium Mega */
      71, /*  55 dex  160 "Mega Feraligatr"                  -> Feraligatr Mega */
      81, /*  56 dex  227 "Mega Skarmory"                    -> Skarmory Mega */
     102, /*  57 dex  358 "Mega Chimecho"                    -> Chimecho Mega */
     104, /*  58 dex  359 "Mega Absol Z"                     -> Absol Mega Z */
     116, /*  59 dex  398 "Mega Staraptor"                   -> Staraptor Mega */
     121, /*  60 dex  445 "Mega Garchomp Z"                  -> Garchomp Mega Z */
     124, /*  61 dex  448 "Mega Lucario Z"                   -> Lucario Mega Z */
     127, /*  62 dex  478 "Mega Froslass"                    -> Froslass Mega */
     135, /*  63 dex  485 "Mega Heatran"                     -> Heatran Mega */
     137, /*  64 dex  491 "Mega Darkrai"                     -> Darkrai Mega */
     139, /*  65 dex  500 "Mega Emboar"                      -> Emboar Mega */
     141, /*  66 dex  530 "Mega Excadrill"                   -> Excadrill Mega */
     143, /*  67 dex  545 "Mega Scolipede"                   -> Scolipede Mega */
     151, /*  68 dex  560 "Mega Scrafty"                     -> Scrafty Mega */
     156, /*  69 dex  604 "Mega Eelektross"                  -> Eelektross Mega */
     157, /*  70 dex  609 "Mega Chandelure"                  -> Chandelure Mega */
     159, /*  71 dex  623 "Mega Golurk"                      -> Golurk Mega */
     168, /*  72 dex  652 "Mega Chesnaught"                  -> Chesnaught Mega */
     169, /*  73 dex  655 "Mega Delphox"                     -> Delphox Mega */
     172, /*  74 dex  658 "Mega Greninja"                    -> Greninja Mega */
     173, /*  75 dex  668 "Mega Pyroar"                      -> Pyroar Mega */
     175, /*  76 dex  670 "Mega Floette (Eternal)"           -> Floette Mega */
     180, /*  77 dex  687 "Mega Malamar"                     -> Malamar Mega */
     181, /*  78 dex  689 "Mega Barbaracle"                  -> Barbaracle Mega */
     182, /*  79 dex  691 "Mega Dragalge"                    -> Dragalge Mega */
     183, /*  80 dex  701 "Mega Hawlucha"                    -> Hawlucha Mega */
     197, /*  81 dex  718 "Mega Zygarde"                     -> Zygarde Mega */
     201, /*  82 dex  740 "Mega Crabominable"                -> Crabominable Mega */
     209, /*  83 dex  768 "Mega Golisopod"                   -> Golisopod Mega */
     224, /*  84 dex  780 "Mega Drampa"                      -> Drampa Mega */
     230, /*  85 dex  801 "Mega Magearna"                    -> Magearna Mega */
     231, /*  86 dex  807 "Mega Zeraora"                     -> Zeraora Mega */
     251, /*  87 dex  870 "Mega Falinks"                     -> Falinks Mega */
     273, /*  88 dex  952 "Mega Scovillain"                  -> Scovillain Mega */
     275, /*  89 dex  970 "Mega Glimmora"                    -> Glimmora Mega */
     282, /*  90 dex  998 "Mega Baxcalibur"                  -> Baxcalibur Mega */
      10, /*  91 dex   19 "Alolan"                           -> Rattata de Alola */
      11, /*  92 dex   20 "Alolan"                           -> Raticate de Alola */
      15, /*  93 dex   26 "Alolan"                           -> Raichu de Alola */
      16, /*  94 dex   27 "Alolan"                           -> Sandshrew de Alola */
      17, /*  95 dex   28 "Alolan"                           -> Sandslash de Alola */
      19, /*  96 dex   37 "Alolan"                           -> Vulpix de Alola */
      20, /*  97 dex   38 "Alolan"                           -> Ninetales de Alola */
      21, /*  98 dex   50 "Alolan"                           -> Diglett de Alola */
      22, /*  99 dex   51 "Alolan"                           -> Dugtrio de Alola */
      24, /* 100 dex   52 "Alolan"                           -> Meowth de Alola */
      26, /* 101 dex   53 "Alolan"                           -> Persian de Alola */
      32, /* 102 dex   74 "Alolan"                           -> Geodude de Alola */
      33, /* 103 dex   75 "Alolan"                           -> Graveler de Alola */
      34, /* 104 dex   76 "Alolan"                           -> Golem de Alola */
      41, /* 105 dex   88 "Alolan"                           -> Grimer de Alola */
      42, /* 106 dex   89 "Alolan"                           -> Muk de Alola */
      48, /* 107 dex  103 "Alolan"                           -> Exeggutor de Alola */
      49, /* 108 dex  105 "Alolan"                           -> Marowak de Alola */
      25, /* 109 dex   52 "Galarian"                         -> Meowth de Galar */
      35, /* 110 dex   77 "Galarian"                         -> Ponyta de Galar */
      36, /* 111 dex   78 "Galarian"                         -> Rapidash de Galar */
      37, /* 112 dex   79 "Galarian"                         -> Slowpoke de Galar */
      39, /* 113 dex   80 "Galarian"                         -> Slowbro de Galar */
      40, /* 114 dex   83 "Galarian"                         -> Farfetch'd de Galar */
      50, /* 115 dex  110 "Galarian"                         -> Weezing de Galar */
      53, /* 116 dex  122 "Galarian"                         -> Mr. Mime de Galar */
      63, /* 117 dex  144 "Galarian"                         -> Articuno de Galar */
      64, /* 118 dex  145 "Galarian"                         -> Zapdos de Galar */
      65, /* 119 dex  146 "Galarian"                         -> Moltres de Galar */
      74, /* 120 dex  199 "Galarian"                         -> Slowking de Galar */
      80, /* 121 dex  222 "Galarian"                         -> Corsola de Galar */
      87, /* 122 dex  263 "Galarian"                         -> Zigzagoon de Galar */
      88, /* 123 dex  264 "Galarian"                         -> Linoone de Galar */
     147, /* 124 dex  554 "Galarian"                         -> Darumaka de Galar */
     148, /* 125 dex  555 "Galarian"                         -> Darmanitan (Galar Standard) */
     152, /* 126 dex  562 "Galarian"                         -> Yamask de Galar */
     158, /* 127 dex  618 "Galarian"                         -> Stunfisk de Galar */
      27, /* 128 dex   58 "Hisuian"                          -> Growlithe de Hisui */
      28, /* 129 dex   59 "Hisuian"                          -> Arcanine de Hisui */
      46, /* 130 dex  100 "Hisuian"                          -> Voltorb de Hisui */
      47, /* 131 dex  101 "Hisuian"                          -> Electrode de Hisui */
      70, /* 132 dex  157 "Hisuian"                          -> Typhlosion de Hisui */
      76, /* 133 dex  211 "Hisuian"                          -> Qwilfish de Hisui */
      79, /* 134 dex  215 "Hisuian"                          -> Sneasel de Hisui */
     140, /* 135 dex  503 "Hisuian"                          -> Samurott de Hisui */
     144, /* 136 dex  549 "Hisuian"                          -> Lilligant de Hisui */
     154, /* 137 dex  570 "Hisuian"                          -> Zorua de Hisui */
     155, /* 138 dex  571 "Hisuian"                          -> Zoroark de Hisui */
     160, /* 139 dex  628 "Hisuian"                          -> Braviary de Hisui */
     184, /* 140 dex  705 "Hisuian"                          -> Sliggoo de Hisui */
     185, /* 141 dex  706 "Hisuian"                          -> Goodra de Hisui */
     192, /* 142 dex  713 "Hisuian"                          -> Avalugg de Hisui */
     200, /* 143 dex  724 "Hisuian"                          -> Decidueye de Hisui */
      -1, /* 144 dex  899 "Hisuian (evolucao nova de Stantler)" -> base */
      -1, /* 145 dex  900 "Hisuian (evolucao nova de Scyther)" -> base */
      -1, /* 146 dex  901 "Hisuian (evolucao nova de Ursaring)" -> base */
      -1, /* 147 dex  902 "Hisuian (evolucao nova de Basculin)" -> base */
      -1, /* 148 dex  903 "Hisuian (evolucao nova de Sneasel)" -> base */
      -1, /* 149 dex  904 "Hisuian (evolucao nova de Qwilfish)" -> base */
      56, /* 150 dex  128 "Paldean (Combat Breed)"           -> Tauros de Paldea (Combate) */
      57, /* 151 dex  128 "Paldean (Blaze Breed)"            -> Tauros de Paldea (Fogo) */
      55, /* 152 dex  128 "Paldean (Aqua Breed)"             -> Tauros de Paldea (Agua) */
      73, /* 153 dex  194 "Paldean"                          -> Wooper de Paldea */
       0, /* 154 dex    3 "Gigantamax"                       -> Venusaur Gigantamax */
       2, /* 155 dex    6 "Gigantamax"                       -> Charizard Gigantamax */
       5, /* 156 dex    9 "Gigantamax"                       -> Blastoise Gigantamax */
       7, /* 157 dex   12 "Gigantamax"                       -> Butterfree Gigantamax */
      12, /* 158 dex   25 "Gigantamax"                       -> Pikachu Gigantamax */
      23, /* 159 dex   52 "Gigantamax"                       -> Meowth Gigantamax */
      30, /* 160 dex   68 "Gigantamax"                       -> Machamp Gigantamax */
      43, /* 161 dex   94 "Gigantamax"                       -> Gengar Gigantamax */
      45, /* 162 dex   99 "Gigantamax"                       -> Kingler Gigantamax */
      59, /* 163 dex  131 "Gigantamax"                       -> Lapras Gigantamax */
      60, /* 164 dex  133 "Gigantamax"                       -> Eevee Gigantamax */
      62, /* 165 dex  143 "Gigantamax"                       -> Snorlax Gigantamax */
     153, /* 166 dex  569 "Gigantamax"                       -> Garbodor Gigantamax */
     233, /* 167 dex  812 "Gigantamax"                       -> Rillaboom Gigantamax */
     234, /* 168 dex  815 "Gigantamax"                       -> Cinderace Gigantamax */
     235, /* 169 dex  818 "Gigantamax"                       -> Inteleon Gigantamax */
     236, /* 170 dex  823 "Gigantamax"                       -> Corviknight Gigantamax */
     237, /* 171 dex  826 "Gigantamax"                       -> Orbeetle Gigantamax */
     238, /* 172 dex  834 "Gigantamax"                       -> Drednaw Gigantamax */
     239, /* 173 dex  839 "Gigantamax"                       -> Coalossal Gigantamax */
     240, /* 174 dex  841 "Gigantamax"                       -> Flapple Gigantamax */
     241, /* 175 dex  842 "Gigantamax"                       -> Appletun Gigantamax */
     242, /* 176 dex  844 "Gigantamax"                       -> Sandaconda Gigantamax */
     246, /* 177 dex  849 "Gigantamax"                       -> Toxtricity Gigantamax */
     248, /* 178 dex  851 "Gigantamax"                       -> Centiskorch Gigantamax */
     250, /* 179 dex  861 "Gigantamax"                       -> Grimmsnarl Gigantamax */
     249, /* 180 dex  858 "Gigantamax"                       -> Hatterene Gigantamax */
     255, /* 181 dex  879 "Gigantamax"                       -> Copperajah Gigantamax */
     256, /* 182 dex  884 "Gigantamax"                       -> Duraludon Gigantamax */
      -1, /* 183 dex  869 "Gigantamax"                       -> base */
     261, /* 184 dex  892 "Gigantamax (Single Strike)"       -> Urshifu Gigantamax */
     262, /* 185 dex  892 "Gigantamax (Rapid Strike)"        -> Urshifu Gigantamax */
     232, /* 186 dex  809 "Gigantamax"                       -> Melmetal Gigantamax */
      -1, /* 187 dex  984 "Paradoxo (Passado)"               -> base */
      -1, /* 188 dex  985 "Paradoxo (Passado)"               -> base */
      -1, /* 189 dex  986 "Paradoxo (Passado)"               -> base */
      -1, /* 190 dex  987 "Paradoxo (Passado)"               -> base */
      -1, /* 191 dex  988 "Paradoxo (Passado)"               -> base */
      -1, /* 192 dex  989 "Paradoxo (Passado)"               -> base */
      -1, /* 193 dex 1005 "Paradoxo (Passado)"               -> base */
      -1, /* 194 dex 1020 "Paradoxo (Passado)"               -> base */
      -1, /* 195 dex 1021 "Paradoxo (Passado)"               -> base */
      -1, /* 196 dex  990 "Paradoxo (Futuro)"                -> base */
      -1, /* 197 dex  991 "Paradoxo (Futuro)"                -> base */
      -1, /* 198 dex  992 "Paradoxo (Futuro)"                -> base */
      -1, /* 199 dex  993 "Paradoxo (Futuro)"                -> base */
      -1, /* 200 dex  994 "Paradoxo (Futuro)"                -> base */
      -1, /* 201 dex  995 "Paradoxo (Futuro)"                -> base */
      -1, /* 202 dex 1006 "Paradoxo (Futuro)"                -> base */
      -1, /* 203 dex 1022 "Paradoxo (Futuro)"                -> base */
      -1, /* 204 dex 1023 "Paradoxo (Futuro)"                -> base */
     128, /* 205 dex  479 "Heat Rotom"                       -> Rotom (Forma Calor) */
     131, /* 206 dex  479 "Wash Rotom"                       -> Rotom (Forma Lavagem) */
     130, /* 207 dex  479 "Frost Rotom"                      -> Rotom (Forma Gelo) */
     132, /* 208 dex  479 "Fan Rotom"                        -> Rotom (Forma Ventilador) */
     129, /* 209 dex  479 "Mow Rotom"                        -> Rotom (Forma Corte) */
     113, /* 210 dex  386 "Attack Forme"                     -> Deoxys (Forma Ataque) */
     114, /* 211 dex  386 "Defense Forme"                    -> Deoxys (Forma Defesa) */
     115, /* 212 dex  386 "Speed Forme"                      -> Deoxys (Forma Velocidade) */
     117, /* 213 dex  413 "Sandy Cloak"                      -> Wormadam (Capa Areia) */
     118, /* 214 dex  413 "Trash Cloak"                      -> Wormadam (Capa Lixo) */
     138, /* 215 dex  492 "Sky Forme"                        -> Shaymin (Forma Ceu) */
     136, /* 216 dex  487 "Origin Forme"                     -> Giratina (Forma Origem) */
     149, /* 217 dex  555 "Zen Mode"                         -> Darmanitan (Modo Zen) */
     161, /* 218 dex  641 "Therian Forme"                    -> Tornadus (Forma Therian) */
     162, /* 219 dex  642 "Therian Forme"                    -> Thundurus (Forma Therian) */
     165, /* 220 dex  646 "Black Kyurem"                     -> Kyurem Negro */
     164, /* 221 dex  646 "White Kyurem"                     -> Kyurem Branco */
     167, /* 222 dex  648 "Pirouette Forme"                  -> Meloetta (Forma Pirueta) */
     166, /* 223 dex  647 "Resolute Forme"                   -> Keldeo (Forma Resoluta) */
     179, /* 224 dex  681 "Blade Forme"                      -> Aegislash (Forma Lamina) */
     187, /* 225 dex  710 "Small Size"                       -> Pumpkaboo (Small) */
     186, /* 226 dex  710 "Large Size"                       -> Pumpkaboo (Large) */
     188, /* 227 dex  710 "Super Size"                       -> Pumpkaboo (Super) */
     190, /* 228 dex  711 "Small Size"                       -> Gourgeist (Small) */
     189, /* 229 dex  711 "Large Size"                       -> Gourgeist (Large) */
     191, /* 230 dex  711 "Super Size"                       -> Gourgeist (Super) */
     199, /* 231 dex  720 "Unbound"                          -> Hoopa Desvinculado */
     208, /* 232 dex  746 "School Forme"                     -> Wishiwashi (Forma Cardume) */
     207, /* 233 dex  745 "Midnight Forme"                   -> Lycanroc (Forma Noturna) */
     206, /* 234 dex  745 "Dusk Forme"                       -> Lycanroc (Forma Crepuscular) */
     220, /* 235 dex  774 "Nucleo (7 cores)"                 -> Minior (Red) */
     223, /* 236 dex  778 "Busted Forme"                     -> Mimikyu (Forma Danificada) */
     226, /* 237 dex  800 "Dusk Mane"                        -> Necrozma (Forma Crepuscular) */
     225, /* 238 dex  800 "Dawn Wings"                       -> Necrozma (Dawn) */
     227, /* 239 dex  800 "Ultra Necrozma"                   -> Necrozma Ultra */
     194, /* 240 dex  718 "10% Forme"                        -> Zygarde (10) */
     196, /* 241 dex  718 "Complete Forme"                   -> Zygarde (Complete) */
     171, /* 242 dex  658 "Ash-Greninja"                     -> Greninja Ash */
     205, /* 243 dex  744 "Own Tempo"                        -> Rockruff (Ritmo Proprio) */
     245, /* 244 dex  849 "Low Key Forme"                    -> Toxtricity (Forma Grave) */
     244, /* 245 dex  845 "Gulping Forme"                    -> Cramorant (Forma Engolindo) */
     243, /* 246 dex  845 "Gorging Forme"                    -> Cramorant (Forma Devorando) */
     254, /* 247 dex  877 "Hangry Mode"                      -> Morpeko (Forma Faminta) */
     260, /* 248 dex  892 "Rapid Strike Style"               -> Urshifu (Golpe Rapido) */
      -1, /* 249 dex  893 "Dada Forme"                       -> base */
     267, /* 250 dex  905 "Therian Forme"                    -> Enamorus (Forma Therian) */
     257, /* 251 dex  888 "Crowned Sword"                    -> Zacian (Forma Coroada) */
     258, /* 252 dex  889 "Crowned Shield"                   -> Zamazenta (Forma Coroada) */
     259, /* 253 dex  890 "Eternamax"                        -> Eternatus (Forma Eternamax) */
     264, /* 254 dex  898 "Ice Rider"                        -> Calyrex (Jinete do Gelo) */
     263, /* 255 dex  898 "Shadow Rider"                     -> Calyrex (Jinete Sombrio) */
     294, /* 256 dex 1017 "Wellspring Mask"                  -> Ogerpon (Mascara do Poco) */
     292, /* 257 dex 1017 "Hearthflame Mask"                 -> Ogerpon (Mascara do Chama) */
     293, /* 258 dex 1017 "Cornerstone Mask"                 -> Ogerpon (Mascara do Pedra) */
     296, /* 259 dex 1024 "Terastal Forme"                   -> Terapagos (Forma Terastal) */
     295, /* 260 dex 1024 "Stellar Forme"                    -> Terapagos (Forma Estelar) */
     265, /* 261 dex  901 "Bloodmoon Forme"                  -> Ursaluna (Lua de Sangue) */
      -1, /* 262 dex   25 "Bones (8 regioes)"                -> base */
      -1, /* 263 dex  201 "Letras (A-Z; !; ?)"               -> base */
      -1, /* 264 dex  666 "Padroes (20)"                     -> base */
      -1, /* 265 dex  676 "Cortes (9)"                       -> base */
      -1, /* 266 dex  493 "Plates (18 tipos)"                -> base */
      -1, /* 267 dex  773 "Memorias (18 tipos)"              -> base */
      -1, /* 268 dex  649 "Drives (4)"                       -> base */
     100, /* 269 dex  351 "Sunny/Rainy/Snowy"                -> Castform (Forma Sol) */
      -1, /* 270 dex  421 "Sunshine Forme"                   -> base */
      -1, /* 271 dex  422 "East/West Sea"                    -> base */
      -1, /* 272 dex  423 "East/West Sea"                    -> base */
     145, /* 273 dex  550 "Blue-Striped"                     -> Basculin (Listra Azul) */
     146, /* 274 dex  550 "White-Striped"                    -> Basculin (Listra Branca) */
     266, /* 275 dex  902 "Female"                           -> Basculegion (Femea) */
     253, /* 276 dex  876 "Female"                           -> Indeedee (Femea) */
     269, /* 277 dex  925 "Family of Three"                  -> Maushold (Familia de Tres) */
     270, /* 278 dex  931 "Plumagens (4)"                    -> Squawkabilly (Plumagem Amarela) */
     274, /* 279 dex  964 "Hero Forme"                       -> Palafin (Forma Heroi) */
     276, /* 280 dex  978 "Droopy Forme"                     -> Tatsugiri (Caida) */
     279, /* 281 dex  978 "Stretchy Forme"                   -> Tatsugiri (Elastica) */
     281, /* 282 dex  982 "Three-Segment Forme"              -> Dudunsparce (Tres Segmentos) */
     283, /* 283 dex  999 "Roaming Forme"                    -> Gimmighoul (Forma Errante) */
     268, /* 284 dex  916 "Female"                           -> Oinkologne (Femea) */
     252, /* 285 dex  875 "Noice Face"                       -> Eiscue (Forma Sem Gelo) */
      -1, /* 286 dex  869 "Sabores/coberturas (63)"          -> base */
      -1, /* 287 dex  854 "Antique Forme"                    -> base */
      -1, /* 288 dex  855 "Antique Forme"                    -> base */
};
