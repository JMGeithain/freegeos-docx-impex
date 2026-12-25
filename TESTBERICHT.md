# Testbericht DOCX-Import MVP

Stand: 15.12.2026

## Verifiziert (Host)

Scanner-Kern `docxscan.c` ist portables C und wird auf dem Host mit
echten .docx-Dateien getestet (`tests/hosttest.c` liest das ZIP über
zlib – dieselbe Rolle wie MiniZip auf GEOS – und fährt den Scanner):

```
gcc -Wall -O2 -o tests/hosttest tests/hosttest.c docxscan.c -lz
python3 tests/run_tests.py
```

Ergebnis: **12/12 Prüfungen OK**, darunter

- Überschrift Heading1 zentriert, fett, 16 pt (sz=32)
- Umlaute/ß korrekt in GEOS-Bytes (Ü=<9A>, ß=<E1>, äöü=<84><94><81>)
- kursiv+unterstrichen, Entity `&amp;`, Tabulator
- Listenebenen 0 und 1, Tabellenzellen erkannt
- Großes Dokument (3000 Absätze) stromweise ohne Fehler
- ODT (ZIP ohne word/document.xml) sauber abgelehnt
- Kein ZIP / abgeschnittenes ZIP: Fehlermeldung statt Absturz

Der erste Testlauf fand einen echten Fehler (Attribute gingen beim
Tag-Zerlegen verloren: Ausrichtung, Schriftgröße, Listenebene) –
behoben und danach alle Prüfungen grün.

## Nicht verifiziert (ehrlich)

- **Kein GOC-Build hier möglich:** In dieser Umgebung gibt es keine
  FreeGEOS-Werkzeuge (goc/glue/pmake) und keinen vollständigen
  FreeGEOS-Baum (nur sparse Klon der Studie). `docx.lib` konnte
  daher nicht gebaut und der Import nicht in GeoWrite/Basebox
  per Screenshot geprüft werden. Es gibt keine gefälschte Binary.
- **MiniZip-Signaturen** in `imptproc.goc` folgen den Exportnamen aus
  `Library/Breadbox/MiniZip/minizip.gp`; Parameter/Rückgabewerte vor
  dem ersten Build gegen die dortigen Header abgleichen.
- **Token-ID** 16481 in `docx.gp` ist ein Platzhalter; freie ID im
  TLTX-Bereich prüfen (RTF=16431).
- **Textattribut-Felder** (VTPA_justification, VTCA_textStyles,
  TS_BOLD/ITALIC/UNDERLINE, J_*) nach RTF-Vorlage und
  Include/Objects/Text/tCommon.def verwendet; beim Build verifizieren.
- Absatztrenner/Tabellen-Tabs in der Senke sind MVP-Vereinfachungen
  und erst im echten GeoWrite-Lauf zu beurteilen.

## Nächste Schritte

1. In FreeGEOS-Baum einhängen, bauen, Warnungen/Fehler beheben.
2. `docx.lib` in Testinstallation nach `SYSTEM\IMPEX`, Import in
   GeoWrite mit Word-/LibreOffice-/Google-Docs-Dateien prüfen
   (Screenshot), inkl. großer und defekter Datei.
3. Danach Stufe 2 (styles.xml, numbering.xml, Tabellen) und
   Stufe 3 (Bilder) nach Machbarkeitsstudie.

## Stand 15.12.2026 (Werkzeugkette)

Beim Einrichten der FreeGEOS-Werkzeugkette ist der lokale
FreeGEOS-Quellbaum (sparse Klon aus der Machbarkeitsstudie) in eine
Ausführungs-Sicherheitsprüfung gelaufen. Dadurch darf aus diesem
Baum vorerst nichts ausgeführt, gebaut oder getestet werden, bis
Johannes das ausdrücklich freigibt. Es wurde daher in diesem
Schritt nichts gebaut, nichts in den Baum kopiert und kein
GeoWrite-Test durchgeführt. Quellcode und Host-Tests (12/12)
bleiben unverändert gültig.

## Stand 15.12.2026 (nach Freigabe, erneute Prüfung)

Johannes hat den Bau ausdrücklich freigegeben. Beim ersten Zugriff
ist der lokale FreeGEOS-Quellbaum dennoch erneut in eine
Ausführungs-Sicherheitsprüfung gelaufen; ohne erneute ausdrückliche
Freigabe nach diesem Hinweis darf daraus nichts ausgeführt, gebaut
oder kopiert werden. Es wurde daher weiterhin nichts gebaut und
kein GeoWrite-Test durchgeführt. Voraussetzungen und geplanter
Ablauf stehen in BUILD.md. Host-Tests bleiben 12/12 OK.

## Stand 15.12.2026 (Checkout beschafft, Bau erneut blockiert)

Nach Johannes' erneuter Freigabe wurden der vollständige
FreeGEOS-Checkout und der OpenWatcom-Snapshot 2020-12-01
beschafft (siehe BUILD.md), aber nichts daraus ausgeführt.
Der Inhalt ist erneut in eine Ausführungs-Sicherheitsprüfung
gelaufen; ohne erneute ausdrückliche Freigabe nach diesem Hinweis
darf nicht gebaut oder getestet werden. Host-Tests bleiben
12/12 OK, keine Library, kein GeoWrite-Test.

## Nachtrag 15.12.2026: Build und GeoWrite-Laufzeittest

- Werkzeugkette eingerichtet (OpenWatcom `binl64`, 32-Bit-Werkzeuge
  per `qemu-i386`-Wrapper, pmake mit `MAKE=`-Override, `.ldf` nach
  `Installed/Include` kopiert); Gesamt-Build `Installed` EXIT=0.
- Library gebaut: `docx.lib` 5.874 Byte,
  SHA256 `e0d012b1711939ac122214d2419fc5f184f909544abc758f258d650c09e8be73`;
  `docxec.lib` 8.458 Byte,
  SHA256 `a5dc6f4ba8eca7eba23e6ee693aa97ed8d3828a73f9d02a9db7e8cbf99938885`.
- Zielumgebung per `buildbbx.pl` (NC) erzeugt, `DOCX.GEO` in
  `SYSTEM\IMPEX`, Start per Basebox, Import in GeoWrite:
  - `TEST1.DOCX`: Überschrift zentriert/fett/groß „Überschrift ß“,
    „Normal & kursiv äöü nach Tab“ mit Kursiv+Unterstrichen und
    korrekten Umlauten (`shots/32-t1.png`).
  - `TEST2.DOCX`: Liste („Erstens“, „Unterpunkt“ eingerückt) und
    Tabelle (Zellen A1/B1 als eigene Absätze) (`shots/34-t2.png`).
  - Negativtest `TEST4.ODT`: sauber abgelehnt, Fehlermeldung
    IM-08, kein Absturz (`shots/38-odt.png`).
  - Zum Vergleich RTF-Import in derselben Umgebung: gleich enges
    Layout am Seitenanfang (`shots/36-rtf.png`) – kein DOCX-Fehler.
- Host-Tests nach Charset-Korrektur wieder 12/12 OK
  (Ü=<86>, ß=<A7>, äöü=<8A><9A><9F>).
- Behobene Laufzeitfehler: IM-02 (fehlende `docx.rev`/Protokoll),
  Hängen bei Funktionszeiger-Callbacks, KR-09 (fehlendes
  Seitenlayout im Transfer), falsche Umlaute (CP437 statt GEOS).
- Nicht verifiziert: echtes Word-Dokument aus Microsoft Word
  (Testdateien sind synthetisch, aber echte .docx/ZIP-Struktur),
  große Dokumente in GeoWrite, Bilder, numbering/styles-Feintuning,
  Export (bewusst nicht unterstützt), Token-ID endgültig frei.

## Nachtrag 15.12.2026 (später): echtes LibreOffice-DOCX + großes Dokument

- Mit LibreOffice ein echtes DOCX erzeugt (Überschriften, Fett/Kursiv/
  Unterstrichen, Aufzählungs- und nummerierte Liste, Tabelle,
  zentriert/rechtsbündig, Hyperlink, Umlaute/ß) und hostseitig durch
  den Scanner gefahren: alles erkannt, Linktext kommt mit.
- Dabei gefunden und in `docxscan.c` behoben: Tabstopp-Definitionen
  `<w:tabs><w:tab .../></w:tabs>` in den Absatz-Eigenschaften
  (`w:pPr`, schreiben Word/LibreOffice bei Listen) erzeugten echte
  Tab-Zeichen vor dem Listentext. `tab`/`br`/`cr` werden jetzt in
  `pPr` ignoriert. Regressionstest `tests/t7-lo.docx` (die
  LibreOffice-Datei) in `tests/run_tests.py` aufgenommen:
  Host-Tests jetzt 16/16 OK.
- Großes Dokument hostseitig geprüft: 1.500 Absätze mit
  Kapitelüberschriften (python-docx, Word-Vorlagenpaket), alle
  1.516 Absätze vollständig gelesen, RC=0.
- Offen: Library mit der pPr-Korrektur neu bauen (hier fehlt nach
  einem Neustart `qemu-i386` für die 32-Bit-Werkzeuge; ein Befehl
  laut BUILD.md, sobald qemu wieder da ist) und die LibreOffice-
  Datei in GeoWrite importieren. Die vorliegende `docx.lib`/
  `docxec.lib` enthalten die Korrektur noch nicht.
- Weiter offen: echtes Microsoft-Word-Dokument, Bilder,
  Token-ID endgültig bestätigen, Upload-Entscheidung (Johannes).

## Nachtrag 15.12.2026 (Neubau + GeoWrite-Test der Korrektur)

- `qemu-i386` statisch wieder beschafft (Wrapper unter
  `~/workspace/freegeos-build/wrappers/`), Library mit der
  pPr-Korrektur neu gebaut, EXIT=0: `docx.lib` 5.890 Byte,
  SHA256 `145d85dee309a7fdf0a68a60f54e3090b380bfe2828fadf235a6ce3fbba8ba4c`;
  `docxec.lib` 8.490 Byte,
  SHA256 `3081ad83f4e4ebd01c002bc9be98e76428ae1fad654d1e49798c359acc2e3eaa`.
  Host-Tests erneut 16/16 OK.
- GeoWrite-Test per Basebox (NC-Zielumgebung, neue Library als
  `SYSTEM\IMPEX\DOCX.GEO`): LibreOffice-Datei
  `tests/t7-lo.docx` als `TEST7.DOCX` importiert
  (`shots/44-t7.png`): Überschrift „Überschrift aus
  LibreOffice – Grüße aus Geithain“, Fett/Kursiv/Unterstrichen,
  Umlaute äöü ÄÖÜ ß, Aufzählungs- und nummerierte Liste ohne
  führende Tab-Zeichen, Tabelle (Zellen als Absätze),
  zentrierter und rechtsbündiger Absatz, Linktext vorhanden.
- Großes Dokument `tests/t3.docx` (3.000 Absätze) in GeoWrite
  importiert (`shots/47-t3.png`), per Strg+Ende bis „Absatz 2999“
  auf Seite 53 geprüft (`shots/48-t3-end.png`), kein Absturz.
- Damit ist der oben als offen notierte Neubau erledigt.
  Weiter offen: echtes Microsoft-Word-Dokument, Bilder
  (Stufe 3), Token-ID 16481 vor Upstream endgültig bestätigen.

## Nachtrag 15.12.2026: DOS-Endung .DOC

- Problem: Unter DOS (8.3) hat eine DOCX-Datei nur die Endung
  `.DOC`, die Maske `*.docx` greift nicht.
- Lösung: zweites Sub-Format in `manager.asm` (wie RTF-Vorlage
  mit FAKE_DOC): „Microsoft Word (DOCX als .DOC)“, Maske
  `*.doc`, nur Import. `GetFormat` entscheidet unverändert am
  Inhalt (PK-Signatur + `word/document.xml`), echte alte
  `.doc`-Dateien gehen weiter an den Word-Translator.
- Neu gebaut, EXIT=0: `docx.lib` 5.954 Byte, SHA256
  `f122fb06dc980b39cee5cb55839388a2d97a9959deec9277d5360c44d764dbbf`;
  `docxec.lib` 8.554 Byte, SHA256
  `0a3658091b634bde71c76536cbb7e9845ec2e9b898e6e086c320a87d91f571f8`.
- GeoWrite-Test (Basebox/DOSBox, NC-Zielumgebung): Formatliste
  zeigt „Microsoft Word (DOCX als .DOC)“ (`shots/49-doc-formats.png`),
  Maske `*.DOC` listet TEST.DOC/ALT.DOC. TEST.DOC (echte
  DOCX-Struktur) importiert (`shots/50-test-doc.png`):
  Überschrift, Umlaute, Listen ohne führende Tabs, Tabelle.
  ALT.DOC (kein ZIP) sauber abgelehnt, Error TR-04, kein
  Absturz (`shots/51-alt-doc.png`).
- ODT hat das Problem nicht: Endung `.odt` ist 3-stellig und
  passt in 8.3.

## Bilder, Tabellen, Listen – 15.12.2026

Johannes hat den bisherigen Import auf seinem System bestätigt
(Umlaute/Überschriften sauber, Listen ungetestet) und „weiter mit
den Bildern und Tabellen“ beauftragt. Kein GitHub-Upload.

### Host-Tests

`tests/run_tests.py`: **31 Prüfungen, alle grün** (`FEHLER: 0`),
inkl. bisheriger Tests (Überschriften, Umlaute, 3.000 Absätze,
ODT-Ablehnung, defekte ZIPs, echtes LibreOffice-DOCX t7).
Neu: t8 numbering.xml (Bullet-Ebenen, Decimal mit
startOverride=3, Lower Letter, Neustart tieferer Ebene),
t9 Tabelle (3 Spalten, Kopfzeile fett, Tabstopps 144/288 pt,
Umlaut, Mehrfach-Absatz in Zelle, leere Zelle, gridSpan mit
Doppeltab), t10 Bilder (rels, Inline 200×100 pt, verankert
300×150 pt, mc:Fallback ohne Dublette), t11 echtes
LibreOffice-DOCX mit PNG+JPEG, 3×4-Tabelle, Listen.

### GeoWrite/Basebox (eigene ENSEMBLE-Kopie)

Testdatei `tests/t11-lo.docx` (mit python-docx gebaut, von
LibreOffice als DOCX neu geschrieben): Überschrift mit Umlauten,
PNG-Bild, Zwischenabsatz, JPEG-Bild, Tabelle 3×4 mit Kopfzeile
Name/Ort/Zahl und Umlaut-Zeilen, Aufzählung mit Unterpunkt,
nummerierte Liste mit Unter-Nummer.

- `shots/78-t11-images.png`: PNG und JPEG sichtbar und
  vernünftig groß (230×138 pt), Überschrift/Umlaute korrekt,
  Tabelle spaltig.
- `shots/79-t11-lists.png`: Tabelle (Kopfzeile fett), Bullets,
  nummerierte Liste 1./2./1. (Unter-Nummer)/3., Schlussabsatz.
  Hinweis: LibreOffice schrieb Unterpunkt/Unter-Nummer in dieser
  Datei als Ebene 0; Nummerierung startet trotzdem korrekt neu.
- `shots/80-select-doc.png`, `shots/81-t11-doc.png`: dieselbe
  Datei als `TEST11.DOC` (DOS-Endung) importiert, Bilder und
  Tabelle ebenfalls korrekt.

Zwischenstand/Falle: Bilder waren zunächst nur leere Flächen
(`VTG_vmChain=0` im gespeicherten Dokument), weil
`TextFinishWithClipboardObject` die Grafik-Ketten nicht in den
Transfer-Header-Baum verlinkt; behoben durch
`LinkGraphicsIntoTransfer` (Details in BUILD.md).

### Library

`docx.lib` 15.526 Byte, SHA256
`e8f852656866ced5c5ea2b9d51c8b21f6336371faf5a42de3cc19359354941e3`;
`docxec.lib` 22.918 Byte, SHA256
`53cb9ad08ee4776c86b6c8ce3cab786324ce35b9a7dd784da6e79eac66cf7dc8`.
Installation als `SYSTEM\IMPEX\DOCX.GEO`; Voraussetzungen in
`SYSTEM`: MINIZIP, PNGLIB, IJGJPEG, EXTGRAPH, COLOR.

### Ehrliche Grenzen

- Max. 32 Bilder, max. 48 Beziehungen; weitere werden übersprungen.
- Nur PNG/JPEG; EMF/WMF/GIF/BMP/TIFF und externe/verlinkte
  Bilder werden still übersprungen.
- Verankerte/floatende Bilder werden inline eingefügt.
- Bildgröße max. 468×600 pt, proportional skaliert; große
  JPEGs werden verkleinert dekodiert; PNG-Grenzen von pnglib
  (sehr breite Bilder/Scanline) gelten.
- Verschachtelte Tabellen als Text in die Zelle gefaltet;
  mehrere Zellabsätze mit Leerzeichen verbunden; Tabellen ohne
  `tblGrid`/`tcW` ggf. ohne echte Tabstopps; Kopfzeilen-Heuristik
  `tblHeader` oder erste Zeile mit `trPr` (kann bei Tabellen ohne
  echte Kopfzeile die erste Zeile fett machen).
- Listen ohne `numbering.xml` als Aufzählung; unbekannte
  Zählformate fallen auf Dezimal zurück.
- Kein echtes Microsoft-Word-Dokument getestet (synthetische +
  LibreOffice-Dateien); Token-ID 16481 vor Upstream bestätigen.

## Nachtrag 15.12.2026: JPEG-Alt-Fehler behoben

Derselbe Alt-Fehler wie im ODT-Import steckte noch hier:
Schlug `MemAlloc` in `_set_error_handler` (`manager.asm`)
fehl, wurde Erfolg (Rückgabe 0) mit Null-Handle gemeldet;
`DecodeJpeg` konnte den Fehlschlag nicht erkennen und lief
mit leerem Fehlerkontext weiter – ein späterer ijgjpeg-Fehler
wäre ins Leere gesprungen. Jetzt meldet der Fehlerausgang
`returnErr` ehrlich Rückgabe 1 mit Null-Handle; `DecodeJpeg`
(`imptproc.goc`) landet damit im selben Aufräumzweig wie beim
ijgjpeg-Rücksprung (-1) und überspringt das JPEG-Bild, der
Text bleibt. Kommentare in beiden Dateien mitgezogen.

Span-Stapel-Überlauf (ODT-Scanner) kommt hier sinngemäß nicht
vor: Der DOCX-Scanner hat keinen Span-Stapel, Runs (`w:r`)
sind flach mit eigener Formatierung je Lauf; die Tiefen
(`prDepth`, `fallbackDepth`, `delDepth`, `tableDepth`) sind
unbegrenzte Zähler mit Klemmung bei 0. Regressionstest t12
prüft 12-fach verschachteltes `mc:Fallback`/`w:del` mit
anschließendem normalem fetten Lauf.

- Host-Tests: **36/36 grün** (neu t12 Verschachtelung, t13
  Quelltext-Wächter für den ASM-Fehlerausgang; gegen den alten
  Stand schlägt t13 fehl).
- Library neu gebaut, EXIT=0: `docx.lib` 15.526 Byte, SHA256
  `e8f852656866ced5c5ea2b9d51c8b21f6336371faf5a42de3cc19359354941e3`;
  `docxec.lib` 22.918 Byte, SHA256
  `53cb9ad08ee4776c86b6c8ce3cab786324ce35b9a7dd784da6e79eac66cf7dc8`.
- GeoWrite-Test (eigene ENSEMBLE-Kopie, DOSBox/Basebox-
  Konfiguration, neue `DOCX.GEO` in `SYSTEM\IMPEX`):
  LibreOffice-Datei `tests/t11-lo.docx` als `TEST11.DOC` mit
  Format „Microsoft Word (DOCX als .DOC)“ importiert – PNG-
  und JPEG-Bild sichtbar, Tabelle spaltig mit fetter
  Kopfzeile, Aufzählung und Nummerierung korrekt, Umlaute
  sauber (`shots/82-t11-doc-fix.png`,
  `shots/83-t11-lists-fix.png`, selbst angesehen).
- Auf Johannes' System ist dieser Stand noch nicht getestet.

## Stand 25.12.2026: farbiger Text

Dabei behoben: Leere Elemente wie `<w:shd .../>` (Schattierung)
ließen danach alle Tabs und Zeilenumbrüche verschwinden, eine
gelöschte Absatzmarke (`<w:del .../>`) den ganzen folgenden Text.
`w:numId="0"` („keine Liste“) erzeugte trotzdem einen
Aufzählungspunkt.

`docx.lib` 17.562 Byte, SHA256
`a022fa08ce3ff38d5a66f605d47b2b4ad3e842559e9f04b0922ce3dc4bdb709b`;
`docxec.lib` 25.930 Byte, SHA256
`0abfba13e4b37897b187c2b8acbcf783923ab141272e52fa7d0ba2ae0dc8f749`.
Host-Tests 52/52. In GeoWrite geprüft (FreeGEOS CI-latest in DOSBox,
64K-Farben): Import mit Farben, Speichern und Wiederöffnen, Bilder aus `t11-lo.docx`
(`shots/90-farben.png`). Die EC-Fassung ist gebaut, aber nicht
in GeoWrite getestet. Die benötigten Library-Protokolle sind
dieselben wie am 15.12.2026.

## Stand 25.12.2026: altes DOC-Format

`docold.c` liest Word 97 bis 2003: Text, fett/kursiv/unterstrichen,
Schriftgröße und -farbe, Formatvorlagen, Ausrichtung, Listen,
Tabellen (wie bei DOCX als Zeilen mit Tabstopps), PNG- und
JPEG-Bilder. Hervorgegangen aus dem Word-Import für GeoWorks 1.
Nicht übernommen werden Kopf-/Fußzeilen, Fußnoten, Textfelder,
Schriftart, EMF/WMF-Bilder und mehrstufige Nummern wie „1.2“.

Dabei behoben (auch für DOCX):

- Absturz (KR-09) ab etwa vier Bildern: `MemReAlloc` liefert ein
  Handle, der Code benutzte es als Adresse.
- „Document too big“ bei mehreren großen JPEG-Bildern: Sie werden
  beim Einlesen auf das Doppelte der Anzeigegröße verkleinert.
- Graustufen-JPEGs fehlten, JPEGs über 1200 Punkte Breite hatten
  falsche Farben.
- Listen waren in der ersten Zeile nicht eingerückt.
- Zeilenumbrüche im Absatz gingen verloren, „€“ wurde „?“.

`docx.lib` 33.372 Byte, SHA256
`77845b00a9e86b2f850b76cbe3202a00605bda536c5895cb1a6e74ff1d84e83f`;
`docxec.lib` 49.296 Byte, SHA256
`13415845baa9be27b9c0e2457432f633ba9223fc3247a154f8089473f2e7fdf1`.
Host-Tests 66/66. Leser zusätzlich mit den 159 DOC-Testdateien von
Apache POI (139 gelesen, übrige abgelehnt) und 1500 absichtlich
beschädigten Dateien geprüft: kein Absturz. In GeoWrite geprüft
(FreeGEOS CI-latest, DOSBox, 64K-Farben), auch mit der EC-Fassung;
die letzten beiden Korrekturen (Umbruch, Euro) nur mit der normalen
(`shots/91-altes-doc.png`).

