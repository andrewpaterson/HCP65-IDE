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
#include "BaseLib/StringHelper.h"
#include "BaseLib/FileUtil.h"
#include "StandardLib/ClassDefines.h"
#include "IDEContent.h"
#include "IDEInspectionResults.h"
#include "IDEProfileFile.h"
#include "IDEInspectionDetail.h"
#include "IDESuppression.h"


#define IDE_INSPECTIONS_REFRESH		500		//Milliseconds edits must stop for before the tab shows where they moved its findings.
#define IDE_INSPECTIONS_ROOT_KEY	"root"
#define IDE_INSPECTIONS_CHECK_KEY	"check "
#define IDE_INSPECTIONS_TIER_KEY	"\ntier "	//After a row's key, for one under the tier that isn't its check's own.

#define IDE_INSPECTIONS_SETTINGS_TAG		"InspectionResults"
#define IDE_INSPECTIONS_SEVERITY_ATTRIBUTE	"GroupBySeverity"
#define IDE_INSPECTIONS_DIRECTORY_ATTRIBUTE	"GroupByDirectory"
#define IDE_INSPECTIONS_FILTER_ATTRIBUTE	"FilterResolved"

#define IDE_INSPECTIONS_CHANGED	"changed since the run"	//After the message of a finding that has (SIDEInspectionFinding::IsChanged).


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SIDEInspectionFinding::Init(SInspectionFinding* psFinding, int32 iLastRunCount)
{
	szFile.Init(psFinding->szFile);
	iLine = psFinding->iLine;
	iColumn = psFinding->iColumn;
	eTier = psFinding->eTier;
	szCheck.Init(psFinding->szName);
	szMessage.Init(psFinding->szMessage);
	szFix.Init();
	iLastRun = iLastRunCount;
	bResolved = false;
	bSuppressed = false;
	uiFirstFix = MAX_SIZE;
	uiLastFix = MAX_SIZE;
	szLine.Init();
	bCheckLine = false;
	bEdited = false;
	bStale = false;
	ForgetTouched();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SIDEInspectionFinding::Kill(void)
{
	szLine.Kill();
	szFix.Kill();
	szMessage.Kill();
	szCheck.Kill();
	szFile.Kill();
}


bool SIDEInspectionFinding::IsChanged(void) const { return (bEdited || bStale) && !bResolved; }  //Its row says so.


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SIDEInspectionFinding::ForgetTouched(void)
{
	iTouchedLine = -1;
	iTouchedColumn = 0;
	uiTouchedState = MAX_SIZE;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEInspectionResults::Init(CIDEContent* pcContent)
{
	PreInit();
	mpcContent = pcContent;
	masFindings.Init();
	mcChecks.Init(NULL, NULL);
	mcChecks.AddInspections();
	mcChecks.SortInspections();
	mszTitle.Init();
	mbRun = false;
	mbCanFix = false;
	maszKeys.Init();
	mcOpen.Init();
	muiShownFixes = 0;
	mbBySeverity = false;
	mbByDirectory = false;
	mbCanRerun = false;
	mbFilterResolved = true;
	miMoved = -1;
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEInspectionResults::Class(void)
{
	CIDEFeature::Class();
	M_Pointer(mpPane);
	M_Pointer(mpDetail);
	U_Unknown(CAnalysis, mcChecks);
	U_Bool(mbCanFix);
	U_Unknown(CArrayIDEInspectionFindings, masFindings);
	U_String(mszTitle);
	U_Bool(mbRun);
	U_Unknown(CArrayChars, maszKeys);
	U_Unknown(CHashMapString<bool>, mcOpen);
	U_Size(muiShownFixes);
	U_Bool(mbBySeverity);
	U_Bool(mbByDirectory);
	U_Bool(mbCanRerun);
	U_Bool(mbFilterResolved);
	U_Int64(miMoved);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEInspectionResults::Free(void)
{
	if (mpPane.IsNotNull())
	{
		mpPane->Detach();
	}
	KillFindings();
	mcOpen.Kill();
	maszKeys.Kill();
	mszTitle.Kill();
	masFindings.Kill();
	mcChecks.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The tab's results pane, with its own commands on the toolbar and the
// tree's menu.  CIDEProblems puts it in a tab once a run has found
// something (ShowInspections).
//
//////////////////////////////////////////////////////////////////////////
void CIDEInspectionResults::CreatePane(void)
{
	Ptr<CCommandSet>	pCommands;
	Ptr<CCommand>		pCommand;
	Ptr<CMenuContainer>	pMenu;

	OTMallocHeld<CIDEResultsPane>(mpPane, mpcContent, this, "findings", false);
	pCommands = mpPane->GetCommands();
	pCommands->SetPostWindow(mpcContent->GetWindow());  //A fix may show its refactoring's dialog.

	mpPane->AddToolbarSeparator();
	mpPane->AddMenuSeparator();
	//Alt+Enter is Show Context Actions', which runs the fix while the tree has the keys (CIDEContextActions::Show).
	pCommand = pCommands->AddPosted("Inspections.ApplyFix", "Apply Fix", "Alt+Enter", mpcContent->GetToolIcon(ITI_ApplyFix), this, &CIDEInspectionResults::ApplyFix);
	pCommand->SetEnabledCheck(this, &CIDEInspectionResults::CanApplyFix);
	mpPane->AddToolbarCommand(pCommand, ITI_ApplyFix);
	mpPane->AddMenuCommand(pCommand);
	pCommand = pCommands->Add("Inspections.FixAll", "Fix All of This Check", "", Ptr<CImageCel>(), this, &CIDEInspectionResults::FixAll);
	pCommand->SetEnabledCheck(this, &CIDEInspectionResults::CanFixAll);
	mpPane->AddMenuCommand(pCommand);
	pCommand = pCommands->AddPosted("Inspections.Suppress", "Suppress", "", Ptr<CImageCel>(), this, &CIDEInspectionResults::Suppress);  //Posted: it may open the file.
	pCommand->SetEnabledCheck(this, &CIDEInspectionResults::CanSuppress);
	mpPane->AddMenuCommand(pCommand);
	pCommand = pCommands->AddPosted("Inspections.Disable", "Disable Inspection", "", Ptr<CImageCel>(), this, &CIDEInspectionResults::Disable);  //Posted: it writes a file.
	pCommand->SetEnabledCheck(this, &CIDEInspectionResults::CanDisable);
	mpPane->AddMenuCommand(pCommand);
	pMenu = mpPane->GetMenu()->AddSubMenu("Set Severity");
	AddSeverityCommand(pMenu, "Inspections.SetWarning", "Warning", &CIDEInspectionResults::SetWarning);
	AddSeverityCommand(pMenu, "Inspections.SetReview", "For Review", &CIDEInspectionResults::SetReview);
	AddSeverityCommand(pMenu, "Inspections.SetOwnSeverity", "Default", &CIDEInspectionResults::SetOwnSeverity);
	pCommand = pCommands->AddPosted("Inspections.EditSettings", "Edit Settings", "", mpcContent->GetToolIcon(ITI_Settings), this, &CIDEInspectionResults::EditSettings);
	mpPane->AddToolbarCommand(pCommand, ITI_Settings);
	mpPane->AddMenuCommand(pCommand);
	OTMallocHeld<CIDEInspectionDetail>(mpDetail, mpcContent, pCommands->Find("Inspections.ApplyFix"), pCommands->Find("Inspections.Suppress"), pCommands->Find("Inspections.FixAll"), pCommands->Find("Inspections.Disable"));
	mpPane->SetPreviewHolder(mpDetail->GetHolder());
	mpDetail->AddPreview(mpPane->GetPreview());
	pCommand = pCommands->Add("Inspections.GroupBySeverity", "Group by Severity", "", mpcContent->GetToolIcon(ITI_GroupBySeverity), this, &CIDEInspectionResults::ToggleBySeverity);
	pCommand->SetCheckedCheck(this, &CIDEInspectionResults::IsBySeverity);
	mpPane->AddToolbarCommand(pCommand, ITI_GroupBySeverity);
	pCommand = pCommands->Add("Inspections.GroupByDirectory", "Group by Directory", "", mpcContent->GetToolIcon(ITI_GroupByDirectory), this, &CIDEInspectionResults::ToggleByDirectory);
	pCommand->SetCheckedCheck(this, &CIDEInspectionResults::IsByDirectory);
	mpPane->AddToolbarCommand(pCommand, ITI_GroupByDirectory);
	pCommand = pCommands->Add("Inspections.FilterResolved", "Filter Resolved Items", "", mpcContent->GetToolIcon(ITI_Filter), this, &CIDEInspectionResults::ToggleFilterResolved);
	pCommand->SetCheckedCheck(this, &CIDEInspectionResults::IsFilterResolved);
	mpPane->AddToolbarCommand(pCommand, ITI_Filter);
	mpPane->AddViewCommands();
}


//////////////////////////////////////////////////////////////////////////
//
// One of Set Severity's items: posted, as it writes a file.
//
//////////////////////////////////////////////////////////////////////////
void CIDEInspectionResults::AddSeverityCommand(Ptr<CMenuContainer> pMenu, const char* szName, const char* szCaption, void (CIDEInspectionResults::*fSet)(void))
{
	Ptr<CCommand>	pCommand;

	pCommand = mpPane->GetCommands()->AddPosted(szName, szCaption, "", Ptr<CImageCel>(), this, fSet);
	pCommand->SetEnabledCheck(this, &CIDEInspectionResults::CanDisable);
	pMenu->AddItem(pCommand);
}


//////////////////////////////////////////////////////////////////////////
//
// A run has ended: its findings are shown in place of the last run's, in
// the Problems tool window's tab, which comes to the front.  One that found
// nothing doesn't open the tab, and empties it if it is open; the status
// line says so.  szSolution is the solution analysed; pcLastCounts how many
// each check found in the run before, NULL if that isn't known.  Called
// once CIDEFindingFixes has the run's fixes (its Keep).
//
// The rows that were open are open again, and the finding selected is
// selected again if the run has found it again (FindLikeNode).
//
//////////////////////////////////////////////////////////////////////////
void CIDEInspectionResults::Keep(CAnalysis* pcAnalysis, const char* szSolution, CMapStringInt* pcLastCounts)
{
	SInspectionFinding*		psFinding;
	SIDEInspectionFinding	sWanted;
	CChars					szWantedKey;
	CChars					szOf;
	int32					iSelected;
	int64					iData;
	size					i;
	bool					bWanted;

	//What is selected, by what the new run's rows can be known by.
	KeepOpenRows();
	iSelected = mpPane->GetTree()->GetSelectedNode();
	iData = mpPane->GetResultData(iSelected);
	szWantedKey.Init((iSelected != TREE_NO_NODE) ? maszKeys.GetText((size)iSelected) : "");
	bWanted = iData > 0;
	if (bWanted)
	{
		//Its strings go to sWanted: the finding is forgotten below.
		sWanted = *masFindings.Get((size)iData - 1);
		masFindings.RemoveAt((size)iData - 1, true);
	}

	KillFindings();
	mpPane->ClearMarks();
	for (i = 0; i < pcAnalysis->NumFindings(); i++)
	{
		psFinding = pcAnalysis->GetFinding(i);
		masFindings.Add()->Init(psFinding, pcLastCounts ? pcLastCounts->Get(psFinding->szName, -1) : -1);
	}
	KeepLines(pcAnalysis->GetFileTexts());
	mszTitle.Set(FindPathFileName(szSolution));
	mszTitle.Append(" in ");
	mszTitle.Append(mpcContent->GetBuildConfigurations()->GetConfigurationName());
	szOf.Init();
	mpcContent->GetBuilding()->AppendAnalysisChoice(&szOf);
	mszTitle.Append(szOf);
	szOf.Kill();
	mbRun = true;
	miMoved = -1;
	FindResolved();

	if (masFindings.NumElements() == 0)
	{
		maszKeys.ReInit();
		mpPane->Clear();
		mpcContent->ShowStatus("Analyse Solution found nothing");
	}
	else
	{
		AddTree();
		mpPane->EndShowAt(FindLikeNode(bWanted ? &sWanted : NULL, szWantedKey.Text()));
		mpcContent->GetProblems()->ShowInspections();
		mpPane->ShowSelected();
	}
	if (bWanted)
	{
		sWanted.Kill();
	}
	szWantedKey.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The run forgotten, with its fixes: its tab was closed, or its solutions.
//
//////////////////////////////////////////////////////////////////////////
void CIDEInspectionResults::Forget(void)
{
	KillFindings();
	mcOpen.ReInit();
	maszKeys.ReInit();
	mszTitle.Clear();
	mbRun = false;
	miMoved = -1;
	mpcContent->GetBuilding()->GetFixes()->Clear();
	muiShownFixes = mpcContent->GetBuilding()->GetFixes()->NumChanges();
	mpPane->ClearMarks();
	mpPane->Clear();
}


void CIDEInspectionResults::Clear(void) { Forget(); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEInspectionResults::KillFindings(void)
{
	size	i;

	for (i = 0; i < masFindings.NumElements(); i++)
	{
		masFindings.Get(i)->Kill();
	}
	masFindings.ReInit();
}


size CIDEInspectionResults::NumFindings(void) const { return masFindings.NumElements(); }
CAnalysis* CIDEInspectionResults::GetChecks(void) { return &mcChecks; }
const char* CIDEInspectionResults::GetResultsWindowName(void) { return "inspections"; }
Ptr<CIDEResultsPane> CIDEInspectionResults::GetResultsPane(void) { return mpPane; }


//////////////////////////////////////////////////////////////////////////
//
// The tab shows its findings where they are, with the fixes made since the
// run: nothing waits for Poll (the script's placesshown).
//
//////////////////////////////////////////////////////////////////////////
bool CIDEInspectionResults::IsShownNow(void)
{
	return (miMoved < 0) && (muiShownFixes == mpcContent->GetBuilding()->GetFixes()->NumChanges());
}


//////////////////////////////////////////////////////////////////////////
//
// Each tick: the findings whose fixes have gone are resolved, once no fix
// is still being made (Fix All's are shown together at its end), and those
// an edit moved are shown where they are once the edits have stopped for
// IDE_INSPECTIONS_REFRESH.
//
//////////////////////////////////////////////////////////////////////////
int64 CIDEInspectionResults::Poll(int64 iNow)
{
	Ptr<CIDEFindingFixes>	pFixes;

	if (mbCanRerun != CanRerunResults(&mpPane))
	{
		//A run or a build started or ended.
		mbCanRerun = !mbCanRerun;
		mpPane->RefreshToolbar();
	}
	pFixes = mpcContent->GetBuilding()->GetFixes();
	if (mbCanFix != (CanApplyFix() || CanFixAll()))
	{
		//Another configuration was chosen, or a run started or ended.
		mbCanFix = !mbCanFix;
		mpPane->RefreshToolbar();
		ShowResultDetail(&mpPane);
	}
	if (IsShownNow() || pFixes->IsFixing())
	{
		return -1;
	}
	if (muiShownFixes != pFixes->NumChanges())
	{
		FindResolved();
	}
	else if (iNow - miMoved < IDE_INSPECTIONS_REFRESH)
	{
		return IDE_INSPECTIONS_REFRESH - (iNow - miMoved);
	}
	ShowFindings();
	return -1;
}


//////////////////////////////////////////////////////////////////////////
//
// A finding whose fix CIDEFindingFixes no longer has is resolved: its fix
// was made, however it was.
//
//////////////////////////////////////////////////////////////////////////
void CIDEInspectionResults::FindResolved(void)
{
	Ptr<CIDEFindingFixes>	pFixes;
	SIDEInspectionFinding*	psFinding;
	CArrayInt				aiFixable;
	size					i;

	pFixes = mpcContent->GetBuilding()->GetFixes();
	muiShownFixes = pFixes->NumChanges();
	aiFixable.Init();
	for (i = 0; i < masFindings.NumElements(); i++)
	{
		aiFixable.Add(0);
	}
	for (i = 0; i < pFixes->NumFixes(); i++)
	{
		aiFixable.SetValue(pFixes->GetFinding(i), 1);
		psFinding = masFindings.Get(pFixes->GetFinding(i));
		psFinding->szFix.Clear();
		pFixes->AppendFixName(i, &psFinding->szFix);
	}
	for (i = 0; i < masFindings.NumElements(); i++)
	{
		psFinding = masFindings.Get(i);
		psFinding->bResolved |= !psFinding->szFix.Empty() && (aiFixable.GetValue(i) == 0);
	}
	aiFixable.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// An edit of the open file szFile: the findings in it move with their
// text, and the tab shows them where they are once the edits stop (Poll).
//
//////////////////////////////////////////////////////////////////////////
void CIDEInspectionResults::AdjustPlaces(const char* szFile, SIDEPlaceChange* psChange)
{
	SIDEInspectionFinding*	psFinding;
	size					i;
	bool					bMoved;

	bMoved = false;
	for (i = 0; i < masFindings.NumElements(); i++)
	{
		psFinding = masFindings.Get(i);
		if (!psFinding->szFile.EqualsIgnoreCase(szFile))
		{
			continue;
		}
		if (IsTouched(psFinding->iLine, psChange))
		{
			if ((psFinding->iTouchedLine == -1) && psChange->psChange)
			{
				psFinding->iTouchedLine = psFinding->iLine;
				psFinding->iTouchedColumn = psFinding->iColumn;
			}
			psFinding->bCheckLine = true;
			bMoved = true;
		}
		bMoved |= AdjustIDEPlace(&psFinding->iLine, &psFinding->iColumn, psChange);
	}
	if (bMoved)
	{
		miMoved = GetDebugTickCount();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether an edit may have changed the text of line iLine, or has taken it
// out: UpdateEdited says whether it did.  A file's edits thrown away may
// have changed any.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEInspectionResults::IsTouched(int32 iLine, SIDEPlaceChange* psChange)
{
	int32	iFirst;
	int32	iLast;

	if (psChange->psChange == NULL)
	{
		return true;
	}
	iFirst = (int32)psChange->psChange->uiLine;
	iLast = (psChange->psChange->eChange == TDC_Removed) ? iFirst + (int32)psChange->psChange->uiLines : iFirst;
	return (iLine >= iFirst) && (iLine <= iLast);
}


//////////////////////////////////////////////////////////////////////////
//
// An open file's undo history has changed.  An edit just kept is the one
// that touched the findings with no state yet: they were where they were
// touched in the state before it.  An undo or a redo that goes back past
// that state has made the text what it was, so they are there again.
//
//////////////////////////////////////////////////////////////////////////
void CIDEInspectionResults::EditorUndoChanged(CTextArea* pcEditor, STextUndoChange* psUndo)
{
	Ptr<CIDEEditorTab>		pTab;
	SIDEInspectionFinding*	psFinding;
	size					i;
	bool					bBack;

	pTab = mpcContent->GetDocuments()->FindTab(pcEditor);
	if (pTab.IsNull())
	{
		return;
	}
	for (i = 0; i < masFindings.NumElements(); i++)
	{
		psFinding = masFindings.Get(i);
		if ((psFinding->iTouchedLine == -1) || !psFinding->szFile.EqualsIgnoreCase(pTab->GetFileName()))
		{
			continue;
		}
		if (psFinding->uiTouchedState == MAX_SIZE)
		{
			psFinding->uiTouchedState = psUndo->uiIdBefore;
			continue;
		}
		//An edit merged into others is undone with them, to the state before the first.
		bBack = (psUndo->eChange == TUC_Undone) && (psFinding->uiTouchedState >= psUndo->uiIdAfter) && (psFinding->uiTouchedState < psUndo->uiIdBefore);
		bBack = bBack || ((psUndo->eChange == TUC_Redone) && (psFinding->uiTouchedState > psUndo->uiIdBefore) && (psFinding->uiTouchedState <= psUndo->uiIdAfter));
		if (bBack)
		{
			psFinding->iLine = psFinding->iTouchedLine;
			psFinding->iColumn = psFinding->iTouchedColumn;
			psFinding->ForgetTouched();
			psFinding->bCheckLine = true;
			Moved();
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What a finding's row shows has changed with no edit of the text: Poll
// shows it.
//
//////////////////////////////////////////////////////////////////////////
void CIDEInspectionResults::Moved(void)
{
	miMoved = GetDebugTickCount();
	mpcContent->GetWindow()->RequestTick(IDE_INSPECTIONS_REFRESH);
}


//////////////////////////////////////////////////////////////////////////
//
// A file's tab is closing, and its undo history with it: the edits that
// touched its findings can't be undone any more.
//
//////////////////////////////////////////////////////////////////////////
void CIDEInspectionResults::FileClosed(const char* szFile)
{
	size	i;

	for (i = 0; i < masFindings.NumElements(); i++)
	{
		if (masFindings.Get(i)->szFile.EqualsIgnoreCase(szFile))
		{
			masFindings.Get(i)->ForgetTouched();
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A file was changed outside the IDE: its findings are where the run found
// them, whatever is there now, so each says it has changed.
//
//////////////////////////////////////////////////////////////////////////
void CIDEInspectionResults::FileChangedOutside(const char* szFile)
{
	size	i;

	for (i = 0; i < masFindings.NumElements(); i++)
	{
		if (masFindings.Get(i)->szFile.EqualsIgnoreCase(szFile))
		{
			masFindings.Get(i)->bStale = true;
			Moved();
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A finding's fix or suppression has just been made, as the last undo
// group; or another part of its fix, for one of several symbols.
//
//////////////////////////////////////////////////////////////////////////
void CIDEInspectionResults::FixMade(size uiFinding)
{
	SIDEInspectionFinding*	psFinding;

	if (uiFinding < masFindings.NumElements())
	{
		psFinding = masFindings.Get(uiFinding);
		psFinding->uiLastFix = mpcContent->GetEdit()->GetUndoGroup();
		if (psFinding->uiFirstFix == MAX_SIZE)
		{
			psFinding->uiFirstFix = psFinding->uiLastFix;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// An undo of what made a finding's fix, or of a part of it: the finding is
// open again.  Its fix isn't kept once it has been made, so it has none
// until the next run.  A suppression undone leaves it as it was.
//
//////////////////////////////////////////////////////////////////////////
void CIDEInspectionResults::GroupUndone(size uiGroup)
{
	SIDEInspectionFinding*	psFinding;
	size					i;

	for (i = 0; i < masFindings.NumElements(); i++)
	{
		psFinding = masFindings.Get(i);
		if ((psFinding->uiFirstFix != MAX_SIZE) && (uiGroup >= psFinding->uiFirstFix) && (uiGroup <= psFinding->uiLastFix))
		{
			psFinding->bResolved = false;
			if (!psFinding->bSuppressed)
			{
				psFinding->bStale = true;
				psFinding->szFix.Clear();
			}
			Moved();
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// And a redo of the last of it: resolved again.
//
//////////////////////////////////////////////////////////////////////////
void CIDEInspectionResults::GroupRedone(size uiGroup)
{
	size	i;

	for (i = 0; i < masFindings.NumElements(); i++)
	{
		if ((masFindings.Get(i)->uiLastFix != MAX_SIZE) && (masFindings.Get(i)->uiLastFix == uiGroup))
		{
			masFindings.Get(i)->bResolved = true;
			Moved();
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Each finding's line kept, from the texts the run read.  The findings are
// in order of file and line, so a file is read once and gone through once.
//
//////////////////////////////////////////////////////////////////////////
void CIDEInspectionResults::KeepLines(CWorkspaceFileTexts* pcTexts)
{
	SIDEInspectionFinding*	psFinding;
	CTextFile				cFile;
	const char*				szFile;
	const char*				szText;
	const char*				szEnd;
	size					uiLength;
	size					i;
	int32					iLine;

	szFile = NULL;
	szText = NULL;
	szEnd = NULL;
	iLine = 0;
	cFile.Init();
	for (i = 0; pcTexts && (i < masFindings.NumElements()); i++)
	{
		psFinding = masFindings.Get(i);
		if ((szFile == NULL) || !psFinding->szFile.Equals(szFile))
		{
			cFile.Kill();
			cFile.Init();
			szFile = psFinding->szFile.Text();
			iLine = 0;
			if (!pcTexts->GetFileText(szFile, &cFile, &szText, &uiLength))
			{
				szText = NULL;
			}
			szEnd = szText ? szText + uiLength : NULL;
		}
		if (szText && (psFinding->iLine >= iLine))
		{
			szText = FindLine(szText, szEnd, psFinding->iLine - iLine);
			iLine = psFinding->iLine;
			if (szText)
			{
				SetLine(&psFinding->szLine, szText, szEnd);
			}
		}
	}
	cFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The start of the line iLines after the one szText starts, NULL if the
// text ends before it.
//
//////////////////////////////////////////////////////////////////////////
const char* CIDEInspectionResults::FindLine(const char* szText, const char* szEnd, int32 iLines)
{
	for (; szText && (iLines > 0); iLines--)
	{
		szText = (const char*)memchr(szText, '\n', szEnd - szText);
		if (szText)
		{
			szText++;
		}
	}
	return szText;
}


//////////////////////////////////////////////////////////////////////////
//
// pszDest set to the line at szLine without the white space around it, so
// code only indented again is the same.
//
//////////////////////////////////////////////////////////////////////////
void CIDEInspectionResults::SetLine(CChars* pszDest, const char* szLine, const char* szEnd)
{
	const char*	szLineEnd;

	szLineEnd = (const char*)memchr(szLine, '\n', szEnd - szLine);
	pszDest->Clear();
	pszDest->AppendSubString(szLine, szLineEnd ? szLineEnd : szEnd);
	pszDest->StripWhitespace(true);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the line of each finding an edit has touched is still what the
// run read.  One that is gone isn't: the finding is then where it was, on
// what follows it.
//
//////////////////////////////////////////////////////////////////////////
void CIDEInspectionResults::UpdateEdited(void)
{
	SIDEInspectionFinding*	psFinding;
	CTextFile				cFile;
	CChars					szNow;
	const char*				szFile;
	const char*				szText;
	const char*				szLine;
	size					uiLength;
	size					i;

	szFile = NULL;
	szText = NULL;
	uiLength = 0;
	szNow.Init();
	cFile.Init();
	for (i = 0; i < masFindings.NumElements(); i++)
	{
		psFinding = masFindings.Get(i);
		if (!psFinding->bCheckLine)
		{
			continue;
		}
		psFinding->bCheckLine = false;
		if (psFinding->szLine.Empty())
		{
			continue;
		}
		if ((szFile == NULL) || !psFinding->szFile.Equals(szFile))
		{
			cFile.Kill();
			cFile.Init();
			szFile = psFinding->szFile.Text();
			if (!mpcContent->GetDocuments()->GetFileText(szFile, &cFile, &szText, &uiLength))
			{
				szText = NULL;
			}
		}
		szLine = szText ? FindLine(szText, szText + uiLength, psFinding->iLine) : NULL;
		szNow.Clear();
		if (szLine)
		{
			SetLine(&szNow, szLine, szText + uiLength);
		}
		psFinding->bEdited = !psFinding->szLine.Equals(szNow);
	}
	cFile.Kill();
	szNow.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The findings in a renamed file are in it by its new name, which Poll
// shows.
//
//////////////////////////////////////////////////////////////////////////
void CIDEInspectionResults::FileRenamed(const char* szFrom, const char* szTo)
{
	size	i;

	for (i = 0; i < masFindings.NumElements(); i++)
	{
		if (RenameIDEFileName(&masFindings.Get(i)->szFile, szFrom, szTo))
		{
			miMoved = GetDebugTickCount();
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The selected finding's fix and message over its code, or the selected
// check's report.  That the finding has changed is said after its message
// here too, as in the tree a long message leaves it out of sight.
//
//////////////////////////////////////////////////////////////////////////
void CIDEInspectionResults::ShowResultDetail(CIDEResultsPane* pcPane)
{
	SIDEInspectionFinding*	psFinding;
	const char*				szCheck;
	CInspection*			pcInspection;
	CIDEProfileFile			cFile;
	CChars					szMessage;

	mbCanFix = CanApplyFix() || CanFixAll();
	psFinding = GetSelectedFinding();
	szCheck = GetSelectedCheck();
	if (psFinding)
	{
		szMessage.Init(psFinding->szMessage);
		if (psFinding->IsChanged())
		{
			szMessage.Append("  (");
			szMessage.Append(IDE_INSPECTIONS_CHANGED);
			szMessage.Append(')');
		}
		mpDetail->ShowFinding(psFinding->szFix.Text(), CanApplyFix(), CanSuppress(), szMessage.Text());
		szMessage.Kill();
	}
	else if (szCheck && mcChecks.GetInspection(szCheck))
	{
		pcInspection = mcChecks.GetInspection(szCheck);
		cFile.Init(mpcContent);
		mpDetail->ShowCheck(pcInspection, CInspectionProfile::GetTier(cFile.GetState(szCheck), pcInspection->GetTier()), HasFixes(szCheck), CanFixAll(), CanDisable());
		cFile.Kill();
	}
	else
	{
		mpDetail->Clear();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether any finding of a check has, or had, a fix.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEInspectionResults::HasFixes(const char* szCheck)
{
	size	i;

	for (i = 0; i < masFindings.NumElements(); i++)
	{
		if (!masFindings.Get(i)->szFix.Empty() && masFindings.Get(i)->szCheck.Equals(szCheck))
		{
			return true;
		}
	}
	return false;
}
Ptr<CIDEInspectionDetail> CIDEInspectionResults::GetDetail(void) const { return mpDetail; }


//////////////////////////////////////////////////////////////////////////
//
// Where a finding (a row's data, from 1) is.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEInspectionResults::GetResultLocation(CIDEResultsPane* pcPane, int64 iData, SIDELocation* psDest)
{
	SIDEInspectionFinding*	psFinding;

	if ((iData <= 0) || ((size)iData > masFindings.NumElements()))
	{
		return false;
	}
	psFinding = masFindings.Get((size)iData - 1);
	psDest->Init(psFinding->szFile.Text());
	psDest->iLine = psFinding->iLine;
	psDest->iColumn = psFinding->iColumn;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The tab while it has no findings: before any run, and after one that
// found nothing.
//
//////////////////////////////////////////////////////////////////////////
void CIDEInspectionResults::GetEmptyText(CIDEResultsPane* pcPane, CChars* pszDest)
{
	pszDest->Append(mbRun ? "Analyse Solution found nothing" : "Build > Analyse Solution shows what it finds here");
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a finding is still to be dealt with: neither resolved nor
// excluded.  The pane keeps which are excluded, by their rows' data.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEInspectionResults::IsFindingOpen(size uiFinding)
{
	return !masFindings.Get(uiFinding)->bResolved && !IsFindingExcluded(uiFinding);
}


bool CIDEInspectionResults::IsFindingExcluded(size uiFinding) { return mpPane->IsResultExcluded((int64)uiFinding + 1); }


//////////////////////////////////////////////////////////////////////////
//
// Whether a finding has a row: Filter Resolved Items leaves out those that
// are resolved or excluded.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEInspectionResults::IsFindingShown(size uiFinding)
{
	return !mbFilterResolved || IsFindingOpen(uiFinding);
}


//////////////////////////////////////////////////////////////////////////
//
// A resolved finding's row, while it is shown, is dim.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEInspectionResults::IsResultResolved(CIDEResultsPane* pcPane, int64 iData)
{
	return (iData > 0) && ((size)iData <= masFindings.NumElements()) && masFindings.Get((size)iData - 1)->bResolved;
}


//////////////////////////////////////////////////////////////////////////
//
// A finding whose line has changed since the run has a dim row too, but is
// open: it is counted, and stepped to.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEInspectionResults::IsResultChanged(CIDEResultsPane* pcPane, int64 iData)
{
	return (iData > 0) && ((size)iData <= masFindings.NumElements()) && masFindings.Get((size)iData - 1)->IsChanged();
}


//////////////////////////////////////////////////////////////////////////
//
// Delete excludes the selected finding, or every one under the selected
// row, and Insert includes them again, as IntelliJ's: they are struck
// through and leave the counts, and Filter Resolved Items hides them.  They
// can't be removed, nor can IntelliJ's.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEInspectionResults::ExcludesResults(void) { return true; }
bool CIDEInspectionResults::RemovesResults(void) { return false; }
void CIDEInspectionResults::ExcludedResultsChanged(CIDEResultsPane* pcPane) { ShowFindings(); }


//////////////////////////////////////////////////////////////////////////
//
// The tree has the keys: Alt+Enter is then the selected finding's fix.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEInspectionResults::HasKeys(void)
{
	return mpPane.IsNotNull() && (mpcContent->GetWindow()->GetFocus()->GetFocussedComponent() == mpPane->GetTree());
}


//////////////////////////////////////////////////////////////////////////
//
// The finding selected, NULL if a row that groups others is, or none.
//
//////////////////////////////////////////////////////////////////////////
SIDEInspectionFinding* CIDEInspectionResults::GetSelectedFinding(void)
{
	int64	iData;

	iData = mpPane->GetResultData(mpPane->GetTree()->GetSelectedNode());
	return ((iData > 0) && ((size)iData <= masFindings.NumElements())) ? masFindings.Get((size)iData - 1) : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The check that is selected, or that found the finding selected; NULL if
// neither is.  A check's row is known by its key, and named by the first
// finding under it.
//
//////////////////////////////////////////////////////////////////////////
const char* CIDEInspectionResults::GetSelectedCheck(void)
{
	SIDEInspectionFinding*	psFinding;
	int32					iNode;

	psFinding = GetSelectedFinding();
	if (psFinding == NULL)
	{
		iNode = mpPane->GetTree()->GetSelectedNode();
		if ((iNode == TREE_NO_NODE) || !maszKeys.Get((size)iNode)->StartsWith(IDE_INSPECTIONS_CHECK_KEY))
		{
			return NULL;
		}
		while ((iNode != TREE_NO_NODE) && (mpPane->GetResultData(iNode) == 0))
		{
			iNode = mpPane->GetTree()->GetFirstChild(iNode);
		}
		if (iNode == TREE_NO_NODE)
		{
			return NULL;
		}
		psFinding = masFindings.Get((size)mpPane->GetResultData(iNode) - 1);
	}
	return psFinding->szCheck.Text();
}


//////////////////////////////////////////////////////////////////////////
//
// Apply Fix: the selected finding's, asking what its refactoring asks.
//
//////////////////////////////////////////////////////////////////////////
void CIDEInspectionResults::ApplyFix(void)
{
	SIDEInspectionFinding*	psFinding;
	int32					iFix;

	psFinding = GetSelectedFinding();
	iFix = (psFinding && !psFinding->bResolved) ? mpcContent->GetBuilding()->GetFixes()->FindFixOf(masFindings.GetIndex(psFinding)) : -1;
	if (iFix == -1)
	{
		mpcContent->ShowStatus("There is no fix for this row.");
		return;
	}
	mpcContent->GetBuilding()->GetFixes()->Apply((size)iFix, true);
}


bool CIDEInspectionResults::CanApplyFix(void)
{
	SIDEInspectionFinding*	psFinding;

	psFinding = GetSelectedFinding();
	return psFinding && !psFinding->bResolved && !mpcContent->GetBuilding()->IsAnalysing() && mpcContent->GetBuilding()->GetFixes()->IsForConfiguration()
		   && (mpcContent->GetBuilding()->GetFixes()->FindFixOf(masFindings.GetIndex(psFinding)) != -1);
}


//////////////////////////////////////////////////////////////////////////
//
// Fix All of This Check, IntelliJ's "Fix all problems": every fix of the
// selected check, or of the selected finding's, one after another.  The
// tree is made again once, when they have all been made (Poll).
//
//////////////////////////////////////////////////////////////////////////
void CIDEInspectionResults::FixAll(void)
{
	const char*	szCheck;

	szCheck = GetSelectedCheck();
	if (szCheck)
	{
		mpcContent->GetBuilding()->GetFixes()->ApplyAll(szCheck);
	}
}


bool CIDEInspectionResults::CanFixAll(void)
{
	const char*	szCheck;

	szCheck = GetSelectedCheck();
	return szCheck && !mpcContent->GetBuilding()->IsAnalysing() && mpcContent->GetBuilding()->GetFixes()->IsForConfiguration()
		   && mpcContent->GetBuilding()->GetFixes()->HasFixOfCheck(szCheck);
}


//////////////////////////////////////////////////////////////////////////
//
// The selected finding kept out of the next run by a comment
// (CIDESuppression), and resolved in this one.
//
//////////////////////////////////////////////////////////////////////////
void CIDEInspectionResults::Suppress(void)
{
	CIDESuppression			cSuppression;
	SIDEInspectionFinding*	psFinding;
	CChars					szStatus;
	CChars					szWhyNot;

	psFinding = GetSelectedFinding();
	if (!CanSuppress())
	{
		return;
	}
	szWhyNot.Init();
	cSuppression.Init(mpcContent);
	if (cSuppression.Suppress(psFinding->szFile.Text(), psFinding->iLine, psFinding->iColumn, psFinding->szCheck.Text(), &szWhyNot))
	{
		szStatus.Init("Suppressed ");
		szStatus.Append(psFinding->szCheck);
		psFinding->bResolved = true;
		psFinding->bSuppressed = true;
		FixMade(masFindings.GetIndex(psFinding));
		ShowFindings();
	}
	else
	{
		szStatus.Init("The finding can't be suppressed: ");
		szStatus.Append(szWhyNot);
	}
	szStatus.Append('.');
	mpcContent->ShowStatus(szStatus.Text());
	szStatus.Kill();
	cSuppression.Kill();
	szWhyNot.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Not a finding on a preprocessor line, which is in no declaration or
// statement.  One elsewhere that is in none is refused when it is chosen
// (CIDESuppression::Suppress): its file has to be read as C++ to know.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEInspectionResults::CanSuppress(void)
{
	SIDEInspectionFinding*	psFinding;
	CTextFile				cFile;
	const char*				szText;
	size					uiLength;
	bool					bResult;

	psFinding = GetSelectedFinding();
	if ((psFinding == NULL) || psFinding->bResolved || mpcContent->GetBuilding()->IsAnalysing())
	{
		return false;
	}
	cFile.Init();
	bResult = mpcContent->GetDocuments()->GetFileText(psFinding->szFile.Text(), &cFile, &szText, &uiLength);
	bResult = bResult && !CIDESuppression::IsDirective(szText, psFinding->iLine);
	cFile.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Disable Inspection: the selected check, or the selected finding's, turned
// off; and Set Severity's, its findings made warnings, for review, or what
// the check itself says.
//
//////////////////////////////////////////////////////////////////////////
void CIDEInspectionResults::Disable(void) { SetState(IPS_Off); }
void CIDEInspectionResults::SetWarning(void) { SetState(IPS_Warning); }
void CIDEInspectionResults::SetReview(void) { SetState(IPS_Review); }
void CIDEInspectionResults::SetOwnSeverity(void) { SetState(IPS_On); }


//////////////////////////////////////////////////////////////////////////
//
// The selected check's state set in the root's .inspections file
// (CIDEProfileFile), and its findings given what the files over them say
// now: those turned off are resolved, and the others have their tier.  One
// in a folder whose own file names the check stays as it is.  A check's row
// that is under the other tier now is selected there.
//
//////////////////////////////////////////////////////////////////////////
void CIDEInspectionResults::SetState(EInspectionState eState)
{
	CIDEProfileFile			cFile;
	CInspectionProfile		cProfile;
	SIDEInspectionFinding*	psFinding;
	EInspectionTier			eOwn;
	EInspectionState		eFinding;
	CChars					szCheck;
	CChars					szStatus;
	const char*				szSelected;
	size					i;
	bool					bWritten;
	bool					bCheckRow;

	if (!CanDisable())
	{
		return;
	}
	szCheck.Init(GetSelectedCheck());
	eOwn = mcChecks.GetInspection(szCheck.Text())->GetTier();
	if ((eState != IPS_Off) && (CInspectionProfile::GetTier(eState, eOwn) == eOwn))
	{
		//Its own needs no line.
		eState = IPS_On;
	}
	cFile.Init(mpcContent);
	cFile.Set(szCheck.Text(), eState);
	bWritten = !cFile.IsChanged() || cFile.Write();
	szStatus.Init(szCheck);
	AppendStateStatus(eState, eOwn, cFile.IsChanged(), bWritten, cFile.GetRoot(), &szStatus);
	mpcContent->ShowStatus(szStatus.Text());

	cProfile.Init(cFile.GetRoot(), NULL);
	for (i = 0; i < masFindings.NumElements(); i++)
	{
		psFinding = masFindings.Get(i);
		if (psFinding->szCheck.Equals(szCheck))
		{
			cProfile.AddFolders(psFinding->szFile.Text());
			eFinding = cProfile.GetState(szCheck.Text(), psFinding->szFile.Text());
			psFinding->bResolved |= eFinding == IPS_Off;
			psFinding->eTier = CInspectionProfile::GetTier(eFinding, eOwn);
		}
	}
	bCheckRow = GetSelectedFinding() == NULL;
	ShowFindings();
	szSelected = GetSelectedCheck();
	if (bCheckRow && (!szSelected || !szCheck.Equals(szSelected)))
	{
		SelectCheck(szCheck.Text());
	}
	cProfile.Kill();
	cFile.Kill();
	szStatus.Kill();
	szCheck.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A check's row selected, the first if it is under both tiers.  Nothing is
// if it has none.
//
//////////////////////////////////////////////////////////////////////////
void CIDEInspectionResults::SelectCheck(const char* szCheck)
{
	CChars	szKey;
	CChars	szSplitKey;
	size	i;

	szKey.Init(IDE_INSPECTIONS_CHECK_KEY);
	szKey.Append(szCheck);
	szSplitKey.Init(szKey);
	szSplitKey.Append(IDE_INSPECTIONS_TIER_KEY);
	for (i = 0; i < maszKeys.NumElements(); i++)
	{
		if (maszKeys.Get(i)->Equals(szKey) || maszKeys.Get(i)->StartsWith(szSplitKey.Text()))
		{
			mpPane->EndShowAt((int32)i);
			mpPane->ShowSelected();
			break;
		}
	}
	szSplitKey.Kill();
	szKey.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The status line, after the check's name, of its state set in the file
// under szRoot, or not: it was that already, or the file couldn't be
// written.
//
//////////////////////////////////////////////////////////////////////////
void CIDEInspectionResults::AppendStateStatus(EInspectionState eState, EInspectionTier eOwn, bool bChanged, bool bWritten, const char* szRoot, CChars* pszDest)
{
	const char*	szSet;

	szSet = (eState == IPS_Off) ? "turned off" : ((CInspectionProfile::GetTier(eState, eOwn) == IT_Warning) ? "made a warning" : "set for review");
	if (!bWritten)
	{
		pszDest->Append(" couldn't be ")->Append(szSet)->Append(": ")->Append(szRoot)->Append(INSPECTION_PROFILE_FILE)->Append(" couldn't be written.");
	}
	else if (eState == IPS_On)
	{
		pszDest->Append(" has its own severity ")->Append(bChanged ? "again" : "already")->Append((eOwn == IT_Warning) ? ", a warning." : ", for review.");
	}
	else
	{
		pszDest->Append(" is ")->Append(szSet)->Append(bChanged ? " in " : " already in ")->Append(szRoot)->Append(INSPECTION_PROFILE_FILE)->Append('.');
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A check with a finding that is not resolved.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEInspectionResults::CanDisable(void)
{
	const char*	szCheck;
	size		i;

	szCheck = GetSelectedCheck();
	if (szCheck && !mpcContent->GetBuilding()->IsAnalysing())
	{
		for (i = 0; i < masFindings.NumElements(); i++)
		{
			if (!masFindings.Get(i)->bResolved && masFindings.Get(i)->szCheck.Equals(szCheck))
			{
				return true;
			}
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Settings on its Inspections page, with the selected check chosen.
//
//////////////////////////////////////////////////////////////////////////
void CIDEInspectionResults::EditSettings(void) { mpcContent->GetSettings()->ShowInspections(GetSelectedCheck()); }


//////////////////////////////////////////////////////////////////////////
//
// The view options, as IntelliJ's: Group by Severity and Group by
// Directory, off to start, and Filter Resolved Items, on.
//
//////////////////////////////////////////////////////////////////////////
void CIDEInspectionResults::ToggleBySeverity(void)
{
	mbBySeverity = !mbBySeverity;
	ViewChanged();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEInspectionResults::ToggleByDirectory(void)
{
	mbByDirectory = !mbByDirectory;
	ViewChanged();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEInspectionResults::ToggleFilterResolved(void)
{
	mbFilterResolved = !mbFilterResolved;
	ViewChanged();
}


bool CIDEInspectionResults::IsBySeverity(void) { return mbBySeverity; }
bool CIDEInspectionResults::IsByDirectory(void) { return mbByDirectory; }
bool CIDEInspectionResults::IsFilterResolved(void) { return mbFilterResolved; }


//////////////////////////////////////////////////////////////////////////
//
// A view option was changed: the tree is made again with it, and it is
// kept in the settings' file.
//
//////////////////////////////////////////////////////////////////////////
void CIDEInspectionResults::ViewChanged(void)
{
	ShowFindings();
	mpPane->RefreshToolbar();
	mpcContent->GetSettings()->WriteSettings();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEInspectionResults::ReadSettings(CMarkupTag* pcSettings)
{
	CMarkupTag*	pcTag;

	pcTag = pcSettings->GetTag(IDE_INSPECTIONS_SETTINGS_TAG);
	if ((pcTag == NULL) || mpPane.IsNull())
	{
		return;
	}
	mbBySeverity = ReadIDEBoolAttribute(pcTag, IDE_INSPECTIONS_SEVERITY_ATTRIBUTE, false);
	mbByDirectory = ReadIDEBoolAttribute(pcTag, IDE_INSPECTIONS_DIRECTORY_ATTRIBUTE, false);
	mbFilterResolved = ReadIDEBoolAttribute(pcTag, IDE_INSPECTIONS_FILTER_ATTRIBUTE, true);
	mpPane->ReadSettings(pcTag);
	ShowFindings();
	mpPane->RefreshToolbar();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEInspectionResults::WriteSettings(CXMLWriter* pcWriter)
{
	if (mpPane.IsNull())
	{
		return;
	}
	pcWriter->Begin(IDE_INSPECTIONS_SETTINGS_TAG);
	pcWriter->Attribute(IDE_INSPECTIONS_SEVERITY_ATTRIBUTE, mbBySeverity);
	pcWriter->Attribute(IDE_INSPECTIONS_DIRECTORY_ATTRIBUTE, mbByDirectory);
	pcWriter->Attribute(IDE_INSPECTIONS_FILTER_ATTRIBUTE, mbFilterResolved);
	mpPane->WriteSettings(pcWriter);
	pcWriter->End();
}


//////////////////////////////////////////////////////////////////////////
//
// Rerun is Analyse Solution again, in this tab.
//
//////////////////////////////////////////////////////////////////////////
void CIDEInspectionResults::RerunResults(CIDEResultsPane* pcPane) { mpcContent->GetBuilding()->AnalyseAgain(); }
bool CIDEInspectionResults::CanRerunResults(CIDEResultsPane* pcPane) { return mpcContent->GetBuilding()->CanAnalyse(); }
bool CIDEInspectionResults::RerunsResults(void) { return true; }


//////////////////////////////////////////////////////////////////////////
//
// The tree made again from the findings as they are now.  The row that was
// selected is selected again, or the next still there (FindNodeAfter).
//
//////////////////////////////////////////////////////////////////////////
void CIDEInspectionResults::ShowFindings(void)
{
	Ptr<CTreeContainer>	pTree;
	CArrayInt64			aiOldData;
	CArrayChars			aszOldKeys;
	int32				iOldNode;
	int32				iNode;

	miMoved = -1;
	if (masFindings.NumElements() == 0)
	{
		return;
	}
	UpdateEdited();
	KeepOpenRows();
	pTree = mpPane->GetTree();
	iOldNode = pTree->GetSelectedNode();
	aiOldData.Init();
	for (iNode = 0; iNode < pTree->NumNodes(); iNode++)
	{
		aiOldData.Add(pTree->GetNodeData(iNode));
	}
	aszOldKeys.Init();
	aszOldKeys.Copy(&maszKeys);
	AddTree();
	mpPane->EndShowAt(FindNodeAfter(&aiOldData, &aszOldKeys, iOldNode));
	mpPane->ShowSelected();
	aszOldKeys.Kill();
	aiOldData.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Which of the tree's rows are open, kept for AddKey before the tree is
// made again.
//
//////////////////////////////////////////////////////////////////////////
void CIDEInspectionResults::KeepOpenRows(void)
{
	Ptr<CTreeContainer>	pTree;
	int32				iNode;
	bool				bOpen;

	pTree = mpPane->GetTree();
	for (iNode = 0; iNode < pTree->NumNodes(); iNode++)
	{
		if (!maszKeys.Get((size)iNode)->Empty())
		{
			bOpen = pTree->IsExpanded(iNode);
			mcOpen.Put(maszKeys.GetText((size)iNode), &bOpen);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The tree made: the root's row and what is under it.  Whoever calls it
// ends the show (CIDEResultsPane::EndShowAt) with the row to select.
//
//////////////////////////////////////////////////////////////////////////
void CIDEInspectionResults::AddTree(void)
{
	CArrayIDEInspectionRows	asRows;
	SIDEInspectionRow*		psRow;
	CChars					szDetail;
	int32					iRoot;
	size					i;

	asRows.Init();
	for (i = 0; i < masFindings.NumElements(); i++)
	{
		if (IsFindingShown(i))
		{
			psRow = asRows.Add();
			psRow->psFinding = masFindings.Get(i);
			psRow->uiFinding = i;
			psRow->eTier = mbBySeverity ? psRow->psFinding->eTier : IT_Warning;
			psRow->uiFolder = 0;
			if (mbByDirectory)
			{
				psRow->uiFolder = (size)(FindPathFileName(psRow->psFinding->szFile.Text()) - psRow->psFinding->szFile.Text());
			}
		}
	}
	asRows.QuickSort(&CompareRows);

	mpPane->BeginShow(false);
	maszKeys.ReInit();
	szDetail.Init();
	AppendCounts(asRows.GetData(), asRows.NumElements(), &szDetail);
	iRoot = mpPane->AddGroup(TREE_NO_NODE, mszTitle.Text(), szDetail.Text());
	szDetail.Kill();
	AddKey(iRoot, IDE_INSPECTIONS_ROOT_KEY, true);
	AddRows(iRoot, asRows.GetData(), asRows.NumElements(), mbBySeverity ? IIL_Tier : IIL_Check);
	asRows.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The tiers if they are grouped by severity, the checks in alphabetical
// order, the folders if they are grouped by directory, and each one's
// findings in the run's order: by file, line and column.
//
//////////////////////////////////////////////////////////////////////////
int CIDEInspectionResults::CompareRows(const void* pvLeft, const void* pvRight)
{
	const SIDEInspectionRow*	psLeft;
	const SIDEInspectionRow*	psRight;
	size						uiShorter;
	int							iResult;

	psLeft = (const SIDEInspectionRow*)pvLeft;
	psRight = (const SIDEInspectionRow*)pvRight;
	iResult = (int)psLeft->eTier - (int)psRight->eTier;
	if (iResult == 0)
	{
		iResult = StringInsensitiveCompare(psLeft->psFinding->szCheck.Text(), psRight->psFinding->szCheck.Text());
	}
	if (iResult == 0)
	{
		uiShorter = (psLeft->uiFolder < psRight->uiFolder) ? psLeft->uiFolder : psRight->uiFolder;
		iResult = memcmp(psLeft->psFinding->szFile.Text(), psRight->psFinding->szFile.Text(), uiShorter);
	}
	if (iResult == 0)
	{
		iResult = CAnalysis::CompareInts((int64)psLeft->uiFolder, (int64)psRight->uiFolder);
	}
	if (iResult == 0)
	{
		iResult = CAnalysis::CompareInts((int64)psLeft->uiFinding, (int64)psRight->uiFinding);
	}
	return iResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether two findings under one row are under one row of eLevel too.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEInspectionResults::IsSameGroup(SIDEInspectionRow* psLeft, SIDEInspectionRow* psRight, EIDEInspectionLevel eLevel)
{
	switch (eLevel)
	{
	case IIL_Tier:
		return psLeft->eTier == psRight->eTier;
	case IIL_Check:
		return psLeft->psFinding->szCheck.Equals(psRight->psFinding->szCheck);
	case IIL_Folder:
		return (psLeft->uiFolder == psRight->uiFolder) && (memcmp(psLeft->psFinding->szFile.Text(), psRight->psFinding->szFile.Text(), psLeft->uiFolder) == 0);
	case IIL_File:
		return psLeft->psFinding->szFile.Equals(psRight->psFinding->szFile);
	default:
		return false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The rows of eLevel under iParent for its findings (pasRows, sorted), and
// under each the levels inside it.  A finding's row is its line's number,
// dim, and its message, with its tier's icon, and whether it has changed
// since the run.
//
//////////////////////////////////////////////////////////////////////////
void CIDEInspectionResults::AddRows(int32 iParent, SIDEInspectionRow* pasRows, size uiRows, EIDEInspectionLevel eLevel)
{
	SIDEInspectionFinding*	psFinding;
	size					i;
	size					uiEnd;
	int32					iNode;

	if (eLevel == IIL_Finding)
	{
		for (i = 0; i < uiRows; i++)
		{
			psFinding = pasRows[i].psFinding;
			mpPane->AddNumberedMessage(iParent, psFinding->iLine, psFinding->szMessage.Text(), psFinding->IsChanged() ? IDE_INSPECTIONS_CHANGED : "", mpcContent->GetInspectionIcon(psFinding->eTier), (int64)pasRows[i].uiFinding + 1);
			maszKeys.Add("");
		}
		return;
	}
	for (i = 0; i < uiRows; i = uiEnd)
	{
		for (uiEnd = i + 1; (uiEnd < uiRows) && IsSameGroup(&pasRows[i], &pasRows[uiEnd], eLevel); uiEnd++)
		{
		}
		iNode = AddGroupRow(iParent, pasRows, uiRows, i, uiEnd - i, eLevel);
		AddRows(iNode, &pasRows[i], uiEnd - i, GetNextLevel(eLevel));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The level inside eLevel in the tree as it is grouped.
//
//////////////////////////////////////////////////////////////////////////
EIDEInspectionLevel CIDEInspectionResults::GetNextLevel(EIDEInspectionLevel eLevel)
{
	if (eLevel == IIL_Check)
	{
		return mbByDirectory ? IIL_Folder : IIL_File;
	}
	return (EIDEInspectionLevel)(eLevel + 1);
}


//////////////////////////////////////////////////////////////////////////
//
// The row grouping the uiCount findings from uiFirst of pasRows, the
// findings under iParent: a check's, "StubBody  4 for review, last run 5",
// closed when it is first shown; or, open, a tier's, a folder's, or a
// file's, with its folder after the counts if it isn't under it and the
// file before or after it is another of its name, as Find Usages' has.
//
//////////////////////////////////////////////////////////////////////////
int32 CIDEInspectionResults::AddGroupRow(int32 iParent, SIDEInspectionRow* pasRows, size uiRows, size uiFirst, size uiCount, EIDEInspectionLevel eLevel)
{
	SIDEInspectionFinding*	psFinding;
	CChars					szDetail;
	CChars					szKey;
	CChars					szFolder;
	CChars					szShown;
	const char*				szFile;
	const char*				szName;
	int32					iNode;
	bool					bShared;

	psFinding = pasRows[uiFirst].psFinding;
	szDetail.Init();
	AppendCounts(&pasRows[uiFirst], uiCount, &szDetail);
	szKey.Init();
	AppendKey(psFinding, eLevel, &szKey);
	if (eLevel == IIL_Check)
	{
		//How many there were is of both tiers, so it isn't said of one.
		if ((psFinding->iLastRun >= 0) && !IsSplit(psFinding))
		{
			szDetail.Append(szDetail.Empty() ? "  last run " : ", last run ")->Append(psFinding->iLastRun);
		}
		iNode = mpPane->AddGroup(iParent, psFinding->szCheck.Text(), szDetail.Text());
		AddKey(iNode, szKey.Text(), false);
	}
	else if (eLevel == IIL_Tier)
	{
		iNode = mpPane->AddGroup(iParent, (psFinding->eTier == IT_Warning) ? "Warnings" : "For review", szDetail.Text());
		AddKey(iNode, szKey.Text(), true);
	}
	else if (eLevel == IIL_Folder)
	{
		szFolder.Init();
		AppendFolder(psFinding, &szFolder);
		szShown.Init();
		mpcContent->GetPaths()->AppendShown(&szShown, szFolder.Text());
		iNode = mpPane->AddGroup(iParent, szShown.Text(), szDetail.Text());
		szShown.Kill();
		szFolder.Kill();
		AddKey(iNode, szKey.Text(), true);
	}
	else
	{
		szFile = psFinding->szFile.Text();
		szName = FindPathFileName(szFile);
		bShared = (uiFirst > 0) && (StringCompare(FindPathFileName(pasRows[uiFirst - 1].psFinding->szFile.Text()), szName) == 0);
		bShared = bShared || ((uiFirst + uiCount < uiRows) && (StringCompare(FindPathFileName(pasRows[uiFirst + uiCount].psFinding->szFile.Text()), szName) == 0));
		if (bShared && !mbByDirectory)
		{
			szFolder.Init();
			AppendFolder(psFinding, &szFolder);
			szDetail.Append("  ");
			mpcContent->GetPaths()->AppendShown(&szDetail, szFolder.Text());
			szFolder.Kill();
		}
		iNode = mpPane->AddFileGroup(iParent, szFile, szDetail.Text());
		AddKey(iNode, szKey.Text(), true);
	}
	szKey.Kill();
	szDetail.Kill();
	return iNode;
}


//////////////////////////////////////////////////////////////////////////
//
// The folder a finding's file is in, with no slash after it.
//
//////////////////////////////////////////////////////////////////////////
void CIDEInspectionResults::AppendFolder(SIDEInspectionFinding* psFinding, CChars* pszDest)
{
	const char*	szFile;
	const char*	szName;

	szFile = psFinding->szFile.Text();
	szName = FindPathFileName(szFile);
	if (szName > szFile + 1)
	{
		pszDest->AppendSubString(szFile, szName - 1);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What the row of eLevel over a finding is known by when the tree is made
// again, however it is grouped then.
//
//////////////////////////////////////////////////////////////////////////
void CIDEInspectionResults::AppendKey(SIDEInspectionFinding* psFinding, EIDEInspectionLevel eLevel, CChars* pszDest)
{
	switch (eLevel)
	{
	case IIL_Tier:
		pszDest->Append("tier ")->Append((int32)psFinding->eTier);
		break;
	case IIL_Check:
		pszDest->Append(IDE_INSPECTIONS_CHECK_KEY)->Append(psFinding->szCheck);
		break;
	case IIL_Folder:
		pszDest->Append("folder ")->Append(psFinding->szCheck)->Append('\n');
		AppendFolder(psFinding, pszDest);
		break;
	default:
		pszDest->Append("file ")->Append(psFinding->szCheck)->Append('\n')->Append(psFinding->szFile);
		break;
	}
	if (mbBySeverity && (eLevel != IIL_Tier) && (psFinding->eTier != mcChecks.GetInspection(psFinding->szCheck.Text())->GetTier()))
	{
		//The check may have a row under the other tier too.
		pszDest->Append(IDE_INSPECTIONS_TIER_KEY)->Append((int32)psFinding->eTier);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a finding's check has rows under both tiers.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEInspectionResults::IsSplit(SIDEInspectionFinding* psFinding)
{
	size	i;

	for (i = 0; mbBySeverity && (i < masFindings.NumElements()); i++)
	{
		if ((masFindings.Get(i)->eTier != psFinding->eTier) && IsFindingShown(i) && masFindings.Get(i)->szCheck.Equals(psFinding->szCheck))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// A row that groups others, just added, given its key: it is open or closed
// as it was when it was last shown, or as bOpen says if it is new.
//
//////////////////////////////////////////////////////////////////////////
void CIDEInspectionResults::AddKey(int32 iNode, const char* szKey, bool bOpen)
{
	bool*	pbOpen;

	maszKeys.Add(szKey);
	pbOpen = mcOpen.Get(szKey);
	mpPane->GetTree()->SetExpanded(iNode, pbOpen ? *pbOpen : bOpen);
}


//////////////////////////////////////////////////////////////////////////
//
// "  4 warnings 6 for review": the open findings of pasRows by tier, a tier
// with none left out.
//
//////////////////////////////////////////////////////////////////////////
void CIDEInspectionResults::AppendCounts(SIDEInspectionRow* pasRows, size uiCount, CChars* pszDest)
{
	size	auiCounts[IT_Review + 1];
	size	i;

	auiCounts[IT_Warning] = 0;
	auiCounts[IT_Review] = 0;
	for (i = 0; i < uiCount; i++)
	{
		if (IsFindingOpen(pasRows[i].uiFinding))
		{
			auiCounts[pasRows[i].psFinding->eTier]++;
		}
	}
	if (auiCounts[IT_Warning] > 0)
	{
		AppendIDECount(pszDest->Append("  "), auiCounts[IT_Warning], " warning", " warnings");
	}
	if (auiCounts[IT_Review] > 0)
	{
		AppendIDECount(pszDest->Append((auiCounts[IT_Warning] > 0) ? " " : "  "), auiCounts[IT_Review], " for review", " for review");
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The row with szKey, TREE_NO_NODE if there is none.
//
//////////////////////////////////////////////////////////////////////////
int32 CIDEInspectionResults::FindKeyNode(const char* szKey)
{
	size	i;

	for (i = 0; i < maszKeys.NumElements(); i++)
	{
		if (maszKeys.Get(i)->Equals(szKey))
		{
			return (int32)i;
		}
	}
	return TREE_NO_NODE;
}


//////////////////////////////////////////////////////////////////////////
//
// The row of a new run to select for what was selected in the last: for a
// finding (psWanted) the one with its file, check and message nearest its
// line, else its file's row, else its check's; for another row the one with
// its key.  With none of them, the root's.
//
//////////////////////////////////////////////////////////////////////////
int32 CIDEInspectionResults::FindLikeNode(SIDEInspectionFinding* psWanted, const char* szKey)
{
	SIDEInspectionFinding*	psFinding;
	CChars					szGroup;
	size					i;
	int64					iData;
	int32					iDistance;
	int32					iNearest;
	int32					iNode;

	iNode = TREE_NO_NODE;
	if (psWanted)
	{
		iData = 0;
		iNearest = 0;
		for (i = 0; i < masFindings.NumElements(); i++)
		{
			psFinding = masFindings.Get(i);
			iDistance = (psFinding->iLine > psWanted->iLine) ? psFinding->iLine - psWanted->iLine : psWanted->iLine - psFinding->iLine;
			if (((iData == 0) || (iDistance < iNearest)) && psFinding->szFile.Equals(psWanted->szFile) && psFinding->szCheck.Equals(psWanted->szCheck) && psFinding->szMessage.Equals(psWanted->szMessage))
			{
				iData = (int64)i + 1;
				iNearest = iDistance;
			}
		}
		if (iData > 0)
		{
			iNode = mpPane->FindResultNode(iData);
		}
		for (i = IIL_File + 1; (i > IIL_Check) && (iNode == TREE_NO_NODE); i--)
		{
			szGroup.Init();
			AppendKey(psWanted, (EIDEInspectionLevel)(i - 1), &szGroup);
			iNode = FindKeyNode(szGroup.Text());
			szGroup.Kill();
		}
	}
	else if (szKey[0] != '\0')
	{
		iNode = FindKeyNode(szKey);
	}
	return (iNode != TREE_NO_NODE) ? iNode : 0;
}


//////////////////////////////////////////////////////////////////////////
//
// The row to select for iOldNode of the tree there was (its nodes' data and
// keys): the same one, else the next after it of its kind, a finding or a
// row that groups them, that is still there, else the last before it.  The
// root's if there is none.
//
//////////////////////////////////////////////////////////////////////////
int32 CIDEInspectionResults::FindNodeAfter(CArrayInt64* paiOldData, CArrayChars* paszOldKeys, int32 iOldNode)
{
	Ptr<CTreeContainer>		pTree;
	CHashMapString<int32>	cKeyNodes;
	CArrayInt				aiDataNodes;
	int32*					piNode;
	int32					iNode;
	int32					iFound;
	int32					iStep;
	size					i;
	int64					iData;
	bool					bFinding;

	if (iOldNode == TREE_NO_NODE)
	{
		return 0;
	}
	pTree = mpPane->GetTree();
	cKeyNodes.Init();
	aiDataNodes.Init();
	for (i = 0; i <= masFindings.NumElements(); i++)
	{
		aiDataNodes.Add(TREE_NO_NODE);
	}
	for (iNode = 0; iNode < pTree->NumNodes(); iNode++)
	{
		iData = pTree->GetNodeData(iNode);
		if (iData > 0)
		{
			aiDataNodes.SetValue((size)iData, iNode);
		}
		else
		{
			cKeyNodes.Put(maszKeys.GetText((size)iNode), &iNode);
		}
	}

	iFound = TREE_NO_NODE;
	bFinding = paiOldData->GetValue((size)iOldNode) > 0;
	for (iStep = 1; (iStep >= -1) && (iFound == TREE_NO_NODE); iStep -= 2)
	{
		for (iNode = iOldNode; (iNode >= 0) && ((size)iNode < paiOldData->NumElements()) && (iFound == TREE_NO_NODE); iNode += iStep)
		{
			iData = paiOldData->GetValue((size)iNode);
			if (bFinding && (iData > 0))
			{
				iFound = aiDataNodes.GetValue((size)iData);
			}
			else if (!bFinding && (iData == 0))
			{
				piNode = cKeyNodes.Get(paszOldKeys->GetText((size)iNode));
				iFound = piNode ? *piNode : TREE_NO_NODE;
			}
		}
	}
	aiDataNodes.Kill();
	cKeyNodes.Kill();
	return (iFound != TREE_NO_NODE) ? iFound : 0;
}
