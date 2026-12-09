/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela BuildLib

Codaphela BuildLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela BuildLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela BuildLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "WorkspaceBuild.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CWorkspaceBuild::Init(void)
{
	mcBuild.Init();
	maiOrder.Init();
	muiStep = 0;
	mpcWorkspace = NULL;
	mszConfiguration.Init();
	mszLibc65.Init();
	mszLayouts.Init();
	mpcListener = NULL;
	mbStopped = false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CWorkspaceBuild::Kill(void)
{
	mszLayouts.Kill();
	mszLibc65.Kill();
	mszConfiguration.Kill();
	maiOrder.Kill();
	mcBuild.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The builds started after this build everything, up to date or not.
//
//////////////////////////////////////////////////////////////////////////
void CWorkspaceBuild::SetRebuild(bool bRebuild)
{
	mcBuild.SetRebuild(bRebuild);
}


//////////////////////////////////////////////////////////////////////////
//
// The builds started after this aren't given their profiles.
//
//////////////////////////////////////////////////////////////////////////
void CWorkspaceBuild::SetNoProfile(bool bNoProfile)
{
	mcBuild.SetNoProfile(bNoProfile);
}


//////////////////////////////////////////////////////////////////////////
//
// The HCP65 builds started after this wait so long before they compile,
// unless cancelled (CSolutionBuild::SetDelay).
//
//////////////////////////////////////////////////////////////////////////
void CWorkspaceBuild::SetDelay(int iMilliseconds)
{
	mcBuild.SetDelay(iMilliseconds);
}


//////////////////////////////////////////////////////////////////////////
//
// Starts building pcWorkspace's solutions that have szConfiguration, in
// its build order; szLayoutsFile (NULL for none) is where an HCP65
// build writes its structs' layouts.  pcListener (NULL for none) is told
// as each has built.  What the builds say goes in paszLines.  False if no
// solution has the configuration (nothing is built: NumSteps is 0) or the
// first build couldn't start; poll it while IsRunning.
//
//////////////////////////////////////////////////////////////////////////
bool CWorkspaceBuild::Start(CBuildWorkspace* pcWorkspace, const char* szConfiguration, const char* szLibc65Directory, const char* szLayoutsFile, CWorkspaceBuildListener* pcListener, CArrayChars* paszLines)
{
	bool	bResult;

	mpcWorkspace = pcWorkspace;
	mszConfiguration.Set(szConfiguration);
	mszLibc65.Set(szLibc65Directory);
	mszLayouts.Set(szLayoutsFile ? szLayoutsFile : "");
	mpcListener = pcListener;
	mbStopped = false;
	muiStep = 0;
	maiOrder.ReInit();
	mpcWorkspace->GetBuildOrder(szConfiguration, &maiOrder);
	if (maiOrder.NumElements() == 0)
	{
		return false;
	}
	bResult = StartStep(paszLines);
	if (bResult)
	{
		FinishSteps(paszLines);
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The running solution build's new output in paszLines; when it has
// finished, the next is started.  Whether the build is still running.
//
//////////////////////////////////////////////////////////////////////////
bool CWorkspaceBuild::Poll(CArrayChars* paszLines)
{
	if (!mcBuild.IsRunning())
	{
		return false;
	}
	if (!mcBuild.Poll(paszLines))
	{
		FinishSteps(paszLines);
	}
	return mcBuild.IsRunning();
}


//////////////////////////////////////////////////////////////////////////
//
// The build of the solution the build is up to (muiStep), with a line
// saying which when more than one is built.
//
//////////////////////////////////////////////////////////////////////////
bool CWorkspaceBuild::StartStep(CArrayChars* paszLines)
{
	size						uiSolution;
	CBuildWorkspaceSolution*	pcSolution;
	CChars						szLine;

	uiSolution = (size)maiOrder.GetValue(muiStep);
	pcSolution = mpcWorkspace->GetSolution(uiSolution);
	if (maiOrder.NumElements() > 1)
	{
		szLine.Init("------ ");
		szLine.Append(pcSolution->mcSolution.GetName());
		szLine.Append(": ");
		szLine.Append(mszConfiguration);
		szLine.Append(" ------");
		paszLines->Add(szLine.Text());
		szLine.Kill();
	}
	return mcBuild.Start(&pcSolution->mcSolution, mpcWorkspace->FindConfiguration(uiSolution, mszConfiguration.Text()), NULL, mszLibc65.Text(), paszLines, pcSolution->GetStartupProjectName(), mszLayouts.Empty() ? NULL : mszLayouts.Text());
}


//////////////////////////////////////////////////////////////////////////
//
// While the solution builds finish and succeed: the listener is told of
// each, and the next is started.  One that fails, or that the listener
// stops, builds no more.
//
//////////////////////////////////////////////////////////////////////////
void CWorkspaceBuild::FinishSteps(CArrayChars* paszLines)
{
	size	uiSolution;

	while (!mcBuild.IsRunning() && (mcBuild.GetState() == BS_Succeeded) && (muiStep < maiOrder.NumElements()))
	{
		uiSolution = (size)maiOrder.GetValue(muiStep);
		if ((mpcListener != NULL) && !mpcListener->SolutionBuilt(uiSolution, mpcWorkspace->FindConfiguration(uiSolution, mszConfiguration.Text()), paszLines))
		{
			mbStopped = true;
			break;
		}
		muiStep++;
		if ((muiStep < maiOrder.NumElements()) && !StartStep(paszLines))
		{
			break;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a solution's build is running: the workspace's build is until
// the last has finished, or one has failed.
//
//////////////////////////////////////////////////////////////////////////
bool CWorkspaceBuild::IsRunning(void)
{
	return mcBuild.IsRunning();
}


//////////////////////////////////////////////////////////////////////////
//
// The last solution build's state, or failed if the listener stopped it.
//
//////////////////////////////////////////////////////////////////////////
EBuildState CWorkspaceBuild::GetState(void) const
{
	return mbStopped ? BS_Failed : mcBuild.GetState();
}


//////////////////////////////////////////////////////////////////////////
//
// How far it has got over the solutions it builds, each an equal part.
//
//////////////////////////////////////////////////////////////////////////
float CWorkspaceBuild::GetFraction(void) const
{
	if (maiOrder.NumElements() == 0)
	{
		return 0.0f;
	}
	return ((float)muiStep + mcBuild.GetFraction()) / (float)maiOrder.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
// The solutions it builds (or built last).
//
//////////////////////////////////////////////////////////////////////////
size CWorkspaceBuild::NumSteps(void) const
{
	return maiOrder.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
// The solution build running, or the last.
//
//////////////////////////////////////////////////////////////////////////
CSolutionBuild* CWorkspaceBuild::GetSolutionBuild(void)
{
	return &mcBuild;
}


//////////////////////////////////////////////////////////////////////////
//
// The solution building stops as soon as it can (CBuild::Cancel), and no
// more are built: Poll says so once it has (the last line its
// configuration's "build cancelled.").
//
//////////////////////////////////////////////////////////////////////////
void CWorkspaceBuild::Cancel(void)
{
	mcBuild.Cancel();
}


//////////////////////////////////////////////////////////////////////////
//
// A build still running is stopped (an HCP65 build is waited for) and
// forgotten: the solutions it builds are going.
//
//////////////////////////////////////////////////////////////////////////
void CWorkspaceBuild::Clear(void)
{
	mcBuild.Kill();
	mcBuild.Init();
	maiOrder.ReInit();
	muiStep = 0;
	mpcWorkspace = NULL;
	mpcListener = NULL;
	mbStopped = false;
}

