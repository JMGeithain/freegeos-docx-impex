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

# 14: Schriftfarben: am Text, aus Formatvorlagen (mit Grundlage,
# Standardvorlage, docDefaults), Zeichenvorlage, "auto", Weiss,
# Listenzeichen, Tabellenzelle, verfolgte Aenderung
styles = ('<?xml version="1.0"?><w:styles xmlns:w="urn:x">'
  '<w:docDefaults><w:rPrDefault><w:rPr><w:color w:val="101010"/></w:rPr></w:rPrDefault></w:docDefaults>'
  '<w:style w:type="paragraph" w:default="1" w:styleId="Standard"><w:rPr><w:color w:val="333333"/></w:rPr></w:style>'
  '<w:style w:type="paragraph" w:styleId="Heading1"><w:basedOn w:val="Standard"/>'
  '<w:rPr><w:color w:val="2F5496" w:themeColor="accent1"/></w:rPr></w:style>'
  '<w:style w:type="paragraph" w:styleId="Heading2"><w:basedOn w:val="Heading1"/></w:style>'
  '<w:style w:type="character" w:styleId="Hyperlink"><w:rPr><w:color w:val="0563C1"/><w:u w:val="single"/></w:rPr></w:style>'
  '<w:style w:type="paragraph" w:styleId="KreisA"><w:basedOn w:val="KreisB"/></w:style>'
  '<w:style w:type="paragraph" w:styleId="KreisB"><w:basedOn w:val="KreisA"/></w:style>'
  '<w:style w:type="table" w:styleId="Gitter"><w:tblStylePr w:type="firstRow"><w:rPr><w:color w:val="ABCDEF"/></w:rPr></w:tblStylePr></w:style>'
  '</w:styles>')
def fr(text, rpr=""):
    return f'<w:r><w:rPr>{rpr}</w:rPr><w:t>{text}</w:t></w:r>'
def fp(style, runs, extra=""):
    st = f'<w:pStyle w:val="{style}"/>' if style else ""
    return f'<w:p><w:pPr>{st}{extra}</w:pPr>{runs}</w:p>'
rot = '<w:color w:val="FF0000"/>'
p = os.path.join(HERE, "t14.docx")
docx(p, fp("", fr("Direkt", rot) + fr("Vorgabe") + fr("Auto", '<w:color w:val="auto"/>')
             + fr("Weiss", '<w:color w:val="FFFFFF"/>') + fr("Unsinn", '<w:color w:val="blau"/>'))
        + fp("Heading1", fr("Titel")) + fp("Heading2", fr("Untertitel"))
        + fp("Heading1", fr("TitelRot", rot)) + fp("KreisA", fr("Kreis"))
        + fp("", fr("Link", '<w:rStyle w:val="Hyperlink"/>'))
        + fp("", fr("Punkt"), '<w:numPr><w:ilvl w:val="0"/></w:numPr><w:rPr><w:color w:val="00B050"/></w:rPr>')
        + fp("", fr("Geaendert", rot + '<w:rPrChange><w:rPr><w:color w:val="0000FF"/></w:rPr></w:rPrChange>'))
        + '<w:tbl><w:tr><w:tc>' + fp("Heading1", fr("Zelle")) + '</w:tc><w:tc>'
        + fp("", fr("ZelleRot", rot)) + '</w:tc></w:tr></w:tbl>',
     {"word/styles.xml": styles})
rc, out = run(p)
def lauf(text):          # Zeile des Laufs mit diesem Text
    return next((l for l in out.splitlines() if l.startswith("RUN") and l.endswith(f"[{text}]")), "")
check("t14 farbe am text", rc == 0 and "col=FF0000" in lauf("Direkt"), out)
check("t14 standardvorlage", "col=333333" in lauf("Vorgabe") and "col=333333" in lauf("Unsinn"), out)
check("t14 auto und weiss schwarz", lauf("Auto") and "col=" not in lauf("Auto")
      and lauf("Weiss") and "col=" not in lauf("Weiss"), out)
check("t14 vorlage und grundlage", "col=2F5496" in lauf("Titel") and "col=2F5496" in lauf("Untertitel"), out)
check("t14 text vor vorlage", "col=FF0000" in lauf("TitelRot"), out)
check("t14 kreis haengt nicht", "col=101010" in lauf("Kreis"), out)
check("t14 zeichenvorlage", "col=0563C1" in lauf("Link"), out)
check("t14 listenzeichen", "prefix=[<A5> ] col=00B050" in out and "col=333333" in lauf("Punkt"), out)
check("t14 verfolgte aenderung", "col=FF0000" in lauf("Geaendert"), out)
check("t14 tabellenzelle", "col=2F5496" in lauf("Zelle") and "col=FF0000" in lauf("ZelleRot"), out)

# ohne styles.xml: keine Vorlagenfarben, Farbe am Text bleibt
docx(p, fp("Heading1", fr("Titel") + fr("Rot", rot)))
rc, out = run(p)
check("t14 ohne styles.xml", "col=" not in lauf("Titel") and "col=FF0000" in lauf("Rot"), out)

# 15: leere Behaelter (Regression): <w:shd/> verschluckte alle
# folgenden Tabs/Umbrueche, <w:del/> an der Absatzmarke den
# ganzen folgenden Text
p = os.path.join(HERE, "t15.docx")
docx(p, fp("", fr("Schattiert", '<w:shd w:val="clear" w:fill="FFFF00"/>')
             + '<w:r><w:tab/><w:t>nachTab</w:t></w:r>')
        + fp("", fr("Vorher"), '<w:rPr><w:del w:id="1" w:author="x"/></w:rPr>')
        + fp("", fr("Nachher")))
rc, out = run(p)
check("t15 tab nach shd", "<09>nachTab" in out or "[<09>]" in out, out)
check("t15 text nach del-marke", lauf("Vorher") and lauf("Nachher"), out)

# 16: von LibreOffice geschriebenes DOCX mit Farben (t16-lo.docx)
rc, out = run(os.path.join(HERE, "t16-lo.docx"))
check("t16 libreoffice farben", rc == 0 and "col=FF0000" in lauf("rot")
      and "col=0000FF" in lauf("blau") and "col=00B050" in lauf("hellgruen")
      and "col=ED7D31" in lauf("orange"), out)
check("t16 ueberschrift aus vorlage", "col=" in lauf("Farbiger Text in GeoWrite"), out)

check("t16 numId 0 ist keine liste", "head=1 list=0" not in out.split("MAIN")[1].split("RUN")[0].splitlines()[-1], out)

# 17: altes DOC-Format (docold.c), von LibreOffice geschrieben:
# Farben, Schnitte, Groessen, Listen, Tabelle mit Tabstopps
rc, out = run(os.path.join(HERE, "t17-farben.doc"))
check("t17 doc rc+erkennung", rc == 0 and "PROBE=0" in out, out)
check("t17 doc farben", "col=FF0000" in lauf("rot") and "col=00B050" in lauf("hellgruen")
      and "col=ED7D31" in lauf("orange") and "col=843C0C" in lauf("braun")
      and "col=" not in lauf("Kopf weiss"), out)
check("t17 doc schnitte+groesse", "b=1 i=0 u=0" in lauf("Fett und rot")
      and "i=1" in lauf("kursiv und blau") and "u=1" in lauf("unterstrichen und gruen")
      and "sz=48" in lauf("Grosser oranger Text"), out)
check("t17 doc vorlage", "b=1" in lauf("Farbiger Text in GeoWrite")
      and "col=365F91" in lauf("Farbiger Text in GeoWrite"), out)
check("t17 doc liste", out.count("prefix=[<A5> ]") == 2, out)
check("t17 doc tabelle", out.count("tbl=1 bold=0 tabs=1 tab0=216") == 2
      and "col=0000FF" in lauf("Zelle blau"), out)
check("t17 doc umlaute", "<8A><9A><9F><A7>." in out, out)

# 18: DOC-Fehlerwege: abgeschnitten, kein Word darin, kein Speicher
data = open(os.path.join(HERE, "t17-farben.doc"), "rb").read()
p = os.path.join(HERE, "t18.doc")
for n in (600, 5000, len(data) // 2):
    open(p, "wb").write(data[:n])
    rc, out = run(p)
    check(f"t18 abgeschnitten bei {n}", "ERROR" in out or "RC=0" in out, out)
open(p, "wb").write(data.replace("WordDocument".encode("utf-16le"),
                                 "XordDocument".encode("utf-16le")))
rc, out = run(p)
check("t18 kein word-dokument", rc != 0 and "ERROR doc 1" in out, out)
os.environ["DOCOLD_NOMEM"] = "1"
rc, out = run(os.path.join(HERE, "t17-farben.doc"))
del os.environ["DOCOLD_NOMEM"]
check("t18 kein speicher", rc != 0 and "ERROR doc 4" in out, out)

# 19: Zeilenumbruch wird ein Absatzende, in Tabellen Leerzeichen; Euro
p = os.path.join(HERE, "t19.docx")
docx(p, '<w:p><w:r><w:t>eins</w:t><w:br/><w:t>zwei \u20ac</w:t></w:r></w:p>'
        '<w:tbl><w:tr><w:tc><w:p><w:r><w:t>a</w:t><w:br/><w:t>b</w:t></w:r></w:p></w:tc></w:tr></w:tbl>')
rc, out = run(p)
check("t19 umbruch+euro", "<0D>" in out and "zwei <DB>" in out and "<0A>" not in out, out)

# 20: Regression LinkGraphicsIntoTransfer: MemReAlloc liefert ein
# Handle, keine Adresse (Absturz ab etwa vier Bildern). Nur als
# Quelltext-Waechter pruefbar.
goc = open(os.path.join(HERE, "..", "imptproc.goc")).read()
check("t20 memrealloc", "MemDeref(mh)" in goc
      and "ttbh = (TextTransferBlockHeader *)\n                MemReAlloc" not in goc, "")

print("FEHLER:", len(fails))
sys.exit(1 if fails else 0)
