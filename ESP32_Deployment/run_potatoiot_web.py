"""Run the PotatoIoT page locally with genuine desktop INT8 inference.

This PC mode supports importing images. Camera capture remains on the two boards;
the local page explicitly disables it. No model or training artifact is modified.
"""
import argparse
import email.policy
from email.parser import BytesParser
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
import json
from pathlib import Path
import secrets
import sys
import threading
import time
from urllib.parse import parse_qs, urlsplit

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "V2"))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--port", type=int, default=8765)
    args = parser.parse_args()
    print("PotatoIoT: chargement du modele INT8 pour le mode PC...", flush=True)
    from potatoiot_common import tf, np, configure, sha256, ARTIFACTS
    configure()
    model = ARTIFACTS / "run_01/PotatoIoT_V2_int8.tflite"
    selected = json.loads((ARTIFACTS / "final_selection.json").read_text())
    if sha256(model) != selected["int8_sha256"]:
        raise SystemExit("PotatoIoT: le modele differe de la version validee.")
    classes = json.loads((ARTIFACTS / "run_01/evaluation.json").read_text())["classes"]
    interpreter = tf.lite.Interpreter(model_path=str(model), num_threads=4)
    interpreter.allocate_tensors()
    inp, out = interpreter.get_input_details()[0], interpreter.get_output_details()[0]
    if inp["dtype"] != np.int8 or out["dtype"] != np.int8:
        raise SystemExit("PotatoIoT: modele INT8 attendu.")
    scale, zero = inp["quantization"]
    out_scale, out_zero = out["quantization"]
    guard, inference = threading.RLock(), threading.Lock()
    state = dict(boot_id=secrets.randbits(32), has_result=False, status="waiting", message="",
                 version=0, sequence=0, accepted=0, rejected=0, source="import", engine="desktop",
                 camera_ready=False, camera_age_ms=None, action_busy=False, age_ms=None,
                 inference_ms=0, total_ms=0, classes=classes, probabilities=[0,0,0], predicted_index=0)
    jpeg, updated = b"", 0.0

    class Handler(BaseHTTPRequestHandler):
        def send(self, code, body, content_type="application/json; charset=utf-8", headers=None):
            if isinstance(body, dict): body = json.dumps(body).encode()
            elif isinstance(body, str): body = body.encode()
            self.send_response(code)
            self.send_header("Content-Type", content_type)
            self.send_header("Content-Length", str(len(body)))
            self.send_header("Cache-Control", "no-store")
            for key, value in (headers or {}).items(): self.send_header(key, str(value))
            self.end_headers()
            self.wfile.write(body)

        def do_GET(self):
            route = urlsplit(self.path)
            if route.path == "/":
                self.send(200, (ROOT / "ESP32_Deployment/web/index.html").read_bytes(), "text/html; charset=utf-8")
            elif route.path == "/api/status":
                with guard:
                    reply = dict(state)
                    reply["age_ms"] = int((time.monotonic()-updated)*1000) if jpeg else None
                self.send(200, reply)
            elif route.path == "/photo.jpg":
                query = parse_qs(route.query)
                with guard:
                    matching = query.get("v") == [str(state["version"])] and query.get("b") == [str(state["boot_id"])]
                    picture = jpeg
                    headers = {"X-PotatoIoT-Version":state["version"], "X-PotatoIoT-Boot":state["boot_id"]}
                if not picture: self.send(404, {"error":"Aucune image analysee."})
                elif not matching: self.send(409, {"error":"Nouvelle image disponible."})
                else: self.send(200, picture, "image/jpeg", headers)
            else: self.send(404, {"error":"Page introuvable."})

        def do_POST(self):
            nonlocal jpeg, updated
            if self.path == "/api/capture":
                self.send(503, {"error":"Mode PC : la capture requiert les firmwares S3 et camera et une liaison UART fonctionnelle."}); return
            if self.path != "/api/import": self.send(404, {"error":"Action inconnue."}); return
            if not inference.acquire(blocking=False): self.send(409, {"error":"Analyse deja en cours."}); return
            try:
                self.connection.settimeout(15)
                length = int(self.headers.get("Content-Length", "0"))
                content_type = self.headers.get("Content-Type", "")
                if not 0 < length <= 70*1024: raise ValueError("Import trop volumineux.")
                if "\r" in content_type or "\n" in content_type: raise ValueError("Entete invalide.")
                body = self.rfile.read(length)
                if len(body) != length: raise ValueError("Import incomplet.")
                message = BytesParser(policy=email.policy.default).parsebytes(
                    ("Content-Type: " + content_type + "\r\nMIME-Version: 1.0\r\n\r\n").encode() + body)
                parts = list(message.iter_parts()) if message.is_multipart() else []
                if len(parts) != 1 or parts[0].get_param("name", header="content-disposition") != "image":
                    raise ValueError("Un fichier image est requis.")
                image_bytes = parts[0].get_payload(decode=True)
                if not image_bytes or len(image_bytes) > 60*1024 or image_bytes[:2] != b"\xff\xd8":
                    raise ValueError("JPEG de 60 Kio maximum requis.")
                start = time.perf_counter()
                image = tf.io.decode_jpeg(image_bytes, channels=3)
                if tuple(image.shape) != (240,320,3): raise ValueError("Image 320x240 requise ; utilisez le bouton Importer.")
                with guard: state.update(status="analyzing", action_busy=True, message="")
                resized = tf.image.resize(tf.cast(image, tf.float32),(64,64)).numpy()/255.0
                quantized = np.clip(np.rint(resized/scale+zero),-128,127).astype(np.int8)
                interpreter.set_tensor(inp["index"],quantized[None])
                begin = time.perf_counter(); interpreter.invoke(); elapsed = (time.perf_counter()-begin)*1000
                scores = (interpreter.get_tensor(out["index"])[0].astype(np.float32)-out_zero)*out_scale
                with guard:
                    state["version"] += 1
                    state.update(has_result=True, status="ready", action_busy=False, sequence=state["version"],
                                 accepted=state["accepted"]+1, probabilities=scores.tolist(), predicted_index=int(scores.argmax()),
                                 inference_ms=elapsed,total_ms=(time.perf_counter()-start)*1000)
                    jpeg, updated = image_bytes, time.monotonic()
                    request = state["version"]
                print(f"PotatoIoT PC INT8: {classes[int(scores.argmax())]} | {float(scores.max()):.2%} | {elapsed:.2f} ms",flush=True)
                self.send(202, {"request_id":request})
            except Exception as error:
                with guard: state.update(status="error", action_busy=False, message="Import refuse ; dernier resultat conserve.")
                self.send(400, {"error":str(error)})
            finally: inference.release()

        def log_message(self, *_): pass

    server = ThreadingHTTPServer(("127.0.0.1",args.port),Handler)
    print(f"PotatoIoT pret : http://127.0.0.1:{args.port}/ | mode PC, modele INT8 reel", flush=True)
    try: server.serve_forever()
    except KeyboardInterrupt: pass
    finally: server.server_close()


if __name__ == "__main__": main()
