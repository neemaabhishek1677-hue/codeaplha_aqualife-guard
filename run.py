cat << 'EOF' > run.py
import sys, types, json
from http.server import ThreadingHTTPServer, BaseHTTPRequestHandler

m = types.ModuleType("flask")
_routes = {}

class _Req:
    def __init__(self): self.data = {}
    def get_json(self, **kw): return self.data

req = _Req()

class Flask:
    def __init__(self, name): pass
    def route(self, path, methods=("GET",)):
        def dec(fn):
            for method in methods:
                _routes[(method, path)] = fn
            return fn
        return dec
    def run(self, host="0.0.0.0", port=5000, **kw):
        class H(BaseHTTPRequestHandler):
            def _handle(self, method):
                if method == "POST":
                    n = int(self.headers.get("Content-Length", 0))
                    req.data = json.loads(self.rfile.read(n) or b"{}") if n > 0 else {}
                fn = _routes.get((method, self.path))
                if not fn:
                    self.send_error(404); return
                res = fn()
                if isinstance(res, tuple):
                    body, ctype = res
                else:
                    body, ctype = res.encode("utf-8"), "text/html; charset=utf-8"
                self.send_response(200)
                self.send_header("Content-Type", ctype)
                self.send_header("Content-Length", str(len(body)))
                self.end_headers()
                self.wfile.write(body)
            def do_GET(self): self._handle("GET")
            def do_POST(self): self._handle("POST")
            def log_message(self, *a): pass
        ThreadingHTTPServer((host, port), H).serve_forever()

m.Flask = Flask
m.request = req
m.jsonify = lambda d: (json.dumps(d).encode("utf-8"), "application/json")
m.render_template = lambda f: (open("templates/" + f, "rb").read(), "text/html; charset=utf-8")
sys.modules["flask"] = m

import app
app.app.run(host="0.0.0.0", port=5000)
EOF
