/* DOCX-Import fuer GeoWrite (FreeGEOS) - Scanner-Kern.
 * Portables C (auch auf dem Host testbar), keine GEOS-Abhaengigkeiten.
 * Lizenz: Apache 2.0 (wie FreeGEOS). */
#ifndef DOCXSCAN_H
#define DOCXSCAN_H


/* Leser: liefert naechstes Byte von word/document.xml oder -1 (Ende/Fehler).
 * ctx ist frei waehlbar (MiniZip-Deskriptor, Datei, Puffer ...). */


/* Ausrichtung */
#define DOCX_JUST_LEFT    0
#define DOCX_JUST_CENTER  1
#define DOCX_JUST_RIGHT   2
#define DOCX_JUST_FULL    3

typedef struct {
    int bold, italic, underline;
    int sizeHalfPoints;      /* 0 = Standard */
} DocxCharAttr;

typedef struct {
    int justification;       /* DOCX_JUST_* */
    int headingLevel;        /* 0 = normal, 1..6 */
    int listLevel;           /* -1 = keine Liste, sonst 0.. */
    int inTableCell;
} DocxParaAttr;


/* Scannt document.xml stromweise. Rueckgabe 0 = ok, sonst Fehlercode:
 * 1 = kein gueltiges XML/kein w:document, 2 = Lesefehler/Abbruch. */
/* Direkte Host-Funktionen statt Funktionszeigern:
 * Funktionszeiger-Aufrufe haengen in GOC (verifiziert 15.12.2026). */
int DocxHostReadByte(void);
void DocxHostParaBegin(const DocxParaAttr *para);
void DocxHostTextRun(const char *geosText, const DocxCharAttr *attr);
void DocxHostParaEnd(void);
int DocxScanDocument(void);

/* Ein Unicode-Codepoint -> GEOS-Byte (0 = weglassen). */
unsigned char DocxUnicodeToGeos(unsigned long cp);

#endif
