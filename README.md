# 实验4 多线程聊天室（Qt 6.11.2）

东莞理工学院 计算机科学与技术学院 Qt 应用程序开发 实验4。

## 工程结构

- `ChatRoom.pro`：subdirs 主工程，包含 `server`、`client` 两个子工程，可执行文件统一输出到 `bin/`
- `server/`：聊天室服务器，界面线程 + 服务器 IO 线程分离
- `client/`：聊天室客户端，QTcpSocket 非阻塞收发
- `tests/chat_test.py`：多客户端与异常场景自动化测试
- `tests/demo_traffic.py`：演示用流量脚本
- `docs/`：实验报告与运行截图

## 编译

```bash
qmake ChatRoom.pro -spec win32-g++ CONFIG+=release
mingw32-make -j8
```

## 运行

```bash
bin/server.exe -a -p 8888          # 自动监听 8888
bin/client.exe -n 张三             # 自动登录 127.0.0.1:8888
```

## 通信协议

每行一条 JSON，以换行符定界。

客户端到服务器：

- `{"type":"login","name":"张三"}`
- `{"type":"chat","text":"内容"}`
- `{"type":"private","to":"李四","text":"内容"}`
- `{"type":"logout"}`

服务器到客户端：

- `login_ok`、`error`、`system`、`chat`、`private`、`userlist`

## 线程模型

- 界面线程：只负责绘制与接收信号，不碰任何 socket
- 服务器 IO 线程（`QThread`）：持有 `QTcpServer` 与全部 `QTcpSocket`，负责接入、读取、广播
- 跨线程只传递值类型（`QString`、`QStringList`、`QJsonObject`），连接方式为 `Qt::QueuedConnection`

## 测试

```bash
python tests/chat_test.py
```
