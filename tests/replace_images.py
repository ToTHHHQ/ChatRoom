# -*- coding: utf-8 -*-
"""把报告中已有的截图替换为 docs/images 下的最新版本。

只替换图片数据本身，不动文字、段落和图片尺寸，因此报告里的其他内容
（包括手工改过的地方）都保持不变。
"""
import os

import docx
from docx.image.image import Image

DOC = r"C:\Users\25900\Desktop\实验4-多线程程序设计_2026秋.docx"
IMG_DIR = r"C:\Users\25900\Desktop\ChatRoom\docs\images"

# 服务器截图统一 1747x896，客户端截图统一 1642x1016；
# 文档里同类图片按出现顺序依次对应下列文件
SERVER_SEQ = ["01_server_start.png", "03_server_online.png",
              "06_server_leave.png", "07_server_stopped.png"]
CLIENT_SEQ = ["02_client.png", "04_client_broadcast.png",
              "05_client_private.png", "08_client_server_down.png"]


def size_of(blob):
    import io
    im = Image.from_blob(blob)
    return im.px_width, im.px_height


def main():
    document = docx.Document(DOC)

    server_shapes, client_shapes = [], []
    for shape in document.inline_shapes:
        blip = shape._inline.graphic.graphicData.pic.blipFill.blip
        rid = blip.embed
        part = document.part.related_parts[rid]
        w, h = size_of(part.blob)
        if (w, h) == (1747, 896):
            server_shapes.append((rid, part, w, h))
        elif (w, h) == (1642, 1016):
            client_shapes.append((rid, part, w, h))
        else:
            print("跳过模板图片", rid, w, h)

    print("服务器截图 %d 张，客户端截图 %d 张" % (len(server_shapes), len(client_shapes)))
    if len(server_shapes) != 4 or len(client_shapes) != 4:
        raise SystemExit("图片数量与预期不符，停止替换以免弄错顺序")

    for (rid, part, _, _), name in list(zip(server_shapes, SERVER_SEQ)) + \
            list(zip(client_shapes, CLIENT_SEQ)):
        with open(os.path.join(IMG_DIR, name), "rb") as f:
            data = f.read()
        part._blob = data
        print("替换", rid, "<-", name, len(data), "字节")

    document.save(DOC)
    print("已保存", DOC)


if __name__ == "__main__":
    main()