// 192 luxury & aspirational pixel-art gear items (IDs 278..299 and 501..670)
// Exports { DYE_ROWS, GEAR_DEFS, buildLuxuryAssets } consumed by src/items_cpp.js.

// Additional DYE palettes (starting after more_gear.js DYE_ROWS; index = 5 + 14 + idx = 19..)
const EXTRA_DYES = [
  ['#4c3804','#886408','#c89814','#ffd038','#fff8a8'], // 19: 24K imperial gold
  ['#1c0c38','#38186c','#5c2ca8','#8c58e0','#cfa8ff'], // 20: astral galaxy purple
  ['#30384c','#505c78','#7c8cac','#b4c4e0','#f4f8ff'], // 21: white royal / frost paladin
  ['#481004','#842008','#cc3c10','#f87424','#ffe068'], // 22: phoenix blaze
  ['#0c283c','#184c70','#287cb0','#4cc0f8','#c4f4ff'], // 23: ocean tide / frost
  ['#381018','#6c1c2c','#a42c44','#e04c68','#ff9cb0'], // 24: ruby monarch
  ['#0c3024','#185840','#288c64','#48c890','#a8ffdc'], // 25: jade dynasty
  ['#2c1c10','#543820','#805834','#b48450','#e4bc88'], // 26: steampunk leather
  ['#380c30','#681858','#a42888','#e44cc0','#ffa8ec'], // 27: neon magenta
  ['#181820','#282834','#404054','#686884','#a0a0c0'], // 28: tuxedo slate
  ['#4c2808','#8c5014','#cc7c28','#f8b454','#ffe89c'], // 29: amber sun
  ['#101820','#1c3040','#2c5068','#4880a4','#88c4e8'], // 30: admiral navy
];

// Hair templates (on bone 3: head is x=2..18, y=1..16)
const HAIR_TEMPLATES = {
  swept: [2, -3, [
    '....ooooooo..........',
    '..oolllllmmdoo.......',
    '.olllmmmmmmmmdoo.....',
    'ollmmmmdmmmmmmddo....',
    'olmmmdo.olmmmmmdo....',
    'ommmdo...olmmmddo....',
    'ommdo.....ommmddo....',
    '.ooo.......ommddo....',
    '...........ommdo.....',
    '............omdo.....',
    '.............oo......',
  ]],
  wave_long: [1, 0, [
    '....oooooooooooo.....',
    '..oolllllllllmmdo....',
    '.ollmmmmmmmmmmmddo...',
    'ollmmdoommmmmmmdddo..',
    'olmdo...ommmmmmdddo..',
    'omdo....olmmmmmdddo..',
    'omdo.....ommmmmdddo..',
    'ooo......ommmmmdddo..',
    '.........olmmmmdddo..',
    '.........ommmmddddo..',
    '.........ommmmddddo..',
    '.........ommmmdddo...',
    '.........ommmdddo....',
    '..........ommddo.....',
    '...........omdo......',
    '............oo.......',
  ]],
  twin_buns: [0, -3, [
    '.oooo..........oooo..',
    'olllmo.oooooo.olllmo.',
    'olmmmolllllmdoolmmmo.',
    '.ooooolmmmmmmmdoooo..',
    '....ollmmddmmmddo....',
    '....ommdo.olmmddo....',
    '....omdo...ommddo....',
    '.....oo.....omddo....',
    '.............omdo....',
    '..............oo.....',
  ]],
  braids: [1, 0, [
    '....oooooooooooo.....',
    '..oolllllmmmmmmmdo...',
    '.olllmmmmmmmmmmmddo..',
    'olmmddommmmmmmmmdddo.',
    'ommdo..olmmmmmmmdddo.',
    'omdo....ommmmmmddmdo.',
    '.oo......ommmmddomdo.',
    '..........ommmddomdo.',
    '..........ommmddomdo.',
    '...........ommdoomdo.',
    '...........ommdo.ooo.',
    '............omdo.....',
    '............omdo.....',
    '.............oo......',
  ]],
  crown_spikes: [1, -5, [
    '..oo...oooo...oo.....',
    '.ollo.olllmo.ollo....',
    '.olmoolmmmmoolmmdo...',
    '..olmmmmmmmmmmmddo...',
    '.olmmmlmmmmmlmmdddo..',
    'olmmmdolmmmdolmmddo..',
    'ommmdo.ommdo.ommddo..',
    'omddo.........omddo..',
    '.ooo...........omdo..',
    '................ooo..',
  ]],
  undercut: [2, -2, [
    '...ooooooooooooo.....',
    '.oolllllllllllmdoo...',
    'olllmmmmmmmmmmmddo...',
    'olmmmmmmmmmmmmmddo...',
    '.oooooddmmmmmmmddo...',
    '.......oommmmmmddo...',
    '.........ommmmmddo...',
    '..........ommmmddo...',
    '...........ommmddo...',
    '............oooo.....',
  ]],
  fluffy: [1, -2, [
    '...oooooooooooooo....',
    '.oolllllmmmmmmmmdoo..',
    'olllmmmmmmmmmmmmdddo.',
    'ollmmmmllmmmmmmmlmdo.',
    'olmmmdolmmddolmmmddo.',
    'ommmdo..ooo..ommmddo.',
    'omddo........ommmddo.',
    '.ooo..........ommddo.',
    '...............omddo.',
    '................ooo..',
  ]],
  side_tail: [2, 0, [
    '....oooooooooooo.....',
    '..oollllmmmmmmmmdo...',
    '.olllmmmmmmmmmmmddoo.',
    'olmmddommmmmmmmmdollo',
    'ommdo..ommmmmmmmdolmo',
    '.oo.....ommmmmmmdolmo',
    '.........ommmmmmdolmd',
    '..........ooooooolmdd',
    '.................omdd',
    '..................omm',
    '...................oo',
  ]],
};

const HAIR_COLORWAYS = [
  ['Gold',       { o:'#5c3804', l:'#fff8a8', m:'#f4c428', d:'#b87c0c' }, 18000, 260],
  ['Galaxy',     { o:'#140830', l:'#c8a4ff', m:'#6834c8', d:'#38187c' }, 32000, 320],
  ['Celestial',  { o:'#283450', l:'#ffffff', m:'#dce8ff', d:'#90a8d8' }, 45000, 360],
  ['Crimson',    { o:'#400810', l:'#ff8090', m:'#d02038', d:'#841020' }, 8500,  160],
  ['Cyber',      { o:'#083040', l:'#b8ffff', m:'#28d8f0', d:'#1080a8' }, 22000, 280],
  ['Obsidian',   { o:'#080810', l:'#4c546c', m:'#242838', d:'#12141c' }, 6500,  140],
  ['Emerald',    { o:'#083018', l:'#a4ffb0', m:'#30b858', d:'#187434' }, 11000, 190],
  ['Sakura',     { o:'#581434', l:'#ffd8ec', m:'#f480b0', d:'#c04478' }, 16000, 230],
  ['Phoenix',    { o:'#481004', l:'#ffe060', m:'#f06418', d:'#a82408' }, 38000, 340],
  ['Amethyst',   { o:'#280c44', l:'#eca8ff', m:'#9c48dc', d:'#5c2098' }, 14000, 210],
];

// Hat designs (bone 3)
const HAT_BASES = {
  crown_diamond: [2, -7, [
    '.w.....w.....w..',
    'wcw...wcw...wcw.',
    'wccw..wccw..wccw',
    'wccwg.wccwg.wccw',
    'wgwgwgwgwgwgwgwg',
    'gllllllllllllllg',
    'gmmcmwmmcmwmmcmg',
    'gddddddddddddddg',
    '.oooooooooooooo.',
  ], { o:'#1c3450', g:'#f4c428', l:'#ffffff', m:'#a4e4ff', d:'#4c94c8', c:'#38d8ff', w:'#f0ffff' }],

  crown_demon: [2, -7, [
    'r......r......r.',
    'rl....rlr....lr.',
    'rmr..rmlmr..rmr.',
    'rmmrrmmmmrrmmmr.',
    'rmmmmmwmmmmmmmr.',
    'ommmmmmmmmmmmmo.',
    'odddddddddddddo.',
    '.ooooooooooooo..',
  ], { o:'#18040c', r:'#ff3048', l:'#ffa8b0', m:'#4c182c', d:'#2c0c18', w:'#fff0f0' }],

  headset: [2, 0, [
    '...ooooooooooo....',
    '..olllllllllmdo...',
    '.olmooooooooomdo..',
    '.olmo......oommdo.',
    '.omdo.......occcdo',
    '.omdo.......ocwwco',
    '..oo........occcdo',
    '.............oooo.',
  ], { o:'#0c1824', l:'#4c5c78', m:'#283448', d:'#182030', c:'#38e8ff', w:'#e8ffff' }],

  mecha_helm: [1, -3, [
    '....ooooooooooo....',
    '..oolllllllllmdo...',
    '.olllmmmmmmmmdddo..',
    'ollmcccccccccmdddo.',
    'olmcwwwwwwwwcmdddo.',
    'olmmcccccccccmdddo.',
    'ommdddddddddddmdo..',
    '.oooooooooooooooo..',
  ], { o:'#101824', l:'#b8cce0', m:'#6c8098', d:'#3c4c60', c:'#38e8ff', w:'#ffffff' }],

  kitsune: [1, -4, [
    '.oo.........oo.....',
    'olpo.......olpo....',
    'ollpoooooooollpo...',
    'ollllllllllllldo...',
    'ollrllmmmmllrlldo..',
    '.ollmmmmmmmmlldo...',
    '..ooooooooooooo....',
  ], { o:'#2c0810', l:'#fff8f8', m:'#e0d4d8', d:'#b0a0a8', p:'#ff90a8', r:'#e02838' }],

  tophat: [2, -9, [
    '....oooooooooo.....',
    '...ollllllllmdo....',
    '...olmmmmmmmmdo....',
    '...olmmmmmmmmdo....',
    '...olmmmmmmmmdo....',
    '...oggggggggggo....',
    '.ooolmmmmmmmmdooo..',
    'ollllllllllllllmdo.',
    '.oooooooooooooooo..',
  ], { o:'#0c0c14', l:'#484c60', m:'#242838', d:'#141620', g:'#f4c428' }],

  admiral: [0, -7, [
    '.....oooooooooo......',
    '...oolllllllllmdoo...',
    '..olllmmgggggmmdddo..',
    '.olmmmmgggggggmmmmdo.',
    'ogggggggggggggggggggo',
    '.ooooooooooooooooooo.',
  ], { o:'#0c1424', l:'#406090', m:'#203860', d:'#142440', g:'#f4c428' }],

  bunny_ears: [2, -10, [
    '..ooo.....ooo...',
    '.olpmo...olpmo..',
    '.olpmo...olpmo..',
    '.olpmo...olpmo..',
    '.olllmo.olllmo..',
    '.olllloollllmo..',
    '.olmmmmmmmmddo..',
    '..ooooooooooo...',
  ], { o:'#3c283c', l:'#ffffff', m:'#e8dce8', d:'#c0b0c4', p:'#ff8cb4' }],

  bear_hood: [1, -4, [
    '.ooo.......ooo.....',
    'olllo.....olllo....',
    'olllooolllolllo....',
    'olllllllllllmdo....',
    'olmmmmmmmmmmmddo...',
    'ommddooooooodddo...',
    'omdo........omdo...',
    '.oo..........oo....',
  ], { o:'#3c1c08', l:'#c8844c', m:'#9c5c2c', d:'#6c3c18' }],

  frog_hat: [1, -4, [
    '..oooo....oooo.....',
    '.olwwlo..olwwlo....',
    '.olwklooolwkloo....',
    'ollllllllllllmdo...',
    'olmmmmmmmmmmmddo...',
    '.oooooooooooooo....',
  ], { o:'#0c3414', l:'#8cf068', m:'#48b838', d:'#287c24', w:'#ffffff', k:'#101420' }],

  pharaoh: [0, -6, [
    '.....oooooooooo.....',
    '...oolllllllllmdo...',
    '..ogggbbggggbbgggo..',
    '.ogbbgggbbbbgggbbgo.',
    'oggggbbggggggbbggggo',
    'ogbggggggggggggggbgo',
    'ogdggggggggggggggdgo',
    '.oo..............oo.',
  ], { o:'#2c1c04', g:'#f4c428', l:'#fff4a8', m:'#d09814', d:'#98640c', b:'#2458b8' }],

  paladin_helm: [1, -5, [
    '......ggggg........',
    '....ooggwggoo......',
    '..oollllllllmdo....',
    '.ollmmmmmmmmmddo...',
    'ollmmooooooommddo..',
    'olmmmo.....ommddo..',
    'ommddo.....ommddo..',
    '.ooooo......oooo...',
  ], { o:'#243044', l:'#eef6ff', m:'#a4b8d0', d:'#5c708c', g:'#f4c428', w:'#fff8c0' }],

  imperial_tiara: [2, -6, [
    '..w....w....w...',
    '.wcw..wcw..wcw..',
    '.wccwwcccwwccw..',
    'ggcgggggggggcgg.',
    'glllllllllllllg.',
    '.ooooooooooooo..',
  ], { o:'#3c2808', g:'#f4c428', l:'#fff8c0', c:'#38e0ff', w:'#ffffff' }],

  star_crown: [1, -8, [
    '...y....y....y....',
    '..ywy..ywy..ywy...',
    '..yyy..yyy..yyy...',
    '.gyyygyyyyygyyyg..',
    '.glllllllllllllg..',
    '.gmmbbbmmmbbbmmg..',
    '..ooooooooooooo...',
  ], { o:'#181848', g:'#f4c428', l:'#fff8b0', m:'#5c74e8', b:'#90b4ff', y:'#ffe448', w:'#ffffff' }],
};

// Large ornate wing template (same scale as angel/devil wings)
const ORNATE_WING = [
  '......................',
  '............oooo......',
  '..........oolllmo.....',
  '.........olmmmmmdo....',
  '........olmmcccmddo...',
  '......oolmmccwwcmddo..',
  '.....olllmmccccmmddo..',
  '....olmmmmmmmmmmdddo..',
  '...olmmccmmmmmmmdddo..',
  '..olmmcwwcmmmmmddddo..',
  '..olmmcccmmmmmmddddo..',
  '..olmmmmmmmmmmmddddo..',
  '...olmmmmmmccmmddddo..',
  '...olmmmmmcccmmdddo...',
  '....olmmmmmmmmdddo....',
  '....olmmmmmmmdddo.....',
  '.....olmmmmmdddo......',
  '......olmmmdddo.......',
  '.......olmmddo........',
  '........omddo.........',
  '.........ooo..........',
];

const MECHA_WING = [
  '......................',
  '.....oooooo...........',
  '....olllllmoooo.......',
  '...olmmmmmmllmooo.....',
  '..olmmcccmmmmllmdo....',
  '.olmmcwwwcmmmcccmddo..',
  '.olmmcccmmmmccwwcmddo.',
  '..olmmmmmmmmccccmdddo.',
  '..olmmmccmmmmmmmdddo..',
  '...olmcwwcmcccmdddo...',
  '...olmmccmmcwwcddo....',
  '....olmmmmmmccddo.....',
  '....olmmmmmmmddo......',
  '.....olmmmmmddo.......',
  '......olmmdddo........',
  '.......omddo..........',
  '........ooo...........',
];

// Weapons / Hand Tools (bone 7, x=-10, y=9, 18x18)
function makeBlade(pal) {
  const g = [];
  for (let y = 0; y < 18; y++) {
    let s = '';
    for (let x = 0; x < 18; x++) {
      const u = x - y;
      if (x > 14 && y > 14) s += u === 0 ? 'p' : Math.abs(u) === 1 && x + y < 33 ? 'n' : '.';
      else if (x + y > 23 && x + y < 28) s += Math.abs(u) < 6 - (Math.abs(x + y - 25.5) > 1 ? 1 : 0) ? (x + y < 26 ? 'l' : 'd') : Math.abs(u) === 6 && x + y > 24 && x + y < 27 ? 'n' : '.';
      else if (x + y >= 28) s += u === 0 ? 'g' : u === 1 ? 'h' : Math.abs(u) === 2 || u === -1 ? 'n' : '.';
      else s += x + y < 2 ? 'o' : u === 0 ? 'w' : u === -1 ? 'c' : u === 1 ? 'a' : Math.abs(u) === 2 && x + y > 2 ? 'o' : '.';
    }
    g.push(s);
  }
  return [7, -10, 9, g, pal];
}

function makeStaff(pal) {
  const g = [
    '..oooo............',
    '.olwwlo...........',
    'olwccwlo..........',
    'olcwwclo..........',
    '.ollllo...........',
    '..oggd............',
    '...ogdo...........',
    '....ogdo..........',
    '.....ogdo.........',
    '......ogdo........',
    '.......ogdo.......',
    '........ogdo......',
    '.........ogdo.....',
    '..........ogdo....',
    '...........ogdo...',
    '............ogdo..',
    '.............ogdo.',
    '..............ooo.',
  ];
  return [7, -10, 9, g, pal];
}

function makeScythe(pal) {
  const g = [
    '.oooooooooo.......',
    'ollllllllllmoo....',
    'olmmcccccccmmdo...',
    '.ooooooooommddo...',
    '.......oommmdo....',
    '......olmmmdo.....',
    '......ogmdo.......',
    '.......ogdo.......',
    '........ogdo......',
    '.........ogdo.....',
    '..........ogdo....',
    '...........ogdo...',
    '............ogdo..',
    '.............ogdo.',
    '..............ogdo',
    '...............ooo',
  ];
  return [7, -10, 9, g, pal];
}

function makeFlashaxe(pal) {
  const g = [
    '..oooo............',
    '.owwwlo..oooo.....',
    'owccwcwoowccwo....',
    'owcwwwcwwcwwwlo...',
    '.olccwwggwwcclo...',
    '..olmmgddgmccmo...',
    '.oocmmdggdcmooo...',
    'owwcmoogdddo......',
    'owwwo...ogddo.....',
    'owlo.....ogddo....',
    '.ooo......ogddo...',
    '...........ogddo..',
    '............ogddo.',
    '.............ogddo',
    '..............ogdo',
    '...............ogo',
    '................oo',
    '..................',
  ];
  return [7, -10, 9, g, pal];
}

function makeHammer(pal) {
  const g = [
    '.ooooooooo........',
    'olllllllllo.......',
    'olmmcccmmmdo......',
    'olmmcwcmmdo.......',
    'olmmmmmmmdo.......',
    '.ooooooooo........',
    '.....ogdo.........',
    '......ogdo........',
    '.......ogdo.......',
    '........ogdo......',
    '.........ogdo.....',
    '..........ogdo....',
    '...........ogdo...',
    '............ogdo..',
    '.............ogdo.',
    '..............ooo.',
  ];
  return [7, -10, 9, g, pal];
}

// Cape generator with emblem options
function makeCape(pal, emblem) {
  const base = [
    '.ggggggggggg....',
    'oglllmmmmmddo...',
    'oglllmmmmmmddo..',
    'ollllmmmmmmddo..',
    'ollllmmmmmmmddo.',
    'olllmmlmmmmmddo.',
    'olllmmlmmmdmmdo.',
    'olllmmlmmmdmmddo',
    'olllmmlmmmdmmddo',
    'olllmmlmmmdmmddo',
    'olllmmlmmmdmmddo',
    'olllmmlmmmdmmddo',
    'olllmmlmmmdmmddo',
    'olllmmlmmmdmmddo',
    'olllmmlmmmdmmddo',
    '.ogggggggggggggo',
    '..ooooooooooooo.',
  ];
  if (!emblem) return [2, 5, 13, base, pal, [8, 14]];
  const g = base.map((row, y) => {
    const a = [...row];
    if (emblem === 'stars' && (y === 4 || y === 8 || y === 12)) a[7 + (y % 3)] = 'g';
    if (emblem === 'stripe' && y > 2 && y < 14) a[7] = 'g';
    if (emblem === 'rune' && y > 5 && y < 11) { a[6] = 'g'; a[9] = 'g'; if (y === 8) { a[7] = 'l'; a[8] = 'l'; } }
    return a.join('');
  });
  return [2, 5, 13, g, pal, [8, 14]];
}

// Generate all 192 luxury definitions
// Returns { defs, dyeRows }
// Each def: { id, name, slot, cat, price, rare, power?, info, part?, iconSpec?, tint? }
function getLuxuryDefs() {
  const defs = [];
  let nextId = 278;
  const alloc = () => {
    const id = nextId;
    nextId = id === 299 ? 601 : id + 1;
    return id;
  };

  // 1. 16 Mythic & Elemental Hand Weapons/Tools (power 3..8, 120k .. 2.5M gems)
  const weaponSpecs = [
    ['Crimson Ruby Sword',    5, 450000,  420, makeBlade({ o:'#4c0814', w:'#fff0f4', c:'#ff8098', a:'#dc2440', l:'#ffd860', d:'#b07810', n:'#3c1808', g:'#f4c428', h:'#c88c10', p:'#ffffff' })],
    ['Obsidian Katana',       5, 520000,  440, makeBlade({ o:'#0c0c18', w:'#e8ecff', c:'#7c88b8', a:'#343c5c', l:'#f4c428', d:'#8c6010', n:'#181828', g:'#a468f0', h:'#6438b0', p:'#ff4068' })],
    ['Emerald Battleaxe',     4, 280000,  380, makeHammer({ o:'#0c381c', l:'#a8ffb8', m:'#34b858', d:'#187434', c:'#fff4a0', w:'#ffffff', g:'#8c5420' })],
    ['Frostmourne Blade',     6, 850000,  520, makeBlade({ o:'#102c4c', w:'#ffffff', c:'#a8ecff', a:'#3c98e0', l:'#e8f8ff', d:'#6098c0', n:'#182c44', g:'#38e8ff', h:'#1890c8', p:'#ffffff' })],
    ['Void Reaper Scythe',    6, 950000,  550, makeScythe({ o:'#18082c', l:'#d4a8ff', m:'#7c38c8', d:'#401874', c:'#ff68f0', g:'#3c2c50' })],
    ['Solar Phoenix Blade',   7, 1450000, 620, makeBlade({ o:'#4c1004', w:'#fffce0', c:'#ffd450', a:'#f46818', l:'#fff4a8', d:'#d08414', n:'#5c2008', g:'#ff4818', h:'#b02008', p:'#ffffff' })],
    ['Celestial Star Wand',   5, 560000,  460, makeStaff({ o:'#1c2450', w:'#ffffff', l:'#fff4a8', c:'#ffe048', g:'#98b8ff', d:'#4c6cc8' })],
    ['Dragonbone Hammer',     5, 480000,  430, makeHammer({ o:'#2c1810', l:'#f4e8d4', m:'#c8b89c', d:'#8c7c60', c:'#ff5040', w:'#ffd060', g:'#6c3c18' })],
    ['Cyber Plasma Katana',   6, 980000,  560, makeBlade({ o:'#082838', w:'#ffffff', c:'#68f4ff', a:'#18b0d8', l:'#445870', d:'#202c3c', n:'#101824', g:'#ff40c0', h:'#a02080', p:'#38f8ff' })],
    ['Golden Sea Trident',    5, 620000,  480, makeStaff({ o:'#5c3804', w:'#fffce0', l:'#fff4a8', c:'#58dcff', g:'#f4c428', d:'#b0780c' })],
    ['Shadow Assassin Fang',  4, 240000,  360, makeBlade({ o:'#100818', w:'#f0d8ff', c:'#a850e8', a:'#5c2498', l:'#5c6880', d:'#2c3444', n:'#141824', g:'#e03060', h:'#901838', p:'#ff6090' })],
    ['Amethyst Mystic Staff', 4, 290000,  390, makeStaff({ o:'#2c0c4c', w:'#ffffff', l:'#f0c0ff', c:'#c058ff', g:'#f4c428', d:'#9c6c18' })],
    ['Inferno War Hammer',    5, 580000,  470, makeHammer({ o:'#3c0804', l:'#ffd050', m:'#f05c1c', d:'#a82008', c:'#fff8a8', w:'#ffffff', g:'#4c2410' })],
    ['Galaxy Star Scythe',    7, 1750000, 680, makeScythe({ o:'#0c1038', l:'#a8c8ff', m:'#4c68d8', d:'#243488', c:'#ffe458', g:'#28346c' })],
    ['Royal Monarch Scepter', 4, 340000,  410, makeStaff({ o:'#4c2c04', w:'#ffffff', l:'#fff4a8', c:'#ff4868', g:'#f4c428', d:'#a86c08' })],
    ['Infinity Cosmic Blade', 8, 2500000, 800, makeBlade({ o:'#100c30', w:'#ffffff', c:'#78f8ff', a:'#c868ff', l:'#fff4a8', d:'#f4a828', n:'#241c58', g:'#ff50c8', h:'#8820b8', p:'#ffffff' })],
  ];
  for (const [name, power, price, rare, part] of weaponSpecs) {
    const id = alloc();
    defs.push({ id, name, slot:'hand', cat:'one', price, rare, power, info:`Breaks blocks ${power}x faster and throws stars with every hit.`, part, iconFromPart:true });
  }

  // 2. 16 Luxury Double-Jump Wings (160k .. 3.0M gems)
  const wingSpecs = [
    ['Celestial Seraph Wings', 280000,  460, ORNATE_WING, { o:'#3c4c68', l:'#ffffff', m:'#e4f0ff', d:'#9cb4d8', c:'#ffe468', w:'#fffce0' }],
    ['Void Dragon Wings',      420000,  510, MECHA_WING,  { o:'#140824', l:'#9854e8', m:'#4c2088', d:'#28104c', c:'#ff48c8', w:'#ffd0ff' }],
    ['Cyber Mecha Wings',      380000,  495, MECHA_WING,  { o:'#0c1c2c', l:'#78a0c0', m:'#38506c', d:'#1c2c40', c:'#38e8ff', w:'#e8ffff' }],
    ['Phoenix Flame Wings',    680000,  580, ORNATE_WING, { o:'#4c0c04', l:'#ffe060', m:'#f46818', d:'#b02408', c:'#fff8b0', w:'#ffffff' }],
    ['Frost Crystal Wings',    350000,  485, ORNATE_WING, { o:'#103454', l:'#e8fbff', m:'#7cd4fc', d:'#3084c4', c:'#ffffff', w:'#c8f4ff' }],
    ['Sakura Blossom Wings',   320000,  475, ORNATE_WING, { o:'#5c1438', l:'#ffe0f0', m:'#f488b8', d:'#c04880', c:'#fff8fc', w:'#ffffff' }],
    ['Starlight Nebula Wings', 750000,  600, ORNATE_WING, { o:'#101438', l:'#88a8ff', m:'#3c50b8', d:'#1c286c', c:'#ffe860', w:'#ffffff' }],
    ['Emerald Wyvern Wings',   310000,  470, MECHA_WING,  { o:'#0c341c', l:'#98f8a8', m:'#30b050', d:'#186830', c:'#ffe458', w:'#fffce0' }],
    ['Blood Moon Wings',       490000,  530, MECHA_WING,  { o:'#30040c', l:'#ff6074', m:'#b81830', d:'#6c0c1c', c:'#ffb4c0', w:'#ffffff' }],
    ['Rainbow Prism Wings',    880000,  640, ORNATE_WING, { o:'#281848', l:'#ff98c8', m:'#68d8ff', d:'#9870f0', c:'#ffe868', w:'#ffffff' }],
    ['Steampunk Brass Wings',  260000,  450, MECHA_WING,  { o:'#3c2008', l:'#f4c860', m:'#b87c24', d:'#744810', c:'#58dcff', w:'#e0f8ff' }],
    ['Shadow Reaper Wings',    540000,  545, MECHA_WING,  { o:'#080810', l:'#606880', m:'#2c3040', d:'#141824', c:'#ff3048', w:'#ffb8c0' }],
    ['Golden Valkyrie Wings',  950000,  660, ORNATE_WING, { o:'#6c3c04', l:'#fff8b8', m:'#f4bc28', d:'#b8780c', c:'#ffffff', w:'#fffce0' }],
    ['Electric Storm Wings',   620000,  560, MECHA_WING,  { o:'#101838', l:'#ffe858', m:'#3c68c8', d:'#1c347c', c:'#fff8b0', w:'#ffffff' }],
    ['Royal Emperor Wings',    1500000, 720, ORNATE_WING, { o:'#4c1028', l:'#fff4a8', m:'#dc2848', d:'#8c1028', c:'#f4c428', w:'#ffffff' }],
    ['Cosmic Galaxy Wings',    3000000, 900, ORNATE_WING, { o:'#0c0828', l:'#a8b8ff', m:'#4c38b8', d:'#201468', c:'#78f8ff', w:'#ffffff' }],
  ];
  for (const [name, price, rare, grid, pal] of wingSpecs) {
    const id = alloc();
    const stem = 'lw_' + id;
    const farGrid = grid.map(s => [...s].reverse().join(''));
    defs.push({
      id, name, slot:'back', cat:'one', price, rare,
      info:'Mythic wings with immense prestige. Lets you jump once more in mid-air.',
      wingNear: [2, 13, 0, grid, pal, [15, 10], 1],
      wingFar:  [2, -7, 0, farGrid, pal, [7, 10], -1],
      wingStem: stem,
      wingIcon: { farGrid, nearGrid: grid, pal },
    });
  }

  // 3. 18 Designer Capes (28k .. 950k gems)
  const capeSpecs = [
    ['Imperial Gold Cape',     180000, 440, { o:'#5c3804', l:'#fff8b8', m:'#f4bc28', d:'#b87c0c', g:'#ffffff' }, 'stripe'],
    ['Nebula Galaxy Cape',     260000, 480, { o:'#100828', l:'#9870f0', m:'#3c2088', d:'#1c1048', g:'#78f8ff' }, 'stars'],
    ['Emerald Dragon Cape',    95000,  380, { o:'#083018', l:'#78f098', m:'#28984c', d:'#145c2c', g:'#f4c428' }, 'rune'],
    ['Blood Moon Cape',        140000, 410, { o:'#34040c', l:'#ff586c', m:'#a81428', d:'#640814', g:'#f4c428' }, 'rune'],
    ['Void Rune Cape',         220000, 460, { o:'#10081c', l:'#a468f0', m:'#3c205c', d:'#1c1030', g:'#ff50d0' }, 'rune'],
    ['Celestial White Cape',   310000, 500, { o:'#3c4c68', l:'#ffffff', m:'#dce8ff', d:'#9cb4d8', g:'#f4c428' }, 'stripe'],
    ['Royal Purple Mantle',    75000,  350, { o:'#280c4c', l:'#d498ff', m:'#7838c8', d:'#481c88', g:'#f4c428' }, null],
    ['Cyber Neon Cape',        160000, 425, { o:'#082030', l:'#68f0ff', m:'#1878a8', d:'#0c4060', g:'#38f8ff' }, 'stripe'],
    ['Ocean Tide Cape',        55000,  310, { o:'#0c2848', l:'#88e0ff', m:'#2880c8', d:'#144c88', g:'#e8f8ff' }, null],
    ['Autumn Maple Cape',      42000,  290, { o:'#481808', l:'#ffb458', m:'#d85820', d:'#8c280c', g:'#ffe478' }, null],
    ['Thunder Bolt Cape',      125000, 395, { o:'#141c40', l:'#ffe860', m:'#2848a8', d:'#142868', g:'#fff4a0' }, 'stripe'],
    ['Ruby Monarch Cape',      195000, 445, { o:'#440814', l:'#ff7088', m:'#c81c38', d:'#7c0c20', g:'#fff4a0' }, 'stars'],
    ['Jade Dynasty Cape',      88000,  370, { o:'#083428', l:'#84f8d0', m:'#249c74', d:'#105c44', g:'#f4c428' }, 'rune'],
    ['Obsidian Cloak',         68000,  340, { o:'#08080c', l:'#484c5c', m:'#20242c', d:'#101218', g:'#8c98b0' }, null],
    ['Prism Rainbow Cape',     420000, 560, { o:'#281444', l:'#ff90c0', m:'#58c8ff', d:'#8060e8', g:'#ffe868' }, 'stars'],
    ['Pirate Admiral Cape',    110000, 385, { o:'#10182c', l:'#4c70b0', m:'#243c70', d:'#142448', g:'#f4c428' }, 'stripe'],
    ['Emperor 24K Cape',       650000, 620, { o:'#5c3004', l:'#fffce0', m:'#ffd038', d:'#c8880c', g:'#ffffff' }, 'stars'],
    ['Astral Starlight Cape',  950000, 700, { o:'#0c0c30', l:'#90b4ff', m:'#3044a8', d:'#182060', g:'#ffe868' }, 'stars'],
  ];
  for (const [name, price, rare, pal, emblem] of capeSpecs) {
    const id = alloc();
    defs.push({ id, name, slot:'back', cat:'wear', price, rare, info:'A noble flowing cape that billows as you run and jump.', part: makeCape(pal, emblem), iconFromPart:true });
  }

  // 4. 40 Designer Hairstyles (8 styles x 5 luxury colorways = 40!)
  const styleEntries = Object.entries(HAIR_TEMPLATES);
  for (let sIdx = 0; sIdx < styleEntries.length; sIdx++) {
    const [sKey, [hx, hy, grid]] = styleEntries[sIdx];
    const labelMap = {
      swept:'Swept Hair', wave_long:'Wavy Locks', twin_buns:'Twin Buns', braids:'Braided Hair',
      crown_spikes:'Crown Spikes', undercut:'Undercut', fluffy:'Fluffy Hair', side_tail:'Side Ponytail'
    };
    for (let cIdx = 0; cIdx < 5; cIdx++) {
      const [cName, pal, basePrice, rare] = HAIR_COLORWAYS[(sIdx * 3 + cIdx * 2) % HAIR_COLORWAYS.length];
      const id = alloc();
      const price = Math.round((basePrice * (1 + sIdx * 0.12)) / 100) * 100;
      defs.push({
        id,
        name: `${cName} ${labelMap[sKey]}`,
        slot:'hair', cat:'hair', price, rare,
        info:`Stylish ${cName.toLowerCase()} ${labelMap[sKey].toLowerCase()}. Fits neatly beneath hats and crowns.`,
        part: [3, hx, hy, grid, pal],
        iconFromPart: true,
      });
    }
  }

  // 5. 28 Hats & Crowns (14 unique designs x 2 premium/base editions = 28!)
  const hatEntries = Object.entries(HAT_BASES);
  const hatLabels = {
    crown_diamond:['Diamond Crown', 480000, 'Obsidian Crown', 320000],
    crown_demon:['Crimson Demon Crown', 360000, 'Shadow Demon Crown', 280000],
    headset:['Cyber Cyan Headset', 38000, 'Neon Pink Headset', 42000],
    mecha_helm:['Mecha Paladin Helm', 145000, 'Void Mecha Helm', 195000],
    kitsune:['Sakura Kitsune Mask', 85000, 'Golden Kitsune Mask', 165000],
    tophat:['Gentleman Top Hat', 48000, 'Royal White Top Hat', 95000],
    admiral:['Admiral Hat', 72000, 'Crimson Captain Hat', 92000],
    bunny_ears:['Snow Bunny Ears', 28000, 'Sakura Bunny Ears', 36000],
    bear_hood:['Brown Bear Hood', 22000, 'Polar Bear Hood', 32000],
    frog_hat:['Happy Frog Hat', 25000, 'Golden Frog Hat', 58000],
    pharaoh:['Golden Pharaoh Crown', 290000, 'Emerald Pharaoh Crown', 350000],
    paladin_helm:['Silver Paladin Helm', 135000, 'Golden Paladin Helm', 240000],
    imperial_tiara:['Imperial Diamond Tiara', 800000, 'Ruby Empress Tiara', 850000],
    star_crown:['Celestial Star Crown', 1200000, 'Astral Void Crown', 1400000],
  };
  const altOverrides = [
    { g:'#404860', l:'#c888ff', m:'#5c28a8', d:'#28104c', c:'#ff48c8' },
    { r:'#a468f0', l:'#e0c0ff', m:'#201830', d:'#100c18' },
    { c:'#ff50c8', w:'#fff0fc', l:'#5c4868' },
    { l:'#6c5098', m:'#38245c', d:'#1c1034', c:'#ff50d0' },
    { l:'#fff4a8', m:'#f4bc28', d:'#b87c0c', r:'#ff4058', p:'#ffe070' },
    { l:'#f0f4ff', m:'#d0d8e8', d:'#9ca8c0', g:'#f4c428' },
    { l:'#c83044', m:'#8c1828', d:'#540c18', g:'#f4c428' },
    { l:'#ffd8ec', m:'#f498c0', d:'#c85888', p:'#ffffff' },
    { l:'#ffffff', m:'#dce8f4', d:'#9cb4cc' },
    { l:'#ffe460', m:'#f4b420', d:'#b87808' },
    { b:'#28b868', g:'#f4c428' },
    { l:'#fff4a8', m:'#f4bc28', d:'#b87c0c', g:'#38d8ff' },
    { c:'#ff4068', l:'#fff4c8' },
    { m:'#7c38c8', b:'#c888ff', y:'#78f8ff' },
  ];
  for (let i = 0; i < hatEntries.length; i++) {
    const [, [hx, hy, grid, basePal]] = hatEntries[i];
    const [n1, p1, n2, p2] = hatLabels[hatEntries[i][0]];
    const id1 = alloc();
    defs.push({ id: id1, name: n1, slot:'head', cat:'hair', price: p1, rare: Math.min(850, 180 + Math.round(p1/2500)), info:`High-tier ${n1.toLowerCase()} for standout style.`, part: [3, hx, hy, grid, basePal], iconFromPart:true });
    const id2 = alloc();
    const pal2 = { ...basePal, ...altOverrides[i] };
    defs.push({ id: id2, name: n2, slot:'head', cat:'hair', price: p2, rare: Math.min(900, 200 + Math.round(p2/2500)), info:`Rare collector's ${n2.toLowerCase()}.`, part: [3, hx, hy, grid, pal2], iconFromPart:true });
  }

  // 6. 34 Luxury Outfits & Mythic Armors (17 designs x 2 editions, using EXTRA_DYES indices 19..30 + 9..18!)
  const CHEST_SHIRT = ['..oooooooooo.','.olllmmmmmddo','.olmmaaaawmmd','.olmmaaaawmmd','..ommaaawmmo.','..ommmgggmmo.','..ommaaawmmo.','..oddddddddo.','..ommmammmmo.','..oddddddddo.','...ommmmmmo..'];
  const CHEST_ARMOR = ['.oooo...oooo.','olllmo.ollmdo','ollmmmmmmmmdo','.ommmmmmmmdo.','.olmmwbmmmdo.','.olmmbbmmmdo.','.olmmmmmmmdo.','.oddddddddo..','.ollmmmmmdo..','.oddddddddo..','..ollmmmdo...'];
  const outfitSpecs = [
    ['Black Tuxedo Suit',      45000,  28, CHEST_SHIRT, { o:'#0c0c14', l:'#444858', m:'#242834', d:'#141620', a:'#ffffff', w:'#ffffff', g:'#e03048' }, false],
    ['White Royal Suit',       78000,  21, CHEST_SHIRT, { o:'#283448', l:'#ffffff', m:'#dce4f4', d:'#a0b0cc', a:'#3898f0', w:'#ffffff', g:'#f4c428' }, false],
    ['Cyber Exosuit',          135000, 11, CHEST_ARMOR, { o:'#0c1c28', l:'#7898b4', m:'#385068', d:'#1c2838', b:'#38e8ff', w:'#ffffff' }, true],
    ['Paladin Steel Plate',    160000, 21, CHEST_ARMOR, { o:'#243044', l:'#ffffff', m:'#b4c8e0', d:'#647898', b:'#f4c428', w:'#fff8c0' }, true],
    ['Phoenix Flame Armor',    420000, 22, CHEST_ARMOR, { o:'#481004', l:'#ffe060', m:'#f06418', d:'#a82008', b:'#fff8b0', w:'#ffffff' }, true],
    ['Frost Titan Plate',      290000, 23, CHEST_ARMOR, { o:'#103050', l:'#e8fbff', m:'#58b8f0', d:'#246ca8', b:'#ffffff', w:'#c8f4ff' }, true],
    ['Void Assassin Coat',     210000, 20, CHEST_SHIRT, { o:'#140828', l:'#9860e8', m:'#482088', d:'#241048', a:'#201038', w:'#d8a8ff', g:'#ff48c8' }, false],
    ['Golden Emperor Robe',    680000, 19, CHEST_SHIRT, { o:'#5c3804', l:'#fffce0', m:'#f4c428', d:'#b87c0c', a:'#d82848', w:'#ffffff', g:'#fff8b0' }, false],
    ['Galaxy Mage Robe',       520000, 20, CHEST_SHIRT, { o:'#101038', l:'#90b4ff', m:'#3848b8', d:'#1c2468', a:'#282878', w:'#ffe860', g:'#f4c428' }, false],
    ['Steampunk Aviator Vest', 52000,  26, CHEST_SHIRT, { o:'#2c1808', l:'#d4985c', m:'#945c28', d:'#5c3414', a:'#f4e4cc', w:'#ffffff', g:'#f4c428' }, false],
    ['Crimson Samurai Do',     185000, 24, CHEST_ARMOR, { o:'#380814', l:'#ff7084', m:'#c82038', d:'#7c1020', b:'#f4c428', w:'#fff4a8' }, true],
    ['Admiral Navy Coat',      95000,  30, CHEST_SHIRT, { o:'#0c182c', l:'#5884b8', m:'#284878', d:'#142848', a:'#ffffff', w:'#ffffff', g:'#f4c428' }, false],
    ['Neon Magenta Hoodie',    62000,  27, CHEST_SHIRT, { o:'#380c30', l:'#ffa0e8', m:'#e044b8', d:'#981c78', a:'#4c1840', w:'#ffffff', g:'#38e8ff' }, false],
    ['Ruby Monarch Armor',     340000, 24, CHEST_ARMOR, { o:'#440814', l:'#ff7890', m:'#d02040', d:'#841024', b:'#fff4a8', w:'#ffffff' }, true],
    ['Jade Dragon Gi',         145000, 25, CHEST_SHIRT, { o:'#083024', l:'#88f8cc', m:'#289c70', d:'#145c40', a:'#1c7450', w:'#ffe460', g:'#f4c428' }, false],
    ['Amber Sun Armor',        240000, 29, CHEST_ARMOR, { o:'#4c2808', l:'#ffe898', m:'#f4a434', d:'#b46414', b:'#38e0ff', w:'#ffffff' }, true],
    ['Celestial Astral Armor', 1000000,20, CHEST_ARMOR, { o:'#101438', l:'#ffffff', m:'#7898ff', d:'#3044a8', b:'#78f8ff', w:'#fff8b0' }, true],
  ];
  for (const [name, price, tint, grid, pal, isArmor] of outfitSpecs) {
    for (let copy = 0; copy < 2; copy++) {
      const id = alloc();
      const nm = copy === 0 ? name : name.replace(/^(Black|White|Cyber|Paladin|Phoenix|Frost|Void|Golden|Galaxy|Steampunk|Crimson|Admiral|Neon|Ruby|Jade|Amber|Celestial)/, 'Imperial');
      const finalName = nm === name && copy === 1 ? 'Royal ' + name : nm;
      const finalPrice = copy === 0 ? price : Math.round(price * 1.45 / 100) * 100;
      const finalPal = copy === 0 ? pal : { ...pal, m: pal.l === '#ffffff' ? pal.m : pal.l, b: '#ff50c8', g: '#fff4a8' };
      defs.push({
        id, name: finalName, slot:'shirt', cat:'wear', price: finalPrice,
        rare: Math.min(900, 160 + Math.round(finalPrice / 2200)),
        info: `Luxury ${finalName.toLowerCase()} with custom sleeves.`,
        part: [2, 4, 13, grid, finalPal],
        tint,
        isArmor,
        iconColors: [finalPal.o, finalPal.l, finalPal.m, finalPal.d],
        iconAccent: finalPal.g || finalPal.b || '#ffffff',
      });
    }
  }

  // 7. 10 Luxury Pants & 10 Luxury Boots (15k .. 450k gems)
  const legDefs = [
    ['Tuxedo Trousers',         24000, 28, ['#0c0c14','#444858','#242834','#141620'], '#f4c428'],
    ['Royal White Trousers',    38000, 21, ['#283448','#ffffff','#dce4f4','#a0b0cc'], '#f4c428'],
    ['Cyber Exo-Legs',          85000, 11, ['#0c1c28','#7898b4','#385068','#1c2838'], '#38e8ff'],
    ['Paladin Silver Greaves', 110000, 21, ['#243044','#ffffff','#b4c8e0','#647898'], '#f4c428'],
    ['Phoenix Flame Greaves',  220000, 22, ['#481004','#ffe060','#f06418','#a82008'], '#fff8b0'],
    ['Frost Crystal Greaves',  145000, 23, ['#103050','#e8fbff','#58b8f0','#246ca8'], '#ffffff'],
    ['Void Assassin Leggings', 120000, 20, ['#140828','#9860e8','#482088','#241048'], '#ff48c8'],
    ['Golden Emperor Pants',   280000, 19, ['#5c3804','#fffce0','#f4c428','#b87c0c'], '#ffffff'],
    ['Ruby Monarch Greaves',   175000, 24, ['#440814','#ff7890','#d02040','#841024'], '#fff4a8'],
    ['Celestial Astral Legs',  390000, 20, ['#101438','#ffffff','#7898ff','#3044a8'], '#78f8ff'],
  ];
  for (const [name, price, tint, cols, accent] of legDefs) {
    const id = alloc();
    defs.push({ id, name, slot:'pants', cat:'wear', price, rare: Math.min(750, 140 + Math.round(price/1500)), info:`High-status ${name.toLowerCase()}.`, pantsTint: tint, iconColors: cols, iconAccent: accent });
  }

  const bootDefs = [
    ['Tuxedo Dress Shoes',      18000, 28, ['#0c0c14','#444858','#242834','#141620'], '#f4c428'],
    ['Royal White Boots',       34000, 21, ['#283448','#ffffff','#dce4f4','#a0b0cc'], '#f4c428'],
    ['Cyber Hover Boots',       95000, 11, ['#0c1c28','#7898b4','#385068','#1c2838'], '#38e8ff'],
    ['Paladin War Boots',      115000, 21, ['#243044','#ffffff','#b4c8e0','#647898'], '#f4c428'],
    ['Phoenix Flame Boots',    240000, 22, ['#481004','#ffe060','#f06418','#a82008'], '#fff8b0'],
    ['Frost Ice Skates',       140000, 23, ['#103050','#e8fbff','#58b8f0','#246ca8'], '#ffffff'],
    ['Void Shadow Boots',      130000, 20, ['#140828','#9860e8','#482088','#241048'], '#ff48c8'],
    ['Golden Emperor Boots',   320000, 19, ['#5c3804','#fffce0','#f4c428','#b87c0c'], '#ffffff'],
    ['Jade Dragon Boots',      110000, 25, ['#083024','#88f8cc','#289c70','#145c40'], '#f4c428'],
    ['Celestial Astral Boots', 450000, 20, ['#101438','#ffffff','#7898ff','#3044a8'], '#78f8ff'],
  ];
  for (const [name, price, tint, cols, accent] of bootDefs) {
    const id = alloc();
    defs.push({ id, name, slot:'feet', cat:'wear', price, rare: Math.min(780, 150 + Math.round(price/1500)), info:`High-status ${name.toLowerCase()}.`, feetTint: tint, iconColors: cols, iconAccent: accent });
  }

  // 8. 12 Face Accessories (12k .. 350k gems)
  const faceSpecs = [
    ['Glowing Red Cyber Eyes',    65000,  320, [2, 6, ['.oo..oo.','orwrorwr','orrrorrr','.oo..oo.'], { o:'#180408', r:'#ff2838', w:'#ffffff' }]],
    ['Glowing Cyan Cyber Eyes',   75000,  340, [2, 6, ['.oo..oo.','ocwcocwc','occcoccc','.oo..oo.'], { o:'#041824', c:'#38e8ff', w:'#ffffff' }]],
    ['24K Gold Deal Shades',     145000,  420, [2, 6, ['ooooooooooooooo.','ogwwggg.ogwwggg.','ogggggg.ogggggg.','ooolggo..ooolgg.'], { o:'#5c3804', g:'#f4c428', w:'#ffffff', l:'#fff8b0' }]],
    ['Oni Fang Half-Mask',        88000,  350, [2, 9, ['.ooooooooooo.','orwrrrrrrrwro','orrrrrrrrrrro','.odddddddddo.'], { o:'#28040c', r:'#d82038', d:'#841020', w:'#ffffff' }]],
    ['Royal Rose Eyepatch',       42000,  260, [2, 5, ['oooooo........','orrrmmoooooooo','orrrro........','.oooo.........'], { o:'#380818', r:'#e03058', m:'#981838' }]],
    ['Golden Dragon Eyepatch',   115000,  390, [2, 5, ['oooooo........','ogwwggoooooooo','oggggo........','.oooo.........'], { o:'#4c2c04', g:'#f4c428', w:'#fff8b0' }]],
    ['Starry Pop Glasses',        36000,  240, [2, 5, ['.yyyyy..yyyyy.','oywyyyooywyyyo','oyyyyyooyyyyyo','.yyyyy..yyyyy.'], { o:'#1c2848', y:'#ffe448', w:'#ffffff' }]],
    ['Phoenix Flame Visor',      185000,  460, [1, 5, ['.oooooooooooooooo.','oywwyyyyyyyyyyrrro','oywyyyyyyyyyyyrrro','oyyyyyyyyyyyyyrrpo','.oooooooooooooooo.'], { o:'#481004', y:'#ffd840', w:'#ffffff', r:'#ff4818', p:'#a81808' }]],
    ['Diamond Monocle',          160000,  440, [3, 5, ['.ccccc.','cwwbbwc','cwbbbbc','cbbbbwc','.ccccc.','.....c.','.....c.'], { c:'#38d8ff', b:'#a4f4ff', w:'#ffffff' }]],
    ['Sakura Blushing Cheeks',    28000,  210, [2, 9, ['ppp......ppp','pppp....pppp'], { p:'#ff88b0' }]],
    ['Void Shadow Mask',          95000,  360, [2, 9, ['.ooooooooooo.','ovvvvvvvvvvvo','odddddddddddo','.ooooooooooo.'], { o:'#0c0818', v:'#7838c8', d:'#3c186c' }]],
    ['Celestial Third-Eye Visor',350000,  580, [1, 4, ['.......y........','.ooo..ywy..ooo..','ocwcooyyyoocwco.','occco.....occco.','.ooo.......ooo..'], { o:'#101840', c:'#38e8ff', w:'#ffffff', y:'#ffe458' }]],
  ];
  for (const [name, price, rare, [fx, fy, grid, pal]] of faceSpecs) {
    const id = alloc();
    defs.push({ id, name, slot:'face', cat:'wear', price, rare, info:`Iconic ${name.toLowerCase()}.`, part: [3, fx, fy, grid, pal], iconFromPart:true });
  }

  // 9. 24 Rare & Mythic Leash-Free Pets (including Nyan Cat + Realistic Turtle!)
  const TURTLE_BODY = [
    '.......oooooooo.......',
    '.....oollmmmmmdoo.....',
    '....olmdmmllmmmdmo....',
    '...olmdmddddddmmdmo...',
    '..olmmllmmllmmllmmmooo',
    '..oddddddddddddddoogho',
    '..obbbbbbbbbbbbbboogkw',
    '...occccccccccccooggho',
    'o..occccccccccccooooo.',
  ];
  const TURTLE_A = [
    '.ooo..ogggo..ogggo....',
    '.....oghhgo..oghhgo...',
    '.....ooooo...ooooo....',
  ];
  const TURTLE_B = [
    '.ooo...ogggo..ogggo...',
    '.......oghhgo..oghhgo.',
    '.......ooooo...ooooo..',
  ];

  const NYAN_PAL = { o:'#101420', t:'#f4c88c', p:'#ff94d8', s:'#e03088', g:'#98a0ac', l:'#dce0e8', k:'#101420', w:'#ffffff', r:'#ff7098' };
  const NYAN_BODY = [
    '...oooooooooooooo.....',
    '..ottttttttttttttto...',
    '..otpppppspppspppto...',
    '..otpppsppppppp.ooo...',
    '..otppppppspppoogglo..',
    'o.otpppspppppooggllgo.',
    'oooopppppppppogkwgkwgo',
    '.oootttttttttogggrgrgo',
    '...ooooooooooogggggggo',
    '..............ooooooo.',
  ];

  const petDefs = [
    ['Golden Dragon',   420000, 560, { o:'#5c3804', m:'#f4c428', l:'#fff8a8', d:'#b87c0c', w:'#ffffff', v:'#ff7038', e:'#ffffff', k:'#101820', r:'#dc2838' }, ['..........y..y....','.........ommmmo...','.........omekmmoo.','.........omkkmmmmo','......oo.ommlllllo','o....owvoommllooo.','oo..owwvormmro....','.omoowwvommmo.....','..ommmmmmmmllo....','...omdmmmmlllo....','....oommmllmo.....'].map(s => s.replace(/y/g, 'r')), ['.....omo.omo......','.....oo..oo.......'], ['......oo..oo......'], true, false],
    ['Void Phoenix',    680000, 640, { o:'#18082c', m:'#8c40dc', l:'#e4b4ff', d:'#481c80', w:'#ff68f0', v:'#a828a8', e:'#ffffff', k:'#101820', r:'#38e8ff' }, ['..........y..y....','.........ommmmo...','.........omekmmoo.','.........omkkmmmmo','......oo.ommlllllo','o....owvoommllooo.','oo..owwvormmro....','.omoowwvommmo.....','..ommmmmmmmllo....','...omdmmmmlllo....','....oommmllmo.....'].map(s => s.replace(/y/g, 'r')), ['.....omo.omo......','.....oo..oo.......'], ['......oo..oo......'], true, false],
    ['Cyber Drone',     185000, 440, { o:'#0c1824', m:'#385068', l:'#98b8d4', d:'#1c2c3c', c:'#38e8ff', w:'#ffffff', r:'#ff40c0' }, ['......oooooo......','....oolllllmoo....','...olmmccccmmdo...','..olmmcwwwwcmmdo..','..olmmccccccmmdo..','...olmmmmmmmmdo...','....orrrrrrrro....','.....oooooooo.....'], ['....oo......oo....','....oo......oo....'], ['.....oo....oo.....','.....oo....oo.....'], true, false],
    ['Frost Fox',       125000, 390, { o:'#183c60', m:'#7cd4fc', l:'#e8fbff', d:'#3c90d0', e:'#101820', w:'#ffffff', r:'#ff5088', t:'#ffffff' }, ['...........oooo...','..........oddmmo..','oo.......oddmmmmo.','omo......odlwemmoo','.omo.....odllmmmee','..omooooooollllloo','..ommmmmmmrrrrro..','...ommmmmmmmmlo...','...ommmmmmmmllo...','...omdllllldmlo...'], ['...omoomo.omoomo..','...omo.omo.omoomo.','...oo...oo..oo.oo.'], ['....omomo..omomo..','....omomo..omomo..','....oo.oo..oo.oo..'], false, false],
    ['Baby Unicorn',    240000, 480, { o:'#4c1848', m:'#ffffff', l:'#fff0fc', d:'#dcd0e4', e:'#241030', w:'#ffe858', r:'#ff68b8', t:'#78e8ff' }, ['..........ww......','..........oddmmo..','oo.......oddmmmmo.','omo......odtwemmoo','.omo.....odtmmmmee','..omooooooollllloo','..ommmmmmmrrrrro..','...ommmmmmmmmlo...','...ommmmmmmmllo...','...omdllllldmlo...'], ['...omoomo.omoomo..','...omo.omo.omoomo.','...oo...oo..oo.oo.'], ['....omomo..omomo..','....omomo..omomo..','....oo.oo..oo.oo..'], false, false],
    ['Ghost Kitty',     155000, 420, { o:'#202848', m:'#dce8ff', l:'#ffffff', d:'#98b0dc', e:'#58e8ff', r:'#a468f0', p:'#ffa8d0' }, ['oo.......oo...oo..','omo......omo.omo..','.omo.....ommmmmo..','.omo.....omeomeo..','.omo.....ommplmo..','..omoooooomllllo..','..ommdmmdmrrrrro..','...ommdmmdmmllo...','...ommmmmmmmllo...','...omllllllmmo....'], ['...omoomo.omomo...','...oo..oo..oo.oo..'], ['....omomo..omo....','....oo.oo..ooo....'], false, false],
    ['Emerald Slime',    65000, 320, { o:'#083018', m:'#38c860', l:'#b8ffc8', d:'#1c8038', w:'#ffffff', e:'#102018', r:'#f4c428' }, ['................','.....oooooo.....','...oommmmmmoo...','..omllmmmmmmmo..','..omlmmwemweMo..'.replace('M','m'),'.ommmmmeemeemmo.','.ommmmmmmmmmmdo.','.orrrrrrrrrrrro.','.ommmmmdddmmmdo.'], ['.oddmmmmmmmmddo.','..oooooooooooo..'], ['.omdmmmmmmmmdmo.','oddddddddddddddo','.oooooooooooooo.'], false, false],
    ['Celestial Phoenix',1500000,820, { o:'#101438', m:'#5c84ff', l:'#ffffff', d:'#2c44a8', w:'#ffe458', v:'#78f8ff', e:'#ffffff', k:'#101820', r:'#ff50c8' }, ['..........y..y....','.........ommmmo...','.........omekmmoo.','.........omkkmmmmo','......oo.ommlllllo','o....owvoommllooo.','oo..owwvormmro....','.omoowwvommmo.....','..ommmmmmmmllo....','...omdmmmmlllo....','....oommmllmo.....'].map(s => s.replace(/y/g, 'r')), ['.....omo.omo......','.....oo..oo.......'], ['......oo..oo......'], true, false],
    // 16 brand-new cool pets (771..786):
    ['Nyan Cat',        950000, 780, NYAN_PAL, NYAN_BODY, ['....oggo..oggo....','....oooo..oooo....'], ['...oggo....oggo...','...oooo....oooo...'], true, true],
    ['Realistic Turtle',180000, 410, { o:'#182010', b:'#342c18', d:'#4c4020', m:'#786834', l:'#c8ac5c', c:'#d8cca0', g:'#588444', h:'#84b464', k:'#101408', w:'#ffffff' }, TURTLE_BODY, TURTLE_A, TURTLE_B, false, false],
    ['Golden Turtle',   620000, 610, { o:'#4c2c04', b:'#8c5808', d:'#b87c10', m:'#f4c428', l:'#fff8a8', c:'#ffe89c', g:'#28984c', h:'#68e88c', k:'#101810', w:'#ffffff' }, TURTLE_BODY, TURTLE_A, TURTLE_B, false, false],
    ['Cyber Wolf',      320000, 490, { o:'#0c1420', m:'#34445c', l:'#7c94b4', d:'#1c2838', e:'#38e8ff', w:'#ffffff', r:'#38e8ff', t:'#e8ffff' }, ['...........oooo...','..........oddmmo..','oo.......oddmmmmo.','omo......odcwemmoo','.omo.....odllmmmee','..omooooooollllloo','..ommmmmmmrrrrro..','...ommmmmmmmmlo...','...ommmmmmmmllo...','...omdllllldmlo...'].map(s => s.replace(/c/g,'e')), ['...omoomo.omoomo..','...omo.omo.omoomo.','...oo...oo..oo.oo.'], ['....omomo..omomo..','....omomo..omomo..','....oo.oo..oo.oo..'], false, false],
    ['Shadow Panther',  280000, 470, { o:'#080610', m:'#28203c', l:'#5c4880', d:'#141024', e:'#c858ff', w:'#ffffff', r:'#a468f0', p:'#f488c8' }, ['oo.......oo...oo..','omo......omo.omo..','.omo.....ommmmmo..','.omo.....omeomeo..','.omo.....ommplmo..','..omoooooomllllo..','..ommdmmdmrrrrro..','...ommdmmdmmllo...','...ommmmmmmmllo...','...omllllllmmo....'], ['...omoomo.omomo...','...oo..oo..oo.oo..'], ['....omomo..omo....','....oo.oo..ooo....'], false, false],
    ['Golden Griffin',  750000, 660, { o:'#4c2804', m:'#f4c428', l:'#fff8a8', d:'#b4780c', w:'#ffffff', v:'#e08c28', e:'#ffffff', k:'#101420', r:'#ff4058' }, ['..........y..y....','.........ommmmo...','.........omekmmoo.','.........omkkmmmmo','......oo.ommlllllo','o....owvoommllooo.','oo..owwvormmro....','.omoowwvommmo.....','..ommmmmmmmllo....','...omdmmmmlllo....','....oommmllmo.....'].map(s => s.replace(/y/g, 'r')), ['.....omo.omo......','.....oo..oo.......'], ['......oo..oo......'], true, false],
    ['Cosmic Owl',      410000, 520, { o:'#101030', m:'#384490', l:'#98b0ff', d:'#202860', e:'#101420', b:'#ffd840', r:'#ff80d0' }, ['.....ooooo...','....ommmmmo..','...ommllmllo.','...ommlelelo.','...ommllbbbb.','...omrrrrro..','..ommmlllllo.','.omdmllllllo.','.odomllllllo.','..o.omlllllo.','....ommllllo.'], ['.....bbobbo..','....bbb.bbb..'], ['....bbo.obb..','...bbb..bbb..'], true, false],
    ['Baby T-Rex',      240000, 450, { o:'#0c2c14', m:'#38a848', l:'#98ec78', d:'#1c6c28', c:'#f4f0b8', w:'#ffffff', k:'#101810' }, ['........oooooo....','.......ommmmmdo...','......ommmwkmdo...','......ommmmmmmmo..','oo....ommmddddo...','omo..ommmmo.......','.omoommmmccdo.....','..ommmmmccccdo....','...ommmmcccdo.....','....ommmccdo......'], ['.....omoo..omoo...','.....ooo....ooo...'], ['......omoo.omoo...','......ooo...ooo...'], false, false],
    ['Red Panda',       195000, 420, { o:'#341004', m:'#d85820', l:'#ffa858', d:'#8c2c0c', e:'#101018', w:'#fff8ec', r:'#482414', t:'#fff8ec' }, ['...........oooo...','..........oddmmo..','oo.......oddmmmmo.','omo......odtwemmoo','.omo.....odtmmmmee','..omooooooollllloo','..ommmmmmmrrrrro..','...ommmmmmmmmlo...','...ommmmmmmmllo...','...omdllllldmlo...'], ['...omoomo.omoomo..','...omo.omo.omoomo.','...oo...oo..oo.oo.'], ['....omomo..omomo..','....omomo..omomo..','....oo.oo..oo.oo..'], false, false],
    ['Nine-Tails Kitsune',880000,720,{ o:'#3c1824', m:'#ffffff', l:'#fff8fc', d:'#e0ccd8', e:'#f03048', w:'#ffffff', r:'#f4c428', t:'#ffd8ec' }, ['..........oooo....','.........oddmmo...','www......oddmmmmo.','wwl......odlwemmoo','.wwm.....odllmmmee','..wmoooooollllloo.','..ommmmmmmrrrrro..','...ommmmmmmmmlo...','...ommmmmmmmllo...','...omdllllldmlo...'], ['...omoomo.omoomo..','...omo.omo.omoomo.','...oo...oo..oo.oo.'], ['....omomo..omomo..','....omomo..omomo..','....oo.oo..oo.oo..'], false, false],
    ['Spark Bunny',     350000, 495, { o:'#4c3004', m:'#ffe038', l:'#fff898', d:'#d89814', e:'#14141c', w:'#ffffff', r:'#ff4058', t:'#3c2404' }, ['..tt.......tt.....','..mm.......mm.....','.ommo.....ommo....','.ommmmmooommmmo...','.ommkeommmkeommo..','.omrrmmmmmmrrmmo..','..ommmmmmmmmmmo...','...ommdmmmddmo....'], ['...omoomo.omomo...','...oo..oo..oo.oo..'], ['....omomo..omo....','....oo.oo..ooo....'], false, false],
    ['Crystal Guardian',520000, 580, { o:'#0c3858', m:'#38d8ff', l:'#ffffff', d:'#1880c0', c:'#a8f4ff', w:'#ffffff', r:'#ffe460' }, ['.......oo.........','......ollo........','.....olccmo.......','....olccwwmo......','...olccwwwwmo.....','..olccccccccdo....','...olmmmmmmddo....','....olmmmmddo.....','.....ommmdo.......','......omdo........','.......oo.........'], ['....oo......oo....','....oo......oo....'], ['.....oo....oo.....','.....oo....oo.....'], true, false],
    ['Mini Mecha Bot',  290000, 480, { o:'#1c2434', m:'#6c7c98', l:'#c8d8ec', d:'#3c4c64', c:'#38e8ff', w:'#ffffff', r:'#ff9020' }, ['......oooo........','......occo........','....ooooooooo.....','...olllllllmdo....','...olmccwwcmmdo...','...olmcccccmmdo...','...ommmmmmmmddo...','....ooooooooo.....','.....orrrrro......'], ['......orooro......','.......oooo.......'], ['......orrrro......','.......oooo.......'], true, false],
    ['Inferno Hound',   480000, 550, { o:'#200808', m:'#381818', l:'#ff8028', d:'#180c0c', e:'#ffe840', w:'#ffffff', r:'#ff3018', t:'#ffb838' }, ['...........oooo...','..........oddmmo..','oo.......oddmmmmo.','omo......odlwemmoo','.omo.....odllmmmee','..omooooooollllloo','..ommmmmmmrrrrro..','...ommmmmmmmmlo...','...ommmmmmmmllo...','...omdllllldmlo...'], ['...omoomo.omoomo..','...omo.omo.omoomo.','...oo...oo..oo.oo.'], ['....omomo..omomo..','....omomo..omomo..','....oo.oo..oo.oo..'], false, false],
    ['Celestial Koi',   440000, 530, { o:'#6c2c04', m:'#ff9820', l:'#fff4a8', d:'#c8480c', w:'#ffffff', k:'#101420', r:'#ff4058' }, ['.......ooooo......','....oollllmmmo....','..oolmmmmmmmmmdo..','oolmmmllmmmlmmwkmo','olmmmmmmmmmmmmkmdo','..oolmmmmmmmmmdo..','....oolmmmmmmdo...','.......ooooo......'], ['..oo............oo','...oo..........oo.'], ['...oo..........oo.','..oo............oo'], true, false],
    ['Astral Dragon',  1800000, 880, { o:'#0c0c34', m:'#3848b8', l:'#b8d4ff', d:'#1c246c', w:'#ffe860', v:'#ff68e8', e:'#ffffff', k:'#101820', r:'#78f8ff' }, ['..........y..y....','.........ommmmo...','.........omekmmoo.','.........omkkmmmmo','......oo.ommlllllo','o....owvoommllooo.','oo..owwvormmro....','.omoowwvommmo.....','..ommmmmmmmllo....','...omdmmmmlllo....','....oommmllmo.....'].map(s => s.replace(/y/g, 'r')), ['.....omo.omo......','.....oo..oo.......'], ['......oo..oo......'], true, true],
  ];
  for (const [name, price, rare, pal, body, a, b, fly, rainbow] of petDefs) {
    const id = alloc();
    defs.push({ id, name, slot:'pet', cat:'pet', price, rare, info: rainbow ? 'Leaves a magical rainbow trail as it moves!' : 'A loyal companion pet that follows you everywhere without a leash!', pet: { pal, body, a, b, fly, rainbow } });
  }

  // 10. 20 Brand-New Ultra-Cool Hats (Nyan Cat Hat, Realistic Turtle Hat, Flame Crown, etc.)
  const moreHats = [
    ['Nyan Cat Hat', 380000, 610, [3, 0, -9, [
      '....oooooooooooo.....',
      '...ottttttttttttto...',
      '...otpppspppspppto...',
      '...otpppppspppoooglo.',
      '...otpppsppppooggllgo',
      'o..otppppppppogkwgkwg',
      'oo.otttttttttogggrgrg',
      '..ooooooooooogggggggo',
      '.............ooooooo.',
    ], NYAN_PAL]],
    ['Realistic Turtle Hat', 145000, 440, [3, -1, -8, [
      '......oooooooo.......',
      '....oollmmmmmdoo.....',
      '...olmdmmllmmmdmo....',
      '..olmdmddddddmmdmo...',
      '.olmmllmmllmmllmmmooo',
      '.odddddddddddddddoogho',
      '.obbbbbbbbbbbbbboogkw',
      '..oooooooooooooooogho',
      '.................oooo',
    ], { o:'#182010', b:'#342c18', d:'#4c4020', m:'#786834', l:'#c8ac5c', g:'#588444', h:'#84b464', k:'#101408', w:'#ffffff' }]],
    ['Crown of Flames', 720000, 740, [3, 1, -9, [
      '..y....yy....y...',
      '.ywy..ywwy..ywy..',
      '.ryr..ryyr..ryr..',
      'orryrorryroryrro.',
      'ommmmmmmmmmmmmmo.',
      'oggggggggggggggo.',
      '.oooooooooooooo..',
    ], { o:'#3c0804', y:'#ffe448', w:'#ffffff', r:'#ff5018', m:'#d02010', g:'#f4c428' }]],
    ['Galaxy Top Hat', 260000, 520, [3, 1, -10, [
      '....oooooooooo.....',
      '...ollllylllmdo....',
      '...olmmmmmymmdo....',
      '...olyymmmmmmdo....',
      '...olmmmmmmmmdo....',
      '...occcccccccco....',
      '.ooolmmmmmmmmdooo..',
      'ollllllllllllllmdo.',
      '.oooooooooooooooo..',
    ], { o:'#0c0c2c', l:'#5c6cd8', m:'#283088', d:'#141850', c:'#78f8ff', y:'#ffe860' }]],
    ['Valkyrie Winged Helm', 490000, 650, [3, -1, -7, [
      'ww.............ww....',
      'wll...oooooo..wll....',
      'wll..olllllmdowll....',
      '.wlwolmmmmmmmdwll....',
      '..ggolmmmgggmmmdgg...',
      '..olllmmgggggmmdddo..',
      '.olmmmmmmmmmmmmmmdo..',
      '..oooooooooooooooo...',
    ], { o:'#28344c', l:'#ffffff', m:'#b8cce4', d:'#647898', g:'#f4c428', w:'#fff8d0' }]],
    ['Steampunk Goggles Hat', 115000, 410, [3, 1, -4, [
      '...ooooooooooooooo...',
      '..olllllllllllllmdo..',
      '.oggccogggggoggccog..',
      '.ogcwcogggggogcwcog..',
      '.oggccogggggoggccog..',
      '.ommmmmmmmmmmmmmddo..',
      '..oooooooooooooooo...',
    ], { o:'#3c1c08', l:'#c8844c', m:'#8c5424', d:'#5c3414', g:'#f4c428', c:'#38e8ff', w:'#ffffff' }]],
    ['Cyberpunk Visor Cap', 88000, 380, [3, -2, -3, [
      '.......ooooooooo......',
      '.....oolllllllmdo.....',
      '....olmmmmmmmmmdo.....',
      '..ooocccccccccccooo...',
      '.olllmmmmmmmmmmmmmmo..',
      '..oooooooooooooooooo..',
    ], { o:'#0c1420', l:'#404c64', m:'#202838', d:'#141824', c:'#38e8ff' }]],
    ['Neon Cat Headphones', 135000, 430, [3, 1, -4, [
      '..ooo.........ooo....',
      '.olcco.......olcco...',
      '.olccoooooooooclco...',
      'ollllllllllllllmdo...',
      'olmoooooooooooommdo..',
      '.oo...........occco..',
      '..............ocwco..',
      '...............ooo...',
    ], { o:'#180828', l:'#7c48a8', m:'#48246c', d:'#2c1444', c:'#ff48d0', w:'#ffffff' }]],
    ['Mushroom Cap', 65000, 340, [3, 0, -7, [
      '.....oooooooooo......',
      '...oollwwlllwwloo....',
      '..ollwwwllllwwwldo...',
      '.olllmmmmmmmmmmmmdo..',
      '.olmmwwmmmmmmwwmmddo.',
      '.ommmmmmmmmmmmmmmddo.',
      '..ooooooooooooooooo..',
    ], { o:'#4c0810', l:'#ff6070', m:'#e02438', d:'#9c1020', w:'#fff8f0' }]],
    ['Shark Hood', 95000, 390, [3, 1, -6, [
      '.......ooooo.........',
      '......olllmo.........',
      '....oolmmmmmdoo......',
      '..oolllllllllmdo.....',
      '.olllmmmmmmmmddo.....',
      '.olwwoooooowwmmdo....',
      '.oww........owddo....',
      '.oo..........ooo.....',
    ], { o:'#14283c', l:'#7cb0d8', m:'#487ca4', d:'#2c5478', w:'#ffffff' }]],
    ['Dino Hood', 90000, 385, [3, 1, -6, [
      '.....yy...yy...yy....',
      '....ollllllllmdo.....',
      '..oolmmmmmmmmmddo....',
      '.olllmmmmmmmmmmddo...',
      '.olwwoooooooowwmmdo..',
      '.oww..........owddo..',
      '.oo............ooo...',
    ], { o:'#0c3018', l:'#78e868', m:'#38a844', d:'#1c6c28', y:'#ffe048', w:'#ffffff' }]],
    ['Dragon Skull Helm', 640000, 710, [3, 0, -7, [
      '.gg.............gg...',
      '.gyg...oooooo..gyg...',
      '..gygoolllllmdoggo...',
      '...oolllllllllmmdo...',
      '..olllrrlllrrlmddo...',
      '..ollrrrrrrrrlmddo...',
      '...ooowwwwwwwoooo....',
    ], { o:'#2c2420', l:'#fff8ec', m:'#dcd0c0', d:'#a89c8c', g:'#e8dcc4', y:'#ffffff', r:'#ff3040', w:'#ffffff' }]],
    ['Royal Crimson Beret', 48000, 290, [3, 2, -4, [
      '......ooooooo........',
      '....oolllllmdoo......',
      '...olllmmmggmddo.....',
      '..olmmmmmmmmmmddo....',
      '...ooooooooooooo.....',
    ], { o:'#3c0814', l:'#f04864', m:'#b81c38', d:'#740c20', g:'#f4c428' }]],
    ['Detective Fedora', 55000, 310, [3, -1, -6, [
      '.....ooooooooooo.....',
      '....olllllllllmdo....',
      '....olmmmmmmmmmdo....',
      '....ogggggggggggo....',
      '.oooolmmmmmmmmmdooo..',
      'olllllllllllllllmdo..',
      '.ooooooooooooooooo...',
    ], { o:'#201814', l:'#786454', m:'#544438', d:'#382c24', g:'#f4c428' }]],
    ['Astral Witch Hat', 310000, 560, [3, -3, -11, [
      '..........oooo..........',
      '.........olllmo.........',
      '........olmmmmmo........',
      '.......olmmymmmmo.......',
      '......olmmmmmmmmdo......',
      '......oggggggggggo......',
      '..oooolllllllllmmdooo...',
      '.olllllllllllllllllmdo..',
      '..ooooooooooooooooooo...',
    ], { o:'#180c38', l:'#8c58e8', m:'#4c249c', d:'#28105c', g:'#78f8ff', y:'#ffe860' }]],
    ['Gold Fiesta Sombrero', 165000, 460, [3, -4, -7, [
      '.......oooooooo.........',
      '......olllllllmo........',
      '......olmmgggmmdo.......',
      '..oooolllgggggmmdoooo...',
      '.olllllllllllllllllmdo..',
      '.ogggggggggggggggggggo..',
      '..ooooooooooooooooooo...',
    ], { o:'#181414', l:'#4c403c', m:'#282020', d:'#141010', g:'#f4c428' }]],
    ['Emerald Archmage Hat', 275000, 535, [3, -2, -10, [
      '.........oooo..........',
      '........olllmo.........',
      '.......olmmcmmo........',
      '......olmmcwcmo........',
      '.....olmmmcccmddo......',
      '.....oggggggggggo......',
      '...ooolllllllllmmdooo..',
      '.olllllllllllllllllmdo.',
      '..ooooooooooooooooooo..',
    ], { o:'#083018', l:'#4cd878', m:'#209448', d:'#105c2c', g:'#f4c428', c:'#88ffc8', w:'#ffffff' }]],
    ['Frost Crystal Crown', 540000, 670, [3, 2, -8, [
      '..w.....w.....w..',
      '.wcw...wcw...wcw.',
      'occco.occco.occco',
      'ollllllllllllllllo',
      'ommmccmmmmccmmmmmo',
      '.oooooooooooooooo.',
    ], { o:'#103458', l:'#e8fbff', m:'#58b8f4', c:'#ffffff', w:'#c8f4ff' }]],
    ['Shadow Ninja Hood', 150000, 450, [3, 1, -2, [
      '...ooooooooooooooo...',
      '..olllllllllllllmdo..',
      '.olmmmmmmmmmmmmmddo..',
      '.olrrmmmmmmmmmmmddo..',
      '.olmoooooooooooomdo..',
      '..ommmmmmmmmmmmmddo..',
      '...oooooooooooooo....',
    ], { o:'#0c0c14', l:'#3c445c', m:'#202434', d:'#141620', r:'#ff3048' }]],
    ['Emperor Sun Crown', 1600000, 920, [3, 0, -10, [
      '..y...y...y...y...y..',
      '..ywy.ywy.ywy.ywy.y..',
      '..yyy.yyy.yyy.yyy.yy.',
      '.gyyygyyygyyygyyygyg.',
      '.glllllllllllllllllg.',
      '.gmrrrmmrrrmmrrrmmmg.',
      '..ooooooooooooooooo..',
    ], { o:'#5c3004', g:'#f4c428', l:'#fffce0', m:'#e0a018', y:'#ffe448', w:'#ffffff', r:'#ff3048' }]],
  ];
  for (const [name, price, rare, part] of moreHats) {
    const id = alloc();
    defs.push({ id, name, slot:'head', cat:'hair', price, rare, info:`Collector's ${name.toLowerCase()}.`, part, iconFromPart:true });
  }

  // Diamond Flashaxe (ID 807, preserves all existing luxury IDs 278..806)
  {
    const id = alloc();
    defs.push({
      id,
      name: 'Diamond Flashaxe',
      slot: 'hand',
      cat: 'one',
      price: 1200000,
      rare: 750,
      power: 7,
      info: 'Crystal lightning double-axe. Breaks blocks 7x faster and throws stars!',
      part: makeFlashaxe({ o:'#0a2a48', w:'#ffffff', c:'#64f8ff', l:'#b8ffff', m:'#28b0f0', g:'#ffe050', d:'#307098' }),
      iconFromPart: true,
    });
  }

  return { defs, extraDyes: EXTRA_DYES };
}

function buildLuxuryAssets(helpers) {
  const { img, rows, crop, icon, rep, BOOT, PANTS, trousers } = helpers;
  const { defs, extraDyes } = getLuxuryDefs();
  const parts = {};
  const icons = {};
  const petSprites = {};
  const SHIRT_MASK = ['....##....##....','..#####..#####..','.##############.',...rep('################', 2),'####.######.####','.##.########.##.',...rep('...##########...', 6)];
  const ARMOR_MASK = ['.####......####.','######....######',...rep('################', 2),'##.##########.##',...rep('...##########...', 5),...rep('....########....', 2)];

  for (const d of defs) {
    const pName = 'lx_' + d.id;
    if (d.part) {
      parts[pName] = d.part;
      d.partName = pName;
      if (d.iconFromPart) {
        icons['gear_' + d.id] = crop(rows(d.part[3], d.part[4]));
      }
    }
    if (d.wingNear) {
      parts[d.wingStem + '_near'] = d.wingNear;
      parts[d.wingStem + '_far']  = d.wingFar;
      const a = crop(rows(d.wingIcon.farGrid, d.wingIcon.pal));
      const b = crop(rows(d.wingIcon.nearGrid, d.wingIcon.pal));
      const w = a.w + b.w + 2, h = Math.max(a.h, b.h), buf = new Uint8ClampedArray(w * h * 4);
      for (const [im, ox] of [[a, 0], [b, a.w + 2]]) {
        for (let y = 0; y < im.h; y++) buf.set(im.d.subarray(y * im.w * 4, (y + 1) * im.w * 4), ((y + h - im.h) * w + ox) * 4);
      }
      icons['gear_' + d.id] = { w, h, d: buf };
    }
    if (d.slot === 'shirt') {
      const mask = d.isArmor ? ARMOR_MASK : SHIRT_MASK;
      const acc = d.iconAccent;
      icons['gear_' + d.id] = icon(mask, d.iconColors, (x, y) => d.isArmor ? ((x === 7 || x === 8) && (y === 4 || y === 5) ? acc : null) : (y === 8 && x > 3 && x < 12 ? acc : null));
    }
    if (d.slot === 'pants') {
      icons['gear_' + d.id] = icon(PANTS, d.iconColors, trousers(d.iconColors[3], d.iconAccent, d.iconColors[1]));
    }
    if (d.slot === 'feet') {
      icons['gear_' + d.id] = icon(BOOT, d.iconColors, (x, y) => y === 7 ? d.iconAccent : y === 2 && (x === 4 || x === 11) ? d.iconAccent : null);
    }
    if (d.pet) {
      const { pal, body, a, b } = d.pet;
      const legs = k => crop(rows([...body, ...k], pal));
      petSprites[`pet_${d.id}_0`] = legs(a);
      petSprites[`pet_${d.id}_1`] = legs(b);
      icons['gear_' + d.id] = petSprites[`pet_${d.id}_0`];
    }
  }

  return { defs, extraDyes, parts, icons, petSprites };
}

module.exports = { EXTRA_DYES, getLuxuryDefs, buildLuxuryAssets };
