import importlib.util
from pathlib import Path
import re
import tempfile
import unittest

root = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location('large_data_plan', root / 'scripts/check-t970-large-data-plan.py')
plan = importlib.util.module_from_spec(spec)
spec.loader.exec_module(plan)


class LargeDataPlanTest(unittest.TestCase):
    def test_256gb_window_is_unchanged(self):
        result = plan.check_window(256)
        self.assertEqual((result['first_lba'], result['last_lba'], result['bitmap_blocks']), (42816256, 61953352, 584))

    def test_128gb_window_fits(self):
        result = plan.check_window(128)
        self.assertEqual((result['first_lba'], result['last_lba'], result['bitmap_blocks']), (24158976, 30712776, 200))
        self.assertEqual(result['unused_extent_blocks'], 112434)

    def test_geometry_fails_closed(self):
        for size in (128, 256):
            good = plan.check_window(size)
            g = plan.geometry.layout(size)
            for bad in (dict(first=good['first_lba'] - 1), dict(pages=good['logical_bytes'] // 4096 + 1),
                        dict(partition=(g['first'], g['last'] + 1))):
                with self.subTest(size=size, bad=bad), self.assertRaises(ValueError):
                    plan.check_window(size, **bad)

    def test_python_and_kernel_tables_agree(self):
        header = (root / 'drivers/ShengUfs/T970Geometry.h').read_text()
        rows = re.findall(r'\{ (\d+)ULL, (\d+)ULL, \((\d+)ULL << 30\) / 4096,', header)
        self.assertEqual({tuple(map(int, r)) for r in rows},
                         {(g['first'], g['last'], g['seed_gib']) for g in plan.geometry.LAYOUTS.values()})

    def test_128gb_seed_is_refused_until_written(self):
        self.assertEqual(plan.geometry.seed128(), (None, None))
        with tempfile.TemporaryDirectory() as temp:
            header = Path(temp) / 'seed.h'
            header.write_text(plan.seed_header('ab' * 32, 'cd' * 32))
            self.assertEqual(plan.geometry.seed128(header), ('ab' * 32, 'cd' * 32))


if __name__ == '__main__':
    unittest.main()
