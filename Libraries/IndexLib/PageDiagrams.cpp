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
	cFileUtil.TouchDir(szFolder);
	return mcFonts.LoadFolder(szFonts);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPageDiagrams::Kill(void)
{
	mcFonts.Kill();
	maszNames.Kill();
	mszFolder.Kill();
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
	DrawBlocks(szPage, cDocument.GetRoot(), &szHeading, pszErrors);
	szHeading.Kill();
	cDocument.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The mermaid blocks in a block's children and theirs (a list's items'
// too), in order, each knowing the last heading before it.
//
//////////////////////////////////////////////////////////////////////////
void CPageDiagrams::DrawBlocks(const char* szPage, CMarkdownBlock* pcParent, CChars* pszHeading, CChars* pszErrors)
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
			DrawBlock(szPage, pcBlock, pszHeading->Text(), pszErrors);
		}
		else
		{
			DrawBlocks(szPage, pcBlock, pszHeading, pszErrors);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// One mermaid block drawn and written, or its error.
//
//////////////////////////////////////////////////////////////////////////
void CPageDiagrams::DrawBlock(const char* szPage, CMarkdownBlock* pcCode, const char* szHeading, CChars* pszErrors)
{
	CChars					szName;
	CChars					szSVG;
	CChars					szTitle;
	CMermaidClassDiagram	cClasses;
	bool					bFits;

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
		bFits = DrawClassDiagram(pcCode->mpcClassDiagram, &mcFonts, szTitle.Text(), &szSVG);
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
bool CPageDiagrams::DrawClassDiagram(CMermaidClassDiagram* pcClasses, CDiagramFonts* pcFonts, const char* szTitle, CChars* pszSVG)
{
	CDiagram	cDiagram;
	CSVGWriter	cWriter;
	bool		bFits;

	cDiagram.Init();
	MakeClassDiagram(pcClasses, &cDiagram);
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
// other in the small text font.
//
//////////////////////////////////////////////////////////////////////////
void CPageDiagrams::MakeClassDiagram(CMermaidClassDiagram* pcClasses, CDiagram* pcDest)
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
	bool						bCentre;
	const char*					szLabel;

	bCentre = false;
	for (i = 0; i < pcClasses->NumClasses(); i++)
	{
		psClass = pcClasses->GetClass(i);
		uiBox = pcDest->AddClassBox(psClass->szName.Text(), psClass->szName.Text(), psClass->szAnnotation.Text(), psClass->szAnnotation.Equals("abstract"),
									(!bCentre && (psClass->asMembers.NumElements() > 0)) ? DBS_Centre : DBS_Box);
		bCentre |= psClass->asMembers.NumElements() > 0;
		for (uiPass = 0; uiPass < 2; uiPass++)
		{
			for (j = 0; j < psClass->asMembers.NumElements(); j++)
			{
				psMember = psClass->asMembers.Get(j);
				if (psMember->bMethod == (uiPass == 1))
				{
					pcDest->AddMember(uiBox, psMember->szText.Text(), psMember->bAbstract, NULL);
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
