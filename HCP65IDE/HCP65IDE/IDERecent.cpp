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
#include "BaseLib/DebugOutput.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/MarkupTag.h"
#include "BaseLib/StringHelper.h"
#include "BaseLib/XMLWriter.h"
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "IDEContent.h"
#include "IDERecent.h"


#define IDE_RECENT_FILE_TAG		"RecentFile"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDERecent::Init(CIDEContent* pcContent)
{
	PreInit();
	mpcContent = pcContent;
	masFiles.Init();
	maszClosed.Init();
	meChooser = IRC_None;
	maiSelectIn.Init();
	mbChangedOnly = false;
	mbEditedOnly = false;
	mbDirty = false;
	miDirty = 0;
	mbLettingGo = false;
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDERecent::Class(void)
{
	CIDEFeature::Class();
	U_Unknown(CArrayIDERecentFiles, masFiles);
	U_Unknown(CArrayChars, maszClosed);
	M_Pointer(mpChooser);
	U_Enum(meChooser);
	U_Unknown(CArrayInt, maiSelectIn);
	U_Bool(mbChangedOnly);
	U_Bool(mbEditedOnly);
	U_Bool(mbDirty);
	U_Int64(miDirty);
	U_Bool(mbLettingGo);
}


//////////////////////////////////////////////////////////////////////////
//
// An object's memory is freed without its destructor running, so it
// takes itself off what it listens to.
//
//////////////////////////////////////////////////////////////////////////
void CIDERecent::Free(void)
{
	if (mpChooser.IsNotNull())
	{
		mpChooser->GetChosenEvent()->Remove(this);
		mpChooser->GetButtonClickEvent()->Remove(this);
	}
	RemoveAll();
	maszClosed.Kill();
	maiSelectIn.Kill();
	masFiles.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Navigate's and Window's, with IntelliJ IDEA's keys: the edit locations'
// and the Switcher's among them, in the order the keys are listed.
//
//////////////////////////////////////////////////////////////////////////
void CIDERecent::AddCommands(Ptr<CCommandSet> pCommands)
{
	pCommands->Add("Navigate.RecentFiles", "Recent Files", "Control+E", Ptr<CImageCel>(), this, &CIDERecent::ShowRecentFiles);
	pCommands->Add("Navigate.RecentLocations", "Recent Locations", "Control+Shift+E", Ptr<CImageCel>(), this, &CIDERecent::ShowRecentLocations);
	mpcContent->GetNavigationHistory()->AddEditCommands(pCommands);
	pCommands->Add("Navigate.SelectIn", "Select In...", "Alt+F1", Ptr<CImageCel>(), this, &CIDERecent::ShowSelectIn)->SetEnabledCheck(this, &CIDERecent::HasEditor);
	mpcContent->GetSwitcher()->AddCommands(pCommands);
	pCommands->Add("Window.ReopenClosedTab", "Reopen Closed Tab", "", Ptr<CImageCel>(), this, &CIDERecent::ReopenClosedTab)->SetEnabledCheck(this, &CIDERecent::CanReopenClosedTab);
}


void CIDERecent::AddNavigateItems(Ptr<CMenuContainer> pMenu)
{
	pMenu->AddItem(mpcContent->GetCommands()->Find("Navigate.RecentFiles"));
	pMenu->AddItem(mpcContent->GetCommands()->Find("Navigate.RecentLocations"));
	pMenu->AddItem(mpcContent->GetCommands()->Find("Navigate.LastEditLocation"));
	pMenu->AddItem(mpcContent->GetCommands()->Find("Navigate.NextEditLocation"));
	pMenu->AddItem(mpcContent->GetCommands()->Find("Navigate.SelectIn"));
}


void CIDERecent::AddWindowItems(Ptr<CMenuContainer> pMenu)
{
	pMenu->AddItem(mpcContent->GetCommands()->Find("Window.ReopenClosedTab"));
}


bool CIDERecent::HasEditor(void) { return HasActiveTab(); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 CIDERecent::FindFile(const char* szFile)
{
	size	i;

	for (i = 0; i < masFiles.NumElements(); i++)
	{
		if (masFiles.Get(i)->szFile.Equals(szFile))
		{
			return (int32)i;
		}
	}
	return -1;
}


void CIDERecent::RemoveAll(void)
{
	size	i;

	for (i = 0; i < masFiles.NumElements(); i++)
	{
		masFiles.Get(i)->szFile.Kill();
	}
	masFiles.ReInit();
}


//////////////////////////////////////////////////////////////////////////
//
// A file is remembered with where its caret is: the most recent
// (bFront) or where it was in the list, the last if it wasn't.  The
// oldest go once there are too many.
//
//////////////////////////////////////////////////////////////////////////
void CIDERecent::Remember(const char* szFile, int32 iLine, int32 iColumn, bool bFront)
{
	SIDERecentFile*	psFile;
	SIDERecentFile	sFile;
	int32			iFile;

	iFile = FindFile(szFile);
	if (iFile >= 0)
	{
		psFile = masFiles.Get((size)iFile);
		psFile->iLine = iLine;
		psFile->iColumn = iColumn;
		if (bFront && (iFile > 0))
		{
			memcpy(&sFile, psFile, sizeof(SIDERecentFile));
			masFiles.RemoveAt((size)iFile);
			masFiles.InsertAt(&sFile, 0);
		}
		return;
	}
	sFile.szFile.Init(szFile);
	sFile.iLine = iLine;
	sFile.iColumn = iColumn;
	masFiles.InsertAt(&sFile, bFront ? 0 : masFiles.NumElements());
	while (masFiles.NumElements() > IDE_RECENT_FILES)
	{
		masFiles.Tail()->szFile.Kill();
		masFiles.RemoveAt(masFiles.NumElements() - 1);
	}
}


void CIDERecent::RecentChanged(void)
{
	if (!mbDirty)
	{
		mbDirty = true;
		miDirty = GetDebugTickCount();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A tab was chosen (CIDEContent::DocumentSelected): its file is the most
// recent.
//
//////////////////////////////////////////////////////////////////////////
void CIDERecent::FileShown(Ptr<CIDEEditorTab> pTab)
{
	int	iLine;
	int	iColumn;

	if (pTab.IsNull() || mbLettingGo)
	{
		return;
	}
	if ((masFiles.NumElements() > 0) && masFiles.Get(0)->szFile.Equals(pTab->GetFileName()))
	{
		return;
	}
	if (!pTab->GetCaretPlace(&iLine, &iColumn))
	{
		iLine = 0;
		iColumn = 0;
	}
	Remember(pTab->GetFileName(), iLine, iColumn, true);
	RecentChanged();
}


//////////////////////////////////////////////////////////////////////////
//
// A tab is closing (CIDEContent::PaneClosed): where its caret is, is
// where it reopens, and it is the last closed.
//
//////////////////////////////////////////////////////////////////////////
void CIDERecent::FileClosed(Ptr<CIDEEditorTab> pTab)
{
	int	iLine;
	int	iColumn;

	if (pTab.IsNull() || mbLettingGo)
	{
		return;
	}
	if (!pTab->GetCaretPlace(&iLine, &iColumn))
	{
		iLine = 0;
		iColumn = 0;
	}
	Remember(pTab->GetFileName(), iLine, iColumn, false);
	maszClosed.Add(pTab->GetFileName());
	RecentChanged();
}


//////////////////////////////////////////////////////////////////////////
//
// The workspace is about to close its files: the user's file has changed,
// to be written with the open ones' carets where they are (WriteUser:
// CIDESolutions::LetGoOfWorkspace has it written before the tabs close),
// and the tabs' closing isn't remembered as the user's (until Clear).
//
//////////////////////////////////////////////////////////////////////////
void CIDERecent::LetGo(void)
{
	if (masFiles.NumElements() > 0)
	{
		mpcContent->GetUserFile()->Changed();
	}
	mbDirty = false;
	mbLettingGo = true;
}


//////////////////////////////////////////////////////////////////////////
//
// The solutions have gone: so has where the user was in them.
//
//////////////////////////////////////////////////////////////////////////
void CIDERecent::Clear(void)
{
	RemoveAll();
	maszClosed.ReInit();
	mbDirty = false;
	mbLettingGo = false;
}


//////////////////////////////////////////////////////////////////////////
//
// Each window tick: the user's file is written a while after the recent
// files last changed, where settings are kept.  Milliseconds until it
// should be looked at again, -1 if not until something changes.
//
//////////////////////////////////////////////////////////////////////////
int64 CIDERecent::Poll(int64 iNow)
{
	if (!mbDirty)
	{
		return -1;
	}
	if (iNow - miDirty < IDE_RECENT_WRITE)
	{
		return IDE_RECENT_WRITE - (iNow - miDirty);
	}
	mbDirty = false;
	mpcContent->GetUserFile()->Changed();
	return -1;
}


//////////////////////////////////////////////////////////////////////////
//
// The chooser, begun for one of its uses.
//
//////////////////////////////////////////////////////////////////////////
void CIDERecent::BeginChooser(EIDERecentChooser eChooser, const char* szTitle, bool bFilter, bool bPreview, const char* szButton)
{
	if (mpChooser.IsNull())
	{
		OMallocHeld<CIDEChooser>(mpChooser, mpcContent);
		mpChooser->GetChosenEvent()->Add(this, &CIDERecent::Chosen);
		mpChooser->GetButtonClickEvent()->Add(this, &CIDERecent::ButtonClicked);
	}
	meChooser = eChooser;
	mpChooser->Begin(szTitle, bFilter, bPreview, szButton);
	mpChooser->SetSelectName(false);
	mpChooser->SetGoesToChosen((eChooser == IRC_Files) || (eChooser == IRC_Locations));
}


//////////////////////////////////////////////////////////////////////////
//
// Recent Files (Control+E): the files shown in editors but the active
// one, the open ones first, each most recent first; the first is the
// file shown before this one.  Typing filters.  Choosing one opens it
// where its caret was.  With Show Edited Only, its button, only the files
// that have a place edited this session.  False, the status line saying
// so, with none.
//
//////////////////////////////////////////////////////////////////////////
bool CIDERecent::ShowRecentFiles(void)
{
	Ptr<CIDEEditorTab>	pActive;
	Ptr<CIDEEditorTab>	pTab;
	SIDERecentFile*		psFile;
	size				i;
	size				uiPass;
	size				uiAdded;
	int					iLine;
	int					iColumn;

	pActive = mpcContent->GetDocuments()->GetActiveTab();
	BeginChooser(IRC_Files, mbEditedOnly ? "Recent Files: Edited" : "Recent Files", true, false, mbEditedOnly ? "Show All" : "Show Edited Only");
	uiAdded = 0;
	for (uiPass = 0; uiPass < 2; uiPass++)
	{
		for (i = 0; i < masFiles.NumElements(); i++)
		{
			psFile = masFiles.Get(i);
			pTab = mpcContent->GetDocuments()->FindTab(psFile->szFile.Text());
			if ((pTab.IsNotNull() != (uiPass == 0)) || (pTab.IsNotNull() && (pTab == pActive)))
			{
				continue;
			}
			if (mbEditedOnly && !IsEdited(psFile->szFile.Text()))
			{
				continue;
			}
			iLine = psFile->iLine;
			iColumn = psFile->iColumn;
			if (pTab.IsNotNull())
			{
				pTab->GetCaretPlace(&iLine, &iColumn);
			}
			mpChooser->AddFilePlace(psFile->szFile.Text(), iLine, iColumn);
			uiAdded++;
		}
	}
	if (uiAdded == 0)
	{
		if (mbEditedOnly)
		{
			//None of the others was edited: all of them are listed instead, if there are any.
			mbEditedOnly = false;
			mpcContent->ShowStatus("No other recent file has been edited: every recent file is listed.");
			if (ShowRecentFiles())
			{
				return true;
			}
		}
		mpcContent->ShowStatus("There are no other recent files.");
		return false;
	}
	return mpChooser->OpenAtWindowTop(0);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a place edited this session is in the file.
//
//////////////////////////////////////////////////////////////////////////
bool CIDERecent::IsEdited(const char* szFile)
{
	return mpcContent->GetNavigationHistory()->HasEdit(szFile);
}


//////////////////////////////////////////////////////////////////////////
//
// Recent Locations (Control+Shift+E): the places Back has, the newest
// first, or with Show Changed Only the places edited; each row its line's
// text with its file and line after it, and the code previewed.  A place
// on the line of the one listed before it isn't listed again.
//
//////////////////////////////////////////////////////////////////////////
bool CIDERecent::ShowRecentLocations(void)
{
	CIDENavigationHistory*	pcHistory;
	CIDEFileLines			cLines;
	SIDENavigationPlace*	psPlace;
	SIDELocation			sLocation;
	CChars					szName;
	CChars					szWhere;
	const char*				szLastFile;
	size					uiNumPlaces;
	size					uiAdded;
	size					i;
	int32					iLastLine;

	pcHistory = &mpcContent->GetNavigationHistory();
	uiNumPlaces = mbChangedOnly ? pcHistory->NumEdits() : pcHistory->NumBack();
	BeginChooser(IRC_Locations, mbChangedOnly ? "Recent Locations: Changed" : "Recent Locations", true, true, mbChangedOnly ? "Show All" : "Show Changed Only");
	cLines.Init(&mpcContent->GetDocuments());
	szLastFile = NULL;
	iLastLine = -1;
	uiAdded = 0;
	for (i = uiNumPlaces; i > 0; i--)
	{
		psPlace = mbChangedOnly ? pcHistory->GetEdit(i - 1) : pcHistory->GetBackPlace(i - 1);
		if (szLastFile && (psPlace->iLine == iLastLine) && psPlace->szFile.Equals(szLastFile))
		{
			continue;
		}
		szLastFile = psPlace->szFile.Text();
		iLastLine = psPlace->iLine;

		szName.Init();
		cLines.AppendLine(psPlace->szFile.Text(), psPlace->iLine, &szName);
		szName.Replace("\t", " ");
		szName.StripWhitespace();
		while (szName.Contains("  "))
		{
			szName.Replace("  ", " ");
		}
		if (szName.Empty())
		{
			szName.Append("(an empty line)");
		}
		szWhere.Init(GetIDEFileNamePart(psPlace->szFile.Text()));
		szWhere.Append(':');
		szWhere.Append((int32)(psPlace->iLine + 1));
		sLocation.Init(psPlace->szFile.Text());
		sLocation.iLine = psPlace->iLine;
		sLocation.iColumn = psPlace->iColumn;
		mpChooser->AddPlace(szName.Text(), szWhere.Text(), mpChooser->GetFileIcon(psPlace->szFile.Text()), &sLocation);
		sLocation.szFileName.Kill();
		szWhere.Kill();
		szName.Kill();
		uiAdded++;
	}
	cLines.Kill();
	if (uiAdded == 0)
	{
		if (mbChangedOnly)
		{
			//Nothing edited: all of them are shown instead, if there are any.
			mbChangedOnly = false;
			if (pcHistory->NumBack() > 0)
			{
				mpcContent->ShowStatus("Nothing has been edited yet: every recent location is listed.");
				return ShowRecentLocations();
			}
		}
		mpcContent->ShowStatus("There are no recent locations yet.");
		return false;
	}
	return mpChooser->OpenAtWindowTop(0);
}


//////////////////////////////////////////////////////////////////////////
//
// Recent Locations' button, and Recent Files': the other list, at the
// next tick, once the chooser that was clicked has closed.
//
//////////////////////////////////////////////////////////////////////////
void CIDERecent::ButtonClicked(void)
{
	if (meChooser == IRC_Locations)
	{
		mbChangedOnly = !mbChangedOnly;
		mpcContent->GetWindow()->Post(this, &CIDERecent::ReopenLocations);
	}
	else if (meChooser == IRC_Files)
	{
		mbEditedOnly = !mbEditedOnly;
		mpcContent->GetWindow()->Post(this, &CIDERecent::ReopenFiles);
	}
}


void CIDERecent::ReopenLocations(void)
{
	ShowRecentLocations();
}


void CIDERecent::ReopenFiles(void)
{
	ShowRecentFiles();
}


//////////////////////////////////////////////////////////////////////////
//
// Select In (Alt+F1): where the active file can be shown selected.
//
//////////////////////////////////////////////////////////////////////////
bool CIDERecent::ShowSelectIn(void)
{
	Ptr<CIDEEditorTab>	pTab;
	SIDELocation		sLocation;
	size				i;
	const char*			aszTargets[ISI_Count] = { "Solution Explorer", "Structure", "Bookmarks", "Problems" };

	if (!HasEditor())
	{
		return false;
	}
	pTab = mpcContent->GetDocuments()->GetActiveTab();

	//Each target only where it applies: Bookmarks for a file with a bookmark, Problems for one with a problem.
	maiSelectIn.ReInit();
	maiSelectIn.Add(ISI_SolutionExplorer);
	maiSelectIn.Add(ISI_Structure);
	if (mpcContent->GetBookmarks()->HasBookmarkIn(pTab->GetFileName()))
	{
		maiSelectIn.Add(ISI_Bookmarks);
	}
	if (pTab->GetProblems()->NumProblems() > 0)
	{
		maiSelectIn.Add(ISI_Problems);
	}
	BeginChooser(IRC_SelectIn, "Select In", false, false, NULL);
	for (i = 0; i < maiSelectIn.NumElements(); i++)
	{
		sLocation.Init();
		mpChooser->AddPlace(aszTargets[maiSelectIn.GetValue(i)], "", -1, &sLocation);
		sLocation.szFileName.Kill();
	}
	return mpChooser->OpenAtWindowTop(0);
}


//////////////////////////////////////////////////////////////////////////
//
// One was chosen that the chooser doesn't go to itself: Select In's
// target shows the active file selected.
//
//////////////////////////////////////////////////////////////////////////
void CIDERecent::Chosen(void)
{
	int32	iChosen;

	iChosen = mpChooser->GetChosenIndex();
	if ((iChosen < 0) || (meChooser != IRC_SelectIn) || ((size)iChosen >= maiSelectIn.NumElements()))
	{
		return;
	}
	switch (maiSelectIn.GetValue((size)iChosen))
	{
	case ISI_SolutionExplorer:
		mpcContent->GetSolutions()->ShowActiveFileInExplorer();
		mpcContent->GetDock()->Activate(mpcContent->GetSolutions()->GetExplorerTool());
		mpcContent->GetWindow()->GetFocus()->SetFocus(mpcContent->GetSolutions()->GetExplorer()->GetTree());
		break;
	case ISI_Structure:
		mpcContent->GetStructure()->ShowStructureWindow();
		break;
	case ISI_Bookmarks:
		mpcContent->GetBookmarks()->SelectIn(mpcContent->GetDocuments()->GetActiveTab());
		break;
	case ISI_Problems:
		mpcContent->GetProblems()->SelectIn(mpcContent->GetDocuments()->GetActiveTab());
		break;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Reopen Closed Tab: the file of the tab closed last that isn't open is
// opened where its caret was.
//
//////////////////////////////////////////////////////////////////////////
bool CIDERecent::CanReopenClosedTab(void)
{
	size	i;

	for (i = 0; i < maszClosed.NumElements(); i++)
	{
		if (mpcContent->GetDocuments()->FindTab(maszClosed.GetText(i)).IsNull())
		{
			return true;
		}
	}
	return false;
}


bool CIDERecent::ReopenClosedTab(void)
{
	SIDERecentFile*	psFile;
	SIDELocation	sLocation;
	CChars			szFile;
	int32			iFile;
	bool			bResult;

	bResult = false;
	while (!bResult && (maszClosed.NumElements() > 0))
	{
		szFile.Init(maszClosed.Tail()->Text());
		maszClosed.RemoveTail();
		if (mpcContent->GetDocuments()->FindTab(szFile.Text()).IsNull())
		{
			iFile = FindFile(szFile.Text());
			psFile = (iFile >= 0) ? masFiles.Get((size)iFile) : NULL;
			sLocation.Init(szFile.Text());
			sLocation.iLine = psFile ? psFile->iLine : 0;
			sLocation.iColumn = psFile ? psFile->iColumn : 0;
			bResult = mpcContent->GetDocuments()->OpenLocation(&sLocation);
			sLocation.szFileName.Kill();
		}
		szFile.Kill();
	}
	if (!bResult)
	{
		mpcContent->ShowStatus("No tab has been closed that isn't open again.");
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The user's file: <RecentFile File="..." Line="12" Column="3"/> for
// each, the most recent first, its place (where its caret is, or was as
// it closed) from 1.  Only where settings are kept: a run that is being
// checked doesn't leave them behind.
//
//////////////////////////////////////////////////////////////////////////
void CIDERecent::WriteUser(CXMLWriter* pcWriter)
{
	Ptr<CIDEEditorTab>	pTab;
	SIDERecentFile*		psFile;
	size				i;
	int					iLine;
	int					iColumn;

	for (i = 0; i < masFiles.NumElements(); i++)
	{
		//An open one's caret is where it is now.
		psFile = masFiles.Get(i);
		pTab = mpcContent->GetDocuments()->FindTab(psFile->szFile.Text());
		if (pTab.IsNotNull() && pTab->GetCaretPlace(&iLine, &iColumn))
		{
			psFile->iLine = iLine;
			psFile->iColumn = iColumn;
		}
		pcWriter->Begin(IDE_RECENT_FILE_TAG);
		pcWriter->Attribute("File", psFile->szFile.Text());
		pcWriter->Attribute("Line", (int32)(psFile->iLine + 1));
		pcWriter->Attribute("Column", (int32)(psFile->iColumn + 1));
		pcWriter->End();
	}
}


void CIDERecent::ReadUser(CMarkupTag* pcRoot)
{
	CMarkupTag*		pcTag;
	STagIterator	sIterator;
	char*			szFile;
	char*			szLine;
	char*			szColumn;
	CChars			szPath;
	CFileUtil		cFileUtil;

	Clear();
	for (pcTag = pcRoot ? pcRoot->GetTag(&sIterator) : NULL; pcTag; pcTag = pcRoot->GetNextTag(&sIterator))
	{
		if (StringCompare(pcTag->GetName(), IDE_RECENT_FILE_TAG) != 0)
		{
			continue;
		}
		szFile = pcTag->GetAttribute((char*)"File");
		szLine = pcTag->GetAttribute((char*)"Line");
		szColumn = pcTag->GetAttribute((char*)"Column");
		if (szFile)
		{
			//A file written elsewhere, or by hand, may separate its folders otherwise than the open files are.
			szPath.Init(szFile);
			cFileUtil.FixSeparators(&szPath);
			if (FindFile(szPath.Text()) < 0)
			{
				Remember(szPath.Text(), (szLine && (atoi(szLine) > 0)) ? atoi(szLine) - 1 : 0, (szColumn && (atoi(szColumn) > 0)) ? atoi(szColumn) - 1 : 0, false);
			}
			szPath.Kill();
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// For checking: "Recent files: Shapes.cpp:12, Main.cpp:1 (closed)".
//
//////////////////////////////////////////////////////////////////////////
void CIDERecent::Print(CChars* pszDest)
{
	SIDERecentFile*	psFile;
	size			i;

	pszDest->Append("Recent files:");
	for (i = 0; i < masFiles.NumElements(); i++)
	{
		psFile = masFiles.Get(i);
		pszDest->Append((i > 0) ? ", " : " ");
		pszDest->Append(GetIDEFileNamePart(psFile->szFile.Text()));
		if (mpcContent->GetDocuments()->FindTab(psFile->szFile.Text()).IsNull())
		{
			pszDest->Append(':');
			pszDest->Append((int32)(psFile->iLine + 1));
			pszDest->Append(" (closed)");
		}
	}
	pszDest->Append('\n');
}


size CIDERecent::NumFiles(void) const { return masFiles.NumElements(); }
SIDERecentFile* CIDERecent::GetFile(size uiIndex) { return masFiles.Get(uiIndex); }


//////////////////////////////////////////////////////////////////////////
//
// A renamed file is its new name in the recent files and the closed
// tabs.
//
//////////////////////////////////////////////////////////////////////////
void CIDERecent::FileRenamed(const char* szFrom, const char* szTo)
{
	size	i;

	for (i = 0; i < masFiles.NumElements(); i++)
	{
		RenameIDEFileName(&masFiles.Get(i)->szFile, szFrom, szTo);
	}
	for (i = 0; i < maszClosed.NumElements(); i++)
	{
		RenameIDEFileName(maszClosed.Get(i), szFrom, szTo);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The IDE is closing: its previews let go of the documents (CleanupPlan3
// H5).
//
//////////////////////////////////////////////////////////////////////////
void CIDERecent::Detach(void)
{
	if (mpChooser.IsNotNull())
	{
		mpChooser->Detach();
	}
}
