// 51 handcrafted pixel-art hairstyles, hats, capes, wings, outfits, pants, boots, and face gear (IDs 227..277).
// Exports { PARTS, ICONS, DYE_ROWS } consumed by src/items_cpp.js.

const DYE_ROWS = [
  ['#2c1454','#44287c','#5c34a0','#8450d0','#b88cf4'], // 5: purple hoodie
  ['#6c3c08','#985c0c','#c07c10','#f4bc2c','#fff4a8'], // 6: gold armor
  ['#6c3c08','#985c0c','#c07c10','#f4bc2c','#fff4a8'], // 7: gold pants
  ['#5c1004','#8c200c','#c83810','#f87024','#ffd048'], // 8: flame boots
  ['#141620','#242838','#383e54','#545c78','#7c86a4'], // 9: obsidian / black jacket & cargo
  ['#4c0c18','#7c182c','#b0243c','#e03850','#ff7c8c'], // 10: crimson varsity
  ['#102838','#18445c','#206c8c','#30b8d8','#8cf4ff'], // 11: cyber techwear / neon sneakers
  ['#181c38','#283058','#3c4880','#586cb0','#94acdc'], // 12: ninja gi & shadow pants
  ['#384458','#5c6c84','#8498b4','#b8cce4','#eef6ff'], // 13: silver knight armor & greaves
  ['#1c0820','#3c1438','#64204c','#9c2c60','#ec5078'], // 14: shadow demon
  ['#142050','#203480','#3050b0','#4c78d8','#98c0ff'], // 15: wizard robe
  ['#68183c','#a02c5c','#d44c80','#f888b0','#ffd0e4'], // 16: sakura kimono
  ['#18483c','#287460','#40a88c','#78e0c0','#c4fff0'], // 17: mint sweater
  ['#0c3820','#185c38','#288854','#48c07c','#98f4b8'], // 18: emerald tunic
];

// Hairstyles on bone 3 (head is x=2..18, y=1..16, eyes at y=6..10, facing left)
const HAIR_PAL = {
  blonde: { o:'#5c3808', l:'#fff4a0', m:'#f4c83c', d:'#c88c14' },
  red:    { o:'#4c0c14', l:'#ff808c', m:'#dc2c44', d:'#98182c' },
  black:  { o:'#0c0c14', l:'#4c546c', m:'#282c3c', d:'#181a24' },
  brown:  { o:'#341808', l:'#b87444', m:'#844c28', d:'#5c3018' },
  pink:   { o:'#681c3c', l:'#ffd0e4', m:'#f488b4', d:'#c85084' },
  ice:    { o:'#183c60', l:'#e0f8ff', m:'#7cd4fc', d:'#3c98d8' },
  ash:    { o:'#443830', l:'#ece0c8', m:'#c4b498', d:'#8c7c64' },
  cyan:   { o:'#0c3448', l:'#b4ffff', m:'#38e0f4', d:'#1898b8' },
  green:  { o:'#0c381c', l:'#9cf8a4', m:'#38c058', d:'#1c8038' },
  violet: { o:'#2c104c', l:'#e0a8ff', m:'#9854e0', d:'#602ca0' },
  afro:   { o:'#140c08', l:'#5c3c2c', m:'#3c2418', d:'#281810' },
  navy:   { o:'#0c1430', l:'#6c8ce0', m:'#3450a4', d:'#1c2c6c' },
  silver: { o:'#3c485c', l:'#ffffff', m:'#d0dce8', d:'#94a8c0' },
  neon:   { o:'#4c0c3c', l:'#ffb4f8', m:'#f044c8', d:'#a41c84' },
};

const SPIKY = [
  '.....oo....oo....oo..',
  '....ollo..ollo..ollo.',
  '...olmmoollmmoollmmo.',
  '..olmmmmmmmmmmmmmmmdo',
  '.olmmmmllmmmmllmmmmdo',
  'olmmmdolmmmdolmmmmddo',
  'ommmdo.ommdo.ommmmddo',
  'omddo.........ommmddo',
  '.ooo...........ommddo',
  '...............ommddo',
  '................omddo',
  '................omdo.',
  '.................ooo.',
];

const LONG_FLOW = [
  '.....ooooooooooooo...',
  '...oolllllllllllmdo..',
  '..olllmmmmmmmmmmddo..',
  '.ollmmmmmmmmmmmmddo..',
  'ollmddommmmmmmmmdddo.',
  'olmdo..ommmmmmmmdddo.',
  'omdo....ommmmmmmdddo.',
  'ooo......ommmmmmdddo.',
  '..........ommmmmdddo.',
  '..........ommmmddddo.',
  '..........ommmmddddo.',
  '..........ommmmddddo.',
  '...........ommmdddo..',
  '...........ommmddo...',
  '............ommdo....',
  '.............ooo.....',
];

const CURTAINS = [
  '....ooooooooooooo....',
  '..oolllllmmllllmdoo..',
  '.olllmmmmddmmmmmmddo.',
  'ollmmmmdo..olmmmmdddo',
  'olmmmdo......ommmmddo',
  'ommmdo........ommmddo',
  'omddo..........ommddo',
  'omdo............omddo',
  '.oo..............omdo',
  '..................ooo',
];

const BOB = [
  '...ooooooooooooo....',
  '..olllllmmmmmmmmdo..',
  '.ollmmmmmmmmmmmmddo.',
  'olmmmmmmmmmmmmmmdddo',
  'olmmmdommmmmmmmmdddo',
  'ommmmdo..ommmmmmdddo',
  'ommmddo...ommmmmdddo',
  'ommddo.....ommmmddo.',
  '.oooo.......ommmddo.',
  '.............oooo...',
];

const PONY = [
  '...oooooooooooo.......',
  '..ollllmmmmmmmmdo.....',
  '.ollmmmmmmmmmmmmddooo.',
  'olmmmddommmmmmmmdollo.',
  'ommdo...ommmmmmdollmmo',
  '.ooo.....ommmmddolmmmd',
  '..........ommmmdolmmmd',
  '...........ooooolmmmdd',
  '................ommddo',
  '................ommddo',
  '.................omddo',
  '..................ooo.',
];

const TWINTAILS = [
  '....oooooooooooo.....',
  '..oollllmmmmmmmmdo...',
  '.ollmmmmmmmmmmmmddo..',
  'olmmmddommmmmmmmdddo.',
  'ommdo...ommmmmmmdddo.',
  'olmo.....ommmmmmddomo',
  'olmo......ommmmmddolmo',
  'ommo.......oooo..olmdo',
  'omdo.............omddo',
  'omdo.............ommdo',
  '.oo...............omdo',
  '...................ooo',
];

const AFRO = [
  '...ooooooooooooooo...',
  '.oolllllmmmmmmmmmmdoo',
  'olllmmmmmmmmmmmmmmdmo',
  'ollmmmmllmmmmmmmmlmdo',
  'olmmmmmmmmmmmmmmmmddo',
  'olmmmmdmmmmmmmmmmmddo',
  'olmmmdo..oooooooooood',
  'ommmdo........ommmddo',
  'omddo..........ommddo',
  '.ooo............oooo.',
];

const POMP = [
  '.oooooooooooo........',
  'olllllllllllmdoo.....',
  'olmmmmmmmmmmmmddoo...',
  'olmmmmmmmmmmmmmdddo..',
  'ommddddmmmmmmmmmddo..',
  '.oooooooommmmmmmddo..',
  '.........ommmmmmddo..',
  '..........ommmmmddo..',
  '..........ommmmddo...',
  '...........ommmmdo...',
  '............ooooo....',
];

const SHAG = [
  '....ooooooooooooo....',
  '..oollllmmmmmmmmdo...',
  '.ollllmmmmmmmmmmddo..',
  'olmmmdolmmmdolmmdddo.',
  'ommmdo.ommdo.ommmddo.',
  '.omdo...ooo..ommmddo.',
  '.............ommdddo.',
  '..............ommddo.',
  '...............ommdo.',
  '................ooo..',
];

const MOHAWK = [
  '......ooooooo........',
  '.....olllllmdo.......',
  '....ollmmmmddo.......',
  '....olmmmmmddo.......',
  '...oolmmmmmdo........',
  '..olllmmmmmdo........',
  '..olmmmmmmddo........',
  '..ommddddmddo........',
  '...oooo.ommdo........',
  '........omddo........',
  '.........omdo........',
  '..........oo.........',
];

// Hats (bone 3)
const HATS = {
  ninja_band: [3, 1, 2, [
    '..oooooooooooooo.....',
    '.olllllllllllllmooooo',
    'oabbbbbbbbabbbbmddddo',
    'oawwwwwwwaommmmmdddo.',
    '.ooooooooo.oooooooo..',
    '................olmdo',
    '.................omdo',
  ], { o:'#101018', l:'#40485c', m:'#282c38', d:'#181a24', a:'#8894a8', b:'#d8e4f0', w:'#e03048' }],

  wizard_hat: [3, -2, -10, [
    '.........oooo..........',
    '........olllmo.........',
    '.......olmmmmmo........',
    '......olmmymmmmo.......',
    '......olmmmmmmmdo......',
    '.....olmmmmmmymddo.....',
    '.....ogggggggggggo.....',
    '...ooolllllllllmmdooo..',
    '..olllmmmmmmmmmmmmmmdo.',
    '.olmmmmmmmmmmmmmmmmmddo',
    '..oooooooooooooooooooo.',
  ], { o:'#101430', l:'#4c74d8', m:'#2c4ca4', d:'#1c2c6c', g:'#f4c428', y:'#fff4a0' }],

  samurai: [3, -2, -8, [
    '.gg.............gg.....',
    '.gyg....ooooo..gyg.....',
    '..gyg..ollllmdoggg.....',
    '...gyoolmmmmmdoggo.....',
    '...oolllllllllmmdo.....',
    '..olllmmmmmmmmmdddo....',
    '.olmmmmmmmmmmmmmdddo...',
    'ogggggggggggggggggggo..',
    '.ooooooo......ooooooo..',
  ], { o:'#2c0810', l:'#e04458', m:'#b02038', d:'#741020', g:'#f4bc2c', y:'#fff4a0' }],

  cat_beanie: [3, 2, -4, [
    '..ooo........ooo....',
    '.olpmo......olpmo...',
    '.olppmooooooolppmo..',
    'olllllllllllllllmdo.',
    'olmmmmmmmmmmmmmmddo.',
    'olmmmmmmmmmmmmmmddo.',
    'owwwwwwwwwwwwwwwwwo.',
    '.ooooooooooooooooo..',
  ], { o:'#4c1430', l:'#ffacc8', m:'#f474a4', d:'#c84878', p:'#ff6894', w:'#fff4f8' }],

  viking: [3, -1, -7, [
    '.ww.............ww.....',
    'wllw...oooooo..wllw....',
    'wllw.oolllllmdowllw....',
    '.wlloolmmmmmmmdwllw....',
    '..ggolmmmgggmmmdggo....',
    '..olllmmgggggmmdddo....',
    '.olmmmmmmmmmmmmmdddo...',
    '..ooooooooooooooooo....',
  ], { o:'#202838', l:'#c8d8ec', m:'#889cb4', d:'#546880', g:'#f0b828', w:'#fff8e0' }],

  cowboy: [3, -3, -5, [
    '.....ooooo..ooooo......',
    '....ollllloollllmdo....',
    '....olmmmmmmmmmmddo....',
    '....olggggggggggddo....',
    '.oooolmmmmmmmmmmddoooo.',
    'olllllllllllllllllllmmo',
    '.ooooooooooooooooooooo.',
  ], { o:'#3c1808', l:'#c8844c', m:'#9c5c2c', d:'#6c3c18', g:'#f4c428' }],

  halo: [3, 2, -7, [
    '...ooooooooooo...',
    '.ooywwwwwwwwwyoo.',
    'oywyyyyyyyyyyywyo',
    '.ooyyyyyyyyyyyoo.',
    '...ooooooooooo...',
  ], { o:'#8c5808', y:'#ffd840', w:'#fffce0' }],

  horns: [3, 2, -5, [
    'oo.............oo.',
    'olo...........olo.',
    '.olmo........olmo.',
    '.ommdo......ommdo.',
    '..omddo....omddo..',
    '...oooo....oooo...',
  ], { o:'#2c040c', l:'#ff6454', m:'#d82838', d:'#8c1020' }],
};

// Capes (bone 2, x=5, y=13, pivot [8, 14])
const CAPE_SHAPE = [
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

const STAR_CAPE = [
  '.ggggggggggg....',
  'oglllmmmmmddo...',
  'oglllymmmmmdo...',
  'ollllmmmmmmddo..',
  'olllmmmyymmmddo.',
  'olllmmmmmmmmddo.',
  'olllymmmmmmdmmdo',
  'olllmmlmmmdmmddo',
  'olllmmmyyydmmddo',
  'olllmmlmmmdmmddo',
  'olllmmlmmmdmmddo',
  'olllmmymmmmdmddo',
  'olllmmlmmmdmmddo',
  'ollllmmmmmdmmddo',
  'olllmmlmmmdmmddo',
  '.ogggggggggggggo',
  '..ooooooooooooo.',
];

const CAPES = {
  cape_crimson:   [CAPE_SHAPE, { o:'#3c0814', l:'#ff7084', m:'#d4243c', d:'#8c1024', g:'#f4cc48' }],
  cape_shadow:    [CAPE_SHAPE, { o:'#0c0818', l:'#5c487c', m:'#28203c', d:'#181028', g:'#a468f0' }],
  cape_frost:     [CAPE_SHAPE, { o:'#103050', l:'#b8f0ff', m:'#48ace8', d:'#246ca8', g:'#e8f8ff' }],
  cape_phoenix:   [CAPE_SHAPE, { o:'#4c1004', l:'#ffd050', m:'#f46c20', d:'#b8280c', g:'#fff498' }],
  cape_sakura:    [CAPE_SHAPE, { o:'#5c183c', l:'#ffd8ec', m:'#f484b4', d:'#c44880', g:'#fff4f8' }],
  cape_starlight: [STAR_CAPE,  { o:'#101438', l:'#5c74d0', m:'#2c3c94', d:'#1c2460', g:'#f4cc48', y:'#fff8a8' }],
};

// Custom winged jet/fairy/butterfly/shadow wings
const JET_WING = [
  '..................',
  '....ooooo.........',
  '...ollllmoooo.....',
  '..olmmmmmmllmooo..',
  '..olmmmmmmmmmmllo.',
  '.olmmccmmmmccccmdo',
  '.olmcwwcmmcwwwwcdo',
  '.olmmccmmmmccccmdo',
  '.olmmmmmmmmmmmddo.',
  '..olmmmmmmmmddoo..',
  '..olmmmcccmmdo....',
  '...olmmcwwcdo.....',
  '...olmmcccddo.....',
  '....olmmmddo......',
  '....olmmddo.......',
  '.....ommdo........',
  '.....omdo.........',
  '......oo..........',
];

const FAIRY_WING = [
  '..................',
  '.......oooo.......',
  '.....oollllmo.....',
  '....olllmmmmmo....',
  '...olmmwwmmmmdo...',
  '..olmmwwwwmmmdo...',
  '..olmmmmmmmmddo...',
  '..olmmmmmmmddo....',
  '...ommmmmmddo.....',
  '....ommmmddo......',
  '...oollllmdo......',
  '..olllmmmmddo.....',
  '.olmmwwmmmddo.....',
  '.olmmmmmmddo......',
  '..olmmmmddo.......',
  '...ommmddo........',
  '....omddo.........',
  '.....ooo..........',
];

// Outfits / Chest overlays (bone 2, x=4, y=13, w=13, h=11)
const CHESTS = {
  jacket_black: ['..oooooooooo.', '.olllmmmmmddo', '.olmwwaawwmmd', '.olmmaaaawmmd', '..ommaaawmmo.', '..ommaaawmmo.', '..ommaaawmmo.', '..oddddddddo.', '..ommmammmmo.', '..oddddddddo.', '...ommmmmmo..', { o:'#10121c', l:'#687290', m:'#383e54', d:'#202434', a:'#e8f0f8', w:'#ffffff' }],
  varsity_red:  ['..oooooooooo.', '.olllmmmmmddo', '.olmmaaaawmmd', '.olmmaaaawmmd', '..ommaaawmmo.', '..ommmgggmmo.', '..ommaaawmmo.', '..owwwwwwwwo.', '..ommmammmmo.', '..owwwwwwwwo.', '...ommmmmmo..', { o:'#4c0c18', l:'#ff7c8c', m:'#d8243c', d:'#941024', a:'#fff4e4', w:'#ffffff', g:'#f4c428' }],
  cyber_suit:   ['..oooooooooo.', '.olllmmmmmddo', '.olmmcccccmmd', '.olmcwwwwcmmd', '..omccccccmo.', '..ommmccmmmo.', '..ommmccmmmo.', '..occcccccco.', '..ommmccmmmo.', '..occcccccco.', '...ommmmmmo..', { o:'#0c1824', l:'#445c78', m:'#203044', d:'#141c2c', c:'#38e8ff', w:'#e8ffff' }],
  ninja_gi:     ['..oooooooooo.', '.olllmmmmmddo', '.olmmddmmmmdo', '.olmmmddmmmdo', '..ommmmddmmo.', '..orrrrrrrro.', '..ommmmmmmmo.', '..orrrrrrrro.', '..ommmrmmmmo.', '..oddddddddo.', '...ommmmmmo..', { o:'#101428', l:'#485894', m:'#283460', d:'#182040', r:'#dc2c44' }],
  knight_armor: ['.oooo...oooo.', 'olllmo.ollmdo', 'ollmmmmmmmmdo', '.ommmmmmmmdo.', '.olmmwbmmmdo.', '.olmmbbmmmdo.', '.olmmmmmmmdo.', '.oddddddddo..', '.ollmmmmmdo..', '.oddddddddo..', '..ollmmmdo...', { o:'#2c384c', l:'#eef6ff', m:'#a4b8d0', d:'#607490', b:'#3898f0', w:'#d8f4ff' }],
  demon_armor:  ['.oooo...oooo.', 'olllmo.ollmdo', 'ollmmmmmmmmdo', '.ommmmmmmmdo.', '.olmmwrmmmdo.', '.olmmrrmmmdo.', '.olmmmmmmmdo.', '.orrrrrrrro..', '.ollmmmmmdo..', '.oddddddddo..', '..ollmmmdo...', { o:'#140818', l:'#6c446c', m:'#38203c', d:'#201024', r:'#ff3858', w:'#ffd0d8' }],
  wizard_robe:  ['..oooooooooo.', '.olllmmmmmddo', '.olmmgggggmmd', '.olmmmggmmmmd', '..ommmggmmmo.', '..oggggggggo.', '..ommmggmmmo.', '..ommmggmmmo.', '..ommmggmmmo.', '..oggggggggo.', '...ommmmmmo..', { o:'#101840', l:'#6c94f0', m:'#3454b4', d:'#1c3078', g:'#f4c428' }],
  kimono_sakura:['..oooooooooo.', '.olllmmmmmddo', '.olmmwwmmmmdo', '.olmmmwwmmmdo', '..ommmmwwmmo.', '..oggggggggo.', '..oggggggggo.', '..ommmmmmmmo.', '..ommmmmmmmo.', '..oddddddddo.', '...ommmmmmo..', { o:'#5c1438', l:'#ffd8ec', m:'#f480b0', d:'#c04478', w:'#fff8fc', g:'#f4c428' }],
  mint_sweater: ['..oooooooooo.', '.olllmmmmmddo', '.olllmmmmmddo', '.olmmmmmmmddo', '..ommmmmmmmo.', '..olllmmllmo.', '..ommmmmmmmo.', '..olllmmllmo.', '..ommmmmmmmo.', '..oddddddddo.', '...ommmmmmo..', { o:'#144438', l:'#c8fff0', m:'#68dcb8', d:'#309c7c' }],
  emerald_tunic:['..oooooooooo.', '.olllmmmmmddo', '.olmmmmmmmmdo', '.olmmggggmmdo', '..ommmmmmmmo.', '..oggggggggo.', '..ommmggmmmo.', '..ommmmmmmmo.', '..ommmmmmmmo.', '..oddddddddo.', '...ommmmmmo..', { o:'#0c341c', l:'#9cf8b4', m:'#38b468', d:'#1c7440', g:'#f4c428' }],
};

// Face accessories (bone 3)
const FACES = {
  ninja_mask: [3, 2, 9, [
    '.ooooooooooo.',
    'olllllllllmdo',
    'ommmmmmmmmmdo',
    'oddddddddddo.',
    '.oooooooooo..',
  ], { o:'#0c0e18', l:'#404860', m:'#242838', d:'#141824' }],
  monocle: [3, 3, 5, [
    '.ggggg.',
    'gwwccwg',
    'gwccccg',
    'gcccwcg',
    '.ggggg.',
    '.....g.',
    '.....g.',
  ], { g:'#e8b020', c:'#a4ecff', w:'#ffffff' }],
  heart_glasses: [3, 2, 5, [
    '.oo.oo..oo.oo.',
    'olplploolplplo',
    'opppppoopppppo',
    '.opppoooooppp.',
    '..opo.....opo.',
    '...o.......o..',
  ], { o:'#4c0c24', p:'#ff5088', l:'#ffc0d8' }],
};

function makeHairParts() {
  const specs = [
    [227, 'hair_blonde',   SPIKY,     HAIR_PAL.blonde,   2, -4],
    [228, 'hair_red',      SPIKY,     HAIR_PAL.red,      2, -4],
    [229, 'hair_black',    SPIKY,     HAIR_PAL.black,    2, -4],
    [230, 'hair_brown',    LONG_FLOW, HAIR_PAL.brown,    2,  0],
    [231, 'hair_sakura',   LONG_FLOW, HAIR_PAL.pink,     2,  0],
    [232, 'hair_frost',    LONG_FLOW, HAIR_PAL.ice,      2,  0],
    [233, 'hair_curtains', CURTAINS,  HAIR_PAL.ash,      1,  0],
    [234, 'hair_cyberbob', BOB,       HAIR_PAL.cyan,     2,  0],
    [235, 'hair_ponytail', PONY,      HAIR_PAL.green,    2,  0],
    [236, 'hair_twintail', TWINTAILS, HAIR_PAL.violet,   1,  0],
    [237, 'hair_afro',     AFRO,      HAIR_PAL.afro,     1, -2],
    [238, 'hair_pomp',     POMP,      HAIR_PAL.navy,    -1, -3],
    [239, 'hair_shag',     SHAG,      HAIR_PAL.silver,   2,  0],
    [240, 'hair_mohawk',   MOHAWK,    HAIR_PAL.neon,     2, -6],
  ];
  const out = {};
  for (const [id, name, grid, pal, x, y] of specs) {
    out[name] = [3, x, y, grid, pal];
  }
  return { out, specs };
}

function buildGearAssets(helpers) {
  const { img, rows, crop, icon, rep, BOOT, PANTS, trousers } = helpers;
  const parts = {};
  const icons = {};

  // 1. Hairstyles 227..240
  const { out: hairParts, specs: hairSpecs } = makeHairParts();
  Object.assign(parts, hairParts);
  for (const [id, name, grid, pal] of hairSpecs) {
    icons['gear_' + id] = crop(rows(grid, pal));
  }

  // 2. Hats 241..248
  const hatIds = [
    [241, 'ninja_band'], [242, 'wizard_hat'], [243, 'samurai'], [244, 'cat_beanie'],
    [245, 'viking'], [246, 'cowboy'], [247, 'halo'], [248, 'horns'],
  ];
  for (const [id, name] of hatIds) {
    parts[name] = HATS[name];
    icons['gear_' + id] = crop(rows(HATS[name][3], HATS[name][4]));
  }

  // 3. Capes 249..254
  const capeIds = [
    [249, 'cape_crimson'], [250, 'cape_shadow'], [251, 'cape_frost'],
    [252, 'cape_phoenix'], [253, 'cape_sakura'], [254, 'cape_starlight'],
  ];
  for (const [id, name] of capeIds) {
    const [grid, pal] = CAPES[name];
    parts[name] = [2, 5, 13, grid, pal, [8, 14]];
    icons['gear_' + id] = crop(rows(grid, pal));
  }

  // 4. Wings 255..258 (near + far halves)
  const wingSpecs = [
    [255, 'jetwing',   JET_WING,   { o:'#101c2c', l:'#4c6484', m:'#283850', d:'#182438', c:'#38e8ff', w:'#e8ffff' }],
    [256, 'bflywing',  FAIRY_WING, { o:'#3c0c3c', l:'#ff98f0', m:'#e044c0', d:'#982088', w:'#fff0fc' }],
    [257, 'shadwing',  JET_WING,   { o:'#180828', l:'#8c4ce0', m:'#4c2488', d:'#2c1454', c:'#c888ff', w:'#f4e4ff' }],
    [258, 'fairywing', FAIRY_WING, { o:'#10443c', l:'#b8fff0', m:'#4ce0c0', d:'#209c84', w:'#ffffff' }],
  ];
  for (const [id, stem, nearGrid, pal] of wingSpecs) {
    const farGrid = nearGrid.map(s => [...s].reverse().join(''));
    parts[stem + '_near'] = [2, 13, 0, nearGrid, pal, [15, 10], 1];
    parts[stem + '_far']  = [2, -7, 0, farGrid,  pal, [7, 10], -1];
    const a = crop(rows(farGrid, pal)), b = crop(rows(nearGrid, pal));
    const w = a.w + b.w + 2, h = Math.max(a.h, b.h), d = new Uint8ClampedArray(w * h * 4);
    for (const [im, ox] of [[a, 0], [b, a.w + 2]]) {
      for (let y = 0; y < im.h; y++) d.set(im.d.subarray(y * im.w * 4, (y + 1) * im.w * 4), ((y + h - im.h) * w + ox) * 4);
    }
    icons['gear_' + id] = { w, h, d };
  }

  // 5. Shirts / Outfits 259..268
  const SHIRT_MASK = ['....##....##....','..#####..#####..','.##############.',...rep('################', 2),'####.######.####','.##.########.##.',...rep('...##########...', 6)];
  const ARMOR_MASK = ['.####......####.','######....######',...rep('################', 2),'##.##########.##',...rep('...##########...', 5),...rep('....########....', 2)];
  const chestIds = [
    [259, 'jacket_black',  SHIRT_MASK, ['#10121c','#687290','#383e54','#202434'], (x, y) => x > 6 && x < 9 && y > 1 ? '#e8f0f8' : null],
    [260, 'varsity_red',   SHIRT_MASK, ['#4c0c18','#ff7c8c','#d8243c','#941024'], (x, y) => (x < 3 || x > 12) && y < 6 ? '#fff4e4' : y === 8 && x > 3 && x < 12 ? '#ffffff' : null],
    [261, 'cyber_suit',    SHIRT_MASK, ['#0c1824','#445c78','#203044','#141c2c'], (x, y) => (y === 3 || y === 8) && x > 4 && x < 11 ? '#38e8ff' : null],
    [262, 'ninja_gi',      SHIRT_MASK, ['#101428','#485894','#283460','#182040'], (x, y) => y === 8 && x > 2 && x < 13 ? '#dc2c44' : null],
    [263, 'knight_armor',  ARMOR_MASK, ['#2c384c','#eef6ff','#a4b8d0','#607490'], (x, y) => (x === 7 || x === 8) && (y === 4 || y === 5) ? '#3898f0' : null],
    [264, 'demon_armor',   ARMOR_MASK, ['#140818','#6c446c','#38203c','#201024'], (x, y) => (x === 7 || x === 8) && (y === 4 || y === 5) ? '#ff3858' : null],
    [265, 'wizard_robe',   SHIRT_MASK, ['#101840','#6c94f0','#3454b4','#1c3078'], (x, y) => (y === 8 || x === 7 || x === 8) && x > 2 && x < 13 ? '#f4c428' : null],
    [266, 'kimono_sakura', SHIRT_MASK, ['#5c1438','#ffd8ec','#f480b0','#c04478'], (x, y) => (y === 7 || y === 8) && x > 2 && x < 13 ? '#f4c428' : null],
    [267, 'mint_sweater',  SHIRT_MASK, ['#144438','#c8fff0','#68dcb8','#309c7c'], (x, y) => y === 2 && x > 5 && x < 10 ? '#c8fff0' : null],
    [268, 'emerald_tunic', SHIRT_MASK, ['#0c341c','#9cf8b4','#38b468','#1c7440'], (x, y) => y === 8 && x > 2 && x < 13 ? '#f4c428' : null],
  ];
  for (const [id, name, mask, cols, detail] of chestIds) {
    const arr = CHESTS[name];
    parts[name] = [2, 4, 13, arr.slice(0, -1), arr[arr.length - 1]];
    icons['gear_' + id] = icon(mask, cols, detail);
  }

  // 6. Pants 269..271 & Boots 272..274
  icons.gear_269 = icon(PANTS, ['#10121c','#687290','#383e54','#202434'], trousers('#282c38', '#98a4bc', '#687290'));
  icons.gear_270 = icon(PANTS, ['#101428','#485894','#283460','#182040'], trousers('#dc2c44', '#f4c428', '#485894'));
  icons.gear_271 = icon(PANTS, ['#2c384c','#eef6ff','#a4b8d0','#607490'], trousers('#607490', '#3898f0', '#eef6ff'));

  icons.gear_272 = icon(BOOT, ['#0c1824','#445c78','#203044','#141c2c'], (x, y) => y === 7 ? '#38e8ff' : y === 4 && (x === 4 || x === 11) ? '#38e8ff' : null);
  icons.gear_273 = icon(BOOT, ['#140818','#6c446c','#38203c','#201024'], (x, y) => y === 7 ? '#ff3858' : y === 0 ? '#a468f0' : null);
  icons.gear_274 = icon(BOOT, ['#2c384c','#eef6ff','#a4b8d0','#607490'], (x, y) => y === 7 ? '#384458' : y === 2 && (x === 4 || x === 11) ? '#3898f0' : null);

  // 7. Face accessories 275..277
  for (const [id, name] of [[275, 'ninja_mask'], [276, 'monocle'], [277, 'heart_glasses']]) {
    parts[name] = FACES[name];
    icons['gear_' + id] = crop(rows(FACES[name][3], FACES[name][4]));
  }

  return { parts, icons };
}

module.exports = { DYE_ROWS, buildGearAssets };
