--[[--
	Basic Types & Centralized Roster Layout
]]

Team = {
    Akatsuki    = 'Akatsuki',
    Konoha      = 'Konoha'
}

local _None = 'None'

-- 5 pages x 24 slots (3 rows x 8 cols: left 4 + right 4).
-- Empty slots use 'None' and display the '?' card (None_select.png).
ns.CharactersLayout = {
    -- Page 1: Konoha Shinobi (24)
    -- Row 1: Team 7 (4-col) & Team Guy (4-col)
    'NarutoKuramaLink', 'Sakura',   'Sai',          'Kakashi',      'Lee',          'Neji',         'Tenten',       'Guy',
    -- Row 2: Team 10 (4-col) & Team 8 (4-col)
    'Shikamaru',    'Ino',          'Choji',        'Asuma',        'Kiba',         'Hinata',       'Shino',        'Kurenai',
    -- Row 3: Hokage (4-col) & Sannin (4-col)
    'Hashirama',    'Tobirama',     'Hiruzen',      'MinatoHokage', 'Jiraiya',      'Tsunade',      'Orochimaru',   'Kabuto',

    -- Page 2: Akatsuki (2 rows), Sunagakure & Team Taka (19 + 5 '?')
    -- Row 1: Akatsuki Duos
    'Itachi',       'Kisame',       'Deidara',      'Sasori',       'Kakuzu',       'Hidan',        'Konan',        'Pain',
    -- Row 2: Akatsuki Founders & Partners
    'ObitoRikudou', 'Zetsu',        'Juzo',         'PainChikusudo', 'PainNingendo', 'PainRoninSamurai', 'Nagato',    'PainShurado',
    -- Row 3: Sunagakure (4-col) & Team Taka (4-col)
    'Gaara',        'Kankuro',      'Temari',       'Chiyo',        'ImmortalSasuke', 'Suigetsu',   'Karin',        'Jugo',

    -- Page 3: Kage, Legends, Jinchuriki, Root & Sound (21 + 3 '?')
    -- Row 1: Kage & Leaders (4-col) | Uchiha & Mist Legends (4-col)
    'Ay',           'Mei',          'Onoki',        'Mifune',       'MadaraEMS',    'Izuna',        'Shisui',       'Zabuza',
    -- Row 2: Jinchuriki (4-col) | Root & Special (4-col)
    'YugitoEdo',    'Yagura',       'Utakata',      'Fuu',          'Danzo',        'Fu',           'Torune',       'Anko',
    -- Row 3: Sound Five & Jinchuriki Han/Roshi/KillerBee
    'Kimimaro',     'Jirobo',       'Kidomaru',     'Sakon&Ukon',   'Tayuya',       'HanJinchuriki', 'RoshiEdo',    'KillerBee',

    -- Page 4: Underrated / Rare Shinobi (24)
    -- Row 1: Konoha Rare & New Era (8)
    'Iruka',        'Hayate',       'Genma',        'Ibiki',        'Dankato',      'Yamato',       'Inojin',       'Tsubaki',
    -- Row 2: Cloud, Mist & Sand Rare (8)
    'Darui',        'Muu',          'Omoi',         'Ao',           'Chojuro',      'Kushimaru',    'Mangetsu',     'Pakura',
    -- Row 3: Edo Tensei, Uzumaki & Legends (8)
    'Gengetsu',     'KinkakuGinkaku', 'Fugaku',     'UzumakiAshina', 'UzumakiMito', 'Kushina',      'Hanzo',        'Haku',

    -- Page 5: EXTRA — Movie, Shinden, New Era, Otsutsuki & Kara (24)
    -- Row 1: Movie & Shinden (left) | Otsutsuki / Mythical (right)
    'Toneri',       'Menma',        'ShindenSasuke', 'NarutoHokage', 'Kaguya',      'Hagoromo',     'Ashura',       'Isshiki',
    -- Row 2: New Era & Otsutsuki II
    'Boruto',       'KonohamaruAdult', 'Kawaki',   'Mitsuki',      'Hamura',       'Momoshiki',    'RikudoSennin', 'Urashiki',
    -- Row 3: New Era II & Kara / Shinju
    'OugaYatsume',  'Matsuri',       'KashinKoji',  'Sarada',       'Deepa',        'Code',         'Jura',         'Shibai',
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
        title = 'UNDERRATED / RARE',
        sections = {
            { row = 0, col = 0, cols = 8, label = 'KONOHA RARE' },
            { row = 1, col = 0, cols = 8, label = 'CLOUD, MIST & SAND' },
            { row = 2, col = 0, cols = 3, label = 'EDO TENSEI' },
            { row = 2, col = 3, cols = 3, label = 'UZUMAKI' },
            { row = 2, col = 6, cols = 2, label = 'LEGENDS' },
        },
    },
    {
        tab = 'EXTRA',
        title = 'EXTRA CHARACTERS',
        isExtra = true,
        sections = {
            { row = 0, col = 0, cols = 4, label = 'MOVIE & SHINDEN' },
            { row = 0, col = 4, cols = 4, label = 'OTSUTSUKI' },
            { row = 1, col = 0, cols = 4, label = 'NEW ERA' },
            { row = 1, col = 4, cols = 4, label = 'OTSUTSUKI II' },
            { row = 2, col = 0, cols = 4, label = 'NEW ERA II' },
            { row = 2, col = 4, cols = 4, label = 'KARA & SHINJU' },
        },
    },
}
