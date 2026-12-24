#!/usr/bin/env python3
"""
End-to-end localhost TCP WebSocket mock of The Aura Studio (SmartLight WebServerManager.cpp).
Compiles and executes a real C++ POSIX TCP client using firmware/src/net/ws_protocol.h
and firmware/src/types.h to verify seamless two-way communication BEFORE returning to Hyderabad!
"""
import base64
import hashlib
import json
import os
import socket
import struct
import subprocess
import tempfile
import threading
import time

GUID = "258EAFA5-E914-47DA-95CA-C5AB0C5B11DC"

def ws_encode_server(opcode: int, payload: bytes, fin: bool = True) -> bytes:
    b0 = (0x80 if fin else 0x00) | opcode
    n = len(payload)
    if n <= 125:
        hdr = bytes([b0, n])
    else:
        hdr = struct.pack("!BBH", b0, 126, n)
    return hdr + payload

def ws_read_client_frame(conn: socket.socket):
    def recv_exact(k):
        buf = bytearray()
        while len(buf) < k:
            chunk = conn.recv(k - len(buf))
            if not chunk:
                return None
            buf.extend(chunk)
        return bytes(buf)

    hdr = recv_exact(2)
    if not hdr:
        return None, None
    op = hdr[0] & 0x0F
    masked = (hdr[1] & 0x80) != 0
    assert masked, "RFC 6455 violation: client frame must be masked!"
    ln = hdr[1] & 0x7F
    if ln == 126:
        ext = recv_exact(2)
        ln = struct.unpack("!H", ext)[0]
    elif ln == 127:
        ext = recv_exact(8)
        ln = struct.unpack("!Q", ext)[0]
    mask = recv_exact(4)
    data = bytearray(recv_exact(ln))
    for i in range(ln):
        data[i] ^= mask[i & 3]
    return op, bytes(data)

class MockAuraHub:
    """Matches SmartLight/firmware/src/WebServerManager.cpp /ws contract verbatim."""
    def __init__(self):
        self.state = {
            "isMasterOn": True,
            "masterBrightness": 80,
            "contrastRatio": 15,
            "syncCorners": True,
            "activePreset": "cyberpunk",
            "firmwareVersion": "03.02.000",
            "network": {"hubIp": "127.0.0.1"},
            "devices": {
                "desk": {
                    "power": True, "brightness": 90, "color": "#ec4899",
                    "effect": "cyberpulse", "speed": 65, "intensity": 80,
                    "hasGradient": True,
                    "gradientStops": ["#a5f3fc", "#f472b6", "#c084fc", "#fef08a"]
                },
                "wizLeft": {"power": True, "brightness": 70, "mode": "rgb", "color": "#1e40af", "kelvin": 4000},
                "wizRight": {"power": True, "brightness": 70, "mode": "rgb", "color": "#1e40af", "kelvin": 4000},
            },
            "telemetry": {"fps": 60, "uptime": 1234},
        }
        self.received_updates = []
        self.got_pong = False
        self.srv = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        self.srv.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
        self.srv.bind(("127.0.0.1", 0))
        self.port = self.srv.getsockname()[1]
        self.srv.listen(4)
        self.stop_ev = threading.Event()
        self.conn_count = 0

    def state_packet(self) -> bytes:
        return json.dumps({"type": "state", "payload": self.state}, separators=(",", ":")).encode("utf-8")

    def run(self):
        self.srv.settimeout(0.3)
        while not self.stop_ev.is_set():
            try:
                conn, _ = self.srv.accept()
            except socket.timeout:
                continue
            self.conn_count += 1
            self.handle_client(conn, self.conn_count)

    def handle_client(self, conn: socket.socket, conn_id: int):
        conn.settimeout(3.0)
        try:
            req = b""
            while b"\r\n\r\n" not in req:
                chunk = conn.recv(1024)
                if not chunk:
                    return
                req += chunk
            text = req.decode("ascii", errors="replace")
            key = None
            for line in text.split("\r\n"):
                if line.lower().startswith("sec-websocket-key:"):
                    key = line.split(":", 1)[1].strip()
            assert key, "Missing Sec-WebSocket-Key"
            accept = base64.b64encode(hashlib.sha1((key + GUID).encode()).digest()).decode()
            conn.sendall(
                f"HTTP/1.1 101 Switching Protocols\r\n"
                f"Upgrade: websocket\r\n"
                f"Connection: Upgrade\r\n"
                f"Sec-WebSocket-Accept: {accept}\r\n\r\n".encode("ascii")
            )
            # Immediate initial state push (matches WebServerManager WS_EVT_CONNECT!)
            conn.sendall(ws_encode_server(0x1, self.state_packet()))

            if conn_id == 1:
                # 1) Send a WS Ping to verify client replies with masked Pong!
                conn.sendall(ws_encode_server(0x9, b"AURA"))
                # 2) Simulate phone dashboard changing preset to sunset!
                self.state["activePreset"] = "sunset"
                self.state["devices"]["desk"]["color"] = "#f43f5e"
                conn.sendall(ws_encode_server(0x1, self.state_packet()))

            while not self.stop_ev.is_set():
                op, data = ws_read_client_frame(conn)
                if op is None or op == 0x8:
                    break
                if op == 0xA and data == b"AURA":
                    self.got_pong = True
                    continue
                if op == 0x1:
                    msg = json.loads(data.decode("utf-8"))
                    if msg.get("type") == "getState":
                        conn.sendall(ws_encode_server(0x1, self.state_packet()))
                    elif msg.get("type") == "update":
                        pl = msg["payload"]
                        self.received_updates.append(pl)
                        for k in ("isMasterOn", "masterBrightness", "contrastRatio", "activePreset"):
                            if k in pl:
                                self.state[k] = pl[k]
                        if "desk" in pl:
                            self.state["devices"]["desk"].update(pl["desk"])
                        if "wizLeft" in pl:
                            self.state["devices"]["wizLeft"].update(pl["wizLeft"])
                        if "wizRight" in pl:
                            self.state["devices"]["wizRight"].update(pl["wizRight"])
                        # Echo authoritative broadcast back to bunny!
                        conn.sendall(ws_encode_server(0x1, self.state_packet()))
                        # Simulate abrupt hub reboot after 3rd update on conn 1
                        if conn_id == 1 and len(self.received_updates) >= 3:
                            break
        finally:
            conn.close()

CPP_HARNESS = r"""
#include <arpa/inet.h>
#include <cassert>
#include <cstdio>
#include <cstring>
#include <iostream>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
#include <vector>
#include "types.h"
#include "net/ws_protocol.h"

static int connectWs(int port) {
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    assert(fd >= 0);
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(static_cast<uint16_t>(port));
    inet_pton(AF_INET, "127.0.0.1", &addr.sin_addr);
    assert(connect(fd, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) == 0);

    uint8_t nonce[16] = {1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16};
    char key[32];
    assert(encodeBase64(nonce, 16, key, sizeof(key)) > 0);
    char req[256];
    snprintf(req, sizeof(req),
             "GET /ws HTTP/1.1\r\nHost: 127.0.0.1\r\nUpgrade: websocket\r\n"
             "Connection: Upgrade\r\nSec-WebSocket-Key: %s\r\nSec-WebSocket-Version: 13\r\n\r\n", key);
    assert(send(fd, req, strlen(req), 0) > 0);

    std::string hdr;
    char ch;
    while (hdr.find("\r\n\r\n") == std::string::npos) {
        ssize_t r = recv(fd, &ch, 1, 0);
        assert(r == 1);
        hdr.push_back(ch);
    }
    auto eol = hdr.find("\r\n");
    assert(isHttp101Upgrade(hdr.substr(0, eol).c_str()));
    return fd;
}

static void sendMasked(int fd, uint8_t op, const uint8_t* data, uint32_t len) {
    uint8_t mask[4] = {0x12, 0x34, 0x56, 0x78};
    uint8_t buf[600];
    uint32_t n = encodeWsMaskedFrame(op, data, len, mask, buf, sizeof(buf));
    assert(n > 0);
    assert(send(fd, buf, n, 0) == static_cast<ssize_t>(n));
}

static std::string recvTextHandlingPing(int fd, WsFrameDecoder& dec) {
    uint8_t b;
    while (recv(fd, &b, 1, 0) == 1) {
        WsRxEvent ev = dec.feed(b);
        if (ev == WsRxEvent::PING) {
            sendMasked(fd, 0x8A, dec.ctrlPayload(), static_cast<uint32_t>(dec.ctrlLength()));
        } else if (ev == WsRxEvent::TEXT) {
            return std::string(dec.textPayload(), dec.textLength());
        } else if (ev == WsRxEvent::CLOSE || ev == WsRxEvent::ERROR) {
            return "";
        }
    }
    return "";
}

int main(int argc, char** argv) {
    (void)argc;
    int port = atoi(argv[1]);
    WsFrameDecoder dec;
    dec.reset();

    // Connection 1: Initial push + server Ping/Pong + phone dashboard change + 3 Bunny commands!
    int fd = connectWs(port);
    std::string s1 = recvTextHandlingPing(fd, dec);
    assert(s1.find("\"cyberpunk\"") != std::string::npos);
    assert(s1.find("gradientStops") != std::string::npos);

    // Server sends Ping("AURA") then phone push("sunset")
    std::string s2 = recvTextHandlingPing(fd, dec);
    assert(s2.find("\"sunset\"") != std::string::npos);

    // Send asymmetric preset (tokyo-dusk), brightness(65), contrast(35)
    AuraScene tokyo = {
        "tokyo-dusk", "TOKYO DUSK", true, 85, 20,
        "#d946ef", 90, "spatial-flow", 50, 80,
        70, "rgb", "#00f2fe", 4000,
        70, "rgb", "#7c3aed", 4000,
        0, 0, 0
    };
    char json[520];
    int n = formatAuraSceneJson(tokyo, json, sizeof(json));
    sendMasked(fd, 0x81, reinterpret_cast<const uint8_t*>(json), static_cast<uint32_t>(n));
    std::string echo1 = recvTextHandlingPing(fd, dec);
    assert(echo1.find("\"tokyo-dusk\"") != std::string::npos);
    assert(echo1.find("\"#00f2fe\"") != std::string::npos && echo1.find("\"#7c3aed\"") != std::string::npos);

    n = formatAuraBrightnessJson(65, json, sizeof(json));
    sendMasked(fd, 0x81, reinterpret_cast<const uint8_t*>(json), static_cast<uint32_t>(n));
    std::string echo2 = recvTextHandlingPing(fd, dec);
    assert(echo2.find("\"masterBrightness\":65") != std::string::npos);

    n = formatAuraContrastJson(35, json, sizeof(json));
    sendMasked(fd, 0x81, reinterpret_cast<const uint8_t*>(json), static_cast<uint32_t>(n));
    std::string echo3 = recvTextHandlingPing(fd, dec);
    assert(echo3.find("\"contrastRatio\":35") != std::string::npos);
    close(fd);

    // Connection 2: Simulate reconnect after Aura Hub restart & verify state persisted!
    int fd2 = connectWs(port);
    dec.reset();
    std::string sRe = recvTextHandlingPing(fd2, dec);
    assert(sRe.find("\"tokyo-dusk\"") != std::string::npos);
    assert(sRe.find("\"masterBrightness\":65") != std::string::npos);

    // App-layer keepalive getState
    n = formatAuraGetStateJson(json, sizeof(json));
    sendMasked(fd2, 0x81, reinterpret_cast<const uint8_t*>(json), static_cast<uint32_t>(n));
    std::string sAlive = recvTextHandlingPing(fd2, dec);
    assert(sAlive.find("\"type\":\"state\"") != std::string::npos);
    sendMasked(fd2, 0x88, nullptr, 0);
    close(fd2);

    std::cout << "[PASS] Live TCP two-way RFC 6455 E2E verified against mock Aura Studio!\n";
    return 0;
}
"""

def main():
    hub = MockAuraHub()
    th = threading.Thread(target=hub.run, daemon=True)
    th.start()
    src_dir = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", "src"))
    try:
        with tempfile.TemporaryDirectory() as tmp:
            cpp_path = os.path.join(tmp, "ws_e2e.cpp")
            bin_path = os.path.join(tmp, "ws_e2e")
            with open(cpp_path, "w") as f:
                f.write(CPP_HARNESS)
            subprocess.check_call(["g++", "-std=c++17", "-Wall", "-Wextra", "-Werror", f"-I{src_dir}", cpp_path, "-o", bin_path])
            subprocess.check_call([bin_path, str(hub.port)])
        assert hub.got_pong, "Server did not receive masked Pong reply!"
        assert len(hub.received_updates) == 3, f"Expected 3 updates, got {len(hub.received_updates)}"
        assert hub.conn_count >= 2, "Reconnect did not occur!"
        print(f"[PASS] Mock Aura Hub verified: pong={hub.got_pong}, updates={len(hub.received_updates)}, conns={hub.conn_count}")
    finally:
        hub.stop_ev.set()
        th.join(timeout=2.0)
        hub.srv.close()

if __name__ == "__main__":
    main()
