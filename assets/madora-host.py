#!/usr/bin/env python3
"""Madora Host Alpha: local framebuffer-to-browser video, with bounded buffering."""
import argparse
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
args = parser.parse_args()
if not shutil.which('ffmpeg') or not Path(args.device).exists():
    raise SystemExit('Se requiere ffmpeg y un framebuffer disponible')

command = ['ffmpeg', '-hide_banner', '-loglevel', 'error', '-f', 'fbdev',
           '-framerate', '30', '-i', args.device,
           '-vf', 'scale=640:480:force_original_aspect_ratio=decrease,pad=640:480:(ow-iw)/2:(oh-ih)/2',
           '-an', '-c:v', 'mjpeg', '-q:v', '5', '-f', 'image2pipe', 'pipe:1']
encoder = subprocess.Popen(command, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL)
condition = threading.Condition()
latest = None
sequence = 0
finished = False

def capture():
    global latest, sequence, finished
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
                    latest = frame; sequence += 1; condition.notify_all()
    finally:
        with condition:
            finished = True; condition.notify_all()

page = b'''<!doctype html><html><head><meta name="viewport" content="width=device-width,initial-scale=1"><title>Madora Host Alpha</title>
<style>html,body{margin:0;width:100%;height:100%;background:#000;color:#fff;font:16px system-ui}main{display:grid;place-items:center;width:100%;height:100%}img{width:100%;height:100%;object-fit:contain}button{position:fixed;bottom:16px;right:16px;background:#202633;color:white;border:0;border-radius:24px;padding:12px 20px;opacity:.85}</style></head>
<body><main><img src="/stream" alt="Pantalla de Madora"></main><button onclick="document.documentElement.requestFullscreen?.()">Pantalla completa</button></body></html>'''

class Handler(BaseHTTPRequestHandler):
    def log_message(self, *unused): pass
    def do_GET(self):
        if self.path == '/':
            self.send_response(200); self.send_header('Content-Type', 'text/html; charset=utf-8')
            self.send_header('Content-Length', str(len(page))); self.end_headers(); self.wfile.write(page)
        elif self.path == '/stream':
            self.send_response(200)
            self.send_header('Content-Type', 'multipart/x-mixed-replace; boundary=frame')
            self.send_header('Cache-Control', 'no-store'); self.end_headers()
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
