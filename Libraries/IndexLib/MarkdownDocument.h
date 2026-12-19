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
#ifndef __MARKDOWN_DOCUMENT_H__
#define __MARKDOWN_DOCUMENT_H__
#include "MermaidFlowchart.h"
#include "MermaidClassDiagram.h"
#include "BaseLib/Chars.h"
#include "BaseLib/ArrayChars.h"
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/ArrayTemplatePtr.h"
#include "SymbolTable.h"


//What a block of a page is.
enum EMarkdownBlockKind
{
	MBK_Document,		//The page: its blocks are its children.
	MBK_Heading,		//# to ######: miLevel, mszId (its anchor), its runs.
	MBK_Paragraph,		//Its runs.
	MBK_BulletList,		//Its items are its children.
	MBK_OrderedList,	//miStart, the first item's number; its items are its children.
	MBK_ListItem,		//Its blocks are its children.
	MBK_Table,			//A pipe table: its rows are its children, the heading row first.
	MBK_HtmlTable,		//A raw <table>: its rows are its children.
	MBK_TableRow,		//mbHeader for a heading row; its cells are its children.
	MBK_TableCell,		//Its runs; mbHeader (a heading row's cell, a <th>), miColumnSpan and miRowSpan.
	MBK_Code,			//A fenced or indented block: mszLanguage ("asm", "mermaid", "" for none), maszLines, mbNoCheck, mpcFlowchart, mpcClassDiagram.
	MBK_Quote,			//> lines: its blocks are its children.
	MBK_Admonition,		//!!! type "title": mszType, mszTitle; its blocks are its children.
	MBK_Collapsible,	//??? type "title" (closed) or ???+ (mbOpen): mszType, mszTitle; its blocks are its children.
	MBK_Image,			//A paragraph that is only ![alt](path): mszAlt, mszPath, mszFile.
	MBK_Rule,			//---, *** or ___.
	MBK_Html,			//Raw HTML shown as its source: maszLines.
};


//A run's style, or'd together.
#define MTS_Bold			0x01
#define MTS_Italic			0x02
#define MTS_Code			0x04
#define MTS_Superscript		0x08


enum EMarkdownRunKind
{
	MRK_Text,
	MRK_LineBreak,		//<br>, or two spaces at the end of a line.
};


//A piece of a block's text in one style.  Soft line breaks are spaces, entities are their characters (UTF-8).
struct SMarkdownRun
{
	EMarkdownRunKind	eKind;
	int					iStyle;		//MTS_ flags.
	int					iLink;		//The document's link it is part of, -1 for none.
	CChars				szText;
};


typedef CArrayTemplate<SMarkdownRun>	CArrayMarkdownRuns;


enum EMarkdownLinkKind
{
	MLK_Reference,		//[`Name`]: a reference to code.
	MLK_Page,			//[text](../ide/editor.md#tabs): another page or file of the site.
	MLK_Anchor,			//[text](#tabs): a place in the same page.
	MLK_External,		//[text](https://...), <https://...>: another website.
	MLK_Image,			//![alt](images/x.png) in a line of text.
};


//What a reference was found to name.
enum EMarkdownReference
{
	MR_NotResolved,		//No resolver was given.
	MR_Link,			//It names one symbol or file.
	MR_Error,			//It names nothing, or more than one file: szMessage says which.
};


//Where a link goes.  A run is part of it by its index (SMarkdownRun::iLink).
struct SMarkdownLinkTarget
{
	EMarkdownLinkKind	eKind;
	int					iLine;			//0 based, in the page: where its '[' (or '<') is.
	CChars				szTarget;		//As written: the URL or path with its #anchor, or the reference's name.
	CChars				szFile;			//A page link's or an image's file (full path, "" if not found); a reference's file, relative to its table's root.
	CChars				szAnchor;		//A page link's or same-page anchor's, without its '#'.
	bool				bFound;			//A page link's or image's file was found; a reference resolved (MR_Link).
	EMarkdownReference	eReference;
	SSymbolTableEntry*	psSymbol;		//What a reference names, NULL for a file or nothing.
	int					iSymbolKind;	//Its ECPPSymbolKind, -1 for a file or nothing.
	int					iTargetLine;	//1 based, 0 for a file.
	CChars				szMessage;		//A reference's error.
};


typedef CArrayTemplate<SMarkdownLinkTarget>	CArrayMarkdownLinkTargets;


//A problem found in a page: a snippet that names no file or section, a reference that names nothing.
struct SMarkdownError
{
	int		iLine;		//0 based.
	CChars	szMessage;
};


typedef CArrayTemplate<SMarkdownError>	CArrayMarkdownErrors;


class CMarkdownBlock;
typedef CArrayTemplatePtr<CMarkdownBlock>	CArrayMarkdownBlocks;


//A block of a page and the blocks in it, plain data: which fields mean something depends on its kind
//(EMarkdownBlockKind).  Its lines are the page's, 0 based: a snippet's lines are the snippet line's.
class CMarkdownBlock
{
public:
	EMarkdownBlockKind		meKind;
	int						miFirstLine;
	int						miLastLine;		//Inclusive.
	int						miLevel;		//A heading's, 1 to 6.
	int						miStart;		//An ordered list's first number.
	int						miColumnSpan;	//A table cell's, 1 but in an HTML table.
	int						miRowSpan;
	bool					mbHeader;		//A heading row or cell.
	bool					mbOpen;			//A collapsible's: open (???+).
	bool					mbNoCheck;		//A code block's: {.cpp .no-check}.
	CChars					mszId;			//A heading's anchor: its {#id}, or its text as toc's slugify makes it.
	CChars					mszType;		//An admonition's or a collapsible's ("note", "example").
	CChars					mszTitle;		//An admonition's or a collapsible's.
	CChars					mszLanguage;	//A code block's.
	CChars					mszAlt;			//An image's.
	CChars					mszPath;		//An image's, as written.
	CChars					mszFile;		//An image's file, full path, "" if not found.
	CArrayChars				maszLines;		//A code block's or raw HTML's.
	CMermaidFlowchart*		mpcFlowchart;	//A mermaid code block's, read: NULL if it isn't a flowchart CMermaidFlowchart reads.
	CMermaidClassDiagram*	mpcClassDiagram;	//A mermaid code block's, read: NULL if it isn't a class diagram CMermaidClassDiagram reads.
	CArrayMarkdownRuns		masRuns;		//A heading's, a paragraph's or a cell's.
	CArrayMarkdownBlocks	mapcChildren;

public:
	void				Init(EMarkdownBlockKind eKind, int iFirstLine, int iLastLine);
	void				Kill(void);

	CMarkdownBlock*		AddChild(EMarkdownBlockKind eKind, int iFirstLine, int iLastLine);
	size				NumChildren(void) const;
	CMarkdownBlock*		GetChild(size uiIndex);
	size				NumRuns(void) const;
	SMarkdownRun*		GetRun(size uiIndex);
	SMarkdownRun*		AddText(const char* szText, int iLength, int iStyle, int iLink);
	SMarkdownRun*		AddLineBreak(int iLink);
	void				TrimRuns(void);
	void				GetText(CChars* pszDest);
	bool				IsContainer(void) const;

	static const char*	GetKindName(EMarkdownBlockKind eKind);
};


//A page parsed (CMarkdownParser): its blocks, the links their runs are part of, and what was wrong with it.
//Design page: Docs/ide/design/code-model.md
class CMarkdownDocument
{
protected:
	CMarkdownBlock				mcRoot;
	CArrayMarkdownLinkTargets	masLinks;
	CArrayMarkdownErrors		masErrors;
	CChars						mszPage;

public:
	void					Init(void);
	void					Kill(void);
	void					Clear(const char* szPage);

	CMarkdownBlock*			GetRoot(void);
	const char*				GetPage(void);
	size					NumLinks(void) const;
	SMarkdownLinkTarget*	GetLink(size uiIndex);
	SMarkdownLinkTarget*	AddLink(EMarkdownLinkKind eKind, int iLine, const char* szTarget, int iTargetLength);
	size					NumErrors(void) const;
	SMarkdownError*			GetError(size uiIndex);
	void					AddError(int iLine, const char* szMessage, const char* szDetail);

	CMarkdownBlock*			FindHeading(const char* szId);
	CMarkdownBlock*			FindBlockAtLine(int iLine);
	void					Print(CChars* pszDest);

protected:
	CMarkdownBlock*			FindHeading(CMarkdownBlock* pcBlock, const char* szId);
	CMarkdownBlock*			FindBlockAtLine(CMarkdownBlock* pcBlock, int iLine);
	void					PrintBlock(CMarkdownBlock* pcBlock, int iDepth, CChars* pszDest);
	void					PrintRuns(CMarkdownBlock* pcBlock, int iDepth, CChars* pszDest);
	void					PrintLink(SMarkdownLinkTarget* psLink, CChars* pszDest);
};


#endif // __MARKDOWN_DOCUMENT_H__

