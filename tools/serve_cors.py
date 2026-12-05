# Serves a folder on http://127.0.0.1:8765 with CORS headers, so a browser page
# (e.g. Wokwi) can fetch files from it. Usage: python tools/serve_cors.py <folder>
import http.server, sys, functools

class H(http.server.SimpleHTTPRequestHandler):
    def end_headers(self):
        self.send_header("Access-Control-Allow-Origin", "*")
        self.send_header("Access-Control-Allow-Private-Network", "true")
        self.send_header("Cache-Control", "no-store")
        super().end_headers()

    def do_OPTIONS(self):
        self.send_response(204)
        self.send_header("Access-Control-Allow-Headers", "*")
        self.end_headers()

folder = sys.argv[1] if len(sys.argv) > 1 else "."
http.server.ThreadingHTTPServer(("127.0.0.1", 8765), functools.partial(H, directory=folder)).serve_forever()
