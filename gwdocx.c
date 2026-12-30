/* gwdocx.c - Ausgabe als Word-Dokument (DOCX, ISO/IEC 29500).
 * Lizenz: Apache 2.0. Wird von gwexp.c eingebunden.
 *
 * Leseanleitung:
 * Ein DOCX ist ein ZIP mit mehreren XML-Teilen:
 *   [Content_Types].xml           Art jedes Teils
 *   _rels/.rels                   wo das Hauptdokument liegt
 *   word/header1.xml, footer1.xml Kopf- und Fusszeile
 *   word/document.xml             der Text
 *   word/styles.xml, settings.xml Vorgaben
 *   word/_rels/...rels             Verweise (rIdN) auf Bilder usw.
 *   word/media/imageN.png         die Bilder
 * Formate stehen direkt am Text (w:rPr, w:pPr). Die Reihenfolge der
 * Elemente darin ist vorgeschrieben; Word lehnt Dateien mit falscher
 * Reihenfolge unter Umstaenden ab.
 * Masse: w:... in Twips (1/20 Punkt), also 1/8 Punkt mal 5/2.
 * Bilder in EMU, 12700 je Punkt.
 */

#define TW(v) ((long)(v) * 5 / 2)       /* 1/8 Punkt -> Twips */

GWCONST xmlHead[] =
    "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>\r\n";
GWCONST docNs[] =
    " xmlns:w=\"http://schemas.openxmlformats.org/wordprocessingml/2006/main\""
    " xmlns:r=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships\""
    " xmlns:wp=\"http://schemas.openxmlformats.org/drawingml/2006/wordprocessingDrawing\""
#ifdef GW_SHAPES
    " xmlns:mc=\"http://schemas.openxmlformats.org/markup-compatibility/2006\""
    " xmlns:wps=\"http://schemas.microsoft.com/office/word/2010/wordprocessingShape\""
    " xmlns:wpg=\"http://schemas.microsoft.com/office/word/2010/wordprocessingGroup\""
#endif
    ">";
GWCONST relType[] =
    "http://schemas.openxmlformats.org/officeDocument/2006/relationships/";
GWCONST relsHead[] =
    "<Relationships xmlns=\"http://schemas.openxmlformats.org/package/2006/relationships\">";
GWCONST ctHead[] =
    "<Types xmlns=\"http://schemas.openxmlformats.org/package/2006/content-types\">"
    "<Default Extension=\"rels\" ContentType=\"application/vnd.openxmlformats-package.relationships+xml\"/>"
    "<Default Extension=\"xml\" ContentType=\"application/xml\"/>"
    "<Default Extension=\"png\" ContentType=\"image/png\"/>";
GWCONST ctWord[] =
    ".xml\" ContentType=\"application/vnd.openxmlformats-officedocument.wordprocessingml.";
/* Vorgaben: Abstaende 0, keine Absatzkontrolle - wie in GeoWrite */
GWCONST stylesXml[] =
    "<w:styles xmlns:w=\"http://schemas.openxmlformats.org/wordprocessingml/2006/main\">"
    "<w:docDefaults><w:rPrDefault><w:rPr>"
    "<w:rFonts w:ascii=\"Times New Roman\" w:eastAsia=\"Times New Roman\""
    " w:hAnsi=\"Times New Roman\" w:cs=\"Times New Roman\"/>"
    "<w:sz w:val=\"24\"/><w:szCs w:val=\"24\"/></w:rPr></w:rPrDefault>"
    "<w:pPrDefault><w:pPr><w:widowControl w:val=\"0\"/>"
    "<w:spacing w:before=\"0\" w:after=\"0\" w:line=\"240\" w:lineRule=\"auto\"/>"
    "</w:pPr></w:pPrDefault></w:docDefaults>"
    "<w:style w:type=\"paragraph\" w:default=\"1\" w:styleId=\"Normal\">"
    "<w:name w:val=\"Normal\"/><w:qFormat/></w:style></w:styles>";

GWFN void BeImageName(char *out, unsigned n)
{
    GWCONST base[] = "word/media/image";
    int i;
    for (i = 0; base[i]; i++) out[i] = base[i];
    if (n > 99) out[i++] = (char)('0' + n / 100);
    if (n > 9)  out[i++] = (char)('0' + n / 10 % 10);
    out[i++] = (char)('0' + n % 10);
    out[i++] = '.'; out[i++] = 'p'; out[i++] = 'n'; out[i++] = 'g';
    out[i] = 0;
}

/* <w:name w:val="zahl"/> */
GWFN void Val(const char *name, long v)
{
    Puts("<w:"); Puts(name); AttrNum("w:val", v); Puts("/>");
}

/* Zeichenformat gw->ch als w:rPr */
GWFN void RunProps(void)
{
    const GwChar *c = &gw->ch;
    Puts("<w:rPr><w:rFonts w:ascii=\""); Esc(c->font);
    Puts("\" w:hAnsi=\""); Esc(c->font);
    Puts("\" w:cs=\""); Esc(c->font); Puts("\"/>");
    if (c->flags & GWC_BOLD)     Puts("<w:b/>");
    if (c->flags & GWC_ITALIC)   Puts("<w:i/>");
    if (c->flags & GWC_ALLCAP)   Puts("<w:caps/>");
    if (c->flags & GWC_SMALLCAP) Puts("<w:smallCaps/>");
    if (c->flags & GWC_STRIKE)   Puts("<w:strike/>");
    if (c->flags & GWC_OUTLINE)  Puts("<w:outline/>");
    if (c->flags & GWC_HIDDEN)   Puts("<w:vanish/>");
    Puts("<w:color w:val=\""); PutColor(&c->color); Puts("\"/>");
    if (c->spacing) Val("spacing", c->spacing);
    if (c->width && c->width != 100) Val("w", c->width);
    Val("sz", c->halfPoints);
    Val("szCs", c->halfPoints);
    if (c->flags & GWC_UNDERLINE) Puts("<w:u w:val=\"single\"/>");
    if (c->flags & GWC_BOXED)
        Puts("<w:bdr w:val=\"single\" w:sz=\"4\" w:space=\"0\" w:color=\"auto\"/>");
    if (c->flags & GWC_BG) {
        Puts("<w:shd w:val=\"clear\" w:color=\"auto\" w:fill=\"");
        PutColor(&c->bg); Puts("\"/>");
    }
    if (c->flags & GWC_SUPER)    Puts("<w:vertAlign w:val=\"superscript\"/>");
    else if (c->flags & GWC_SUB) Puts("<w:vertAlign w:val=\"subscript\"/>");
    Puts("</w:rPr>");
}

/* eine Kante des Absatzrahmens; w:sz zaehlt in 1/8 Punkt */
GWFN void Border(const char *side)
{
    const GwPara *p = &gw->pa;
    int sz = p->borderWidth;
    Puts("<w:"); Puts(side);
    Puts(p->border & GWB_DOUBLE ? " w:val=\"double\"" : " w:val=\"single\"");
    if (sz < 2) sz = 2;
    AttrNum("w:sz", sz);
    AttrNum("w:space", p->borderSpace / 8);
    Puts(" w:color=\""); PutColor(&p->borderColor); Puts("\"/>");
}

GWFN void BeParaStart(unsigned index, gwWord pa, gwWord ch, int brk)
{
    GwPara *p = &gw->pa;
    int i;
    (void)index;
    GwHostPara(pa, p);
    Puts("<w:p><w:pPr>");
    if (p->flags & GWP_KEEPNEXT) Puts("<w:keepNext/>");
    if (p->flags & GWP_KEEPTOG)  Puts("<w:keepLines/>");
    if (brk) p->top = 0;
    if (brk >= BRK_FIRST) brk = BRK_NONE;
    /* Umbruch: bei nur einer Spalte ist jeder Umbruch ein Seitenwechsel */
    if (!brk && (p->flags & GWP_COLBREAK)) brk = BRK_COL;
    if (brk == BRK_COL && gw->page.cols < 2) brk = BRK_PAGE;
    if (gw->part != GW_BODY) brk = BRK_NONE;
    if (brk == BRK_PAGE) Puts("<w:pageBreakBefore/>");
    if (p->border & 0x0f) {
        Puts("<w:pBdr>");
        if (p->border & GWB_TOP)    Border("top");
        if (p->border & GWB_LEFT)   Border("left");
        if (p->border & GWB_BOTTOM) Border("bottom");
        if (p->border & GWB_RIGHT)  Border("right");
        if (p->border & GWB_INNER)  Border("between");
        Puts("</w:pBdr>");
    }
    if (p->flags & GWP_BG) {
        Puts("<w:shd w:val=\"clear\" w:color=\"auto\" w:fill=\"");
        PutColor(&p->bg); Puts("\"/>");
    }
    if (p->tabCount) {
        Puts("<w:tabs>");
        for (i = 0; i < p->tabCount; i++) {
            const GwTab *t = &p->tabs[i];
            Puts("<w:tab w:val=\"");
            Puts(t->type == 1 ? "center" : t->type == 2 ? "right" :
                 t->type == 3 ? "decimal" : "left");
            Putc('"');
            if (t->leader)
                Puts(t->leader == 2 ? " w:leader=\"underscore\"" : " w:leader=\"dot\"");
            AttrNum("w:pos", TW(t->pos));
            Puts("/>");
        }
        Puts("</w:tabs>");
    }
    Puts("<w:spacing");
    AttrNum("w:before", TW(p->top));
    AttrNum("w:after", TW(p->bottom));
    if (p->leading) {
        AttrNum("w:line", TW(p->leading));
        Puts(" w:lineRule=\"exact\"");
    } else {
        AttrNum("w:line", (long)p->lineSpacing * 240 / 256);
        Puts(" w:lineRule=\"auto\"");
    }
    Puts("/><w:ind");
    AttrNum("w:left", TW(p->left));
    AttrNum("w:right", TW(p->right));
    if (p->first >= p->left) AttrNum("w:firstLine", TW(p->first) - TW(p->left));
    else                     AttrNum("w:hanging", TW(p->left) - TW(p->first));
    Puts("/><w:jc w:val=\"");
    Puts(p->just == 1 ? "right" : p->just == 2 ? "center" :
         p->just == 3 ? "both" : "left");
    Puts("\"/>");
    /* Format der Absatzmarke: gibt leeren Absaetzen ihre Hoehe */
    LoadChar(ch);
    RunProps();
    Puts("</w:pPr>");
    if (brk == BRK_COL) Puts("<w:r><w:br w:type=\"column\"/></w:r>");
}
GWFN void BeParaEnd(void) { Puts("</w:p>"); }

/* Ein Textlauf: w:r mit Format und w:t. Tab, Umbruch und Bild stehen
 * in w:r neben w:t; dafuer wird w:t kurz geschlossen. */
GWFN void BeRunStart(unsigned index)
{
    (void)index;
    Puts("<w:r>");
    RunProps();
    Puts("<w:t xml:space=\"preserve\">");
}
GWFN void BeRunEnd(void) { Puts("</w:t></w:r>"); }
GWFN void Between(const char *s)
{
    Puts("</w:t>"); Puts(s); Puts("<w:t xml:space=\"preserve\">");
}
GWFN void BeTab(void)       { Between("<w:tab/>"); }
GWFN void BeLineBreak(void) { Between("<w:br/>"); }
GWFN void BeChar(gwByte c)  { TextChar(c, gw->ch.family == 4); }

/* Datums- und Zeitformat fuer Word; Reihenfolge wie DateTimeFormat.
 * Gross-M ist der Monat, klein-m die Minute. */
GWFN const char *DateFormat(gwWord f)
{
    switch (f) {
    case 0: case 1:   return "dddd, d. MMMM yyyy";
    case 2: case 3:   return "d. MMMM yyyy";
    case 6:           return "dddd, d. MMMM";
    case 7:           return "d. MMMM";
    case 8:           return "dd.MM.";
    case 9:           return "MMMM yyyy";
    case 10:          return "MM.yyyy";
    case 11:          return "yyyy";
    case 12:          return "MMMM";
    case 13:          return "d";
    case 14:          return "dddd";
    case 15: case 19: return "HH:mm:ss";
    case 16: case 20: return "HH:mm";
    case 17:          return "HH";
    case 18:          return "mm:ss";
    }
    return "dd.MM.yyyy";
}
/* Feld: w:fldSimple steht neben w:r, also den Lauf unterbrechen */
GWFN void BeField(gwWord ch)
{
    int date = 0;
    (void)ch;
    BeRunEnd();
    Puts("<w:fldSimple w:instr=\" ");
    switch (gw->gr.field) {
    case GWF_PAGES:    Puts("NUMPAGES"); break;
    case GWF_SECTION:  Puts("SECTION"); break;
    case GWF_CREATED:  Puts("CREATEDATE"); date = 1; break;
    case GWF_MODIFIED: Puts("SAVEDATE"); date = 1; break;
    case GWF_NOW:      Puts("DATE"); date = 1; break;
    default:           Puts("PAGE"); break;
    }
    if (date) {
        Puts(" \\@ &quot;"); Puts(DateFormat(gw->gr.format)); Puts("&quot;");
    } else switch (gw->gr.format) {
    case 1: Puts(" \\* ALPHABETIC"); break;
    case 2: Puts(" \\* alphabetic"); break;
    case 3: Puts(" \\* ROMAN"); break;
    case 4: Puts(" \\* roman"); break;
    }
    Puts(" \"><w:r>");
    RunProps();
    Puts(date ? "<w:t xml:space=\"preserve\"> </w:t></w:r></w:fldSimple>"
              : "<w:t>1</w:t></w:r></w:fldSimple>");
    BeRunStart(0);
}

GWCONST picNs[] =
    "<a:graphic xmlns:a=\"http://schemas.openxmlformats.org/drawingml/2006/main\">"
    "<a:graphicData uri=\"http://schemas.openxmlformats.org/drawingml/2006/picture\">"
    "<pic:pic xmlns:pic=\"http://schemas.openxmlformats.org/drawingml/2006/picture\">"
    "<pic:nvPicPr>";
/* Bild n an der Textstelle; Verweis ueber rId(100+n) */
GWFN void BeImage(unsigned n)
{
    long cx = (long)gw->gr.w * 12700, cy = (long)gw->gr.h * 12700;
    Puts("</w:t><w:drawing><wp:inline distT=\"0\" distB=\"0\" distL=\"0\" distR=\"0\">"
         "<wp:extent");
    AttrNum("cx", cx); AttrNum("cy", cy);
    Puts("/><wp:docPr"); AttrNum("id", n);
    Puts(" name=\"Bild "); Num(n); Puts("\"/>");
    Puts(picNs);
    Puts("<pic:cNvPr"); AttrNum("id", n);
    Puts(" name=\"image"); Num(n); Puts(".png\"/><pic:cNvPicPr/></pic:nvPicPr>"
         "<pic:blipFill><a:blip r:embed=\"rId"); Num(100L + n);
    Puts("\"/><a:stretch><a:fillRect/></a:stretch></pic:blipFill>"
         "<pic:spPr><a:xfrm><a:off x=\"0\" y=\"0\"/><a:ext");
    AttrNum("cx", cx); AttrNum("cy", cy);
    Puts("/></a:xfrm><a:prstGeom prst=\"rect\"><a:avLst/></a:prstGeom></pic:spPr>"
         "</pic:pic></a:graphicData></a:graphic></wp:inline></w:drawing>"
         "<w:t xml:space=\"preserve\">");
}

GWFN void Rel(long id, const char *type, const char *target)
{
    Puts("<Relationship Id=\"rId"); Num(id);
    Puts("\" Type=\""); Puts(relType); Puts(type);
    Puts("\" Target=\""); Puts(target); Puts("\"/>");
}
/* Verweise eines Teils: seine Bilder, beim Haupttext auch der Rest */
GWFN void Rels(const char *name)
{
    unsigned i;
    if (!Open(name, 0)) return;
    Puts(xmlHead); Puts(relsHead);
    for (i = gw->partImage; i < gw->imageCount; i++) {
        char t[32];
        BeImageName(t, i + 1);
        Rel(101L + i, "image", t + 5);      /* ohne "word/" */
    }
    if (gw->part == GW_BODY) {
        Rel(1, "styles", "styles.xml");
        Rel(2, "settings", "settings.xml");
        if (gw->page.hasHeader) Rel(3, "header", "header1.xml");
        if (gw->page.hasFooter) Rel(4, "footer", "footer1.xml");
    }
    Puts("</Relationships>");
    Close();
}

/* Seitenformat am Ende des Textes. Kopf- und Fusszeile stehen in
 * GeoWrite im Seitenrand; hier auf halber Hoehe, hoechstens 36 Punkt
 * vom Papierrand. */
GWFN void Section(void)
{
    const GwPage *g = &gw->page;
    long top = TW(g->top), bot = TW(g->bottom);
    Puts("<w:sectPr>");
    if (g->hasHeader) Puts("<w:headerReference w:type=\"default\" r:id=\"rId3\"/>");
    if (g->hasFooter) Puts("<w:footerReference w:type=\"default\" r:id=\"rId4\"/>");
    Puts("<w:pgSz"); AttrNum("w:w", g->w * 20L); AttrNum("w:h", g->h * 20L);
    if (g->landscape) Puts(" w:orient=\"landscape\"");
    Puts("/><w:pgMar"); AttrNum("w:top", top);
    AttrNum("w:right", TW(g->right));
    AttrNum("w:bottom", bot);
    AttrNum("w:left", TW(g->left));
    AttrNum("w:header", g->headPos ? TW(g->headPos) : top / 2 > 720 ? 720 : top / 2);
    AttrNum("w:footer", g->footPos ? TW(g->footPos) : bot / 2 > 720 ? 720 : bot / 2);
    Puts(" w:gutter=\"0\"/><w:cols");
    if (g->cols > 1) {
        AttrNum("w:num", g->cols);
        if (g->rule) Puts(" w:sep=\"1\"");
    }
    AttrNum("w:space", TW(g->colSpace));
    Puts(g->titlePage ? "/><w:titlePg/></w:sectPr>" : "/></w:sectPr>");
}

GWFN void HdrFtr(int part, const char *tag, const char *name, const char *rels)
{
    if (!Open(name, 0)) return;
    gw->partImage = gw->imageCount;
    Puts(xmlHead); Putc('<'); Puts(tag); Puts(docNs);
    Walk(part);
    Puts("</"); Puts(tag); Putc('>');
    Close();
    if (gw->imageCount > gw->partImage) Rels(rels);
}

GWFN void Override(const char *part, const char *type)
{
    Puts("<Override PartName=\"/word/"); Puts(part); Puts(ctWord);
    Puts(type); Puts("+xml\"/>");
}

/* Alle Teile ausser den Bildern schreiben */
GWFN void BeDocument(void)
{
    if (!Open("[Content_Types].xml", 0)) return;
    Puts(xmlHead); Puts(ctHead);
    Override("document", "document.main");
    Override("styles", "styles");
    Override("settings", "settings");
    if (gw->page.hasHeader) Override("header1", "header");
    if (gw->page.hasFooter) Override("footer1", "footer");
    Puts("</Types>");
    Close();
    if (!Open("_rels/.rels", 0)) return;
    Puts(xmlHead); Puts(relsHead);
    Rel(1, "officeDocument", "word/document.xml");
    Puts("</Relationships>");
    Close();
    if (gw->page.hasHeader)
        HdrFtr(GW_HEADER, "w:hdr", "word/header1.xml", "word/_rels/header1.xml.rels");
    if (gw->page.hasFooter)
        HdrFtr(GW_FOOTER, "w:ftr", "word/footer1.xml", "word/_rels/footer1.xml.rels");
    if (!Open("word/document.xml", 0)) return;
    gw->partImage = gw->imageCount;
    Puts(xmlHead); Puts("<w:document"); Puts(docNs); Puts("<w:body>");
    Walk(GW_BODY);
    Section();
    Puts("</w:body></w:document>");
    Close();
    Rels("word/_rels/document.xml.rels");
    if (!Open("word/styles.xml", 0)) return;
    Puts(xmlHead); Puts(stylesXml);
    Close();
    if (!Open("word/settings.xml", 0)) return;
    Puts(xmlHead);
    Puts("<w:settings xmlns:w=\"http://schemas.openxmlformats.org/"
         "wordprocessingml/2006/main\">");
    Val("defaultTabStop", gw->page.defTab ? TW(gw->page.defTab) : 720);
    /* Abstaende vor und nach Absaetzen zusammenzaehlen wie GeoWrite,
     * nicht nur den groesseren nehmen. Ohne compatibilityMode meldet
     * Word 2010 und neuer den "Kompatibilitaetsmodus". */
    Puts("<w:compat><w:doNotUseHTMLParagraphAutoSpacing/><w:compatSetting w:name=\"compatibilityMode\""
         " w:uri=\"http://schemas.microsoft.com/office/word\" w:val=\"15\"/>"
         "</w:compat></w:settings>");
    Close();
}
