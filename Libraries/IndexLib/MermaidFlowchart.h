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
#ifndef __MERMAID_FLOWCHART_H__
#define __MERMAID_FLOWCHART_H__
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/ArrayChars.h"
#include "BaseLib/Chars.h"


//Which way a flowchart's arrows run.
enum EMermaidDirection
{
	MD_TopToBottom,
	MD_BottomToTop,
	MD_LeftToRight,
	MD_RightToLeft,
};


void SplitMermaidLines(const char* szText, CArrayChars* paszDest);


struct SMermaidNode
{
	CChars	szId;
	CChars	szLabel;  //Its text, a line feed for each <br>; its id if it has none.
};


struct SMermaidEdge
{
	size	uiFrom;
	size	uiTo;
};


typedef CArrayTemplate<SMermaidNode>	CArrayMermaidNodes;
typedef CArrayTemplate<SMermaidEdge>	CArrayMermaidEdges;


//A mermaid flowchart as the site's pages write one: "flowchart" or "graph" and a direction (LR, RL, TB, TD, BT), then
//statements of nodes (id, id["label"], id[label], id(label), id{label}) joined by --> edges, chained, a ; ending one
//if it likes; %% starts a comment; accTitle: names what it shows (Mermaid's accessible title).  Anything else (subgraphs, styles, other arrows, other diagrams) isn't read: the
//block stays its source.
//Design page: Docs/ide/design/code-model.md
class CMermaidFlowchart
{
protected:
	EMermaidDirection	meDirection;
	CChars				mszTitle;		//Its accTitle: line's text; empty if it has none.
	CArrayMermaidNodes	masNodes;
	CArrayMermaidEdges	masEdges;

public:
	void				Init(void);
	void				Kill(void);

	bool				Read(CArrayChars* paszLines);
	bool				Read(const char* szText);

	EMermaidDirection	GetDirection(void);
	const char*			GetTitle(void);
	size				NumNodes(void);
	SMermaidNode*		GetNode(size uiIndex);
	size				NumEdges(void);
	SMermaidEdge*		GetEdge(size uiIndex);
	size				FindNode(const char* szId, size uiLength);
	void				Print(CChars* pszDest);

protected:
	void				Clear(void);
	bool				ReadHeader(const char* szLine);
	bool				ReadStatement(const char* szLine);
	const char*			ReadNode(const char* szPos, size* puiNode);
	const char*			ReadLabel(const char* szPos, char cClose, CChars* pszLabel);
};


#endif // __MERMAID_FLOWCHART_H__

