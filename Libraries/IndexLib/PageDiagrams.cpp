/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela IndexLib

Codaphela IndexLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela IndexLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela IndexLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include <string.h>
#include "BaseLib/FileUtil.h"
#include "BaseLib/FNVHash.h"
#include "BaseLib/StringHelper.h"
#include "BaseLib/TextFile.h"
#include "SupportLib/DiagramLayout.h"
#include "SupportLib/DiagramSVG.h"
#include "BaseLib/ArraySize.h"
#include "MarkdownParser.h"
#include "PageDiagrams.h"


//////////////////////////////////////////////////////////////////////////
//
// Ready to draw into szFolder (made if it isn't there) with the fonts in
// szFonts (CDiagramFonts::LoadFolder): false if they can't be loaded.
//
//////////////////////////////////////////////////////////////////////////
bool CPageDiagrams::Init(const char* szFolder, const char* szFonts)
{
	CFileUtil	cFileUtil;

	mszFolder.Init(szFolder);
	maszNames.Init();
	muiWritten = 0;
	muiErrors = 0;
	mcFonts.Init();
	mszTable.Init();
	miTable = -1;
	cFileUtil.TouchDir(szFolder);
	return mcFonts.LoadFolder(szFonts);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPageDiagrams::Kill(void)
{
	if (miTable == 1)
	{
		mcRings.Kill();
		mcResolver.Kill();
	}
	if (miTable >= 0)
	{
		mcRelations.Kill();
		maszTableFiles.Kill();
		mcTable.Kill();
	}
	mszTable.Kill();
	mcFonts.Kill();
	maszNames.Kill();
	mszFolder.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The site's symbol table's folder (symbols.txt, files.txt and
// relations.txt): a class diagram's names are checked against it and
// its boxes ranked.  Read at the first class diagram.
//
//////////////////////////////////////////////////////////////////////////
void CPageDiagrams::SetTable(const char* szFolder)
{
	mszTable.Set(szFolder);
}


//////////////////////////////////////////////////////////////////////////
//
// The symbol table read, if it is set and hasn't been: true if it is.  An
// error, once, if it can't be.
//
//////////////////////////////////////////////////////////////////////////
bool CPageDiagrams::ReadTable(CChars* pszErrors)
{
	CFileUtil	cFileUtil;
	CChars		szFile;
	CTextFile	cRelations;
	bool		bRead;

	if (mszTable.Empty() || (miTable >= 0))
	{
		return miTable == 1;
	}
	mcTable.Init(NULL);
	maszTableFiles.Init();
	mcRelations.Init();
	szFile.Init(mszTable);
	cFileUtil.AppendToPath(&szFile, "symbols.txt");
	bRead = mcTable.Read(szFile.Text());
	szFile.Set(mszTable);
	cFileUtil.AppendToPath(&szFile, "files.txt");
	bRead = bRead && CReferenceResolver::ReadFiles(szFile.Text(), &maszTableFiles);
	szFile.Set(mszTable);
	cFileUtil.AppendToPath(&szFile, "relations.txt");
	cRelations.Init();
	bRead = bRead && cRelations.Read(szFile.Text()) && mcRelations.Read(cRelations.Text());
	cRelations.Kill();
	if (bRead)
	{
		mcResolver.Init(&mcTable, &maszTableFiles);
		mcRings.Init(&mcRelations);
		miTable = 1;
	}
	else
	{
		pszErrors->Append(mszTable)->Append(":1:1: error: the symbol table (symbols.txt, files.txt and relations.txt) can't be read")->AppendNewLine();
		muiErrors++;
		miTable = 0;
	}
	szFile.Kill();
	return bRead;
}


//////////////////////////////////////////////////////////////////////////
//
// A class diagram's names checked against the symbol table, each one
// that names nothing an error at its line: a box's must name a class, a
// member line's its class's member (one it inherits too).  Its types and
// parameters stay free text.
//
//////////////////////////////////////////////////////////////////////////
void CPageDiagrams::CheckClassNames(const char* szPage, CMarkdownBlock* pcCode, CChars* pszErrors)
{
	CMermaidClassDiagram*	pcClasses;
	SMermaidClass*			psClass;
	SMermaidMember*			psMember;
	SSymbolTableEntry*		psEntry;
	CChars					szMember;
	size					i;
	size					j;

	pcClasses = pcCode->mpcClassDiagram;
	for (i = 0; i < pcClasses->NumClasses(); i++)
	{
		psClass = pcClasses->GetClass(i);
		psEntry = mcResolver.ResolveSymbol(psClass->szName.Text());
		if ((psEntry == NULL) || !IsCPPClassKind(psEntry->eKind))
		{
			pszErrors->Append(szPage)->Append(':')->Append(pcCode->miFirstLine + 2 + psClass->iLine)->Append(":1: error: the class diagram's ")->Append(psClass->szName);
			pszErrors->Append(" names no class the indexed solutions declare")->AppendNewLine();
			muiErrors++;
			continue;
		}
		for (j = 0; j < psClass->asMembers.NumElements(); j++)
		{
			psMember = psClass->asMembers.Get(j);
			szMember.Init(psEntry->szKey)->Append("::")->Append(psMember->szName);
			if (mcResolver.ResolveSymbol(szMember.Text()) == NULL)
			{
				pszErrors->Append(szPage)->Append(':')->Append(pcCode->miFirstLine + 2 + psMember->iLine)->Append(":1: error: the class diagram's ")->Append(psClass->szName);
				pszErrors->Append(" member ")->Append(psMember->szName)->Append(" names no member of ")->Append(psEntry->szKey)->AppendNewLine();
				muiErrors++;
			}
			szMember.Kill();
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A box's class in the class links, by its name in the diagram; -1 if
// it names none.
//
//////////////////////////////////////////////////////////////////////////
int32 CPageDiagrams::FindTableClass(const char* szName)
{
	SSymbolTableEntry*	psEntry;

	psEntry = mcResolver.ResolveSymbol(szName);
	return ((psEntry != NULL) && IsCPPClassKind(psEntry->eKind)) ? mcRelations.FindClass(psEntry->szKey.Text()) : -1;
}


//////////////////////////////////////////////////////////////////////////
//
// The boxes drawn lighter, added to paiDest by their places: each the
// class explorer wouldn't draw around the subject (the box at uiCentre),
// on either side: not in ring 1 nor among ring 2's most important
// (CClassRings::Choose), everyday classes among them, and a box naming no
// class.  None if the subject names no class the links have.
//
//////////////////////////////////////////////////////////////////////////
void CPageDiagrams::FindMinorBoxes(CMermaidClassDiagram* pcClasses, size uiCentre, CArrayInt* paiDest)
{
	SClassRingChoice	sOut;
	SClassRingChoice	sIn;
	int32				iCentre;
	int32				iClass;
	size				i;

	iCentre = FindTableClass(pcClasses->GetClass(uiCentre)->szName.Text());
	if (iCentre < 0)
	{
		return;
	}
	sOut.Init();
	sIn.Init();
	mcRings.Choose(iCentre, CRS_Out, CLASS_RINGS_SIDE_BUDGET, CLASS_RINGS_OUTER_BUDGET, &sOut);
	mcRings.Choose(iCentre, CRS_In, CLASS_RINGS_SIDE_BUDGET, CLASS_RINGS_OUTER_BUDGET, &sIn);
	for (i = 0; i < pcClasses->NumClasses(); i++)
	{
		iClass = FindTableClass(pcClasses->GetClass(i)->szName.Text());
		if ((i == uiCentre) || ((iClass >= 0) && ((sOut.aiShown.Find(iClass) != ARRAY_ELEMENT_NOT_FOUND) || (sOut.aiOuter.Find(iClass) != ARRAY_ELEMENT_NOT_FOUND) ||
			(sIn.aiShown.Find(iClass) != ARRAY_ELEMENT_NOT_FOUND) || (sIn.aiOuter.Find(iClass) != ARRAY_ELEMENT_NOT_FOUND))))
		{
			continue;
		}
		paiDest->Add((int)i);
	}
	sIn.Kill();
	sOut.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Every mermaid block in the page drawn; each one that can't be appended
// to pszErrors as a line.
//
//////////////////////////////////////////////////////////////////////////
void CPageDiagrams::DrawPage(const char* szPage, const char* szText, CChars* pszErrors)
{
	CMarkdownParser		cParser;
	CMarkdownDocument	cDocument;
	CChars				szHeading;

	cDocument.Init();
	cParser.Init(NULL, NULL);
	cParser.Parse(szText, szPage, &cDocument);
	cParser.Kill();
	szHeading.Init();
	DrawBlocks(&cDocument, cDocument.GetRoot(), &szHeading, pszErrors);
	szHeading.Kill();
	cDocument.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The mermaid blocks in a block's children and theirs (a list's items'
// too), in order, each knowing the last heading before it.
//
//////////////////////////////////////////////////////////////////////////
void CPageDiagrams::DrawBlocks(CMarkdownDocument* pcPage, CMarkdownBlock* pcParent, CChars* pszHeading, CChars* pszErrors)
{
	CMarkdownBlock*	pcBlock;
	size			i;

	for (i = 0; i < pcParent->NumChildren(); i++)
	{
		pcBlock = pcParent->GetChild(i);
		if (pcBlock->meKind == MBK_Heading)
		{
			pszHeading->Clear();
			pcBlock->GetText(pszHeading);
		}
		else if ((pcBlock->meKind == MBK_Code) && pcBlock->mszLanguage.Equals("mermaid"))
		{
			DrawBlock(pcPage, pcBlock, pszHeading->Text(), pszErrors);
		}
		else
		{
			DrawBlocks(pcPage, pcBlock, pszHeading, pszErrors);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// One mermaid block drawn and written, or its error.
//
//////////////////////////////////////////////////////////////////////////
void CPageDiagrams::DrawBlock(CMarkdownDocument* pcPage, CMarkdownBlock* pcCode, const char* szHeading, CChars* pszErrors)
{
	CChars					szName;
	CChars					szSVG;
	CChars					szTitle;
	CChars					szSubject;
	CMermaidClassDiagram	cClasses;
	CArrayInt				aiMinor;
	bool					bFits;
	const char*				szPage;

	szPage = pcPage->GetPage();

	if ((pcCode->mpcFlowchart == NULL) && (pcCode->mpcClassDiagram == NULL))
	{
		if (CMermaidClassDiagram::IsClassDiagram(&pcCode->maszLines))
		{
			cClasses.Init();
			cClasses.Read(&pcCode->maszLines);
			pszErrors->Append(szPage)->Append(':')->Append(pcCode->miFirstLine + 2 + cClasses.GetErrorLine())->Append(":1: error: a class diagram the site can't draw: ")->Append(cClasses.GetError());
			cClasses.Kill();
		}
		else
		{
			pszErrors->Append(szPage)->Append(':')->Append(pcCode->miFirstLine + 1)->Append(":1: error: a mermaid block the site can't draw: only a flowchart of nodes and --> edges, and a class diagram, are read");
		}
		pszErrors->AppendNewLine();
		muiErrors++;
		return;
	}

	szTitle.Init((pcCode->mpcFlowchart != NULL) ? pcCode->mpcFlowchart->GetTitle() : pcCode->mpcClassDiagram->GetTitle());
	if (szTitle.Empty())
	{
		szTitle.Set(szHeading);
	}
	szSVG.Init();
	if (pcCode->mpcFlowchart != NULL)
	{
		bFits = DrawFlowchart(pcCode->mpcFlowchart, &mcFonts, szTitle.Text(), &szSVG);
	}
	else
	{
		szSubject.Init();
		FindSubject(pcPage, pcCode, &szSubject);
		aiMinor.Init();
		if (ReadTable(pszErrors))
		{
			CheckClassNames(szPage, pcCode, pszErrors);
			FindMinorBoxes(pcCode->mpcClassDiagram, FindCentre(pcCode->mpcClassDiagram, szSubject.Text()), &aiMinor);
		}
		bFits = DrawClassDiagram(pcCode->mpcClassDiagram, szSubject.Text(), &mcFonts, szTitle.Text(), &szSVG, &aiMinor);
		aiMinor.Kill();
		szSubject.Kill();
	}
	if (!bFits)
	{
		pszErrors->Append(szPage)->Append(':')->Append(pcCode->miFirstLine + 1)->Append((pcCode->mpcFlowchart != NULL) ? ":1: warning: the flowchart is wider than the site's column even turned: it is shrunk to fit" : ":1: warning: the class diagram is wider than the site's column: it is shrunk to fit");
		pszErrors->AppendNewLine();
	}
	szName.Init();
	GetName(&pcCode->maszLines, &szName);
	if (maszNames.FindInSorted(szName.Text()) == ARRAY_ELEMENT_NOT_FOUND)
	{
		maszNames.InsertIntoSorted(&szName);
		if (WriteIfChanged(mszFolder.Text(), szName.Text(), szSVG.Text()))
		{
			muiWritten++;
		}
	}
	szName.Kill();
	szSVG.Kill();
	szTitle.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A diagram's file name, without its folder or .svg: diagram- and the
// FNV-1a 64 hash, 16 hex digits, of its block's lines joined by spaces,
// each run of blanks (space, tab, CR, LF, FF, VT) one space, none at
// either end.  The website's tools/diagrams.py makes the same name.
//
//////////////////////////////////////////////////////////////////////////
void CPageDiagrams::GetName(CArrayChars* paszLines, CChars* pszDest)
{
	CChars		szText;
	const char*	pc;
	size		i;
	bool		bBlank;
	uint64		ulliHash;
	char		szHex[17];
	static const char	szDigits[] = "0123456789abcdef";

	szText.Init();
	bBlank = false;
	for (i = 0; i < paszLines->NumElements(); i++)
	{
		for (pc = paszLines->GetText(i); ; pc++)
		{
			if ((*pc == ' ') || (*pc == '\t') || (*pc == '\r') || (*pc == '\n') || (*pc == '\f') || (*pc == '\v') || (*pc == '\0'))
			{
				bBlank = true;
				if (*pc == '\0')
				{
					break;
				}
				continue;
			}
			if (bBlank && !szText.Empty())
			{
				szText.Append(' ');
			}
			bBlank = false;
			szText.Append(*pc);
		}
	}
	ulliHash = FNVHash64(szText.Text(), szText.Length());
	for (i = 0; i < 16; i++)
	{
		szHex[15 - i] = szDigits[(ulliHash >> (i * 4)) & 0xF];
	}
	szHex[16] = '\0';
	pszDest->Append(PAGE_DIAGRAM_PREFIX);
	pszDest->Append(szHex);
	szText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The flowchart as a diagram: a box for each node, keyed by its id, its
// label's lines each a label line in the text font; a flow line with a
// filled arrowhead for each edge.
//
//////////////////////////////////////////////////////////////////////////
void CPageDiagrams::MakeDiagram(CMermaidFlowchart* pcFlowchart, CDiagram* pcDest)
{
	SMermaidNode*	psNode;
	SMermaidEdge*	psEdge;
	size			i;

	for (i = 0; i < pcFlowchart->NumNodes(); i++)
	{
		psNode = pcFlowchart->GetNode(i);
		pcDest->AddLabelBox(psNode->szId.Text(), psNode->szLabel.Text());
	}
	for (i = 0; i < pcFlowchart->NumEdges(); i++)
	{
		psEdge = pcFlowchart->GetEdge(i);
		pcDest->AddLine(psEdge->uiFrom, psEdge->uiTo, DLS_Flow, DA_Triangle);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The flowchart laid out for the site's column, its direction turned if
// it doesn't fit, and written as an SVG into pszSVG: false if it doesn't
// fit even so (it is written all the same).
//
//////////////////////////////////////////////////////////////////////////
bool CPageDiagrams::DrawFlowchart(CMermaidFlowchart* pcFlowchart, CDiagramFonts* pcFonts, const char* szTitle, CChars* pszSVG)
{
	CDiagram	cDiagram;
	CSVGWriter	cWriter;
	bool		bFits;

	cDiagram.Init();
	MakeDiagram(pcFlowchart, &cDiagram);
	bFits = LayOut(&cDiagram, pcFonts, pcFlowchart->GetDirection(), true);
	cWriter.Init(DIAGRAM_UNITS_PER_EM);
	WriteDiagramSVG(&cDiagram, pcFonts, szTitle, &cWriter);
	pszSVG->Append(cWriter.GetText());
	cWriter.Kill();
	cDiagram.Kill();
	return bFits;
}


//////////////////////////////////////////////////////////////////////////
//
// A diagram laid out for the site's column in a mermaid direction,
// turned if it doesn't fit and bTurn: false if it doesn't fit even so.
//
//////////////////////////////////////////////////////////////////////////
bool CPageDiagrams::LayOut(CDiagram* pcDiagram, CDiagramFonts* pcFonts, EMermaidDirection eDirection, bool bTurn)
{
	static const EGraphDirection	aeDirections[] = { GD_TopToBottom, GD_BottomToTop, GD_LeftToRight, GD_RightToLeft };
	CDiagramLayout					cLayout;
	SDiagramBudget					sBudget;
	bool							bFits;

	sBudget.InitSite(aeDirections[eDirection], bTurn);
	cLayout.Init();
	bFits = cLayout.Layout(pcDiagram, pcFonts, &sBudget);
	cLayout.Kill();
	return bFits;
}


//////////////////////////////////////////////////////////////////////////
//
// The class diagram laid out for the site's column in its direction,
// bases above, and written as an SVG into pszSVG: false if it doesn't
// fit (it is written all the same).
//
//////////////////////////////////////////////////////////////////////////
bool CPageDiagrams::DrawClassDiagram(CMermaidClassDiagram* pcClasses, const char* szSubject, CDiagramFonts* pcFonts, const char* szTitle, CChars* pszSVG, CArrayInt* paiMinor)
{
	CDiagram	cDiagram;
	CSVGWriter	cWriter;
	bool		bFits;

	cDiagram.Init();
	MakeClassDiagram(pcClasses, szSubject, &cDiagram, paiMinor);
	bFits = LayOut(&cDiagram, pcFonts, pcClasses->GetDirection(), false);
	cWriter.Init(DIAGRAM_UNITS_PER_EM);
	WriteDiagramSVG(&cDiagram, pcFonts, szTitle, &cWriter);
	pszSVG->Append(cWriter.GetText());
	cWriter.Kill();
	cDiagram.Kill();
	return bFits;
}


//////////////////////////////////////////////////////////////////////////
//
// The class diagram as a diagram: a class box for each class, keyed by
// its name, its fields then its methods (the first class with members is
// the diagram's centre); a line for each relation.  A line to a base
// (a triangle at one end) runs from the base, so bases are laid out
// above, solid for inheritance and dashed for realisation; any other
// runs from the left class to the right, its ends' marks its arrowheads,
// solid (what a class holds) or dashed (what it uses).  A label that is
// a name, a field's or a function's, is in the small code font, any
// other in the small text font.  A box paiMinor lists (by its place)
// is drawn lighter, unless it is the centre.
//
//////////////////////////////////////////////////////////////////////////
void CPageDiagrams::MakeClassDiagram(CMermaidClassDiagram* pcClasses, const char* szSubject, CDiagram* pcDest, CArrayInt* paiMinor)
{
	static const EDiagramArrow	aeArrows[] = { DA_None, DA_HollowTriangle, DA_Diamond, DA_HollowDiamond, DA_Open };
	SMermaidClass*				psClass;
	SMermaidMember*				psMember;
	SMermaidRelation*			psRelation;
	SDiagramLine*				psLine;
	size						uiBox;
	size						uiLine;
	size						i;
	size						j;
	size						uiPass;
	size						uiCentre;
	const char*					szLabel;
	EDiagramBoxStyle			eStyle;

	uiCentre = FindCentre(pcClasses, szSubject);
	for (i = 0; i < pcClasses->NumClasses(); i++)
	{
		psClass = pcClasses->GetClass(i);
		eStyle = (i == uiCentre) ? DBS_Centre : DBS_Box;
		if ((eStyle == DBS_Box) && (paiMinor != NULL) && (paiMinor->Find((int)i) != ARRAY_ELEMENT_NOT_FOUND))
		{
			eStyle = DBS_Minor;
		}
		uiBox = pcDest->AddClassBox(psClass->szName.Text(), psClass->szName.Text(), psClass->szAnnotation.Text(), psClass->szAnnotation.Equals("abstract"), eStyle);
		for (uiPass = 0; uiPass < 2; uiPass++)
		{
			for (j = 0; j < psClass->asMembers.NumElements(); j++)
			{
				psMember = psClass->asMembers.Get(j);
				if (psMember->bMethod == (uiPass == 1))
				{
					pcDest->AddMember(uiBox, psMember->szText.Text(), psMember->bAbstract, NULL)->bUnderline = psMember->bStatic;
				}
			}
		}
	}

	for (i = 0; i < pcClasses->NumRelations(); i++)
	{
		psRelation = pcClasses->GetRelation(i);
		if (psRelation->eFromEnd == MCE_Triangle)
		{
			uiLine = pcDest->AddLine(psRelation->uiFrom, psRelation->uiTo, psRelation->bDashed ? DLS_Overrides : DLS_Base, DA_None, DA_HollowTriangle, psRelation->szLabel.Text());
		}
		else if (psRelation->eToEnd == MCE_Triangle)
		{
			uiLine = pcDest->AddLine(psRelation->uiTo, psRelation->uiFrom, psRelation->bDashed ? DLS_Overrides : DLS_Base, DA_None, DA_HollowTriangle, psRelation->szLabel.Text());
		}
		else
		{
			uiLine = pcDest->AddLine(psRelation->uiFrom, psRelation->uiTo, psRelation->bDashed ? DLS_Uses : DLS_Holds, aeArrows[psRelation->eToEnd], aeArrows[psRelation->eFromEnd], psRelation->szLabel.Text());
		}
		psLine = pcDest->GetLine(uiLine);
		szLabel = psRelation->szLabel.Text();
		j = 0;
		while (IsAsciiNameCharacter(szLabel[j]))
		{
			j++;
		}
		psLine->uiLabelFont = ((j > 0) && ((szLabel[j] == '\0') || (StringCompare(&szLabel[j], "()") == 0))) ? DF_CodeSmall : DF_TextSmall;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The class a diagram is around, its box the highlighted one: the class
// szSubject names if it is in the diagram, else the one with the most
// lines, of those the first with members, else the first of them.
// ARRAY_ELEMENT_NOT_FOUND if the diagram has no classes.
//
//////////////////////////////////////////////////////////////////////////
size CPageDiagrams::FindCentre(CMermaidClassDiagram* pcClasses, const char* szSubject)
{
	CArraySize			auiLines;
	SMermaidClass*		psClass;
	SMermaidRelation*	psRelation;
	size				uiCentre;
	size				uiBest;
	size				i;
	bool				bMembers;

	if (pcClasses->NumClasses() == 0)
	{
		return ARRAY_ELEMENT_NOT_FOUND;
	}
	for (i = 0; i < pcClasses->NumClasses(); i++)
	{
		if ((szSubject != NULL) && (*szSubject != '\0') && pcClasses->GetClass(i)->szName.Equals(szSubject))
		{
			return i;
		}
	}

	auiLines.Init();
	auiLines.Resize(pcClasses->NumClasses());
	auiLines.SetArrayValues(0);
	for (i = 0; i < pcClasses->NumRelations(); i++)
	{
		psRelation = pcClasses->GetRelation(i);
		(*auiLines.Get(psRelation->uiFrom))++;
		if (psRelation->uiTo != psRelation->uiFrom)
		{
			(*auiLines.Get(psRelation->uiTo))++;
		}
	}
	uiCentre = 0;
	uiBest = 0;
	bMembers = false;
	for (i = 0; i < pcClasses->NumClasses(); i++)
	{
		psClass = pcClasses->GetClass(i);
		if ((*auiLines.Get(i) > uiBest) || ((*auiLines.Get(i) == uiBest) && !bMembers && (psClass->asMembers.NumElements() > 0)))
		{
			uiCentre = i;
			uiBest = *auiLines.Get(i);
			bMembers = psClass->asMembers.NumElements() > 0;
		}
	}
	auiLines.Kill();
	return uiCentre;
}


//////////////////////////////////////////////////////////////////////////
//
// The class a page describes where pcCode is: on a class description
// (Name.md beside its Name.h), the class the last heading before it
// names, ## [`Class`] or ### [`Class::Member`]; else nothing (under the
// page's title, or on another page).
//
//////////////////////////////////////////////////////////////////////////
void CPageDiagrams::FindSubject(CMarkdownDocument* pcPage, CMarkdownBlock* pcCode, CChars* pszDest)
{
	CChars				szHeader;
	CChars				szHeading;
	CFileUtil			cFileUtil;
	CMarkdownBlock*		pcHeading;
	const char*			szName;
	size				uiLength;
	bool				bDescription;

	pszDest->Clear();
	szHeader.Init(pcPage->GetPage());
	bDescription = szHeader.EndsWith(".md");
	if (bDescription)
	{
		szHeader.RemoveFromEnd(3);
		szHeader.Append(".h");
		bDescription = cFileUtil.Exists(szHeader.Text());
	}
	szHeader.Kill();
	if (!bDescription)
	{
		return;
	}

	pcHeading = FindHeadingBefore(pcPage->GetRoot(), pcCode->miFirstLine, NULL);
	if ((pcHeading == NULL) || (pcHeading->miLevel < 2))
	{
		return;
	}
	szHeading.Init();
	pcHeading->GetText(&szHeading);
	szName = szHeading.Text();
	while ((*szName != '\0') && !IsAsciiNameCharacter(*szName))
	{
		szName++;
	}
	uiLength = 0;
	while (IsAsciiNameCharacter(szName[uiLength]))
	{
		uiLength++;
	}
	pszDest->Append(szName, uiLength);
	szHeading.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The last heading in pcParent's blocks, and theirs, that starts before
// iLine; pcLast if there is none.
//
//////////////////////////////////////////////////////////////////////////
CMarkdownBlock* CPageDiagrams::FindHeadingBefore(CMarkdownBlock* pcParent, int32 iLine, CMarkdownBlock* pcLast)
{
	CMarkdownBlock*	pcBlock;
	size			i;

	for (i = 0; i < pcParent->NumChildren(); i++)
	{
		pcBlock = pcParent->GetChild(i);
		if (pcBlock->miFirstLine >= iLine)
		{
			break;
		}
		if (pcBlock->meKind == MBK_Heading)
		{
			pcLast = pcBlock;
		}
		else
		{
			pcLast = FindHeadingBefore(pcBlock, iLine, pcLast);
		}
	}
	return pcLast;
}


//////////////////////////////////////////////////////////////////////////
//
// The SVG written to szFolder as szName.svg unless that file holds it
// already: true if it was written.
//
//////////////////////////////////////////////////////////////////////////
bool CPageDiagrams::WriteIfChanged(const char* szFolder, const char* szName, const char* szSVG)
{
	CFileUtil	cFileUtil;
	CTextFile	cFile;
	CChars		szFile;
	bool		bSame;
	bool		bWritten;

	szFile.Init(szFolder);
	cFileUtil.AppendToPath(&szFile, szName);
	szFile.Append(".svg");
	cFile.Init();
	bSame = cFile.Read(szFile.Text()) && (StringCompare(cFile.Text(), szSVG) == 0);
	cFile.Kill();
	bWritten = false;
	if (!bSame)
	{
		cFile.Init();
		cFile.mcText.AppendSubString(szSVG, (lsize)strlen(szSVG));
		bWritten = cFile.Write(szFile.Text());
		cFile.Kill();
	}
	szFile.Kill();
	return bWritten;
}


//////////////////////////////////////////////////////////////////////////
//
// The folder's diagram SVGs no page drew this run deleted: how many.
//
//////////////////////////////////////////////////////////////////////////
size CPageDiagrams::RemoveOthers(void)
{
	CFileUtil	cFileUtil;
	CArrayChars	aszFiles;
	CChars		szName;
	size		i;
	size		uiRemoved;

	aszFiles.Init();
	cFileUtil.FindFilesWithExtension(mszFolder.Text(), "svg", &aszFiles);
	uiRemoved = 0;
	for (i = 0; i < aszFiles.NumElements(); i++)
	{
		szName.Init(aszFiles.GetText(i));
		cFileUtil.RemovePath(&szName);
		cFileUtil.RemoveExtension(&szName);
		if (szName.StartsWith(PAGE_DIAGRAM_PREFIX) && (maszNames.FindInSorted(szName.Text()) == ARRAY_ELEMENT_NOT_FOUND))
		{
			if (cFileUtil.Delete(aszFiles.GetText(i)))
			{
				uiRemoved++;
			}
		}
		szName.Kill();
	}
	aszFiles.Kill();
	return uiRemoved;
}


size CPageDiagrams::NumDiagrams(void) const { return maszNames.NumElements(); }
size CPageDiagrams::NumWritten(void) const { return muiWritten; }
size CPageDiagrams::NumErrors(void) const { return muiErrors; }
