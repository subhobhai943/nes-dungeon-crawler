#!/usr/bin/env python3
"""
Lightweight HTTP Server for playing the NES Dungeon Crawler in the browser.
Serves static web files and the .nes ROM file.
"""

import http.server
import socketserver
import os
import sys

PORT = int(sys.argv[1]) if len(sys.argv) > 1 else 8000
BASE_DIR = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
WEB_DIR = os.path.join(BASE_DIR, "web")

class NESHTTPRequestHandler(http.server.SimpleHTTPRequestHandler):
    def __init__(self, *args, **kwargs):
        super().__init__(*args, directory=WEB_DIR, **kwargs)

    def do_HEAD(self):
        if self.path in ('/dungeon_crawler.nes', '/game.nes'):
            rom_path = os.path.join(BASE_DIR, 'dungeon_crawler.nes')
            if os.path.exists(rom_path):
                self.send_response(200)
                self.send_header('Content-Type', 'application/octet-stream')
                self.send_header('Content-Length', str(os.path.getsize(rom_path)))
                self.send_header('Access-Control-Allow-Origin', '*')
                self.end_headers()
                return
        return super().do_HEAD()

    def do_GET(self):
        # Allow serving dungeon_crawler.nes directly from root project folder
        if self.path in ('/dungeon_crawler.nes', '/game.nes'):
            rom_path = os.path.join(BASE_DIR, 'dungeon_crawler.nes')
            if os.path.exists(rom_path):
                self.send_response(200)
                self.send_header('Content-Type', 'application/octet-stream')
                self.send_header('Content-Length', str(os.path.getsize(rom_path)))
                self.send_header('Access-Control-Allow-Origin', '*')
                self.end_headers()
                with open(rom_path, 'rb') as f:
                    self.wfile.write(f.read())
                return
        return super().do_GET()

def main():
    os.chdir(WEB_DIR)
    # Enable SO_REUSEADDR
    socketserver.TCPServer.allow_reuse_address = True
    with socketserver.TCPServer(("", PORT), NESHTTPRequestHandler) as httpd:
        print("================================================================")
        print(f" 🎮 NES Web Emulator Server running at: http://localhost:{PORT}")
        print(f" Open http://localhost:{PORT} in your web browser to play!")
        print(" Press Ctrl+C to stop.")
        print("================================================================")
        try:
            httpd.serve_forever()
        except KeyboardInterrupt:
            print("\nServer stopped.")

if __name__ == '__main__':
    main()
