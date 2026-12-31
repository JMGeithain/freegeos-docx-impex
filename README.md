# DOCX-Import für GeoWrite (FreeGEOS) – MVP

Impex-Text-Translator, der Microsoft-Word-Dokumente (`.docx`, Word 2007
und neuer) direkt in GeoWrite importiert: Datei > Importieren >
„Microsoft Word (DOCX)“. GeoWrite selbst muss nicht geändert werden;
die Library gehört nach `SYSTEM\IMPEX`.

**Altes Word-Format:** Echte `.doc`-Dateien aus Word 97 bis 2003
werden ebenfalls gelesen („Microsoft Word (DOC)“). Word 6, Word 95
und Dateien mit Kennwort werden abgelehnt.

**DOS-Hinweis:** Unter DOS (8.3-Dateinamen) hat auch eine DOCX-Datei
nur die Endung `.DOC`. Der Import erkennt am Inhalt, welches der
beiden Formate vorliegt; die Endung ist gleichgültig.

**Neben `WINWORD8.GEO`:** Der mitgelieferte „Word 8 Translator“ von
FreeGEOS meldet sich auch für alte `.doc`-Dateien, bricht aber mit
„TR-04“ ab. Kommt bei der automatischen Erkennung dieser Fehler,
von Hand das Format „Microsoft Word (DOC)“ wählen.

## Umfang (MVP)

- Absätze mit Ausrichtung (links/zentriert/rechts/Blocksatz)
- Fett, kursiv, unterstrichen, Schriftgröße
- Schriftfarbe am Text (`w:color`), aus Zeichen- und Absatzvorlagen
  (`styles.xml` mit Grundlagen, Standardvorlage und `docDefaults`); auch
  Listenzeichen und Tabellenzellen. Echtfarben (RGB), weniger
  Farben rechnet der Treiber selbst um. Fast weißer Text wird
  schwarz, weil sein dunkler Hintergrund nicht mitkommt.
- Überschriften (Formatvorlagen Heading1–6) grob als größere Fettschrift
- Listen mit `numbering.xml`: Aufzählung (Ebenen-Zeichen) und
  Nummerierung (dezimal, Buchstaben, römisch, Startwerte,
  Neustart tieferer Ebenen); ohne numbering.xml Aufzählung
- Tabellen spaltig: Zeile = Absatz, Zellen per Tab getrennt,
  Tabstopps aus `tblGrid`/`tcW` auf Textbreite skaliert,
  Kopfzeile fett, Zellenformatierung bleibt erhalten
- Bilder (PNG/JPEG) inline an ihrer Textstelle, Größe aus
  `wp:extent`, auf Seitenbreite begrenzt (max. 32 Bilder)
- Umlaute, ß und westeuropäische Zeichen; Nicht-Darstellbares wird „?“
  oder sinnvoller Ersatz („ “ → ", – → -)
- Große Dokumente stromweise (document.xml wird nie komplett geladen)
- Dateierkennung über ZIP-Signatur + `word/document.xml`
  (ODT und andere ZIPs werden abgelehnt)
- Export: siehe „Stand 30.12.2026“

Nicht enthalten: Formatvorlagen aus styles.xml (außer der
Schriftfarbe), Hintergrund- und Markierungsfarben, Fußnoten,
Hyperlinks, Kopf-/Fußzeilen. Verankerte/floatende Bilder werden
inline eingefügt; EMF/WMF/GIF/BMP/TIFF und externe Bilder werden
übersprungen; verschachtelte Tabellen werden als Text in die
Zelle gefaltet, mehrere Zellabsätze mit Leerzeichen verbunden.

## Aufbau

| Datei | Zweck |
|---|---|
| `docx.gp` | Library-Definition (Token TLTX, Exporte) |
| `manager.asm` | INIT/InfoResource „Microsoft Word (DOCX)“ / „*.docx“, nur Import |
| `imptproc.goc` | GetFormat + ImportProcedure, MiniZip-Anbindung, Textobjekt-Senke |
| `exptproc.goc` | Export, siehe „Stand 30.12.2026“ |
| `docxscan.c/.h` | Portabler Streaming-Scanner für document.xml + Zeichensatz |
| `docold.c/.h`, `olddoc.goc` | Leser für das alte DOC-Format (portabel) und sein eigenes Code-Segment |
| `local.mk` | Build-Einbindung wie beim RTF-Translator |
| `tests/` | Host-Tests mit echten .docx-Dateien |

Vorlage ist der RTF-Translator (`Library/Breadbox/Impex/RTF`);
ZIP-Lesen über die vorhandene MiniZip/zlib
(`Library/Breadbox/MiniZip`, `Library/Breadbox/zlib`).

## Bauen und Installieren

1. Ordner in den FreeGEOS-Baum kopieren:
   `Library/Breadbox/Impex/DOCX/`
2. Mit den FreeGEOS-Werkzeugen bauen (GOC/Glue/pmake), wie die
   Nachbar-Translatoren (RTF, PNG, JPEG).
3. Ergebnis `docx.lib` als `SYSTEM\IMPEX\DOCX.GEO` in die
   Zielinstallation kopieren. Voraussetzungen in `SYSTEM`:
   `MINIZIP.GEO` (zlib), `PNGLIB.GEO`, `IJGJPEG.GEO`,
   `EXTGRAPH.GEO`, `COLOR.GEO` – in der hier gebauten
   FreeGEOS-Zielumgebung alle vorhanden; bei älteren/minimalen
   Installationen ggf. nachrüsten, sonst lädt der Translator nicht.
4. GeoWrite starten, Datei > Importieren, `.docx` wählen.

Vor dem ersten Build prüfen (siehe TESTBERICHT.md):
freie Token-ID in `docx.gp`, MiniZip-Signaturen in `imptproc.goc`
gegen die Header in `Library/Breadbox/MiniZip` abgleichen.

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

## Lizenz

Apache 2.0 (wie FreeGEOS). MiniZip/zlib stehen unter der zlib-Lizenz.

## Stand 15.12.2026 (Bilder/Tabellen/Listen)

Library mit Bildern, spaltigen Tabellen und numbering.xml-Listen
neu gebaut (`docx.lib` 15.526 Byte, SHA256
`e8f852656866ced5c5ea2b9d51c8b21f6336371faf5a42de3cc19359354941e3`;
EC-Fassung `docxec.lib` 22.918 Byte, SHA256
`53cb9ad08ee4776c86b6c8ce3cab786324ce35b9a7dd784da6e79eac66cf7dc8`)
und per Basebox in GeoWrite getestet (eigene ENSEMBLE-Kopie):
echtes, von LibreOffice neu geschriebenes DOCX
(`tests/t11-lo.docx`) mit PNG- und JPEG-Bild (beide sichtbar,
richtige Größe), 3×4-Tabelle spaltig mit fetter Kopfzeile,
Aufzählungs- und nummerierter Liste, Umlauten – auch als
`.DOC` (DOS-Endung). Host-Tests 36/36. Details: `BUILD.md`,
`TESTBERICHT.md`, Screenshots `shots/78`–`83`. Nachtrag
15.12.2026: JPEG-Alt-Fehler behoben – schlägt die Speicher-
anforderung für den ijgjpeg-Fehlerkontext fehl, meldet
`_set_error_handler` jetzt ehrlich Fehlschlag (Rückgabe 1,
Null-Handle) und das JPEG-Bild wird übersprungen, statt mit
leerem Fehlerkontext weiterzulaufen (wie im ODT-Import).
Token: `TLTX`/16506 (Hersteller-ID), gemeinsam mit dem ODT-Translator.

Alle Quelldateien sind ausführlich auf Deutsch kommentiert: Jede
größere Datei beginnt mit einer Leseanleitung, und die einzelnen
Programmierschritte sind verständlich erklärt.

## Stand 30.12.2026: Export

GeoWrite: Datei > Anderes > Dokument exportieren, Format „Microsoft Word (DOCX)“.

**Dateiname:** Unter DOS sind nur drei Zeichen Endung erlaubt, Impex
lehnt `.DOCX` ab. Die Datei heißt deshalb `NAME.DOC`, ihr Inhalt ist
DOCX. Am PC am besten in `.docx` umbenennen.

Übernommen werden Text, Schrift (URW/Nimbus Roman, Sans, Mono und
Symbol unter dem PC-Namen, z. B. Times New Roman), Größe, Schnitte,
Farbe, Laufweite, Zeichenbreite, Ausrichtung, Einzüge, Abstände, Zeilenhöhe,
Tabstopps, Rahmen, Hintergrund, Spalten- und Seitenumbrüche,
Seitenformat, Felder (Seitenzahl, Datum) und Bilder im Text als PNG.

Datumsfelder werden mit ihrem Text und in den Dateieigenschaften
geschrieben. Das echte Erstellungs- und Änderungsdatum kennt nur ein
erweitertes GeoWrite; mit einem älteren steht dort der Tag des Exports.

Kopf- und Fußzeile kommen mit, wenn GeoWrite sie übergibt. Das kann nur
ein erweitertes GeoWrite (Feld `TTBH_headerFooter`); mit einem älteren
fehlen sie, sonst ändert sich nichts. Bei mehreren Abschnitten gelten
Kopf- und Fußzeile des Abschnitts mit dem meisten Text; ein Deckblatt
davor bleibt frei.

Nicht übernommen werden frei platzierte Grafik und Textrahmen:
GeoWrite übergibt sie beim Export nicht.
Das PC-Programm [gw2doc](https://github.com/JMGeithain/gw2doc) liest das
Dokument selbst und übernimmt sie.
Außerdem fehlen Namen der Formatvorlagen, Hyperlinks und abweichende
Seitenformate späterer Abschnitte.

| Datei | Zweck |
|---|---|
| `exptproc.goc` | Impex-Anbindung: liest das Transfer Item, schreibt ZIP und PNG |
| `gwexp.c/.h` | portabler Kern: läuft durch den Text |
| `gwdocx.c` | schreibt DOCX |
| `gwutil.c` | Schriftnamen, Farbraster, Zeichensatz |

Der Kern ist derselbe wie im PC-Programm `gw2doc`; die Teile unter
`GW_SHAPES` gelten nur dort.

`docx.lib` 52348 Byte, SHA256
`47f1301e52cfbc6d6e64c1d0881b9c13be0f3d9674b8130c7f6ecb6b859606b2`;
`docxec.lib` 75132 Byte, SHA256
`63bb1d1b4dc5e951847fc7e1373eff0f2f1becacf8c878eca7afa345bc0de87f`.

Geprüft in GeoWrite (FreeGEOS CI-latest vom 30.12.2026, DOSBox):
Import von `t11-lo.docx`, Export als DOCX und ODT, Ansicht in
LibreOffice; Vorlage „Report – Formal“ exportiert und mit `gw2doc`
verglichen (DOCX: Text und Formate gleich); DOCX wieder eingelesen. Die
EC-Fassung ist gebaut, aber nicht getestet. In Microsoft Word selbst
wurde nicht geprüft.
