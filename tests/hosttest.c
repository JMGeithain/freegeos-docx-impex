/* Host-Test: liest .docx (ZIP via zlib, Rolle von MiniZip auf GEOS),
 * prueft Dateierkennung und faehrt den Scanner-Kern wie imptproc.goc:
 * rels -> numbering -> Bild-Vorscan -> Hauptlauf.
 * Ausgabe strukturiert fuer tests/run_tests.py. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <zlib.h>
#include "../docxscan.h"
#include "../docold.h"

static unsigned char *fileData; static long fileLen;

/* Dateizugriff und Speicher fuer docold.c (altes DOC-Format) */
int DocHostRead(unsigned long pos, void *buf, int n)
{
    if (n <= 0 || pos >= (unsigned long)fileLen) return 0;
    if (n > fileLen - (long)pos) n = (int)(fileLen - (long)pos);
    memcpy(buf, fileData + pos, n);
    return n;
}
static void *docBlock;
void *DocHostAlloc(unsigned size)
{
    if (getenv("DOCOLD_NOMEM")) return 0;
    return docBlock = malloc(size);
}
void DocHostFree(void) { free(docBlock); docBlock = 0; }

/* Altes DOC-Format wie in imptproc.goc: oeffnen, Bild-Vorscan,
 * Bilddaten pruefen, Hauptlauf */
static int runOld(void)
{
    static unsigned char b[1024]; int rc, i, n;
    rc = DocOldOpen(1); DocOldClose();
    printf("PROBE=%d\n", rc);
    rc = DocOldOpen(0);
    if (rc) { printf("ERROR doc %d\n", rc); DocOldClose(); return 1; }
    printf("PRESCAN\n"); DocOldScan(1);
    for (i = 0; DocOldImageKind(i); i++) {
        unsigned long len = 0, sum = 0; int k, head = 0;
        while ((n = DocOldImageRead(i, len, b, sizeof(b))) > 0) {
            if (!len) head = b[0] << 8 | b[1];
            for (k = 0; k < n; k++) sum += b[k];
            len += n;
        }
        printf("PIC %d kind=%d len=%lu head=%04X\n", i, DocOldImageKind(i), len, head);
    }
    printf("MAIN\n"); DocOldScan(0);
    DocOldClose();
    printf("RC=0\n");
    return 0;
}

/* ZIP: End-of-Central-Directory suchen, Eintrag finden. */
static int findEntry(const char *name, long *off, long *compSize, int *method)
{
    long i; int nl = strlen(name);
    for (i = fileLen - 22; i >= 0; i--) {
        if (!memcmp(fileData + i, "PK\x05\x06", 4)) {
            long cd = fileData[i+16] | fileData[i+17]<<8 |
                      (long)fileData[i+18]<<16 | (long)fileData[i+19]<<24;
            long p = cd;
            while (p + 46 <= fileLen && !memcmp(fileData + p, "PK\x01\x02", 4)) {
                int fnl = fileData[p+28] | fileData[p+29]<<8;
                int efl = fileData[p+30] | fileData[p+31]<<8;
                int cml = fileData[p+32] | fileData[p+33]<<8;
                if (fnl == nl && !memcmp(fileData + p + 46, name, nl)) {
                    *method = fileData[p+10] | fileData[p+11]<<8;
                    *compSize = fileData[p+20] | fileData[p+21]<<8 |
                                (long)fileData[p+22]<<16 | (long)fileData[p+23]<<24;
                    *off = fileData[p+42] | fileData[p+43]<<8 |
                           (long)fileData[p+44]<<16 | (long)fileData[p+45]<<24;
                    return 1;
                }
                p += 46 + fnl + efl + cml;
            }
            return 0;
        }
    }
    return 0;
}

/* Aktuell offener Eintrag (deflate oder stored). */
static struct {
    z_stream zs; int method, done;
    unsigned char in[4096]; long remain; long pos;
    unsigned char out[4096]; int outPos, outLen;
} zr;

static int openEntry(const char *name)
{
    long off, comp; int method;
    if (!findEntry(name, &off, &comp, &method)) return 0;
    { int fnl = fileData[off+26] | fileData[off+27]<<8;
      int efl = fileData[off+28] | fileData[off+29]<<8;
      zr.pos = off + 30 + fnl + efl; }
    zr.remain = comp; zr.method = method; zr.done = 0;
    zr.outPos = zr.outLen = 0;
    if (method != 0) {
        memset(&zr.zs, 0, sizeof(zr.zs));
        if (inflateInit2(&zr.zs, -15) != Z_OK) return 0;
    }
    return 1;
}

int DocxHostReadByte(void)
{
    if (zr.outPos < zr.outLen) return zr.out[zr.outPos++];
    if (zr.done) return -1;
    if (zr.method == 0) {           /* stored */
        long chunk = zr.remain > 4096 ? 4096 : zr.remain;
        if (chunk <= 0) { zr.done = 1; return -1; }
        memcpy(zr.out, fileData + zr.pos, chunk);
        zr.pos += chunk; zr.remain -= chunk;
        zr.outLen = (int)chunk; zr.outPos = 0;
        return zr.out[zr.outPos++];
    }
    zr.zs.next_out = zr.out; zr.zs.avail_out = sizeof(zr.out);
    while (zr.zs.avail_out == sizeof(zr.out)) {
        if (zr.zs.avail_in == 0) {
            long chunk = zr.remain > 4096 ? 4096 : zr.remain;
            if (chunk <= 0) { zr.done = 1; return -1; }
            memcpy(zr.in, fileData + zr.pos, chunk);
            zr.pos += chunk; zr.remain -= chunk;
            zr.zs.next_in = zr.in; zr.zs.avail_in = chunk;
        }
        if (inflate(&zr.zs, Z_NO_FLUSH) == Z_STREAM_END) zr.done = 1;
    }
    zr.outLen = sizeof(zr.out) - zr.zs.avail_out; zr.outPos = 0;
    if (zr.outLen == 0) return -1;
    return zr.out[zr.outPos++];
}

/* Farbe nur ausgeben, wenn eine gesetzt ist: " col=RRGGBB" */
static void printColor(const DocxColor *c)
{ if (c->state == DOCX_COLOR_RGB) printf(" col=%02X%02X%02X", c->red, c->green, c->blue); }

static void printGeos(const char *t)
{
    const unsigned char *p = (const unsigned char *)t;
    for (; *p; p++) { if (*p >= 0x20 && *p < 0x7F) putchar(*p); else printf("<%02X>", *p); }
}

void DocxHostParaBegin(const DocxParaAttr *p)
{
    int i; char prefix[16];
    printf("PARA just=%d head=%d list=%d kind=%d num=%d tbl=%d bold=%d tabs=%d",
           p->justification, p->headingLevel, p->listLevel, p->listKind,
           p->listNumber, p->inTableCell, p->forceBold, p->tabCount);
    for (i = 0; i < p->tabCount; i++) printf(" tab%d=%d", i, p->tabPos[i]);
    if (DocxFormatListPrefix(p, prefix) > 0) {
        printf(" prefix=["); printGeos(prefix); printf("]");
        printColor(&p->color);
    }
    printf("\n");
}
void DocxHostTextRun(const char *t, const DocxCharAttr *a)
{
    printf("RUN b=%d i=%d u=%d sz=%d", a->bold, a->italic, a->underline, a->sizeHalfPoints);
    printColor(&a->color);
    printf(" [");
    printGeos(t);
    printf("]\n");
}
void DocxHostParaEnd(void) { printf("END\n"); }
void DocxHostImage(const char *rid, int w, int h)
{ printf("IMAGE rid=%s w=%d h=%d\n", rid, w, h); }
void DocxHostRel(const char *id, const char *target)
{ printf("REL id=%s target=%s\n", id, target); }

int main(int argc, char **argv)
{
    FILE *f; int rc;
    if (argc < 2) return 2;
    f = fopen(argv[1], "rb"); if (!f) { printf("ERROR open\n"); return 1; }
    fseek(f, 0, SEEK_END); fileLen = ftell(f); fseek(f, 0, SEEK_SET);
    fileData = malloc(fileLen ? fileLen : 1);
    if (fread(fileData, 1, fileLen, f) != (size_t)fileLen) return 1;
    fclose(f);
    if (fileLen > 4 && !memcmp(fileData, "\xD0\xCF\x11\xE0", 4)) return runOld();
    if (fileLen < 4 || memcmp(fileData, "PK\x03\x04", 4)) { printf("ERROR not-zip\n"); return 1; }
    { long o, c; int m;
      if (!findEntry("word/document.xml", &o, &c, &m)) { printf("ERROR no-document-xml\n"); return 1; } }
    if (openEntry("word/_rels/document.xml.rels")) DocxScanRels();
    DocxResetStyles();
    if (openEntry("word/styles.xml")) DocxScanStyles();
    DocxResetNumbering();
    if (openEntry("word/numbering.xml")) DocxScanNumbering();
    if (openEntry("word/document.xml")) {
        printf("PRESCAN\n");
        DocxScanDocument(1);
    }
    if (!openEntry("word/document.xml")) { printf("ERROR reopen\n"); return 1; }
    printf("MAIN\n");
    rc = DocxScanDocument(0);
    printf("RC=%d\n", rc);
    return rc;
}
