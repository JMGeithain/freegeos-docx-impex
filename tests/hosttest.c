/* Host-Test: liest .docx (ZIP via zlib, Rolle von MiniZip auf GEOS),
 * prueft Dateierkennung und faehrt den Scanner-Kern. Ausgabe strukturiert
 * fuer tests/run_tests.py. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <zlib.h>
#include "../docxscan.h"

static unsigned char *fileData; static long fileLen;

/* ZIP: End-of-Central-Directory suchen, Eintrag finden, entpacken. */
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

typedef struct { z_stream zs; int started, done; unsigned char in[4096]; long remain; long pos; } ZipReader;
static ZipReader zr;
int DocxHostReadByte(void)
{
    static unsigned char out[4096]; static int outPos, outLen;
    ZipReader *z = &zr;
    if (outPos < outLen) return out[outPos++];
    if (z->done) return -1;
    z->zs.next_out = out; z->zs.avail_out = sizeof(out);
    while (z->zs.avail_out == sizeof(out)) {
        if (z->zs.avail_in == 0) {
            long chunk = z->remain > 4096 ? 4096 : z->remain;
            if (chunk <= 0) { z->done = 1; return -1; }
            memcpy(z->in, fileData + z->pos, chunk);
            z->pos += chunk; z->remain -= chunk;
            z->zs.next_in = z->in; z->zs.avail_in = chunk;
        }
        if (inflate(&z->zs, Z_NO_FLUSH) == Z_STREAM_END) z->done = 1;
    }
    outLen = sizeof(out) - z->zs.avail_out; outPos = 0;
    if (outLen == 0) return -1;
    return out[outPos++];
}

void DocxHostParaBegin(const DocxParaAttr *p)
{ printf("PARA just=%d head=%d list=%d tbl=%d\n", p->justification, p->headingLevel, p->listLevel, p->inTableCell); }
void DocxHostTextRun(const char *t, const DocxCharAttr *a)
{
    const unsigned char *p = (const unsigned char *)t;
    printf("RUN b=%d i=%d u=%d sz=%d [", a->bold, a->italic, a->underline, a->sizeHalfPoints);
    for (; *p; p++) { if (*p >= 0x20 && *p < 0x7F) putchar(*p); else printf("<%02X>", *p); }
    printf("]\n");
}
void DocxHostParaEnd(void) { printf("END\n"); }

int main(int argc, char **argv)
{
    FILE *f; long off, comp; int method, rc;
    if (argc < 2) return 2;
    f = fopen(argv[1], "rb"); if (!f) { printf("ERROR open\n"); return 1; }
    fseek(f, 0, SEEK_END); fileLen = ftell(f); fseek(f, 0, SEEK_SET);
    fileData = malloc(fileLen ? fileLen : 1);
    if (fread(fileData, 1, fileLen, f) != (size_t)fileLen) return 1;
    fclose(f);
    if (fileLen < 4 || memcmp(fileData, "PK\x03\x04", 4)) { printf("ERROR not-zip\n"); return 1; }
    if (!findEntry("word/document.xml", &off, &comp, &method)) { printf("ERROR no-document-xml\n"); return 1; }
    /* lokalen Header ueberspringen */
    { int fnl = fileData[off+26] | fileData[off+27]<<8;
      int efl = fileData[off+28] | fileData[off+29]<<8;
      zr.pos = off + 30 + fnl + efl; }
    zr.remain = comp;
    if (method == 0) { /* stored: inflate mit -15 geht nicht, direkt lesen */
        static long p; p = zr.pos;
        /* einfacher Weg: als Rohdaten ueber statischen Leser */
        extern int storedRead(void *);
        (void)p;
    }
    memset(&zr.zs, 0, sizeof(zr.zs));
    if (inflateInit2(&zr.zs, -15) != Z_OK) { printf("ERROR inflate-init\n"); return 1; }
    rc = DocxScanDocument();
    printf("RC=%d\n", rc);
    return rc;
}
