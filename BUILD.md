# Build-Anleitung DOCX-Impex-Translator

Stand: 15.12.2026 – Bilder/Tabellen/Listen gebaut und in GeoWrite getestet.

## Werkzeugkette (hier verifiziert)

- FreeGEOS-Checkout (shallow, bluewaysw/pcgeos):
  `~/workspace/freegeos-build/pcgeos`
- OpenWatcom-Snapshot 2020-12-01:
  `~/workspace/freegeos-build/watcom` – nur `binl64` läuft hier;
  die 32-Bit-Werkzeuge (`binl`) scheitern mit „Bad system call“
  (Seccomp) und laufen über `qemu-i386`-Wrapper in `pcgeos/bin`
  (echte Binaries als `*.elf`, bei pmake `pmake.elf.elf`).
- Umgebung:
  `WATCOM=~/workspace/freegeos-build/watcom`,
  `ROOT_DIR=~/workspace/freegeos-build/pcgeos`,
  `LOCAL_ROOT=$ROOT_DIR/Local`,
  `PATH=$WATCOM/binl64:$ROOT_DIR/bin:$PATH`
- pmake mit `wmake install` in `Tools/pmake/pmake` gebaut;
  Builds immer mit `MAKE=$ROOT_DIR/bin/pmake` aufrufen
  (pmake ruft Unter-pmakes über den eigenen Pfad).
- SDK-Werkzeuge: `cd $ROOT_DIR/Installed/Tools && pmake MAKE=$ROOT_DIR/bin/pmake install`
- Abhängigkeiten in mehreren Runden bauen
  (`pmake MAKE=... full lib` je Library) und erzeugte `*.ldf`
  zusätzlich nach `Installed/Include/` kopieren (Linker-Suchpfad
  vs. `INCLUDE\LDF`, Groß-/Kleinschreibung unter Linux).
  Gebaut u. a. Kernel, UI, Text, Impex, AnsiC, zlib, MiniZip.
- Gesamt-Build `cd $ROOT_DIR/Installed && pmake MAKE=...` lief
  mit EXIT=0 durch (inkl. GeoWrite `write.geo`).

## Translator einhängen und bauen

Quellen nach `Library/Breadbox/Impex/DOCX/` kopieren
(`docx.gp`, `docx.rev`, `manager.asm`, `imptproc.goc`,
`exptproc.goc`, `docxscan.c`, `docxscan.h`, `local.mk`) und
`Installed/Library/Breadbox/Impex/DOCX/Makefile` nach RTF-Vorlage
anlegen (`GEODE=docx`, `OBJS=manager.obj imptproc.obj exptproc.obj`;
`docxscan.c` wird von `imptproc.goc` direkt eingebunden, s. u.).

```bash
cd $ROOT_DIR/Installed/Library/Breadbox/Impex/DOCX
pmake MAKE=$ROOT_DIR/bin/pmake full lib
```

Ergebnis 15.12.2026 (Bilder/Tabellen/Listen), EXIT=0:
`docx.geo` 15.526 Byte (hier als `docx.lib`),
SHA256 `e8f852656866ced5c5ea2b9d51c8b21f6336371faf5a42de3cc19359354941e3`;
`docxec.geo` 22.918 Byte (`docxec.lib`),
SHA256 `53cb9ad08ee4776c86b6c8ce3cab786324ce35b9a7dd784da6e79eac66cf7dc8`.
Parallelbetrieb: pmake mit `flock /tmp/freegeos-build.lock -c '...'`
serialisieren. Warnung `imptproc_TEXT is very large` (unkritisch).
Hinweis: `qemu-i386` liegt nach Neustarts ggf. nicht mehr im
System; statische Fassung unter
`~/workspace/freegeos-build/wrappers/qemu-i386` in den PATH
nehmen. Umgebungsvariablen nacheinander setzen (gleichzeitiges
`export A=.. PATH=$A/..` expandiert mit alten Werten).
Einzige Warnung: `manager.asm` Zeile 120 `infoTable defined but
never used` (wie RTF-Vorlage, unkritisch).

## Zielumgebung und Test

```bash
printf 'nt\nn\nn\ny\nn\n%s\n' "$LOCAL_ROOT/gbuild" | \
  perl $ROOT_DIR/Tools/build/product/bbxensem/Scripts/buildbbx.pl
```

NC-Ziel unter `Local/gbuild/localpc/ENSEMBLE`; `docx.geo` als
`SYSTEM\IMPEX\DOCX.GEO` ablegen (MiniZip/zlib sind in `SYSTEM`
vorhanden), Testdateien nach `DOCUMENT`, per Basebox starten
(`GO.BAT`), GeoWrite > Import.

## Wichtige Erkenntnisse aus dem Bau

- `docx.rev` ist Pflicht: ohne sie glue mit Protokoll 0.0,
  Impex lädt die Library nicht (Fehler IM-02). Jetzt
  `R 6.0.0.0` / `P 4.0` wie RTF.
- MiniZip-API ist MemHandle-basiert (`CInclude/unzip.h`):
  `UnzInitUnzDesc/UnzLocateFile/UnzOpenCurrentFile/
  UnzReadCurrentFile/UnzCloseCurrentFile/UnzDestroyUnzDesc`.
- Ausrichtung steht in `VTPA_attributes`
  (`J_* << VTPAA_JUSTIFICATION_OFFSET`), kein eigenes Feld.
- Attribut-Defaults über die Makros
  `PARA_ATTR_STYLE_JUST_LEFT_RIGHT_PARA` / `CHAR_ATTR_FONT_SIZE`
  (statisch + Kopie), nicht von Hand aus Nullen.
- GeoWrite erwartet ein Seitenlayout im Transfer
  (`TTBH_pageSetup`, wie RTF `AddPageLayout`), sonst
  Systemfehler KR-09 nach dem Import.
- Funktionszeiger-Callbacks aus dem Scanner heraus hängen in GOC
  (verifiziert per Debug-Log): Scanner ruft jetzt direkt
  `DocxHostReadByte/DocxHostParaBegin/DocxHostTextRun/
  DocxHostParaEnd` auf; `docxscan.c` wird in `imptproc.goc`
  eingebunden, interne Funktionen brauchen Prototypen und dürfen
  nicht `static` sein. Große Puffer statisch (kleiner GEOS-Stack).
- GEOS-Zeichensatz ist nicht CP437: Tabelle aus
  `Ansi1252ToGeos` des RTF-Translators (`charset.goc`),
  z. B. Ü=0x86, ß=0xA7, ä=0x8A, ö=0x9A, ü=0x9F.
- Token-ID 16481 (`TLTX`) tauchte in den gescannten `.gp`-Dateien
  unter `Library`/`Appl` nicht auf; vor Upstream endgültig klären.

## Bilder/Tabellen/Listen (15.12.2026)

- `docx.gp` zusätzlich: `library extgraph/color/pnglib/ijgjpeg`
  und festes Segment `ASM_FIXED`. Zielinstallation braucht in
  `SYSTEM`: MINIZIP, PNGLIB, IJGJPEG, EXTGRAPH, COLOR (in der
  gebauten ENSEMBLE-Kopie alle vorhanden).
- Zwei-Pass-Import: `word/_rels/document.xml.rels`, optional
  `word/numbering.xml`, Vorscan `document.xml` nur Bildereignisse
  (max. 32), Bilder per MiniZip in Temp-Datei extrahieren und
  dekodieren (PNG: `pngImportConvertFile`, Alpha-Schwelle 128
  auf Weiß; JPEG: ijgjpeg wie JPEG-Translator, große Bilder
  1/2–1/8 verkleinert dekodiert), dann Hauptlauf.
- JPEG-Fehlerbehandlung: `set_error_handler` liegt nicht in
  ijgjpeg, sondern im JPEG-Translator (`Main/mainManager.asm`);
  hier in `manager.asm` (Segment `ASM_FIXED`) übernommen,
  `FloatInit/FloatExit` um `ImportProcedure`. Ohne das führt ein
  defektes JPEG zu `FatalError(-1)`.
- Grafik-Einbettung: Clipboard-Objekt mit `VTSF_GRAPHICS`,
  GString (`GrCreateGString GST_VMEM`) mit optionaler Skalierung
  und `GrDrawHugeBitmap`, `MSG_VIS_TEXT_REPLACE_WITH_GRAPHIC`
  (leerer Bereich = Einfügen, Grafik zählt 1 Zeichen).
  Bitmap-Maße über `GrGetHugeBitmapSize` holen – nicht
  `HugeArrayLockDir` als `CBitmap*` lesen (davor liegt der
  HugeArray-/EditableBitmap-Kopf, gibt Müllwerte).
- **Wichtigste Falle:** `TextFinishWithClipboardObject`
  referenziert die Objektblöcke nur direkt im Transfer-Header.
  Die GString-Ketten der Grafiken stehen nicht im Header-Baum,
  werden beim Kopieren des Transfers ins GeoWrite-Dokument
  (`VMCopyVMChain`) nicht mitkopiert und von
  `TT_RelocateGraphics` mit der leeren Fix-up-Tabelle hinter dem
  Header auf 0 gesetzt → reservierte, aber leere Bildflächen.
  `MSG_VIS_TEXT_CREATE_TRANSFER_FORMAT` verlinkt die Ketten in
  `CopyTransferElement` (taRunTrans.asm) in den Header-Baum;
  `LinkGraphicsIntoTransfer` in `imptproc.goc` macht dasselbe
  nachträglich: je Grafik-Element (Array-Reihenfolge, freie
  überspringen) `VMCT_count` erhöhen, Kette an
  `VMCT_offset+(count-1)*4` schreiben, Header ggf. per
  `MemReAlloc` vergrößern.
- Tabellen: Tabstopps in `VisTextMaxParaAttr`
  (`VTPA_numberOfTabs` + `Tab`-Array dahinter, `T_position` in
  Punkt×8, `T_attr=0` linksbündig, `T_grayScreen=SDM_100`,
  `T_anchor='.'`); Breiten aus `tblGrid/gridCol` (Twips/20),
  Fallback `tcW dxa`, auf 468 pt Textbreite skaliert.

## Nachtrag 15.12.2026: JPEG-Alt-Fehler behoben

`_set_error_handler` (`manager.asm`) meldet bei fehlgeschlagener
`MemAlloc`-Anforderung jetzt Rückgabe 1 mit Null-Handle
(Fehlerausgang `returnErr`) statt Erfolg 0; `DecodeJpeg`
überspringt das JPEG-Bild dann. Neu gebaut, EXIT=0:
`docx.geo` 15.526 Byte (`docx.lib`), SHA256
`e8f852656866ced5c5ea2b9d51c8b21f6336371faf5a42de3cc19359354941e3`;
`docxec.geo` 22.918 Byte (`docxec.lib`), SHA256
`53cb9ad08ee4776c86b6c8ce3cab786324ce35b9a7dd784da6e79eac66cf7dc8`.
GeoWrite-Test mit `TEST11.DOC` bestanden (Screenshots
`shots/82`–`83`), Host-Tests 36/36.

## Nachtrag 25.12.2026: DOC-Leser

Neues Modul `olddoc.goc` (bindet `docold.c` ein). Im Makefile
ergänzen: `SRCS` um `olddoc.goc`, `OBJS` um `olddoc.obj`; außerdem
`docold.c`, `docold.h` und `olddoc.goc` mit in den Baum kopieren.
Host-Test: `gcc -o tests/hosttest tests/hosttest.c docxscan.c docold.c -lz`

## Nachtrag 30.12.2026: Export

- Zusätzlich in den Baum kopieren: `gwexp.c`, `gwexp.h`, `gwutil.c`,
  `gwdocx.c`. `exptproc.goc` bindet sie ein. `mkmf` nimmt alle `*.c` ins
  Makefile auf; dort nur `*.goc` und `manager.asm` stehen lassen,
  sonst meldet glue doppelte Symbole.
- glue findet `static`-Funktionen nicht, darum das Makro `GWFN`.
- Lange feste Texte liegen über `GWCONST` im Code-Segment, damit
  dgroup klein bleibt.
- Die 32-Bit-Werkzeuge von OpenWatcom laufen auf einem normalen
  x86-64-Linux direkt, ohne `qemu-i386`.
