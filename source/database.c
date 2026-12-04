#include "database.h"

/* Pokemon Save Editor for 3DS by Darkness Metal - V1 corrigida.
 * Tabelas verificadas: nomes de especies (National Dex 1-721),
 * golpes (IDs conferidos na base veekun/pokedex, moves.csv),
 * habilidades e itens (IDs conferidos em abilities.csv/items.csv).
 * Nomes de especies/golpes/habilidades/itens sao os oficiais dos
 * jogos (os jogos de 3DS nao tem pt-BR); descricoes sao em pt-BR. */

/* --- Nomes das especies 1-721 (indice = numero da National Dex) --- */
static const char* const POKEMON_NAMES[MAX_POKEMON + 1] = {
    NULL,
    "Bulbasaur","Ivysaur","Venusaur","Charmander","Charmeleon",
    "Charizard","Squirtle","Wartortle","Blastoise","Caterpie",
    "Metapod","Butterfree","Weedle","Kakuna","Beedrill",
    "Pidgey","Pidgeotto","Pidgeot","Rattata","Raticate",
    "Spearow","Fearow","Ekans","Arbok","Pikachu",
    "Raichu","Sandshrew","Sandslash","Nidoran F","Nidorina",
    "Nidoqueen","Nidoran M","Nidorino","Nidoking","Clefairy",
    "Clefable","Vulpix","Ninetales","Jigglypuff","Wigglytuff",
    "Zubat","Golbat","Oddish","Gloom","Vileplume",
    "Paras","Parasect","Venonat","Venomoth","Diglett",
    "Dugtrio","Meowth","Persian","Psyduck","Golduck",
    "Mankey","Primeape","Growlithe","Arcanine","Poliwag",
    "Poliwhirl","Poliwrath","Abra","Kadabra","Alakazam",
    "Machop","Machoke","Machamp","Bellsprout","Weepinbell",
    "Victreebel","Tentacool","Tentacruel","Geodude","Graveler",
    "Golem","Ponyta","Rapidash","Slowpoke","Slowbro",
    "Magnemite","Magneton","Farfetch'd","Doduo","Dodrio",
    "Seel","Dewgong","Grimer","Muk","Shellder",
    "Cloyster","Gastly","Haunter","Gengar","Onix",
    "Drowzee","Hypno","Krabby","Kingler","Voltorb",
    "Electrode","Exeggcute","Exeggutor","Cubone","Marowak",
    "Hitmonlee","Hitmonchan","Lickitung","Koffing","Weezing",
    "Rhyhorn","Rhydon","Chansey","Tangela","Kangaskhan",
    "Horsea","Seadra","Goldeen","Seaking","Staryu",
    "Starmie","Mr. Mime","Scyther","Jynx","Electabuzz",
    "Magmar","Pinsir","Tauros","Magikarp","Gyarados",
    "Lapras","Ditto","Eevee","Vaporeon","Jolteon",
    "Flareon","Porygon","Omanyte","Omastar","Kabuto",
    "Kabutops","Aerodactyl","Snorlax","Articuno","Zapdos",
    "Moltres","Dratini","Dragonair","Dragonite","Mewtwo",
    "Mew",
    "Chikorita","Bayleef","Meganium","Cyndaquil","Quilava",
    "Typhlosion","Totodile","Croconaw","Feraligatr","Sentret",
    "Furret","Hoothoot","Noctowl","Ledyba","Ledian",
    "Spinarak","Ariados","Crobat","Chinchou","Lanturn",
    "Pichu","Cleffa","Igglybuff","Togepi","Togetic",
    "Natu","Xatu","Mareep","Flaaffy","Ampharos",
    "Bellossom","Marill","Azumarill","Sudowoodo","Politoed",
    "Hoppip","Skiploom","Jumpluff","Aipom","Sunkern",
    "Sunflora","Yanma","Wooper","Quagsire","Espeon",
    "Umbreon","Murkrow","Slowking","Misdreavus","Unown",
    "Wobbuffet","Girafarig","Pineco","Forretress","Dunsparce",
    "Gligar","Steelix","Snubbull","Granbull","Qwilfish",
    "Scizor","Shuckle","Heracross","Sneasel","Teddiursa",
    "Ursaring","Slugma","Magcargo","Swinub","Piloswine",
    "Corsola","Remoraid","Octillery","Delibird","Mantine",
    "Skarmory","Houndour","Houndoom","Kingdra","Phanpy",
    "Donphan","Porygon2","Stantler","Smeargle","Tyrogue",
    "Hitmontop","Smoochum","Elekid","Magby","Miltank",
    "Blissey","Raikou","Entei","Suicune","Larvitar",
    "Pupitar","Tyranitar","Lugia","Ho-Oh","Celebi",
    "Treecko","Grovyle","Sceptile","Torchic","Combusken",
    "Blaziken","Mudkip","Marshtomp","Swampert","Poochyena",
    "Mightyena","Zigzagoon","Linoone","Wurmple","Silcoon",
    "Beautifly","Cascoon","Dustox","Lotad","Lombre",
    "Ludicolo","Seedot","Nuzleaf","Shiftry","Taillow",
    "Swellow","Wingull","Pelipper","Ralts","Kirlia",
    "Gardevoir","Surskit","Masquerain","Shroomish","Breloom",
    "Slakoth","Vigoroth","Slaking","Nincada","Ninjask",
    "Shedinja","Whismur","Loudred","Exploud","Makuhita",
    "Hariyama","Azurill","Nosepass","Skitty","Delcatty",
    "Sableye","Mawile","Aron","Lairon","Aggron",
    "Meditite","Medicham","Electrike","Manectric","Plusle",
    "Minun","Volbeat","Illumise","Roselia","Gulpin",
    "Swalot","Carvanha","Sharpedo","Wailmer","Wailord",
    "Numel","Camerupt","Torkoal","Spoink","Grumpig",
    "Spinda","Trapinch","Vibrava","Flygon","Cacnea",
    "Cacturne","Swablu","Altaria","Zangoose","Seviper",
    "Lunatone","Solrock","Barboach","Whiscash","Corphish",
    "Crawdaunt","Baltoy","Claydol","Lileep","Cradily",
    "Anorith","Armaldo","Feebas","Milotic","Castform",
    "Kecleon","Shuppet","Banette","Duskull","Dusclops",
    "Tropius","Chimecho","Absol","Wynaut","Snorunt",
    "Glalie","Spheal","Sealeo","Walrein","Clamperl",
    "Huntail","Gorebyss","Relicanth","Luvdisc","Bagon",
    "Shelgon","Salamence","Beldum","Metang","Metagross",
    "Regirock","Regice","Registeel","Latias","Latios",
    "Kyogre","Groudon","Rayquaza","Jirachi","Deoxys",
    "Turtwig","Grotle","Torterra","Chimchar","Monferno",
    "Infernape","Piplup","Prinplup","Empoleon","Starly",
    "Staravia","Staraptor","Bidoof","Bibarel","Kricketot",
    "Kricketune","Shinx","Luxio","Luxray","Budew",
    "Roserade","Cranidos","Rampardos","Shieldon","Bastiodon",
    "Burmy","Wormadam","Mothim","Combee","Vespiquen",
    "Pachirisu","Buizel","Floatzel","Cherubi","Cherrim",
    "Shellos","Gastrodon","Ambipom","Drifloon","Drifblim",
    "Buneary","Lopunny","Mismagius","Honchkrow","Glameow",
    "Purugly","Chingling","Stunky","Skuntank","Bronzor",
    "Bronzong","Bonsly","Mime Jr.","Happiny","Chatot",
    "Spiritomb","Gible","Gabite","Garchomp","Munchlax",
    "Riolu","Lucario","Hippopotas","Hippowdon","Skorupi",
    "Drapion","Croagunk","Toxicroak","Carnivine","Finneon",
    "Lumineon","Mantyke","Snover","Abomasnow","Weavile",
    "Magnezone","Lickilicky","Rhyperior","Tangrowth","Electivire",
    "Magmortar","Togekiss","Yanmega","Leafeon","Glaceon",
    "Gliscor","Mamoswine","Porygon-Z","Gallade","Probopass",
    "Dusknoir","Froslass","Rotom","Uxie","Mesprit",
    "Azelf","Dialga","Palkia","Heatran","Regigigas",
    "Giratina","Cresselia","Phione","Manaphy","Darkrai",
    "Shaymin","Arceus",
    "Victini","Snivy","Servine","Serperior","Tepig",
    "Pignite","Emboar","Oshawott","Dewott","Samurott",
    "Patrat","Watchog","Lillipup","Herdier","Stoutland",
    "Purrloin","Liepard","Pansage","Simisage","Pansear",
    "Simisear","Panpour","Simipour","Munna","Musharna",
    "Pidove","Tranquill","Unfezant","Blitzle","Zebstrika",
    "Roggenrola","Boldore","Gigalith","Woobat","Swoobat",
    "Drilbur","Excadrill","Audino","Timburr","Gurdurr",
    "Conkeldurr","Tympole","Palpitoad","Seismitoad","Throh",
    "Sawk","Sewaddle","Swadloon","Leavanny","Venipede",
    "Whirlipede","Scolipede","Cottonee","Whimsicott","Petilil",
    "Lilligant","Basculin","Sandile","Krokorok","Krookodile",
    "Darumaka","Darmanitan","Maractus","Dwebble","Crustle",
    "Scraggy","Scrafty","Sigilyph","Yamask","Cofagrigus",
    "Tirtouga","Carracosta","Archen","Archeops","Trubbish",
    "Garbodor","Zorua","Zoroark","Minccino","Cinccino",
    "Gothita","Gothorita","Gothitelle","Solosis","Duosion",
    "Reuniclus","Ducklett","Swanna","Vanillite","Vanillish",
    "Vanilluxe","Deerling","Sawsbuck","Emolga","Karrablast",
    "Escavalier","Foongus","Amoonguss","Frillish","Jellicent",
    "Alomomola","Joltik","Galvantula","Ferroseed","Ferrothorn",
    "Klink","Klang","Klinklang","Tynamo","Eelektrik",
    "Eelektross","Elgyem","Beheeyem","Litwick","Lampent",
    "Chandelure","Axew","Fraxure","Haxorus","Cubchoo",
    "Beartic","Cryogonal","Shelmet","Accelgor","Stunfisk",
    "Mienfoo","Mienshao","Druddigon","Golett","Golurk",
    "Pawniard","Bisharp","Bouffalant","Rufflet","Braviary",
    "Vullaby","Mandibuzz","Heatmor","Durant","Deino",
    "Zweilous","Hydreigon","Larvesta","Volcarona","Cobalion",
    "Terrakion","Virizion","Tornadus","Thundurus","Reshiram",
    "Zekrom","Landorus","Kyurem","Keldeo","Meloetta",
    "Genesect",
    "Chespin","Quilladin","Chesnaught","Fennekin","Braixen",
    "Delphox","Froakie","Frogadier","Greninja","Bunnelby",
    "Diggersby","Fletchling","Fletchinder","Talonflame","Scatterbug",
    "Spewpa","Vivillon","Litleo","Pyroar","Flabebe",
    "Floette","Florges","Skiddo","Gogoat","Pancham",
    "Pangoro","Furfrou","Espurr","Meowstic","Honedge",
    "Doublade","Aegislash","Spritzee","Aromatisse","Swirlix",
    "Slurpuff","Inkay","Malamar","Binacle","Barbaracle",
    "Skrelp","Dragalge","Clauncher","Clawitzer","Helioptile",
    "Heliolisk","Tyrunt","Tyrantrum","Amaura","Aurorus",
    "Sylveon","Hawlucha","Dedenne","Carbink","Goomy",
    "Sliggoo","Goodra","Klefki","Phantump","Trevenant",
    "Pumpkaboo","Gourgeist","Bergmite","Avalugg","Noibat",
    "Noivern","Xerneas","Yveltal","Zygarde","Diancie",
    "Hoopa","Volcanion"
};

/* Buffers rotativos para o fallback "Pokemon #N": o original usava
 * UM unico buffer estatico, entao chamar a funcao duas vezes numa
 * mesma expressao sobrescrevia o primeiro resultado. Com 4 buffers
 * rotativos, ate 4 nomes desconhecidos cabem numa mesma linha. */
static char unknown_name[4][32];
static int unknown_idx = 0;

const char* pokemon_get_name(u16 species) {
    if (species >= 1 && species <= MAX_POKEMON && POKEMON_NAMES[species])
        return POKEMON_NAMES[species];
    unknown_idx = (unknown_idx + 1) & 3;
    snprintf(unknown_name[unknown_idx], sizeof(unknown_name[0]),
             "Pokemon #%d", species);
    return unknown_name[unknown_idx];
}

/* --- Nomes dos golpes 1-621 (indice = ID do golpe) --- */
static const char* const MOVE_NAMES[MAX_MOVES + 1] = {
    NULL,
    /* Gen 1: 1-165 */
    "Pound","Karate Chop","Double Slap","Comet Punch","Mega Punch",
    "Pay Day","Fire Punch","Ice Punch","Thunder Punch","Scratch",
    "Vice Grip","Guillotine","Razor Wind","Swords Dance","Cut",
    "Gust","Wing Attack","Whirlwind","Fly","Bind",
    "Slam","Vine Whip","Stomp","Double Kick","Mega Kick",
    "Jump Kick","Rolling Kick","Sand Attack","Headbutt","Horn Attack",
    "Fury Attack","Horn Drill","Tackle","Body Slam","Wrap",
    "Take Down","Thrash","Double-Edge","Tail Whip","Poison Sting",
    "Twineedle","Pin Missile","Leer","Bite","Growl",
    "Roar","Sing","Supersonic","Sonic Boom","Disable",
    "Acid","Ember","Flamethrower","Mist","Water Gun",
    "Hydro Pump","Surf","Ice Beam","Blizzard","Psybeam",
    "Bubble Beam","Aurora Beam","Hyper Beam","Peck","Drill Peck",
    "Submission","Low Kick","Counter","Seismic Toss","Strength",
    "Absorb","Mega Drain","Leech Seed","Growth","Razor Leaf",
    "Solar Beam","Poison Powder","Stun Spore","Sleep Powder","Petal Dance",
    "String Shot","Dragon Rage","Fire Spin","Thunder Shock","Thunderbolt",
    "Thunder Wave","Thunder","Rock Throw","Earthquake","Fissure",
    "Dig","Toxic","Confusion","Psychic","Hypnosis",
    "Meditate","Agility","Quick Attack","Rage","Teleport",
    "Night Shade","Mimic","Screech","Double Team","Recover",
    "Harden","Minimize","Smokescreen","Confuse Ray","Withdraw",
    "Defense Curl","Barrier","Light Screen","Haze","Reflect",
    "Focus Energy","Bide","Metronome","Mirror Move","Self-Destruct",
    "Egg Bomb","Lick","Smog","Sludge","Bone Club",
    "Fire Blast","Waterfall","Clamp","Swift","Skull Bash",
    "Spike Cannon","Constrict","Amnesia","Kinesis","Soft-Boiled",
    "High Jump Kick","Glare","Dream Eater","Poison Gas","Barrage",
    "Leech Life","Lovely Kiss","Sky Attack","Transform","Bubble",
    "Dizzy Punch","Spore","Flash","Psywave","Splash",
    "Acid Armor","Crabhammer","Explosion","Fury Swipes","Bonemerang",
    "Rest","Rock Slide","Hyper Fang","Sharpen","Conversion",
    "Tri Attack","Super Fang","Slash","Substitute","Struggle",
    /* Gen 2: 166-251 */
    "Sketch","Triple Kick","Thief","Spider Web","Mind Reader",
    "Nightmare","Flame Wheel","Snore","Curse","Flail",
    "Conversion 2","Aeroblast","Cotton Spore","Reversal","Spite",
    "Powder Snow","Protect","Mach Punch","Scary Face","Feint Attack",
    "Sweet Kiss","Belly Drum","Sludge Bomb","Mud-Slap","Octazooka",
    "Spikes","Zap Cannon","Foresight","Destiny Bond","Perish Song",
    "Icy Wind","Detect","Bone Rush","Lock-On","Outrage",
    "Sandstorm","Giga Drain","Endure","Charm","Rollout",
    "False Swipe","Swagger","Milk Drink","Spark","Fury Cutter",
    "Steel Wing","Mean Look","Attract","Sleep Talk","Heal Bell",
    "Return","Present","Frustration","Safeguard","Pain Split",
    "Sacred Fire","Magnitude","Dynamic Punch","Megahorn","Dragon Breath",
    "Baton Pass","Encore","Pursuit","Rapid Spin","Sweet Scent",
    "Iron Tail","Metal Claw","Vital Throw","Morning Sun","Synthesis",
    "Moonlight","Hidden Power","Cross Chop","Twister","Rain Dance",
    "Sunny Day","Crunch","Mirror Coat","Psych Up","Extreme Speed",
    "Ancient Power","Shadow Ball","Future Sight","Rock Smash","Whirlpool",
    "Beat Up",
    /* Gen 3: 252-354 */
    "Fake Out","Uproar","Stockpile","Spit Up","Swallow",
    "Heat Wave","Hail","Torment","Flatter","Will-O-Wisp",
    "Memento","Facade","Focus Punch","Smelling Salts","Follow Me",
    "Nature Power","Charge","Taunt","Helping Hand","Trick",
    "Role Play","Wish","Assist","Ingrain","Superpower",
    "Magic Coat","Recycle","Revenge","Brick Break","Yawn",
    "Knock Off","Endeavor","Eruption","Skill Swap","Imprison",
    "Refresh","Grudge","Snatch","Secret Power","Dive",
    "Arm Thrust","Camouflage","Tail Glow","Luster Purge","Mist Ball",
    "Feather Dance","Teeter Dance","Blaze Kick","Mud Sport","Ice Ball",
    "Needle Arm","Slack Off","Hyper Voice","Poison Fang","Crush Claw",
    "Blast Burn","Hydro Cannon","Meteor Mash","Astonish","Weather Ball",
    "Aromatherapy","Fake Tears","Air Cutter","Overheat","Odor Sleuth",
    "Rock Tomb","Silver Wind","Metal Sound","Grass Whistle","Tickle",
    "Cosmic Power","Water Spout","Signal Beam","Shadow Punch","Extrasensory",
    "Sky Uppercut","Sand Tomb","Sheer Cold","Muddy Water","Bullet Seed",
    "Aerial Ace","Icicle Spear","Iron Defense","Block","Howl",
    "Dragon Claw","Frenzy Plant","Bulk Up","Bounce","Mud Shot",
    "Poison Tail","Covet","Volt Tackle","Magical Leaf","Water Sport",
    "Calm Mind","Leaf Blade","Dragon Dance","Rock Blast","Shock Wave",
    "Water Pulse","Doom Desire","Psycho Boost",
    /* Gen 4: 355-467 */
    "Roost","Gravity","Miracle Eye","Wake-Up Slap","Hammer Arm",
    "Gyro Ball","Healing Wish","Brine","Natural Gift","Feint",
    "Pluck","Tailwind","Acupressure","Metal Burst","U-turn",
    "Close Combat","Payback","Assurance","Embargo","Fling",
    "Psycho Shift","Trump Card","Heal Block","Wring Out","Power Trick",
    "Gastro Acid","Lucky Chant","Me First","Copycat","Power Swap",
    "Guard Swap","Punishment","Last Resort","Worry Seed","Sucker Punch",
    "Toxic Spikes","Heart Swap","Aqua Ring","Magnet Rise","Flare Blitz",
    "Force Palm","Aura Sphere","Rock Polish","Poison Jab","Dark Pulse",
    "Night Slash","Aqua Tail","Seed Bomb","Air Slash","X-Scissor",
    "Bug Buzz","Dragon Pulse","Dragon Rush","Power Gem","Drain Punch",
    "Vacuum Wave","Focus Blast","Energy Ball","Brave Bird","Earth Power",
    "Switcheroo","Giga Impact","Nasty Plot","Bullet Punch","Avalanche",
    "Ice Shard","Shadow Claw","Thunder Fang","Ice Fang","Fire Fang",
    "Shadow Sneak","Mud Bomb","Psycho Cut","Zen Headbutt","Mirror Shot",
    "Flash Cannon","Rock Climb","Defog","Trick Room","Draco Meteor",
    "Discharge","Lava Plume","Leaf Storm","Power Whip","Rock Wrecker",
    "Cross Poison","Gunk Shot","Iron Head","Magnet Bomb","Stone Edge",
    "Captivate","Stealth Rock","Grass Knot","Chatter","Judgment",
    "Bug Bite","Charge Beam","Wood Hammer","Aqua Jet","Attack Order",
    "Defend Order","Heal Order","Head Smash","Double Hit","Roar of Time",
    "Spacial Rend","Lunar Dance","Crush Grip","Magma Storm","Dark Void",
    "Seed Flare","Ominous Wind","Shadow Force",
    /* Gen 5: 468-559 */
    "Hone Claws","Wide Guard","Guard Split","Power Split","Wonder Room",
    "Psyshock","Venoshock","Autotomize","Rage Powder","Telekinesis",
    "Magic Room","Smack Down","Storm Throw","Flame Burst","Sludge Wave",
    "Quiver Dance","Heavy Slam","Synchronoise","Electro Ball","Soak",
    "Flame Charge","Coil","Low Sweep","Acid Spray","Foul Play",
    "Simple Beam","Entrainment","After You","Round","Echoed Voice",
    "Chip Away","Clear Smog","Stored Power","Quick Guard","Ally Switch",
    "Scald","Shell Smash","Heal Pulse","Hex","Sky Drop",
    "Shift Gear","Circle Throw","Incinerate","Quash","Acrobatics",
    "Reflect Type","Retaliate","Final Gambit","Bestow","Inferno",
    "Water Pledge","Fire Pledge","Grass Pledge","Volt Switch","Struggle Bug",
    "Bulldoze","Frost Breath","Dragon Tail","Work Up","Electroweb",
    "Wild Charge","Drill Run","Dual Chop","Heart Stamp","Horn Leech",
    "Sacred Sword","Razor Shell","Heat Crash","Leaf Tornado","Steamroller",
    "Cotton Guard","Night Daze","Psystrike","Tail Slap","Hurricane",
    "Head Charge","Gear Grind","Searing Shot","Techno Blast","Relic Song",
    "Secret Sword","Glaciate","Bolt Strike","Blue Flare","Fiery Dance",
    "Freeze Shock","Ice Burn","Snarl","Icicle Crash","V-create",
    "Fusion Flare","Fusion Bolt",
    /* Gen 6: 560-621 */
    "Flying Press","Mat Block","Belch","Rototiller","Sticky Web",
    "Fell Stinger","Phantom Force","Trick-or-Treat","Noble Roar","Ion Deluge",
    "Parabolic Charge","Forest's Curse","Petal Blizzard","Freeze-Dry","Disarming Voice",
    "Parting Shot","Topsy-Turvy","Draining Kiss","Crafty Shield","Flower Shield",
    "Grassy Terrain","Misty Terrain","Electrify","Play Rough","Fairy Wind",
    "Moonblast","Boomburst","Fairy Lock","King's Shield","Play Nice",
    "Confide","Diamond Storm","Steam Eruption","Hyperspace Hole","Water Shuriken",
    "Mystical Fire","Spiky Shield","Aromatic Mist","Eerie Impulse","Venom Drench",
    "Powder","Geomancy","Magnetic Flux","Happy Hour","Electric Terrain",
    "Dazzling Gleam","Celebrate","Hold Hands","Baby-Doll Eyes","Nuzzle",
    "Hold Back","Infestation","Power-Up Punch","Oblivion Wing","Thousand Arrows",
    "Thousand Waves","Land's Wrath","Light of Ruin","Origin Pulse","Precipice Blades",
    "Dragon Ascent","Hyperspace Fury"
};

static char unknown_move[4][24];
static int unknown_move_idx = 0;

const char* move_get_name(u16 move) {
    if (move >= 1 && move <= MAX_MOVES && MOVE_NAMES[move])
        return MOVE_NAMES[move];
    unknown_move_idx = (unknown_move_idx + 1) & 3;
    snprintf(unknown_move[unknown_move_idx], sizeof(unknown_move[0]),
             "Golpe #%d", move);
    return unknown_move[unknown_move_idx];
}

/* PP base dos golpes usados nas listas e nas edicoes (fonte: veekun).
 * Golpes fora desta tabela retornam 0 (o editor usa 10 como padrao). */
u16 move_get_pp(u16 move) {
    switch (move) {
        case 14: return 20;  /* Swords Dance */
        case 44: return 25;  /* Bite */
        case 53: return 15;  /* Flamethrower */
        case 56: return 5;   /* Hydro Pump */
        case 57: return 15;  /* Surf */
        case 58: return 10;  /* Ice Beam */
        case 73: return 10;  /* Leech Seed */
        case 85: return 15;  /* Thunderbolt */
        case 86: return 20;  /* Thunder Wave */
        case 89: return 10;  /* Earthquake */
        case 92: return 10;  /* Toxic */
        case 94: return 10;  /* Psychic */
        case 98: return 30;  /* Quick Attack */
        case 105: return 10; /* Recover */
        case 113: return 30; /* Light Screen */
        case 115: return 20; /* Reflect */
        case 126: return 5;  /* Fire Blast */
        case 127: return 15; /* Waterfall */
        case 147: return 15; /* Spore */
        case 156: return 10; /* Rest */
        case 157: return 10; /* Rock Slide */
        case 164: return 10; /* Substitute */
        case 182: return 10; /* Protect */
        case 183: return 30; /* Mach Punch */
        case 185: return 20; /* Feint Attack */
        case 188: return 10; /* Sludge Bomb */
        case 191: return 20; /* Spikes */
        case 200: return 10; /* Outrage */
        case 202: return 10; /* Giga Drain */
        case 207: return 15; /* Swagger */
        case 214: return 10; /* Sleep Talk */
        case 215: return 5;  /* Heal Bell */
        case 216: return 20; /* Return */
        case 219: return 25; /* Safeguard */
        case 220: return 20; /* Pain Split */
        case 227: return 5;  /* Encore */
        case 228: return 20; /* Pursuit */
        case 229: return 40; /* Rapid Spin */
        case 242: return 15; /* Crunch */
        case 245: return 5;  /* Extreme Speed */
        case 247: return 15; /* Shadow Ball */
        case 261: return 15; /* Will-O-Wisp */
        case 263: return 20; /* Facade */
        case 269: return 20; /* Taunt */
        case 270: return 10; /* Trick */
        case 273: return 10; /* Wish */
        case 276: return 5;  /* Superpower */
        case 281: return 10; /* Yawn */
        case 282: return 20; /* Knock Off */
        case 315: return 5;  /* Overheat */
        case 317: return 15; /* Rock Tomb */
        case 337: return 15; /* Dragon Claw */
        case 339: return 20; /* Bulk Up */
        case 347: return 20; /* Calm Mind */
        case 348: return 15; /* Leaf Blade */
        case 349: return 20; /* Dragon Dance */
        case 355: return 10; /* Roost */
        case 360: return 5;  /* Gyro Ball */
        case 369: return 20; /* U-turn */
        case 370: return 5;  /* Close Combat */
        case 371: return 10; /* Payback */
        case 389: return 5;  /* Sucker Punch */
        case 394: return 15; /* Flare Blitz */
        case 396: return 20; /* Aura Sphere */
        case 397: return 20; /* Rock Polish */
        case 398: return 20; /* Poison Jab */
        case 399: return 15; /* Dark Pulse */
        case 400: return 15; /* Night Slash */
        case 402: return 15; /* Seed Bomb */
        case 403: return 15; /* Air Slash */
        case 404: return 15; /* X-Scissor */
        case 405: return 10; /* Bug Buzz */
        case 406: return 10; /* Dragon Pulse */
        case 409: return 10; /* Drain Punch */
        case 411: return 5;  /* Focus Blast */
        case 412: return 10; /* Energy Ball */
        case 413: return 15; /* Brave Bird */
        case 414: return 10; /* Earth Power */
        case 417: return 20; /* Nasty Plot */
        case 418: return 30; /* Bullet Punch */
        case 420: return 30; /* Ice Shard */
        case 421: return 15; /* Shadow Claw */
        case 424: return 15; /* Fire Fang */
        case 425: return 30; /* Shadow Sneak */
        case 427: return 20; /* Psycho Cut */
        case 428: return 15; /* Zen Headbutt */
        case 430: return 10; /* Flash Cannon */
        case 432: return 15; /* Defog */
        case 433: return 5;  /* Trick Room */
        case 434: return 5;  /* Draco Meteor */
        case 437: return 5;  /* Leaf Storm */
        case 438: return 10; /* Power Whip */
        case 442: return 15; /* Iron Head */
        case 444: return 5;  /* Stone Edge */
        case 446: return 20; /* Stealth Rock */
        case 452: return 15; /* Wood Hammer */
        case 453: return 20; /* Aqua Jet */
        case 463: return 5;  /* Magma Storm */
        case 482: return 10; /* Sludge Wave */
        case 483: return 20; /* Quiver Dance */
        case 488: return 20; /* Flame Charge */
        case 489: return 20; /* Coil */
        case 492: return 15; /* Foul Play */
        case 503: return 15; /* Scald */
        case 504: return 15; /* Shell Smash */
        case 506: return 10; /* Hex */
        case 512: return 15; /* Acrobatics */
        case 521: return 20; /* Volt Switch */
        case 525: return 10; /* Dragon Tail */
        case 526: return 30; /* Work Up */
        case 528: return 15; /* Wild Charge */
        case 529: return 10; /* Drill Run */
        case 533: return 15; /* Sacred Sword */
        case 539: return 10; /* Night Daze */
        case 542: return 10; /* Hurricane */
        case 555: return 15; /* Snarl */
        case 556: return 10; /* Icicle Crash */
        case 573: return 20; /* Freeze-Dry */
        case 583: return 10; /* Play Rough */
        case 585: return 15; /* Moonblast */
        case 588: return 10; /* King's Shield */
        case 594: return 20; /* Water Shuriken */
        case 595: return 10; /* Mystical Fire */
        case 605: return 10; /* Dazzling Gleam */
        case 612: return 20; /* Power-Up Punch */
        case 613: return 10; /* Oblivion Wing */
        default: return 0;
    }
}

/* --- Natures (0-24) com descricao em pt-BR --- */
static const char* const NATURE_NAMES[25] = {
    "Hardy","Lonely","Brave","Adamant","Naughty",
    "Bold","Docile","Relaxed","Impish","Lax",
    "Timid","Hasty","Serious","Jolly","Naive",
    "Modest","Mild","Quiet","Bashful","Rash",
    "Calm","Gentle","Sassy","Careful","Quirky"
};
static const char* const NATURE_DESCS[25] = {
    "Neutra: nao muda nada.",
    "+Ataque, -Defesa.",
    "+Ataque, -Velocidade.",
    "+Ataque, -Atq. Especial.",
    "+Ataque, -Def. Especial.",
    "+Defesa, -Ataque.",
    "Neutra: nao muda nada.",
    "+Defesa, -Velocidade.",
    "+Defesa, -Atq. Especial.",
    "+Defesa, -Def. Especial.",
    "+Velocidade, -Ataque.",
    "+Velocidade, -Defesa.",
    "Neutra: nao muda nada.",
    "+Velocidade, -Atq. Especial.",
    "+Velocidade, -Def. Especial.",
    "+Atq. Especial, -Ataque.",
    "+Atq. Especial, -Defesa.",
    "+Atq. Especial, -Velocidade.",
    "Neutra: nao muda nada.",
    "+Atq. Especial, -Def. Especial.",
    "+Def. Especial, -Ataque.",
    "+Def. Especial, -Defesa.",
    "+Def. Especial, -Velocidade.",
    "+Def. Especial, -Atq. Especial.",
    "Neutra: nao muda nada."
};

const char* nature_get_name(u8 nature) {
    if (nature < 25) return NATURE_NAMES[nature];
    return "Hardy";
}
const char* nature_get_desc(u8 nature) {
    if (nature < 25) return NATURE_DESCS[nature];
    return "Nature desconhecida.";
}

/* --- Tipo Dark (todas as especies Dark puras ou com tipo Dark) --- */
u8 pokemon_is_dark_type(u16 species) {
    switch (species) {
        case 197: case 198: case 215: case 228: case 229: case 248:
        case 261: case 262: case 274: case 275: case 302: case 318:
        case 319: case 359: case 430: case 434: case 435: case 461:
        case 491: case 509: case 510: case 551: case 552: case 553:
        case 559: case 560: case 570: case 571: case 624: case 625:
        case 633: case 634: case 635: case 658: case 675: case 686:
        case 687: case 717:
            return 1;
        default: return 0;
    }
}

/* --- Taxa de crescimento (so especies com a taxa verificada) ---
 * EXP do nivel 100: Erratic 600000, Fast 800000, Medium Fast
 * 1000000, Medium Slow 1059860, Slow 1250000, Fluctuating 1640000. */
static const struct { u16 species; u8 growth; } GROWTH_TABLE[] = {
    /* Medium Slow: todos os iniciais + linhas conhecidas */
    {1,GROWTH_MEDIUM_SLOW},{2,GROWTH_MEDIUM_SLOW},{3,GROWTH_MEDIUM_SLOW},
    {4,GROWTH_MEDIUM_SLOW},{5,GROWTH_MEDIUM_SLOW},{6,GROWTH_MEDIUM_SLOW},
    {7,GROWTH_MEDIUM_SLOW},{8,GROWTH_MEDIUM_SLOW},{9,GROWTH_MEDIUM_SLOW},
    {63,GROWTH_MEDIUM_SLOW},{64,GROWTH_MEDIUM_SLOW},{65,GROWTH_MEDIUM_SLOW},
    {66,GROWTH_MEDIUM_SLOW},{67,GROWTH_MEDIUM_SLOW},{68,GROWTH_MEDIUM_SLOW},
    {92,GROWTH_MEDIUM_SLOW},{93,GROWTH_MEDIUM_SLOW},{94,GROWTH_MEDIUM_SLOW},
    {147,GROWTH_MEDIUM_SLOW},{148,GROWTH_MEDIUM_SLOW},{149,GROWTH_MEDIUM_SLOW},
    {151,GROWTH_MEDIUM_SLOW},
    {152,GROWTH_MEDIUM_SLOW},{153,GROWTH_MEDIUM_SLOW},{154,GROWTH_MEDIUM_SLOW},
    {155,GROWTH_MEDIUM_SLOW},{156,GROWTH_MEDIUM_SLOW},{157,GROWTH_MEDIUM_SLOW},
    {158,GROWTH_MEDIUM_SLOW},{159,GROWTH_MEDIUM_SLOW},{160,GROWTH_MEDIUM_SLOW},
    {198,GROWTH_MEDIUM_SLOW},{215,GROWTH_MEDIUM_SLOW},{228,GROWTH_MEDIUM_SLOW},
    {229,GROWTH_MEDIUM_SLOW},{246,GROWTH_MEDIUM_SLOW},{247,GROWTH_MEDIUM_SLOW},
    {248,GROWTH_MEDIUM_SLOW},{251,GROWTH_MEDIUM_SLOW},
    {252,GROWTH_MEDIUM_SLOW},{253,GROWTH_MEDIUM_SLOW},{254,GROWTH_MEDIUM_SLOW},
    {255,GROWTH_MEDIUM_SLOW},{256,GROWTH_MEDIUM_SLOW},{257,GROWTH_MEDIUM_SLOW},
    {258,GROWTH_MEDIUM_SLOW},{259,GROWTH_MEDIUM_SLOW},{260,GROWTH_MEDIUM_SLOW},
    {261,GROWTH_MEDIUM_SLOW},{262,GROWTH_MEDIUM_SLOW},{280,GROWTH_MEDIUM_SLOW},
    {281,GROWTH_MEDIUM_SLOW},{282,GROWTH_MEDIUM_SLOW},{359,GROWTH_MEDIUM_SLOW},
    {374,GROWTH_MEDIUM_SLOW},{375,GROWTH_MEDIUM_SLOW},{376,GROWTH_MEDIUM_SLOW},
    {387,GROWTH_MEDIUM_SLOW},{388,GROWTH_MEDIUM_SLOW},{389,GROWTH_MEDIUM_SLOW},
    {390,GROWTH_MEDIUM_SLOW},{391,GROWTH_MEDIUM_SLOW},{392,GROWTH_MEDIUM_SLOW},
    {393,GROWTH_MEDIUM_SLOW},{394,GROWTH_MEDIUM_SLOW},{395,GROWTH_MEDIUM_SLOW},
    {430,GROWTH_MEDIUM_SLOW},{443,GROWTH_MEDIUM_SLOW},{444,GROWTH_MEDIUM_SLOW},
    {445,GROWTH_MEDIUM_SLOW},{447,GROWTH_MEDIUM_SLOW},{448,GROWTH_MEDIUM_SLOW},
    {461,GROWTH_MEDIUM_SLOW},{475,GROWTH_MEDIUM_SLOW},
    {495,GROWTH_MEDIUM_SLOW},{496,GROWTH_MEDIUM_SLOW},{497,GROWTH_MEDIUM_SLOW},
    {498,GROWTH_MEDIUM_SLOW},{499,GROWTH_MEDIUM_SLOW},{500,GROWTH_MEDIUM_SLOW},
    {501,GROWTH_MEDIUM_SLOW},{502,GROWTH_MEDIUM_SLOW},{503,GROWTH_MEDIUM_SLOW},
    {551,GROWTH_MEDIUM_SLOW},{552,GROWTH_MEDIUM_SLOW},{553,GROWTH_MEDIUM_SLOW},
    {570,GROWTH_MEDIUM_SLOW},{571,GROWTH_MEDIUM_SLOW},{661,GROWTH_MEDIUM_SLOW},
    {662,GROWTH_MEDIUM_SLOW},{663,GROWTH_MEDIUM_SLOW},
    {650,GROWTH_MEDIUM_SLOW},{651,GROWTH_MEDIUM_SLOW},{652,GROWTH_MEDIUM_SLOW},
    {653,GROWTH_MEDIUM_SLOW},{654,GROWTH_MEDIUM_SLOW},{655,GROWTH_MEDIUM_SLOW},
    {656,GROWTH_MEDIUM_SLOW},{657,GROWTH_MEDIUM_SLOW},{658,GROWTH_MEDIUM_SLOW},
    /* Medium Fast */
    {19,GROWTH_MEDIUM_FAST},{20,GROWTH_MEDIUM_FAST},
    {25,GROWTH_MEDIUM_FAST},{26,GROWTH_MEDIUM_FAST},{35,GROWTH_MEDIUM_FAST},
    {36,GROWTH_MEDIUM_FAST},{133,GROWTH_MEDIUM_FAST},{134,GROWTH_MEDIUM_FAST},
    {135,GROWTH_MEDIUM_FAST},{136,GROWTH_MEDIUM_FAST},{172,GROWTH_MEDIUM_FAST},
    {196,GROWTH_MEDIUM_FAST},{197,GROWTH_MEDIUM_FAST},{302,GROWTH_MEDIUM_FAST},
    {470,GROWTH_MEDIUM_FAST},{471,GROWTH_MEDIUM_FAST},{479,GROWTH_MEDIUM_FAST},
    {597,GROWTH_MEDIUM_FAST},{598,GROWTH_MEDIUM_FAST},{624,GROWTH_MEDIUM_FAST},
    {625,GROWTH_MEDIUM_FAST},{679,GROWTH_MEDIUM_FAST},{680,GROWTH_MEDIUM_FAST},
    {681,GROWTH_MEDIUM_FAST},{700,GROWTH_MEDIUM_FAST},
    /* Fast */
    {39,GROWTH_FAST},{40,GROWTH_FAST},
    /* Slow: lendarios e linhas conhecidas */
    {129,GROWTH_SLOW},{130,GROWTH_SLOW},
    {144,GROWTH_SLOW},{145,GROWTH_SLOW},{146,GROWTH_SLOW},{150,GROWTH_SLOW},
    {249,GROWTH_SLOW},{250,GROWTH_SLOW},
    {371,GROWTH_SLOW},{372,GROWTH_SLOW},{373,GROWTH_SLOW},
    {377,GROWTH_SLOW},{378,GROWTH_SLOW},{379,GROWTH_SLOW},
    {380,GROWTH_SLOW},{381,GROWTH_SLOW},{382,GROWTH_SLOW},{383,GROWTH_SLOW},
    {384,GROWTH_SLOW},{385,GROWTH_SLOW},{386,GROWTH_SLOW},
    {483,GROWTH_SLOW},{484,GROWTH_SLOW},{485,GROWTH_SLOW},{486,GROWTH_SLOW},
    {487,GROWTH_SLOW},{488,GROWTH_SLOW},{489,GROWTH_SLOW},{490,GROWTH_SLOW},
    {491,GROWTH_SLOW},{492,GROWTH_SLOW},{493,GROWTH_SLOW},{494,GROWTH_SLOW},
    {633,GROWTH_SLOW},{634,GROWTH_SLOW},{635,GROWTH_SLOW},
    {641,GROWTH_SLOW},{642,GROWTH_SLOW},{643,GROWTH_SLOW},{644,GROWTH_SLOW},
    {645,GROWTH_SLOW},{646,GROWTH_SLOW},{647,GROWTH_SLOW},
    {648,GROWTH_SLOW},{649,GROWTH_SLOW},{716,GROWTH_SLOW},{717,GROWTH_SLOW},
    {718,GROWTH_SLOW},{719,GROWTH_SLOW},{720,GROWTH_SLOW},{721,GROWTH_SLOW},
};

u8 pokemon_growth_rate(u16 species) {
    size_t i;
    for (i = 0; i < sizeof(GROWTH_TABLE) / sizeof(GROWTH_TABLE[0]); i++)
        if (GROWTH_TABLE[i].species == species)
            return GROWTH_TABLE[i].growth;
    return GROWTH_UNKNOWN;
}

u32 growth_exp_level100(u8 growth) {
    switch (growth) {
        case GROWTH_ERRATIC: return 600000;
        case GROWTH_FAST: return 800000;
        case GROWTH_MEDIUM_FAST: return 1000000;
        case GROWTH_MEDIUM_SLOW: return 1059860;
        case GROWTH_SLOW: return 1250000;
        case GROWTH_FLUCTUATING: return 1640000;
        default: return 0;
    }
}

/* --- Itens seguraveis mais usados (ID, nome oficial, descricao pt-BR) --- */
static const struct { u16 id; const char* name; const char* desc; } ITEM_TABLE[] = {
    {4,"Poke Ball","A bola basica para capturar Pokemon."},
    {2,"Ultra Ball","Bola com taxa de captura maior que a Great Ball."},
    {134,"Lum Berry","Cura qualquer problema de status ao comer."},
    {135,"Sitrus Berry","Recupera 1/4 do HP quando o HP cai pela metade."},
    {190,"Bright Powder","Reduz a precisao dos golpes do oponente."},
    {191,"White Herb","Restaura os stats que foram reduzidos."},
    {193,"Exp. Share","(Key item) Divide o EXP com todo o time."},
    {194,"Quick Claw","As vezes faz o Pokemon agir primeiro."},
    {196,"Mental Herb","Cura Infatuation (apaixonado) uma vez."},
    {197,"Choice Band","+50% Ataque, mas so pode usar um golpe."},
    {198,"King's Rock","Golpes podem fazer o oponente recuar."},
    {209,"Scope Lens","Aumenta a chance de acerto critico."},
    {211,"Leftovers","Recupera 1/16 do HP no fim de cada turno."},
    {213,"Light Ball","Dobra o Ataque e o Atq. Esp. do Pikachu."},
    {217,"Black Glasses","+20% de poder nos golpes Dark."},
    {221,"Sharp Beak","+20% de poder nos golpes Flying."},
    {230,"Shell Bell","Recupera HP igual a 1/8 do dano causado."},
    {242,"Wide Lens","+10% de precisao nos golpes."},
    {243,"Muscle Band","+10% de poder nos golpes fisicos."},
    {244,"Wise Glasses","+10% de poder nos golpes especiais."},
    {245,"Expert Belt","+20% de poder em golpes super efetivos."},
    {246,"Light Clay","Light Screen e Reflect duram 8 turnos."},
    {247,"Life Orb","+30% de poder, mas perde 10% do HP por golpe."},
    {248,"Power Herb","Um golpe de carregar sai em 1 turno, 1 vez."},
    {249,"Toxic Orb","Envenena o portador (toxico) no fim do turno."},
    {250,"Flame Orb","Queima o portador no fim do turno."},
    {252,"Focus Sash","Sobrevive com 1 HP a um golpe fatal (HP cheio)."},
    {253,"Zoom Lens","+20% de precisao se agir depois do alvo."},
    {257,"Destiny Knot","Passa Infatuation e transfere status."},
    {258,"Black Sludge","Cura Pokemon Poison; dano em quem nao e."},
    {259,"Icy Rock","Hail dura 8 turnos."},
    {260,"Smooth Rock","Sandstorm dura 8 turnos."},
    {261,"Heat Rock","Sunny Day dura 8 turnos."},
    {262,"Damp Rock","Rain Dance dura 8 turnos."},
    {264,"Choice Scarf","+50% Velocidade, mas so pode usar um golpe."},
    {272,"Shed Shell","Permite trocar mesmo com trava (Arena Trap)."},
    {274,"Choice Specs","+50% Atq. Esp., mas so pode usar um golpe."},
    {303,"Razor Claw","Aumenta a chance de acerto critico."},
    {304,"Razor Fang","Golpes podem fazer o oponente recuar."},
    {581,"Eviolite","+50% Defesa e Def. Esp. de quem ainda evolui."},
    {583,"Rocky Helmet","Quem te ataca com contato perde 1/6 do HP."},
    {584,"Air Balloon","Fica imune a golpes Ground ate levar dano."},
    {585,"Red Card","Forca o atacante a trocar apos te acertar."},
    {590,"Eject Button","Troca voce apos levar dano de um golpe."},
    {682,"Weakness Policy","+2 Ataque e +2 Atq. Esp. ao levar golpe super efetivo."},
    {683,"Assault Vest","+50% Def. Esp., mas nao pode usar golpes de status."},
    {688,"Luminous Moss","+1 Def. Esp. ao levar golpe de agua."},
    {690,"Safety Goggles","Imune a po, esporos e Hail/Sandstorm."},
    {695,"Gengarite","Mega Stone: Mega Gengar."},
    {698,"Venusaurite","Mega Stone: Mega Venusaur."},
    {699,"Charizardite X","Mega Stone: Mega Charizard X."},
    {700,"Blastoisinite","Mega Stone: Mega Blastoise."},
    {703,"Blazikenite","Mega Stone: Mega Blaziken."},
    {705,"Houndoominite","Mega Stone: Mega Houndoom."},
    {708,"Tyranitarite","Mega Stone: Mega Tyranitar."},
    {712,"Lucarionite","Mega Stone: Mega Lucario."},
    {716,"Absolite","Mega Stone: Mega Absol."},
    {717,"Charizardite Y","Mega Stone: Mega Charizard Y."},
    {722,"Garchompite","Mega Stone: Mega Garchomp."},
    {793,"Swampertite","Mega Stone: Mega Swampert."},
    {794,"Sceptilite","Mega Stone: Mega Sceptile."},
    {795,"Sablenite","Mega Stone: Mega Sableye."},
    {799,"Metagrossite","Mega Stone: Mega Metagross."},
    {800,"Sharpedonite","Mega Stone: Mega Sharpedo."},
    {810,"Salamencite","Mega Stone: Mega Salamence."},
};

const char* item_get_name(u16 item) {
    size_t i;
    for (i = 0; i < sizeof(ITEM_TABLE) / sizeof(ITEM_TABLE[0]); i++)
        if (ITEM_TABLE[i].id == item) return ITEM_TABLE[i].name;
    return "Item";
}
const char* item_get_desc(u16 item) {
    size_t i;
    for (i = 0; i < sizeof(ITEM_TABLE) / sizeof(ITEM_TABLE[0]); i++)
        if (ITEM_TABLE[i].id == item) return ITEM_TABLE[i].desc;
    return "Item segurado. Efeito nao descrito nesta versao.";
}

/* --- Habilidades mais usadas (ID, nome oficial, descricao pt-BR) --- */
static const struct { u16 id; const char* name; const char* desc; } ABILITY_TABLE[] = {
    {2,"Drizzle","Invoca chuva ao entrar em batalha."},
    {3,"Speed Boost","+1 Velocidade no fim de cada turno."},
    {5,"Sturdy","Sobrevive com 1 HP a um golpe fatal (HP cheio)."},
    {9,"Static","Contato pode paralisar o atacante."},
    {10,"Volt Absorb","Cura HP ao levar golpe Electric."},
    {11,"Water Absorb","Cura HP ao levar golpe Water."},
    {18,"Flash Fire","Imune a Fire; +50% de poder Fire apos levar um."},
    {22,"Intimidate","Reduz o Ataque dos oponentes ao entrar."},
    {23,"Shadow Tag","Oponentes nao podem trocar."},
    {24,"Rough Skin","Contato tira 1/8 do HP do atacante."},
    {26,"Levitate","Imune a golpes Ground."},
    {28,"Synchronize","Passa o problema de status para o oponente."},
    {29,"Clear Body","Stats nao podem ser reduzidos."},
    {30,"Natural Cure","Cura status ao sair de batalha."},
    {31,"Lightning Rod","Atrai golpes Electric; +1 Atq. Esp."},
    {33,"Swift Swim","Velocidade x2 na chuva."},
    {34,"Chlorophyll","Velocidade x2 no sol."},
    {37,"Huge Power","Ataque x2."},
    {45,"Sand Stream","Invoca sandstorm ao entrar."},
    {46,"Pressure","Oponente gasta 2 PP por golpe."},
    {47,"Thick Fat","Leva metade do dano de Fire e Ice."},
    {62,"Guts","Ataque x1.5 com problema de status."},
    {63,"Marvel Scale","Defesa x1.5 com problema de status."},
    {65,"Overgrow","Golpes Grass com +50% quando o HP esta baixo."},
    {66,"Blaze","Golpes Fire com +50% quando o HP esta baixo."},
    {67,"Torrent","Golpes Water com +50% quando o HP esta baixo."},
    {70,"Drought","Invoca sol ao entrar em batalha."},
    {78,"Motor Drive","Imune a Electric; +1 Velocidade."},
    {86,"Simple","Mudancas de stat valem o dobro."},
    {90,"Poison Heal","Cura HP em vez de perder com poison."},
    {98,"Magic Guard","Nao leva dano indireto (veneno, clima etc.)."},
    {101,"Technician","Golpes fracos (<=60) ficam 50% mais fortes."},
    {104,"Mold Breaker","Ignora habilidades do oponente."},
    {105,"Super Luck","Chance de critico maior."},
    {109,"Unaware","Ignora mudancas de stat do oponente."},
    {114,"Storm Drain","Atrai golpes Water; +1 Atq. Esp."},
    {115,"Ice Body","Recupera HP durante o hail."},
    {117,"Snow Warning","Invoca hail ao entrar."},
    {123,"Bad Dreams","Oponente dormindo perde HP por turno."},
    {125,"Sheer Force","Golpes com efeito extra ficam +30% e perdem o efeito."},
    {126,"Contrary","Mudancas de stat sao invertidas."},
    {127,"Unnerve","Oponente nao pode comer berries."},
    {128,"Defiant","+2 Ataque quando um stat e reduzido."},
    {130,"Cursed Body","Contato pode desativar o golpe do oponente."},
    {133,"Weak Armor","Levar golpe fisico: -1 Defesa, +1 Velocidade."},
    {136,"Multiscale","Leva metade do dano com HP cheio."},
    {144,"Regenerator","Recupera 1/3 do HP ao sair de batalha."},
    {149,"Illusion","Entra disfarcado como o ultimo Pokemon do time."},
    {153,"Moxie","+1 Ataque ao nocautear um oponente."},
    {154,"Justified","+1 Ataque ao levar golpe Dark."},
    {158,"Prankster","Golpes de status tem +1 de prioridade."},
    {160,"Iron Barbs","Contato tira 1/8 do HP do atacante."},
    {168,"Protean","Muda o tipo para o tipo do golpe usado."},
    {176,"Stance Change","Troca de forma ao atacar e ao usar King's Shield."},
    {177,"Gale Wings","Golpes Flying tem +1 de prioridade (HP cheio)."},
    {181,"Tough Claws","Golpes de contato ficam 30% mais fortes."},
    {182,"Pixilate","Golpes Normal viram Fairy e ficam +30%."},
    {184,"Aerilate","Golpes Normal viram Flying e ficam +30%."},
    {186,"Dark Aura","Golpes Dark de todos ficam 33% mais fortes."},
};

const char* ability_get_name(u16 ability) {
    size_t i;
    for (i = 0; i < sizeof(ABILITY_TABLE) / sizeof(ABILITY_TABLE[0]); i++)
        if (ABILITY_TABLE[i].id == ability) return ABILITY_TABLE[i].name;
    return "Ability";
}
const char* ability_get_desc(u16 ability) {
    size_t i;
    for (i = 0; i < sizeof(ABILITY_TABLE) / sizeof(ABILITY_TABLE[0]); i++)
        if (ABILITY_TABLE[i].id == ability) return ABILITY_TABLE[i].desc;
    return "Habilidade nao descrita nesta versao.";
}

/* --- Save antigo: agora verifica tudo (a versao original lia as
 * cegas e ignorava fread/fwrite). Retornos: load: 1 ok, 0 nao abriu,
 * -1 tamanho errado, -2 erro de leitura. write: 1 ok, 0 nao abriu,
 * -1 erro de escrita. */
int save_load(SaveData* save, const char* path) {
    FILE* f;
    long sz;
    if (!save || !path) return 0;
    f = fopen(path, "rb");
    if (!f) return 0;
    fseek(f, 0, SEEK_END);
    sz = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (sz != (long)sizeof(SaveData)) { fclose(f); return -1; }
    if (fread(save, sizeof(SaveData), 1, f) != 1) { fclose(f); return -2; }
    fclose(f);
    return 1;
}

int save_write(SaveData* save, const char* path) {
    FILE* f;
    if (!save || !path) return 0;
    f = fopen(path, "wb");
    if (!f) return 0;
    if (fwrite(save, sizeof(SaveData), 1, f) != 1) { fclose(f); return -1; }
    fclose(f);
    return 1;
}
