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
#include <string.h>
#include "BaseLib/FileUtil.h"
#include "StandardLib/ClassDefines.h"
#include "IDEContent.h"
#include "IDENavigationHistory.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SIDENavigationPlace::Init(void)
{
	szFile.Init();
	uiProject = WORKSPACE_NO_PROJECT;
	iLine = 0;
	iColumn = 0;
}


void SIDENavigationPlace::Init(SIDENavigationPlace* psPlace)
{
	szFile.Init(psPlace->szFile);
	uiProject = psPlace->uiProject;
	iLine = psPlace->iLine;
	iColumn = psPlace->iColumn;
}


void SIDENavigationPlace::Kill(void)
{
	szFile.Kill();
}


void SIDENavigationPlace::Set(SIDENavigationPlace* psPlace)
{
	szFile.Set(psPlace->szFile);
	uiProject = psPlace->uiProject;
	iLine = psPlace->iLine;
	iColumn = psPlace->iColumn;
}


//////////////////////////////////////////////////////////////////////////
//
// The places killed, then the queue.
//
//////////////////////////////////////////////////////////////////////////
void CIDENavigationPlaces::Kill(void)
{
	size	i;

	for (i = 0; i < NumElements(); i++)
	{
		Get(i)->Kill();
	}
	CQueueIDENavigationPlaces::Kill();
}


void CIDENavigationPlaces::Clear(void)
{
	Kill();
	Init();
}


//////////////////////////////////////////////////////////////////////////
//
// A place added last, a copy of psPlace (an empty one if it is NULL),
// the first dropped if there are uiMost already.
//
//////////////////////////////////////////////////////////////////////////
SIDENavigationPlace* CIDENavigationPlaces::PushPlace(SIDENavigationPlace* psPlace, size uiMost)
{
	SIDENavigationPlace*	psNew;

	if (NumElements() >= uiMost)
	{
		Front()->Kill();
		Pop();
	}
	psNew = Push();
	if (psPlace)
	{
		psNew->Init(psPlace);
	}
	else
	{
		psNew->Init();
	}
	return psNew;
}


//////////////////////////////////////////////////////////////////////////
//
// An edit of the open file szFile: its places move with their text.
//
//////////////////////////////////////////////////////////////////////////
void CIDENavigationPlaces::AdjustPlaces(const char* szFile, SIDEPlaceChange* psChange)
{
	size	i;

	for (i = 0; i < NumElements(); i++)
	{
		if (Get(i)->szFile.Equals(szFile))
		{
			AdjustIDEPlace(&Get(i)->iLine, &Get(i)->iColumn, psChange);
		}
	}
}


bool CIDENavigationPlaces::HasFile(const char* szFile)
{
	size	i;

	for (i = 0; i < NumElements(); i++)
	{
		if (Get(i)->szFile.Equals(szFile))
		{
			return true;
		}
	}
	return false;
}


void CIDENavigationPlaces::RenameFile(const char* szFrom, const char* szTo)
{
	size	i;

	for (i = 0; i < NumElements(); i++)
	{
		RenameIDEFileName(&Get(i)->szFile, szFrom, szTo);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDENavigationHistory::Init(CIDEContent* pcContent)
{
	PreInit();
	mpcContent = pcContent;
	masBack.Init();
	masForward.Init();
	msSettled.Init();
	mbSettled = false;
	msLast.Init();
	mbLast = false;
	miLastChange = 0;
	miJumps = 0;
	mbMoving = false;
	masEdits.Init();
	muiEdit = 0;
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDENavigationHistory::Class(void)
{
	CIDEFeature::Class();
	U_Unknown(CIDENavigationPlaces, masBack);
	U_Unknown(CIDENavigationPlaces, masForward);
	U_Unknown(SIDENavigationPlace, msSettled);
	U_Bool(mbSettled);
	U_Unknown(SIDENavigationPlace, msLast);
	U_Bool(mbLast);
	U_Int64(miLastChange);
	U_Int32(miJumps);
	U_Bool(mbMoving);
	U_Unknown(CIDENavigationPlaces, masEdits);
	U_Size(muiEdit);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDENavigationHistory::Free(void)
{
	masEdits.Kill();
	msLast.Kill();
	msSettled.Kill();
	masForward.Kill();
	masBack.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Back and Forward, as IntelliJ's, while there is somewhere to go.
//
//////////////////////////////////////////////////////////////////////////
void CIDENavigationHistory::AddCommands(Ptr<CCommandSet> pCommands)
{
	pCommands->Add("Navigate.Back", "Back", "Control+Alt+Cursor Left", Ptr<CImageCel>(), this, &CIDENavigationHistory::NavigateBack)->SetEnabledCheck(this, &CIDENavigationHistory::CanGoBack);
	pCommands->Add("Navigate.Forward", "Forward", "Control+Alt+Cursor Right", Ptr<CImageCel>(), this, &CIDENavigationHistory::NavigateForward)->SetEnabledCheck(this, &CIDENavigationHistory::CanGoForward);
}


//////////////////////////////////////////////////////////////////////////
//
// Last and Next Edit Location: added with Recent Files' commands, in the
// order the keys are listed (CIDERecent::AddCommands).
//
//////////////////////////////////////////////////////////////////////////
void CIDENavigationHistory::AddEditCommands(Ptr<CCommandSet> pCommands)
{
	pCommands->Add("Navigate.LastEditLocation", "Last Edit Location", "Control+Shift+Backspace", Ptr<CImageCel>(), this, &CIDENavigationHistory::GoToLastEdit);
	pCommands->Add("Navigate.NextEditLocation", "Next Edit Location", "", Ptr<CImageCel>(), this, &CIDENavigationHistory::GoToNextEdit);
}


//////////////////////////////////////////////////////////////////////////
//
// The Navigate menu's Back and Forward, as IntelliJ's has them first.
//
//////////////////////////////////////////////////////////////////////////
void CIDENavigationHistory::AddNavigateItems(Ptr<CMenuContainer> pMenu)
{
	pMenu->AddItem(mpcContent->GetCommands()->Find("Navigate.Back"));
	pMenu->AddItem(mpcContent->GetCommands()->Find("Navigate.Forward"));
	pMenu->AddSeparator();
}


void CIDENavigationHistory::NavigateBack(void) { GoToLast(true); }
void CIDENavigationHistory::NavigateForward(void) { GoToLast(false); }
bool CIDENavigationHistory::CanGoBack(void) { return masBack.NumElements() > 0; }
bool CIDENavigationHistory::CanGoForward(void) { return masForward.NumElements() > 0; }
size CIDENavigationHistory::NumBack(void) const { return masBack.NumElements(); }
SIDENavigationPlace* CIDENavigationHistory::GetBackPlace(size uiIndex) { return masBack.Get(uiIndex); }  //The oldest is 0.


//////////////////////////////////////////////////////////////////////////
//
// A jump is starting (CIDEDocuments::OpenLocation or OpenFile): where the
// caret is now, in psFrom (initialised either way).  False if there is
// nowhere, or the jump is inside another, or Back or Forward is moving:
// nothing is to be recorded.  EndJump must follow.
//
//////////////////////////////////////////////////////////////////////////
bool CIDENavigationHistory::BeginJump(SIDENavigationPlace* psFrom)
{
	psFrom->Init();
	miJumps++;
	if ((miJumps > 1) || mbMoving)
	{
		return false;
	}
	return GetCurrentPlace(psFrom);
}


//////////////////////////////////////////////////////////////////////////
//
// The jump BeginJump started has ended: if it went (bJumped, and
// BeginJump said to record it) somewhere far from psFrom, psFrom goes on
// Back and Forward is cleared.  Where it went is where the caret has
// stayed.
//
//////////////////////////////////////////////////////////////////////////
void CIDENavigationHistory::EndJump(SIDENavigationPlace* psFrom, bool bJumped)
{
	SIDENavigationPlace	sTo;

	miJumps--;
	if (bJumped && (miJumps == 0))
	{
		sTo.Init();
		if (GetCurrentPlace(&sTo) && IsFar(psFrom, &sTo))
		{
			Push(psFrom, true);
		}
		sTo.Kill();
	}
	if (miJumps == 0)
	{
		Arrived();
	}
	psFrom->Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The caret was put somewhere by the IDE, not the user (a line to go to,
// where the debugger stopped): it isn't a move to record, and where it is
// is where it has stayed.
//
//////////////////////////////////////////////////////////////////////////
void CIDENavigationHistory::CaretPlaced(void)
{
	if (miJumps == 0)
	{
		Arrived();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Each window tick: a caret moved far from where it last stayed put (a
// click, Control+End, another tab) puts that place on Back.  A place is
// where the caret stays for IDE_NAVIGATION_SETTLE, so paging through a
// file records only where it started.  Milliseconds until it should be
// looked at again, -1 if not until something changes.
//
//////////////////////////////////////////////////////////////////////////
int64 CIDENavigationHistory::Poll(int64 iNow)
{
	SIDENavigationPlace	sNow;
	int64				iWait;

	sNow.Init();
	iWait = -1;
	if (!GetCurrentPlace(&sNow))
	{
		mbLast = false;
	}
	else if (!mbLast || !sNow.szFile.EqualsIgnoreCase(msLast.szFile) || (sNow.iLine != msLast.iLine) || (sNow.iColumn != msLast.iColumn))
	{
		if (mbSettled && IsFar(&msSettled, &sNow))
		{
			Push(&msSettled, true);
			mbSettled = false;
		}
		msLast.Set(&sNow);
		mbLast = true;
		miLastChange = iNow;
		iWait = IDE_NAVIGATION_SETTLE;
	}
	else if (!mbSettled || !msSettled.szFile.EqualsIgnoreCase(sNow.szFile) || (msSettled.iLine != sNow.iLine) || (msSettled.iColumn != sNow.iColumn))
	{
		if (iNow - miLastChange >= IDE_NAVIGATION_SETTLE)
		{
			msSettled.Set(&sNow);
			mbSettled = true;
		}
		else
		{
			iWait = IDE_NAVIGATION_SETTLE - (iNow - miLastChange);
		}
	}
	sNow.Kill();
	return iWait;
}


//////////////////////////////////////////////////////////////////////////
//
// Back (Control+Alt+Left), or Forward (Control+Alt+Right) if bBack is
// false: to the last place on its list whose file can be opened and which
// isn't the line the caret is on.  Those after it (a file deleted since)
// are dropped, and where the caret is now is put on the other list.  If
// there is no such place the caret and the other list stay as they are,
// and the status line says which file couldn't be opened.
//
//////////////////////////////////////////////////////////////////////////
void CIDENavigationHistory::GoToLast(bool bBack)
{
	CIDENavigationPlaces*	pasPlaces;
	SIDENavigationPlace		sPlace;
	SIDENavigationPlace		sNow;
	CChars					szStatus;
	CChars					szName;
	CFileUtil				cFileUtil;
	bool					bNow;
	bool					bGone;

	pasPlaces = bBack ? &masBack : &masForward;
	sNow.Init();
	bNow = GetCurrentPlace(&sNow);
	szName.Init();
	bGone = false;
	while (!bGone && (pasPlaces->NumElements() > 0))
	{
		sPlace.Init(pasPlaces->Back());
		pasPlaces->Back()->Kill();
		pasPlaces->RemoveBack();
		if (!bNow || !IsSameLine(&sPlace, &sNow))
		{
			bGone = Go(&sPlace);
			if (!bGone)
			{
				szName.Clear();
				cFileUtil.GetFileName(&szName, sPlace.szFile.Text());
			}
		}
		sPlace.Kill();
	}

	if (bGone && bNow)
	{
		if (bBack)
		{
			masForward.Push()->Init(&sNow);
		}
		else
		{
			Push(&sNow, false);
		}
	}
	else if (!bGone && !szName.Empty())
	{
		szStatus.Init(bBack ? "Can't go back: " : "Can't go forward: ");
		szStatus.Append(&szName);
		szStatus.Append(" can't be opened.");
		mpcContent->ShowStatus(szStatus.Text());
		szStatus.Kill();
	}
	szName.Kill();
	sNow.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The place's file opened (again, if it was closed) with its caret there,
// as near as the file has it now, its editor having the keys.  Nothing is
// recorded.
//
//////////////////////////////////////////////////////////////////////////
bool CIDENavigationHistory::Go(SIDENavigationPlace* psPlace)
{
	Ptr<CIDEEditorTab>	pTab;
	Ptr<CTextArea>		pEditor;
	int32				iLine;
	bool				bResult;

	mbMoving = true;
	bResult = mpcContent->GetDocuments()->OpenFile(psPlace->szFile.Text(), psPlace->uiProject);
	pTab = mpcContent->GetDocuments()->GetActiveTab();
	if (bResult && pTab.IsNotNull())
	{
		pEditor = pTab->GetEditor();
		iLine = psPlace->iLine;
		if ((size)iLine >= pEditor->NumLines())
		{
			iLine = (int32)pEditor->NumLines() - 1;
		}
		mpcContent->GetDocuments()->SetCaretPlace(iLine, psPlace->iColumn);
		mpcContent->GetDocuments()->FocusActiveEditor();
	}
	mbMoving = false;
	Arrived();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Where the caret is now is where it has stayed, for the next move far
// from it to be recorded from.
//
//////////////////////////////////////////////////////////////////////////
void CIDENavigationHistory::Arrived(void)
{
	mbLast = GetCurrentPlace(&msLast);
	mbSettled = mbLast;
	if (mbSettled)
	{
		msSettled.Set(&msLast);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The active editor's caret, false if no file's editor is active.
//
//////////////////////////////////////////////////////////////////////////
bool CIDENavigationHistory::GetCurrentPlace(SIDENavigationPlace* psDest)
{
	Ptr<CIDEEditorTab>	pTab;
	Ptr<CTextArea>		pEditor;
	size				uiPosition;
	size				uiLine;

	pTab = mpcContent->GetDocuments()->GetActiveTab();
	if (pTab.IsNull())
	{
		return false;
	}
	pEditor = pTab->GetEditor();
	uiPosition = pEditor->GetCaretPosition();
	uiLine = pEditor->FindLine(uiPosition);
	psDest->szFile.Set(pTab->GetFileName());
	psDest->uiProject = pTab->GetProject();
	psDest->iLine = (int32)uiLine;
	psDest->iColumn = (int32)(uiPosition - pEditor->GetLineStart(uiLine));
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether psTo is somewhere else: another file, or IDE_NAVIGATION_FAR_LINES
// or more lines away.
//
//////////////////////////////////////////////////////////////////////////
bool CIDENavigationHistory::IsFar(SIDENavigationPlace* psFrom, SIDENavigationPlace* psTo)
{
	int32	iLines;

	if (!psFrom->szFile.EqualsIgnoreCase(psTo->szFile))
	{
		return true;
	}
	iLines = psTo->iLine - psFrom->iLine;
	return (iLines >= IDE_NAVIGATION_FAR_LINES) || (iLines <= -IDE_NAVIGATION_FAR_LINES);
}


bool CIDENavigationHistory::IsSameLine(SIDENavigationPlace* psOne, SIDENavigationPlace* psOther) { return psOne->szFile.EqualsIgnoreCase(psOther->szFile) && (psOne->iLine == psOther->iLine); }


//////////////////////////////////////////////////////////////////////////
//
// psPlace on Back, unless it is the last there already; the oldest goes
// past IDE_NAVIGATION_MAXIMUM.  With bClearForward (a new move, not
// Forward) Forward is cleared, as a browser's is.
//
//////////////////////////////////////////////////////////////////////////
void CIDENavigationHistory::Push(SIDENavigationPlace* psPlace, bool bClearForward)
{
	SIDENavigationPlace*	psTail;

	if (bClearForward)
	{
		masForward.Clear();
	}
	psTail = masBack.Back();
	if (psTail && IsSameLine(psTail, psPlace))
	{
		return;
	}
	masBack.PushPlace(psPlace, IDE_NAVIGATION_MAXIMUM);
}


//////////////////////////////////////////////////////////////////////////
//
// An edit of the open file szFile (CIDEDocumentAnchors::DocumentChanged): the
// places in it move with their text.
//
//////////////////////////////////////////////////////////////////////////
void CIDENavigationHistory::AdjustPlaces(const char* szFile, SIDEPlaceChange* psChange)
{
	masBack.AdjustPlaces(szFile, psChange);
	masForward.AdjustPlaces(szFile, psChange);
	AdjustPlace(&msSettled, szFile, psChange);
	AdjustPlace(&msLast, szFile, psChange);
	masEdits.AdjustPlaces(szFile, psChange);
}


void CIDENavigationHistory::AdjustPlace(SIDENavigationPlace* psPlace, const char* szFile, SIDEPlaceChange* psChange)
{
	if (psPlace->szFile.Equals(szFile))
	{
		AdjustIDEPlace(&psPlace->iLine, &psPlace->iColumn, psChange);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// "back [Calculator.cpp:367, ...] forward [...]", lines from 1, the
// nearest last, for the script's checks.
//
//////////////////////////////////////////////////////////////////////////
void CIDENavigationHistory::Print(CChars* pszDest)
{
	pszDest->Append("back [");
	PrintPlaces(&masBack, pszDest);
	pszDest->Append("] forward [");
	PrintPlaces(&masForward, pszDest);
	pszDest->Append("]");
}


void CIDENavigationHistory::PrintPlaces(CQueueIDENavigationPlaces* pasPlaces, CChars* pszDest)
{
	CFileUtil	cFileUtil;
	CChars		szName;
	size		i;

	for (i = 0; i < pasPlaces->NumElements(); i++)
	{
		if (i > 0)
		{
			pszDest->Append(", ");
		}
		szName.Init();
		cFileUtil.GetFileName(&szName, pasPlaces->Get(i)->szFile.Text());
		pszDest->Append(szName);
		pszDest->Append(':');
		pszDest->Append(pasPlaces->Get(i)->iLine + 1);
		szName.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Its places in a renamed file are in it by its new name.
//
//////////////////////////////////////////////////////////////////////////
void CIDENavigationHistory::FileRenamed(const char* szFrom, const char* szTo)
{
	masBack.RenameFile(szFrom, szTo);
	masForward.RenameFile(szFrom, szTo);
	RenameIDEFileName(&msSettled.szFile, szFrom, szTo);
	RenameIDEFileName(&msLast.szFile, szFrom, szTo);
	masEdits.RenameFile(szFrom, szTo);
}


//////////////////////////////////////////////////////////////////////////
//
// An edit of an open file (CIDEDocumentAnchors::DocumentChanged), after the
// places have followed it: where it ended is a place edited, the last one
// again if it is near it.  Last Edit Location starts from the newest.
//
//////////////////////////////////////////////////////////////////////////
void CIDENavigationHistory::FileEdited(const char* szFile, SIDEPlaceChange* psChange)
{
	SIDENavigationPlace*	psPlace;
	int32					iLine;
	int32					iColumn;

	//Where the caret is left: after text put in, or where text was taken out.
	iLine = (int32)psChange->psChange->uiLine;
	iColumn = psChange->iColumn;
	if (psChange->psChange->eChange == TDC_Inserted)
	{
		iLine = (int32)psChange->psChange->LastLine();
		iColumn = psChange->iLastLength;
	}
	psPlace = (masEdits.NumElements() > 0) ? masEdits.Back() : NULL;
	if ((psPlace == NULL) || !psPlace->szFile.Equals(szFile) || (psPlace->iLine > iLine + IDE_NAVIGATION_EDIT_LINES) || (iLine > psPlace->iLine + IDE_NAVIGATION_EDIT_LINES))
	{
		psPlace = masEdits.PushPlace(NULL, IDE_NAVIGATION_EDITS);
		psPlace->szFile.Set(szFile);
		psPlace->uiProject = mpcContent->GetCodeModel()->FindProjectOfFile(szFile);
	}
	psPlace->iLine = iLine;
	psPlace->iColumn = iColumn;
	muiEdit = masEdits.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
// Last Edit Location (Control+Shift+Backspace): the caret goes to the
// place edited before the one it is at (the newest, the first time), and
// Next Edit Location to the one after.  False, the status line saying so,
// with none that way.
//
//////////////////////////////////////////////////////////////////////////
bool CIDENavigationHistory::GoToEdit(size uiEdit)
{
	SIDENavigationPlace*	psPlace;
	SIDELocation			sLocation;
	bool					bResult;

	psPlace = masEdits.Get(uiEdit);
	sLocation.Init(psPlace->szFile.Text());
	sLocation.iLine = psPlace->iLine;
	sLocation.iColumn = psPlace->iColumn;
	bResult = mpcContent->GetDocuments()->OpenLocation(&sLocation);
	sLocation.szFileName.Kill();
	if (bResult)
	{
		muiEdit = uiEdit;
	}
	return bResult;
}


bool CIDENavigationHistory::GoToLastEdit(void)
{
	Ptr<CIDEEditorTab>		pTab;
	SIDENavigationPlace*	psPlace;
	size					uiEdit;
	int						iLine;
	int						iColumn;

	if ((masEdits.NumElements() == 0) || (muiEdit == 0))
	{
		mpcContent->ShowStatus((masEdits.NumElements() == 0) ? "Nothing has been edited yet." : "There is no edit location before this one.");
		return false;
	}
	uiEdit = muiEdit - 1;

	//Already there (the caret hasn't left where it last edited): the one before it.
	pTab = mpcContent->GetDocuments()->GetActiveTab();
	psPlace = masEdits.Get(uiEdit);
	if ((muiEdit == masEdits.NumElements()) && (uiEdit > 0) && pTab.IsNotNull() && pTab->GetCaretPlace(&iLine, &iColumn) && (iLine == psPlace->iLine) && psPlace->szFile.Equals(pTab->GetFileName()))
	{
		uiEdit--;
	}
	return GoToEdit(uiEdit);
}


bool CIDENavigationHistory::GoToNextEdit(void)
{
	if (muiEdit + 1 >= masEdits.NumElements())
	{
		mpcContent->ShowStatus("There is no edit location after this one.");
		return false;
	}
	return GoToEdit(muiEdit + 1);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a place in szFile was edited this session (Recent Files' Show
// Edited Only).
//
//////////////////////////////////////////////////////////////////////////
bool CIDENavigationHistory::HasEdit(const char* szFile)
{
	return masEdits.HasFile(szFile);
}


size CIDENavigationHistory::NumEdits(void) const { return masEdits.NumElements(); }
SIDENavigationPlace* CIDENavigationHistory::GetEdit(size uiIndex) { return masEdits.Get(uiIndex); }  //The oldest is 0.


//////////////////////////////////////////////////////////////////////////
//
// The solutions have gone: so have the places edited in them.
//
//////////////////////////////////////////////////////////////////////////
void CIDENavigationHistory::ClearEdits(void)
{
	masEdits.Clear();
	muiEdit = 0;
}


//////////////////////////////////////////////////////////////////////////
//
// For checking: "Edit locations: 2 at 1".
//
//////////////////////////////////////////////////////////////////////////
void CIDENavigationHistory::PrintEdits(CChars* pszDest)
{
	pszDest->Append("Edit locations: ");
	pszDest->Append((uint32)masEdits.NumElements());
	pszDest->Append(" at ");
	pszDest->Append((uint32)muiEdit);
	pszDest->Append('\n');
}
