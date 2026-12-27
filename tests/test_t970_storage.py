"""Compile and run the storage geometry tests, and check the memory and boot-line limits."""
import os
from pathlib import Path
import subprocess
import tempfile
import tomllib
import unittest

ROOT = Path(__file__).resolve().parents[1]
RAMBLOCK = Path(os.environ.get('RAMBLOCK', ROOT.parent / 'UniXNU/drivers/RamBlock'))


def run(source, *includes):
    with tempfile.TemporaryDirectory() as temp:
        exe = Path(temp) / 'test'
        subprocess.run(['clang++', '-std=c++17', '-Wall', '-Wextra', '-Werror', '-Wno-unused-function', '-fsanitize=address,undefined',
                        *(f'-I{p}' for p in includes), str(ROOT / 'tests' / source), '-o', str(exe)], check=True)
        subprocess.run([str(exe)], check=True)


class StorageTest(unittest.TestCase):
    def test_geometry(self):
        run('t970_geometry.cpp', ROOT / 'drivers/ShengUfs')

    def test_extent(self):
        run('t970_data_extent.cpp')

    @unittest.skipUnless((RAMBLOCK / 'PersistOverlay.h').is_file(), 'RamBlock at the feeds.toml pin is needed; set RAMBLOCK')
    def test_large_overlay(self):
        run('t970_large_data.cpp', RAMBLOCK)

    def test_writes_stay_inside_unixnu(self):
        source = (ROOT / 'drivers/ShengUfs/RootCommands.h').read_text()
        start = source.index('static uint64_t gOwnedFirst')
        end = source.index('\n}\n', source.index('static IOReturn hostWrite4k (')) + 3
        # Every WRITE(10) goes through the guarded function.
        self.assertEqual(source.count('{ 0x2a,'), 1)
        for other in (ROOT / 'drivers/ShengUfs').glob('*.[hc]*'):
            if other.name != 'RootCommands.h':
                self.assertNotIn('0x2a,', other.read_text(), other.name)
        with tempfile.TemporaryDirectory() as temp:
            path = Path(temp) / 'owned.cpp'
            path.write_text((ROOT / 'tests/t970_owned_write.cpp').read_text().replace('//SOURCE\n', source[start:end]))
            subprocess.run(['clang++', '-std=c++17', '-Wall', '-Wextra', '-Werror', str(path), '-o', f'{temp}/t'], check=True)
            subprocess.run([f'{temp}/t'], check=True)

    def test_vsync_interval(self):
        run('t970_vsync_pace.cpp', ROOT / 'drivers/GopFramebuffer')

    def test_memory_fits_6gb(self):
        board = tomllib.loads((ROOT / 'board.toml').read_text())['payload']
        end = 0x80000000 + int(board['dram_size'], 0)
        self.assertEqual(end, 0x200000000)
        # 0xc007c000 is the window base recorded on the 8 GB tablet.
        self.assertLess(0xc007c000 + int(board['adt']['owned_memory_size'], 0), end)

    def test_boot_line(self):
        args = tomllib.loads((ROOT / 'board.toml').read_text())['payload']['kernel_args']
        self.assertIn('no-lc=1', args)
        self.assertLessEqual(len(' '.join(args)), 1000)
        self.assertEqual(len(args), len({a.split('=')[0] for a in args}))


if __name__ == '__main__':
    unittest.main()
