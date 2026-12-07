# AI COM / AUTO

Satu AI melayani COM dan AUTO: AUTO menandai `currentPlayer->_isAI = true` dan menjalankan
`perform()` yang sama (`GameLayer::setAutoMode`). Basisnya data, bukan hard-code per hero.

## 1. Alur data

```
Resources/Unit/Ninja/<Hero>/<Hero>.xml  (skill01..05: setBullet/setMon/setAttackBox/setBuff/...)
        │  python3 tools/ai_profile.py   (generated, jangan edit manual)
        ▼
Classes/Data/AiProfiles.h               (153 unit; reach + flag per skill 1–5, per form)
        │
        ▼
Classes/Core/Shinobi/GenericShinobi.hpp (aiEngageHero → aiTryRanged/Skill/Melee/Ougi/Support/GapCloser)
```

- `reach` = jangkauan nyata (projectile travel / box Mon / attackRangeX), clamp 480.
- Flag: `Utility`, `GapCloser`, `Pull`, `Launch`, `Stun`, `Invuln`, `Heal`, `Stance17`,
  `Stance18`, `Summon`, `BuffWithDamage`, `AoE`, `Transform`.
- Ranged bukan flag: skill dianggap ranged bila `reach ≥ 150`.

## 2. Perilaku yang sudah ada

| Situasi | Aksi |
| :--- | :--- |
| target di luar jarak | mendekat sampai `aiApproachRange()` (anchor skill 1–3, bukan ougi) |
| jarak skill ranged | cast skill 1–3 sesuai reach |
| HP rendah / ougi musuh datang | skill defensif (`Invuln`/`Heal`) |
| target ter-pull/launch | combo follow-up |
| jarak 150–260 px | gap closer |
| ougi | hanya di **kill window** (`aiOugiWindow`) dan `_isOugis2Game` untuk ougi 2 |
| skill `Utility`/stance/summon | dipakai untuk efeknya, tidak pernah sebagai serangan |
| buff/stance aktif | support-cast dilewati agar tidak menimpa state |
| minion di sekitar | AoE farm |

Kesulitan: `Classes/Data/AiDifficulty.hpp`, key UserDefault `aiSkillLevel`
(Easy / Normal / Hard). AUTO selalu Hard.

## 3. Menyetel AI

| Kebutuhan | Tempat |
| :--- | :--- |
| reach/flags salah | perbaiki XML (bukan header) lalu `python3 tools/ai_profile.py` |
| jarak berhenti | `aiApproachRange()` / `aiMeleeRange()` |
| urutan prioritas skill | `aiEngageHero()` |
| aturan ougi | `aiOugiWindow()` / `aiTryOugi()` |
| perilaku hero khusus | override `aiEngageHero()` di class hero (contoh: `MetalLee.hpp`, `Hashirama.hpp`, `PainChikusudo.hpp`) |

Contoh override minimal:

```cpp
int aiEngageHero() override
{
    if (/* mekanik khusus */)
        return aiCastIfReady(3, "stance");
    return GenericShinobi::aiEngageHero();
}
```

Helper yang tersedia di `GenericShinobi`: `aiCastSkill(skill, reason)`, `aiCastIfReady`,
`aiOpenStance`, `aiDealsDamage`, `aiIsSupportCast`, `aiReach`, `aiFlag`, `aiIsRangedSkill`.

## 4. Log debug & smoke test

Build **debug** mencetak satu baris per aksi COM:

```
[NARSEN_AI] <Hero> uses skill3 (stance)
[NARSEN_AI] <Hero> uses nAttack
[NARSEN_AI] <Hero> uses Gear06 [kawarimi:low-hp]
[NARSEN_AI] <Hero> avoids <X> under enemy tower [tower-avoid]
[NARSEN_AI] <Hero> follow-up skill dmg=120 [followup]
```

Ringkas dengan satu perintah:

```bash
python3 tools/ai_coverage.py --adb --clear --seconds 180 --roster
# atau dari file:
adb logcat -d > /tmp/smoke.log && python3 tools/ai_coverage.py --roster /tmp/smoke.log
```

Output: per hero — jumlah cast S1–S5, `nA`, alasan, rata-rata jarak antar-cast; daftar hero yang
terlihat tapi tidak pernah menyerang; `NARSEN_ERR`/crash (exit 1). `--json` untuk mesin,
`--strict` menggagalkan hero yang tidak pernah cast.

Kriteria lulus smoke test ada di `docs/plans/2026-12-06-com-ai-upgrade.md` §4 dan `AGENTS.md` §9.

## 5. Pitfalls

- Jangan mengedit `Classes/Data/AiProfiles.h`; `narsen check` menolak header basi.
- Ougi tidak boleh dipakai di jalur ranged/gap-closer di luar kill window (sudah dijaga).
- Jangan menambah cast baru tanpa alasan: alasan dipakai untuk audit distribusi motif.
- `getGameLayer()` bisa null saat teardown; jangan deref tanpa cek di jalur per-tick.
