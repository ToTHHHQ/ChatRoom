import docx
from docx.shared import Pt

d = docx.Document(r"C:\Users\25900\Doubao\chats\2026-12-04\new-chat\ChatRoom\..\实验4-多线程程序设计_2026秋.docx")

print("styles:", [s.name for s in d.styles if s.type == 1][:20])
t = d.tables[0]
print("rows", len(t.rows))
row = t.rows[4]
print("cells in row 4:", len(row.cells))
cell = row.cells[0]
print("paragraphs in cell:", len(cell.paragraphs))
for i, p in enumerate(cell.paragraphs):
    print(i, "|", p.style.name, "|", p.paragraph_format.alignment, "|", p.text[:70])

print("\n--- normal style font ---")
st = d.styles["Normal"]
print(st.font.name, st.font.size)
print("\n--- doc section ---")
sec = d.sections[0]
print(sec.page_width.cm, sec.page_height.cm, sec.left_margin.cm, sec.right_margin.cm)

print("\n--- first paragraphs ---")
for p in d.paragraphs[:6]:
    print(repr(p.text), p.style.name, p.alignment)
