# DOCX-Import für GeoWrite (FreeGEOS) – MVP

Impex-Text-Translator, der Microsoft-Word-Dokumente (`.docx`, Word 2007
und neuer) direkt in GeoWrite importiert: Datei > Importieren >
„Microsoft Word (DOCX)“. GeoWrite selbst muss nicht geändert werden;
die Library gehört nach `SYSTEM\IMPEX`.

**DOS-Hinweis:** Unter DOS (8.3-Dateinamen) hat eine DOCX-Datei
nur die Endung `.DOC`. Einfach als `NAME.DOC` kopieren und in
GeoWrite das Format „Microsoft Word (DOCX als .DOC)“ wählen;
der Import erkennt die Datei am Inhalt (ZIP mit
`word/document.xml`). Echte alte `.doc`-Dateien (Word 97 und
älter) gehören weiter zum Word-Translator und werden hier
sauber abgelehnt.

## Umfang (MVP)

- Absätze mit Ausrichtung (links/zentriert/rechts/Blocksatz)
- Fett, kursiv, unterstrichen, Schriftgröße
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
- Nur Import; Export meldet sauber „nicht unterstützt“

Nicht enthalten: Formatvorlagen aus styles.xml, Fußnoten,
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
| `exptproc.goc` | Export-Stub (Fehler „nicht unterstützt“) |
| `docxscan.c/.h` | Portabler Streaming-Scanner für document.xml + Zeichensatz |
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
Kein Upload;
vor Upstream-PR an bluewaysw/pcgeos Token-ID 16481 endgültig
als frei bestätigen.

Alle Quelldateien sind ausführlich auf Deutsch kommentiert: Jede
größere Datei beginnt mit einer Leseanleitung, und die einzelnen
Programmierschritte sind verständlich erklärt.
