--[[--
	Basic Types
]]

Team = {
    Akatsuki    = 'Akatsuki',
    Konoha      = 'Konoha'
}

local _None = 'None'

ns.CharactersLayout = {
    -- Page One: Konoha Shinobi (24 slots: 3 rows x 8 cols = 6 teams of 4)
    -- Row 1: Team 7 (Kakashi) & Team Guy
    'NarutoKuramaLink', 'Sakura',   'Sai',          'Kakashi',      'Lee',          'Neji',         'Tenten',       'Guy',
    -- Row 2: Team Asuma (10) & Team Kurenai (8)
    'Shikamaru',    'Ino',          'Choji',        'Asuma',        'Kiba',         'Hinata',       'Shino',        'Kurenai',
    -- Row 3: Hokage & Legendary Sannin
    'Hashirama',    'Tobirama',     'Hiruzen',      'Minato',       'Jiraiya',      'Tsunade',      'Orochimaru',   'Kabuto',

    -- Page Two: Sand, Sound / Taka & Akatsuki (24 slots: 3 rows x 8 cols)
    -- Row 1: Sunagakure & Team Taka/Hebi
    'Gaara',        'Kankuro',      'Temari',       'Chiyo',        'ImmortalSasuke', 'Suigetsu',     'Karin',        'Jugo',
    -- Row 2: Akatsuki Duos
    'Itachi',       'Kisame',       'Deidara',      'Sasori',       'Kakuzu',       'Hidan',        'Konan',        'Pain',
    -- Row 3: Other Shinobi, Anko & Kage
    'ObitoUnmask',  'Kimimaro',     'Fuu',          'Anko',         'Ay',           'Mei',          'Onoki',        _None,

    -- Page Three: New Shinobi (24 slots: 3 rows x 8 cols)
    -- Row 1: Edo Tensei, Jinchuriki & NSWOS Warriors
    'MadaraUchiha', 'YugitoEdo',    'Yagura',       'Toneri',       'Utakata',      'Mifune',      'Izuna',        'Ashura',
    -- Row 2: Otsutsuki & Legends
    'Hagoromo',     'Kaguya',       'Juzo',         'Shisui',       'Zabuza',       'Menma',       'Dankato',      'Genma',
    -- Row 3: Root, Sound Four & Akatsuki
    'Danzo',        'Fu',           'Torune',       'Jirobo',       'Kidomaru',     'Sakon&Ukon',   'Tayuya',       'Zetsu',

    -- Page Four: NSWOS 2.01 batch (13 heroes, remaining slots empty)
    -- Row 1
    'Cee',          'Hayate',       'Iruka',        'Darui',        'Ao',           'Mizuki',       'Aoba',         'Chojuro',
    -- Row 2
    'Kushimaru',    'Omoi',         'Raido',        'Motoi',        'Ibiki',        'MadaraMusou',  'ShindenSasuke', _None,
    -- Row 3
    _None,          _None,          _None,          _None,          _None,          _None,          _None,          _None,
}
