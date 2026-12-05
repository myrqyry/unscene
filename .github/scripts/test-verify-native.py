import importlib.util
import hashlib
import http.server
import threading
import time
from contextlib import contextmanager
from pathlib import Path
import tempfile
import unittest

spec = importlib.util.spec_from_file_location("verify_native", Path(__file__).with_name("verify-native.py"))
native = importlib.util.module_from_spec(spec)
spec.loader.exec_module(native)

@contextmanager
def local_server(payload, *, delay_first=False):
    class Handler(http.server.BaseHTTPRequestHandler):
        def do_GET(self):
            self.server.requests += 1
            if delay_first and self.server.requests == 1:
                # Let the client's real socket read time out before retry.
                time.sleep(0.5)
                return
            self.send_response(200)
            self.send_header("Content-Length", str(len(payload)))
            self.end_headers()
            self.wfile.write(payload)

        def log_message(self, *args):
            pass

    with http.server.ThreadingHTTPServer(("127.0.0.1", 0), Handler) as server:
        server.requests = 0
        thread = threading.Thread(target=server.serve_forever, daemon=True)
        thread.start()
        try:
            yield server
        finally:
            server.shutdown()
            thread.join()

class NativeContract(unittest.TestCase):
    def test_download_retries_timeout_and_checks_digest(self):
        payload = b"pinned archive"
        expected = hashlib.sha256(payload).hexdigest()
        with tempfile.TemporaryDirectory() as temp, local_server(payload, delay_first=True) as server:
            target = Path(temp) / "source.tar.gz"
            native.download(f"http://127.0.0.1:{server.server_port}/source", target, expected, timeout=0.2)
            self.assertEqual(server.requests, 2)
            self.assertEqual(target.read_bytes(), payload)
            self.assertEqual(list(Path(temp).iterdir()), [target])

    def test_download_does_not_publish_corrupt_bytes(self):
        with tempfile.TemporaryDirectory() as temp, local_server(b"bad") as server:
            target = Path(temp) / "source.tar.gz"
            with self.assertRaisesRegex(RuntimeError, "SHA-256 mismatch"):
                native.download(f"http://127.0.0.1:{server.server_port}/source", target, "0" * 64)
            self.assertEqual(server.requests, 1)
            self.assertFalse(target.exists())
            self.assertEqual(list(Path(temp).iterdir()), [])

    def test_canvas_graphics_backend(self):
        for target, renderer, relative in (
            ("windows-x64", "libobs-d3d11", "Release/libobs-d3d11.dll"),
            ("macos-arm64", "libobs-opengl", "Release/libobs-opengl.dylib"),
            ("macos-x86_64", "libobs-opengl", "Release/libobs-opengl.dylib"),
        ):
            with self.subTest(target=target), tempfile.TemporaryDirectory() as temp:
                build = Path(temp)
                self.assertEqual(native.graphics_target(target), renderer)
                with self.assertRaises(RuntimeError):
                    native.graphics_binary(build, target)
                module = build / renderer / relative
                module.parent.mkdir(parents=True)
                module.write_bytes(b"fixture")
                # The locator returns a canonical absolute path. macOS /var
                # and Windows short-name TEMP paths may alias the real file.
                self.assertEqual(native.graphics_binary(build, target), module.resolve())
                module.write_bytes(b"")
                with self.assertRaises(RuntimeError):
                    native.graphics_binary(build, target)

    def test_layouts(self):
        self.assertEqual(native.module_relative_path("windows-x64", "32.2.0").as_posix(), "unscene/bin/64bit/unscene.dll")
        self.assertEqual(native.module_relative_path("windows-x64", "33.0.3").as_posix(), "unscene/unscene.dll")
        for target in ("macos-arm64", "macos-x86_64"):
            self.assertEqual(native.module_relative_path(target, "33.0.3").as_posix(), "unscene.plugin/Contents/MacOS/unscene")
        with self.assertRaises(ValueError):
            native.sdk_pin("latest")

    def test_windows_stage(self):
        for version in native.PINS:
            with self.subTest(version=version), tempfile.TemporaryDirectory() as temp:
                stage = Path(temp)
                module = stage / native.module_relative_path("windows-x64", version)
                module.parent.mkdir(parents=True)
                # Header fixture validates the stage gate, not a real PE build.
                image = bytearray(72)
                image[:2] = b"MZ"
                image[60:64] = (64).to_bytes(4, "little")
                image[64:68] = b"PE\0\0"
                image[68:70] = (0x8664).to_bytes(2, "little")
                module.write_bytes(image)
                for name in ("LICENSE", "MINGCUTE-LICENSE.txt", "MINGCUTE-NOTICE.md"):
                    (stage / "unscene" / name).write_bytes((native.ROOT / name).read_bytes())
                self.assertEqual(native.verify_stage(stage, "windows-x64", version), module)
                notice = stage / "unscene/MINGCUTE-NOTICE.md"
                notice.write_text("altered", encoding="utf-8")
                with self.assertRaises(RuntimeError):
                    native.verify_stage(stage, "windows-x64", version)
                notice.write_bytes((native.ROOT / notice.name).read_bytes())
                extra = stage / "unscene/extra.pdb"
                extra.write_bytes(b"extra")
                with self.assertRaises(RuntimeError):
                    native.verify_stage(stage, "windows-x64", version)
                extra.unlink()
                image[68:70] = (0x14c).to_bytes(2, "little")
                module.write_bytes(image)
                with self.assertRaises(RuntimeError):
                    native.verify_stage(stage, "windows-x64", version)

if __name__ == "__main__":
    unittest.main()
