#!/usr/bin/env python3
"""Optional local-network companion. Run only while the owner enables it."""
import argparse
import json
import secrets
import socket
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from urllib.parse import urlsplit

parser = argparse.ArgumentParser()
parser.add_argument('--root', required=True)
parser.add_argument('--port', type=int, default=8765)
args = parser.parse_args()
root = Path(args.root) / 'madora'
root.mkdir(parents=True, exist_ok=True)
pin = f'{secrets.randbelow(1000000):06d}'
token = secrets.token_urlsafe(32)

def read_lines(name):
    try:
        return (root / name).read_text(encoding='utf-8').splitlines()
    except OSError:
        return []

def status():
    counts = {}
    for line in read_lines('play-stats.tsv'):
        try:
            key, count = line.split('\t', 1)
            counts[key] = int(count)
        except ValueError:
            pass
    blocked = set(read_lines('parental-blocked.txt'))
    games = []
    for line in read_lines('library-index.tsv'):
        fields = line.split('\t')
        if len(fields) == 3:
            key, title, system = fields
            games.append(dict(id=key, title=title, system=system,
                              launches=counts.get(key, 0), blocked=key in blocked))
    battery = None
    for path in Path('/sys/class/power_supply').glob('*/capacity'):
        try:
            battery = int(path.read_text().strip())
            break
        except (OSError, ValueError):
            pass
    return dict(battery=battery, games=games)

class Handler(BaseHTTPRequestHandler):
    def log_message(self, *unused):
        pass

    def reply(self, code, data):
        body = json.dumps(data, ensure_ascii=False).encode('utf-8')
        self.send_response(code)
        self.send_header('Content-Type', 'application/json; charset=utf-8')
        self.send_header('Content-Length', str(len(body)))
        self.end_headers()
        self.wfile.write(body)

    def authorized(self):
        return secrets.compare_digest(self.headers.get('Authorization', ''), 'Bearer ' + token)

    def do_GET(self):
        if self.path != '/status' or not self.authorized():
            return self.reply(403, {})
        self.reply(200, status())

    def do_POST(self):
        try:
            length = int(self.headers.get('Content-Length', '0'))
            if not 0 < length <= 65536:
                return self.reply(400, {})
            data = json.loads(self.rfile.read(length))
            if self.path == '/pair':
                if not secrets.compare_digest(str(data.get('pin', '')), pin):
                    return self.reply(403, {})
                return self.reply(200, dict(token=token))
            if self.path != '/policy' or not self.authorized():
                return self.reply(403, {})
            key = data.get('id', '')
            if not any(g['id'] == key for g in status()['games']):
                return self.reply(400, {})
            blocked = set(read_lines('parental-blocked.txt'))
            if data.get('blocked') is True:
                blocked.add(key)
            else:
                blocked.discard(key)
            temporary = root / 'parental-blocked.tmp'
            temporary.write_text(''.join(x + '\n' for x in sorted(blocked)), encoding='utf-8')
            temporary.replace(root / 'parental-blocked.txt')
            self.reply(200, dict(ok=True))
        except (ValueError, OSError, TypeError, AttributeError):
            self.reply(400, {})

server = ThreadingHTTPServer(('0.0.0.0', args.port), Handler)
try:
    addresses = socket.gethostbyname_ex(socket.gethostname())[2]
    (root / 'companion-session.txt').write_text(pin + '\n' + '\n'.join(addresses), encoding='utf-8')
    server.serve_forever()
finally:
    server.server_close()
    (root / 'companion-session.txt').unlink(missing_ok=True)
