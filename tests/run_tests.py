#!/usr/bin/env python3
"""Erzeugt echte .docx-Testdokumente und prueft den Scanner-Kern."""
import subprocess, sys, zipfile, os
HERE = os.path.dirname(os.path.abspath(__file__))
BIN = os.path.join(HERE, "hosttest")

def docx(path, body):
    xml = ('<?xml version="1.0" encoding="UTF-8"?>'
           '<w:document xmlns:w="http://schemas.openxmlformats.org/wordprocessingml/2006/main">'
           f'<w:body>{body}</w:body></w:document>')
    with zipfile.ZipFile(path, "w", zipfile.ZIP_DEFLATED) as z:
        z.writestr("[Content_Types].xml", "<Types/>")
        z.writestr("word/document.xml", xml)

def run(path):
    r = subprocess.run([BIN, path], capture_output=True, text=True)
    return r.returncode, r.stdout

fails = []
def check(name, cond, out=""):
    print(("OK  " if cond else "FAIL"), name)
    if not cond:
        fails.append(name); print(out)

# 1: Ueberschrift, Formatierung, Umlaute
p = os.path.join(HERE, "t1.docx")
docx(p, '<w:p><w:pPr><w:pStyle w:val="Heading1"/><w:jc w:val="center"/></w:pPr>'
        '<w:r><w:rPr><w:b/><w:sz w:val="32"/></w:rPr><w:t>Überschrift ß</w:t></w:r></w:p>'
        '<w:p><w:r><w:t>Normal &amp; </w:t></w:r>'
        '<w:r><w:rPr><w:i/><w:u w:val="single"/></w:rPr><w:t>kursiv äöü</w:t></w:r>'
        '<w:r><w:tab/><w:t>nach Tab</w:t></w:r></w:p>')
rc, out = run(p)
check("t1 rc", rc == 0, out)
check("t1 heading+center", "head=1" in out and "just=1" in out, out)
check("t1 bold sz32", "b=1 i=0 u=0 sz=32" in out, out)
check("t1 umlaute geos", "<86>berschrift <A7>" in out and "<8A><9A><9F>" in out, out)
check("t1 italic underline", "i=1 u=1" in out, out)
check("t1 entity+tab", "Normal & " in out and "nach Tab" in out, out)

# 2: Liste + Tabelle
p = os.path.join(HERE, "t2.docx")
docx(p, '<w:p><w:pPr><w:numPr><w:ilvl w:val="0"/></w:numPr></w:pPr><w:r><w:t>Erstens</w:t></w:r></w:p>'
        '<w:p><w:pPr><w:numPr><w:ilvl w:val="1"/></w:numPr></w:pPr><w:r><w:t>Unterpunkt</w:t></w:r></w:p>'
        '<w:tbl><w:tr><w:tc><w:p><w:r><w:t>A1</w:t></w:r></w:p></w:tc>'
        '<w:tc><w:p><w:r><w:t>B1</w:t></w:r></w:p></w:tc></w:tr></w:tbl>')
rc, out = run(p)
check("t2 liste", "list=0" in out and "list=1" in out and "Erstens" in out, out)
check("t2 tabelle", "tbl=1" in out and "A1" in out and "B1" in out, out)

# 3: grosses Dokument (Streaming)
p = os.path.join(HERE, "t3.docx")
docx(p, "".join(f'<w:p><w:r><w:t>Absatz {i} mit etwas Text zum Fuellen.</w:t></w:r></w:p>' for i in range(3000)))
rc, out = run(p)
check("t3 gross", rc == 0 and "Absatz 2999" in out, out[-500:])

# 4: ODT als Negativtest (ZIP ohne word/document.xml)
p = os.path.join(HERE, "t4.odt")
with zipfile.ZipFile(p, "w") as z:
    z.writestr("mimetype", "application/vnd.oasis.opendocument.text")
    z.writestr("content.xml", "<office:document/>")
rc, out = run(p)
check("t4 odt abgelehnt", rc != 0 and "no-document-xml" in out, out)

# 5: defekte Datei / kein ZIP
p = os.path.join(HERE, "t5.docx")
open(p, "wb").write(b"Das ist kein ZIP, nur Text.")
rc, out = run(p)
check("t5 kein zip", rc != 0 and "not-zip" in out, out)

# 6: abgeschnittenes ZIP
p = os.path.join(HERE, "t6.docx")
docx(p, '<w:p><w:r><w:t>Test</w:t></w:r></w:p>')
data = open(p, "rb").read()
open(p, "wb").write(data[:len(data)//2])
rc, out = run(p)
check("t6 abgeschnitten kein Absturz", "ERROR" in out or "RC=" in out, out)

# 7: echtes LibreOffice-DOCX (t7-lo.docx, von LibreOffice geschrieben):
# Ueberschriften, Fett/Kursiv/Unterstrichen, Liste, Tabelle, Link;
# Tabstopp-Definitionen in pPr duerfen keine Tab-Zeichen erzeugen.
p = os.path.join(HERE, "t7-lo.docx")
rc, out = run(p)
check("t7 libreoffice rc", rc == 0, out)
check("t7 ueberschrift+umlaute", "head=1" in out and "Gr<9F><A7>e aus Geithain" in out, out)
check("t7 liste ohne pPr-tabs", "Erster Punkt mit <9F>" in out and "[<09>]" not in out, out)
check("t7 tabelle+link", "Spalte A" in out and "Link zu GitHub" in out, out)

print("FEHLER:", len(fails))
sys.exit(1 if fails else 0)
