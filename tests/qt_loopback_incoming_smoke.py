"""Exercise an incoming call against the Qt app."""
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
    return rows[0], headers


def register_reply(headers, peer):
    lines = ["SIP/2.0 200 OK"]
    for via in headers["via"]:
        lines.append(f"Via: {via}")
    lines.extend([
        f"From: {headers['from'][0]}",
        f"To: {headers['to'][0]}",
        f"Call-ID: {headers['call-id'][0]}",
        f"CSeq: {headers['cseq'][0]}",
        "Contact: <sip:line-one@127.0.0.1:5060>",
        "Expires: 120",
        "Content-Length: 0",
        "",
        "",
    ])
    return "\r\n".join(lines).encode()


def incoming_invite(server_port):
    branch = "z9hG4bK-incoming-smoke"
    sdp = (
        "v=0\r\n"
        "o=caller 0 0 IN IP4 127.0.0.1\r\n"
        "s=-\r\n"
        "c=IN IP4 127.0.0.1\r\n"
        "t=0 0\r\n"
        "m=audio 4000 RTP/AVP 0\r\n"
        "a=rtpmap:0 PCMU/8000\r\n"
    )
    lines = [
        "INVITE sip:line-one@127.0.0.1 SIP/2.0",
        f"Via: SIP/2.0/UDP 127.0.0.1:{server_port};branch={branch}",
        "From: <sip:caller@127.0.0.1>;tag=caller-smoke",
        "To: <sip:line-one@127.0.0.1>",
        "Call-ID: incoming-smoke",
        "CSeq: 1 INVITE",
        "Contact: <sip:caller@127.0.0.1>",
        "Content-Type: application/sdp",
        f"Content-Length: {len(sdp.encode())}",
        "",
        sdp,
    ]
    return "\r\n".join(lines).encode()


def ack(server_port, to_header):
    lines = [
        "ACK sip:line-one@127.0.0.1 SIP/2.0",
        f"Via: SIP/2.0/UDP 127.0.0.1:{server_port};branch=z9hG4bK-ack",
        "From: <sip:caller@127.0.0.1>;tag=caller-smoke",
        f"To: {to_header}",
        "Call-ID: incoming-smoke",
        "CSeq: 1 ACK",
        "Content-Length: 0",
        "",
        "",
    ]
    return "\r\n".join(lines).encode()


def bye(server_port, to_header):
    lines = [
        "BYE sip:line-one@127.0.0.1 SIP/2.0",
        f"Via: SIP/2.0/UDP 127.0.0.1:{server_port};branch=z9hG4bK-bye",
        "From: <sip:caller@127.0.0.1>;tag=caller-smoke",
        f"To: {to_header}",
        "Call-ID: incoming-smoke",
        "CSeq: 2 BYE",
        "Content-Length: 0",
        "",
        "",
    ]
    return "\r\n".join(lines).encode()


def run_smoke(exe):
    with tempfile.TemporaryDirectory() as folder, socket.socket(
        socket.AF_INET, socket.SOCK_DGRAM
    ) as sip:
        sip.bind(("127.0.0.1", 0))
        sip.settimeout(0.2)
        server_port = sip.getsockname()[1]
        endpoint = f"127.0.0.1:{server_port}"
        log_path = Path(folder) / "qt-app.log"
        environment = {
            **__import__("os").environ,
            "MICROSIP_TEST_NULL_AUDIO": "1",
            "MICROSIP_TEST_AUTOANSWER": "1",
        }
        with log_path.open("w", encoding="utf-8") as log:
            process = subprocess.Popen([
                str(exe),
                "--loopback-incoming-test",
                endpoint,
                "line-one",
            ], cwd=folder, stdout=log, stderr=subprocess.STDOUT,
                env=environment)

        app_peer = None
        registered = False
        answered = False
        bye_sent = False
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
            request_line, headers = parse_packet(packet)
            if request_line.startswith("REGISTER"):
                app_peer = peer
                registered = True
                sip.sendto(register_reply(headers, peer), peer)
                sip.sendto(incoming_invite(server_port), peer)
            elif request_line.startswith("SIP/2.0 200"):
                if not answered:
                    answered = True
                    sip.sendto(ack(server_port, headers["to"][0]), peer)
                    sip.sendto(bye(server_port, headers["to"][0]), peer)
                    bye_sent = True
            elif request_line.startswith("SIP/2.0"):
                continue

        if process.poll() is None:
            process.terminate()
            process.wait(timeout=10)
        if process.returncode != 0:
            raise RuntimeError(
                f"Qt app exited with code {process.returncode}.\n"
                f"{log_path.read_text(encoding='utf-8', errors='replace')}")
        if not (registered and app_peer and answered and bye_sent):
            raise RuntimeError(
                "Missing incoming-call traffic: "
                f"registered={registered}, answered={answered}, "
                f"bye_sent={bye_sent}")
        print("Qt app answered and disconnected an incoming call.",
              flush=True)


if __name__ == "__main__":
    run_smoke(Path(sys.argv[1]).resolve(strict=True))
