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
#ifndef __IDE_BUILDING_H__
#define __IDE_BUILDING_H__
#include "StandardLib/Object.h"
#include "IDEFeature.h"
#include "StandardLib/Pointer.h"
#include "BaseLib/ArrayChars.h"
#include "WindowLib/Window.h"
#include "WindowLib/MenuContainer.h"
#include "WindowLib/MessageDialog.h"
#include "IDEBuildConfigurationsDialog.h"
#include "WindowLib/DockManager.h"
#include "WindowLib/CommandSet.h"
#include "CppCompilerLib/CPP65ListingIndex.h"
#include "IDEBuildPane.h"
#include "IDEMessageOutput.h"
#include "BaseLib/MapStringInt.h"
#include "BuildLib/WorkspaceBuild.h"
#include "InspectionLib/Analysis.h"
#include "IDESteppable.h"


class CIDEContent;


//The Analyse command's run in the IDE: a file open in a tab is read from its text (a //noinspection comment typed
//there counts before it is saved).
class CIDEAnalysis : public CAnalysis
{
protected:
	CIDEContent*	mpcContent;

public:
	void	Init(CIDEContent* pcContent, CCPPIndex* pcIndex, const char* szRoot);

protected:
	bool	ReadText(const char* szFileName, CChars* pszDest) override;
};


//Build (Control+F9, or Build, Build): the solutions a build configuration builds, in order, one build
//step after another while the IDE goes on (CWorkspaceBuild, polled on the window's tick, as hcp65build waits on it),
//the Build tab's output and progress, and the HCP65 listings the last build wrote, shown in the editors' gutters.  The Build tab's messages are gone to as IntelliJ IDEA's Build window's are
//(CIDEMessageOutput).  Analyse Solution (Build.Analyse) writes its findings to the Build tab as a build writes its
//messages (Docs/ide/design/analysis.md).
class CIDEBuilding : public CIDEFeature, public CIDESteppable, public CWorkspaceBuildListener
{
friend class CIDEScript;
CONSTRUCTABLE(CIDEBuilding);
DESTRUCTABLE(CIDEBuilding);
protected:
	CWorkspaceBuild				mcBuild;			//The build running, or the last.
	CCPP65ListingIndex			mcListings;			//The last HCP65 build's listings, given to the open files.
	Ptr<CDockPane>				mpBuildTool;
	Ptr<CIDEBuildConfigurationsDialog>	mpDialog;  //While it's shown.
	Ptr<CDialog>				mpCleanUp;			//Clean Up's, while it's shown...
	Ptr<CMessageDialog>			mpStopDialog;		//Build's "stop debugging?", while it's shown,
	bool						mbStopRebuild;		//and whether it is a Rebuild All's.
	CArray<CCheckBox>			maCleanUpBoxes;		//...and its box for each configuration offered.
	Ptr<CIDEBuildPane>			mpBuildPane;
	Ptr<CIDEMessageOutput>		mpMessages;  //The Build tab's messages.
	CChars						mszLibc65;			//The HCP65 compiler's system headers.
	size						muiListingToShow;	//The line to show the code of after the next build, MAX_SIZE for none.
	size						muiBuilds;			//How many builds have started (the Problems pane's Project tab follows it).
	bool						mbAnalysePending;	//Analyse Solution waits for the index to be up to date.
	CMapStringInt				mcLastAnalysis;		//The last analysis's count of each check, for the next one's summary,
	bool						mbAnalysed;			//if there has been one.
public:
	void	Init(CIDEContent* pcContent);
	void	Class(void) override;
	void	Free(void) override;

	void				CreatePane(SDockPlace* psPlace);
	void				AddCommands(Ptr<CCommandSet> pCommands);
	Ptr<CMenuContainer>	CreateBuildMenu(void);
	Ptr<CDockPane>		GetBuildTool(void) const;
	Ptr<CIDEBuildPane>	GetBuildPane(void) const;
	void				SetLibc65Directory(const char* szDirectory);
	const char*			GetLibc65Directory(void);
	bool				Build(void);
	bool				RebuildAll(void);
	bool				Analyse(void);
	void				PollAnalysis(Ptr<CWindow> pWindow);
	bool				IsAnalysing(void);
	void				AskToStopDebugging(void);
	void				StopBuild(void);
	bool				IsBuilding(void);
	void				ShowListingAfterBuild(size uiLine);
	CCPP65ListingIndex*	GetListings(void);
	void				SetListings(bool bListings);
	void				PollBuild(Ptr<CWindow> pWindow);
	bool				CanEditConfigurations(void);

	Ptr<CDockPane>		GetSteppablePane(void) const override;
	const char*			GetSteppableName(void) override;
	bool				HasSteps(void) override;
	bool				Step(bool bNext, bool bKeepKeys) override;
	Ptr<CIDEMessageOutput>	GetMessages(void) const;
	size				NumBuilds(void) const;
	bool				SolutionBuilt(size uiSolution, CBuildConfiguration* pcConfiguration, CArrayChars* paszLines) override;

protected:
	void				ShowEditDialog(void);
	void				SaveEdits(CIDEBuildConfigurationsDialog* pcDialog, CBuildWorkspaceSolution* pcSolution);
	void				FindUnbuiltConfigurations(CArrayChars* paszFiles, CArrayChars* paszNames);
	void				ShowCleanUpDialog(void);
	void				ShowNothingToBuild(void);
	bool				StartBuild(bool bRebuild);
	void				ShowBuildProgress(void);
	void				FinishBuild(void);
	void				ReadListings(CArrayChars* paszLines);
	void				ShowBuildTab(void);
	bool				IsIndexBusy(void);
	void				RunAnalysis(void);
	void				FindAnalysisRoot(CChars* pszDest);
	void				ClearBuildTab(void);
};


#endif // __IDE_BUILDING_H__

