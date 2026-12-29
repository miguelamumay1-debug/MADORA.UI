#!/usr/bin/env python3
"""Madora Host Alpha: local framebuffer-to-browser video, with bounded buffering."""
import argparse
import json
import socket
import shutil
import signal
import subprocess
import threading
import time
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path

parser = argparse.ArgumentParser()
parser.add_argument('--port', type=int, default=8766)
parser.add_argument('--device', default='/dev/fb0')
parser.add_argument('--fps', type=int, choices=(15, 20, 30), default=20)
parser.add_argument('--quality', type=int, choices=range(2, 11), default=7)
args = parser.parse_args()
if not shutil.which('ffmpeg') or not Path(args.device).exists():
    raise SystemExit('Se requiere ffmpeg y un framebuffer disponible')

size = (640, 480)
try:
    raw_size = Path('/sys/class/graphics/fb0/virtual_size').read_text().strip().split(',')
    size = (int(raw_size[0]), int(raw_size[1]))
except (OSError, ValueError, IndexError):
    pass
vf = []
if size != (640, 480):
    vf = ['-vf', 'scale=640:480:force_original_aspect_ratio=decrease:flags=fast_bilinear,pad=640:480:(ow-iw)/2:(oh-ih)/2']
command = ['ffmpeg', '-hide_banner', '-loglevel', 'error', '-fflags', 'nobuffer',
           '-flags', 'low_delay', '-probesize', '32', '-analyzeduration', '0',
           '-thread_queue_size', '1', '-f', 'fbdev', '-framerate', str(args.fps),
           '-i', args.device, *vf, '-an', '-c:v', 'mjpeg', '-q:v', str(args.quality),
           '-threads', '1', '-flush_packets', '1', '-f', 'image2pipe', 'pipe:1']
encoder = subprocess.Popen(command, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL)
condition = threading.Condition()
latest = None
sequence = 0
finished = False
captured_window = 0
bytes_window = 0
window_started = time.monotonic()
capture_fps = 0
capture_kbps = 0

def capture():
    global latest, sequence, finished, captured_window, bytes_window, window_started, capture_fps, capture_kbps
    buffer = bytearray()
    try:
        while True:
            chunk = encoder.stdout.read1(65536)
            if not chunk:
                break
            buffer.extend(chunk)
            while True:
                start = buffer.find(b'\xff\xd8')
                if start < 0:
                    if len(buffer) > 1: del buffer[:-1]
                    break
                end = buffer.find(b'\xff\xd9', start + 2)
                if end < 0:
                    if start: del buffer[:start]
                    if len(buffer) > 8 * 1024 * 1024: buffer.clear()
                    break
                frame = bytes(buffer[start:end + 2]); del buffer[:end + 2]
                with condition:
                    latest = frame; sequence += 1; captured_window += 1; bytes_window += len(frame)
                    now = time.monotonic()
                    if now - window_started >= 1.0:
                        elapsed = now - window_started
                        capture_fps = round(captured_window / elapsed, 1)
                        capture_kbps = round(bytes_window * 8 / elapsed / 1000)
                        captured_window = 0; bytes_window = 0; window_started = now
                    condition.notify_all()
    finally:
        with condition:
            finished = True; condition.notify_all()

page = '''<!doctype html><html><head><meta name="viewport" content="width=device-width,initial-scale=1"><title>Madora Host Alpha 2.0</title>
<style>html,body{margin:0;width:100%;height:100%;background:#000;color:#fff;font:16px system-ui}main{display:grid;place-items:center;width:100%;height:100%}img{width:100%;height:100%;object-fit:contain}#hud{position:fixed;top:14px;left:14px;background:#171c28d9;border:1px solid #ffffff30;border-radius:16px;padding:8px 12px;font-size:14px}button{position:fixed;bottom:16px;right:16px;background:#202633;color:white;border:0;border-radius:24px;padding:12px 20px;opacity:.85}</style></head>
<body><main><img src="/stream" alt="Pantalla de Madora"></main><div id="hud">Madora Host · conectando…</div><button onclick="document.documentElement.requestFullscreen?.()">Pantalla completa</button>
<script>async function tick(){try{const s=await(await fetch('/stats',{cache:'no-store'})).json();document.getElementById('hud').textContent='Madora Host · captura '+s.capture_fps+' FPS · '+s.capture_kbps+' kb/s'}catch(e){}setTimeout(tick,1000)}tick()</script></body></html>'''.encode('utf-8')

class Handler(BaseHTTPRequestHandler):
    def log_message(self, *unused): pass
    def do_GET(self):
        if self.path == '/':
            self.send_response(200); self.send_header('Content-Type', 'text/html; charset=utf-8')
            self.send_header('Content-Length', str(len(page))); self.end_headers(); self.wfile.write(page)
        elif self.path == '/stats':
            with condition:
                data = json.dumps(dict(sequence=sequence, capture_fps=capture_fps, capture_kbps=capture_kbps)).encode()
            self.send_response(200); self.send_header('Content-Type', 'application/json')
            self.send_header('Cache-Control', 'no-store'); self.send_header('Content-Length', str(len(data)))
            self.end_headers(); self.wfile.write(data)
        elif self.path == '/stream':
            self.send_response(200)
            self.send_header('Content-Type', 'multipart/x-mixed-replace; boundary=frame')
            self.send_header('Cache-Control', 'no-store'); self.end_headers()
            self.connection.setsockopt(socket.IPPROTO_TCP, socket.TCP_NODELAY, 1)
            self.connection.setsockopt(socket.SOL_SOCKET, socket.SO_SNDBUF, 131072)
            seen = -1
            try:
                while True:
                    with condition:
                        condition.wait_for(lambda: sequence != seen or finished, timeout=5)
                        if finished: break
                        if sequence == seen or latest is None: continue
                        frame, seen = latest, sequence
                    self.wfile.write(b'--frame\r\nContent-Type: image/jpeg\r\nContent-Length: ' + str(len(frame)).encode() + b'\r\n\r\n' + frame + b'\r\n')
                    self.wfile.flush()
            except (BrokenPipeError, ConnectionResetError, OSError): pass
        else:
            self.send_error(404)

def stop(signum, frame):
    raise SystemExit(0)

signal.signal(signal.SIGTERM, stop)
try:
    server = ThreadingHTTPServer(('0.0.0.0', args.port), Handler)
    server.daemon_threads = True
    threading.Thread(target=capture, daemon=True).start()
    server.serve_forever()
finally:
    encoder.terminate()
    try: encoder.wait(timeout=2)
    except subprocess.TimeoutExpired: encoder.kill(); encoder.wait()
