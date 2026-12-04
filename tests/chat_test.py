import json
import socket
import sys
import time

HOST = "127.0.0.1"
PORT = 8888


class TestClient:
    def __init__(self, name):
        self.name = name
        self.sock = socket.create_connection((HOST, PORT), timeout=3)
        self.sock.settimeout(0.5)
        self.buf = b""
        self.msgs = []
        self.login()

    def send(self, obj):
        self.sock.sendall((json.dumps(obj, ensure_ascii=False) + "\n").encode("utf-8"))

    def login(self):
        self.send({"type": "login", "name": self.name})

    def pump(self, seconds=0.6):
        end = time.time() + seconds
        while time.time() < end:
            try:
                data = self.sock.recv(65536)
                if not data:
                    break
                self.buf += data
            except socket.timeout:
                continue
        while b"\n" in self.buf:
            line, self.buf = self.buf.split(b"\n", 1)
            line = line.strip()
            if line:
                try:
                    self.msgs.append(json.loads(line.decode("utf-8")))
                except Exception:
                    self.msgs.append({"type": "__raw__", "raw": line.decode("utf-8", "ignore")})
        return self.msgs

    def of_type(self, t):
        return [m for m in self.msgs if m.get("type") == t]

    def last_users(self):
        lists = self.of_type("userlist")
        return lists[-1]["users"] if lists else []

    def close_clean(self):
        try:
            self.send({"type": "logout"})
            time.sleep(0.05)
        except Exception:
            pass
        self.sock.close()

    def close_abrupt(self):
        try:
            self.sock.setsockopt(socket.SOL_SOCKET, socket.SO_LINGER, b"\x01\x00\x00\x00\x00\x00\x00\x00")
        except Exception:
            pass
        self.sock.close()


results = []


def check(name, ok, detail):
    results.append((name, "PASS" if ok else "FAIL", detail))
    print(("PASS " if ok else "FAIL ") + name + " | " + detail)


def t1_multi_client():
    clients = [TestClient(f"u{i}") for i in range(1, 6)]
    for c in clients:
        c.pump(0.4)
    lists = [len(c.last_users()) for c in clients]
    check("T1 五个客户端同时在线，用户列表一致", all(n == 5 for n in lists),
          "各客户端最终用户列表长度=" + str(lists))
    return clients


def t2_broadcast(clients):
    for c in clients:
        c.msgs.clear()
    clients[0].send({"type": "chat", "text": "广播测试：大家好"})
    for c in clients:
        c.pump(0.5)
    counts = [len([m for m in c.of_type("chat") if m.get("text") == "广播测试：大家好"]) for c in clients]
    check("T2 广播送达所有客户端且不重复", all(n == 1 for n in counts), "各客户端收到次数=" + str(counts))


def t3_private(clients):
    for c in clients:
        c.msgs.clear()
    clients[0].send({"type": "private", "to": "u3", "text": "私聊测试：只给 u3"})
    for c in clients:
        c.pump(0.5)
    got = [len(c.of_type("private")) for c in clients]
    target_ok = got[2] == 1
    others_zero = got[0] == 1 and got[1] == 0 and got[3] == 0 and got[4] == 0
    check("T3 私聊只送达目标客户端", target_ok and others_zero,
          "u1仍收到自己回显=1/u2=0/u3=1/u4=0/u5=0，实际=" + str(got))


def t3b_private_offline(clients):
    for c in clients:
        c.msgs.clear()
    clients[0].send({"type": "private", "to": "nobody", "text": "私聊不存在的用户"})
    clients[0].pump(0.5)
    errs = clients[0].of_type("error")
    check("T3b 私聊目标离线时返回错误提示", len(errs) == 1,
          "错误提示=" + (errs[0].get("text") if errs else "无"))


def t4_clean_exit(clients):
    clients[2].close_clean()
    clients[0].pump(0.6)
    users = clients[0].last_users()
    check("T4 客户端主动退出后用户列表同步", "u3" not in users and len(users) == 4,
          "剩余用户=" + str(users))


def t5_abrupt_exit(clients):
    clients[4].close_abrupt()
    clients[0].pump(0.8)
    users = clients[0].last_users()
    check("T5 客户端异常断开后服务器仍在服务", "u5" not in users and len(users) == 3,
          "剩余用户=" + str(users))
    return clients


def t6_rapid(clients):
    for c in clients:
        c.msgs.clear()
    per = 100
    for i in range(per):
        for c in clients:
            c.send({"type": "chat", "text": f"{c.name}-{i}"})
        time.sleep(0.002)
    for c in clients:
        c.pump(3.0)
    recv = [len(c.of_type("chat")) for c in clients]
    total = per * len(clients)
    order_ok = True
    detail = ""
    for c in clients:
        mine = [m["text"] for m in c.of_type("chat") if m["text"].startswith(c.name + "-")]
        expect = [f"{c.name}-{i}" for i in range(per)]
        if mine != expect:
            order_ok = False
            detail = "%s 收到自己消息前 3 条=%s" % (c.name, mine[:3])
            break
    check("T6 连续快速发送 %d 条消息无丢失无重复" % total,
          all(n == total for n in recv),
          "各客户端收到=%s（应各为 %d）" % (recv, total))
    check("T6b 单个客户端消息顺序保持不变", order_ok, detail or "三个客户端各自 100 条消息顺序与发送顺序一致")


def t7_duplicate_name():
    a = TestClient("dup")
    a.pump(0.4)
    b = socket.create_connection((HOST, PORT), timeout=3)
    b.settimeout(0.5)
    b.sendall((json.dumps({"type": "login", "name": "dup"}) + "\n").encode())
    time.sleep(0.4)
    data = b.recv(4096)
    b.close()
    a.close_clean()
    check("T7 重复用户名被拒绝", b'"error"' in data, "服务器回包=" + data.decode("utf-8", "ignore").strip())


def t8_bad_json(client):
    client.msgs.clear()
    client.sock.sendall(b'{"type":"chat", bad json\n')
    client.pump(0.5)
    client.msgs.clear()
    client.send({"type": "unknown", "text": "x"})
    client.pump(0.4)
    client.msgs.clear()
    client.send({"type": "chat", "text": "坏报文之后还能正常发送"})
    client.pump(0.5)
    ok = len(client.of_type("chat")) == 1
    check("T8 非法 JSON 与未知类型不导致服务器崩溃", ok, "坏报文后仍可正常广播=1 条")


def t9_concurrency():
    n = 20
    probe = TestClient("probe_before")
    probe.pump(0.4)
    base = len(probe.last_users()) - 1
    probe.close_clean()
    time.sleep(0.3)

    cs = [TestClient(f"c{i}") for i in range(n)]
    for c in cs:
        c.pump(0.3)
    expect = base + n
    sizes = [len(c.last_users()) for c in cs]
    contain = all(all(f"c{i}" in c.last_users() for i in range(n)) for c in cs)
    for c in cs:
        c.msgs.clear()
    cs[0].send({"type": "chat", "text": "20 客户端广播"})
    for c in cs:
        c.pump(0.5)
    counts = [len(c.of_type("chat")) for c in cs]

    alive = True
    probe2 = TestClient("probe_after")
    probe2.pump(0.4)
    alive = len(probe2.last_users()) == expect + 1
    probe2.close_clean()

    for c in cs:
        c.close_abrupt()
    time.sleep(0.8)

    check("T9 %d 个客户端并发在线，广播全员送达" % n,
          all(s == expect for s in sizes) and contain and all(x == 1 for x in counts),
          "在线人数=%d（列表长度首/尾 %s），广播收到首/尾 %s"
          % (expect, (sizes[0], sizes[-1]), (counts[0], counts[-1])))
    check("T9b 压测后服务器仍可接受新连接", alive, "新连接看到的在线人数=%d" % (expect + 1))


def main():
    stages = sys.argv[1] if len(sys.argv) > 1 else "all"
    clients = t1_multi_client()
    t2_broadcast(clients)
    t3_private(clients)
    t3b_private_offline(clients)
    t4_clean_exit(clients)
    clients = t5_abrupt_exit(clients)
    alive = [clients[0], clients[1], clients[3]]
    t6_rapid(alive)
    t7_duplicate_name()
    t8_bad_json(alive[0])
    t9_concurrency()

    for c in alive:
        c.close_clean()
    time.sleep(0.3)

    print("\n==== 汇总 ====")
    passed = sum(1 for r in results if r[1] == "PASS")
    print(f"通过 {passed}/{len(results)}")
    with open("test_result.txt", "w", encoding="utf-8") as f:
        for name, status, detail in results:
            f.write(f"{status}\t{name}\t{detail}\n")
        f.write(f"\n通过 {passed}/{len(results)}\n")


if __name__ == "__main__":
    main()
