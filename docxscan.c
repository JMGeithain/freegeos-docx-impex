/* DOCX-Import fuer GeoWrite (FreeGEOS) - Streaming-Scanner fuer
 * word/document.xml. Kein XML-Parser noetig: Tags werden einzeln
 * gelesen, unbekannte uebersprungen. Speicherbedarf konstant.
 * Lizenz: Apache 2.0. */
#include <string.h>
#include "docxscan.h"

/* Prototypen (GOC braucht sie vor Verwendung) */
typedef struct Scanner Scanner;
int nextByte(Scanner *s);
void ungetByte(Scanner *s, int c);
void flushText(Scanner *s);
void emitGeos(Scanner *s, unsigned char g);
void emitUtf8(Scanner *s, int first);
void emitEntity(Scanner *s);
int attrVal(const char *tag, char *out, int outSize);
int attrValInt(const char *tag, int dflt);
int boolVal(const char *tag);
void handleTag(Scanner *s, char *tag);

/* ---------- Zeichensatz: Unicode -> GEOS (CP437-nahe Tabelle,
 * Werte nach Vorlage charset.goc des RTF-Translators) ---------- */
unsigned char DocxUnicodeToGeos(unsigned long cp)
{
    /* Werte aus Ansi1252ToGeos des RTF-Translators (charset.goc) */
    static const struct { unsigned short cp; unsigned char geos; } tab[] = {
        {0x00A0,0xCA},{0x00A1,0xC1},{0x00A2,0xA2},{0x00A3,0xA3},
        {0x00A4,0xDB},{0x00A5,0xB4},{0x00A6,0x7C},{0x00A7,0xA4},
        {0x00A8,0xFD},{0x00A9,0xA9},{0x00AA,0xBB},{0x00AB,0xC7},
        {0x00AC,0xC2},{0x00AD,0x1F},{0x00AE,0xA8},{0x00AF,0xF8},
        {0x00B0,0xA1},{0x00B1,0xB1},{0x00B4,0xAB},{0x00B5,0xB5},
        {0x00B6,0xA6},{0x00B7,0xE1},{0x00B8,0xFC},{0x00BA,0xBC},
        {0x00BB,0xC8},{0x00BF,0xC0},{0x00C0,0xCB},{0x00C1,0xE7},
        {0x00C2,0xE5},{0x00C3,0xCC},{0x00C4,0x80},{0x00C5,0x81},
        {0x00C6,0xAE},{0x00C7,0x82},{0x00C8,0xE9},{0x00C9,0x83},
        {0x00CA,0xE6},{0x00CB,0xE8},{0x00CC,0xED},{0x00CD,0xEA},
        {0x00CE,0xEB},{0x00CF,0xEC},{0x00D1,0x84},{0x00D2,0xF1},
        {0x00D3,0xEE},{0x00D4,0xEF},{0x00D5,0xCD},{0x00D6,0x85},
        {0x00D7,0x78},{0x00D8,0xAF},{0x00D9,0xF4},{0x00DA,0xF2},
        {0x00DB,0xF3},{0x00DC,0x86},{0x00DD,0xDF},{0x00DF,0xA7},
        {0x00E0,0x88},{0x00E1,0x87},{0x00E2,0x89},{0x00E3,0x8B},
        {0x00E4,0x8A},{0x00E5,0x8C},{0x00E6,0xBE},{0x00E7,0x8D},
        {0x00E8,0x8F},{0x00E9,0x8E},{0x00EA,0x90},{0x00EB,0x91},
        {0x00EC,0x93},{0x00ED,0x92},{0x00EE,0x94},{0x00EF,0x95},
        {0x00F1,0x96},{0x00F2,0x98},{0x00F3,0x97},{0x00F4,0x99},
        {0x00F5,0x9B},{0x00F6,0x9A},{0x00F7,0xD6},{0x00F8,0xBF},
        {0x00F9,0x9D},{0x00FA,0x9C},{0x00FB,0x9E},{0x00FC,0x9F},
        {0x00FD,0xDE},{0x00FF,0xD8},{0x0152,0xCE},{0x0153,0xCF},
        {0x0178,0xD9},{0x0192,0xC4},{0x02C6,0xF6},{0x02DC,0xF7},
        {0x2013,0xD0},{0x2014,0xD1},{0x2018,0xD4},{0x2019,0xD5},
        {0x201A,0xE2},{0x201C,0xD2},{0x201D,0xD3},{0x201E,0xE3},
        {0x2020,0xA0},{0x2021,0xE0},{0x2022,0xA5},{0x2026,0xC9},
        {0x2030,0xE4},{0x2039,0xDC},{0x203A,0xDD},{0x2122,0xAA},
    };
    unsigned i;
    if (cp >= 0x20 && cp < 0x7F) return (unsigned char)cp;
    if (cp == '\t' || cp == '\n' || cp == '\r') return (unsigned char)cp;
    for (i = 0; i < sizeof(tab)/sizeof(tab[0]); i++)
        if (tab[i].cp == cp) return tab[i].geos;
    if (cp == 0) return 0;
    return '?';
}

/* ---------- Scanner ---------- */
struct Scanner {
    int pushback;            /* -2 = leer */
    DocxParaAttr para;
    DocxCharAttr run;
    int inPara, inRun, inText, inParaPr, inRunPr, sawDocument;
    int tableDepth, cellParaCount;
    char textBuf[256]; int textLen;
};

int nextByte(Scanner *s)
{
    if (s->pushback != -2) { int c = s->pushback; s->pushback = -2; return c; }
    return DocxHostReadByte();
}
void ungetByte(Scanner *s, int c) { s->pushback = c; }

void flushText(Scanner *s)
{
    if (s->textLen > 0) {
        s->textBuf[s->textLen] = 0;
        DocxHostTextRun(s->textBuf, &s->run);
        s->textLen = 0;
    }
}
void emitGeos(Scanner *s, unsigned char g)
{
    if (g == 0) return;
    if (s->textLen >= (int)sizeof(s->textBuf) - 2) flushText(s);
    s->textBuf[s->textLen++] = (char)g;
}

/* UTF-8-Sequenz ab erstem Byte dekodieren und ausgeben. */
void emitUtf8(Scanner *s, int first)
{
    unsigned long cp; int extra, i, c;
    if (first < 0x80) { emitGeos(s, DocxUnicodeToGeos(first)); return; }
    if ((first & 0xE0) == 0xC0) { cp = first & 0x1F; extra = 1; }
    else if ((first & 0xF0) == 0xE0) { cp = first & 0x0F; extra = 2; }
    else if ((first & 0xF8) == 0xF0) { cp = first & 0x07; extra = 3; }
    else { emitGeos(s, '?'); return; }
    for (i = 0; i < extra; i++) {
        c = nextByte(s);
        if (c < 0 || (c & 0xC0) != 0x80) { emitGeos(s, '?'); if (c >= 0) ungetByte(s, c); return; }
        cp = (cp << 6) | (c & 0x3F);
    }
    emitGeos(s, DocxUnicodeToGeos(cp));
}

/* Entity nach '&' aufloesen (bis ';'), ausgeben. */
void emitEntity(Scanner *s)
{
    char name[16]; int n = 0, c;
    while ((c = nextByte(s)) >= 0 && c != ';' && n < 15) name[n++] = (char)c;
    name[n] = 0;
    if (!strcmp(name, "amp")) emitGeos(s, '&');
    else if (!strcmp(name, "lt")) emitGeos(s, '<');
    else if (!strcmp(name, "gt")) emitGeos(s, '>');
    else if (!strcmp(name, "quot")) emitGeos(s, '"');
    else if (!strcmp(name, "apos")) emitGeos(s, '\'');
    else if (name[0] == '#') {
        unsigned long cp = 0; const char *p = name + 1; int hex = (*p == 'x' || *p == 'X');
        if (hex) p++;
        for (; *p; p++) {
            cp = cp * (hex ? 16 : 10) +
                 (*p >= '0' && *p <= '9' ? *p - '0' :
                  *p >= 'a' && *p <= 'f' ? *p - 'a' + 10 :
                  *p >= 'A' && *p <= 'F' ? *p - 'A' + 10 : 0);
        }
        emitGeos(s, DocxUnicodeToGeos(cp));
    } else emitGeos(s, '?');
}

/* Attributwert w:val="..." aus Tag-Inhalt holen. */
int attrVal(const char *tag, char *out, int outSize)
{
    const char *p = strstr(tag, "w:val=\"");
    int n = 0;
    if (!p) p = strstr(tag, "val=\"");
    if (!p) return 0;
    p = strchr(p, '"') + 1;
    while (*p && *p != '"' && n < outSize - 1) out[n++] = *p++;
    out[n] = 0;
    return 1;
}
int attrValInt(const char *tag, int dflt)
{
    char buf[16]; int v = 0, i, any = 0;
    if (!attrVal(tag, buf, sizeof(buf))) return dflt;
    for (i = 0; buf[i]; i++)
        if (buf[i] >= '0' && buf[i] <= '9') { v = v * 10 + buf[i] - '0'; any = 1; }
    return any ? v : dflt;
}
int boolVal(const char *tag)  /* w:b / w:b w:val="false" */
{
    char buf[16];
    if (!attrVal(tag, buf, sizeof(buf))) return 1;
    return strcmp(buf, "false") && strcmp(buf, "0") && strcmp(buf, "off");
}

void handleTag(Scanner *s, char *tag)
{
    /* tag ohne < > ; fuehrendes '/' = End-Tag, '/' am Ende = leer */
    int endTag = (tag[0] == '/');
    char *name = tag + (endTag ? 1 : 0);
    char nameBuf[32]; int ni = 0;
    char val[64];
    while (name[ni] && name[ni] != ' ' && name[ni] != '/' && ni < 31) {
        nameBuf[ni] = name[ni]; ni++;
    }
    nameBuf[ni] = 0; name = nameBuf;
    /* Namensraum-Praefix abschneiden (w:p -> p) */
    { char *colon = strchr(name, ':'); if (colon) name = colon + 1; }
    if (!endTag && !strcmp(name, "document")) s->sawDocument = 1;
    else if (!strcmp(name, "tbl")) { if (!endTag) s->tableDepth++; else if (s->tableDepth) s->tableDepth--; }
    else if (!endTag && !strcmp(name, "tc")) s->cellParaCount = 0;
    else if (!endTag && !strcmp(name, "p")) {
        memset(&s->para, 0, sizeof(s->para));
        s->para.listLevel = -1;
        s->para.inTableCell = s->tableDepth > 0;
        s->inPara = 1;
        /* paraBegin erst nach pPr (beim ersten Run/Text) - hier nur merken;
           vereinfacht: sofort melden, Attribute folgen im pPr direkt danach,
           die Senke puffert den Absatz (Translator tut das). */
        DocxHostParaBegin(&s->para);
    }
    else if (endTag && !strcmp(name, "p")) {
        flushText(s);
        if (s->inPara) DocxHostParaEnd();
        s->inPara = 0;
    }
    else if (!strcmp(name, "pPr")) s->inParaPr = !endTag;
    else if (!strcmp(name, "rPr")) s->inRunPr = !endTag;
    else if (!endTag && !strcmp(name, "r")) {
        memset(&s->run, 0, sizeof(s->run)); s->inRun = 1;
    }
    else if (endTag && !strcmp(name, "r")) { flushText(s); s->inRun = 0; }
    else if (!strcmp(name, "t")) { if (!endTag) s->inText = 1; else { flushText(s); s->inText = 0; } }
    /* tab/br nur im Lauftext: <w:tabs><w:tab .../></w:tabs> in den
       Absatz-Eigenschaften (pPr) definiert nur Tabstopps und darf
       keine Tab-Zeichen erzeugen (echte Word-/LibreOffice-Dateien
       schreiben das bei Listen so). */
    else if (!endTag && !s->inParaPr && !strcmp(name, "tab")) emitGeos(s, '\t');
    else if (!endTag && !s->inParaPr && (!strcmp(name, "br") || !strcmp(name, "cr"))) emitGeos(s, '\n');
    else if (s->inParaPr && !endTag && !strcmp(name, "jc")) {
        if (attrVal(tag, val, sizeof(val))) {
            if (!strcmp(val, "center")) s->para.justification = DOCX_JUST_CENTER;
            else if (!strcmp(val, "right") || !strcmp(val, "end")) s->para.justification = DOCX_JUST_RIGHT;
            else if (!strcmp(val, "both")) s->para.justification = DOCX_JUST_FULL;
        }
        /* Aktualisierte Absatz-Attribute erneut melden (Senke ersetzt). */
        DocxHostParaBegin(&s->para);
    }
    else if (s->inParaPr && !endTag && !strcmp(name, "pStyle")) {
        if (attrVal(tag, val, sizeof(val)) &&
            (!strncmp(val, "Heading", 7) || !strncmp(val, "heading", 7) ||
             !strncmp(val, "berschrift", 10))) {
            char last = val[strlen(val) - 1];
            s->para.headingLevel = (last >= '1' && last <= '6') ? last - '0' : 1;
            DocxHostParaBegin(&s->para);
        }
    }
    else if (s->inParaPr && !endTag && !strcmp(name, "ilvl")) {
        s->para.listLevel = attrValInt(tag, 0);
        DocxHostParaBegin(&s->para);
    }
    else if (s->inRunPr && !endTag && !strcmp(name, "b")) s->run.bold = boolVal(tag);
    else if (s->inRunPr && !endTag && !strcmp(name, "i")) s->run.italic = boolVal(tag);
    else if (s->inRunPr && !endTag && !strcmp(name, "u")) {
        s->run.underline = attrVal(tag, val, sizeof(val)) ? strcmp(val, "none") != 0 : 1;
    }
    else if (s->inRunPr && !endTag && !strcmp(name, "sz"))
        s->run.sizeHalfPoints = attrValInt(tag, 0);
    /* alles andere: ignorieren */
}

int DocxScanDocument(void)
{
    static Scanner s; int c; /* static: GEOS-Stack ist klein */
    memset(&s, 0, sizeof(s));
    s.pushback = -2;
    s.para.listLevel = -1;

    while ((c = nextByte(&s)) >= 0) {
        if (c == '<') {
            static char tag[512]; int n = 0; int quote = 0;
            /* Kommentar/CDATA/PI grob ueberspringen */
            while ((c = nextByte(&s)) >= 0) {
                if (c == '"') quote = !quote;
                if (c == '>' && !quote) break;
                if (n < (int)sizeof(tag) - 1) tag[n++] = (char)c;
            }
            if (c < 0) return s.sawDocument ? 0 : 1;
            tag[n] = 0;
            if (tag[0] == '?' || tag[0] == '!') continue;
            /* leeres Element <w:br/> wie Start-Tag behandeln */
            if (n > 0 && tag[n - 1] == '/') tag[n - 1] = 0;
            flushText(&s);
            handleTag(&s, tag);
        } else if (s.inText) {
            if (c == '&') emitEntity(&s);
            else emitUtf8(&s, c);
        }
        /* Text ausserhalb w:t ignorieren */
    }
    flushText(&s);
    return s.sawDocument ? 0 : 1;
}
