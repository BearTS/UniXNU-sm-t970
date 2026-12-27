"""Reviewed SM-T970 storage layouts. Keep in step with drivers/ShengUfs/T970Geometry.h."""
from pathlib import Path
import re

PAGE = 4096
DATA_OFFSET, OVERLAY_BLOCKS, RESERVE_BLOCKS = 5523456, 131077, 262144
SEED128_HEADER = Path(__file__).resolve().parents[1] / 'drivers/ShengUfs/T970Seed128.h'

LAYOUTS = {
    256: dict(first=37292800, last=62458623, seed_gib=73, userdata_bytes=243668070400,
              seed='d4372c71be216bed6f8278026fb6bd08d52fa7565fed0276a9be8fffac8b2cb9',
              packed='ca1543d1986cb1de5dd8ef6a3f01f48609e2a65a18bbf3f88f04b2d189031dcf'),
    128: dict(first=18635520, last=31218431, seed_gib=25, userdata_bytes=115026669568,
              seed=None, packed=None),
}


def seed128(header=SEED128_HEADER):
    """Return (logical, packed) SHA-256 of the reviewed 25 GiB seed, or (None, None)."""
    text = Path(header).read_text()
    packed = re.search(r'packed-sha256: ([0-9a-f]{64})\b', text)
    body = re.search(r'kT970Seed128\[32\]\s*=\s*\{([^}]*)\}', text).group(1)
    logical = ''.join(re.findall(r'0x([0-9a-f]{2})', body))
    if 'kT970Seed128Ready = true' not in text or not packed or len(logical) != 64:
        return None, None
    return logical, packed.group(1)


def layout(size):
    result = dict(LAYOUTS[size])
    if size == 128:
        result['seed'], result['packed'] = seed128()
    return result
