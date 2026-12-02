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
#ifndef __IDE_LINK_INFO_H__
#define __IDE_LINK_INFO_H__
#include "BaseLib/ArrayInt.h"
#include "StandardLib/Object.h"
#include "StandardLib/Pointer.h"
#include "WindowLib/CommandSet.h"
#include "WindowLib/InfoPopup.h"
#include "IDEFeature.h"


class CIDEContent;
class CIDEEditorTab;


#define IDE_LINK_COLOUR			Set32BitColour((uint8)0x58, (uint8)0x9D, (uint8)0xF6)	//A link's, and Quick Documentation's.


//With Control held, the name under the pointer that Control+click would go from is underlined as a link, the pointer
//is a hand over the editor, and the name's declaration is shown under it with where it is declared, as IntelliJ
//IDEA's.  Letting Control go, or moving off the name, takes them away.  Poll, called each window tick, follows the
//pointer; what the popup says is read from the declaring file's text (ReadIDESymbolInfo).
//Design page: Docs/ide/design/navigation.md
class CIDELinkInfo : public CIDEFeature
{
CONSTRUCTABLE(CIDELinkInfo);
DESTRUCTABLE(CIDELinkInfo);
protected:
	Ptr<CInfoPopup>			mpLinkPopup;  //The declaration of the name Control is held over.
	Ptr<CIDEEditorTab>		mpLinkTab;  //The tab with a name underlined, NULL for none.
	SIDEEditorPlace			msLink;  //Where the name starts, and its editor's change count then,
	size					muiLinkEnd;  //where it ends.
	CChars					mszLinkName;
	ENativeCursor			meLinkCursor;  //The editor's pointer shape before the hand: put back when the link goes.
	Ptr<CIDEEditorTab>		mpAskedTab;  //Where the pointer was when the name under it was last looked for.
	SIDEEditorPlace			msAsked;
	bool					mbLinkHeld;  //Shown by a check's script: the pointer isn't followed.

public:
	void	Init(CIDEContent* pcContent);
	void	Class(void) override;
	void	Free(void) override;

	void	Poll(void);
	void	TabClosed(Ptr<CIDEEditorTab> pTab);
	bool	ShowLinkAt(Ptr<CIDEEditorTab> pTab, size uiPosition);
	void	HoldLink(bool bHeld);
	bool	ClearLink(void);
	bool	IsLinkShown(void);
	void	Print(CChars* pszDest);
};


#endif // __IDE_LINK_INFO_H__

