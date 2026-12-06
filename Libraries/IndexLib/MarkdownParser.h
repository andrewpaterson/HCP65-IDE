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
#ifndef __MARKDOWN_PARSER_H__
#define __MARKDOWN_PARSER_H__
#include "BaseLib/Chars.h"
#include "BaseLib/ArrayInt.h"
#include "BaseLib/ArrayTemplate.h"
#include "DocsSite.h"
#include "ReferenceResolver.h"
#include "MarkdownDocument.h"


//A line of a page as the blocks are found in it: its text (a snippet's lines in place of the snippet's, a container's
//without its indent) and the page's line it came from, 0 based.
struct SMarkdownLine
{
	CChars	szText;
	int		iLine;
};


typedef CArrayTemplate<SMarkdownLine>	CArrayMarkdownLines;


//Reads a page of the website into a CMarkdownDocument (MarkdownPreviewPlan.txt P3), as MkDocs reads it: CommonMark's
//blocks where Python-Markdown agrees, Python-Markdown's where it doesn't (a list nests at four spaces, and two is a
//sibling; a list or a table doesn't interrupt a paragraph; lists next to each other are one), and the extensions
//mkdocs.yml has: tables, admonition, pymdownx.details, attr_list ({#id} on a heading), toc (each heading's anchor),
//inlinehilite (`#!text x`), superfences (fences indented in containers, mermaid), snippets (with sections, through
//CDocsSite::ResolveSnippet) and md_in_html as far as the pages use raw HTML (<br>, <sup>, <code>, entities, a
//<table>).  The site's own: [`X`] is a reference to code (resolved by CReferenceResolver when one is given), and a
//line starting "[`X`]: text" is a reference, not a link's definition; `#!kicad Board:Net` shows "Net".  Hidden
//comments and front matter are left out; other raw HTML is kept as its source.
//Design page: Docs/ide/design/code-model.md
class CMarkdownParser
{
protected:
	CDocsSite*				mpcSite;		//Links and snippets; NULL: links relative to the page, no snippets.
	CReferenceResolver*		mpcResolver;	//NULL: references aren't resolved.
	CDocsSite				mcPageSite;		//Not read: resolves links relative to the page.
	CMarkdownDocument*		mpcDocument;
	const char*				mszPage;
	const char*				mszInline;		//The text being read for runs.
	CArrayInt				maiInlineStarts;	//Where each of its lines starts.
	CArrayInt				maiInlineLines;		//And the page's line each is.

public:
	void			Init(CDocsSite* pcSite, CReferenceResolver* pcResolver);
	void			Kill(void);

	void			Parse(const char* szText, const char* szPage, CMarkdownDocument* pcDest);

	static void		Slugify(const char* szText, CChars* pszDest);
	static void		DecodeEntities(const char* szText, int iLength, CChars* pszDest);

protected:
	void			ReadLines(const char* szText, bool bFrontMatter, CArrayMarkdownLines* pasDest);
	void			IncludeSnippets(CArrayMarkdownLines* pasSource, CArrayMarkdownLines* pasDest, int iDepth);
	bool			IncludeSnippet(const char* szPath, const char* szIndent, int iIndent, int iLine, CArrayMarkdownLines* pasDest, int iDepth);

	void			ParseBlocks(CArrayMarkdownLines* pasLines, int iStart, int iEnd, CMarkdownBlock* pcParent, bool bInList);
	int				ParseBlock(CArrayMarkdownLines* pasLines, int iStart, int iEnd, CMarkdownBlock* pcParent, bool bInList);
	int				ParseComment(CArrayMarkdownLines* pasLines, int iStart, int iEnd);
	int				ParseFence(CArrayMarkdownLines* pasLines, int iStart, int iEnd, CMarkdownBlock* pcParent);
	void			ReadFlowchart(CMarkdownBlock* pcCode);
	int				ParseIndentedCode(CArrayMarkdownLines* pasLines, int iStart, int iEnd, CMarkdownBlock* pcParent);
	int				ParseTable(CArrayMarkdownLines* pasLines, int iStart, int iEnd, CMarkdownBlock* pcParent);
	int				ParseContainer(CArrayMarkdownLines* pasLines, int iStart, int iEnd, CMarkdownBlock* pcParent);
	int				ParseQuote(CArrayMarkdownLines* pasLines, int iStart, int iEnd, CMarkdownBlock* pcParent);
	int				ParseList(CArrayMarkdownLines* pasLines, int iStart, int iEnd, CMarkdownBlock* pcParent);
	int				ParseHtml(CArrayMarkdownLines* pasLines, int iStart, int iEnd, CMarkdownBlock* pcParent);
	int				ParseParagraph(CArrayMarkdownLines* pasLines, int iStart, int iEnd, CMarkdownBlock* pcParent, bool bInList);
	void			AddHeading(const char* szText, int iLength, int iLevel, int iLine, CMarkdownBlock* pcParent);
	int				GatherIndented(CArrayMarkdownLines* pasLines, int iStart, int iEnd, bool bListItem, CArrayMarkdownLines* pasDest, int* piLastLine);
	bool			Interrupts(const char* szLine, bool bInList);
	void			SplitTableRow(const char* szRow, bool bBorder, CArrayChars* paszDest);
	void			StripAttributes(CChars* pszText, CChars* pszId);
	void			ParseHtmlTable(CMarkdownBlock* pcTable);

	void			SetInline(CArrayMarkdownLines* pasLines, int iStart, int iEnd, CChars* pszText);
	void			SetInline(const char* szText, int iLine);
	int				GetInlineLine(int iOffset);
	void			ParseRuns(CMarkdownBlock* pcBlock, int iStart, int iEnd);
	void			ParseSpan(CMarkdownBlock* pcBlock, int iStart, int iEnd, int iStyle, int iLink);
	void			ParseRange(CMarkdownBlock* pcBlock, int iStart, int iEnd, int iStyle, int iLink, CArrayInt* paiPairs);
	void			FindEmphasis(int iStart, int iEnd, CArrayInt* paiPairs);
	int				ParseCodeSpan(CMarkdownBlock* pcBlock, int iStart, int iEnd, int iStyle, int iLink);
	int				ParseBracket(CMarkdownBlock* pcBlock, int iStart, int iEnd, int iStyle, int iLink);
	int				ParseTag(CMarkdownBlock* pcBlock, int iStart, int iEnd, int iStyle, int iLink);
	int				AddLink(int iLine, const char* szTarget, int iLength, bool bImage);
	int				AddReference(int iLine, const char* szText, int iLength);
	void			ResolveFile(const char* szPath, CChars* pszFile, bool* pbFound);
	void			AssignIds(void);
	void			CollectIds(CMarkdownBlock* pcBlock, CArrayChars* paszIds, bool bExplicit);
};


#endif // __MARKDOWN_PARSER_H__

