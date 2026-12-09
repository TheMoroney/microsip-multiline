"""Exercise the Windows app with a disposable, local UDP SIP registrar."""
import ctypes
from ctypes import wintypes
import os
import re
import shutil
import socket
import subprocess
import sys
import tempfile
import time
from pathlib import Path


def parse_packet(data):
    text = data.decode("utf-8", errors="replace")
    rows = text.split("\r\n\r\n", 1)[0].split("\r\n")
    headers = {}
    for row in rows[1:]:
        name, sep, value = row.partition(":")
        if sep:
            headers.setdefault(name.lower(), []).append(value.strip())
    for short, long in {"v": "via", "f": "from", "t": "to", "i": "call-id", "m": "contact"}.items():
        if short in headers:
            headers.setdefault(long, []).extend(headers[short])
    return rows[0].split(" ", 1)[0], headers


def reply(headers, peer, registration):
    status = "200 OK" if registration else "486 Busy Here"
    lines = [f"SIP/2.0 {status}"]
    for index, via in enumerate(headers["via"]):
        if index == 0 and re.search(r";rport(?:;|$)", via, re.IGNORECASE):
            via = re.sub(r";rport(?=;|$)", f";rport={peer[1]};received={peer[0]}", via, flags=re.IGNORECASE)
        lines.append(f"Via: {via}")
    to = headers["to"][0]
    if ";tag=" not in to.lower():
        to += ";tag=local-smoke"
    lines.extend([f"From: {headers['from'][0]}", f"To: {to}",
                  f"Call-ID: {headers['call-id'][0]}", f"CSeq: {headers['cseq'][0]}"])
    if registration:
        for contact in headers.get("contact", []):
            if contact != "*":
                lines.append(f"Contact: {contact}")
        lines.append(f"Expires: {headers.get('expires', ['120'])[0]}")
    return ("\r\n".join(lines + ["Content-Length: 0", "", ""])).encode()


def post_command(pid, text):
    user = ctypes.WinDLL("user32", use_last_error=True)
    user.FindWindowW.argtypes = (wintypes.LPCWSTR, wintypes.LPCWSTR)
    user.FindWindowW.restype = wintypes.HWND
    user.GetWindowThreadProcessId.argtypes = (wintypes.HWND, ctypes.POINTER(wintypes.DWORD))
    user.GetWindowThreadProcessId.restype = wintypes.DWORD
    user.SendMessageTimeoutW.argtypes = (
        wintypes.HWND, wintypes.UINT, wintypes.WPARAM, wintypes.LPARAM,
        wintypes.UINT, wintypes.UINT, ctypes.POINTER(ctypes.c_size_t),
    )
    user.SendMessageTimeoutW.restype = wintypes.LPARAM

    class CopyData(ctypes.Structure):
        _fields_ = [("kind", ctypes.c_size_t), ("size", wintypes.DWORD), ("data", ctypes.c_void_p)]

    window = user.FindWindowW("MicroSIP Multi-Line", None)
    owner = wintypes.DWORD()
    if not window or not user.GetWindowThreadProcessId(window, ctypes.byref(owner)) or owner.value != pid:
        raise RuntimeError("Could not find the window of the test MicroSIP process.")
    payload = ctypes.create_unicode_buffer(text)
    # MicroSIP's COPYDATA message kind 2 queues the command on its window thread.
    message = CopyData(2, ctypes.sizeof(payload), ctypes.cast(payload, ctypes.c_void_p))
    result = ctypes.c_size_t()
    if not user.SendMessageTimeoutW(window, 0x4A, 0, ctypes.addressof(message), 2, 5000, ctypes.byref(result)):
        raise ctypes.WinError(ctypes.get_last_error())


def run_smoke(exe):
    with tempfile.TemporaryDirectory() as folder, socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as sip:
        sip.bind(("127.0.0.1", 0))
        sip.settimeout(0.2)
        endpoint = f"127.0.0.1:{sip.getsockname()[1]}"
        app = Path(folder) / exe.name
        shutil.copy2(exe, app)
        config = "[Settings]\naccountId=1\nenableLocalAccount=0\nsingleMode=0\nenableLog=1\n"
        for index, line in enumerate(("line-one", "line-two"), start=1):
            config += (
                f"\n[Account{index}]\nlabel={line}\nusername={line}\n"
                f"server={endpoint}\ndomain={endpoint}\ntransport=udp\nregisterRefresh=120\n"
            )
        app.with_suffix(".ini").write_text(config, encoding="utf-16")
        environment = {**os.environ, "MICROSIP_TEST_NULL_AUDIO": "1"}
        process = subprocess.Popen([str(app), "/minimized"], cwd=folder, env=environment)
        registrations = set()
        unregistered = set()
        invites = set()

        def wait_for(condition, description):
            deadline = time.monotonic() + 30
            while not condition():
                if process.poll() is not None:
                    raise RuntimeError(f"MicroSIP exited early ({process.returncode}).")
                if time.monotonic() >= deadline:
                    raise RuntimeError(f"Missing {description}; registered={registrations}, outbound={invites}")
                try:
                    packet, peer = sip.recvfrom(65535)
                except TimeoutError:
                    continue
                method, headers = parse_packet(packet)
                if method not in {"REGISTER", "INVITE"}:
                    continue
                identity = re.search(r"sip:(line-one|line-two)@", headers["from"][0], re.IGNORECASE)
                if identity is None:
                    raise RuntimeError(f"Unexpected SIP identity in {method}.")
                line = identity[1].lower()
                if method == "REGISTER":
                    expires = headers.get("expires", [""])[0]
                    contacts = headers.get("contact", [])
                    if expires == "0" or any(re.search(r";expires=0(?:;|$)", item) for item in contacts):
                        unregistered.add(line)
                    else:
                        registrations.add(line)
                else:
                    invites.add(line)
                sip.sendto(reply(headers, peer, method == "REGISTER"), peer)

        try:
            wait_for(lambda: registrations == {"line-one", "line-two"}, "registration requests for both lines")
            print("Both lines registered against the loopback registrar.", flush=True)
            post_command(process.pid, f"sip:600@{endpoint}")
            wait_for(lambda: "line-one" in invites, "outbound INVITE from line one")
            post_command(process.pid, "/account:2")
            post_command(process.pid, f"sip:601@{endpoint}")
            wait_for(lambda: "line-two" in invites, "outbound INVITE from line two")
            if unregistered:
                raise RuntimeError(f"Selecting a line unregistered {unregistered}.")
            print("Outgoing INVITEs used both selected identities without unregistering either line.", flush=True)
        except Exception:
            log_path = app.with_name(app.stem + "_log.txt")
            if log_path.exists():
                print(log_path.read_bytes()[-15000:].decode("utf-8", errors="replace"), flush=True)
            raise
        finally:
            process.terminate()
            process.wait(timeout=10)


if __name__ == "__main__":
    run_smoke(Path(sys.argv[1]).resolve(strict=True))
