#include "listas.h"
#include "database.h"

/* Natures: Hardy 0, Lonely 1, Brave 2, Adamant 3, Naughty 4,
 * Bold 5, Docile 6, Relaxed 7, Impish 8, Lax 9, Timid 10,
 * Hasty 11, Serious 12, Jolly 13, Naive 14, Modest 15,
 * Mild 16, Quiet 17, Bashful 18, Rash 19, Calm 20,
 * Gentle 21, Sassy 22, Careful 23, Quirky 24.
 * IVs/EVs na ordem: HP, Atk, Def, Spe, SpA, SpD. */

/* ================= LISTA COMPETITIVO (30 builds) ================= */
const BuildPokemon LISTA_COMPETITIVO[] = {
    {197,0,100,20,28,0,211,{492,273,182,215},{31,31,31,31,31,31},{252,0,4,0,0,252},0,0,"Umbreon","Wall especial Dark. Tanca e cura o time com Wish."},
    {248,0,100,3,45,0,197,{444,242,89,228},{31,31,31,31,31,31},{252,252,0,0,0,4},0,0,"Tyranitar","Wallbreaker fisico com Choice Band e Sand Stream."},
    {229,0,100,10,18,1,247,{399,53,417,188},{31,0,31,31,31,31},{4,0,0,252,252,0},0,0,"Houndoom","Atacante especial rapido com Nasty Plot."},
    {553,0,100,13,153,1,264,{89,282,444,276},{31,31,31,31,31,31},{0,252,4,252,0,0},0,0,"Krookodile","Revenge killer com Moxie e Choice Scarf."},
    {658,0,100,10,168,2,247,{56,399,58,369},{31,0,31,31,31,31},{4,0,0,252,252,0},0,0,"Greninja","Atacante especial versatil com Protean."},
    {359,0,100,13,105,1,247,{389,282,583,14},{31,31,31,31,31,31},{0,252,4,252,0,0},0,0,"Absol","Atacante fisico com criticos de Super Luck."},
    {461,0,100,13,46,0,247,{556,282,420,67},{31,31,31,31,31,31},{0,252,4,252,0,0},0,0,"Weavile","Atacante fisico muito rapido, Ice + Dark."},
    {571,0,100,10,149,0,247,{539,411,53,270},{31,0,31,31,31,31},{4,0,0,252,252,0},0,0,"Zoroark","Se disfarca com Illusion e bate especial."},
    {625,0,100,3,128,0,247,{282,442,389,14},{31,31,31,31,31,31},{0,252,4,252,0,0},0,0,"Bisharp","Atacante fisico com Defiant, pune Intimidate."},
    {635,0,100,10,26,0,274,{434,399,126,411},{31,0,31,31,31,31},{4,0,0,252,252,0},0,0,"Hydreigon","Atacante especial com Choice Specs."},
    {717,0,100,10,186,0,247,{399,613,411,389},{31,0,31,31,31,31},{4,0,0,252,252,0},0,0,"Yveltal","Lendario Dark/Flying com Dark Aura."},
    {491,0,100,10,123,0,247,{464,399,411,417},{31,0,31,31,31,31},{4,0,0,252,252,0},0,0,"Darkrai","Dorme o oponente com Dark Void e Nasty Plot."},
    {302,0,100,5,158,2,211,{261,105,269,282},{31,31,31,31,31,31},{252,0,252,0,0,4},0,0,"Sableye","Suporte com Prankster: queima e provoca."},
    {430,0,100,3,153,2,247,{413,389,276,228},{31,31,31,31,31,31},{0,252,4,252,0,0},0,0,"Honchkrow","Atacante fisico com Moxie e Brave Bird."},
    {445,0,100,13,24,2,583,{89,337,444,14},{31,31,31,31,31,31},{0,252,4,252,0,0},0,0,"Garchomp","Atacante fisico com Rocky Helmet."},
    {149,0,100,3,136,2,134,{349,200,89,245},{31,31,31,31,31,31},{0,252,4,252,0,0},0,0,"Dragonite","Dragon Dance com Multiscale e Lum Berry."},
    {94,0,100,10,26,0,247,{247,482,411,164},{31,0,31,31,31,31},{4,0,0,252,252,0},0,0,"Gengar","Atacante especial rapido. Levitate em Gen 6, Cursed Body em Gen 7."},
    {373,0,100,13,153,2,247,{349,200,89,424},{31,31,31,31,31,31},{0,252,4,252,0,0},0,0,"Salamence","Dragon Dance com Moxie."},
    {376,0,100,3,29,0,683,{309,428,89,418},{31,31,31,31,31,31},{252,252,0,0,0,4},0,2,"Metagross","Atacante fisico tank com Assault Vest."},
    {598,0,100,7,160,0,211,{446,73,360,438},{31,31,31,0,31,31},{252,0,88,0,0,168},0,0,"Ferrothorn","Hazard setter com Gyro Ball (0 IV de Spe)."},
    {479,2,100,5,26,0,211,{521,56,261,220},{31,31,31,31,31,31},{252,0,252,0,4,0},0,2,"Rotom-Wash","Wall defensivo Water/Electric (forma Wash)."},
    {663,0,100,3,177,2,221,{413,394,369,355},{31,31,31,31,31,31},{0,252,4,252,0,0},0,0,"Talonflame","Prioridade Flying com Gale Wings."},
    {681,0,100,17,176,0,211,{588,247,533,430},{31,0,31,0,31,31},{252,0,0,0,252,4},0,2,"Aegislash","Troca de forma com Stance Change (0 IV de Spe)."},
    {645,1,100,13,22,0,264,{89,444,369,282},{31,31,31,31,31,31},{0,252,4,252,0,0},0,0,"Landorus-Therian","Atacante fisico com Intimidate (forma Therian)."},
    {485,0,100,10,18,0,584,{463,414,430,446},{31,0,31,31,31,31},{4,0,0,252,252,0},0,0,"Heatran","Wallbreaker Fire/Steel com Air Balloon."},
    {448,0,100,13,154,2,247,{370,245,242,14},{31,31,31,31,31,31},{0,252,4,252,0,0},0,0,"Lucario","Atacante fisico com Justified."},
    {3,0,100,15,34,2,258,{202,188,79,74},{31,0,31,31,31,31},{252,0,0,0,252,4},0,0,"Venusaur","Atacante especial com Chlorophyll."},
    {6,0,100,13,66,0,699,{349,394,337,89},{31,31,31,31,31,31},{0,252,4,252,0,0},0,0,"Charizard","Mega Charizard X com Dragon Dance."},
    {9,0,100,15,67,0,700,{352,399,396,229},{31,0,31,31,31,31},{252,0,0,0,252,4},0,0,"Blastoise","Mega Blastoise com Torrent."},
    {25,0,100,10,9,0,213,{85,521,447,237},{31,0,31,31,31,31},{4,0,0,252,252,0},0,0,"Pikachu","Atacante especial com Light Ball."},
};
const int LISTA_COMPETITIVO_COUNT = 30;

/* ================= LISTA HISTORIA / POS-GAME (30 builds) ================= */
const BuildPokemon LISTA_HISTORIA[] = {
    {3,0,100,15,34,2,258,{202,188,79,73},{31,31,31,31,31,31},{252,0,0,0,252,4},0,0,"Venusaur","Inicial de Kanto: planta e veneno, resistente."},
    {6,0,100,3,66,0,699,{394,337,89,19},{31,31,31,31,31,31},{0,252,4,252,0,0},0,0,"Charizard","Inicial de Kanto: fogo e voador, rapido."},
    {9,0,100,15,67,0,211,{56,58,399,229},{31,31,31,31,31,31},{252,0,0,0,252,4},0,0,"Blastoise","Inicial de Kanto: agua, muito resistente."},
    {154,0,100,5,65,0,211,{202,73,113,115},{31,31,31,31,31,31},{252,0,252,0,0,4},0,0,"Meganium","Inicial de Johto: suporte com cura e telas."},
    {157,0,100,10,66,0,247,{284,53,411,76},{31,0,31,31,31,31},{4,0,0,252,252,0},0,0,"Typhlosion","Inicial de Johto: fogo especial muito forte."},
    {160,0,100,3,67,0,247,{127,8,242,276},{31,31,31,31,31,31},{0,252,4,252,0,0},0,0,"Feraligatr","Inicial de Johto: fisico com mordida e garra."},
    {254,0,100,10,65,0,247,{437,406,411,412},{31,0,31,31,31,31},{4,0,0,252,252,0},0,0,"Sceptile","Inicial de Hoenn: grama rapido e especial."},
    {257,0,100,3,66,0,247,{394,136,413,14},{31,31,31,31,31,31},{0,252,4,252,0,0},0,0,"Blaziken","Inicial de Hoenn: fogo e luta, muito forte."},
    {260,0,100,3,67,0,211,{89,127,8,276},{31,31,31,31,31,31},{252,252,0,0,0,4},0,0,"Swampert","Inicial de Hoenn: agua e terra, sem fraqueza a eletrico."},
    {389,0,100,3,65,0,211,{89,452,444,235},{31,31,31,31,31,31},{252,252,0,0,0,4},0,0,"Torterra","Inicial de Sinnoh: grama e terra, tank fisico."},
    {392,0,100,13,66,0,247,{394,370,444,369},{31,31,31,31,31,31},{0,252,4,252,0,0},0,0,"Infernape","Inicial de Sinnoh: fogo e luta, muito rapido."},
    {395,0,100,15,67,0,211,{56,430,58,447},{31,31,31,31,31,31},{252,0,0,0,252,4},0,0,"Empoleon","Inicial de Sinnoh: agua e aco, resistente."},
    {497,0,100,10,65,0,211,{437,406,202,73},{31,0,31,31,31,31},{4,0,0,252,252,0},0,0,"Serperior","Inicial de Unova: grama especial rapido."},
    {500,0,100,3,66,0,247,{394,276,457,528},{31,31,31,31,31,31},{0,252,4,252,0,0},0,0,"Emboar","Inicial de Unova: fogo e luta, muito forte."},
    {503,0,100,3,67,0,247,{127,224,14,453},{31,31,31,31,31,31},{0,252,4,252,0,0},0,0,"Samurott","Inicial de Unova: agua fisico com espada."},
    {652,0,100,3,65,0,211,{452,359,444,596},{31,31,31,31,31,31},{252,252,0,0,0,4},0,0,"Chesnaught","Inicial de Kalos: grama e luta, tank com espinhos."},
    {655,0,100,10,66,0,247,{94,53,247,347},{31,0,31,31,31,31},{4,0,0,252,252,0},0,0,"Delphox","Inicial de Kalos: fogo e psiquico especial."},
    {658,0,100,10,168,2,247,{56,399,58,369},{31,0,31,31,31,31},{4,0,0,252,252,0},0,0,"Greninja","Inicial de Kalos: agua e Dark com Protean."},
    {25,0,100,10,9,0,213,{85,521,447,231},{31,0,31,31,31,31},{4,0,0,252,252,0},0,0,"Pikachu","O mascote: eletrico rapido com Light Ball."},
    {134,0,100,5,11,0,211,{503,58,273,182},{31,31,31,31,31,31},{252,0,252,0,0,4},0,0,"Vaporeon","Eevolucao agua: muito HP, cura com Wish."},
    {135,0,100,10,10,0,247,{85,247,324,521},{31,0,31,31,31,31},{4,0,0,252,252,0},0,0,"Jolteon","Eevolucao eletrico: o mais rapido das Eevolucoes."},
    {136,0,100,3,18,0,247,{394,276,98,261},{31,31,31,31,31,31},{0,252,4,252,0,0},0,0,"Flareon","Eevolucao fogo: ataque fisico altissimo."},
    {196,0,100,10,28,0,247,{94,247,605,347},{31,0,31,31,31,31},{4,0,0,252,252,0},0,0,"Espeon","Eevolucao psiquico: especial rapido."},
    {197,0,100,20,28,0,211,{492,273,182,215},{31,31,31,31,31,31},{252,0,4,0,0,252},0,0,"Umbreon","Eevolucao Dark: wall especial, o mascote do Darkness."},
    {470,0,100,13,34,0,247,{348,404,14,332},{31,31,31,31,31,31},{0,252,4,252,0,0},0,0,"Leafeon","Eevolucao grama: fisico rapido com Chlorophyll."},
    {471,0,100,15,115,0,247,{58,573,247,411},{31,0,31,31,31,31},{4,0,0,252,252,0},0,0,"Glaceon","Eevolucao gelo: especial com Ice Body."},
    {700,0,100,15,182,2,247,{304,585,247,473},{31,0,31,31,31,31},{4,0,0,252,252,0},0,0,"Sylveon","Eevolucao fada: especial com Pixilate."},
    {448,0,100,13,154,2,247,{370,245,242,14},{31,31,31,31,31,31},{0,252,4,252,0,0},0,0,"Lucario","Aco e luta: rapido e forte, favorito dos fas."},
    {149,0,100,3,136,2,134,{349,200,89,245},{31,31,31,31,31,31},{0,252,4,252,0,0},0,0,"Dragonite","Dragao classico: Dragon Dance com Multiscale."},
    {445,0,100,13,24,2,583,{89,337,444,14},{31,31,31,31,31,31},{0,252,4,252,0,0},0,0,"Garchomp","Dragao e terra: rapido e forte, top do pos-game."},
};
const int LISTA_HISTORIA_COUNT = 30;
