# DOCX Translator - in den FreeGEOS-Baum unter
# Library/Breadbox/Impex/DOCX einhaengen (wie RTF daneben).
# Leseanleitung: Diese Datei haengt das Projekt in den
# FreeGEOS-Baum ein, wenn es unter Library/Breadbox/Impex/DOCX
# liegt (neben RTF). Sie zieht die System-Make-Regeln
# (SYSMAKEFILE) ein, die aus den Quellen (manager.asm,
# imptproc.goc, exptproc.goc, docxscan.c) und der Projekt-
# datei docx.gp die Library docx.lib bauen.
#include <$(SYSMAKEFILE)>
# GOC-Compiler-Flags fuer dieses Projekt: -L docx bindet die
# Library-Beschreibung docx.gp ein (Name, Token, benoetigte
# Libraries, Exporte). Mehr ist hier nicht einzustellen;
# alles Weitere steht in docx.gp.
XGOCFLAGS = -L docx
