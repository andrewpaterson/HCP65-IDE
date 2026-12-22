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
#include "BaseLib/StringHelper.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/ArrayChars.h"
#include "BaseLib/ArrayInt.h"
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "IDEContent.h"
#include "IDEProblems.h"
#include "IDEStructure.h"


#define IDE_PROBLEMS_SETTINGS_TAG	"Problems"	//Its pane's part of the settings' file (CIDESettings).
#define IDE_PROBLEMS_REFRESH		500		//Milliseconds edits must stop for before the Project tab shows where they moved its problems.


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEProblems::Init(CIDEContent* pcContent)
{
	PreInit();
	mpcContent = pcContent;
	mszShownFile.Init();
	muiShownSet = 0;
	mbShownChecked = false;
	mbShownAny = false;
	mcShown.Init();
	muiShownBuild = 0;
	miProjectMoved = -1;
	mbShownBuilding = false;
	mbProjectLast = false;
	maszProjectFiles.Init();
	mcProject.Init();
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEProblems::Class(void)
{
	CIDEFeature::Class();
	M_Pointer(mpTabs);
	M_Pointer(mpFilePane);
	M_Pointer(mpProjectPane);
	M_Pointer(mpFileTab);
	M_Pointer(mpProjectTab);
	M_Pointer(mpInspectionsTab);
	U_Bool(mbProjectLast);
	M_Pointer(mpTool);
	U_String(mszShownFile);
	U_Size(muiShownSet);
	U_Bool(mbShownChecked);
	U_Bool(mbShownAny);
	U_Unknown(CIDEProblemList, mcShown);
	U_Size(muiShownBuild);
	U_Bool(mbShownBuilding);
	U_Unknown(CArrayChars, maszProjectFiles);
	U_Unknown(CIDEProblemList, mcProject);
	U_Int64(miProjectMoved);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEProblems::Free(void)
{
	if (mpTabs.IsNotNull())
	{
		mpTabs->GetSelectionEvent()->Remove(this);
		mpTabs->GetCloseRequestEvent()->Remove(this);
	}
	if (mpFilePane.IsNotNull())
	{
		mpFilePane->Detach();
	}
	if (mpProjectPane.IsNotNull())
	{
		mpProjectPane->Detach();
	}
	mcProject.Kill();
	maszProjectFiles.Kill();
	mcShown.Kill();
	mszShownFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The Problems tool window, put at psPlace: Current File's and Project's
// results panes, each with the view commands, in tabs.  Their previews
// are off to start with, as IntelliJ IDEA's are: a preview's file is
// coloured on the edits thread, which the check is busy on already.
//
//////////////////////////////////////////////////////////////////////////
void CIDEProblems::CreatePane(SDockPlace* psPlace)
{
	OTMallocHeld<CIDEResultsPane>(mpFilePane, mpcContent, this, "problems", false);
	mpFilePane->AddViewCommands();
	mpFilePane->SetPreviewShown(false);
	OTMallocHeld<CIDEResultsPane>(mpProjectPane, mpcContent, this, "problems", false);
	mpProjectPane->AddViewCommands();
	mpProjectPane->SetPreviewShown(false);
	CreateTabs(mpTabs);
	mpFileTab = mpTabs->AddTab("Current File", mpFilePane->GetComponent());
	mpProjectTab = mpTabs->AddTab("Project", mpProjectPane->GetComponent());
	mpTabs->Select(mpFileTab);
	mpTabs->GetSelectionEvent()->Add(this, &CIDEProblems::TabSelected);
	mpTabs->GetCloseRequestEvent()->Add(this, &CIDEProblems::TabCloseRequested);
	mpTool = mpcContent->GetDock()->AddPane(IDE_PROBLEMS_ID, "Problems", NULL, mpTabs, DPK_Tool, psPlace);
	Update();
}


//////////////////////////////////////////////////////////////////////////
//
// Navigate's Next and Previous Highlighted Error, with IntelliJ IDEA's
// keys.
//
//////////////////////////////////////////////////////////////////////////
void CIDEProblems::AddCommands(Ptr<CCommandSet> pCommands)
{
	pCommands->Add("Navigate.NextHighlightedError", "Next Highlighted Error", "F2", Ptr<CImageCel>(), this, &CIDEProblems::NextHighlightedError)->SetEnabledCheck(this, &CIDEProblems::HasEditor);
	pCommands->Add("Navigate.PreviousHighlightedError", "Previous Highlighted Error", "Shift+F2", Ptr<CImageCel>(), this, &CIDEProblems::PreviousHighlightedError)->SetEnabledCheck(this, &CIDEProblems::HasEditor);
}


void CIDEProblems::AddNavigateItems(Ptr<CMenuContainer> pMenu)
{
	pMenu->AddItem(mpcContent->GetCommands()->Find("Navigate.NextHighlightedError"));
	pMenu->AddItem(mpcContent->GetCommands()->Find("Navigate.PreviousHighlightedError"));
}


bool CIDEProblems::HasEditor(void) { return HasActiveTab(); }
bool CIDEProblems::NextHighlightedError(void) { return StepHighlightedError(true); }
bool CIDEProblems::PreviousHighlightedError(void) { return StepHighlightedError(false); }


//////////////////////////////////////////////////////////////////////////
//
// The caret to the active file's next or previous problem from where it
// is, round the ends (FindIDEStepPlace), the status line saying what the
// problem is.  Its errors, or its warnings if it has no errors: IntelliJ
// IDEA's default.  The problems are those its last check found (the
// editor's underlines).  False, the status line saying so, if it has
// none.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEProblems::StepHighlightedError(bool bNext)
{
	Ptr<CIDEEditorTab>	pTab;
	CIDEProblemList*	pcProblems;
	SIDEProblem*		psProblem;
	CArrayIDEStepPlaces	asPlaces;
	CArrayInt			aiProblems;
	SIDEStepPlace*		psPlace;
	SIDELocation		sLocation;
	CChars				szStatus;
	int					iLine;
	int					iColumn;
	int32				iFound;
	bool				bWarnings;
	bool				bResult;
	size				i;

	pTab = mpcContent->GetDocuments()->GetActiveTab();
	if (pTab.IsNull() || !pTab->GetCaretPlace(&iLine, &iColumn))
	{
		return false;
	}
	pcProblems = pTab->GetProblems();
	bWarnings = pcProblems->NumErrors() == 0;

	//The list is in the file's order within its errors and within its warnings.
	asPlaces.Init();
	aiProblems.Init();
	for (i = 0; i < pcProblems->NumProblems(); i++)
	{
		psProblem = pcProblems->Get(i);
		if (psProblem->bWarning == bWarnings)
		{
			psPlace = asPlaces.Add();
			psPlace->iLine = psProblem->iLine;
			psPlace->iColumn = psProblem->iColumn;
			psPlace->iEndColumn = psProblem->iColumn;
			aiProblems.Add((int)i);
		}
	}

	bResult = false;
	iFound = FindIDEStepPlace(&asPlaces, iLine, iColumn, bNext, true);
	if (iFound < 0)
	{
		mpcContent->ShowStatus("This file has no errors or warnings.");
	}
	else
	{
		psProblem = pcProblems->Get((size)aiProblems.GetValue((size)iFound));
		sLocation.Init(pTab->GetFileName());
		sLocation.iLine = psProblem->iLine;
		sLocation.iColumn = psProblem->iColumn;
		bResult = mpcContent->GetDocuments()->OpenLocation(&sLocation, false);
		sLocation.szFileName.Kill();
		szStatus.Init(psProblem->bWarning ? "Warning: " : "Error: ");
		szStatus.Append(psProblem->szMessage);
		mpcContent->ShowStatus(szStatus.Text());
		szStatus.Kill();
	}
	aiProblems.Kill();
	asPlaces.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Select In's Problems: the Current File tab shown with the tab's
// problem at or after its caret selected (the first in the file past the
// last), the tree having the keys.  False if the file has none.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEProblems::SelectIn(Ptr<CIDEEditorTab> pTab)
{
	CIDEProblemList*	pcProblems;
	SIDEProblem*		psProblem;
	SIDEProblem*		psBest;
	int					iLine;
	int					iColumn;
	size				i;
	int32				iChosen;
	int32				iFirst;

	pcProblems = pTab->GetProblems();
	if (mpTool.IsNull() || (pcProblems->NumProblems() == 0) || !pTab->GetCaretPlace(&iLine, &iColumn))
	{
		return false;
	}

	//The list is errors then warnings: the nearest at or after the caret of either, else the first in the file.
	iChosen = -1;
	iFirst = 0;
	psBest = NULL;
	for (i = 0; i < pcProblems->NumProblems(); i++)
	{
		psProblem = pcProblems->Get(i);
		if (!ComesBeforeIDEPlace(psProblem->iLine, psProblem->iColumn, iLine, iColumn) && ((psBest == NULL) || ComesBeforeIDEPlace(psProblem->iLine, psProblem->iColumn, psBest->iLine, psBest->iColumn)))
		{
			psBest = psProblem;
			iChosen = (int32)i;
		}
		if (ComesBeforeIDEPlace(psProblem->iLine, psProblem->iColumn, pcProblems->Get((size)iFirst)->iLine, pcProblems->Get((size)iFirst)->iColumn))
		{
			iFirst = (int32)i;
		}
	}
	if (iChosen < 0)
	{
		iChosen = iFirst;
	}

	ShowFileTab(true);
	mpcContent->GetDock()->Activate(mpTool);
	UpdateFile();
	mpFilePane->SelectResult((int64)iChosen + 1);
	mpcContent->GetWindow()->GetFocus()->SetFocus(mpFilePane->GetTree());
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Each tick of the status line: the Current File tab shows the active
// editor's problems if they have changed (it is another file, or its
// check has found them again), and the Project tab the last build's
// once it has finished.  False: nothing needs looking at sooner.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEProblems::Update(void)
{
	if (mpTool.IsNull())
	{
		return false;
	}
	UpdateFile();
	UpdateProject();
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEProblems::UpdateFile(void)
{
	Ptr<CIDEEditorTab>	pTab;
	SIDEProblem*		psProblem;
	const char*			szFileName;
	CChars				szNone;
	bool				bChecked;
	size				uiSet;
	size				i;

	pTab = mpcContent->GetDocuments()->GetActiveTab();
	szFileName = pTab.IsNotNull() ? pTab->GetFileName() : "";
	bChecked = pTab.IsNotNull() && pTab->HasProblems();
	uiSet = pTab.IsNotNull() ? pTab->GetProblemsSet() : 0;
	if (mbShownAny && mszShownFile.Equals(szFileName) && (mbShownChecked == bChecked) && (muiShownSet == uiSet))
	{
		return;
	}
	mbShownAny = true;
	mszShownFile.Set(szFileName);
	mbShownChecked = bChecked;
	muiShownSet = uiSet;
	mcShown.Clear();

	szNone.Init();
	if (pTab.IsNull())
	{
		szNone.Append("No file is open");
	}
	else if (!bChecked)
	{
		szNone.Append(FindPathFileName(szFileName))->Append(" hasn't been checked yet");
	}
	else
	{
		//A copy: the tab keeps its own.
		for (i = 0; i < pTab->GetProblems()->NumProblems(); i++)
		{
			psProblem = pTab->GetProblems()->Get(i);
			mcShown.Add(psProblem->iLine, psProblem->iColumn, psProblem->bWarning, psProblem->szMessage.Text());
		}
		szNone.Append("No problems in ")->Append(FindPathFileName(szFileName));
	}
	ShowProblems(mpFilePane, &mcShown, NULL, szFileName, szNone.Text());
	szNone.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The last build's errors and warnings, read from the Build tab's
// messages once it has finished, by file in the order the build gave
// them.  A GCC note isn't a problem.
//
//////////////////////////////////////////////////////////////////////////
void CIDEProblems::UpdateProject(void)
{
	Ptr<CIDEBuilding>		pBuilding;
	CArrayIDEOutputMessages	asMessages;
	SIDEOutputMessage*		psMessage;
	CArrayChars				aszFiles;
	CIDEProblemList			cFileProblems;
	const char*				szMessage;
	size					i;
	size					j;
	size					k;
	bool					bBuilding;

	pBuilding = mpcContent->GetBuilding();
	bBuilding = pBuilding->IsBuilding();
	if (bBuilding)
	{
		if (!mbShownBuilding)
		{
			mbShownBuilding = true;
			mcProject.Clear();
			maszProjectFiles.ReInit();
			ShowProblems(mpProjectPane, &mcProject, &maszProjectFiles, NULL, "Building...");
		}
		return;
	}
	if (!mbShownBuilding && (muiShownBuild == pBuilding->NumBuilds()) && mpProjectPane->GetTree()->NumNodes() > 0)
	{
		return;
	}
	mbShownBuilding = false;
	muiShownBuild = pBuilding->NumBuilds();
	mcProject.Clear();
	maszProjectFiles.ReInit();

	asMessages.Init();
	aszFiles.Init();
	if (muiShownBuild > 0)
	{
		pBuilding->GetMessages()->FindMessages(&asMessages);
		for (i = 0; i < asMessages.NumElements(); i++)
		{
			aszFiles.AddIfUnique(asMessages.Get(i)->szFile.Text());
		}
	}
	for (j = 0; j < aszFiles.NumElements(); j++)
	{
		cFileProblems.Init();
		for (i = 0; i < asMessages.NumElements(); i++)
		{
			psMessage = asMessages.Get(i);
			if ((psMessage->eKind == IMK_Note) || !psMessage->szFile.Equals(aszFiles.GetText(j)))
			{
				continue;
			}
			//The text the output's parser found, after the message's place and kind, GCC's as MSVC's.
			szMessage = psMessage->szText.Text();
			cFileProblems.Add(psMessage->iLine - 1, (psMessage->iColumn > 0) ? psMessage->iColumn - 1 : 0, psMessage->eKind == IMK_Warning, szMessage);
		}
		cFileProblems.Sort();
		for (k = 0; k < cFileProblems.NumProblems(); k++)
		{
			mcProject.Add(cFileProblems.Get(k)->iLine, cFileProblems.Get(k)->iColumn, cFileProblems.Get(k)->bWarning, cFileProblems.Get(k)->szMessage.Text());
			maszProjectFiles.Add(aszFiles.GetText(j));
		}
		cFileProblems.Kill();
	}
	ShowProblems(mpProjectPane, &mcProject, &maszProjectFiles, NULL, (muiShownBuild == 0) ? "Nothing has been built yet" : "No problems in the last build");
	aszFiles.Kill();
	CIDEMessageOutput::KillMessages(&asMessages);
}


//////////////////////////////////////////////////////////////////////////
//
// pcProblems shown in pPane: a group for each file (szFileName's, or
// each of paszFiles', which says each problem's), "Kernel.cpp  2 errors,
// 1 warning", and under it a row for each, its icon, its message and
// where it is.  szNone alone if there are none.
//
//////////////////////////////////////////////////////////////////////////
void CIDEProblems::ShowProblems(Ptr<CIDEResultsPane> pPane, CIDEProblemList* pcProblems, CArrayChars* paszFiles, const char* szFileName, const char* szNone)
{
	Ptr<CTreeContainer>	pTree;
	SIDEProblem*		psProblem;
	CChars				szDetail;
	CChars				szPlace;
	const char*			szFile;
	int64				iSelected;
	int32				iGroup;
	size				i;
	size				j;
	size				k;
	size				uiErrors;
	size				uiWarnings;

	pTree = pPane->GetTree();
	iSelected = pPane->BeginShow(true);
	if (pcProblems->NumProblems() == 0)
	{
		pTree->AddNode(TREE_NO_NODE, szNone, NULL, 0);
		pPane->EndShow(0);
		return;
	}
	for (i = 0; i < pcProblems->NumProblems(); i = j)
	{
		szFile = paszFiles ? paszFiles->GetText(i) : szFileName;
		uiErrors = 0;
		uiWarnings = 0;
		for (j = i; (j < pcProblems->NumProblems()) && (!paszFiles || (StringCompare(paszFiles->GetText(j), szFile) == 0)); j++)
		{
			uiErrors += pcProblems->Get(j)->bWarning ? 0 : 1;
			uiWarnings += pcProblems->Get(j)->bWarning ? 1 : 0;
		}
		szDetail.Init("  ");
		if (uiErrors > 0)
		{
			AppendIDECount(&szDetail, uiErrors, " error", " errors");
		}
		if ((uiErrors > 0) && (uiWarnings > 0))
		{
			szDetail.Append(", ");
		}
		if (uiWarnings > 0)
		{
			AppendIDECount(&szDetail, uiWarnings, " warning", " warnings");
		}
		iGroup = pPane->AddFileGroup(TREE_NO_NODE, szFile, szDetail.Text());
		szDetail.Kill();
		for (k = i; k < j; k++)
		{
			psProblem = pcProblems->Get(k);
			szPlace.Init("  ");
			szPlace.Append((int32)(psProblem->iLine + 1))->Append(':')->Append((int32)(psProblem->iColumn + 1));
			pPane->AddMessage(iGroup, psProblem->szMessage.Text(), szPlace.Text(), mpcContent->GetProblemIcon(psProblem->bWarning), (int64)k + 1);
			szPlace.Kill();
		}
	}
	pPane->EndShow(iSelected);
}


//////////////////////////////////////////////////////////////////////////
//
// Where a problem (a row's data, from 1) is.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEProblems::GetResultLocation(CIDEResultsPane* pcPane, int64 iData, SIDELocation* psDest)
{
	CIDEProblemList*	pcProblems;
	SIDEProblem*		psProblem;
	const char*			szFile;

	pcProblems = (pcPane == &mpFilePane) ? &mcShown : &mcProject;
	if ((iData <= 0) || ((size)iData > pcProblems->NumProblems()))
	{
		return false;
	}
	psProblem = pcProblems->Get((size)iData - 1);
	szFile = (pcPane == &mpFilePane) ? mszShownFile.Text() : maszProjectFiles.GetText((size)iData - 1);
	psDest->Init(szFile);
	psDest->iLine = psProblem->iLine;
	psDest->iColumn = psProblem->iColumn;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// What Next and Previous Occurrence need of a tool window: the tab shown.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CIDEResultsPane> CIDEProblems::GetShownPane(void) { return IsInspectionsTabShown() ? mpcContent->GetInspectionResults()->GetResultsPane() : GetResultsPane(); }
Ptr<CDockPane> CIDEProblems::GetSteppablePane(void) const { return mpTool; }
const char* CIDEProblems::GetSteppableName(void) { return "Problems"; }
bool CIDEProblems::HasSteps(void) { return mpTool.IsNotNull() && GetShownPane()->HasResults(); }
bool CIDEProblems::Step(bool bNext, bool bKeepKeys) { return GetShownPane()->Step(bNext, bKeepKeys); }


Ptr<CDockPane> CIDEProblems::GetTool(void) const { return mpTool; }
//////////////////////////////////////////////////////////////////////////
//
// The solutions have gone: the last build's problems go from the Project
// tab (the Current File tab follows the editor, whose tabs have closed).
//
//////////////////////////////////////////////////////////////////////////
void CIDEProblems::Clear(void)
{
	mcProject.Clear();
	maszProjectFiles.ReInit();
	if (mpProjectPane.IsNotNull())
	{
		//Shown as empty for the build it showed, so it isn't read again from the Build tab until the next build.
		ShowProblems(mpProjectPane, &mcProject, &maszProjectFiles, NULL, "Nothing has been built yet");
	}
}


//Current File's pane or Project's, the one shown last: the Inspection Results tab's is CIDEInspectionResults'.
Ptr<CIDEResultsPane> CIDEProblems::GetResultsPane(void) { return mbProjectLast ? mpProjectPane : mpFilePane; }
Ptr<CIDEResultsPane> CIDEProblems::GetFilePane(void) const { return mpFilePane; }
Ptr<CIDEResultsPane> CIDEProblems::GetProjectPane(void) const { return mpProjectPane; }
void CIDEProblems::ShowFileTab(bool bFile) { mpTabs->Select(bFile ? mpFileTab : mpProjectTab); }
bool CIDEProblems::IsFileTabShown(void) { return mpTabs->GetSelected() == mpFileTab; }
bool CIDEProblems::HasInspectionsTab(void) const { return mpInspectionsTab.IsNotNull(); }
bool CIDEProblems::IsInspectionsTabShown(void) { return HasInspectionsTab() && (mpTabs->GetSelected() == mpInspectionsTab); }


//////////////////////////////////////////////////////////////////////////
//
// The tool window shown with the Inspection Results tab chosen, the tab
// added first if there isn't one.
//
//////////////////////////////////////////////////////////////////////////
void CIDEProblems::ShowInspections(void)
{
	if (mpInspectionsTab.IsNull())
	{
		mpInspectionsTab = mpTabs->AddTab("Inspection Results", mpcContent->GetInspectionResults()->GetResultsPane()->GetComponent(), Ptr<CImageCel>(), true);
	}
	mpTabs->Select(mpInspectionsTab);
	mpcContent->GetDock()->Show(mpTool);
}


//////////////////////////////////////////////////////////////////////////
//
// The Inspection Results tab's cross pressed, as a script presses it.
//
//////////////////////////////////////////////////////////////////////////
void CIDEProblems::CloseInspections(void)
{
	if (HasInspectionsTab())
	{
		mpTabs->TabClosePressed(mpInspectionsTab);
	}
}


void CIDEProblems::TabSelected(CTabComponent* pcTab)
{
	if (pcTab == &mpFileTab)
	{
		mbProjectLast = false;
	}
	else if (pcTab == &mpProjectTab)
	{
		mbProjectLast = true;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The Inspection Results tab's cross: the tab goes, and what the run found
// is forgotten; the next run brings it back.
//
//////////////////////////////////////////////////////////////////////////
void CIDEProblems::TabCloseRequested(CTabComponent* pcTab)
{
	Ptr<CTabComponent>	pTab;

	if (HasInspectionsTab() && (pcTab == &mpInspectionsTab))
	{
		pTab = mpInspectionsTab;
		mpInspectionsTab = NULL;
		mpTabs->RemoveTab(pTab);
		mpcContent->GetInspectionResults()->Forget();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The last build's problems in a renamed file are in it by its new name.
//
//////////////////////////////////////////////////////////////////////////
void CIDEProblems::FileRenamed(const char* szFrom, const char* szTo)
{
	size	i;

	for (i = 0; i < maszProjectFiles.NumElements(); i++)
	{
		RenameIDEFileName(maszProjectFiles.Get(i), szFrom, szTo);
	}
}


const char* CIDEProblems::GetResultsWindowName(void) { return "problems"; }


//////////////////////////////////////////////////////////////////////////
//
// Its part of how the IDE was left, in the settings' file (see
// CIDESettings): its panes', <Problems NavigateWithSingleClick="true"
// .../>, read into both and written from the one shown last (before, it
// kept none).
//
//////////////////////////////////////////////////////////////////////////
void CIDEProblems::ReadSettings(CMarkupTag* pcSettings)
{
	CMarkupTag*	pcTag;

	pcTag = pcSettings->GetTag(IDE_PROBLEMS_SETTINGS_TAG);
	if ((pcTag == NULL) || mpFilePane.IsNull())
	{
		return;
	}
	mpFilePane->ReadSettings(pcTag);
	mpFilePane->RefreshToolbar();
	mpProjectPane->ReadSettings(pcTag);
	mpProjectPane->RefreshToolbar();
}


void CIDEProblems::WriteSettings(CXMLWriter* pcWriter)
{
	if (mpFilePane.IsNull())
	{
		return;
	}
	pcWriter->Begin(IDE_PROBLEMS_SETTINGS_TAG);
	GetResultsPane()->WriteSettings(pcWriter);
	pcWriter->End();
}


//////////////////////////////////////////////////////////////////////////
//
// An edit of the open file szFile: the last build's problems in it move
// with their text (before, they stayed, so one opened went to an old
// line), and the Project tab shows them where they are once the edits
// stop (Poll).  The Current File tab follows the file's next check.
//
//////////////////////////////////////////////////////////////////////////
void CIDEProblems::AdjustPlaces(const char* szFile, SIDEPlaceChange* psChange)
{
	SIDEProblem*	psProblem;
	size			i;
	bool			bMoved;

	bMoved = false;
	for (i = 0; i < mcProject.NumProblems(); i++)
	{
		if (maszProjectFiles.Get(i)->EqualsIgnoreCase(szFile))
		{
			psProblem = mcProject.Get(i);
			bMoved |= AdjustIDEPlace(&psProblem->iLine, &psProblem->iColumn, psChange);
		}
	}
	if (bMoved)
	{
		miProjectMoved = GetDebugTickCount();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Each tick: the Project tab shown again once the edits that moved its
// problems have stopped for IDE_PROBLEMS_REFRESH.
//
//////////////////////////////////////////////////////////////////////////
int64 CIDEProblems::Poll(int64 iNow)
{
	if (miProjectMoved < 0)
	{
		return -1;
	}
	if (iNow - miProjectMoved < IDE_PROBLEMS_REFRESH)
	{
		return IDE_PROBLEMS_REFRESH - (iNow - miProjectMoved);
	}
	miProjectMoved = -1;
	ShowProblems(mpProjectPane, &mcProject, &maszProjectFiles, NULL, "No problems in the last build");
	return -1;
}


//////////////////////////////////////////////////////////////////////////
//
// The Project tab shows its problems where they are: no edit has moved
// them since Poll last showed it (the script's placesshown).
//
//////////////////////////////////////////////////////////////////////////
bool CIDEProblems::IsMovedShown(void)
{
	return miProjectMoved < 0;
}
