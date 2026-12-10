--[[--
	Basic Types & Centralized Roster Layout
]]

Team = {
    Akatsuki    = 'Akatsuki',
    Konoha      = 'Konoha'
}

local _None = 'None'

-- 6 pages x 24 slots (3 rows x 8 cols: left 4 + right 4).
-- Empty slots use 'None' and display the '?' card (None_select.png).
ns.CharactersLayout = {
    -- Page 1: Konoha
    'NarutoKuramaLink', 'Sakura',   'Sai',          'Kakashi',      'Lee',          'Neji',         'Tenten',       'Guy',
    'Shikamaru',    'Ino',          'Choji',        'Asuma',        'Kiba',         'Hinata',       'Shino',        'Kurenai',
    'Hashirama',    'Tobirama',     'Hiruzen',      'MinatoHokage', 'Jiraiya',      'Tsunade',      'Orochimaru',   'Kabuto',

    -- Page 2: Akatsuki, Sunagakure & Team Taka
    'Itachi',       'Kisame',       'Deidara',      'Sasori',       'Kakuzu',       'Hidan',        'Konan',        'Pain',
    'ObitoRikudou', 'Zetsu',        'Juzo',         'PainChikusudo', 'PainNingendo', 'NagatoKid',   'Nagato',       'PainShurado',
    'Gaara',        'Kankuro',      'Temari',       'Chiyo',        'ImmortalSasuke', 'Suigetsu',   'Karin',        'Jugo',

    -- Page 3: Kage, Legends, Jinchuriki, Root & Sound Five
    'Ay',           'Mei',          'Onoki',        'Mifune',       'MadaraEMS',    'Izuna',        'Shisui',       'Zabuza',
    'YugitoEdo',    'Yagura',       'Utakata',      'Fuu',          'Danzo',        'Fu',           'Torune',       'Anko',
    'Kimimaro',     'Jirobo',       'Kidomaru',     'Sakon&Ukon',   'Tayuya',       'HanJinchuriki', 'RoshiEdo',    'KillerBee',

    -- Page 4: Rare shinobi (Konoha, Kumo, Kiri, Suna)
    'Iruka',        'Hayate',       'Genma',        'Ibiki',        'Raido',        'Aoba',         'Mizuki',       'Motoi',
    'Yamato',       'Rin',          'Inojin',       'Tsubaki',      'Darui',        'Omoi',         'Cee',          'Raikage3',
    'Ao',           'Chojuro',      'Haku',         'Rasa',          'MetalLee',     'SumireKakei',  'Akatsuchi',    'Hizashi',

    -- Page 5: Underrated
    'RikudoSennin', 'Menma',        'UzumakiAshina', 'UzumakiMito', 'Kushina',      'Dankato',      'Hanzo',        'Pakura',
    'Gengetsu',     'KinkakuGinkaku', 'Mangetsu',   'Kushimaru',    'Muu',          'Fugaku',       'Toneri',       'Shibai',
    'ObitoWar',     'PainRoninSamurai', 'TobiramaRoninSamurai', 'TobiExtermination', 'Namida', 'Hiruko', 'ShinjuRyu', 'JinpachiMunashi',

    -- Page 6: Extra (new era, Otsutsuki, Kara)
    'Borushiki',    'Sarada',       'Mitsuki',      'Kawaki',       'KonohamaruAdult', 'NarutoHokage', 'ShindenSasuke', 'Matsuri',
    'Kaguya',       'Hagoromo',     'Ashura',       'Isshiki',      'Hamura',       'Momoshiki',    'Urashiki',     'Mamushi',
    'KashinKoji',   'Code',         'Deepa',        'Jura',         'OugaYatsume',  'Delta',        'HimawariTBV',  'Eida',
}

-- Centralized section & label metadata per page for SelectLayer UI
ns.RosterPages = {
    {
        tab = '1',
        title = 'KONOHA',
        sections = {
            { row = 0, col = 0, cols = 4, label = 'TEAM 7' },
            { row = 0, col = 4, cols = 4, label = 'TEAM GUY' },
            { row = 1, col = 0, cols = 4, label = 'TEAM 10' },
            { row = 1, col = 4, cols = 4, label = 'TEAM 8' },
            { row = 2, col = 0, cols = 4, label = 'HOKAGE' },
            { row = 2, col = 4, cols = 4, label = 'SANNIN' },
        },
    },
    {
        tab = '2',
        title = 'AKATSUKI & ALLIES',
        sections = {
            { row = 0, col = 0, cols = 8, label = 'AKATSUKI' },
            { row = 2, col = 0, cols = 4, label = 'SUNAGAKURE' },
            { row = 2, col = 4, cols = 4, label = 'TEAM TAKA' },
        },
    },
    {
        tab = '3',
        title = 'KAGE & LEGENDS',
        sections = {
            { row = 0, col = 0, cols = 4, label = 'KAGE' },
            { row = 0, col = 4, cols = 4, label = 'LEGENDS' },
            { row = 1, col = 0, cols = 4, label = 'JINCHURIKI' },
            { row = 1, col = 4, cols = 4, label = 'ROOT' },
            { row = 2, col = 0, cols = 5, label = 'SOUND FIVE' },
            { row = 2, col = 5, cols = 3, label = 'JINCHURIKI II' },
        },
    },
    {
        tab = '4',
        title = 'RARE SHINOBI',
        sections = {
            { row = 0, col = 0, cols = 8, label = 'KONOHA' },
            { row = 1, col = 0, cols = 4, label = 'KONOHA II' },
            { row = 1, col = 4, cols = 4, label = 'KUMO' },
            { row = 2, col = 0, cols = 3, label = 'KIRI' },
            { row = 2, col = 3, cols = 1, label = 'SUNA' },
            { row = 2, col = 4, cols = 4, label = 'KONOHA III' },
        },
    },
    {
        tab = '5',
        title = 'UNDERRATED',
        sections = {
            { row = 0, col = 0, cols = 8, label = 'LEGENDS & UZUMAKI' },
            { row = 1, col = 0, cols = 8, label = 'EDO TENSEI & MIST' },
            { row = 2, col = 0, cols = 8, label = 'CLASSIC' },
        },
    },
    {
        tab = 'EXTRA',
        title = 'EXTRA CHARACTERS',
        isExtra = true,
        sections = {
            { row = 0, col = 0, cols = 8, label = 'NEW ERA' },
            { row = 1, col = 0, cols = 7, label = 'OTSUTSUKI' },
            { row = 1, col = 7, cols = 1, label = 'SHINJU' },
            { row = 2, col = 0, cols = 6, label = 'KARA & SHINJU' },
            { row = 2, col = 6, cols = 2, label = 'TWO BLUE VORTEX' },
        },
    },
}
