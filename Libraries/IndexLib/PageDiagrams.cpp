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
	CChars	szName;
	CChars	szSVG;
	CChars	szTitle;

	if (pcCode->mpcFlowchart == NULL)
	{
		pszErrors->Append(szPage)->Append(':')->Append(pcCode->miFirstLine + 1)->Append(":1: error: a mermaid block the site can't draw: only a flowchart of nodes and --> edges is read");
		pszErrors->AppendNewLine();
		muiErrors++;
		return;
	}

	szTitle.Init(pcCode->mpcFlowchart->GetTitle());
	if (szTitle.Empty())
	{
		szTitle.Set(szHeading);
	}
	szSVG.Init();
	if (!DrawFlowchart(pcCode->mpcFlowchart, &mcFonts, szTitle.Text(), &szSVG))
	{
		pszErrors->Append(szPage)->Append(':')->Append(pcCode->miFirstLine + 1)->Append(":1: warning: the flowchart is wider than the site's column even turned: it is shrunk to fit");
		pszErrors->AppendNewLine();
	}
	szName.Init();
	GetName(&pcCode->maszLines, &szName);
	if (maszNames.FindInSorted(szName.Text()) == ARRAY_ELEMENT_NOT_FOUND)
	{
		maszNames.InsertIntoSorted(&szName);
		if (WriteIfChanged(szName.Text(), szSVG.Text()))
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
	CArrayChars		aszLines;
	size			uiBox;
	size			i;
	size			j;

	for (i = 0; i < pcFlowchart->NumNodes(); i++)
	{
		psNode = pcFlowchart->GetNode(i);
		uiBox = pcDest->AddBox(psNode->szId.Text(), DBS_Box);
		aszLines.Init();
		psNode->szLabel.Split(&aszLines, '\n');
		for (j = 0; j < aszLines.NumElements(); j++)
		{
			pcDest->AddText(uiBox, aszLines.GetText(j), DF_Text, DTK_Label);
		}
		aszLines.Kill();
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
	static const EGraphDirection	aeDirections[] = { GD_TopToBottom, GD_BottomToTop, GD_LeftToRight, GD_RightToLeft };
	CDiagram						cDiagram;
	CDiagramLayout					cLayout;
	CSVGWriter						cWriter;
	SDiagramBudget					sBudget;
	bool							bFits;

	cDiagram.Init();
	MakeDiagram(pcFlowchart, &cDiagram);
	sBudget.iWidth = DIAGRAM_SITE_WIDTH;
	sBudget.iHeight = 0;
	sBudget.eDirection = aeDirections[pcFlowchart->GetDirection()];
	sBudget.bTurn = true;
	cLayout.Init();
	bFits = cLayout.Layout(&cDiagram, pcFonts, &sBudget);
	cWriter.Init(DIAGRAM_UNITS_PER_EM);
	WriteDiagramSVG(&cDiagram, pcFonts, szTitle, &cWriter);
	pszSVG->Append(cWriter.GetText());
	cWriter.Kill();
	cLayout.Kill();
	cDiagram.Kill();
	return bFits;
}


//////////////////////////////////////////////////////////////////////////
//
// The SVG written to the folder as szName.svg unless that file holds it
// already: true if it was written.
//
//////////////////////////////////////////////////////////////////////////
bool CPageDiagrams::WriteIfChanged(const char* szName, const char* szSVG)
{
	CFileUtil	cFileUtil;
	CTextFile	cFile;
	CChars		szFile;
	bool		bSame;
	bool		bWritten;

	szFile.Init(&mszFolder);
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
