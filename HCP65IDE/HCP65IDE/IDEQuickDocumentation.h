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
#ifndef __IDE_QUICK_DOCUMENTATION_H__
#define __IDE_QUICK_DOCUMENTATION_H__
#include "BaseLib/ArrayInt.h"
#include "StandardLib/Object.h"
#include "StandardLib/Pointer.h"
#include "WindowLib/CommandSet.h"
#include "WindowLib/InfoPopup.h"
#include "IDEFeature.h"
#include "IDEChooser.h"
#include "IDESymbolInfo.h"


class CIDEContent;
class CIDEEditorTab;


#define IDE_DOCUMENTATION_LINES	16		//The lines of Quick Documentation shown before it scrolls.
#define IDE_TIP_COMMENT_LINES	3		//The lines of a comment a name's tool tip shows.
#define IDE_TIP_DELAY			600		//Milliseconds the pointer rests on a name before its tool tip shows.


//A part of Quick Documentation's text that goes somewhere when it is pressed.
struct SIDEDocumentationLink
{
	size			uiStart;
	size			uiLength;
	SIDELocation	sPlace;
};


typedef CArrayTemplate<SIDEDocumentationLink>	CArrayIDEDocumentationLinks;


//What is written about a name, as IntelliJ IDEA shows it:
//
//  - Quick Documentation (Control+Q): what is written about the symbol at the caret, under its line: its declaration
//    in the code's colours, where it is declared, the comment over it as it is written, and the documentation pages
//    that name it (ReadIDESymbolDocumentation).  A press on where it is declared, or on a page, goes there.  It is
//    no taller than IDE_DOCUMENTATION_LINES lines: the wheel over it, Page Up and Page Down, and Control with Up and
//    Down scroll it.  It goes when the caret moves, on Escape or a press elsewhere; Control+Q again while it shows
//    keeps it, and then it follows the caret to each symbol it comes to, until Control+Q once more or Escape.  While
//    completion's list is open it is of the entry selected there, beside the list, and follows the selection.
//  - The tool tip over a name: the pointer resting on a name of the active editor for IDE_TIP_DELAY shows the same,
//    shorter (the declaration, where, and the first lines of the comment), under the name.  It goes when the pointer
//    leaves the name, the caret moves or the text changes, on Escape or a press, and isn't shown while Control is
//    held (the link is) or another popup is open (CanShowRestingTip).  Settings' Editor page turns it off.
//
//The popups are CInfoPopups, which take no keys; what they say is read from the declaring file's text
//(ReadIDESymbolInfo).  Poll, called each window tick, follows the pointer and the caret.
//Design page: Docs/ide/design/navigation.md
class CIDEQuickDocumentation : public CIDEFeature
{
CONSTRUCTABLE(CIDEQuickDocumentation);
DESTRUCTABLE(CIDEQuickDocumentation);
protected:
	Ptr<CInfoPopup>			mpDocumentation;  //Quick Documentation, under the caret's line.
	Ptr<CIDEEditorTab>		mpDocumentationTab;  //The tab it is shown for, NULL for none.
	SIDEEditorPlace			msDocumentation;  //The caret and the change count it was shown for.
	bool					mbDocumentationPinned;  //It follows the caret rather than going when it moves.
	CChars					mszDocumentationName;  //The name it is about.
	CChars					mszDocumentationEntry;  //The key of the entry of completion's list it is about; empty when it is about the caret's name.
	CArrayIDEDocumentationLinks	masDocumentationLinks;
	bool					mbDocumentationPressed;  //A press on it waits for the next tick,
	size					muiDocumentationPressed;  //on this character of its text, or MAX_SIZE.

	Ptr<CInfoPopup>			mpTip;  //The tool tip of the name the pointer rests on.
	Ptr<CIDEEditorTab>		mpTipTab;  //The tab with a name tipped, NULL for none.
	CChars					mszTipName;
	bool					mbToolTips;  //The settings': names have tool tips.
	bool					mbTipHeld;  //Shown by a check's script: the pointer isn't followed.
	Ptr<CIDEEditorTab>		mpRestTab;  //The name the pointer is on: its tab, where it starts and its editor's change
	SIDEEditorPlace			msRest;  //count then,
	size					muiRestCaret;  //the caret then,
	SInt32Vec2				msRestPointer;  //where the pointer was last seen and when it last moved,
	int64					miRestTime;
	bool					mbRestDone;  //and whether its tip has been shown or looked for: not again until another name.

public:
	void	Init(CIDEContent* pcContent);
	void	Class(void) override;
	void	Free(void) override;

	void	AddCommands(Ptr<CCommandSet> pCommands);
	int64	Poll(int64 iNow);
	void	TabClosed(Ptr<CIDEEditorTab> pTab);
	void	ScrollAction(SComponentInputEvent* psEvent);

	bool	ShowQuickDocumentation(void);
	bool	HideDocumentation(void);
	bool	IsDocumentationShown(void);
	bool	PressDocumentationLink(size uiLink);
	bool	ShowTipAt(Ptr<CIDEEditorTab> pTab, size uiPosition);
	void	HoldTip(bool bHeld);
	bool	HideTip(void);
	bool	IsTipShown(void);
	void	SetToolTips(bool bToolTips);
	bool	IsToolTips(void) const;
	bool	HasEditor(void);
	void	Print(CChars* pszDest);

protected:
	void	PollDocumentation(void);
	int64	PollTip(int64 iNow);
	bool	ShowDocumentationAt(Ptr<CIDEEditorTab> pTab, size uiPosition);
	bool	ShowEntryDocumentation(void);
	bool	FindDocumented(Ptr<CIDEEditorTab> pTab, size uiPosition, SIDESymbolDocumentation* psDest, CChars* pszName, size* puiStart);
	void	WriteDocumented(SIDESymbolDocumentation* psDocumented, bool bTip, Ptr<CInfoPopup> pPopup);
	void	DocumentationPressed(CInfoPopup* pcPopup, size uiPosition);
	void	KillDocumentationLinks(void);
};


#endif // __IDE_QUICK_DOCUMENTATION_H__

