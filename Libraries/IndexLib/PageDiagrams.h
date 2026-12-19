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
#ifndef __PAGE_DIAGRAMS_H__
#define __PAGE_DIAGRAMS_H__
#include "BaseLib/ArrayChars.h"
#include "BaseLib/Chars.h"
#include "SupportLib/Diagram.h"
#include "SupportLib/DiagramFonts.h"
#include "MarkdownDocument.h"
#include "MermaidFlowchart.h"
#include "MermaidClassDiagram.h"


#define PAGE_DIAGRAM_PREFIX		"diagram-"


//The website's diagrams: each mermaid flowchart and class diagram in a page drawn as an SVG for its column.  A
//flowchart is read by CMermaidFlowchart, made a CDiagram (each node a box of its label's lines, each edge a flow
//line) and laid out to the site's width (CDiagramLayout, turned if its direction doesn't fit); a class diagram is
//read by CMermaidClassDiagram, made a CDiagram of class boxes and UML's lines (MakeClassDiagram), and laid out bases
//above, never turned.  Each is written in a folder as diagram-<hash>.svg, the hash of the block's text with its
//blanks made single spaces (GetName): the site's build finds a fence's picture from the fence's text alone.  A file
//is written only when what it holds changes.  A mermaid block that isn't one it reads is an error, "<page>:<line>:1:
//error: ...", a class diagram's at the line breaking its rules.  Its accTitle:, else the heading it is under, is the
//SVG's title.  A class diagram's highlighted box is its subject's: in a class description, the class whose section it
//is in, else the class with the most lines (FindCentre).
//Design page: Docs/ide/design/code-model.md
class CPageDiagrams
{
protected:
	CDiagramFonts	mcFonts;
	CChars			mszFolder;
	CArrayChars		maszNames;		//The diagrams drawn, by their names.
	size			muiWritten;		//Of them, those whose files changed.
	size			muiErrors;

public:
	bool		Init(const char* szFolder, const char* szFonts);
	void		Kill(void);

	void		DrawPage(const char* szPage, const char* szText, CChars* pszErrors);
	size		RemoveOthers(void);

	size		NumDiagrams(void) const;
	size		NumWritten(void) const;
	size		NumErrors(void) const;

	static void	GetName(CArrayChars* paszLines, CChars* pszDest);
	static void	MakeDiagram(CMermaidFlowchart* pcFlowchart, CDiagram* pcDest);
	static bool	DrawFlowchart(CMermaidFlowchart* pcFlowchart, CDiagramFonts* pcFonts, const char* szTitle, CChars* pszSVG);
	static void	MakeClassDiagram(CMermaidClassDiagram* pcClasses, const char* szSubject, CDiagram* pcDest);
	static bool	DrawClassDiagram(CMermaidClassDiagram* pcClasses, const char* szSubject, CDiagramFonts* pcFonts, const char* szTitle, CChars* pszSVG);
	static size	FindCentre(CMermaidClassDiagram* pcClasses, const char* szSubject);
	static void	FindSubject(CMarkdownDocument* pcPage, CMarkdownBlock* pcCode, CChars* pszDest);
	static bool	LayOut(CDiagram* pcDiagram, CDiagramFonts* pcFonts, EMermaidDirection eDirection, bool bTurn);
	static bool	WriteIfChanged(const char* szFolder, const char* szName, const char* szSVG);

protected:
	void		DrawBlocks(CMarkdownDocument* pcPage, CMarkdownBlock* pcParent, CChars* pszHeading, CChars* pszErrors);
	void		DrawBlock(CMarkdownDocument* pcPage, CMarkdownBlock* pcCode, const char* szHeading, CChars* pszErrors);

	static CMarkdownBlock*	FindHeadingBefore(CMarkdownBlock* pcParent, int32 iLine, CMarkdownBlock* pcLast);
};


#endif // __PAGE_DIAGRAMS_H__
