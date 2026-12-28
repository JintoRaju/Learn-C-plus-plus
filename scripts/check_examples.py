#!/usr/bin/env python3
"""Build each lesson separately, run it, and optionally exercise local networking."""
import argparse
import concurrent.futures
import hashlib
import os
from pathlib import Path
import selectors
import shutil
import socket
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]
CPP23_DIR = "Modern Fundamentals/09. C++23 expected/"
SECTIONS = ("Basics", "Modern Fundamentals", "Modern type wrappers", "STLS",
            "STL algorithms", "Advanced", "DSA", "Design Patterns", "Networking")


def run(command, **kwargs):
    return subprocess.run(command, capture_output=True, text=True, encoding="utf-8",
                          errors="replace", timeout=60, **kwargs)


def check_one(source, build, args):
    relative = source.relative_to(ROOT).as_posix()
    name = hashlib.sha256(relative.encode()).hexdigest()[:16]
    binary = build / (name + (".exe" if os.name == "nt" else ""))
    standard = "c++23" if relative.startswith(CPP23_DIR) else "c++20"
    command = [args.cxx, "-std=" + standard, "-Wall", "-Wextra", "-Wpedantic",
               "-Werror", "-pthread", "-UNDEBUG", "-g", str(source), "-o", str(binary)]
    if args.sanitize:
        command += ["-fsanitize=address,undefined", "-fno-omit-frame-pointer"]
    try:
        built = run(command)
        if built.returncode:
            return relative, None, "compile/link failed:\n" + built.stderr
        # With no args networking lessons show usage, not a listening server.
        executed = run([str(binary)], cwd=build)
        if executed.returncode:
            return relative, None, f"exit {executed.returncode}:\n{executed.stdout}\n{executed.stderr}"
        if executed.stderr:
            return relative, None, "unexpected stderr:\n" + executed.stderr
        return relative, binary, ""
    except (OSError, subprocess.TimeoutExpired) as exc:
        return relative, None, str(exc)


def read_exact(client, size):
    result = bytearray()
    while len(result) < size:
        chunk = client.recv(size - len(result))
        if not chunk:
            raise AssertionError("peer closed before echo was complete")
        result.extend(chunk)
    return bytes(result)


def network_checks(binaries, build, skip_uds):
    """Run only local, isolated examples; never broadcast on the network."""
    by_folder = {Path(path).parent.name: binary for path, binary in binaries.items()
                 if path.startswith("Networking/")}
    payload = bytes(range(256)) * 4  # exactly 1024 bytes, including embedded NULs
    large = payload * 32

    def start(folder, mode, test):
        with tempfile.TemporaryDirectory(prefix="net-", dir=build) as directory, \
                tempfile.TemporaryFile() as errors:
            server = subprocess.Popen([str(by_folder[folder]), mode], cwd=directory,
                                      stdout=subprocess.PIPE, stderr=errors)
            try:
                # Every server announces readiness *after* successful bind.
                with selectors.DefaultSelector() as selector:
                    selector.register(server.stdout, selectors.EVENT_READ)
                    if not selector.select(timeout=8):
                        raise AssertionError(f"{folder}: server did not become ready")
                    line = server.stdout.readline()
                    if not line:
                        errors.seek(0)
                        details = errors.read().decode("utf-8", errors="replace").strip()
                        raise AssertionError(f"{folder}: server failed to start: {details}")
                test(directory)
            finally:
                if server.poll() is None:
                    server.terminate()
                try:
                    server.wait(timeout=3)
                except subprocess.TimeoutExpired:
                    server.kill()
                    server.wait(timeout=3)
                server.stdout.close()
        print(f"PASS network {folder} ({mode})", flush=True)

    def stream(port, count=1):
        def test(_directory):
            clients = [socket.create_connection(("127.0.0.1", port), timeout=5)
                       for _ in range(count)]
            try:
                # Keep several connections open together to test independent
                # progress in select/poll and threaded lessons.
                for client in clients:
                    client.sendall(large)
                for client in clients:
                    if read_exact(client, len(large)) != large:
                        raise AssertionError("TCP echo mismatch")
                    client.sendall(payload)
                    if read_exact(client, len(payload)) != payload:
                        raise AssertionError("TCP full-buffer echo mismatch")
                    client.shutdown(socket.SHUT_WR)
                    if client.recv(1):
                        raise AssertionError("unexpected bytes after shutdown")
            finally:
                for client in clients:
                    client.close()
        return test

    def udp(_directory):
        with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as client:
            client.settimeout(5)
            client.connect(("127.0.0.1", 8080))
            for message in (payload, b""):
                client.send(message)
                if client.recv(2048) != message:
                    raise AssertionError("UDP echo mismatch")

    def uds(directory):
        with socket.socket(socket.AF_UNIX, socket.SOCK_STREAM) as client:
            client.settimeout(5)
            client.connect(str(Path(directory) / "learn_cpp_uds.sock"))
            client.sendall(large)
            if read_exact(client, len(large)) != large:
                raise AssertionError("UDS echo mismatch")

    start("02.UDP Client Server", "server", udp)
    start("03. TCP Client Server", "server", stream(9090))
    start("04. NonBlocking Sockets", "server", stream(9091))
    start("05.Select Poll", "select", stream(9092, 3))
    start("05.Select Poll", "poll", stream(9092, 3))
    start("06.MULTITHREADED TCP SERVER", "server", stream(9093, 3))
    start("07.ThreadPool Server", "server", stream(9094, 3))
    if skip_uds:
        print("SKIP network 08. Unix Domain Sockets (explicit --skip-uds)")
    else:
        start("08. Unix Domain Sockets", "server", uds)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cxx", default=os.environ.get("CXX", "g++"))
    parser.add_argument("--jobs", type=int, default=min(4, os.cpu_count() or 1))
    parser.add_argument("--include-cpp23", action="store_true", help="include std::expected lesson")
    parser.add_argument("--network", action="store_true", help="run Linux loopback socket tests")
    parser.add_argument("--skip-uds", action="store_true", help="skip AF_UNIX integration in restricted environments")
    parser.add_argument("--sanitize", action="store_true", help="enable ASan and UBSan")
    args = parser.parse_args()
    if args.jobs < 1:
        parser.error("--jobs must be positive")
    if not shutil.which(args.cxx):
        parser.error(f"compiler not found: {args.cxx}")
    if args.skip_uds and not args.network:
        parser.error("--skip-uds requires --network")
    if args.network and not sys.platform.startswith("linux"):
        parser.error("--network requires Linux (including WSL)")

    sources = sorted(p for section in SECTIONS for p in (ROOT / section).rglob("*.cpp"))
    selected = []
    skipped = []
    for source in sources:
        rel = source.relative_to(ROOT).as_posix()
        if rel.startswith(CPP23_DIR) and not args.include_cpp23:
            skipped.append(rel)
        elif rel.startswith("Networking/") and not sys.platform.startswith("linux"):
            skipped.append(rel)
        else:
            selected.append(source)
    if not selected:
        parser.error("no lessons found")
    for source in skipped:
        print("SKIP", source)

    with tempfile.TemporaryDirectory(prefix="learn-cpp-") as directory:
        build = Path(directory)
        binaries = {}
        failures = []
        with concurrent.futures.ThreadPoolExecutor(max_workers=args.jobs) as pool:
            futures = [pool.submit(check_one, p, build, args) for p in selected]
            for future in concurrent.futures.as_completed(futures):
                path, binary, error = future.result()
                if error:
                    failures.append(path)
                    print(f"FAIL {path}\n{error}", flush=True)
                else:
                    binaries[path] = binary
                    print(f"PASS {path}", flush=True)
        if not failures and args.network:
            try:
                network_checks(binaries, build, args.skip_uds)
            except (OSError, AssertionError, KeyError, subprocess.SubprocessError) as exc:
                failures.append("network integration")
                print(f"FAIL network integration: {exc}", file=sys.stderr)
        print(f"\n{len(binaries)}/{len(selected)} examples built and ran; "
              f"{len(skipped)} skipped; {len(failures)} failures.")
        return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())
