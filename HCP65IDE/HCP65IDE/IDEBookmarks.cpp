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
#include <stdlib.h>
#include <string.h>
#include "BaseLib/MarkupTag.h"
#include "BaseLib/StringHelper.h"
#include "BaseLib/XMLWriter.h"
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "IDEContent.h"
#include "IDEBookmarks.h"


#define IDE_BOOKMARKS_SETTINGS_TAG	"Bookmarks"	//Its pane's part of the settings' file (CIDESettings).


#define IDE_BOOKMARK_TAG	"Bookmark"


//////////////////////////////////////////////////////////////////////////
//
// Two step places by line.
//
//////////////////////////////////////////////////////////////////////////
static int CompareIDEStepPlaceLines(const void* pvLeft, const void* pvRight)
{
	int32	iLeft;
	int32	iRight;

	iLeft = ((SIDEStepPlace*)pvLeft)->iLine;
	iRight = ((SIDEStepPlace*)pvRight)->iLine;
	return (iLeft < iRight) ? -1 : ((iLeft > iRight) ? 1 : 0);
}


//////////////////////////////////////////////////////////////////////////
//
// Two bookmarks, by their indices, in the list's order: by file (its name,
// then all of its path), then by line (pvContext is the bookmarks).
//
//////////////////////////////////////////////////////////////////////////
static int CompareIDEBookmarksListed(const void* pvLeft, const void* pvRight, void* pvContext)
{
	CArrayIDEBookmarks*	pasBookmarks;
	SIDEBookmark*		psLeft;
	SIDEBookmark*		psRight;
	int					iCompare;

	pasBookmarks = (CArrayIDEBookmarks*)pvContext;
	psLeft = pasBookmarks->Get((size)*((int*)pvLeft));
	psRight = pasBookmarks->Get((size)*((int*)pvRight));
	iCompare = StringInsensitiveCompare(FindPathFileName(psLeft->szFile.Text()), FindPathFileName(psRight->szFile.Text()));
	if (iCompare == 0)
	{
		iCompare = StringCompare(psLeft->szFile.Text(), psRight->szFile.Text());
	}
	if (iCompare == 0)
	{
		iCompare = (psLeft->iLine < psRight->iLine) ? -1 : ((psLeft->iLine > psRight->iLine) ? 1 : 0);
	}
	return iCompare;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEBookmarks::Init(CIDEContent* pcContent)
{
	PreInit();
	mpcContent = pcContent;
	masBookmarks.Init();
	maiListed.Init();
	mszListed.Init();
	mbMoved = false;
	miMoved = 0;
	mbMarksDue = false;
	mszPromptFile.Init();
	miPromptLine = -1;
	mszGutterFile.Init();
	miGutterLine = -1;
	msGutterPointer.Init(0, 0);
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEBookmarks::Class(void)
{
	CIDEFeature::Class();
	U_Unknown(CArrayIDEBookmarks, masBookmarks);
	U_Unknown(CArrayInt, maiListed);
	U_String(mszListed);
	M_Pointer(mpPane);
	M_Pointer(mpTool);
	M_Pointer(mpPrompt);
	U_String(mszPromptFile);
	U_Int32(miPromptLine);
	M_Pointer(mpGutterMenu);
	U_String(mszGutterFile);
	U_Int32(miGutterLine);
	U_Data(SInt32Vec2, msGutterPointer);
	U_Bool(mbMoved);
	U_Int64(miMoved);
	U_Bool(mbMarksDue);
}


//////////////////////////////////////////////////////////////////////////
//
// An object's memory is freed without its destructor running, so it
// takes itself off what it listens to.
//
//////////////////////////////////////////////////////////////////////////
void CIDEBookmarks::Free(void)
{
	if (mpPrompt.IsNotNull())
	{
		mpPrompt->GetAcceptedEvent()->Remove(this);
	}
	if (mpGutterMenu.IsNotNull())
	{
		mpGutterMenu->GetOpeningEvent()->Remove(this);
		mpGutterMenu->GetItemClickEvent()->Remove(this);
	}
	mszGutterFile.Kill();
	mszPromptFile.Kill();
	RemoveAll();
	mszListed.Kill();
	maiListed.Kill();
	masBookmarks.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Navigate's, with the user's keys (NextIDEWork.txt's item 7) and
// IntelliJ IDEA's Control+digit.
//
//////////////////////////////////////////////////////////////////////////
void CIDEBookmarks::AddCommands(Ptr<CCommandSet> pCommands)
{
	pCommands->Add("Bookmarks.Toggle", "Toggle Bookmark", "Control+F11", Ptr<CImageCel>(), this, &CIDEBookmarks::ToggleBookmark)->SetEnabledCheck(this, &CIDEBookmarks::HasEditor);
	pCommands->Add("Bookmarks.ToggleMnemonic", "Toggle Bookmark with Mnemonic...", "Control+Shift+F11", Ptr<CImageCel>(), this, &CIDEBookmarks::ToggleMnemonicBookmark)->SetEnabledCheck(this, &CIDEBookmarks::HasEditor);
	pCommands->Add("Bookmarks.Next", "Next Bookmark", "Alt+F2", Ptr<CImageCel>(), this, &CIDEBookmarks::NextBookmark)->SetEnabledCheck(this, &CIDEBookmarks::HasEditor);
	pCommands->Add("Bookmarks.Previous", "Previous Bookmark", "Alt+Shift+F2", Ptr<CImageCel>(), this, &CIDEBookmarks::PreviousBookmark)->SetEnabledCheck(this, &CIDEBookmarks::HasEditor);
	pCommands->Add("Bookmarks.GoTo0", "Go to Bookmark 0", "", Ptr<CImageCel>(), this, &CIDEBookmarks::GoToBookmark0);
	pCommands->Add("Bookmarks.GoTo1", "Go to Bookmark 1", "Control+1", Ptr<CImageCel>(), this, &CIDEBookmarks::GoToBookmark1);
	pCommands->Add("Bookmarks.GoTo2", "Go to Bookmark 2", "Control+2", Ptr<CImageCel>(), this, &CIDEBookmarks::GoToBookmark2);
	pCommands->Add("Bookmarks.GoTo3", "Go to Bookmark 3", "Control+3", Ptr<CImageCel>(), this, &CIDEBookmarks::GoToBookmark3);
	pCommands->Add("Bookmarks.GoTo4", "Go to Bookmark 4", "Control+4", Ptr<CImageCel>(), this, &CIDEBookmarks::GoToBookmark4);
	pCommands->Add("Bookmarks.GoTo5", "Go to Bookmark 5", "Control+5", Ptr<CImageCel>(), this, &CIDEBookmarks::GoToBookmark5);
	pCommands->Add("Bookmarks.GoTo6", "Go to Bookmark 6", "Control+6", Ptr<CImageCel>(), this, &CIDEBookmarks::GoToBookmark6);
	pCommands->Add("Bookmarks.GoTo7", "Go to Bookmark 7", "Control+7", Ptr<CImageCel>(), this, &CIDEBookmarks::GoToBookmark7);
	pCommands->Add("Bookmarks.GoTo8", "Go to Bookmark 8", "Control+8", Ptr<CImageCel>(), this, &CIDEBookmarks::GoToBookmark8);
	pCommands->Add("Bookmarks.GoTo9", "Go to Bookmark 9", "Control+9", Ptr<CImageCel>(), this, &CIDEBookmarks::GoToBookmark9);
}


void CIDEBookmarks::AddEditorItems(Ptr<CMenuContainer> pMenu) { pMenu->AddItem(mpcContent->GetCommands()->Find("Bookmarks.Toggle")); }


void CIDEBookmarks::AddNavigateItems(Ptr<CMenuContainer> pMenu)
{
	pMenu->AddItem(mpcContent->GetCommands()->Find("Bookmarks.Toggle"));
	pMenu->AddItem(mpcContent->GetCommands()->Find("Bookmarks.ToggleMnemonic"));
	pMenu->AddItem(mpcContent->GetCommands()->Find("Bookmarks.Next"));
	pMenu->AddItem(mpcContent->GetCommands()->Find("Bookmarks.Previous"));
}


//////////////////////////////////////////////////////////////////////////
//
// The bookmark selected in the list, -1 if a file's row or none is.
//
//////////////////////////////////////////////////////////////////////////
int32 CIDEBookmarks::GetSelectedBookmark(void)
{
	int64	iData;

	iData = mpPane->GetResultData(mpPane->GetTree()->GetSelectedNode());
	if ((iData <= 0) || ((size)iData > maiListed.NumElements()))
	{
		return -1;
	}
	return (int32)maiListed.GetValue((size)iData - 1);
}


bool CIDEBookmarks::CanRemoveSelectedBookmark(void) { return GetSelectedBookmark() >= 0; }


void CIDEBookmarks::RemoveSelectedBookmark(void)
{
	CChars	szFile;
	int32	iBookmark;

	iBookmark = GetSelectedBookmark();
	if (iBookmark >= 0)
	{
		szFile.Init(masBookmarks.Get((size)iBookmark)->szFile);
		RemoveBookmark((size)iBookmark);
		Changed(szFile.Text(), NULL);
		szFile.Kill();
	}
}


bool CIDEBookmarks::HasEditor(void) { return HasActiveTab(); }


//////////////////////////////////////////////////////////////////////////
//
// The Bookmarks tool window, put at psPlace: a results pane, as the Find
// tool window's.  Remove Bookmark, in its tree's menu and on Delete,
// takes the selected bookmark away, as IntelliJ's.
//
//////////////////////////////////////////////////////////////////////////
void CIDEBookmarks::CreatePane(SDockPlace* psPlace)
{
	Ptr<CCommand>	pCommand;

	OTMallocHeld<CIDEResultsPane>(mpPane, mpcContent, this, "bookmarks", false);
	mpPane->AddViewCommands();
	pCommand = mpPane->GetCommands()->Add("Bookmarks.Remove", "Remove Bookmark", "Delete", Ptr<CImageCel>(), this, &CIDEBookmarks::RemoveSelectedBookmark);
	pCommand->SetEnabledCheck(this, &CIDEBookmarks::CanRemoveSelectedBookmark);
	mpPane->SetDeleteCommand(pCommand);
	mpTool = mpcContent->GetDock()->AddPane(IDE_BOOKMARKS_ID, "Bookmarks", NULL, mpPane->GetComponent(), DPK_Tool, psPlace);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEBookmarks::AddBookmark(const char* szFile, int32 iLine, char cMnemonic)
{
	SIDEBookmark*	psBookmark;

	psBookmark = masBookmarks.Add();
	psBookmark->szFile.Init(szFile);
	psBookmark->iLine = iLine;
	psBookmark->iColumn = 0;
	psBookmark->cMnemonic = cMnemonic;
}


void CIDEBookmarks::RemoveBookmark(size uiIndex)
{
	masBookmarks.Get(uiIndex)->szFile.Kill();
	masBookmarks.RemoveAt(uiIndex);
}


void CIDEBookmarks::RemoveAll(void)
{
	size	i;

	for (i = 0; i < masBookmarks.NumElements(); i++)
	{
		masBookmarks.Get(i)->szFile.Kill();
	}
	masBookmarks.ReInit();
}


//////////////////////////////////////////////////////////////////////////
//
// The bookmark on a line of a file, or with a mnemonic; -1 for none.
//
//////////////////////////////////////////////////////////////////////////
int32 CIDEBookmarks::FindBookmark(const char* szFile, int32 iLine)
{
	SIDEBookmark*	psBookmark;
	size			i;

	for (i = 0; i < masBookmarks.NumElements(); i++)
	{
		psBookmark = masBookmarks.Get(i);
		if ((psBookmark->iLine == iLine) && psBookmark->szFile.Equals(szFile))
		{
			return (int32)i;
		}
	}
	return -1;
}


int32 CIDEBookmarks::FindMnemonic(char cMnemonic)
{
	size	i;

	for (i = 0; (cMnemonic != '\0') && (i < masBookmarks.NumElements()); i++)
	{
		if (masBookmarks.Get(i)->cMnemonic == cMnemonic)
		{
			return (int32)i;
		}
	}
	return -1;
}


//////////////////////////////////////////////////////////////////////////
//
// The bookmarks of szFile (and of szOtherFile, NULL for none) have
// changed: their gutters and scroll bars show them as they are, and so
// does the list, and they are written with the workspace's user's file.
//
//////////////////////////////////////////////////////////////////////////
void CIDEBookmarks::Changed(const char* szFile, const char* szOtherFile)
{
	ShowFile(szFile);
	if (szOtherFile && (StringCompare(szFile, szOtherFile) != 0))
	{
		ShowFile(szOtherFile);
	}
	mbMoved = false;
	ShowList(true);
	mpcContent->GetUserFile()->Changed();
}


void CIDEBookmarks::ShowFile(const char* szFile)
{
	Ptr<CIDEEditorTab>	pTab;

	pTab = mpcContent->GetDocuments()->FindTab(szFile);
	if (pTab.IsNotNull())
	{
		ShowBookmarks(pTab);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Toggle Bookmark (Control+F11): the caret's line is bookmarked, or if
// it is already it isn't any more, mnemonic and all.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEBookmarks::ToggleBookmark(void)
{
	Ptr<CIDEEditorTab>	pTab;
	int					iLine;
	int					iColumn;

	pTab = mpcContent->GetDocuments()->GetActiveTab();
	if (pTab.IsNull() || !pTab->GetCaretPlace(&iLine, &iColumn))
	{
		return false;
	}
	return ToggleLine(pTab->GetFileName(), iLine);
}


//////////////////////////////////////////////////////////////////////////
//
// The file szFile's line iLine (from 0) is bookmarked, or if it is
// already it isn't any more, mnemonic and all.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEBookmarks::ToggleLine(const char* szFile, int32 iLine)
{
	int32	iBookmark;

	iBookmark = FindBookmark(szFile, iLine);
	if (iBookmark >= 0)
	{
		RemoveBookmark((size)iBookmark);
	}
	else
	{
		AddBookmark(szFile, iLine, '\0');
	}
	Changed(szFile, NULL);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Toggle Bookmark with Mnemonic (Control+Shift+F11): a prompt over the
// editor asks for a digit or a letter, which Enter gives the caret's line.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEBookmarks::ToggleMnemonicBookmark(void)
{
	Ptr<CIDEEditorTab>	pTab;
	SInt32Vec2			sPosition;
	int					iLine;
	int					iColumn;

	pTab = mpcContent->GetDocuments()->GetActiveTab();
	if (pTab.IsNull() || !mpcContent->GetDocuments()->GetCaretPoint(&sPosition) || !pTab->GetCaretPlace(&iLine, &iColumn))
	{
		return false;
	}
	OpenMnemonicPrompt(pTab, iLine, sPosition);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The mnemonic's prompt, at sPosition over pTab's editor, for its line
// iLine (from 0): Enter gives that line the digit or letter typed.
//
//////////////////////////////////////////////////////////////////////////
void CIDEBookmarks::OpenMnemonicPrompt(Ptr<CIDEEditorTab> pTab, int32 iLine, SInt32Vec2 sPosition)
{
	if (mpPrompt.IsNull())
	{
		OTMallocHeld<CPromptPopup>(mpPrompt, mpcContent->GetWindow(), mpcContent->GetDialogLook());
		mpPrompt->GetAcceptedEvent()->Add(this, &CIDEBookmarks::MnemonicAccepted);
	}
	mszPromptFile.Set(pTab->GetFileName());
	miPromptLine = iLine;
	mpPrompt->Open(sPosition, pTab->GetEditor(), "Mnemonic (0-9, A-Z):", "");
}


//////////////////////////////////////////////////////////////////////////
//
// Enter in the mnemonic's prompt: one digit or letter is what it wants,
// for the line the prompt was opened for.
//
//////////////////////////////////////////////////////////////////////////
void CIDEBookmarks::MnemonicAccepted(void)
{
	CChars	szMnemonic;
	char	c;

	szMnemonic.Init(mpPrompt->GetText());
	szMnemonic.StripWhitespace();
	c = (szMnemonic.Length() == 1) ? szMnemonic.Text()[0] : '\0';
	szMnemonic.Kill();
	if ((c >= 'a') && (c <= 'z'))
	{
		c = (char)(c - 'a' + 'A');
	}
	if (((c >= '0') && (c <= '9')) || ((c >= 'A') && (c <= 'Z')))
	{
		//Closed first: the keys go back to the editor.
		mpPrompt->Close();
		SetLineMnemonic(mszPromptFile.Text(), miPromptLine, c);
	}
	else
	{
		mpPrompt->SetProblem("Type one digit or one letter.");
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The caret's line gets the mnemonic (SetLineMnemonic).
//
//////////////////////////////////////////////////////////////////////////
bool CIDEBookmarks::SetMnemonicBookmark(char cMnemonic)
{
	Ptr<CIDEEditorTab>	pTab;
	int					iLine;
	int					iColumn;

	pTab = mpcContent->GetDocuments()->GetActiveTab();
	if (pTab.IsNull() || !pTab->GetCaretPlace(&iLine, &iColumn))
	{
		return false;
	}
	return SetLineMnemonic(pTab->GetFileName(), iLine, cMnemonic);
}


//////////////////////////////////////////////////////////////////////////
//
// The file szFile's line iLine (from 0) gets the mnemonic: its bookmark
// is given it, or one is made; the line that had the mnemonic loses its
// bookmark.  A line that has that mnemonic already loses its bookmark
// instead, as a toggle.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEBookmarks::SetLineMnemonic(const char* szFile, int32 iLine, char cMnemonic)
{
	CChars	szOther;
	int32	iBookmark;
	int32	iHad;

	szOther.Init();
	iBookmark = FindBookmark(szFile, iLine);
	iHad = FindMnemonic(cMnemonic);
	if ((iBookmark >= 0) && (iBookmark == iHad))
	{
		RemoveBookmark((size)iBookmark);
	}
	else
	{
		if (iHad >= 0)
		{
			szOther.Set(masBookmarks.Get((size)iHad)->szFile);
			RemoveBookmark((size)iHad);
			iBookmark = FindBookmark(szFile, iLine);
		}
		if (iBookmark >= 0)
		{
			masBookmarks.Get((size)iBookmark)->cMnemonic = cMnemonic;
		}
		else
		{
			AddBookmark(szFile, iLine, cMnemonic);
		}
	}
	Changed(szFile, szOther.Empty() ? NULL : szOther.Text());
	szOther.Kill();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Every editor's gutter's context menu (CCodeEditor::
// SetGutterContextMenu), for the line the right button is pressed on, as
// IntelliJ IDEA's: its items are made as it opens (GutterMenuOpening).
// It starts with the items for a line without a bookmark, as a context
// menu with no items doesn't open.
//
//////////////////////////////////////////////////////////////////////////
void CIDEBookmarks::CreateGutterMenu(void)
{
	OTMallocHeld<CMenuContainer>(mpGutterMenu, mpcContent->GetWindow(), mpcContent->GetTheme());
	AddGutterItem("Add Bookmark", IGI_Toggle, "Bookmarks.Toggle", true);
	AddGutterItem("Add Mnemonic Bookmark...", IGI_Mnemonic, "Bookmarks.ToggleMnemonic", true);
	mpGutterMenu->GetOpeningEvent()->Add(this, &CIDEBookmarks::GutterMenuOpening);
	mpGutterMenu->GetItemClickEvent()->Add(this, &CIDEBookmarks::GutterItemClicked);
	mpGutterMenu->GetItemClickEvent()->Add(&mpcContent->GetAnnotate(), &CIDEAnnotate::GutterItemClicked);
}


//////////////////////////////////////////////////////////////////////////
//
// The gutter's menu opening: its line is the one under the pointer in
// the gutter that opened it (the caret stays where it is).  Its items
// are IntelliJ's for that line: Annotate with Git Blame and a separator
// (CIDEAnnotate::AddGutterItems), then Add Bookmark and Add Mnemonic
// Bookmark... for a line without one; Delete Bookmark and Assign
// Mnemonic... for a plain bookmark; Delete Bookmark, Remove Mnemonic and
// Change Mnemonic... for one with a mnemonic.  Each shows the keys of
// the command that does the same at the caret.  On the annotations'
// column it is Close Annotations, Copy Revision Number and Show Diff, as
// IntelliJ's menu there.
//
//////////////////////////////////////////////////////////////////////////
void CIDEBookmarks::GutterMenuOpening(CMenuContainer* pcMenu)
{
	Ptr<CComponent>		pOpener;
	Ptr<CIDEEditorTab>	pTab;
	SIDEBookmark*		psBookmark;
	size				uiLine;
	size				i;
	int32				iBookmark;
	ECodeEditorGutterColumn	eColumn;

	//Its opening event called again with no opener (to print it) leaves it as it is.
	pOpener = pcMenu->GetOpener();
	if (pOpener.IsNull())
	{
		return;
	}
	mszGutterFile.Clear();
	miGutterLine = -1;
	eColumn = CEGC_None;
	uiLine = 0;
	for (i = 0; i < mpcContent->GetDocuments()->NumTabs(); i++)
	{
		pTab = mpcContent->GetDocuments()->GetTab(i);
		if ((CComponent*)&pTab->GetCodeEditor()->GetGutter() == &pOpener)
		{
			eColumn = pTab->GetCodeEditor()->FindPointerColumn(&uiLine);
			if (eColumn != CEGC_None)
			{
				mszGutterFile.Set(pTab->GetFileName());
				miGutterLine = (int32)uiLine;
			}
			break;
		}
	}
	msGutterPointer = mpcContent->GetWindow()->GetFocus()->GetPointer();

	//On the annotations' column the menu is CIDEAnnotate's alone; elsewhere Annotate with Git Blame is first.
	mpGutterMenu->RemoveAllItems();
	if (eColumn == CEGC_Annotation)
	{
		mpcContent->GetAnnotate()->AddGutterItems(mpGutterMenu, pTab, uiLine, true);
		return;
	}
	mpcContent->GetAnnotate()->AddGutterItems(mpGutterMenu, pTab, uiLine, false);
	iBookmark = (miGutterLine >= 0) ? FindBookmark(mszGutterFile.Text(), miGutterLine) : -1;
	if (iBookmark < 0)
	{
		AddGutterItem("Add Bookmark", IGI_Toggle, "Bookmarks.Toggle", miGutterLine >= 0);
		AddGutterItem("Add Mnemonic Bookmark...", IGI_Mnemonic, "Bookmarks.ToggleMnemonic", miGutterLine >= 0);
		return;
	}
	psBookmark = masBookmarks.Get((size)iBookmark);
	AddGutterItem("Delete Bookmark", IGI_Toggle, "Bookmarks.Toggle", true);
	if (psBookmark->cMnemonic != '\0')
	{
		AddGutterItem("Remove Mnemonic", IGI_RemoveMnemonic, NULL, true);
		AddGutterItem("Change Mnemonic...", IGI_Mnemonic, "Bookmarks.ToggleMnemonic", true);
	}
	else
	{
		AddGutterItem("Assign Mnemonic...", IGI_Mnemonic, "Bookmarks.ToggleMnemonic", true);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// An item of the gutter's menu, tagged with what it does, showing the
// keys of szCommand (NULL for none).
//
//////////////////////////////////////////////////////////////////////////
void CIDEBookmarks::AddGutterItem(const char* szText, EIDEGutterItem eItem, const char* szCommand, bool bEnabled)
{
	Ptr<CMenuItem>	pItem;
	Ptr<CCommand>	pCommand;
	CChars			szKeys;

	pItem = mpGutterMenu->AddItem(szText);
	pItem->SetTag((int32)eItem);
	pItem->SetEnabled(bEnabled);
	pCommand = (szCommand != NULL) ? mpcContent->GetCommands()->Find(szCommand) : Ptr<CCommand>();
	if (pCommand.IsNotNull())
	{
		szKeys.Init();
		pCommand->AppendKeysText(&szKeys, mpcContent->GetWindow()->GetComponentInput());
		pItem->SetShortcut(szKeys.Text());
		szKeys.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// An item of the gutter's menu clicked (the menu closed first), for the
// line it was opened on: its bookmark toggled, its mnemonic taken off, or
// the mnemonic's prompt opened where the right button was pressed.
//
//////////////////////////////////////////////////////////////////////////
void CIDEBookmarks::GutterItemClicked(CMenuItem* pcItem)
{
	Ptr<CIDEEditorTab>	pTab;
	int32				iBookmark;

	if (miGutterLine < 0)
	{
		return;
	}
	switch ((EIDEGutterItem)pcItem->GetTag())
	{
	case IGI_Toggle:
		ToggleLine(mszGutterFile.Text(), miGutterLine);
		break;
	case IGI_RemoveMnemonic:
		iBookmark = FindBookmark(mszGutterFile.Text(), miGutterLine);
		if (iBookmark >= 0)
		{
			masBookmarks.Get((size)iBookmark)->cMnemonic = '\0';
			Changed(mszGutterFile.Text(), NULL);
		}
		break;
	case IGI_Mnemonic:
		pTab = mpcContent->GetDocuments()->FindTab(mszGutterFile.Text());
		if (pTab.IsNotNull())
		{
			OpenMnemonicPrompt(pTab, miGutterLine, msGutterPointer);
		}
		break;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Next Bookmark (Alt+F2) and Previous Bookmark (Alt+Shift+F2): the caret goes to
// the next bookmarked line of the active file after its own, or the one
// before, round the file's ends.  False, the status line saying so, if
// the file has none (or only the caret's line).
//
//////////////////////////////////////////////////////////////////////////
bool CIDEBookmarks::Step(bool bNext)
{
	Ptr<CIDEEditorTab>	pTab;
	CArrayIDEStepPlaces	asPlaces;
	SIDEStepPlace*		psPlace;
	SIDEStepPlace		sPlace;
	SIDELocation		sLocation;
	size				i;
	int32				iFound;
	int					iLine;
	int					iColumn;
	bool				bResult;

	pTab = mpcContent->GetDocuments()->GetActiveTab();
	if (pTab.IsNull() || !pTab->GetCaretPlace(&iLine, &iColumn))
	{
		return false;
	}

	//The file's, in line order; the caret anywhere on a line is at its bookmark.
	asPlaces.Init();
	for (i = 0; i < masBookmarks.NumElements(); i++)
	{
		if (masBookmarks.Get(i)->szFile.Equals(pTab->GetFileName()))
		{
			sPlace.iLine = masBookmarks.Get(i)->iLine;
			sPlace.iColumn = 0;
			sPlace.iEndColumn = MAX_INT32;
			asPlaces.Add(&sPlace);
		}
	}
	asPlaces.QuickSort(&CompareIDEStepPlaceLines);
	iFound = FindIDEStepPlace(&asPlaces, iLine, iColumn, bNext, true);
	psPlace = (iFound >= 0) ? asPlaces.Get((size)iFound) : NULL;
	bResult = false;
	if ((psPlace == NULL) || (psPlace->iLine == iLine))
	{
		mpcContent->ShowStatus((asPlaces.NumElements() == 0) ? "This file has no bookmarks: Toggle Bookmark (Control+F11) makes one." : "This file has no other bookmark.");
	}
	else
	{
		sLocation.Init(pTab->GetFileName());
		sLocation.iLine = psPlace->iLine;
		bResult = mpcContent->GetDocuments()->OpenLocation(&sLocation, false);
		sLocation.szFileName.Kill();
	}
	asPlaces.Kill();
	return bResult;
}


bool CIDEBookmarks::NextBookmark(void) { return Step(true); }
bool CIDEBookmarks::PreviousBookmark(void) { return Step(false); }


//////////////////////////////////////////////////////////////////////////
//
// Control+0 to Control+9: the bookmark with that mnemonic is gone to, in
// whichever file.  False, the status line saying so, if there is none.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEBookmarks::GoToMnemonic(char cMnemonic)
{
	SIDEBookmark*	psBookmark;
	SIDELocation	sLocation;
	CChars			szStatus;
	int32			iBookmark;
	bool			bResult;

	iBookmark = FindMnemonic(cMnemonic);
	if (iBookmark < 0)
	{
		szStatus.Init("There is no bookmark ");
		szStatus.Append(cMnemonic);
		szStatus.Append(": Toggle Bookmark with Mnemonic (Control+Shift+F11) makes one.");
		mpcContent->ShowStatus(szStatus.Text());
		szStatus.Kill();
		return false;
	}
	psBookmark = masBookmarks.Get((size)iBookmark);
	sLocation.Init(psBookmark->szFile.Text());
	sLocation.iLine = psBookmark->iLine;
	bResult = mpcContent->GetDocuments()->OpenLocation(&sLocation, false);
	sLocation.szFileName.Kill();
	return bResult;
}


bool CIDEBookmarks::GoToBookmark0(void) { return GoToMnemonic('0'); }
bool CIDEBookmarks::GoToBookmark1(void) { return GoToMnemonic('1'); }
bool CIDEBookmarks::GoToBookmark2(void) { return GoToMnemonic('2'); }
bool CIDEBookmarks::GoToBookmark3(void) { return GoToMnemonic('3'); }
bool CIDEBookmarks::GoToBookmark4(void) { return GoToMnemonic('4'); }
bool CIDEBookmarks::GoToBookmark5(void) { return GoToMnemonic('5'); }
bool CIDEBookmarks::GoToBookmark6(void) { return GoToMnemonic('6'); }
bool CIDEBookmarks::GoToBookmark7(void) { return GoToMnemonic('7'); }
bool CIDEBookmarks::GoToBookmark8(void) { return GoToMnemonic('8'); }
bool CIDEBookmarks::GoToBookmark9(void) { return GoToMnemonic('9'); }


//////////////////////////////////////////////////////////////////////////
//
// A tab's bookmarks as they are: in its gutter's bookmark column
// (ShowIcons), and marked on its scroll bar.  The marks need the lines laid
// out: if they aren't yet, Poll places them once they are.
//
//////////////////////////////////////////////////////////////////////////
void CIDEBookmarks::ShowBookmarks(Ptr<CIDEEditorTab> pTab)
{
	Ptr<CCodeEditor>			pEditor;
	CArrayTemplate<SInt32Vec2>	asMarks;
	SIDEBookmark*				psBookmark;
	CInt32Rect					cLine;
	ARGB32						sAccent;
	size						i;

	pEditor = pTab->GetCodeEditor();
	sAccent = mpcContent->GetTheme()->GetColour(TC_Accent);
	ShowIcons(pEditor, pTab->GetFileName());
	asMarks.Init();
	for (i = 0; i < masBookmarks.NumElements(); i++)
	{
		psBookmark = masBookmarks.Get(i);
		if ((psBookmark->iLine >= 0) && psBookmark->szFile.Equals(pTab->GetFileName()))
		{
			if (pTab->GetEditor()->GetLineBounds((size)psBookmark->iLine, &cLine))
			{
				asMarks.Add()->Init(cLine.GetTop(), cLine.GetHeight());
			}
			else
			{
				mbMarksDue = true;
			}
		}
	}
	pTab->GetPane()->GetScrollBar(SBO_Vertical)->SetMarks(IDE_BOOKMARK_MARKS, asMarks.NumElements() ? asMarks.Get(0) : NULL, asMarks.NumElements(), sAccent);
	asMarks.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The file szFile's bookmarks in pEditor's bookmark column (an editor's
// or a preview's): a yellow ribbon with a forked bottom, or the line's
// mnemonic on a yellow cell if it has one, as IntelliJ IDEA draws them.
//
//////////////////////////////////////////////////////////////////////////
void CIDEBookmarks::ShowIcons(Ptr<CCodeEditor> pEditor, const char* szFile)
{
	SIDEBookmark*	psBookmark;
	size			i;

	pEditor->ClearLineIcons(IDE_GUTTER_BOOKMARKS);
	for (i = 0; i < masBookmarks.NumElements(); i++)
	{
		psBookmark = masBookmarks.Get(i);
		if ((psBookmark->iLine >= 0) && psBookmark->szFile.Equals(szFile))
		{
			if (psBookmark->cMnemonic != '\0')
			{
				pEditor->SetLineIcon(IDE_GUTTER_BOOKMARKS, (size)psBookmark->iLine, psBookmark->cMnemonic, mpcContent->GetTheme()->GetColour(TC_Editor), IDE_BOOKMARK_COLOUR);
			}
			else
			{
				pEditor->SetLineIcon(IDE_GUTTER_BOOKMARKS, (size)psBookmark->iLine, ' ', 0, IDE_BOOKMARK_COLOUR, TAS_Bookmark);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the file szFile has a bookmark, for Select In.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEBookmarks::HasBookmarkIn(const char* szFile)
{
	size	i;

	for (i = 0; i < masBookmarks.NumElements(); i++)
	{
		if (masBookmarks.Get(i)->szFile.Equals(szFile))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Select In's Bookmarks: the tool window shown with the tab's file's
// bookmark nearest its caret selected, the tree having the keys.  False
// if the file has none.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEBookmarks::SelectIn(Ptr<CIDEEditorTab> pTab)
{
	SIDEBookmark*	psBookmark;
	int				iLine;
	int				iColumn;
	int32			iNearest;
	int32			iDistance;
	int32			iBest;
	size			i;

	if (mpPane.IsNull() || !pTab->GetCaretPlace(&iLine, &iColumn))
	{
		return false;
	}
	iNearest = -1;
	iBest = MAX_INT32;
	for (i = 0; i < masBookmarks.NumElements(); i++)
	{
		psBookmark = masBookmarks.Get(i);
		if (psBookmark->szFile.Equals(pTab->GetFileName()))
		{
			iDistance = (psBookmark->iLine > iLine) ? psBookmark->iLine - iLine : iLine - psBookmark->iLine;
			if (iDistance < iBest)
			{
				iBest = iDistance;
				iNearest = (int32)i;
			}
		}
	}
	if (iNearest < 0)
	{
		return false;
	}

	ShowList(true);
	mpcContent->GetDock()->Activate(mpTool);
	for (i = 0; i < maiListed.NumElements(); i++)
	{
		if (maiListed.GetValue(i) == iNearest)
		{
			mpPane->SelectResult((int64)i + 1);
			break;
		}
	}
	mpcContent->GetWindow()->GetFocus()->SetFocus(mpPane->GetTree());
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A press in an editor's gutter, on its bookmark column: a bookmark there
// is taken off.
//
//////////////////////////////////////////////////////////////////////////
void CIDEBookmarks::IconClicked(CCodeEditor* pcEditor, SInt32Vec2 sIcon)
{
	Ptr<CIDEEditorTab>	pTab;
	size				i;
	int32				iBookmark;

	if (sIcon.x != IDE_GUTTER_BOOKMARKS)
	{
		return;
	}
	for (i = 0; i < mpcContent->GetDocuments()->NumTabs(); i++)
	{
		pTab = mpcContent->GetDocuments()->GetTab(i);
		if (&pTab->GetCodeEditor() == pcEditor)
		{
			iBookmark = FindBookmark(pTab->GetFileName(), sIcon.y);
			if (iBookmark >= 0)
			{
				RemoveBookmark((size)iBookmark);
				Changed(pTab->GetFileName(), NULL);
			}
			return;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// An edit of the open file szFile (CIDEDocumentAnchors::DocumentChanged): its
// bookmarks move with their lines.  The gutter shows them where they are
// at once; the list and the user's file catch up when the edits stop
// (Poll).
//
//////////////////////////////////////////////////////////////////////////
void CIDEBookmarks::AdjustPlaces(const char* szFile, SIDEPlaceChange* psChange)
{
	SIDEBookmark*	psBookmark;
	size			i;
	bool			bMoved;

	bMoved = false;
	for (i = 0; i < masBookmarks.NumElements(); i++)
	{
		psBookmark = masBookmarks.Get(i);
		psBookmark->iColumn = 0;
		if (psBookmark->szFile.Equals(szFile) && AdjustIDEPlace(&psBookmark->iLine, &psBookmark->iColumn, psChange))
		{
			bMoved = true;
		}
	}
	if (bMoved)
	{
		mbMoved = true;
		miMoved = GetDebugTickCount();
		mbMarksDue = true;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Each window tick: bookmarks that edits moved are shown where they are
// in the active editor's gutter; once the edits have stopped for
// IDE_BOOKMARKS_REFRESH the list is shown again and the user's file
// written.  Milliseconds until it should be looked at again, -1 if not
// until something changes.
//
//////////////////////////////////////////////////////////////////////////
int64 CIDEBookmarks::Poll(int64 iNow)
{
	Ptr<CIDEEditorTab>	pTab;

	if (mbMarksDue)
	{
		mbMarksDue = false;
		pTab = mpcContent->GetDocuments()->GetActiveTab();
		if (pTab.IsNotNull())
		{
			ShowBookmarks(pTab);
		}
	}
	if (!mbMoved)
	{
		return mbMarksDue ? IDE_BOOKMARKS_REFRESH : -1;
	}
	if (iNow - miMoved < IDE_BOOKMARKS_REFRESH)
	{
		return IDE_BOOKMARKS_REFRESH - (iNow - miMoved);
	}
	mbMoved = false;
	ShowList(true);
	mpcContent->GetUserFile()->Changed();
	return -1;
}


//////////////////////////////////////////////////////////////////////////
//
// Rows can be excluded, included and removed, as IntelliJ's Bookmarks
// window's; nothing reads an exclusion.  Rows removed: the list is made
// again without them.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEBookmarks::ExcludesResults(void) { return true; }
void CIDEBookmarks::ShowResultsAgain(CIDEResultsPane* pcPane) { ShowList(true); }


//////////////////////////////////////////////////////////////////////////
//
// The list shows the bookmarks where they are: no edit has moved them
// since Poll last showed it (what the script's placesshown waits for).
//
//////////////////////////////////////////////////////////////////////////
bool CIDEBookmarks::IsMovedShown(void)
{
	return !mbMoved;
}


//////////////////////////////////////////////////////////////////////////
//
// The Bookmarks tool window's tree: how many there are, then each file
// with a bookmark and under it its bookmarked lines in order, a mnemonic
// after its line.  Rows removed (Control+X) aren't shown, nor counted,
// and they and the excluded stay so while the bookmarks listed are the
// same, in the same files on the same lines.
//
//////////////////////////////////////////////////////////////////////////
void CIDEBookmarks::ShowList(bool bKeepSelected)
{
	Ptr<CTreeContainer>	pTree;
	CIDEFileLines		cLines;
	SIDEBookmark*		psBookmark;
	CChars				szText;
	CChars				szListed;
	size				i;
	size				j;
	size				uiCount;
	size				uiShown;
	int64				iSelectedData;
	int32				iRoot;
	int32				iFile;

	if (mpPane.IsNull())
	{
		return;
	}

	//By file (its name, then all of its path), then by line; those alike in the order they were made.
	maiListed.ReInit();
	for (i = 0; i < masBookmarks.NumElements(); i++)
	{
		maiListed.Add((int)i);
	}
	maiListed.TimSort(&CompareIDEBookmarksListed, &masBookmarks);

	//A bookmark added, removed or moved: what was excluded or removed is listed again.
	szListed.Init();
	for (i = 0; i < maiListed.NumElements(); i++)
	{
		psBookmark = masBookmarks.Get((size)maiListed.GetValue(i));
		szListed.Append(psBookmark->szFile);
		szListed.Append(':');
		szListed.Append(psBookmark->iLine);
		szListed.Append('\n');
	}
	if (!szListed.Equals(mszListed))
	{
		mpPane->ClearMarks();
		mszListed.Set(szListed);
	}
	szListed.Kill();

	pTree = mpPane->GetTree();
	iSelectedData = mpPane->BeginShow(bKeepSelected);
	if (masBookmarks.NumElements() == 0)
	{
		//Its toolbar and preview as for an empty tree (before, the show wasn't ended).
		mpPane->EndShow(iSelectedData);
		return;
	}
	uiShown = 0;
	for (i = 0; i < maiListed.NumElements(); i++)
	{
		uiShown += mpPane->IsResultRemoved((int64)i + 1) ? 0 : 1;
	}
	if (uiShown == 0)
	{
		mpPane->EndShow(iSelectedData);
		return;
	}
	szText.Init("Bookmarks  ");
	szText.Append((uint32)uiShown);
	iRoot = mpPane->AddTitle(szText.Text());
	szText.Kill();

	cLines.Init(&mpcContent->GetDocuments());
	for (i = 0; i < maiListed.NumElements(); i += uiCount)
	{
		psBookmark = masBookmarks.Get((size)maiListed.GetValue(i));
		for (uiCount = 1; (i + uiCount < maiListed.NumElements()) && masBookmarks.Get((size)maiListed.GetValue(i + uiCount))->szFile.Equals(psBookmark->szFile); uiCount++)
		{
		}
		uiShown = 0;
		for (j = i; j < i + uiCount; j++)
		{
			uiShown += mpPane->IsResultRemoved((int64)j + 1) ? 0 : 1;
		}
		if (uiShown == 0)
		{
			continue;
		}
		szText.Init("  ");
		szText.Append((uint32)uiShown);
		iFile = mpPane->AddFileGroup(iRoot, psBookmark->szFile.Text(), szText.Text());
		szText.Kill();
		for (j = i; j < i + uiCount; j++)
		{
			if (mpPane->IsResultRemoved((int64)j + 1))
			{
				continue;
			}
			psBookmark = masBookmarks.Get((size)maiListed.GetValue(j));
			szText.Init();
			if (psBookmark->cMnemonic != '\0')
			{
				szText.Append("  [");
				szText.Append(psBookmark->cMnemonic);
				szText.Append("]");
			}
			mpPane->AddResult(iFile, &cLines, psBookmark->szFile.Text(), psBookmark->iLine, 0, 0, szText.Empty() ? NULL : szText.Text(), (int64)j + 1);
			szText.Kill();
		}
	}
	cLines.Kill();
	mpPane->EndShow(iSelectedData);
}


//////////////////////////////////////////////////////////////////////////
//
// The results pane's source: where the bookmark a row is of is.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEBookmarks::GetResultLocation(CIDEResultsPane* pcPane, int64 iData, SIDELocation* psDest)
{
	SIDEBookmark*	psBookmark;

	if ((iData <= 0) || ((size)iData > maiListed.NumElements()))
	{
		return false;
	}
	psBookmark = masBookmarks.Get((size)maiListed.GetValue((size)iData - 1));
	psDest->Init(psBookmark->szFile.Text());
	psDest->iLine = psBookmark->iLine;
	psDest->iColumn = 0;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The solutions have gone: so have the bookmarks in them.  They aren't
// written: they are the workspace's that is closing, whose file has them.
//
//////////////////////////////////////////////////////////////////////////
void CIDEBookmarks::Clear(void)
{
	RemoveAll();
	mbMoved = false;
	ShowList(false);
}


//////////////////////////////////////////////////////////////////////////
//
// The user's file: <Bookmark File="..." Line="12" Mnemonic="1"/> for each,
// its line from 1.
//
//////////////////////////////////////////////////////////////////////////
void CIDEBookmarks::WriteUser(CXMLWriter* pcWriter)
{
	SIDEBookmark*	psBookmark;
	char			szMnemonic[2];
	size			i;

	for (i = 0; i < masBookmarks.NumElements(); i++)
	{
		psBookmark = masBookmarks.Get(i);
		pcWriter->Begin(IDE_BOOKMARK_TAG);
		pcWriter->Attribute("File", psBookmark->szFile.Text());
		pcWriter->Attribute("Line", (int32)(psBookmark->iLine + 1));
		if (psBookmark->cMnemonic != '\0')
		{
			szMnemonic[0] = psBookmark->cMnemonic;
			szMnemonic[1] = '\0';
			pcWriter->Attribute("Mnemonic", szMnemonic);
		}
		pcWriter->End();
	}
}


void CIDEBookmarks::ReadUser(CMarkupTag* pcRoot)
{
	CMarkupTag*		pcTag;
	STagIterator	sIterator;
	char*			szMnemonic;
	CChars			szPath;
	int				iLine;
	size			i;

	RemoveAll();
	for (pcTag = pcRoot ? pcRoot->GetTag(&sIterator) : NULL; pcTag; pcTag = pcRoot->GetNextTag(&sIterator))
	{
		if (StringCompare(pcTag->GetName(), IDE_BOOKMARK_TAG) != 0)
		{
			continue;
		}
		if (ReadPlace(pcTag, &szPath, &iLine))
		{
			if ((iLine > 0) && (FindBookmark(szPath.Text(), iLine - 1) < 0))
			{
				szMnemonic = pcTag->GetStringAttribute("Mnemonic");
				AddBookmark(szPath.Text(), iLine - 1, (szMnemonic && (FindMnemonic(szMnemonic[0]) < 0)) ? szMnemonic[0] : '\0');
			}
			szPath.Kill();
		}
	}
	mbMoved = false;
	ShowList(false);
	for (i = 0; i < mpcContent->GetDocuments()->NumTabs(); i++)
	{
		ShowBookmarks(mpcContent->GetDocuments()->GetTab(i));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// For checking: "Bookmarks: 2", then each as the list has them,
// "  Shapes.cpp:12 [1]".
//
//////////////////////////////////////////////////////////////////////////
void CIDEBookmarks::Print(CChars* pszDest)
{
	SIDEBookmark*	psBookmark;
	size			i;

	ShowList(true);
	pszDest->Append("Bookmarks: ");
	pszDest->Append((uint32)masBookmarks.NumElements());
	pszDest->Append('\n');
	for (i = 0; i < maiListed.NumElements(); i++)
	{
		psBookmark = masBookmarks.Get((size)maiListed.GetValue(i));
		pszDest->Append("  ");
		pszDest->Append(FindPathFileName(psBookmark->szFile.Text()));
		pszDest->Append(':');
		pszDest->Append((int32)(psBookmark->iLine + 1));
		if (psBookmark->cMnemonic != '\0')
		{
			pszDest->Append(" [");
			pszDest->Append(psBookmark->cMnemonic);
			pszDest->Append(']');
		}
		pszDest->Append('\n');
	}
}


Ptr<CIDEResultsPane> CIDEBookmarks::GetResultsPane(void) { return mpPane; }
Ptr<CDockPane> CIDEBookmarks::GetTool(void) const { return mpTool; }
Ptr<CPromptPopup> CIDEBookmarks::GetPrompt(void) const { return mpPrompt; }
Ptr<CMenuContainer> CIDEBookmarks::GetGutterMenu(void) const { return mpGutterMenu; }


//////////////////////////////////////////////////////////////////////////
//
// A renamed file's bookmarks are in it by its new name: marked in its tab
// again, and saved as moved ones are.
//
//////////////////////////////////////////////////////////////////////////
void CIDEBookmarks::FileRenamed(const char* szFrom, const char* szTo)
{
	size	i;
	bool	bRenamed;

	bRenamed = false;
	for (i = 0; i < masBookmarks.NumElements(); i++)
	{
		bRenamed |= RenameIDEFileName(&masBookmarks.Get(i)->szFile, szFrom, szTo);
	}
	if (bRenamed)
	{
		mbMoved = true;
		miMoved = GetDebugTickCount();
		mbMarksDue = true;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The IDE is closing: its previews let go of the documents.
//
//////////////////////////////////////////////////////////////////////////
void CIDEBookmarks::Detach(void)
{
	if (mpPane.IsNotNull())
	{
		mpPane->Detach();
	}
}


const char* CIDEBookmarks::GetResultsWindowName(void) { return "bookmarks"; }


//////////////////////////////////////////////////////////////////////////
//
// Its part of how the IDE was left, in the settings' file (see
// CIDESettings): its pane's, <Bookmarks NavigateWithSingleClick="true"
// .../> (before, it kept none).
//
//////////////////////////////////////////////////////////////////////////
void CIDEBookmarks::ReadSettings(CMarkupTag* pcSettings)
{
	CMarkupTag*				pcTag;
	Ptr<CIDEResultsPane>	pPane;

	pcTag = pcSettings->GetTag(IDE_BOOKMARKS_SETTINGS_TAG);
	pPane = GetResultsPane();
	if ((pcTag == NULL) || pPane.IsNull())
	{
		return;
	}
	pPane->ReadSettings(pcTag);
	pPane->RefreshToolbar();
}


void CIDEBookmarks::WriteSettings(CXMLWriter* pcWriter)
{
	Ptr<CIDEResultsPane>	pPane;

	pPane = GetResultsPane();
	if (pPane.IsNull())
	{
		return;
	}
	pcWriter->Begin(IDE_BOOKMARKS_SETTINGS_TAG);
	pPane->WriteSettings(pcWriter);
	pcWriter->End();
}


//////////////////////////////////////////////////////////////////////////
//
// Next and Previous Occurrence step through the bookmarks as listed, as
// through any results window's, as the user ruled (before, Bookmarks
// wasn't one that could be stepped).
//
//////////////////////////////////////////////////////////////////////////
bool CIDEBookmarks::Step(bool bNext, bool bKeepKeys)
{
	return mpPane->Step(bNext, bKeepKeys);
}


Ptr<CDockPane> CIDEBookmarks::GetSteppablePane(void) const { return mpTool; }
const char* CIDEBookmarks::GetSteppableName(void) { return "Bookmarks"; }
bool CIDEBookmarks::HasSteps(void) { return mpPane.IsNotNull() && (masBookmarks.NumElements() > 0); }
