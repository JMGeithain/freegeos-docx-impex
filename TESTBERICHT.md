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
