import json
import socket
import sys
import time

HOST = "127.0.0.1"
PORT = 8888


def client(name):
    s = socket.create_connection((HOST, PORT), timeout=3)
    s.sendall((json.dumps({"type": "login", "name": name}, ensure_ascii=False) + "\n").encode("utf-8"))
    time.sleep(0.2)
    return s


def send(s, obj):
    s.sendall((json.dumps(obj, ensure_ascii=False) + "\n").encode("utf-8"))


def main():
    mode = sys.argv[1] if len(sys.argv) > 1 else "chat"
    a = client("赵六")
    b = client("钱七")

    if mode == "chat":
        time.sleep(1.2)
        send(a, {"type": "chat", "text": "大家好，我是赵六，广播正常收到吗？"})
        time.sleep(0.6)
        send(b, {"type": "chat", "text": "收到，我是钱七"})
        time.sleep(0.6)
        send(a, {"type": "private", "to": "王五", "text": "王五，这条是私聊，只有你能看到"})
        time.sleep(0.6)
        send(b, {"type": "private", "to": "张三", "text": "张三，私聊测试：服务器中转正常"})
        time.sleep(0.6)
        send(a, {"type": "chat", "text": "广播第二条，5 人在线"})

    print("traffic sent, holding connections", flush=True)
    time.sleep(600)


if __name__ == "__main__":
    main()
