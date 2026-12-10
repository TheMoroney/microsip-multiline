"""Exercise three simultaneous Qt SIP accounts against loopback."""
import os
import re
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
    for short, long_name in {
        "v": "via", "f": "from", "t": "to", "i": "call-id",
    }.items():
        if short in headers:
            headers.setdefault(long_name, []).extend(headers[short])
    return rows[0].split(" ", 1)[0], headers


def reply(headers, peer, registration):
    status = "200 OK" if registration else "486 Busy Here"
    lines = [f"SIP/2.0 {status}"]
    for via in headers["via"]:
        lines.append(f"Via: {via}")
    to = headers["to"][0]
    if ";tag=" not in to.lower():
        to += ";tag=local-smoke"
    lines.extend([
        f"From: {headers['from'][0]}",
        f"To: {to}",
        f"Call-ID: {headers['call-id'][0]}",
        f"CSeq: {headers['cseq'][0]}",
    ])
    if registration:
        lines.append("Contact: <sip:line-one@127.0.0.1:5060>")
        lines.append("Expires: 120")
    lines.extend(["Content-Length: 0", "", ""])
    return "\r\n".join(lines).encode()


def run_smoke(exe):
    with tempfile.TemporaryDirectory() as folder, socket.socket(
        socket.AF_INET, socket.SOCK_DGRAM
    ) as sip:
        sip.bind(("127.0.0.1", 0))
        sip.settimeout(0.2)
        endpoint = f"127.0.0.1:{sip.getsockname()[1]}"
        log_path = Path(folder) / "qt-app.log"
        environment = {**os.environ, "MICROSIP_TEST_NULL_AUDIO": "1"}
        with log_path.open("w", encoding="utf-8") as log:
            process = subprocess.Popen([
                str(exe),
                "--loopback-multiline-test",
                endpoint,
                "line-one",
                "line-two",
                "line-three",
            ], cwd=folder, stdout=log, stderr=subprocess.STDOUT,
                env=environment)

        registrations = set()
        invites = set()
        deadline = time.monotonic() + 30
        while time.monotonic() < deadline:
            if process.poll() is not None:
                if process.returncode == 0:
                    break
                raise RuntimeError(
                    f"Qt app exited with code {process.returncode}.\n"
                    f"{log_path.read_text(encoding='utf-8', errors='replace')}")
            try:
                packet, peer = sip.recvfrom(65535)
            except TimeoutError:
                continue
            method, headers = parse_packet(packet)
            identity = re.search(
                r"sip:(line-one|line-two|line-three)@", headers["from"][0],
                re.IGNORECASE)
            if identity is None:
                raise RuntimeError(f"Unexpected SIP identity in {method}.")
            line = identity[1].lower()
            if method == "REGISTER":
                registrations.add(line)
                sip.sendto(reply(headers, peer, True), peer)
            elif method == "INVITE":
                invites.add(line)
                sip.sendto(reply(headers, peer, False), peer)

        if process.poll() is None:
            process.terminate()
            process.wait(timeout=10)
        if process.returncode != 0:
            raise RuntimeError(
                f"Qt app exited with code {process.returncode}.\n"
                f"{log_path.read_text(encoding='utf-8', errors='replace')}")
        if registrations != {"line-one", "line-two", "line-three"}:
            raise RuntimeError(f"Missing registrations: {registrations}")
        if invites != {"line-one", "line-two", "line-three"}:
            raise RuntimeError(f"Missing outbound calls: {invites}")
        print("Qt app registered and called from all three identities.",
              flush=True)


if __name__ == "__main__":
    run_smoke(Path(sys.argv[1]).resolve(strict=True))
