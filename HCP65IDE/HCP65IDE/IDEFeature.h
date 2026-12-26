/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela HCP65IDE

Codaphela HCP65IDE is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela HCP65IDE is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela HCP65IDE.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __IDE_FEATURE_H__
#define __IDE_FEATURE_H__
#include "StandardLib/Object.h"
#include "WindowLib/MenuContainer.h"
#include "WindowLib/TabbedContainer.h"
#include "WindowLib/TextArea.h"
#include "IDECodeModel.h"


class CIDEContent;


//Where something was shown or looked for in an editor: a place in its text and the editor's change count then, so a
//later look can tell whether the caret or the text has moved since.  The tab is its keeper's Ptr field beside it
//(StandardLib keeps a Ptr only as a CObject's field).
struct SIDEEditorPlace
{
	size	uiPosition;
	size	uiChanges;

	void	Init(void)								{ uiPosition = 0; uiChanges = 0; }
	void	Set(size uiAt, size uiChangeCount)		{ uiPosition = uiAt; uiChanges = uiChangeCount; }
	bool	Is(size uiAt, size uiChangeCount) const	{ return (uiPosition == uiAt) && (uiChanges == uiChangeCount); }
};


//A feature of the IDE (Rename, Find Usages, the documents, a refactoring): an object the content makes and holds, one
//of each, reached through the content's getters.  It is given the content when it is made, in its own Init, and keeps
//it as a plain pointer, not held.  Nothing of it is saved.
//Design page: Docs/ide/design/architecture.md
class CIDEFeature : public CObject
{
CONSTRUCTABLE(CIDEFeature);
DESTRUCTABLE(CIDEFeature);
protected:
	CIDEContent*	mpcContent;  //Not held: the content holds it.

public:
	void	Class(void) override;
	void	Free(void) override;

	bool	IsSymbolAtCaret(void);
	bool	FindCaretSymbol(CChars* pszKey, uint8* puiKind, uint8* puiRole = NULL, int* piLine = NULL, int* piColumn = NULL);
	bool	HasActiveTab(void);
	Ptr<CTextArea>	FindSelection(CChars* pszFileName, size* puiStart, size* puiEnd);
	size	FindUnparsedOccurrences(const char* szKey, CArrayIDELocations* pasDest, CChars* pszUnits);
	bool	CanShowRestingTip(bool bOwnShown);

protected:
	void	CreateTabs(Ptr<CTabbedContainer>& pTabs);
	void	CreateMenu(Ptr<CMenuContainer>& pMenu);
	Ptr<CComponent>	CreateLine(void);
	Ptr<CComponent>	CreateLine(Ptr<CWindow> pWindow);
};


#endif // __IDE_FEATURE_H__

