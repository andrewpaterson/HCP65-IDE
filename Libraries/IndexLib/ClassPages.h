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
#ifndef __CLASS_PAGES_H__
#define __CLASS_PAGES_H__
#include "BaseLib/ArrayInt.h"
#include "BaseLib/ArrayChars.h"
#include "BaseLib/Chars.h"
#include "SupportLib/DiagramFonts.h"
#include "ClassRelations.h"
#include "ClassRings.h"


//A class a header's description (the .md beside it) describes: a page of its own on the website, or a helper, a
//section of the page of the class that uses it.
struct SClassPageClass
{
	int32	iClass;		//Its place in CClassRelations' classes.
	int32	iMain;		//A helper's main class, by its place in CClassPages' classes; -1 for a page.
	size	uiPage;		//The description it is in, by its place in CClassPages' descriptions.
	CChars	szLibrary;	//Its library's folder's name in lower case: its page is at libraries/<library>/classes/<class>/.
};


typedef CArrayTemplate<SClassPageClass>	CArrayClassPageClasses;


//Design page: Docs/ide/design/code-model.md
//What the website's class pages are made from: for each header with a description (Name.md beside
//Name.h), the classes it declares, which are pages and which helpers, their header comments and design pages, their
//members, and each page's two ring diagrams (CClassRings), its boxes linking to their classes' pages.
class CClassPages
{
protected:
	CClassRelations*		mpcRelations;
	CClassRings				mcRings;
	CDiagramFonts*			mpcFonts;
	CArrayChars				maszPages;		//The descriptions, as given.
	CArrayChars				maszHeaders;	//Each one's header, as the index names it.
	CArrayClassPageClasses	masClasses;		//The classes they describe, each page's helpers after it.
	CArrayChars				maszTexts;		//Each description's header's text.
	size					muiWritten;		//The diagrams whose files changed.

public:
	void			Init(CClassRelations* pcRelations, CDiagramFonts* pcFonts);
	void			Kill(void);

	size			Find(CArrayChars* paszPages, CChars* pszErrors);
	size			Print(const char* szRoot, CChars* pszDest);
	size			Draw(const char* szFolder, CArrayChars* paszWritten);

	size			NumClasses(void) const;
	SClassPageClass*	GetClass(size uiIndex);
	const char*		GetKey(size uiClass);
	int32			FindClass(const char* szKey);
	size			NumWritten(void) const;

protected:
	void			AddHeaderClasses(size uiPage, const char* szLibrary);
	void			FindHelpers(size uiFirst);
	void			PrintMembers(int32 iClass, const char* szHeader, const char* szText, bool bDescribed, const char* szRoot, CChars* pszDest);
	void			PrintOverridden(const char* szKey, int32 iFunction, int32 iLine, CChars* pszDest);
	void			PrintAncestors(size uiClass, CArrayInt* paiBases, CArrayInt* paiEveryday, CChars* pszDest);
	void			PrintBases(CArrayInt* paiBases, const char* szRoot, CChars* pszDest);
	void			PrintEveryday(CArrayInt* paiEveryday, CChars* pszDest);
	EClassRingGroup	GetGroup(int32 iClass);
	void			ReadDeclaration(const char* szText, int32 iLine, CChars* pszDest);
	void			LinkBoxes(CDiagram* pcDiagram, size uiCentre);
	void			AppendLink(size uiClass, CChars* pszDest);
	const char*		GetHeader(size uiClass);
	static void			AppendField(CChars* pszDest, const char* szText);
	static const char*	Shown(const char* szFile, const char* szRoot);
};


#endif // __CLASS_PAGES_H__
