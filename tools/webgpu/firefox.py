#!/usr/bin/env python3
"""Does the browser build run in Firefox?  tools/webgpu/firefox.py [--seconds 40] [--args "..."] [--pref name=value]...
A headless Firefox with a profile of its own, driven by Marionette. Prints what the page says and leaves a picture."""
import argparse, base64, json, os, pathlib, socket, subprocess, sys, tempfile, time, urllib.parse
here = pathlib.Path(__file__).resolve().parent
a = argparse.ArgumentParser()
a.add_argument("--seconds", type=float, default=40)
a.add_argument("--args", default="")
a.add_argument("--pref", action="append", default=[])
a.add_argument("--out", default="shots/web/firefox.png")
a.add_argument("--port", type=int, default=8901)
a.add_argument("--url", help="a server that runs already")
a.add_argument("--script", help="a file as for browse.py: wait, click X Y, drag X Y X Y, move X Y, key NAME, shot NAME; carried out once the game is shown")
a = a.parse_args()
import signal; signal.signal(signal.SIGTERM, lambda *_: sys.exit(1))         # so that the browser and the server end with us
with tempfile.TemporaryDirectory(dir=os.environ.get("TMP_FIREFOX", str(pathlib.Path.home()))) as home:
    prefs = {"marionette.port": 2829, "browser.shell.checkDefaultBrowser": False, "datareporting.policy.dataSubmissionEnabled": False, "app.update.enabled": False} | dict(p.split("=", 1) for p in a.pref)
    say = lambda v: v if v in ("true", "false") else json.dumps(v) if not str(v).lstrip("-").isdigit() or isinstance(v, int) else v
    (pathlib.Path(home) / "user.js").write_text("".join(f"user_pref({json.dumps(k)}, {say(v)});\n" for k, v in prefs.items()))
    server = None if a.url else subprocess.Popen([sys.executable, here / "serve.py", "--port", str(a.port)], stdout=subprocess.DEVNULL)
    fox = subprocess.Popen(["firefox", "--headless", "--no-remote", "--profile", home, "--marionette", "--width", "1280", "--height", "720"], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    try:
        for _ in range(100):
            try: s = socket.create_connection(("127.0.0.1", 2829), 1); break
            except OSError: time.sleep(0.3)
        s.settimeout(60)
        f = s.makefile("rb")
        def hear():
            n = b""
            while (c := f.read(1)) != b":": n += c
            return json.loads(f.read(int(n)))
        hear(); k = 0
        def do(name, **args):
            global k
            k += 1
            m = json.dumps([0, k, name, args]).encode()
            s.sendall(str(len(m)).encode() + b":" + m)
            r = hear()
            if r[2]: raise SystemExit(f"{name}: {r[2].get('message')}")
            return r[3]
        do("WebDriver:NewSession")
        do("WebDriver:Navigate", url=(a.url or f"http://127.0.0.1:{a.port}/") + "?" + urllib.parse.quote(a.args))
        script = "return [window.ww2Said || [], document.getElementById('word').textContent, !!navigator.gpu, navigator.userAgent]"
        seen, t0 = 0, time.time()
        while time.time() < t0 + a.seconds:
            said, word, gpu, agent = do("WebDriver:ExecuteScript", script=script, args=[])["value"]
            for l in said[seen:]: print(f"{time.time() - t0:6.1f}  {l[:300]}", flush=True)
            seen = len(said)
            if a.script and any(l.startswith("shown") for l in said): break
            time.sleep(1)
        def mouse(*acts): do("WebDriver:PerformActions", actions=[{"type": "pointer", "id": "hand", "parameters": {"pointerType": "mouse"}, "actions": list(acts)}])
        to = lambda x, y, ms=30: {"type": "pointerMove", "x": int(x), "y": int(y), "duration": ms, "origin": "viewport"}
        KEYS = {"Escape": "\ue00c", "Enter": "\ue007", "Space": " ", "Shift": "\ue008"}
        for l in pathlib.Path(a.script).read_text().splitlines() if a.script else []:
            w = l.split("#")[0].split()
            if not w: continue
            n = [float(v) for v in w[1:] if v.replace(".", "", 1).lstrip("-").isdigit()]
            b = 2 if w[-1] == "right" else 0
            if w[0] == "wait": time.sleep(n[0])
            elif w[0] == "shot": (pathlib.Path(a.out).parent / (w[1] + ".png")).write_bytes(base64.b64decode(do("WebDriver:TakeScreenshot", full=False)["value"])); print(f"{time.time() - t0:6.1f}  picture {w[1]}", flush=True)
            elif w[0] == "move": mouse(to(*n))
            elif w[0] == "click": mouse(to(n[0], n[1]), {"type": "pointerDown", "button": b}, {"type": "pause", "duration": 60}, {"type": "pointerUp", "button": b})
            elif w[0] == "drag":
                k = 14
                mouse(to(n[0], n[1]), {"type": "pointerDown", "button": b}, *[to(n[0] + (n[2] - n[0]) * i / k, n[1] + (n[3] - n[1]) * i / k, 40) for i in range(1, k + 1)], {"type": "pointerUp", "button": b})
            elif w[0] == "key":
                v = KEYS.get(w[1], w[1])
                do("WebDriver:PerformActions", actions=[{"type": "key", "id": "keys", "actions": [{"type": "keyDown", "value": v}, {"type": "pause", "duration": 60}, {"type": "keyUp", "value": v}]}])
        said, word, gpu, agent = do("WebDriver:ExecuteScript", script=script, args=[])["value"]
        print(agent, "| navigator.gpu:", gpu, "| curtain:", word)
        pathlib.Path(a.out).write_bytes(base64.b64decode(do("WebDriver:TakeScreenshot", full=False)["value"]))
    finally:
        fox.terminate(); server and server.terminate(); fox.wait(20)
