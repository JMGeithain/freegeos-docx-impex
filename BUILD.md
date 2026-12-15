# Build-Anleitung DOCX-Impex-Translator

Stand: 15.12.2026 – Library gebaut und in GeoWrite getestet.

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

Ergebnis 15.12.2026 (Neubau mit pPr-Korrektur), EXIT=0:
`docx.geo` 5.954 Byte (hier als `docx.lib`),
SHA256 `f122fb06dc980b39cee5cb55839388a2d97a9959deec9277d5360c44d764dbbf`;
`docxec.geo` 8.554 Byte (`docxec.lib`),
SHA256 `0a3658091b634bde71c76536cbb7e9845ec2e9b898e6e086c320a87d91f571f8`.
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
