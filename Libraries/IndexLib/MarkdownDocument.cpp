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
#include "BaseLib/ConstructorCall.h"
#include "BaseLib/PointerFunctions.h"
#include "MarkdownDocument.h"


//The kinds' names, as Print writes them, in EMarkdownBlockKind's order.
static const char*	gaszMarkdownBlockKinds[] =
{
	"document",
	"heading",
	"paragraph",
	"bullet-list",
	"ordered-list",
	"item",
	"table",
	"html-table",
	"row",
	"cell",
	"code",
	"quote",
	"admonition",
	"collapsible",
	"image",
	"rule",
	"html",
};


//The link kinds' names, in EMarkdownLinkKind's order.
static const char*	gaszMarkdownLinkKinds[] =
{
	"reference",
	"page",
	"anchor",
	"external",
	"image",
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMarkdownBlock::Init(EMarkdownBlockKind eKind, int iFirstLine, int iLastLine)
{
	meKind = eKind;
	miFirstLine = iFirstLine;
	miLastLine = iLastLine;
	miLevel = 0;
	miStart = 1;
	miColumnSpan = 1;
	miRowSpan = 1;
	mbHeader = false;
	mbOpen = false;
	mbNoCheck = false;
	mszId.Init();
	mszType.Init();
	mszTitle.Init();
	mszLanguage.Init();
	mszAlt.Init();
	mszPath.Init();
	mszFile.Init();
	maszLines.Init();
	mpcFlowchart = NULL;
	mpcClassDiagram = NULL;
	masRuns.Init();
	mapcChildren.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMarkdownBlock::Kill(void)
{
	size			i;
	CMarkdownBlock*	pcChild;

	for (i = 0; i < mapcChildren.NumElements(); i++)
	{
		pcChild = mapcChildren.GetPtr(i);
		SafeKill(pcChild);
	}
	mapcChildren.Kill();
	for (i = 0; i < masRuns.NumElements(); i++)
	{
		masRuns.Get(i)->szText.Kill();
	}
	masRuns.Kill();
	SafeKill(mpcFlowchart);
	SafeKill(mpcClassDiagram);
	maszLines.Kill();
	mszFile.Kill();
	mszPath.Kill();
	mszAlt.Kill();
	mszLanguage.Kill();
	mszTitle.Kill();
	mszType.Kill();
	mszId.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CMarkdownBlock* CMarkdownBlock::AddChild(EMarkdownBlockKind eKind, int iFirstLine, int iLastLine)
{
	CMarkdownBlock*	pcChild;

	pcChild = NewMalloc<CMarkdownBlock>();
	pcChild->Init(eKind, iFirstLine, iLastLine);
	mapcChildren.Add(pcChild);
	return pcChild;
}


//////////////////////////////////////////////////////////////////////////
//
// Text in a style, joined to the last run if that is in the same style
// and link.
//
//////////////////////////////////////////////////////////////////////////
SMarkdownRun* CMarkdownBlock::AddText(const char* szText, int iLength, int iStyle, int iLink)
{
	SMarkdownRun*	psRun;

	psRun = masRuns.Tail();
	if ((psRun == NULL) || (psRun->eKind != MRK_Text) || (psRun->iStyle != iStyle) || (psRun->iLink != iLink))
	{
		psRun = masRuns.Add();
		psRun->eKind = MRK_Text;
		psRun->iStyle = iStyle;
		psRun->iLink = iLink;
		psRun->szText.Init();
	}
	psRun->szText.AppendSubString(szText, iLength);
	return psRun;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SMarkdownRun* CMarkdownBlock::AddLineBreak(int iLink)
{
	SMarkdownRun*	psRun;

	psRun = masRuns.Add();
	psRun->eKind = MRK_LineBreak;
	psRun->iStyle = 0;
	psRun->iLink = iLink;
	psRun->szText.Init();
	return psRun;
}


//////////////////////////////////////////////////////////////////////////
//
// The runs without the white space at their start and end (not in code),
// and without empty text runs (but a link's: an image with no alt).
//
//////////////////////////////////////////////////////////////////////////
void CMarkdownBlock::TrimRuns(void)
{
	SMarkdownRun*	psRun;
	size			i;
	size			uiStart;

	psRun = masRuns.SafeGet(0);
	if (psRun && (psRun->eKind == MRK_Text) && !(psRun->iStyle & MTS_Code))
	{
		for (uiStart = 0; (uiStart < psRun->szText.Length()) && (psRun->szText.GetChar(uiStart) == ' '); uiStart++)
		{
		}
		psRun->szText.RemoveFromStart(uiStart);
	}
	psRun = masRuns.Tail();
	if (psRun && (psRun->eKind == MRK_Text) && !(psRun->iStyle & MTS_Code))
	{
		while (psRun->szText.EndsWith(' '))
		{
			psRun->szText.RemoveFromEnd(1);
		}
	}
	for (i = masRuns.NumElements(); i > 0; i--)
	{
		psRun = masRuns.Get(i - 1);
		if ((psRun->eKind == MRK_Text) && psRun->szText.Empty() && (psRun->iLink < 0))
		{
			psRun->szText.Kill();
			masRuns.RemoveAt(i - 1, true);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The runs' text, a line break as a space.
//
//////////////////////////////////////////////////////////////////////////
void CMarkdownBlock::GetText(CChars* pszDest)
{
	size			i;
	SMarkdownRun*	psRun;

	for (i = 0; i < masRuns.NumElements(); i++)
	{
		psRun = masRuns.Get(i);
		if (psRun->eKind == MRK_LineBreak)
		{
			pszDest->Append(' ');
		}
		else
		{
			pszDest->Append(psRun->szText);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether its children are blocks of the page (a list item, a quote, an
// admonition, a collapsible, the document).
//
//////////////////////////////////////////////////////////////////////////
bool CMarkdownBlock::IsContainer(void) const
{
	return (meKind == MBK_Document) || (meKind == MBK_ListItem) || (meKind == MBK_Quote) || (meKind == MBK_Admonition) || (meKind == MBK_Collapsible);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CMarkdownBlock::GetKindName(EMarkdownBlockKind eKind)
{
	return gaszMarkdownBlockKinds[eKind];
}


size CMarkdownBlock::NumChildren(void) const { return mapcChildren.NumElements(); }
CMarkdownBlock* CMarkdownBlock::GetChild(size uiIndex) { return mapcChildren.GetPtr(uiIndex); }
size CMarkdownBlock::NumRuns(void) const { return masRuns.NumElements(); }
SMarkdownRun* CMarkdownBlock::GetRun(size uiIndex) { return masRuns.Get(uiIndex); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMarkdownDocument::Init(void)
{
	mcRoot.Init(MBK_Document, 0, -1);
	masLinks.Init();
	masErrors.Init();
	mszPage.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMarkdownDocument::Kill(void)
{
	size					i;
	SMarkdownLinkTarget*	psLink;

	mszPage.Kill();
	for (i = 0; i < masErrors.NumElements(); i++)
	{
		masErrors.Get(i)->szMessage.Kill();
	}
	masErrors.Kill();
	for (i = 0; i < masLinks.NumElements(); i++)
	{
		psLink = masLinks.Get(i);
		psLink->szMessage.Kill();
		psLink->szAnchor.Kill();
		psLink->szFile.Kill();
		psLink->szTarget.Kill();
	}
	masLinks.Kill();
	mcRoot.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Emptied, for a page to be parsed into it.
//
//////////////////////////////////////////////////////////////////////////
void CMarkdownDocument::Clear(const char* szPage)
{
	Kill();
	Init();
	mszPage.Set(szPage ? szPage : "");
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SMarkdownLinkTarget* CMarkdownDocument::AddLink(EMarkdownLinkKind eKind, int iLine, const char* szTarget, int iTargetLength)
{
	SMarkdownLinkTarget*	psLink;

	psLink = masLinks.Add();
	psLink->eKind = eKind;
	psLink->iLine = iLine;
	psLink->szTarget.Init();
	psLink->szTarget.AppendSubString(szTarget, iTargetLength);
	psLink->szFile.Init();
	psLink->szAnchor.Init();
	psLink->bFound = false;
	psLink->eReference = MR_NotResolved;
	psLink->psSymbol = NULL;
	psLink->iSymbolKind = -1;
	psLink->iTargetLine = 0;
	psLink->szMessage.Init();
	return psLink;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMarkdownDocument::AddError(int iLine, const char* szMessage, const char* szDetail)
{
	SMarkdownError*	psError;

	psError = masErrors.Add();
	psError->iLine = iLine;
	psError->szMessage.Init(szMessage);
	if (szDetail)
	{
		psError->szMessage.Append(szDetail);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The heading whose anchor is szId, NULL if none is.
//
//////////////////////////////////////////////////////////////////////////
CMarkdownBlock* CMarkdownDocument::FindHeading(const char* szId)
{
	return FindHeading(&mcRoot, szId);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CMarkdownBlock* CMarkdownDocument::FindHeading(CMarkdownBlock* pcBlock, const char* szId)
{
	size			i;
	CMarkdownBlock*	pcFound;

	if ((pcBlock->meKind == MBK_Heading) && pcBlock->mszId.Equals(szId))
	{
		return pcBlock;
	}
	for (i = 0; i < pcBlock->NumChildren(); i++)
	{
		pcFound = FindHeading(pcBlock->GetChild(i), szId);
		if (pcFound)
		{
			return pcFound;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The innermost block whose lines hold iLine, NULL if none's do.
//
//////////////////////////////////////////////////////////////////////////
CMarkdownBlock* CMarkdownDocument::FindBlockAtLine(int iLine)
{
	size			i;
	CMarkdownBlock*	pcFound;

	for (i = 0; i < mcRoot.NumChildren(); i++)
	{
		pcFound = FindBlockAtLine(mcRoot.GetChild(i), iLine);
		if (pcFound)
		{
			return pcFound;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CMarkdownBlock* CMarkdownDocument::FindBlockAtLine(CMarkdownBlock* pcBlock, int iLine)
{
	size			i;
	CMarkdownBlock*	pcFound;

	if ((iLine < pcBlock->miFirstLine) || (iLine > pcBlock->miLastLine))
	{
		return NULL;
	}
	for (i = 0; i < pcBlock->NumChildren(); i++)
	{
		pcFound = FindBlockAtLine(pcBlock->GetChild(i), iLine);
		if (pcFound)
		{
			return pcFound;
		}
	}
	return pcBlock;
}


//////////////////////////////////////////////////////////////////////////
//
// The blocks one a line, indented by depth, with what their kind has
// (code and HTML lines after "| "), their runs ("text" with its styles
// and link before it), then the links and the errors.  For tests and
// dumps.
//
//////////////////////////////////////////////////////////////////////////
void CMarkdownDocument::Print(CChars* pszDest)
{
	size	i;

	for (i = 0; i < mcRoot.NumChildren(); i++)
	{
		PrintBlock(mcRoot.GetChild(i), 0, pszDest);
	}
	for (i = 0; i < masLinks.NumElements(); i++)
	{
		pszDest->Append("link ");
		pszDest->Append((int)i);
		pszDest->Append(' ');
		PrintLink(masLinks.Get(i), pszDest);
		pszDest->AppendNewLine();
	}
	for (i = 0; i < masErrors.NumElements(); i++)
	{
		pszDest->Append("error ");
		pszDest->Append(masErrors.Get(i)->iLine);
		pszDest->Append(": ");
		pszDest->Append(masErrors.Get(i)->szMessage);
		pszDest->AppendNewLine();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMarkdownDocument::PrintBlock(CMarkdownBlock* pcBlock, int iDepth, CChars* pszDest)
{
	size	i;

	pszDest->Append(' ', iDepth * 2);
	pszDest->Append(CMarkdownBlock::GetKindName(pcBlock->meKind));
	pszDest->Append(' ');
	pszDest->Append(pcBlock->miFirstLine);
	pszDest->Append('-');
	pszDest->Append(pcBlock->miLastLine);
	switch (pcBlock->meKind)
	{
	case MBK_Heading:
		pszDest->Append(" h");
		pszDest->Append(pcBlock->miLevel);
		pszDest->Append(" #");
		pszDest->Append(pcBlock->mszId);
		break;
	case MBK_OrderedList:
		pszDest->Append(" start ");
		pszDest->Append(pcBlock->miStart);
		break;
	case MBK_TableRow:
	case MBK_TableCell:
		if (pcBlock->mbHeader)
		{
			pszDest->Append(" header");
		}
		if (pcBlock->miColumnSpan != 1)
		{
			pszDest->Append(" colspan ");
			pszDest->Append(pcBlock->miColumnSpan);
		}
		if (pcBlock->miRowSpan != 1)
		{
			pszDest->Append(" rowspan ");
			pszDest->Append(pcBlock->miRowSpan);
		}
		break;
	case MBK_Code:
		pszDest->Append(" \"");
		pszDest->Append(pcBlock->mszLanguage);
		pszDest->Append('"');
		if (pcBlock->mbNoCheck)
		{
			pszDest->Append(" no-check");
		}
		if (pcBlock->mpcFlowchart != NULL)
		{
			pszDest->Append(" flowchart");
		}
		if (pcBlock->mpcClassDiagram != NULL)
		{
			pszDest->Append(" classDiagram");
		}
		break;
	case MBK_Admonition:
	case MBK_Collapsible:
		pszDest->Append(' ');
		pszDest->Append(pcBlock->mszType);
		pszDest->Append(" \"");
		pszDest->Append(pcBlock->mszTitle);
		pszDest->Append('"');
		if (pcBlock->meKind == MBK_Collapsible)
		{
			pszDest->Append(pcBlock->mbOpen ? " open" : " closed");
		}
		break;
	case MBK_Image:
		pszDest->Append(" \"");
		pszDest->Append(pcBlock->mszAlt);
		pszDest->Append("\" ");
		pszDest->Append(pcBlock->mszPath);
		pszDest->Append(pcBlock->mszFile.Empty() ? " missing" : " found");
		break;
	default:
		break;
	}
	pszDest->AppendNewLine();
	for (i = 0; i < pcBlock->maszLines.NumElements(); i++)
	{
		pszDest->Append(' ', iDepth * 2 + 2);
		pszDest->Append("| ");
		pszDest->Append(pcBlock->maszLines.GetText(i));
		pszDest->AppendNewLine();
	}
	PrintRuns(pcBlock, iDepth + 1, pszDest);
	for (i = 0; i < pcBlock->NumChildren(); i++)
	{
		PrintBlock(pcBlock->GetChild(i), iDepth + 1, pszDest);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMarkdownDocument::PrintRuns(CMarkdownBlock* pcBlock, int iDepth, CChars* pszDest)
{
	size			i;
	SMarkdownRun*	psRun;

	for (i = 0; i < pcBlock->NumRuns(); i++)
	{
		psRun = pcBlock->GetRun(i);
		pszDest->Append(' ', iDepth * 2);
		if (psRun->eKind == MRK_LineBreak)
		{
			pszDest->Append("<br>");
		}
		else
		{
			if (psRun->iStyle & MTS_Bold)
			{
				pszDest->Append("bold ");
			}
			if (psRun->iStyle & MTS_Italic)
			{
				pszDest->Append("italic ");
			}
			if (psRun->iStyle & MTS_Code)
			{
				pszDest->Append("code ");
			}
			if (psRun->iStyle & MTS_Superscript)
			{
				pszDest->Append("sup ");
			}
			pszDest->Append('"');
			pszDest->Append(psRun->szText);
			pszDest->Append('"');
		}
		if (psRun->iLink >= 0)
		{
			pszDest->Append(" link ");
			pszDest->Append(psRun->iLink);
		}
		pszDest->AppendNewLine();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A link's kind, line and target, then what it was found to be: a file
// by its name only, so the print is the same on every machine.
//
//////////////////////////////////////////////////////////////////////////
void CMarkdownDocument::PrintLink(SMarkdownLinkTarget* psLink, CChars* pszDest)
{
	size	uiSlash;

	pszDest->Append(gaszMarkdownLinkKinds[psLink->eKind]);
	pszDest->Append(' ');
	pszDest->Append(psLink->iLine);
	pszDest->Append(' ');
	pszDest->Append(psLink->szTarget);
	switch (psLink->eKind)
	{
	case MLK_Reference:
		if (psLink->eReference == MR_Link)
		{
			pszDest->Append(" -> ");
			pszDest->Append(psLink->szFile);
			pszDest->Append(':');
			pszDest->Append(psLink->iTargetLine);
		}
		else if (psLink->eReference == MR_Error)
		{
			pszDest->Append(" error");
		}
		break;
	case MLK_Page:
	case MLK_Image:
		if (psLink->bFound)
		{
			uiSlash = psLink->szFile.FindFromEnd(FILE_SEPARATOR[0]);
			pszDest->Append(" -> ");
			pszDest->Append(psLink->szFile.Text((uiSlash == ARRAY_ELEMENT_NOT_FOUND) ? 0 : uiSlash + 1));
		}
		else
		{
			pszDest->Append(" missing");
		}
		if (!psLink->szAnchor.Empty())
		{
			pszDest->Append(" #");
			pszDest->Append(psLink->szAnchor);
		}
		break;
	default:
		break;
	}
}


CMarkdownBlock* CMarkdownDocument::GetRoot(void) { return &mcRoot; }
const char* CMarkdownDocument::GetPage(void) { return mszPage.Text(); }
size CMarkdownDocument::NumLinks(void) const { return masLinks.NumElements(); }
SMarkdownLinkTarget* CMarkdownDocument::GetLink(size uiIndex) { return masLinks.Get(uiIndex); }
size CMarkdownDocument::NumErrors(void) const { return masErrors.NumElements(); }
SMarkdownError* CMarkdownDocument::GetError(size uiIndex) { return masErrors.Get(uiIndex); }

