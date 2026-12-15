#!/usr/bin/env python3
"""Erzeugt echte .docx-Testdokumente und prueft den Scanner-Kern."""
import subprocess, sys, zipfile, os
HERE = os.path.dirname(os.path.abspath(__file__))
BIN = os.path.join(HERE, "hosttest")

def docx(path, body, extra=None):
    xml = ('<?xml version="1.0" encoding="UTF-8"?>'
           '<w:document xmlns:w="http://schemas.openxmlformats.org/wordprocessingml/2006/main"'
           ' xmlns:r="http://schemas.openxmlformats.org/officeDocument/2006/relationships"'
           ' xmlns:a="http://schemas.openxmlformats.org/drawingml/2006/main"'
           ' xmlns:wp="http://schemas.openxmlformats.org/drawingml/2006/wordprocessingDrawing"'
           ' xmlns:mc="http://schemas.openxmlformats.org/markup-compatibility/2006">'
           f'<w:body>{body}</w:body></w:document>')
    with zipfile.ZipFile(path, "w", zipfile.ZIP_DEFLATED) as z:
        z.writestr("[Content_Types].xml", "<Types/>")
        z.writestr("word/document.xml", xml)
        for name, data in (extra or {}).items():
            z.writestr(name, data)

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
check("t7 liste ohne pPr-tabs", "Erster Punkt mit <9F>" in out and "[<09>Erster" not in out, out)
check("t7 listenarten", "prefix=[<A5> ]" in out and "prefix=[1. ]" in out and "prefix=[2. ]" in out, out)
check("t7 tabelle spaltig", "tbl=1 bold=1 tabs=1" in out, out)
check("t7 tabelle+link", "Spalte A" in out and "Link zu GitHub" in out, out)

# 8: numbering.xml - Aufzaehlung, Nummerierung, Ebenen, Neustart tief
numbering = ('<?xml version="1.0"?><w:numbering xmlns:w="urn:x">'
  '<w:abstractNum w:abstractNumId="0">'
  '<w:lvl w:ilvl="0"><w:start w:val="1"/><w:numFmt w:val="bullet"/></w:lvl>'
  '<w:lvl w:ilvl="1"><w:start w:val="1"/><w:numFmt w:val="bullet"/></w:lvl></w:abstractNum>'
  '<w:abstractNum w:abstractNumId="1">'
  '<w:lvl w:ilvl="0"><w:start w:val="1"/><w:numFmt w:val="decimal"/></w:lvl>'
  '<w:lvl w:ilvl="1"><w:start w:val="1"/><w:numFmt w:val="lowerLetter"/></w:lvl></w:abstractNum>'
  '<w:num w:numId="1"><w:abstractNumId w:val="0"/></w:num>'
  '<w:num w:numId="2"><w:abstractNumId w:val="1"/>'
  '<w:lvlOverride w:ilvl="0"><w:startOverride w:val="3"/></w:lvlOverride></w:num>'
  '</w:numbering>')
def lp(num, lvl, text):
    return (f'<w:p><w:pPr><w:numPr><w:ilvl w:val="{lvl}"/>'
            f'<w:numId w:val="{num}"/></w:numPr></w:pPr>'
            f'<w:r><w:t>{text}</w:t></w:r></w:p>')
p = os.path.join(HERE, "t8.docx")
docx(p, lp(1,0,"Punkt A") + lp(1,1,"Unter A") + lp(1,0,"Punkt B") +
        lp(2,0,"Nummer") + lp(2,1,"Buchstabe") + lp(2,1,"Buchstabe2") +
        lp(2,0,"Nummer2") + lp(2,1,"Buchstabe neu"),
     {"word/numbering.xml": numbering})
rc, out = run(p)
check("t8 bullet", out.count("prefix=[<A5> ]") == 2 and "prefix=[<E1> ]" in out, out)
check("t8 nummer startOverride", "prefix=[3. ]" in out and "prefix=[4. ]" in out, out)
check("t8 buchstaben+neustart", "prefix=[a. ]" in out and "prefix=[b. ]" in out
      and out.count("prefix=[a. ]") == 2, out)

# 9: Tabelle 3 Spalten, Kopfzeile, leere Zelle, Mehrfach-Absatz, gridSpan
p = os.path.join(HERE, "t9.docx")
docx(p, '<w:tbl><w:tblGrid><w:gridCol w:w="2880"/><w:gridCol w:w="2880"/>'
        '<w:gridCol w:w="2880"/></w:tblGrid>'
        '<w:tr><w:trPr><w:tblHeader/></w:trPr>'
        '<w:tc><w:p><w:r><w:t>Name</w:t></w:r></w:p></w:tc>'
        '<w:tc><w:p><w:r><w:t>Ort</w:t></w:r></w:p></w:tc>'
        '<w:tc><w:p><w:r><w:t>Zahl</w:t></w:r></w:p></w:tc></w:tr>'
        '<w:tr><w:tc><w:p><w:r><w:t>Änne</w:t></w:r></w:p>'
        '<w:p><w:r><w:rPr><w:i/></w:rPr><w:t>zweite Zeile</w:t></w:r></w:p></w:tc>'
        '<w:tc><w:p/></w:tc>'
        '<w:tc><w:p><w:r><w:t>42</w:t></w:r></w:p></w:tc></w:tr>'
        '<w:tr><w:tc><w:tcPr><w:gridSpan w:val="2"/></w:tcPr>'
        '<w:p><w:r><w:t>Breit</w:t></w:r></w:p></w:tc>'
        '<w:tc><w:p><w:r><w:t>Ende</w:t></w:r></w:p></w:tc></w:tr></w:tbl>')
rc, out = run(p)
check("t9 kopfzeile tabs", "tbl=1 bold=1 tabs=2 tab0=144 tab1=288" in out, out)
check("t9 zeile tabs+umlaut", "tbl=1 bold=0 tabs=2" in out and "<80>nne" in out, out)
check("t9 zellabsaetze leerzeichen", "[ ]" in out and "zweite Zeile" in out, out)
check("t9 leere zelle tab", out.count("[<09>]") >= 4, out)
check("t9 gridspan doppeltab", "[<09><09>]" in out and "Ende" in out, out)

# 10: Bilder (inline + verankert), rels, Fallback-Dublette
rels = ('<?xml version="1.0"?><Relationships xmlns="urn:x">'
        '<Relationship Id="rId5" Type="urn:image" Target="media/image1.png"/>'
        '<Relationship Id="rId6" Type="urn:image" Target="media/image2.jpg"/>'
        '</Relationships>')
def pic(rid, cx, cy, anchor=False):
    tag = "anchor" if anchor else "inline"
    return (f'<w:r><w:drawing><wp:{tag}><wp:extent cx="{cx}" cy="{cy}"/>'
            f'<a:graphic><a:graphicData><pic:pic xmlns:pic="urn:p">'
            f'<pic:blipFill><a:blip r:embed="{rid}"/></pic:blipFill>'
            f'</pic:pic></a:graphicData></a:graphic></wp:{tag}>'
            f'</w:drawing></w:r>')
p = os.path.join(HERE, "t10.docx")
docx(p, '<w:p><w:r><w:t>Vorher </w:t></w:r>' + pic("rId5", 12700*200, 12700*100) +
        '<w:r><w:t> nachher</w:t></w:r></w:p>'
        '<w:p>' + pic("rId6", 12700*300, 12700*150, anchor=True) + '</w:p>'
        '<w:p><mc:AlternateContent><mc:Choice>' + pic("rId5", 12700*50, 12700*50) +
        '</mc:Choice><mc:Fallback>' + pic("rId5", 12700*50, 12700*50) +
        '</mc:Fallback></mc:AlternateContent></w:p>',
     {"word/_rels/document.xml.rels": rels})
rc, out = run(p)
check("t10 rels", "REL id=rId5 target=media/image1.png" in out, out)
check("t10 bild inline", out.count("IMAGE rid=rId5 w=200 h=100") == 2, out)
check("t10 bild verankert", "IMAGE rid=rId6 w=300 h=150" in out, out)
check("t10 fallback keine dublette", out.count("IMAGE rid=rId5 w=50 h=50") == 2, out)


# 11: echtes LibreOffice-DOCX mit PNG+JPEG, 3x4-Tabelle, Listen
p = os.path.join(HERE, "t11-lo.docx")
rc, out = run(p)
check("t11 rc+bilder", rc == 0 and out.count("IMAGE rid=rId2 w=230 h=138") == 2
      and out.count("IMAGE rid=rId3 w=230 h=138") == 2, out)
check("t11 tabelle", out.count("tbl=1") == 4 and "bold=1 tabs=2 tab0=144 tab1=288" in out
      and "Geithain" in out and "Dresden" in out, out)
check("t11 listen", out.count("prefix=[<A5> ]") == 4 and "prefix=[3. ]" in out, out)


# 12: tiefe Verschachtelung (kein Span-Stapel im DOCX-Scanner:
# Runs sind flach, Tiefen sind unbegrenzte Zaehler). 12x
# mc:Fallback und 12x w:del um einen Lauf muessen den Text
# unterdruecken, danach muss ein normaler fetter Lauf wieder
# sauber ankommen - der ODT-Span-Ueberlauf kann hier nicht
# auftreten.
p = os.path.join(HERE, "t12.docx")
inner = '<w:r><w:t>Versteckt</w:t></w:r>'
body = ('<w:p>' + '<mc:Fallback>' * 12 + inner + '</mc:Fallback>' * 12 +
        '<w:del>' * 12 + inner + '</w:del>' * 12 +
        '<w:r><w:rPr><w:b/></w:rPr><w:t>Sichtbar</w:t></w:r></w:p>')
docx(p, body)
rc, out = run(p)
check("t12 tief verschachtelt unterdrueckt", "Versteckt" not in out, out)
check("t12 danach normal fett", "Sichtbar" in out and "b=1" in out, out)

# 13: JPEG-Fehlerpfad in manager.asm (Regression: MemAlloc-
# Fehlschlag in _set_error_handler muss Rueckgabe 1 mit
# Null-Handle melden, nicht Erfolg 0 - sonst laeuft
# DecodeJpeg mit leerem Fehlerkontext weiter). Hostseitig
# nur als Quelltext-Waechter pruefbar, der echte Lauf ist
# der GeoWrite-Test.
asm = open(os.path.join(HERE, "..", "manager.asm"),
           encoding="utf-8", errors="replace").read()
check("t13 jpeg-fehlerpfad meldet fehlschlag",
      "jz\treturnErr" in asm and "mov\tax, 1" in asm
      and "jz\treturnMem" not in asm, asm[-2000:])

print("FEHLER:", len(fails))
sys.exit(1 if fails else 0)
