#!/usr/bin/env python3
"""tools/ai_coverage.py must read both NARSEN_AI log shapes and flag real problems."""
import sys
import unittest
from pathlib import Path

TOOLS = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(TOOLS))
import ai_coverage as C  # noqa: E402

LOG = """\
12-06 11:40:01.000  100  200 I cocos2d-x debug info: [NARSEN_AI] Hashirama uses skill3 (stance)
12-06 11:40:02.000  100  200 I cocos2d-x debug info: [NARSEN_AI] Hashirama uses skill1 (ranged)
12-06 11:40:05.000  100  200 I cocos2d-x debug info: [NARSEN_AI] Hashirama uses skill1
12-06 11:40:06.000  100  200 I cocos2d-x debug info: [NARSEN_AI] Sakon&Ukon uses ougi2 (ougi)
12-06 11:40:07.000  100  200 I cocos2d-x debug info: [NARSEN_AI] MetalLee uses Gear06 [kawarimi:low-hp]
12-06 11:40:08.000  100  200 I cocos2d-x debug info: [NARSEN_AI] MetalLee uses skill2 (combo)
12-06 11:40:09.000  100  200 E NARSEN: [NARSEN_ERR] [PainRoninSamurai] stance-duration: skill03 duration 64s > cd 20s
"""


class AiCoverageTests(unittest.TestCase):
    def test_parses_both_log_shapes(self):
        r = C.summarize(LOG.splitlines())
        self.assertEqual(r["casts"], 5)
        hashi = r["heroes"]["Hashirama"]
        self.assertEqual(hashi["slots"], {"S1": 2, "S2": 0, "S3": 1, "S4": 0, "S5": 0, "nA": 0})
        self.assertEqual(hashi["reasons"], {"stance": 1, "ranged": 1, "unlabelled": 1})
        self.assertEqual(r["heroes"]["Sakon&Ukon"]["slots"]["S5"], 1)

    def test_gear_trace_is_not_a_skill_cast(self):
        r = C.summarize(LOG.splitlines())
        self.assertEqual(r["heroes"]["MetalLee"]["casts"], 1)  # skill2 only, not Gear06

    def test_error_is_counted_with_its_message(self):
        r = C.summarize(LOG.splitlines())
        self.assertEqual(len(r["errors"]), 1)
        self.assertIn("stance-duration", r["errors"][0])

    def test_hero_seen_without_cast_is_reported(self):
        lines = ["[NARSEN_AI] Tayuya uses Gear06 [kawarimi:crowd-cc]"]
        r = C.summarize(lines)
        self.assertIn("Tayuya", r["seen_no_cast"])

    def test_activity_traces_mark_hero_seen_without_a_cast(self):
        lines = [
            "[NARSEN_AI] Juzo avoids Naruto under enemy tower [tower-avoid]",
            "[NARSEN_AI] Juzo retreats alone from enemy tower [tower-avoid]",
            "[NARSEN_AI] Juzo follow-up skill dmg=120 [followup]",
        ]
        r = C.summarize(lines)
        self.assertEqual(r["casts"], 0)
        self.assertIn("Juzo", r["seen_no_cast"])

    def test_basic_attack_counts_in_the_nattack_slot(self):
        r = C.summarize(["[NARSEN_AI] Sakura uses nAttack"])
        self.assertEqual(r["heroes"]["Sakura"]["slots"]["nA"], 1)

    def test_average_gap_uses_cast_times(self):
        r = C.summarize(LOG.splitlines())
        # 01.0, 02.0, 05.0 -> span 4 s over 2 gaps
        self.assertAlmostEqual(r["heroes"]["Hashirama"]["avg_gap_s"], 2.0, places=1)

    def _run(self, text: str, *argv: str):
        import contextlib
        import io
        import tempfile

        with tempfile.NamedTemporaryFile("w", suffix=".log", delete=False) as handle:
            handle.write(text)
            path = handle.name
        out = io.StringIO()
        with contextlib.redirect_stdout(out):
            code = C.main([path, *argv])
        return code, out.getvalue()

    def test_cli_fails_on_narsen_err(self):
        code, out = self._run(LOG)
        self.assertEqual(code, 1)
        self.assertIn("NARSEN_ERR (1)", out)

    def test_cli_passes_on_clean_log(self):
        code, out = self._run("[NARSEN_AI] Hashirama uses skill3 (stance)\n")
        self.assertEqual(code, 0)
        self.assertIn("Hashirama", out)

    def test_cli_strict_fails_when_a_hero_never_casts(self):
        code, _ = self._run("[NARSEN_AI] Tayuya uses Gear06 [kawarimi:low-hp]\n")
        self.assertEqual(code, 0)
        code, _ = self._run("[NARSEN_AI] Tayuya uses Gear06 [kawarimi:low-hp]\n", "--strict")
        self.assertEqual(code, 1)

    def test_cli_json(self):
        import json

        code, out = self._run(LOG, "--json")
        payload = json.loads(out)
        self.assertEqual(payload["casts"], 5)
        self.assertEqual(code, 1)

    def test_text_and_json_include_the_summary(self):
        r = C.summarize(LOG.splitlines())
        text = C.format_text(r)
        self.assertIn("Hashirama", text)
        self.assertIn("NARSEN_ERR (1)", text)
        import json
        self.assertEqual(json.loads(json.dumps(r))["casts"], 5)


if __name__ == "__main__":
    unittest.main()
