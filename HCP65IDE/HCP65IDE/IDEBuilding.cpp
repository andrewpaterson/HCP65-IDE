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
#include <stdio.h>
#include <string.h>
#include "BaseLib/FileUtil.h"
#include "BaseLib/Logger.h"
#include "BaseLib/Timer.h"
#include "BaseLib/StringHelper.h"
#include "BaseLib/TextFile.h"
#include "StandardLib/Objects.h"
#include "StandardLib/ObjectReader.h"
#include "StandardLib/ObjectWriter.h"
#include "SupportLib/ImageColour.h"
#include "SupportLib/ImageColourConverter.h"
#include "SupportLib/TrueTypeFont.h"
#include "SupportLib/TrueTypeFontFactory.h"
#include "WindowLib/GridContainer.h"
#include "WindowLib/FillContainer.h"
#include "WindowLib/ScrollPane.h"
#include "WindowLib/Label.h"
#include "WindowLib/JewelTheme.h"
#include "WindowLib/JewelImageGenerator.h"
#include "VisualStudioLib/VcxProjectConfigurations.h"
#include "GitLib/GitRepository.h"
#include "GitLib/GitRepositories.h"
#include "GitLib/GitCommand.h"
#include "IDEGit.h"
#include "IDEGitStatus.h"
#include "StandardLib/ClassDefines.h"
#include "VisualStudioLib/VcxText.h"
#include "IDEContent.h"
#include "IDEBuilding.h"


#define IDE_BUILD_POLL			50		//Milliseconds between looks at a running build.



//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEBuilding::Init(CIDEContent* pcContent)
{
	PreInit();
	mpcContent = pcContent;
	mcBuild.Init();
	mcListings.Init();
	maCleanUpBoxes.Init();
	mszLibc65.Init();
	muiListingToShow = MAX_SIZE;
	muiBuilds = 0;
	mpStopDialog = NULL;
	mbStopRebuild = false;
	mbAnalysePending = false;
	mpcAnalysis = NULL;
	mcAnalysisTexts.Init();
	mpAnalysisWait = NULL;
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEBuilding::Class(void)
{
	CIDEFeature::Class();
	U_Unknown(CWorkspaceBuild, mcBuild);
	U_Unknown(CCPP65ListingIndex, mcListings);
	M_Pointer(mpBuildPane);
	M_Pointer(mpMessages);
	M_Pointer(mpFixes);
	M_Pointer(mpBuildTool);
	M_Pointer(mpDialog);
	M_Pointer(mpCleanUp);
	M_Pointer(mpStopDialog);
	U_Bool(mbStopRebuild);
	M_Embedded(maCleanUpBoxes);
	U_String(mszLibc65);
	U_Size(muiListingToShow);
	U_Size(muiBuilds);
	U_Bool(mbAnalysePending);
	U_Pointer(mpcAnalysis);
	U_Unknown(CIDEAnalysisTexts, mcAnalysisTexts);
	M_Pointer(mpAnalysisWait);
}


//////////////////////////////////////////////////////////////////////////
//
// An object's memory is freed without its destructor running, so it
// takes itself off what it listens to.
//
//////////////////////////////////////////////////////////////////////////
void CIDEBuilding::Free(void)
{
	KillAnalysis();
	mcAnalysisTexts.Kill();
	mszLibc65.Kill();
	mcBuild.Kill();
	mcListings.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The Build tab is shown under the editor.
//
//////////////////////////////////////////////////////////////////////////
void CIDEBuilding::ShowBuildTab(void)
{
	mpcContent->GetDock()->Show(mpBuildTool);
}


//////////////////////////////////////////////////////////////////////////
//
// A refactoring's notes of what it left for the user, each a line with a
// place ("file:line:column: note: ..."), added after what the Build tab
// has and the tab shown: they are gone to as a build's messages are.
// What was there stays (an Analyse Solution's findings and their fixes:
// the refactoring may be one of them, applied from this tab).
//
//////////////////////////////////////////////////////////////////////////
void CIDEBuilding::ShowNotes(CArrayChars* paszLines)
{
	mpBuildPane->AppendLines(paszLines);
	ShowBuildTab();
}


//////////////////////////////////////////////////////////////////////////
//
// Where the HCP65 compiler's system headers (<stdint.h>) are: Libc65.
// The code model is told too, which indexes what an HCP65 configuration
// builds with them (CWorkspaceIndex::SetLibc65Directory).
//
//////////////////////////////////////////////////////////////////////////
void CIDEBuilding::SetLibc65Directory(const char* szDirectory)
{
	CFileUtil	cFileUtil;

	mszLibc65.Set(szDirectory);
	cFileUtil.FullPath(&mszLibc65);
	mpcContent->GetCodeModel()->SetLibc65Directory(mszLibc65.Text());
}


const char* CIDEBuilding::GetLibc65Directory(void) { return mszLibc65.Text(); }


//////////////////////////////////////////////////////////////////////////
//
// Build: what isn't up to date is built (a GCC or MSVC build can tell; an
// HCP65 build compiles everything).  While debugging it asks first
// (AskToStopDebugging).
//
//////////////////////////////////////////////////////////////////////////
bool CIDEBuilding::Build(void)
{
	if (mpcContent->GetDebugging()->IsDebugging())
	{
		mbStopRebuild = false;
		mpcContent->GetWindow()->Post(this, &CIDEBuilding::AskToStopDebugging);
		return false;
	}
	return StartBuild(false);
}


//////////////////////////////////////////////////////////////////////////
//
// Rebuild All: Build, with everything built whether or not it is up to
// date.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEBuilding::RebuildAll(void)
{
	if (mpcContent->GetDebugging()->IsDebugging())
	{
		mbStopRebuild = true;
		mpcContent->GetWindow()->Post(this, &CIDEBuilding::AskToStopDebugging);
		return false;
	}
	return StartBuild(true);
}


//////////////////////////////////////////////////////////////////////////
//
// Analyse Solution: the Analyse command's checks (InspectionLib) over the
// open solutions' files under the first one's repository, in the chosen
// build configuration as the code model has indexed it, the findings in
// the Build tab.  When the index isn't up to date it runs once it is
// (PollAnalysis).  It runs on its own thread, the IDE going on beside it.
// False if there is no solution, or a build or another analysis is running.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEBuilding::Analyse(void)
{
	CArrayChars	aszLines;

	if (!CanAnalyse())
	{
		return false;
	}
	mpFixes->StopFixing();
	ClearBuildTab();
	ShowBuildTab();
	mpBuildPane->SetProgress(0.0f, mpcContent->GetTheme()->GetColour(TC_Accent));
	mbAnalysePending = true;
	if (IsIndexBusy())
	{
		aszLines.Init();
		aszLines.Add("Analyse Solution runs when the index is up to date.");
		mpBuildPane->AppendLines(&aszLines);
		aszLines.Kill();
		mpcContent->GetWindow()->RequestTick(IDE_BUILD_POLL);
		return true;
	}
	StartAnalysisRun();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Analyse Solution is offered with a solution open, and no build or
// analysis running.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEBuilding::CanAnalyse(void)
{
	return mpcContent->GetSolutions()->IsSolutionOpen() && !mcBuild.IsRunning() && !IsAnalysing();
}


//////////////////////////////////////////////////////////////////////////
//
// Each tick: a waiting Analyse Solution starts once the index is up to
// date, and a running one shows how far it has got, and its findings once
// it has ended.
//
//////////////////////////////////////////////////////////////////////////
void CIDEBuilding::PollAnalysis(Ptr<CWindow> pWindow)
{
	mpFixes->Continue();
	if (mpcAnalysis)
	{
		if (mpcContent->GetCodeModel()->IsAnalysing())
		{
			ShowAnalysisProgress();
			pWindow->RequestTick(IDE_BUILD_POLL);
		}
		else
		{
			FinishAnalysis();
		}
		return;
	}
	if (!mbAnalysePending)
	{
		return;
	}
	if (IsIndexBusy())
	{
		pWindow->RequestTick(IDE_BUILD_POLL);
		return;
	}
	StartAnalysisRun();
}


//////////////////////////////////////////////////////////////////////////
//
// Analyse Solution waits for the index, or runs, or has ended but isn't
// shown yet (the script's analysed step waits for it).
//
//////////////////////////////////////////////////////////////////////////
bool CIDEBuilding::IsAnalysing(void) { return mbAnalysePending || (mpcAnalysis != NULL); }


//////////////////////////////////////////////////////////////////////////
//
// The index is being made, or an open file's edits aren't in it yet
// (CIDEEditedFiles::IsCaughtUp).
//
//////////////////////////////////////////////////////////////////////////
bool CIDEBuilding::IsIndexBusy(void)
{
	return mpcContent->GetCodeModel()->IsIndexing() || !mpcContent->GetEditedFiles()->IsCaughtUp();
}


//////////////////////////////////////////////////////////////////////////
//
// Analyse Solution started on the code model's analysis thread
// (CIDECodeModel::StartAnalysis), over the open files' texts as they are
// now; PollAnalysis shows it.
//
//////////////////////////////////////////////////////////////////////////
void CIDEBuilding::StartAnalysisRun(void)
{
	CChars	szRoot;

	mbAnalysePending = false;
	szRoot.Init();
	FindAnalysisRoot(&szRoot);
	mpcAnalysis = NewMalloc<CAnalysis>();
	mpcAnalysis->Init(mpcContent->GetCodeModel()->GetIndex(), szRoot.Text());
	mpcAnalysis->AddInspections();
	mcAnalysisTexts.Copy(mpcContent);
	mpcAnalysis->SetWorkspace(mpcContent->GetCodeModel(), &mcAnalysisTexts);
	SetAnalysisHistory();
	mpcContent->GetCodeModel()->StartAnalysis(mpcAnalysis);
	szRoot.Kill();
	ShowAnalysisProgress();
	mpcContent->GetWindow()->RequestTick(IDE_BUILD_POLL);
}


//////////////////////////////////////////////////////////////////////////
//
// The repositories the solution's files are in, whose recent commits the
// analysis reads (CAnalysis::SetHistory, for CoChange) on its thread.
//
//////////////////////////////////////////////////////////////////////////
void CIDEBuilding::SetAnalysisHistory(void)
{
	CGitRepositories*	pcGit;
	CArrayChars			aszRepositories;
	size				i;

	pcGit = mpcContent->GetGitStatus()->GetGit();
	aszRepositories.Init();
	for (i = 0; i < pcGit->NumRepositories(); i++)
	{
		aszRepositories.Add(pcGit->GetRepository(i)->GetRoot());
	}
	mpcAnalysis->SetHistory(RunGit, &aszRepositories);
	aszRepositories.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The Build tab's bar: the checks finished of all of them.
//
//////////////////////////////////////////////////////////////////////////
void CIDEBuilding::ShowAnalysisProgress(void)
{
	size	uiTotal;

	uiTotal = mpcAnalysis->NumInspections();
	mpBuildPane->SetProgress((uiTotal > 0) ? (float)mpcAnalysis->NumInspected() / (float)uiTotal : 0.0f, mpcContent->GetTheme()->GetColour(TC_Accent));
}


//////////////////////////////////////////////////////////////////////////
//
// The run has ended: its findings go to the Inspection Results tab, and it
// is written to the Build tab, its files in full (the tab opens them), each check's count against the last run's, kept beside the
// first solution (CAnalysis::GetCountsFile) whichever of the IDE and
// hcp65index ran it.  The bar is green if it found nothing, else the
// warnings' colour.  A cancelled run's findings are partial: it says only
// that it was cancelled, and the counts are left as they were.
//
//////////////////////////////////////////////////////////////////////////
void CIDEBuilding::FinishAnalysis(void)
{
	CChars			szOutput;
	CArrayChars		aszLines;
	CChars			szSolution;
	CChars			szCounts;
	CMapStringInt	cLastCounts;
	bool			bLast;

	mpcContent->GetCodeModel()->WaitForAnalysis();
	aszLines.Init();
	if (mpcAnalysis->IsCancelled())
	{
		aszLines.Add("Analyse Solution cancelled.");
		mpBuildPane->AppendLines(&aszLines);
		mpBuildPane->SetProgress(1.0f, mpcContent->GetTheme()->GetColour(TC_Warning));
	}
	else
	{
		szSolution.Init();
		GetFirstSolution(&szSolution);
		szCounts.Init();
		CAnalysis::GetCountsFile(szSolution.Text(), &szCounts);
		cLastCounts.Init();
		bLast = CAnalysis::ReadCounts(szCounts.Text(), &cLastCounts);
		szOutput.Init();
		mpcAnalysis->Print(&szOutput, false, bLast ? &cLastCounts : NULL);
		mpcAnalysis->WriteCounts(szCounts.Text());
		mpFixes->Keep(mpcAnalysis);
		mpcContent->GetInspectionResults()->Keep(mpcAnalysis, szSolution.Text(), bLast ? &cLastCounts : NULL);
		cLastCounts.Kill();
		szCounts.Kill();
		szSolution.Kill();
		if (szOutput.EndsWith('\n'))
		{
			szOutput.RemoveFromEnd(1);
		}
		szOutput.SplitLines(&aszLines);
		mpBuildPane->AppendLines(&aszLines);
		mpBuildPane->SetProgress(1.0f, mpcContent->GetTheme()->GetColour((mpcAnalysis->NumFindings() == 0) ? TC_Success : TC_Warning));
		szOutput.Kill();
	}
	aszLines.Kill();
	KillAnalysis();
}


//////////////////////////////////////////////////////////////////////////
//
// The run, cancelled and waited for if it is running, and what it read,
// forgotten.
//
//////////////////////////////////////////////////////////////////////////
void CIDEBuilding::KillAnalysis(void)
{
	if (mpcAnalysis)
	{
		mpcContent->GetCodeModel()->CancelAnalysis();
		mpcAnalysis->Kill();
		SafeFree(mpcAnalysis);
	}
	mcAnalysisTexts.Kill();
	mcAnalysisTexts.Init();
}


//////////////////////////////////////////////////////////////////////////
//
// Build > Cancel (no key yet): a build
// stops as soon as it can, the Build tab ending "build cancelled." once it
// has (PollBuild).  Analyse Solution,
// waiting or running, stops, its run at its next check or inside a long
// one.  False if nothing is running.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEBuilding::Cancel(void)
{
	CArrayChars	aszLines;

	if (mcBuild.IsRunning())
	{
		mcBuild.Cancel();
		mpcContent->GetWindow()->RequestTick(0);
		return true;
	}
	if (mbAnalysePending)
	{
		mbAnalysePending = false;
		aszLines.Init();
		aszLines.Add("Analyse Solution cancelled.");
		mpBuildPane->AppendLines(&aszLines);
		aszLines.Kill();
		mpBuildPane->SetProgress(1.0f, mpcContent->GetTheme()->GetColour(TC_Warning));
		return true;
	}
	if (mpcAnalysis)
	{
		mpcContent->GetCodeModel()->CancelAnalysis();
		FinishAnalysis();
		return true;
	}
	return false;
}


bool CIDEBuilding::CanCancel(void) { return mcBuild.IsRunning() || IsAnalysing(); }
void CIDEBuilding::SetBuildDelay(int iMilliseconds) { mcBuild.SetDelay(iMilliseconds); }  //HCP65 builds wait so long before they compile, unless cancelled: for checking.


//////////////////////////////////////////////////////////////////////////
//
// On the UI thread, before it writes into the index (an edit indexed now,
// for Rename, Find Usages or a refactoring): returns once Analyse
// Solution's run has ended, a dialog saying so meanwhile, the window going
// on.  Its Cancel cancels the run.
//
//////////////////////////////////////////////////////////////////////////
void CIDEBuilding::WaitForAnalysisOnUIThread(void)
{
	bool	bFinished;

	if (!mpcContent->GetCodeModel()->IsAnalysing())
	{
		return;
	}
	OTMallocHeld<CProgressDialog>(mpAnalysisWait, mpcContent->GetWindow(), mpcContent->GetDialogLook(), "Analyse Solution", "Waiting for Analyse Solution to finish: the index can't change while it runs.");
	mpAnalysisWait->SetTicker(this, &CIDEBuilding::AnalysisWaitTick);
	AnalysisWaitTick();
	bFinished = mpAnalysisWait->Show();
	mpAnalysisWait = NULL;
	if (!bFinished)
	{
		Cancel();
	}
	mpcContent->GetCodeModel()->WaitForAnalysis();
}


//////////////////////////////////////////////////////////////////////////
//
// The wait's dialog, each tick: how far the run has got, and closed once
// it has ended.
//
//////////////////////////////////////////////////////////////////////////
void CIDEBuilding::AnalysisWaitTick(void)
{
	if (!mpcContent->GetCodeModel()->IsAnalysing())
	{
		mpAnalysisWait->Finish();
		return;
	}
	if (mpcAnalysis)
	{
		mpAnalysisWait->SetProgress((int64)mpcAnalysis->NumInspected(), (int64)mpcAnalysis->NumInspections());
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEAnalysisTexts::Init(void)
{
	maszNames.Init();
	maszTexts.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEAnalysisTexts::Kill(void)
{
	maszTexts.Kill();
	maszNames.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// On the UI thread: each open file's text, as its editor has it now.
//
//////////////////////////////////////////////////////////////////////////
void CIDEAnalysisTexts::Copy(CIDEContent* pcContent)
{
	size				i;
	Ptr<CIDEEditorTab>	pTab;

	for (i = 0; i < pcContent->GetDocuments()->NumTabs(); i++)
	{
		pTab = pcContent->GetDocuments()->GetTab(i);
		maszNames.Add(pTab->GetFileName());
		maszTexts.Add(pTab->GetEditor()->GetText());
	}
}


//////////////////////////////////////////////////////////////////////////
//
// On any thread: a file's text as its editor had it when copied, else as
// the disk has it (CIDEDocuments::GetFileText's rules).
//
//////////////////////////////////////////////////////////////////////////
bool CIDEAnalysisTexts::GetFileText(const char* szFileName, CTextFile* pcFile, const char** pszText, size* puiLength)
{
	size	i;

	for (i = 0; i < maszNames.NumElements(); i++)
	{
		if (StringCompare(maszNames.GetText(i), szFileName) == 0)
		{
			*pszText = maszTexts.GetText(i);
			*puiLength = maszTexts.Get(i)->Length();
			return true;
		}
	}
	return CIDEDocuments::GetDiskFileText(szFileName, pcFile, pszText, puiLength);
}


//////////////////////////////////////////////////////////////////////////
//
// What is analysed: the files under the git repository the first open
// solution is in, or under its folder if it isn't in one.
//
//////////////////////////////////////////////////////////////////////////
void CIDEBuilding::FindAnalysisRoot(CChars* pszDest)
{
	CFileUtil	cFileUtil;
	CChars		szFolder;

	szFolder.Init();
	GetFirstSolution(&szFolder);
	cFileUtil.RemoveLastFromPath(&szFolder);
	if (!FindGitRoot(szFolder.Text(), pszDest))
	{
		pszDest->Append(szFolder);
	}
	szFolder.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The first open solution's file, in full.
//
//////////////////////////////////////////////////////////////////////////
void CIDEBuilding::GetFirstSolution(CChars* pszDest)
{
	CFileUtil	cFileUtil;

	pszDest->Append(mpcContent->GetWorkspace()->GetSolution(0)->mszFile.Text());
	cFileUtil.FullPath(pszDest);
}


//////////////////////////////////////////////////////////////////////////
//
// Build or Rebuild All while debugging, from the tick after (a dialog is
// shown from a tick): as Visual Studio, it asks whether to stop debugging;
// stopped, the build starts.  A build while debugging would rebind the
// breakpoints to the new program's addresses in the old program running,
// and leave its stopped frames pointing into the freed line tables.
//
//////////////////////////////////////////////////////////////////////////
void CIDEBuilding::AskToStopDebugging(void)
{
	bool	bStop;

	OTMallocHeld<CMessageDialog>(mpStopDialog, mpcContent->GetWindow(), mpcContent->GetDialogLook(), "Build", "Do you want to stop debugging?");
	mpStopDialog->GetDialog()->SetOKCaption("Stop Debugging");
	bStop = mpStopDialog->Show();
	mpStopDialog = NULL;
	if (bStop)
	{
		mpcContent->GetDebugging()->StopDebugging();
		StartBuild(mbStopRebuild);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Starts building the solution in the chosen build configuration, its
// output in the Build tab.  False if there is no solution or a build is
// running, or if no solution has the build configuration, as the Build tab
// says.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEBuilding::StartBuild(bool bRebuild)
{
	CArrayChars	aszLines;
	CArrayInt	aiOrder;
	bool		bResult;

	if (!mpcContent->GetSolutions()->IsSolutionOpen() || mcBuild.IsRunning())
	{
		return false;
	}
	aiOrder.Init();
	if (mpcContent->GetBuildConfigurations()->HasConfiguration())
	{
		mpcContent->GetWorkspace()->GetBuildOrder(mpcContent->GetBuildConfigurations()->GetConfigurationName(), &aiOrder);
	}
	bResult = aiOrder.NumElements() > 0;
	aiOrder.Kill();
	if (!bResult)
	{
		ShowNothingToBuild();
		return false;
	}

	//The listings of every solution built are read, in place of the last build's.
	mbAnalysePending = false;
	muiBuilds++;
	SetListings(false);
	ClearBuildTab();
	ShowBuildTab();
	aszLines.Init();
	mcBuild.SetRebuild(bRebuild);
	bResult = mcBuild.Start(mpcContent->GetWorkspace(), mpcContent->GetBuildConfigurations()->GetConfigurationName(), mszLibc65.Text(), NULL, this, &aszLines);
	if (bResult)
	{
		FinishBuild();
	}
	mpBuildPane->AppendLines(&aszLines);
	ShowBuildProgress();
	aszLines.Kill();
	if (mcBuild.IsRunning())
	{
		mpcContent->GetWindow()->RequestTick(IDE_BUILD_POLL);
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The Build tab emptied for a new build's output, and the message last
// stepped to with it.
//
//////////////////////////////////////////////////////////////////////////
void CIDEBuilding::ClearBuildTab(void)
{
	mpBuildPane->Clear();
	mpMessages->Clear();
}


//////////////////////////////////////////////////////////////////////////
//
// Build was asked for but the chosen run configuration builds nothing: the
// Build tab says why, as the Run tab does for one with no tool.
//
//////////////////////////////////////////////////////////////////////////
void CIDEBuilding::ShowNothingToBuild(void)
{
	CRunConfiguration*	pcRun;
	CArrayChars			aszLines;
	CChars				szLine;

	pcRun = mpcContent->GetBuildConfigurations()->GetRunConfiguration();
	szLine.Init();
	if (pcRun == NULL)
	{
		szLine.Append("No run configuration is chosen: add one in Edit Configurations.");
	}
	else if (pcRun->GetConfiguration()[0] == '\0')
	{
		szLine.Append(pcRun->GetName());
		szLine.Append(" has no build configuration: choose one in Edit Configurations.");
	}
	else
	{
		szLine.Append(pcRun->GetName());
		szLine.Append(" builds ");
		szLine.Append(pcRun->GetConfiguration());
		szLine.Append(", which no open solution has: choose another build configuration in Edit Configurations.");
	}
	aszLines.Init();
	aszLines.Add(szLine.Text());
	ClearBuildTab();
	ShowBuildTab();
	mpBuildPane->AppendLines(&aszLines);
	aszLines.Kill();
	szLine.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A running build's new output goes in the Build tab.  When an
// HCP65 build succeeds its listings are read.
//
//////////////////////////////////////////////////////////////////////////
void CIDEBuilding::PollBuild(Ptr<CWindow> pWindow)
{
	CArrayChars	aszLines;
	bool		bRunning;

	if (!mcBuild.IsRunning())
	{
		return;
	}

	aszLines.Init();
	bRunning = mcBuild.Poll(&aszLines);
	if (!bRunning)
	{
		FinishBuild();
	}
	mpBuildPane->AppendLines(&aszLines);
	ShowBuildProgress();
	aszLines.Kill();
	if (mcBuild.IsRunning())
	{
		pWindow->RequestTick(IDE_BUILD_POLL);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The build pane's bar: blue while the build runs, as far as it has got
// over the solutions it builds (each an equal part); then all green if
// every solution built, else all red.
//
//////////////////////////////////////////////////////////////////////////
void CIDEBuilding::ShowBuildProgress(void)
{
	if (mcBuild.IsRunning() && (mcBuild.NumSteps() > 0))
	{
		mpBuildPane->SetProgress(mcBuild.GetFraction(), mpcContent->GetTheme()->GetColour(TC_Accent));
	}
	else if (mcBuild.GetState() == BS_Succeeded)
	{
		mpBuildPane->SetProgress(1.0f, mpcContent->GetTheme()->GetColour(TC_Success));
	}
	else if ((mcBuild.GetState() == BS_Failed) || (mcBuild.GetState() == BS_Cancelled))
	{
		mpBuildPane->SetProgress(1.0f, mpcContent->GetTheme()->GetColour(TC_Failure));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A solution of the build has built (CWorkspaceBuild): an HCP65 build has
// its listings read.  The build goes on.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEBuilding::SolutionBuilt(size uiSolution, CBuildConfiguration* pcConfiguration, CArrayChars* paszLines)
{
	if (pcConfiguration->IsHCP65())
	{
		ReadListings(paszLines);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// When the build has finished and every solution built, the programs' new
// line tables bind the breakpoints in their source.  Debugging is told it
// has finished either way (a Profile waiting on it).
//
//////////////////////////////////////////////////////////////////////////
void CIDEBuilding::FinishBuild(void)
{
	bool	bSucceeded;

	if (mcBuild.IsRunning())
	{
		return;
	}
	bSucceeded = mcBuild.GetState() == BS_Succeeded;
	if (bSucceeded)
	{
		mpcContent->GetDebugging()->ReadLineTables();
	}
	mpcContent->GetDebugging()->BuildFinished(bSucceeded);
}


//////////////////////////////////////////////////////////////////////////
//
// The last solution build's listings, added to those of the solutions
// built before it, given to the open files.  A line asked for
// (ShowListingAfterBuild) shows its code.
//
//////////////////////////////////////////////////////////////////////////
void CIDEBuilding::ReadListings(CArrayChars* paszLines)
{
	CFileUtil	cFileUtil;
	CChars		szDirectory;
	CChars		szLine;
	CArrayChars	aszFiles;
	size		i;
	size		uiRead;

	uiRead = mcListings.NumListings();
	szDirectory.Init();
	mcBuild.GetSolutionBuild()->GetBuild()->GetListingDirectory(&szDirectory);
	aszFiles.Init();
	cFileUtil.FindAllFiles(szDirectory.Text(), &aszFiles);
	for (i = 0; i < aszFiles.NumElements(); i++)
	{
		if (aszFiles.Get(i)->EndsWithIgnoreCase(".lst"))
		{
			mcListings.ReadListing(aszFiles.GetText(i));
		}
	}
	uiRead = mcListings.NumListings() - uiRead;
	szLine.Init("Read ");
	AppendIDECount(&szLine, uiRead, " listing from ", " listings from ");
	mpcContent->GetPaths()->AppendShown(&szLine, szDirectory.Text());
	szLine.Append('.');
	paszLines->Add(szLine.Text());
	szLine.Kill();
	aszFiles.Kill();
	szDirectory.Kill();

	SetListings(true);
	if ((muiListingToShow != MAX_SIZE) && HasActiveTab())
	{
		mpcContent->GetDocuments()->GetActiveTab()->ToggleListing(muiListingToShow);
		muiListingToShow = MAX_SIZE;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The open files are given the listings (bListings), or none and the
// listings are forgotten.
//
//////////////////////////////////////////////////////////////////////////
void CIDEBuilding::SetListings(bool bListings)
{
	size	i;

	if (!bListings)
	{
		mcListings.Kill();
		mcListings.Init();
	}
	for (i = 0; i < mpcContent->GetDocuments()->NumTabs(); i++)
	{
		mpcContent->GetDocuments()->GetTab(i)->SetListings(bListings ? &mcListings : NULL);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// When the next HCP65 build has succeeded, line uiLine (from 0) of the
// selected file shows its code, as clicking its mark does.
//
//////////////////////////////////////////////////////////////////////////
void CIDEBuilding::ShowListingAfterBuild(size uiLine)
{
	muiListingToShow = uiLine;
}


bool CIDEBuilding::IsBuilding(void) { return mcBuild.IsRunning(); }


CCPP65ListingIndex* CIDEBuilding::GetListings(void) { return &mcListings; }  //The last HCP65 build's, for showing a line's assembly.


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////


Ptr<CIDEBuildPane> CIDEBuilding::GetBuildPane(void) const { return mpBuildPane; }


Ptr<CDockPane> CIDEBuilding::GetBuildTool(void) const { return mpBuildTool; }


//////////////////////////////////////////////////////////////////////////
//
// The Build tab, what the build writes and its progress, put at psPlace.
//
//////////////////////////////////////////////////////////////////////////
void CIDEBuilding::CreatePane(SDockPlace* psPlace)
{
	OTMallocHeld<CIDEBuildPane>(mpBuildPane, mpcContent->GetWindow(), mpcContent->GetTheme(), mpcContent->GetCodeFamily(), mpcContent->GetTheme()->GetColour(TC_Text));
	mpBuildPane->SetMessageColours(mpcContent->GetTheme()->GetColour(TC_Failure), mpcContent->GetTheme()->GetColour(TC_Warning));
	OTMallocHeld<CIDEMessageOutput>(mpMessages, mpcContent, mpBuildPane, "build messages");
	OTMallocHeld<CIDEFindingFixes>(mpFixes, mpcContent);
	mpFixes->AddMenuItems(mpMessages->GetMenu());
	mpBuildTool = mpcContent->GetDock()->AddPane(IDE_BUILD_ID, "Build", NULL, mpBuildPane->GetComponent(), DPK_Tool, psPlace);
}


//////////////////////////////////////////////////////////////////////////
//
// Build (Control+F9, as IntelliJ IDEA's Build Project: the user,
// 2026-11-20, as Control+Shift+B is IntelliJ's Go to Type Declaration) and
// Edit Build Configurations.
//
//////////////////////////////////////////////////////////////////////////
void CIDEBuilding::AddCommands(Ptr<CCommandSet> pCommands)
{
	pCommands->Add("Build.Build", "Build", "Control+F9", Ptr<CImageCel>(), this, &CIDEBuilding::Build);
	pCommands->Add("Build.RebuildAll", "Rebuild All", "", Ptr<CImageCel>(), this, &CIDEBuilding::RebuildAll);
	pCommands->Add("Build.Analyse", "Analyse Solution", "", Ptr<CImageCel>(), this, &CIDEBuilding::Analyse)->SetEnabledCheck(this, &CIDEBuilding::CanAnalyse);
	pCommands->Add("Build.Cancel", "Cancel", "Control+Pause/Break", Ptr<CImageCel>(), this, &CIDEBuilding::Cancel)->SetEnabledCheck(this, &CIDEBuilding::CanCancel);
	pCommands->AddPosted("Build.EditConfigurations", "Edit Build Configurations...", "", Ptr<CImageCel>(), this, &CIDEBuilding::ShowEditDialog)->SetEnabledCheck(this, &CIDEBuilding::CanEditConfigurations);
}


//////////////////////////////////////////////////////////////////////////
//
// The Build menu's items, in pMenu.
//
//////////////////////////////////////////////////////////////////////////
void CIDEBuilding::AddBuildItems(Ptr<CMenuContainer> pMenu)
{
	pMenu->AddItem(mpcContent->GetCommands()->Find("Build.Build"));
	pMenu->AddItem(mpcContent->GetCommands()->Find("Build.RebuildAll"));
	pMenu->AddItem(mpcContent->GetCommands()->Find("Build.Analyse"));
	pMenu->AddItem(mpcContent->GetCommands()->Find("Build.Cancel"));
	pMenu->AddItem(mpcContent->GetCommands()->Find("Build.EditConfigurations"));
}


//////////////////////////////////////////////////////////////////////////
//
// A running build uses the configurations, which saving reads again.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEBuilding::CanEditConfigurations(void)
{
	return mpcContent->GetSolutions()->IsSolutionOpen() && !mcBuild.IsRunning();
}


//////////////////////////////////////////////////////////////////////////
//
// The startup solution's build configurations edited, the chosen one
// selected.  OK saves them; Clean Up saves
// them and then offers the configurations no solution builds.
//
//////////////////////////////////////////////////////////////////////////
void CIDEBuilding::ShowEditDialog(void)
{
	CBuildWorkspaceSolution*	pcSolution;
	bool						bOK;
	bool						bCleanUp;

	if (!CanEditConfigurations())
	{
		return;
	}
	pcSolution = mpcContent->GetWorkspace()->GetStartupSolution();
	if (pcSolution == NULL)
	{
		return;
	}
	OTMallocHeld<CIDEBuildConfigurationsDialog>(mpDialog, mpcContent->GetWindow(), mpcContent->GetDialogLook(), &pcSolution->mcSolution, pcSolution->GetStartupProjectName(), mpcContent->GetBuildConfigurations()->GetConfigurationName());
	if (mpcContent->GetScript()->GetVariables()->szBuildEdits != NULL)
	{
		mpDialog->ApplyEdits(mpcContent->GetScript()->GetVariables()->szBuildEdits);
	}
	bOK = mpDialog->Show();
	bCleanUp = StringCompare(mpDialog->GetDialog()->GetClicked(), IDE_BUILD_DIALOG_CLEAN_UP) == 0;
	if (bOK || bCleanUp)
	{
		SaveEdits(&mpDialog, pcSolution);
	}
	mpDialog = NULL;
	if (bCleanUp)
	{
		ShowCleanUpDialog();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The dialog's edits go in the solution and its projects and sheets, which
// are read again.  Run configurations follow a build configuration that
// was renamed, a new one gets one so it can be chosen, and one removed
// takes its own with it.  The code is indexed again, as it is parsed as
// they say, which stops while they change.  The status line says how it
// went, what was done besides what was asked (a project given a
// configuration of its own), if another open solution still has the old
// name, as a build configuration is chosen by its name across them, and if
// run configurations are left building what was removed.  A scripted run
// leaves the files alone, as it does the layout.
//
//////////////////////////////////////////////////////////////////////////
void CIDEBuilding::SaveEdits(CIDEBuildConfigurationsDialog* pcDialog, CBuildWorkspaceSolution* pcSolution)
{
	CBuildWorkspace*		pcWorkspace;
	CIDEBuildDialogEntry*	pcEntry;
	CArrayChars				aszOld;
	CArrayChars				aszNew;
	CArrayChars				aszAdded;
	CArrayChars				aszRemoved;
	CArrayChars				aszKept;
	CChars					szStatus;
	CChars					szNote;
	char*					szRenamed;
	bool					bResult;
	bool					bShared;
	bool					bFound;
	size					i;
	size					j;

	if (!pcDialog->IsEdited())
	{
		return;
	}
	if (!mpcContent->IsKeepingSettings())
	{
		mpcContent->ShowStatus("A scripted run doesn't save build configurations.");
		return;
	}

	//What was renamed, added and removed, by name: the solution is read again before they are needed.
	pcWorkspace = mpcContent->GetWorkspace();
	aszOld.Init();
	aszNew.Init();
	aszAdded.Init();
	aszRemoved.Init();
	aszKept.Init();
	for (i = 0; i < pcDialog->NumEntries(); i++)
	{
		pcEntry = pcDialog->GetEntry(i);
		if (pcEntry->mbNew)
		{
			aszAdded.Add(pcEntry->mszName.Text());
		}
		else if (!pcEntry->mszName.Equals(pcEntry->mszSource))
		{
			aszOld.Add(pcEntry->mszSource.Text());
			aszNew.Add(pcEntry->mszName.Text());
		}
	}
	for (i = 0; i < pcSolution->mcSolution.NumConfigurations(); i++)
	{
		bFound = false;
		for (j = 0; j < pcDialog->NumEntries(); j++)
		{
			bFound |= !pcDialog->GetEntry(j)->mbNew && pcDialog->GetEntry(j)->mszSource.Equals(pcSolution->mcSolution.GetConfiguration(i));
		}
		if (!bFound)
		{
			aszRemoved.Add(pcSolution->mcSolution.GetConfiguration(i));
		}
	}

	mpcContent->GetCodeModel()->Reset();
	szNote.Init();
	bResult = pcDialog->Write(&szNote);
	pcSolution->Reopen();
	bShared = false;
	szStatus.Init();
	if (bResult)
	{
		bShared = pcWorkspace->BuildConfigurationsEdited(pcSolution, &aszOld, &aszNew, &aszAdded, &aszRemoved, &aszKept);
		szRenamed = CBuildWorkspace::FindConfigurationRename(&aszOld, &aszNew, mpcContent->GetBuildConfigurations()->GetConfigurationName());
		if (szRenamed != NULL)
		{
			mpcContent->GetBuildConfigurations()->SetConfigurationName(szRenamed);
		}
		for (i = 0; i < aszRemoved.NumElements(); i++)
		{
			//The toolbar's configuration, if no open solution has it any more (the toolbar chooses by a run
			//configuration's name alone, so it doesn't move to one kept).
			if ((pcWorkspace->FindAnyConfiguration(aszRemoved.GetText(i)) == NULL) && (StringCompare(mpcContent->GetBuildConfigurations()->GetConfigurationName(), aszRemoved.GetText(i)) == 0))
			{
				mpcContent->GetBuildConfigurations()->SetConfigurationName("");
			}
		}

		szStatus.Set("Saved");
		if (bShared)
		{
			szStatus.Append(", but another open solution still has the old name of a build configuration you renamed");
		}
		if (aszKept.NumElements() == 1)
		{
			szStatus.Append(bShared ? ", and run configuration " : ", but run configuration ");
			szStatus.Append(aszKept.GetText(0));
			szStatus.Append(" builds a build configuration you removed: choose another for it in Edit Configurations");
		}
		else if (aszKept.NumElements() > 1)
		{
			szStatus.Append(bShared ? ", and " : ", but ");
			szStatus.Append((uint32)aszKept.NumElements());
			szStatus.Append(" run configurations build build configurations you removed: choose others for them in Edit Configurations");
		}
		else if (!bShared)
		{
			szStatus.Append(" the build configurations");
		}
		szStatus.Append('.');
		if (!szNote.Empty())
		{
			szStatus.Append("  ")->Append(szNote);
		}
	}
	else
	{
		szStatus.Set("Could not save the build configurations: a project, a property sheet or the solution couldn't be written.  What was written before it stays.");
	}
	mpcContent->GetSolutions()->WorkspaceChanged(true);
	mpcContent->ShowStatus(szStatus.Text());
	szStatus.Kill();
	szNote.Kill();
	aszKept.Kill();
	aszRemoved.Kill();
	aszAdded.Kill();
	aszNew.Kill();
	aszOld.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The configurations of the open solutions' projects that none of those
// solutions builds, added to paszFiles and paszNames (a project's file and
// one of its configurations' names).  A solution builds a project as the
// configuration its row names, or with no row as the one called what the
// solution configuration is.
//
//////////////////////////////////////////////////////////////////////////
void CIDEBuilding::FindUnbuiltConfigurations(CArrayChars* paszFiles, CArrayChars* paszNames)
{
	CBuildWorkspace*					pcWorkspace;
	CVcxSolution*						pcSolution;
	CVcxSolutionProject*				pcProject;
	CVcxSolutionProject*				pcOther;
	CVcxSolutionProjectConfiguration*	pcRow;
	CArrayChars							aszSeen;
	CArrayChars							aszBuilt;
	CArrayChars							aszNames;
	CChars								szName;
	size								i;
	size								j;
	size								k;
	size								l;

	pcWorkspace = mpcContent->GetWorkspace();
	aszSeen.Init();
	for (i = 0; i < pcWorkspace->NumSolutions(); i++)
	{
		for (j = 0; j < pcWorkspace->GetSolution(i)->mcSolution.NumProjects(); j++)
		{
			pcProject = pcWorkspace->GetSolution(i)->mcSolution.GetProject(j);
			if (!pcProject->IsVcxProject() || !pcProject->IsLoaded() || aszSeen.Contains(pcProject->GetProject()->GetFileName()))
			{
				continue;
			}
			aszSeen.Add(pcProject->GetProject()->GetFileName());

			aszBuilt.Init();
			for (k = 0; k < pcWorkspace->NumSolutions(); k++)
			{
				pcSolution = &pcWorkspace->GetSolution(k)->mcSolution;
				pcOther = NULL;
				for (l = 0; l < pcSolution->NumProjects(); l++)
				{
					pcOther = pcSolution->GetProject(l);
					if (pcOther->IsLoaded() && (StringCompare(pcOther->GetProject()->GetFileName(), pcProject->GetProject()->GetFileName()) == 0))
					{
						break;
					}
				}
				for (size m = 0; (l < pcSolution->NumProjects()) && (m < pcSolution->NumConfigurations()); m++)
				{
					pcRow = pcOther->FindConfiguration(pcSolution->GetConfiguration(m));
					szName.Init();
					AppendVcxConfiguration(pcRow ? pcRow->GetProjectConfiguration() : pcSolution->GetConfiguration(m), &szName);
					aszBuilt.AddIfUnique(szName.Text());
					szName.Kill();
				}
			}

			aszNames.Init();
			GetVcxProjectConfigurationNames(pcProject->GetProject()->GetFileName(), &aszNames);
			for (k = 0; k < aszNames.NumElements(); k++)
			{
				if (!aszBuilt.Contains(aszNames.GetText(k)))
				{
					paszFiles->Add(pcProject->GetProject()->GetFileName());
					paszNames->Add(aszNames.GetText(k));
				}
			}
			aszNames.Kill();
			aszBuilt.Kill();
		}
	}
	aszSeen.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Clean Up: the projects'
// configurations that no open solution builds, which removing and renaming
// build configurations leave behind, each a box to tick.  None is ticked:
// a solution that isn't open may build one (a library's Reference, for a
// program of another solution), and that can't be known from here.  Remove
// takes the ticked ones out of their projects, which are read again.  For
// checking, HCP65_IDE_CLEANUP=all ticks them all and each is printed.
//
//////////////////////////////////////////////////////////////////////////
void CIDEBuilding::ShowCleanUpDialog(void)
{
	CBuildWorkspace*	pcWorkspace;
	CArrayChars			aszFiles;
	CArrayChars			aszNames;
	CFileUtil			cFileUtil;
	CChars				szLabel;
	CChars				szStatus;
	size				uiRemoved;
	size				i;
	bool				bOK;

	aszFiles.Init();
	aszNames.Init();
	FindUnbuiltConfigurations(&aszFiles, &aszNames);
	if (aszFiles.NumElements() == 0)
	{
		mpcContent->ShowStatus("Nothing to clean up: every configuration of the open solutions' projects is built by one of them.");
		aszNames.Kill();
		aszFiles.Kill();
		return;
	}

	OTMallocHeld<CDialog>(mpCleanUp, mpcContent->GetWindow(), mpcContent->GetDialogLook(), "Clean Up Configurations");
	mpCleanUp->AddDivider("Not built by any open solution; another solution may build one");
	szLabel.Init();
	for (i = 0; i < aszFiles.NumElements(); i++)
	{
		szLabel.Set("");
		cFileUtil.GetFileName(&szLabel, aszFiles.GetText(i));
		szLabel.Append(": ")->Append(aszNames.GetText(i));
		maCleanUpBoxes.Add(mpCleanUp->AddCheckBox(szLabel.Text(), (mpcContent->GetScript()->GetVariables()->szCleanup != NULL) && (StringCompare(mpcContent->GetScript()->GetVariables()->szCleanup, "all") == 0)));
		if (mpcContent->GetScript()->GetVariables()->szCleanup != NULL)
		{
			printf("Clean up: %s\n", szLabel.Text());
			fflush(stdout);
		}
	}
	szLabel.Kill();
	mpCleanUp->SetOKCaption("Remove");
	bOK = mpCleanUp->Show();

	uiRemoved = 0;
	if (bOK && !mpcContent->IsKeepingSettings())
	{
		mpcContent->ShowStatus("A scripted run doesn't save build configurations.");
	}
	else if (bOK)
	{
		mpcContent->GetCodeModel()->Reset();
		for (i = 0; i < aszFiles.NumElements(); i++)
		{
			if (maCleanUpBoxes.Get(i)->IsTicked() && RemoveVcxProjectConfiguration(aszFiles.GetText(i), aszNames.GetText(i)))
			{
				uiRemoved++;
			}
		}
		pcWorkspace = mpcContent->GetWorkspace();
		for (i = 0; (uiRemoved > 0) && (i < pcWorkspace->NumSolutions()); i++)
		{
			pcWorkspace->GetSolution(i)->Reopen();
		}
		mpcContent->GetSolutions()->WorkspaceChanged(true);
		szStatus.Init("Removed ");
		AppendIDECount(&szStatus, uiRemoved, " configuration from its project.", " configurations from their projects.");
		mpcContent->ShowStatus(szStatus.Text());
		szStatus.Kill();
	}
	maCleanUpBoxes.RemoveAll();
	mpCleanUp = NULL;
	aszNames.Kill();
	aszFiles.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A build still running is stopped (an HCP65 build is waited for): the
// solutions it builds are going.
//
//////////////////////////////////////////////////////////////////////////
void CIDEBuilding::StopBuild(void)
{
	mcBuild.Clear();
}


//////////////////////////////////////////////////////////////////////////
//
// What Next and Previous Occurrence need of a tool window (CIDEOccurrences):
// the Build tab, and whether it has a message with a place to go to.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CDockPane> CIDEBuilding::GetSteppablePane(void) const { return mpBuildTool; }
const char* CIDEBuilding::GetSteppableName(void) { return "Build"; }
Ptr<CIDEFindingFixes> CIDEBuilding::GetFixes(void) const { return mpFixes; }
bool CIDEBuilding::HasSteps(void) { return mpMessages.IsNotNull() && mpMessages->HasMessages(); }
bool CIDEBuilding::Step(bool bNext, bool bKeepKeys) { return mpMessages->Step(bNext, bKeepKeys); }
Ptr<CIDEMessageOutput> CIDEBuilding::GetMessages(void) const { return mpMessages; }
size CIDEBuilding::NumBuilds(void) const { return muiBuilds; }


