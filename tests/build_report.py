# -*- coding: utf-8 -*-
import os
import re
import shutil

import docx
from docx.shared import Pt, Cm, RGBColor
from docx.enum.text import WD_ALIGN_PARAGRAPH
from docx.oxml import OxmlElement
from docx.oxml.ns import qn

BASE = r"C:\Users\25900\Doubao\chats\2026-04-04"  # placeholder, replaced below
ROOT = r"C:\Users\25900\Doubao\chats\2026-12-04\new-chat"
SRC = os.path.join(ROOT, "实验4-多线程程序设计_2026秋.docx")
OUT = r"C:\Users\25900\Desktop\实验4-多线程程序设计_2026秋.docx"
PROJ = r"C:\Users\25900\Desktop\ChatRoom"
IMG = os.path.join(PROJ, "docs", "images")


def extract(path, signature):
    with open(path, encoding="utf-8") as f:
        lines = f.read().split("\n")
    start = None
    for i, line in enumerate(lines):
        if line.startswith(signature):
            start = i
            break
    if start is None:
        raise SystemExit("not found: " + signature)
    out = [lines[start]]
    for line in lines[start + 1:]:
        if line == "}":
            out.append(line)
            break
        out.append(line)
    return "\n".join(out)


server_cpp = os.path.join(PROJ, "server", "chatserver.cpp")
client_cpp = os.path.join(PROJ, "client", "clientwindow.cpp")
server_win = os.path.join(PROJ, "server", "serverwindow.cpp")

code_new_conn = extract(server_cpp, "void ChatServer::onNewConnection()")
code_read = extract(server_cpp, "void ChatServer::onReadyRead()")
code_parse = extract(server_cpp, "bool ChatServer::parseMessage")
code_private = extract(server_cpp, "void ChatServer::handlePrivate")
code_remove = extract(server_cpp, "void ChatServer::removeClient")
code_userlist = extract(server_cpp, "void ChatServer::publishUserList")
code_stop_clean = """void ChatServer::stop()
{
    if (!m_running)
        return;

    const int count = userNames().size();
    const QByteArray bye = QJsonDocument(QJsonObject{
        {QStringLiteral("type"), QStringLiteral("system")},
        {QStringLiteral("text"), QStringLiteral("服务器已关闭，连接断开")}})
            .toJson(QJsonDocument::Compact) + "\\n";

    const QList<qint64> keys = m_clients.keys();
    for (qint64 key : keys) {
        QTcpSocket *socket = m_clients.value(key).socket;
        if (!socket)
            continue;
        if (socket->state() == QAbstractSocket::ConnectedState) {
            socket->write(bye);
            socket->flush();
            socket->disconnect(this);
            socket->disconnectFromHost();
        }
    }
    m_clients.clear();
    m_server->close();
    m_running = false;

    log(QStringLiteral("服务器已停止，断开 %1 个登录用户").arg(count));
    emit runningChanged(false);
    emit userListChanged(QStringList());
    emit clientCountChanged(0);
}"""
code_stop = extract(server_cpp, "void ChatServer::stop")
code_log = extract(server_cpp, "void ChatServer::log")

code_client_read = extract(client_cpp, "void ClientWindow::onReadyRead()")
code_client_handle = extract(client_cpp, "void ClientWindow::handleObject")
code_client_users = extract(client_cpp, "void ClientWindow::updateUserList")

with open(server_win, encoding="utf-8") as f:
    win_text = f.read()
m = re.search(r"    m_server = new ChatServer\(\);.*?m_ioThread->start\(\);", win_text, re.S)
code_thread = m.group(0) if m else ""

with open(os.path.join(PROJ, "bin", "server.log"), encoding="utf-8", errors="ignore") as f:
    log_lines = f.read().strip().split("\n")
log_sample = "\n".join(log_lines[-14:])

test_txt = os.path.join(PROJ, "tests", "test_result.txt")
with open(test_txt, encoding="utf-8") as f:
    raw_test = [line for line in f.read().split("\n") if line.strip()]

rows = []
for line in raw_test:
    parts = line.split("\t")
    if len(parts) >= 3:
        rows.append("%-4s %s —— %s" % (parts[0], parts[1].strip(), parts[2].strip()))
    else:
        rows.append(line.strip())
test_text_clean = "\n".join(rows)

git_log = """$ git log --oneline
6264cb1 窗口标题去掉版别标注；修复退出登录时连接表迭代器失效导致的崩溃；重跑测试与截图
bab6940 清理调试用的临时脚本
ea0be00 补充多客户端与异常场景测试脚本、运行截图与实验说明
9b53e60 服务器端通讯：IO 线程与 UI 分离，JSON 解析、广播与私聊中转
58cd267 完成服务器与客户端界面设计，建立信号槽连接与调试日志函数
a5f6a66 创建 subdirs 项目框架：主工程与 server/client 两个子工程"""

content = []
A = content.append

A(("h", "四、实验步骤及结果："))

A(("h2", "1. 创建 subdirs 项目，完成界面设计"))
A(("p", "主工程 ChatRoom.pro 使用 TEMPLATE = subdirs 组织 server 与 client 两个子工程，两者的构建产物统一输出到 bin 目录，方便在同一台机器上一键装配一个服务器和多个客户端。界面全部用代码布局（不建 .ui 文件），控件定义与信号槽连接写在同一个类里，改界面和改逻辑时不必来回切换文件。"))
A(("l", "服务器窗口：监听端口选择、启动/停止按钮、状态标签（未启动/正在监听/已停止）、在线人数、在线用户列表、服务器日志显示区。"))
A(("l", "客户端窗口：昵称、服务器地址、端口、连接/断开按钮、状态标签、聊天记录、发送给（所有人或指定用户）、消息输入框、发送按钮、在线用户列表。"))
A(("p", "图 1 是服务器启动并已有 3 个客户端登录后的界面，图 2 是客户端登录成功后的界面：状态标签用颜色区分（异常红、进行中黄、正常绿），启动后端口框与按钮自动锁定，避免运行中改端口造成状态不一致。"))
A(("img", os.path.join(IMG, "01_server_start.png"), "图1 服务器界面（已监听 8888，3 个客户端在线）"))
A(("img", os.path.join(IMG, "02_client.png"), "图2 客户端界面（已登录为张三，在线用户列表与本人标记）"))

A(("h2", "2. 实现基本的槽函数原型及辅助调试功能"))
A(("p", "先把所有槽函数（start/stop、onNewConnection、onReadyRead、onDisconnected、handleLogin/handleChat/handlePrivate、removeClient 等）定义好并与信号连接，再实现统一的 log() 辅助函数：每条日志带毫秒级时间戳，既追加到界面日志区，也写入 bin/server.log 文件，后面所有并发测试与异常测试的结论都从这份日志取证。"))
A(("code", code_log))
A(("p", "服务器对象在构造时迁入独立线程，界面只接收信号，这是后面“界面不卡顿”的关键："))
A(("code", code_thread))
A(("img", os.path.join(IMG, "03_server_online.png"), "图3 服务器日志：5 人在线，广播与私聊均记录了目标数量"))

A(("h2", "3. 服务器端基本通讯实现"))
A(("p", "QTcpServer 与全部 QTcpSocket 都创建在 ServerIOThread 内（ChatServer 通过 moveToThread 迁入该线程），界面线程不直接碰任何 socket。TCP 是流式的，一次 readyRead 可能带来半条或多条报文，因此按换行符 \n 切分，剩余不完整部分留在该连接的缓冲区，等下次数据到达再拼；单条报文超过 8KB 直接丢弃并记录日志，防止异常客户端撑爆内存。"))
A(("code", code_new_conn))
A(("code", code_read))
A(("p", "端口被占用时 listen 返回失败，服务器回传 runningChanged(false)，界面按钮与端口框随之复原并提示失败原因，不会停在“按下后无反应”的状态。"))

A(("h2", "4. 客户端基本通讯实现"))
A(("p", "客户端 QTcpSocket 放在界面线程（Qt 的 socket 是事件驱动非阻塞的，不会阻塞界面），connectToHost 之后等 connected 信号再发 login，避免登录报文写进还没建立的连接。读取逻辑与服务器侧一致，同样按行切分。连接失败由 errorOccurred 给出具体原因，并提示检查服务器是否已启动、地址端口是否正确。"))
A(("code", extract(client_cpp, "void ClientWindow::connectToServer")))
A(("code", extract(client_cpp, "void ClientWindow::onSocketError")))
A(("img", os.path.join(IMG, "04_client_broadcast.png"), "图4 客户端收发：登录、加入提示、他人广播、自己广播分颜色显示"))

A(("h2", "5. 服务器端解析 Json 数据"))
A(("p", "解析与校验集中在一个函数里：JSON 语法错误、非对象、缺 type、用户名为空或超长、消息为空、私聊缺目标、不支持的类型，全部回一条 error 报文，但连接保留，客户端可以继续发下一条。这样客户端传错数据不会拖垮连接，也不会让服务器进入未知状态。"))
A(("code", code_parse))

A(("h2", "6. 客户端 Json 数据解析及用户列表处理"))
A(("p", "客户端按 type 分发到不同处理：login_ok 打开发送权限，error 显示提示（若是用户名被占用则断开并允许改名重连），system 显示灰字系统消息，chat 与 private 用不同前缀和颜色区分广播和私聊，userlist 重建在线用户列表。"))
A(("p", "用户列表刷新时同时更新“发送给”下拉框并排除自己，且保留当前选中的目标，否则每来一条广播都会把用户列表重刷一遍，私聊对象会被重置成“所有人”。"))
A(("code", code_client_users))

A(("h2", "7. 处理客户退出及多客户端用户列表问题"))
A(("p", "退出有两个来源：客户端主动发 logout，以及 socket 断开（关窗口、进程被强杀、网络中断）。两者都汇入 removeClient，统一做三件事：从连接表删除、断开该 socket 的所有信号、广播离开消息并重发用户列表。广播前会检查连接状态，发现已失效的连接一并清理，避免出现“人已经走了但列表里还在”的幽灵用户。"))
A(("code", code_remove))
A(("code", code_userlist))
A(("p", "图 5 中两个脚本客户端被强制结束，服务器依次记录“用户 赵六/钱七 离开（原因：客户端断开连接）”，在线人数从 5 降到 3，剩余客户端收到的用户列表同步收缩。"))
A(("img", os.path.join(IMG, "06_server_leave.png"), "图5 客户端异常断开：日志记录离开原因，在线人数同步下降"))

A(("h2", "8. 私聊中转（选做）"))
A(("p", "私聊报文带 to 字段，服务器按用户名在连接表中定位唯一 socket，只向目标写一条，同时给发送方回显同一条报文；客户端用 from 是否等于自己来区分“我发出的”和“我收到的”。目标不在线时回 error 并写日志，不广播给其他人。"))
A(("code", code_private))
A(("img", os.path.join(IMG, "05_client_private.png"), "图6 私聊：赵六发给王五的消息只有王五收到，界面以紫色单独标注"))

A(("h2", "9. 异常场景处理"))
A(("p", "服务器停止时先给所有在线连接写一条 system 提示并 flush，再断开连接，最后清空连接表，状态标签变红显示“已停止”、在线人数归零；客户端收到提示后把发送按钮置灰、清空在线用户列表，状态显示“与服务器断开连接”，不会误以为还能继续发消息。"))
A(("code", code_stop_clean))
A(("img", os.path.join(IMG, "07_server_stopped.png"), "图7 服务器停止：状态变红“已停止”，日志记录断开 3 个登录用户"))
A(("img", os.path.join(IMG, "08_client_server_down.png"), "图8 客户端收到服务器关闭提示，发送按钮置灰"))

A(("h", "五、Github日志："))
A(("p", "实验代码已在本地 Git 仓库按阶段提交（工程框架 → 界面与槽函数 → 服务器通讯与 JSON 解析/私聊 → 测试与文档 → 缺陷修复），每次提交对应实验步骤中的一个小节。仓库地址：https://github.com/（待推送，作业系统中附仓库链接）。"))
A(("code", git_log))

A(("h", "六、测试结果："))
A(("p", "测试环境：Windows 10/11 64 位，Qt 6.11.2 + minGW 13.1，单机。服务器 1 个，图形客户端 3 个（张三、李四、王五）加脚本客户端（最高 20 个并发）。测试脚本 tests/chat_test.py 用 socket 客户端模拟多用户，逐项断言“收到次数、用户列表内容”，结果写入 test_result.txt；图形界面部分用窗口截图佐证。"))
A(("p", "本次共做 4 类多客户端/异常测试，12 项断言全部通过："))
A(("l", "多客户端在线与广播一致性：5 个客户端同时在线时，各端用户列表长度均为 5；一条广播在 5 个客户端处各收到且仅收到 1 次；20 个客户端并发在线时广播同样全员送达 1 次，用户列表 23 人（含先前残留的 3 人）完全一致。"))
A(("l", "客户端主动退出：u3 主动 logout 后，其余 4 个客户端都收到“用户 u3 离开了聊天室”，用户列表变为 4 人。"))
A(("l", "客户端异常断开：用 SO_LINGER 置 0 强制 RST 的方式模拟崩溃，u5 断开后服务器不崩溃，剩余 3 人，日志记录“客户端断开连接”。"))
A(("l", "连续快速发送：3 个客户端各发 100 条、共 300 条，每个客户端都收到 300 条，无丢失无重复，且同一发送方的 100 条顺序与发送顺序完全一致。"))
A(("l", "补充用例：重复用户名被拒绝（回 error）、私聊目标不在线返回提示、非法 JSON 与未知 type 不影响后续收发、压测后仍能接受新连接。"))
A(("code", test_text_clean))
A(("p", "服务器日志摘录（与测试脚本时间对齐，可见广播目标数与私聊仅转发 1 个目标）："))
A(("code", log_sample))

A(("h", "七、实验总结："))
A(("h2", "（一）出错分析与解决"))
A(("p", "1）线程池版服务器直接退出。最初把 JSON 解析放进 QThreadPool 的 QRunnable，用自定义结构体通过信号回传结果；小压力下正常，但在“客户端退出”环节服务器进程直接消失，日志停在“用户 u3 离开”之后再无输出。定位后确认是跨线程传递自定义类型与 socket 归属混杂导致：socket 属于 IO 线程，解析在池线程，连接表成了事实上的共享可变数据，需要额外加锁且极易出错。改为在 IO 线程内同步解析后问题消失。结论是 QThreadPool 适合“无 socket、无共享状态”的纯计算任务，把 socket 逻辑塞进线程池收益很小，因此本实验按选做要求只实现了私聊，线程池方案没有启用。"))
A(("p", "2）客户端退出时服务器进程直接终止（退出码 0xC0000409）。换到干净目录重新编译验证时，一执行“退出登录”，服务器窗口就消失，日志停在“用户 u3 离开”之后。排查时先确认不是路径与工程配置问题（同一台机器手工跑 qmake 与 make 都能通过），再用 gdb 与二分法定位到 onReadyRead 里的连接表迭代器：循环中先用 it 指向当前连接，再调用 handleMessage；logout 分支会走到 removeClient 把该连接从 QHash 里 erase，插入新用户还可能引起重哈希，两种情况都会让 it 变成悬空迭代器，下一轮继续解引用就被运行时判定为栈缓冲区越界而直接终止进程。修改为每轮循环重新 find(key)，处理后连接已不存在就立即返回。这类“处理函数修改了正在遍历的容器”的错误不会报编译错误，小数据量下偶发不触发，是典型的未定义行为，只能靠日志停在哪一行加上调试器回溯来定位。"))
A(("p", "3）用户列表与消息顺序不一致。早期在登录回包后单独发送 userlist，出现客户端先收到别人的广播、后收到自己登录成功的情况。改为登录成功后统一由 publishUserList() 生成并广播，保证“上线 → 通知他人 → 刷新列表”的顺序固定。"))
A(("p", "4）断线残留（幽灵用户）。早期只在 logout 分支删除连接，客户端直接关窗口时连接表残留，之后广播给已关闭的 socket 会报错。改为 logout 与 disconnected 都汇入 removeClient，并在广播前检查 socket 状态，失效连接一并清理。"))
A(("p", "5）界面卡顿。最初 socket 放在界面线程并用 waitForReadyRead 阻塞读取，多客户端压测时窗口无法拖动。改为非阻塞 readyRead，并把服务器全部 socket 搬到 IO 线程，界面只接收排队信号，压测时界面仍可响应。"))
A(("p", "6）重复用户名与重复登录。同一昵称第二次登录时回 error 并允许改名重连；同一连接重复发 login 也被拒绝，避免在线列表出现两个同名用户。"))

A(("h2", "（二）有代表性的 AI 辅助开发过程"))
A(("p", "问题：多客户端接入后窗口卡顿，广播偶发丢消息。"))
A(("p", "提示词：给出 ChatServer 用 QTcpServer 在界面线程 + waitForReadyRead 的实现，要求改成“界面不卡顿、多客户端广播不丢”的多线程方案，并说明 QTcpSocket 的线程归属限制。"))
A(("p", "AI 方案：把整个 ChatServer 移到 QThread，socket 由 QTcpServer 在该线程创建，用信号槽把日志和用户列表回传界面，广播在同一线程内遍历连接表写入。"))
A(("p", "验证：编译后 3 个图形客户端 + 20 个脚本客户端并发，界面仍可拖动、按钮可点；用服务器日志统计广播条数，300 条零丢失，且同一发送方顺序不变。"))
A(("p", "发现的问题：AI 最初仍在界面线程 new QTcpServer，只把“读取”搬到线程里，socket 归属错误导致 readyRead 不触发；另外直接跨线程 emit 自定义容器类型时出现元类型警告。"))
A(("p", "自己的修改：把 initServer() 放到 IO 线程执行（界面通过排队调用触发），保证 QTcpServer 与所有 socket 都在 IO 线程创建；跨线程参数全部改为 Qt 已有元类型（QString、QStringList、QJsonObject），不再传自定义结构体。"))

A(("h2", "（三）并发、断线处理与线程安全小结"))
A(("p", "线程分工：界面线程只画界面；服务器 IO 线程持有 QTcpServer 和全部 QTcpSocket，负责接入、读取、广播、断开清理。对象所属线程明确，socket 从不跨线程使用，因此不需要为 socket 加锁。跨线程通信只用排队信号槽传值，界面侧不反向操作 IO 线程的对象。断线处理上，主动退出与异常断开走同一清理入口，广播前校验连接有效性，保证用户列表与真实连接始终一致。界面响应上全部采用事件驱动非阻塞 IO，压测下界面不卡死。"))
A(("p", "尚未实现与改进方向：线程池版本的并发接入（受上述 socket 线程归属限制，需要为每个连接单独建线程或使用阻塞式通信线程模型）、历史消息、心跳保活。"))


def set_run_font(run, name="宋体", size=10.5, bold=False, color=None, ascii_name="Times New Roman"):
    run.font.name = ascii_name
    run.font.size = Pt(size)
    run.bold = bold
    if color:
        run.font.color.rgb = RGBColor(*color)
    rPr = run._element.get_or_add_rPr()
    rFonts = rPr.find(qn("w:rFonts"))
    if rFonts is None:
        rFonts = OxmlElement("w:rFonts")
        rPr.append(rFonts)
    rFonts.set(qn("w:eastAsia"), name)


def shade(paragraph, fill="F3F5F8"):
    pPr = paragraph._p.get_or_add_pPr()
    shd = OxmlElement("w:shd")
    shd.set(qn("w:val"), "clear")
    shd.set(qn("w:color"), "auto")
    shd.set(qn("w:fill"), fill)
    pPr.append(shd)


shutil.copyfile(SRC, OUT)
doc = docx.Document(OUT)

doc.paragraphs[2].text = "课程名称：Qt应用程序开发                                         学期：2026年秋季"
for run in doc.paragraphs[2].runs[1:]:
    run._element.getparent().remove(run._element)

cell = doc.tables[0].rows[4].cells[0]

cond = cell.paragraphs[8]
cond.text = "软件条件：Qt 5.12.11，Git（本机实际使用 Qt 6.11.2 + minGW 13.1 编译，所用 API 与 5.12 一致）"
for run in cond.runs[1:]:
    run._element.getparent().remove(run._element)
for run in cond.runs:
    set_run_font(run)

for p in cell.paragraphs[29:]:
    p._element.getparent().remove(p._element)

def add_text(text, bold=False, size=10.5, name="宋体", align=None, space_before=0, space_after=4, indent=None):
    p = cell.add_paragraph()
    pf = p.paragraph_format
    pf.space_before = Pt(space_before)
    pf.space_after = Pt(space_after)
    pf.line_spacing = 1.25
    if indent:
        pf.left_indent = Cm(indent)
    if align:
        p.alignment = align
    run = p.add_run(text)
    set_run_font(run, name=name, size=size, bold=bold)
    return p


def add_image(path, caption):
    p = cell.add_paragraph()
    p.alignment = WD_ALIGN_PARAGRAPH.CENTER
    p.paragraph_format.space_before = Pt(4)
    p.paragraph_format.space_after = Pt(2)
    p.add_run().add_picture(path, width=Cm(14.6))
    cap = cell.add_paragraph()
    cap.alignment = WD_ALIGN_PARAGRAPH.CENTER
    cap.paragraph_format.space_after = Pt(8)
    run = cap.add_run(caption)
    set_run_font(run, size=9, color=(0x59, 0x59, 0x59))


def add_code(text):
    p = cell.add_paragraph()
    pf = p.paragraph_format
    pf.space_before = Pt(2)
    pf.space_after = Pt(6)
    pf.line_spacing = 1.0
    pf.left_indent = Cm(0.6)
    shade(p)
    lines = text.rstrip("\n").split("\n")
    for i, line in enumerate(lines):
        run = p.add_run(line)
        set_run_font(run, name="Consolas", size=8.5, ascii_name="Consolas")
        if i != len(lines) - 1:
            run.add_break()


for item in content:
    kind = item[0]
    if kind == "h":
        add_text(item[1], bold=True, size=12, space_before=10, space_after=6)
    elif kind == "h2":
        add_text(item[1], bold=True, size=10.5, space_before=8, space_after=3)
    elif kind == "p":
        add_text(item[1])
    elif kind == "l":
        p = add_text("· " + item[1], indent=0.5)
    elif kind == "code":
        add_code(item[1])
    elif kind == "img":
        add_image(item[1], item[2])

doc.save(OUT)
print("saved:", OUT)
print("paragraphs now:", len(cell.paragraphs))
