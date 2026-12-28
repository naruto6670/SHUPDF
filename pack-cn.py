"""Build the Simplified Chinese subset from the exact catalog being embedded."""
from pathlib import Path

work = Path(__file__).resolve().parent / 'source' / '.work'
lines = (work / 'translations.txt').read_bytes().split(b'\n')
body = [line for line in lines[2:] if line.startswith((b':', b'cn:'))]
if not lines[0].startswith(b'AppTranslator:') or not body or not body[0].startswith(b':') or not any(line.startswith(b'cn:') for line in body):
    raise SystemExit('Missing or invalid Simplified Chinese translations')
data = b'\n'.join(lines[:2] + body) + b'\n'
dest = work / 'translations-cn.txt'
if not dest.exists() or dest.read_bytes() != data:
    dest.write_bytes(data)
