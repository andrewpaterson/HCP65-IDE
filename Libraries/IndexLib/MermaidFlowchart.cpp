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
#include <ctype.h>
#include "BaseLib/StringHelper.h"
#include "MermaidFlowchart.h"


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CMermaidFlowchart::Init(void)
{
	meDirection = MD_TopToBottom;
	mszTitle.Init();
	masNodes.Init();
	masEdges.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CMermaidFlowchart::Kill(void)
{
	Clear();
	masEdges.Kill();
	masNodes.Kill();
	mszTitle.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CMermaidFlowchart::Clear(void)
{
	size	i;

	for (i = 0; i < masNodes.NumElements(); i++)
	{
		masNodes.Get(i)->szLabel.Kill();
		masNodes.Get(i)->szId.Kill();
	}
	masNodes.ReInit();
	masEdges.ReInit();
	mszTitle.Clear();
	meDirection = MD_TopToBottom;
}


EMermaidDirection CMermaidFlowchart::GetDirection(void) { return meDirection; }
const char* CMermaidFlowchart::GetTitle(void) { return mszTitle.Text(); }
size CMermaidFlowchart::NumNodes(void) { return masNodes.NumElements(); }
SMermaidNode* CMermaidFlowchart::GetNode(size uiIndex) { return masNodes.Get(uiIndex); }
size CMermaidFlowchart::NumEdges(void) { return masEdges.NumElements(); }
SMermaidEdge* CMermaidFlowchart::GetEdge(size uiIndex) { return masEdges.Get(uiIndex); }


//////////////////////////////////////////////////////////////////////////
//
// The flowchart in a block's lines.  False, and nothing read, if they
// aren't a flowchart this reads.
//
//////////////////////////////////////////////////////////////////////////
bool CMermaidFlowchart::Read(CArrayChars* paszLines)
{
	size		i;
	bool		bHeader;
	CChars		szLine;

	Clear();
	bHeader = false;
	for (i = 0; i < paszLines->NumElements(); i++)
	{
		szLine.Init(paszLines->GetText(i));
		szLine.StripWhitespace();
		if (szLine.Empty() || szLine.StartsWith("%%"))
		{
			szLine.Kill();
			continue;
		}
		if (bHeader && szLine.StartsWith("accTitle:"))
		{
			mszTitle.Set(szLine.Text() + 9);
			mszTitle.StripWhitespace();
			szLine.Kill();
			continue;
		}
		if (!(bHeader ? ReadStatement(szLine.Text()) : ReadHeader(szLine.Text())))
		{
			szLine.Kill();
			Clear();
			return false;
		}
		bHeader = true;
		szLine.Kill();
	}
	if (masNodes.NumElements() == 0)
	{
		Clear();
		return false;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The flowchart in szText, its lines split at line feeds.
//
//////////////////////////////////////////////////////////////////////////
bool CMermaidFlowchart::Read(const char* szText)
{
	CArrayChars	aszLines;
	bool		bRead;

	aszLines.Init();
	SplitMermaidLines(szText, &aszLines);
	bRead = Read(&aszLines);
	aszLines.Kill();
	return bRead;
}


//////////////////////////////////////////////////////////////////////////
//
// A mermaid block's text split at its line feeds into paszDest, as its
// fence's lines are given to a reader.
//
//////////////////////////////////////////////////////////////////////////
void SplitMermaidLines(const char* szText, CArrayChars* paszDest)
{
	const char*	szEnd;

	for (;;)
	{
		szEnd = strchr(szText, '\n');
		if (szEnd == NULL)
		{
			paszDest->Add(szText);
			break;
		}
		paszDest->Add(szText, 0, szEnd - szText);
		szText = szEnd + 1;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// "flowchart" or "graph", and a direction: top to bottom without one.
//
//////////////////////////////////////////////////////////////////////////
bool CMermaidFlowchart::ReadHeader(const char* szLine)
{
	CChars		szCopy;
	CArrayChars	aszWords;
	bool		bRead;
	const char*	szDirection;

	szCopy.Init(szLine);
	szCopy.Replace(';', ' ');
	aszWords.Init();
	aszWords.Split(szCopy.Text(), ' ');
	for (size i = aszWords.NumElements(); i > 0; i--)
	{
		if (aszWords.Get(i - 1)->Empty())
		{
			aszWords.Remove(i - 1);
		}
	}
	bRead = (aszWords.NumElements() >= 1) && (aszWords.NumElements() <= 2) && ((StringCompare(aszWords.GetText(0), "flowchart") == 0) || (StringCompare(aszWords.GetText(0), "graph") == 0));
	if (bRead && (aszWords.NumElements() == 2))
	{
		szDirection = aszWords.GetText(1);
		if ((StringCompare(szDirection, "TB") == 0) || (StringCompare(szDirection, "TD") == 0))
		{
			meDirection = MD_TopToBottom;
		}
		else if (StringCompare(szDirection, "BT") == 0)
		{
			meDirection = MD_BottomToTop;
		}
		else if (StringCompare(szDirection, "LR") == 0)
		{
			meDirection = MD_LeftToRight;
		}
		else if (StringCompare(szDirection, "RL") == 0)
		{
			meDirection = MD_RightToLeft;
		}
		else
		{
			bRead = false;
		}
	}
	aszWords.Kill();
	szCopy.Kill();
	return bRead;
}


//////////////////////////////////////////////////////////////////////////
//
// Nodes joined by --> edges: a --> b --> c is two edges.
//
//////////////////////////////////////////////////////////////////////////
bool CMermaidFlowchart::ReadStatement(const char* szLine)
{
	const char*		szPos;
	size			uiFrom;
	size			uiTo;
	SMermaidEdge*	psEdge;

	szPos = ReadNode(szLine, &uiFrom);
	if (szPos == NULL)
	{
		return false;
	}
	for (;;)
	{
		while (*szPos == ' ' || *szPos == '\t')
		{
			szPos++;
		}
		if ((*szPos == '\0') || ((*szPos == ';') && (szPos[1] == '\0')))
		{
			return true;
		}
		if (strncmp(szPos, "-->", 3) != 0)
		{
			return false;
		}
		szPos += 3;
		while (*szPos == ' ' || *szPos == '\t')
		{
			szPos++;
		}
		szPos = ReadNode(szPos, &uiTo);
		if (szPos == NULL)
		{
			return false;
		}
		psEdge = masEdges.Add();
		psEdge->uiFrom = uiFrom;
		psEdge->uiTo = uiTo;
		uiFrom = uiTo;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A node's id and, if it has one, its shape and label: the node is added
// the first time its id is seen, and a label given later replaces the
// one it had.  NULL if there's no node at szPos.
//
//////////////////////////////////////////////////////////////////////////
const char* CMermaidFlowchart::ReadNode(const char* szPos, size* puiNode)
{
	const char*		szId;
	size			uiLength;
	size			uiNode;
	SMermaidNode*	psNode;
	CChars			szLabel;
	char			cClose;
	bool			bLabel;

	szId = szPos;
	while (isalnum((unsigned char)*szPos) || (*szPos == '_'))
	{
		szPos++;
	}
	uiLength = szPos - szId;
	if (uiLength == 0)
	{
		return NULL;
	}

	szLabel.Init();
	bLabel = false;
	cClose = '\0';
	if (*szPos == '[')
	{
		cClose = ']';
	}
	else if (*szPos == '(')
	{
		cClose = ')';
	}
	else if (*szPos == '{')
	{
		cClose = '}';
	}
	if (cClose != '\0')
	{
		szPos = ReadLabel(szPos + 1, cClose, &szLabel);
		if (szPos == NULL)
		{
			szLabel.Kill();
			return NULL;
		}
		bLabel = true;
	}

	uiNode = FindNode(szId, uiLength);
	if (uiNode == masNodes.NumElements())
	{
		psNode = masNodes.Add();
		psNode->szId.Init(szId, 0, uiLength);
		psNode->szLabel.Init();
		psNode->szLabel.Append(&psNode->szId);
	}
	psNode = masNodes.Get(uiNode);
	if (bLabel)
	{
		psNode->szLabel.Set(&szLabel);
	}
	szLabel.Kill();
	*puiNode = uiNode;
	return szPos;
}


//////////////////////////////////////////////////////////////////////////
//
// A label up to cClose, in quotes or not, <br> (<br/>, <br />) a line
// feed.  Where it ends, after cClose; NULL if it doesn't.
//
//////////////////////////////////////////////////////////////////////////
const char* CMermaidFlowchart::ReadLabel(const char* szPos, char cClose, CChars* pszLabel)
{
	const char*	szEnd;
	bool		bQuoted;

	bQuoted = (*szPos == '"');
	if (bQuoted)
	{
		szPos++;
		szEnd = strchr(szPos, '"');
		if ((szEnd == NULL) || (szEnd[1] != cClose))
		{
			return NULL;
		}
	}
	else
	{
		szEnd = strchr(szPos, cClose);
		if (szEnd == NULL)
		{
			return NULL;
		}
	}
	pszLabel->Append(szPos, (int)(szEnd - szPos));
	pszLabel->Replace("<br />", "\n");
	pszLabel->Replace("<br/>", "\n");
	pszLabel->Replace("<br>", "\n");
	pszLabel->StripWhitespace();
	return szEnd + (bQuoted ? 2 : 1);
}


//////////////////////////////////////////////////////////////////////////
//
// The node with the id, NumNodes if there's none.
//
//////////////////////////////////////////////////////////////////////////
size CMermaidFlowchart::FindNode(const char* szId, size uiLength)
{
	size			i;
	SMermaidNode*	psNode;

	for (i = 0; i < masNodes.NumElements(); i++)
	{
		psNode = masNodes.Get(i);
		if ((psNode->szId.Length() == uiLength) && (strncmp(psNode->szId.Text(), szId, uiLength) == 0))
		{
			return i;
		}
	}
	return masNodes.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
// The direction, each node (its id and label, a line feed as |) and each
// edge, for tests.
//
//////////////////////////////////////////////////////////////////////////
void CMermaidFlowchart::Print(CChars* pszDest)
{
	static const char*	aszDirections[] = { "TB", "BT", "LR", "RL" };
	size				i;
	CChars				szLabel;

	pszDest->Append("flowchart ");
	pszDest->Append(aszDirections[meDirection]);
	pszDest->AppendNewLine();
	if (!mszTitle.Empty())
	{
		pszDest->Append("  accTitle: ");
		pszDest->Append(&mszTitle);
		pszDest->AppendNewLine();
	}
	for (i = 0; i < masNodes.NumElements(); i++)
	{
		szLabel.Init(&masNodes.Get(i)->szLabel);
		szLabel.Replace('\n', '|');
		pszDest->Append("  ");
		pszDest->Append(&masNodes.Get(i)->szId);
		pszDest->Append(" \"");
		pszDest->Append(&szLabel);
		pszDest->Append("\"");
		pszDest->AppendNewLine();
		szLabel.Kill();
	}
	for (i = 0; i < masEdges.NumElements(); i++)
	{
		pszDest->Append("  ");
		pszDest->Append(&masNodes.Get(masEdges.Get(i)->uiFrom)->szId);
		pszDest->Append(" --> ");
		pszDest->Append(&masNodes.Get(masEdges.Get(i)->uiTo)->szId);
		pszDest->AppendNewLine();
	}
}

