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
#include <string.h>
#include "BaseLib/FileUtil.h"
#include "BaseLib/StringHelper.h"
#include "VisualStudioLib/VcxSolutionProject.h"
#include "VisualStudioLib/VcxText.h"
#include "Build.h"


//////////////////////////////////////////////////////////////////////////
//
// szRoot is where Output\ and Listing\ go, NULL for beside the solution.
// pcSolution and pcConfiguration must last as long as the build.  A build
// of no solution (an HCP65 build given what to compile) must have a root.
//
//////////////////////////////////////////////////////////////////////////
void CBuild::Init(CVcxSolution* pcSolution, CBuildConfiguration* pcConfiguration, const char* szRoot)
{
	mpcSolution = pcSolution;
	mpcConfiguration = pcConfiguration;
	mszRoot.Init(szRoot ? szRoot : pcSolution->GetDirectory());
	mszOutputDirectory.Init();
	mszListingDirectory.Init();
	mszLayoutsFile.Init();
	mszStartupProject.Init();
	mbRebuild = false;
	mbNoProfile = false;
	miDelay = 0;
	meState = BS_NotStarted;
	mszProgress.Init();
	muiDone = 0;
	muiSteps = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBuild::Kill(void)
{
	mszProgress.Kill();
	mszStartupProject.Kill();
	mszLayoutsFile.Kill();
	mszListingDirectory.Kill();
	mszOutputDirectory.Kill();
	mszRoot.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Root\Output\<toolchain>\<configuration>: Output\HCP65C816\Debug for
// Debug|HCP65C816.  A configuration without a | is Root\Output\<name>.
//
//////////////////////////////////////////////////////////////////////////
void CBuild::GetDirectory(const char* szKind, CChars* pszDest)
{
	GetDirectory(mszRoot.Text(), mpcConfiguration, szKind, pszDest);
}


//////////////////////////////////////////////////////////////////////////
//
// The szKind folder (Output, Listing) of pcConfiguration's builds of the
// solution in szRoot.
//
//////////////////////////////////////////////////////////////////////////
void CBuild::GetDirectory(const char* szRoot, CBuildConfiguration* pcConfiguration, const char* szKind, CChars* pszDest)
{
	CFileUtil	cFileUtil;
	CChars		szConfiguration;
	const char*	szName;
	const char*	szPlatform;

	pszDest->Set(szRoot);
	cFileUtil.AppendToPath(pszDest, szKind);
	szName = pcConfiguration->GetName();
	szPlatform = FindVcxPlatform(szName);
	if (szPlatform)
	{
		cFileUtil.AppendToPath(pszDest, szPlatform);
		szConfiguration.Init();
		AppendVcxConfiguration(szName, &szConfiguration);
		cFileUtil.AppendToPath(pszDest, szConfiguration.Text());
		szConfiguration.Kill();
	}
	else
	{
		cFileUtil.AppendToPath(pszDest, szName);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The projects the configuration's solution configuration builds, in the
// solution's order, with the configuration it builds each in.  A project
// that isn't loaded, or hasn't that configuration, isn't built.  With
// bOneApplication, for a build that links them all into one program, nor
// is an application that isn't the startup project, if there is one (a
// project built by its own command isn't an application: it is built).
//
//////////////////////////////////////////////////////////////////////////
void CBuild::GetProjects(CArrayBuildProjects* pasDest, bool bOneApplication)
{
	size								i;
	CVcxSolutionProject*				pcSolutionProject;
	CVcxSolutionProjectConfiguration*	pcSolutionConfiguration;
	CVcxProject*						pcProject;
	CVcxConfiguration*					pcConfiguration;
	SBuildProject*						psProject;
	char*								szType;
	bool								bLibrary;
	bool								bCommand;
	char*								szCommand;

	pasDest->ReInit();
	for (i = 0; mpcSolution && (i < mpcSolution->NumProjects()); i++)
	{
		pcSolutionProject = mpcSolution->GetProject(i);
		if (!pcSolutionProject->IsVcxProject() || !pcSolutionProject->IsLoaded())
		{
			continue;
		}
		pcProject = pcSolutionProject->GetProject();
		pcSolutionConfiguration = pcSolutionProject->FindConfiguration(mpcConfiguration->GetSolutionConfiguration());
		if (pcSolutionConfiguration)
		{
			if (!pcSolutionConfiguration->IsBuild())
			{
				continue;
			}
			pcConfiguration = mpcConfiguration->FindProjectConfiguration(pcProject, pcSolutionConfiguration->GetProjectConfiguration());
		}
		else
		{
			pcConfiguration = mpcConfiguration->FindProjectConfiguration(pcProject, mpcConfiguration->GetSolutionConfiguration());
		}
		if (!pcConfiguration)
		{
			continue;
		}

		szType = pcConfiguration->GetProperty("ConfigurationType");
		bLibrary = szType && (StringInsensitiveCompare(szType, "StaticLibrary") == 0);
		szCommand = pcConfiguration->GetProperty("NMakeBuildCommandLine");
		bCommand = szType && (StringInsensitiveCompare(szType, "Makefile") == 0) && szCommand && (szCommand[0] != '\0');
		if (bOneApplication && !bLibrary && !bCommand && !mszStartupProject.Empty() && !mszStartupProject.EqualsIgnoreCase(pcProject->GetName()))
		{
			continue;
		}
		psProject = pasDest->Add();
		psProject->pcProject = pcProject;
		psProject->pcConfiguration = pcConfiguration;
		psProject->bLibrary = bLibrary;
		psProject->bCommand = bCommand;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The solution's startup project, by name: with it GetProjects can leave
// out the other applications.  NULL or "" for none.
//
//////////////////////////////////////////////////////////////////////////
void CBuild::SetStartupProject(const char* szName)
{
	mszStartupProject.Set(szName ? szName : "");
}


const char* CBuild::GetStartupProject(void) const { return mszStartupProject.Text(); }


//////////////////////////////////////////////////////////////////////////
//
// Rebuild All: everything is built again.  Otherwise a build that can
// tell (GCC's: BuildUpToDate.h) leaves what is up to date, and an HCP65
// build uses what earlier ones compiled (CHCP65Build::SetUnitsDirectory).
//
//////////////////////////////////////////////////////////////////////////
void CBuild::SetRebuild(bool bRebuild) { mbRebuild = bRebuild; }


//////////////////////////////////////////////////////////////////////////
//
// An HCP65 build isn't given its profile though its configuration uses one
// (hcp65build's -no-profile).
//
//////////////////////////////////////////////////////////////////////////
void CBuild::SetNoProfile(bool bNoProfile) { mbNoProfile = bNoProfile; }
void CBuild::SetDelay(int iMilliseconds) { miDelay = iMilliseconds; }  //An HCP65 build waits so long before it compiles, unless cancelled: for checking Cancel.


//////////////////////////////////////////////////////////////////////////
//
// The build has finished: its last line says how.
//
//////////////////////////////////////////////////////////////////////////
void CBuild::Finish(EBuildState eState, CArrayChars* paszLines)
{
	CChars	szLine;

	meState = eState;
	szLine.Init(mpcConfiguration->GetName());
	if (eState == BS_Succeeded)
	{
		szLine.Append(" build succeeded.");
	}
	else if (eState == BS_Cancelled)
	{
		szLine.Append(" build cancelled.");
	}
	else
	{
		szLine.Append(" build failed.");
	}
	paszLines->Add(szLine.Text());
	mszProgress.Set(szLine);
	szLine.Kill();
}


EBuildState CBuild::GetState(void) const { return meState; }
bool CBuild::IsRunning(void) { return meState == BS_Running; }
const char* CBuild::GetProgress(void) const { return mszProgress.Text(); }  //How the build is going, a line.
void CBuild::SetProgress(const char* szProgress) { mszProgress.Set(szProgress); }
void CBuild::SetSteps(size uiDone, size uiSteps) { muiDone = uiDone; muiSteps = uiSteps; }


//////////////////////////////////////////////////////////////////////////
//
// How much of the build is done, 0 to 1, by its steps (SetSteps): 0 until
// it has said how many it has.
//
//////////////////////////////////////////////////////////////////////////
float CBuild::GetFraction(void) const
{
	if (muiSteps == 0)
	{
		return 0.0f;
	}
	if (muiDone >= muiSteps)
	{
		return 1.0f;
	}
	return (float)((double)muiDone / (double)muiSteps);
}
//////////////////////////////////////////////////////////////////////////
//
// Where the build writes its program (and line table) and its listings,
// in place of Root\Output\... and Root\Listing\...; empty for those.  And
// the file an HCP65 build writes its classes' layouts to, if any.
//
//////////////////////////////////////////////////////////////////////////
void CBuild::SetOutputDirectory(const char* szDirectory) { mszOutputDirectory.Set(szDirectory ? szDirectory : ""); }
void CBuild::SetListingDirectory(const char* szDirectory) { mszListingDirectory.Set(szDirectory ? szDirectory : ""); }
void CBuild::SetLayoutsFile(const char* szFile) { mszLayoutsFile.Set(szFile ? szFile : ""); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBuild::GetOutputDirectory(CChars* pszDest)
{
	if (mszOutputDirectory.Empty())
	{
		GetDirectory("Output", pszDest);
	}
	else
	{
		pszDest->Set(mszOutputDirectory);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Where this build writes its image, executable, module or coprocessor
// program: in its output directory.  False if it doesn't link.
//
//////////////////////////////////////////////////////////////////////////
bool CBuild::GetProgramPath(CChars* pszDest)
{
	CFileUtil	cFileUtil;

	if (!mpcConfiguration->IsLinked())
	{
		return false;
	}
	GetOutputDirectory(pszDest);
	cFileUtil.AppendToPath(pszDest, mpcConfiguration->GetProgramFile());
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Where a build of the solution in szRoot writes pcConfiguration's image,
// executable or module.  False if it doesn't link.
//
//////////////////////////////////////////////////////////////////////////
bool CBuild::GetProgramPath(const char* szRoot, CBuildConfiguration* pcConfiguration, CChars* pszDest)
{
	CFileUtil	cFileUtil;

	if (!pcConfiguration->IsLinked())
	{
		return false;
	}
	GetDirectory(szRoot, pcConfiguration, "Output", pszDest);
	cFileUtil.AppendToPath(pszDest, pcConfiguration->GetProgramFile());
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBuild::GetListingDirectory(CChars* pszDest)
{
	if (mszListingDirectory.Empty())
	{
		GetDirectory("Listing", pszDest);
	}
	else
	{
		pszDest->Set(mszListingDirectory);
	}
}

