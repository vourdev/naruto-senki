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
    'Naruto',       'Sakura',       'Sai',          'Kakashi',      'Lee',          'Neji',         'Tenten',       'Guy',
    -- Row 2: Team Asuma (10) & Team Kurenai (8)
    'Shikamaru',    'Ino',          'Choji',        'Asuma',        'Kiba',         'Hinata',       'Shino',        'Kurenai',
    -- Row 3: Hokage & Legendary Sannin
    'Hashirama',    'Tobirama',     'Hiruzen',      'Minato',       'Jiraiya',      'Tsunade',      'Orochimaru',   'Kabuto',

    -- Page Two: Sand, Sound / Taka & Akatsuki (24 slots: 3 rows x 8 cols)
    -- Row 1: Sunagakure & Team Taka/Hebi
    'Gaara',        'Kankuro',      'Temari',       'Chiyo',        'Sasuke',       'Suigetsu',     'Karin',        'Jugo',
    -- Row 2: Akatsuki Duos
    'Itachi',       'Kisame',       'Deidara',      'Sasori',       'Kakuzu',       'Hidan',        'Konan',        'Pain',
    -- Row 3: Other Shinobi, Anko & Kage
    'Tobi',         'Kimimaro',     'Fuu',          'Anko',         'Ay',           'Mei',          'Onoki',        _None,

    -- Page Three: New Shinobi (24 slots: 3 rows x 8 cols)
    -- Row 1: Edo Tensei, Custom Shinobi & Reanimated Jinchuriki
    'MadaraUchiha', 'YugitoEdo',    'Yagura',       'Toneri',       _None,          _None,         _None,          _None,
    -- Row 2: Placeholders
    _None,          _None,          _None,          _None,          _None,          _None,          _None,          _None,
    -- Row 3: Placeholders
    _None,          _None,          _None,          _None,          _None,          _None,          _None,          _None,
}
