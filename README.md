# DOCX-Import für GeoWrite (FreeGEOS) – MVP

Impex-Text-Translator, der Microsoft-Word-Dokumente (`.docx`, Word 2007
und neuer) direkt in GeoWrite importiert: Datei > Importieren >
„Microsoft Word (DOCX)“. GeoWrite selbst muss nicht geändert werden;
die Library gehört nach `SYSTEM\IMPEX`.

## Umfang (MVP)

- Absätze mit Ausrichtung (links/zentriert/rechts/Blocksatz)
- Fett, kursiv, unterstrichen, Schriftgröße
- Überschriften (Formatvorlagen Heading1–6) grob als größere Fettschrift
- Listen als Einzug mit Aufzählungszeichen (ohne numbering.xml-Feintuning)
- Tabellen als Tab-getrennte Zeilen
- Umlaute, ß und westeuropäische Zeichen; Nicht-Darstellbares wird „?“
  oder sinnvoller Ersatz („ “ → ", – → -)
- Große Dokumente stromweise (document.xml wird nie komplett geladen)
- Dateierkennung über ZIP-Signatur + `word/document.xml`
  (ODT und andere ZIPs werden abgelehnt)
- Nur Import; Export meldet sauber „nicht unterstützt“

Nicht im MVP: Bilder, Formatvorlagen aus styles.xml, echte
Nummerierung, Fußnoten, Hyperlinks, Kopf-/Fußzeilen.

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
3. Ergebnis `docx.lib` nach `SYSTEM\IMPEX` der Zielinstallation kopieren.
   MiniZip/zlib müssen dort vorhanden sein (werden mit FreeGEOS
   ausgeliefert, GeoZip nutzt sie).
4. GeoWrite starten, Datei > Importieren, `.docx` wählen.

Vor dem ersten Build prüfen (siehe TESTBERICHT.md):
freie Token-ID in `docx.gp`, MiniZip-Signaturen in `imptproc.goc`
gegen die Header in `Library/Breadbox/MiniZip` abgleichen.

## Lizenz

Apache 2.0 (wie FreeGEOS). MiniZip/zlib stehen unter der zlib-Lizenz.

## Stand 15.12.2026

Library gebaut (`docx.lib` 5.874 Byte, SHA256
`e0d012b1711939ac122214d2419fc5f184f909544abc758f258d650c09e8be73`;
EC-Fassung `docxec.lib` 8.458 Byte) und in einer frisch gebauten
FreeGEOS-Zielumgebung per Basebox in GeoWrite getestet:
Überschrift, Fett/Kursiv/Unterstrichen, Umlaute/ß, Liste, Tabelle;
ODT wird sauber abgelehnt. Details: `BUILD.md`, `TESTBERICHT.md`,
Screenshots in `shots/`. Installation: `docx.lib` als
`SYSTEM\IMPEX\DOCX.GEO` ablegen (MiniZip/zlib müssen vorhanden
sein, in FreeGEOS Standard). Kein Upload erfolgt – Entscheidung
bei Johannes (eigenes Repo oder Upstream-PR an bluewaysw/pcgeos;
vorher Token-ID 16481 endgültig als frei bestätigen).
