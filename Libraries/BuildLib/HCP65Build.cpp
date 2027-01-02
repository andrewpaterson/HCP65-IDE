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
#include <stdio.h>
#include <string.h>
#include "BaseLib/StringHelper.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/TextFile.h"
#include "BaseLib/Timer.h"
#include "BaseLib/NativeThread.h"
#include "ThreadLib/ProcessFork.h"
#include "VisualStudioLib/VcxItem.h"
#include "VisualStudioLib/VcxText.h"
#include "BuildWorkspace.h"
#include "BuildUpToDate.h"
#include "HCP65Build.h"


//The folder beside the program of what the next build of it takes from this one (CCPP65Builder::SetUnitsDirectory).
#define HCP65_BUILD_UNITS_EXTENSION	".objects"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CHCP65Build::Init(CVcxSolution* pcSolution, CBuildConfiguration* pcConfiguration, const char* szRoot)
{
	CBuild::Init(pcSolution, pcConfiguration, szRoot);
	mszLibc65.Init();
	maszLibc65Includes.Init();
	mcBuilder.Init();
	mcJobs.Init();
	mcThread.Init();
	mbCompiled = false;
	mbResult = false;
	mbCancel = false;
	muiReported = 0;
	mcDescription.Init();
	mszProfile.Init();
	mcProfile.Init();
}


//////////////////////////////////////////////////////////////////////////
//
// A compile still running is waited for.
//
//////////////////////////////////////////////////////////////////////////
void CHCP65Build::Kill(void)
{
	Wait();
	mcProfile.Kill();
	mszProfile.Kill();
	mcDescription.Kill();
	mcThread.Kill();
	mcJobs.Kill();
	mcBuilder.Kill();
	maszLibc65Includes.Kill();
	mszLibc65.Kill();
	CBuild::Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Libc65's directory: the system headers (<stdint.h>) and the runtime.
//
//////////////////////////////////////////////////////////////////////////
void CHCP65Build::SetLibc65Directory(const char* szDirectory)
{
	mszLibc65.Set(szDirectory);
}


//////////////////////////////////////////////////////////////////////////
//
// Libc65 from the solution: the
// project called Libc65 that the configuration's rows build gives the
// system headers' directory and the runtime, in place of the directory
// the build was handed.  A solution that lists the HCP65 configuration
// and builds no Libc65 in it has no runtime: an error.  A build with no
// rows to read keeps the directory it was handed: one described on the
// command line, a project built by itself, a solution whose HCP65
// configurations are made up from Visual Studio's.
//
//////////////////////////////////////////////////////////////////////////
bool CHCP65Build::FindLibc65(CArrayChars* paszLines)
{
	CArrayBuildProjects	asProjects;
	EBuildToolchain		eToolchain;
	CChars				szLine;
	size				i;
	bool				bFound;
	const char*			szPlatform;

	if (mcDescription.NumProjects() != 0)
	{
		return true;
	}
	bFound = false;
	asProjects.Init();
	GetProjects(&asProjects, false);
	for (i = 0; i < asProjects.NumElements(); i++)
	{
		if (StringCompare(asProjects.Get(i)->pcProject->GetName(), HCP65_BUILD_LIBC65) == 0)
		{
			//Its directory, and the include directories its sources are compiled with (BaseLib's, for its allocator).
			mszLibc65.Set(asProjects.Get(i)->pcProject->GetDirectory());
			maszLibc65Includes.ReInit();
			asProjects.Get(i)->pcProject->GetIncludeDirectories(asProjects.Get(i)->pcConfiguration, mpcSolution->GetDirectory(), &maszLibc65Includes);
			bFound = true;
		}
	}
	asProjects.Kill();

	szPlatform = FindVcxPlatform(mpcConfiguration->GetSolutionConfiguration());
	if (!bFound && szPlatform && CBuildConfiguration::FindToolchainOfPlatform(szPlatform, &eToolchain) && ((eToolchain == BT_W65C816) || (eToolchain == BT_65C64)))
	{
		szLine.Init(mpcSolution->GetName());
		szLine.Append(" builds no ")->Append(HCP65_BUILD_LIBC65)->Append(" in ")->Append(mpcConfiguration->GetSolutionConfiguration());
		szLine.Append(": the runtime and the system headers are its.  Add the project to the solution and build it in that configuration.");
		paszLines->Add(szLine.Text());
		szLine.Kill();
		return false;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Adds the projects to the builder and starts compiling them on the
// build's thread.
//
//////////////////////////////////////////////////////////////////////////
bool CHCP65Build::Start(CArrayChars* paszLines)
{
	CChars		szListings;
	CFileUtil	cFileUtil;
	uint32		uiLimit;
	size		i;
	bool		bSolution;

	meState = BS_Running;
	mbCompiled = false;
	mbCancel = false;
	if ((mcDescription.NumProjects() == 0) && !ReadStartupProject(paszLines))
	{
		Finish(BS_Failed, paszLines);
		return false;
	}
	mcBuilder.SetTarget(mpcConfiguration->GetTarget());
	mpcConfiguration->SetCompileOptions(mcBuilder.GetOptions());
	mcBuilder.SetCoprocessor(mpcConfiguration->HasCoprocessor());
	mcBuilder.SetMachineDefine(mpcConfiguration->GetMachineDefine());
	SetUnoptimised();
	mcBuilder.SetJobs(&mcJobs);
	mcBuilder.SetHeaderCache(true);
	mcBuilder.SetLineTable(true);
	mcBuilder.SetUnitReports(true);
	muiReported = 0;
	mcBuilder.SetLayoutsFile(mszLayoutsFile.Text());
	if (!FindLibc65(paszLines))
	{
		Finish(BS_Failed, paszLines);
		return false;
	}
	if (!mszLibc65.Empty())
	{
		mcBuilder.AddIncludeDirectory(mszLibc65.Text(), false, true);
	}
	for (i = 0; i < maszLibc65Includes.NumElements(); i++)
	{
		//A directory that isn't there has nothing to include, as Visual Studio has it.
		if (cFileUtil.IsDirectory(maszLibc65Includes.GetText(i)) && !mszLibc65.Equals(maszLibc65Includes.GetText(i)))
		{
			mcBuilder.AddIncludeDirectory(maszLibc65Includes.GetText(i), false, false);
		}
	}
	bSolution = mcDescription.NumProjects() == 0;
	if (bSolution)
	{
		Describe();
	}

	//Once Describe has found the startup project's profile.
	if (!ReadProfile(paszLines))
	{
		Finish(BS_Failed, paszLines);
		return false;
	}
	SetUnitsDirectory(bSolution);
	szListings.Init();
	GetListingDirectory(&szListings);
	mcBuilder.SetListingDirectory(szListings.Text());
	if (!mcBuilder.ReusesUnits())
	{
		cFileUtil.RemoveDir(szListings.Text());
	}
	cFileUtil.TouchDir(szListings.Text());
	szListings.Kill();
	mcBuilder.SetThreads(IsThreadsProgram());
	AddDescription(paszLines);
	if (mpcConfiguration->IsLinked())
	{
		//A program: the runtime after the projects, only what is used kept.
		mcBuilder.SetRemoveUnused(true);
		mcBuilder.SetNoFloats(mpcConfiguration->IsNoFloats());
		mcBuilder.SetMathTables(mpcConfiguration->IsMathTables());
		uiLimit = mpcConfiguration->GetProgramLimit();
		if (uiLimit != 0)
		{
			mcBuilder.SetLimit(uiLimit);
		}
		if (mpcConfiguration->HasImage())
		{
			mcBuilder.SetImage(mpcConfiguration->GetImage());
		}
		if (!mszLibc65.Empty())
		{
			mcBuilder.AddLibc65(mszLibc65.Text());
		}
		if (mpcConfiguration->HasModule())
		{
			//A driver: linked to be put anywhere, the kernal's names it uses left as imports.
			mcBuilder.GetLinker()->SetRelocatable(true);
			mcBuilder.GetLinker()->KeepSymbol(mpcConfiguration->GetModule()->GetEntry());
		}
		else if (mpcConfiguration->HasExecutable())
		{
			//Its loader calls the entry, which nothing in the program need call.
			mcBuilder.GetLinker()->KeepSymbol(mpcConfiguration->GetExecutable()->GetEntry());
		}
		else if (mpcConfiguration->HasCoprocessor())
		{
			//The coprocessor's reset starts it at the entry.
			mcBuilder.GetLinker()->KeepSymbol(mpcConfiguration->GetCoprocessor()->GetEntry());
		}
	}
	if (mcBuilder.NumUnitsToCompile() == 0)
	{
		paszLines->Add("Nothing to build.");
		Finish(BS_Succeeded, paszLines);
		return true;
	}

	SetProgress("Compiling.");
	if (!mcThread.Start(CompileThread, this))
	{
		paszLines->Add("Could not start the build's thread.");
		Finish(BS_Failed, paszLines);
		return false;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The configuration takes what the program's project says of the whole
// program and its linking (CBuildConfiguration::ReadProject): the
// application the solution builds into it, the startup project.  False,
// with a line saying what, if its HCP65Link is wrong.
//
//////////////////////////////////////////////////////////////////////////
bool CHCP65Build::ReadStartupProject(CArrayChars* paszLines)
{
	CArrayBuildProjects		asProjects;
	SBuildProject*			psProject;
	CChars					szError;
	size					i;
	bool					bResult;

	bResult = true;
	asProjects.Init();
	GetProjects(&asProjects, true);
	for (i = 0; bResult && (i < asProjects.NumElements()); i++)
	{
		psProject = asProjects.Get(i);
		if (!psProject->bLibrary && !psProject->bCommand)
		{
			szError.Init();
			bResult = mpcConfiguration->ReadProject(psProject->pcConfiguration, &szError);
			if (!bResult)
			{
				szError.Insert(0, ": ");
				szError.Insert(0, psProject->pcProject->GetName());
				paszLines->Add(szError.Text());
			}
			szError.Kill();
			break;
		}
	}
	asProjects.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The profile a plain command line's build is given (hcp65build's
// -profile), used as the startup project's is.
//
//////////////////////////////////////////////////////////////////////////
void CHCP65Build::SetProfileFile(const char* szFile)
{
	mszProfile.Set(szFile);
}


//////////////////////////////////////////////////////////////////////////
//
// The profile's file the build looks for, empty if none (known once Start
// has read the startup project).
//
//////////////////////////////////////////////////////////////////////////
const char* CHCP65Build::GetProfileFile(void) const
{
	return mszProfile.Text();
}


//////////////////////////////////////////////////////////////////////////
//
// The profile's file if the build is given it, NULL if not: a W65C816
// build that uses its profile (UseProfile, on unless so, and not
// -no-profile) whose file is there.
//
//////////////////////////////////////////////////////////////////////////
const char* CHCP65Build::GetUsedProfileFile(void) const
{
	CFileUtil	cFileUtil;

	if (mszProfile.Empty() || mbNoProfile || !mpcConfiguration->IsUseProfile() || (mpcConfiguration->GetToolchain() != BT_W65C816) || !cFileUtil.Exists(mszProfile.Text()))
	{
		return NULL;
	}
	return mszProfile.Text();
}


//////////////////////////////////////////////////////////////////////////
//
// The profile of a project built in a configuration: beside the project,
// <project>.<configuration>.profile, the configuration's name with its |
// a - ("HCP65ModPlay.Release-HCP65C816.profile").  The IDE's Profile
// command adds to it.
//
//////////////////////////////////////////////////////////////////////////
void CHCP65Build::GetProfileFile(CVcxProject* pcProject, CBuildConfiguration* pcConfiguration, CChars* pszDest)
{
	CFileUtil	cFileUtil;
	CChars		szName;

	szName.Init(pcProject->GetName());
	szName.Append('.');
	szName.Append(pcConfiguration->GetName());
	szName.Replace('|', '-');
	szName.Append(".profile");
	pszDest->Set(pcProject->GetDirectory());
	cFileUtil.AppendToPath(pszDest, szName.Text());
	szName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The build is given its profile if it uses it (GetUsedProfileFile), and
// says so ("Profile: <file's name>").  A profile that is there and can't
// be read fails the build.
//
//////////////////////////////////////////////////////////////////////////
bool CHCP65Build::ReadProfile(CArrayChars* paszLines)
{
	CFileUtil	cFileUtil;
	CChars		szLine;
	CChars		szName;
	CChars		szDirectory;

	if (!GetUsedProfileFile())
	{
		return true;
	}
	szLine.Init();
	if (!mcProfile.Read(mszProfile.Text()))
	{
		szLine.Append("Could not read the profile ");
		szLine.Append(mszProfile);
		szLine.Append('.');
		paszLines->Add(szLine.Text());
		szLine.Kill();
		return false;
	}
	mcBuilder.SetFrameProfile(&mcProfile);
	szName.Init();
	szDirectory.Init();
	cFileUtil.SplitPath(mszProfile.Text(), &szName, &szDirectory);
	szLine.Append("Profile: ");
	szLine.Append(szName);
	szDirectory.Kill();
	szName.Kill();
	paszLines->Add(szLine.Text());
	szLine.Kill();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A program's units' objects are kept in a folder beside it for its next
// build, which compiles only what changed (CCPP65Builder::
// SetUnitsDirectory); with bLibraries its libraries' are kept beside those
// too (SetLibraryDirectory).  The program is the same.  They are made with this
// compiler, which the time and size of the program running say, and the
// build's profile: another of either leaves them unused, as Rebuild All
// does.
//
//////////////////////////////////////////////////////////////////////////
void CHCP65Build::SetUnitsDirectory(bool bLibraries)
{
	CFileUtil	cFileUtil;
	CChars		szDirectory;
	CChars		szCompiler;
	CChars		szMadeWith;
	int64		iTime;
	size		i;

	szDirectory.Init();
	if (!GetProgramPath(&szDirectory))
	{
		szDirectory.Kill();
		return;
	}
	szDirectory.Append(HCP65_BUILD_UNITS_EXTENSION);

	//A program replaced since it was started isn't there under the name it has: nothing says which compiler this is.
	szCompiler.Init();
	iTime = GetThisExecutable(&szCompiler) ? GetBuildFileTime(szCompiler.Text()) : 0;
	if (iTime != 0)
	{
		szMadeWith.Init();
		szMadeWith.Append(iTime)->Append(' ')->Append((int64)cFileUtil.Size(szCompiler.Text()));
		if (GetUsedProfileFile())
		{
			szMadeWith.Append(' ')->Append(GetBuildFileTime(mszProfile.Text()))->Append(' ')->Append(mszProfile);
		}
		mcBuilder.SetUnitsDirectory(szDirectory.Text(), szMadeWith.Text(), !mbRebuild);
		szMadeWith.Kill();
		if (bLibraries && !GetUsedProfileFile())
		{
			for (i = 0; i < mcDescription.NumProjects(); i++)
			{
				if (mcDescription.GetProject(i)->mbLibrary)
				{
					SetLibraryDirectory(mcDescription.GetProject(i)->mszName.Text(), mcDescription.GetProject(i)->mszDirectory.Text(), szCompiler.Text());
				}
			}
			if (!mszLibc65.Empty())
			{
				SetLibraryDirectory(HCP65_BUILD_LIBC65, mszLibc65.Text(), szCompiler.Text());
			}
		}
	}
	szCompiler.Kill();
	szDirectory.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The units of the library project szLibrary, in the folder szProject, are
// kept in the project's own Output folder, for the builds of every program
// that has the library (CCPP65Builder::SetLibraryDirectory):
// Output/HCP65C816/Release/BaseLib.hcp65build.objects.  The folder has the
// name of the program compiling (szCompiler), as the IDE and hcp65build would
// each empty the other's.  A program built with a profile has units of its
// own, so its builds leave these alone.
//
//////////////////////////////////////////////////////////////////////////
void CHCP65Build::SetLibraryDirectory(const char* szLibrary, const char* szProject, const char* szCompiler)
{
	CFileUtil	cFileUtil;
	CChars		szDirectory;
	CChars		szName;

	szName.Init(FindPathFileName(szCompiler));
	cFileUtil.RemoveExtension(&szName);
	szName.Insert(0, '.');
	szName.Insert(0, szLibrary);
	szName.Append(HCP65_BUILD_UNITS_EXTENSION);
	szDirectory.Init();
	GetDirectory(szProject, mpcConfiguration, "Output", &szDirectory);
	cFileUtil.AppendToPath(&szDirectory, szName.Text());
	mcBuilder.SetLibraryDirectory(szLibrary, szDirectory.Text());
	szDirectory.Kill();
	szName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The solution's projects that the configuration builds, in order, as the
// build's description: each project's own directory and its include
// directories that are there (with their sub directories, which includes
// like "BaseLib/Chars.h" are in), its sources (its ClCompile items, as
// the project was read, that the configuration doesn't exclude), its
// defines and its own compile options (its HCP65Compile group's).  The
// startup project's profile is the build's (GetProfileFile).
//
//////////////////////////////////////////////////////////////////////////
void CHCP65Build::Describe(void)
{
	CArrayBuildProjects		asProjects;
	SBuildProject*			psProject;
	CHCP65BuildProject*		pcProject;
	CVcxItem*				pcItem;
	CArrayChars				aszIncludes;
	CFileUtil				cFileUtil;
	CChars					szPath;
	CChars					szSource;
	const char*				szDirectory;
	size					i;
	size					j;

	mcDescription.Clear();
	asProjects.Init();
	GetProjects(&asProjects, true);
	for (i = 0; i < asProjects.NumElements(); i++)
	{
		psProject = asProjects.Get(i);
		if (StringCompare(psProject->pcProject->GetName(), HCP65_BUILD_LIBC65) == 0)
		{
			//The runtime, which the builder adds after the projects (AddLibc65), only what is used kept.
			continue;
		}
		szDirectory = psProject->pcProject->GetDirectory();
		pcProject = mcDescription.AddProject(psProject->pcProject->GetName(), szDirectory, psProject->pcConfiguration->GetName(), psProject->bLibrary);
		for (j = 0; j < psProject->pcProject->NumItems(); j++)
		{
			pcItem = psProject->pcProject->GetItem(j);
			if (psProject->pcProject->IsCompiled(pcItem, psProject->pcConfiguration))
			{
				//Named as on disk, relative to the project's directory ("Maths.cpp", "../Shared/Extra.cpp").
				szPath.Init();
				psProject->pcProject->GetFullPath(pcItem, &szPath);
				szSource.Init();
				MakeRelativePath(szDirectory, szPath.Text(), &szSource);
				pcProject->maszSources.Add(szSource.Text());
				szSource.Kill();
				szPath.Kill();
			}
		}

		pcProject->mcIncludes.Add(psProject->pcProject->GetDirectory(), true);
		aszIncludes.Init();
		psProject->pcProject->GetIncludeDirectories(psProject->pcConfiguration, mpcSolution->GetDirectory(), &aszIncludes);
		for (j = 0; j < aszIncludes.NumElements(); j++)
		{
			//A directory that isn't there has nothing to include, as Visual Studio has it.
			if (cFileUtil.IsDirectory(aszIncludes.GetText(j)))
			{
				pcProject->mcIncludes.Add(aszIncludes.GetText(j), true);
			}
		}
		aszIncludes.Kill();

		psProject->pcProject->GetPreprocessorDefinitions(psProject->pcConfiguration, mpcSolution->GetDirectory(), &pcProject->maszDefines);
		CBuildConfiguration::ReadOwnOptions(psProject->pcConfiguration, &pcProject->maszOptions);
		if (!psProject->bLibrary && !psProject->bCommand && mszProfile.Empty())
		{
			//The program's: the startup project's (ReadStartupProject's).
			GetProfileFile(psProject->pcProject, mpcConfiguration, &mszProfile);
		}
	}
	asProjects.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The build's description added to the builder: its include directories,
// then each project's include directories, a line saying which project
// ("Tiny: Debug|Win32"), its sources as a library of the builder
// (CCPP65Builder::AddProjectSources), its defines and its own options.
//
//////////////////////////////////////////////////////////////////////////
void CHCP65Build::AddDescription(CArrayChars* paszLines)
{
	CHCP65BuildProject*	pcProject;
	CChars				szLine;
	size				i;
	size				j;

	for (i = 0; i < mcDescription.mcIncludes.NumIncludes(); i++)
	{
		mcBuilder.AddIncludeDirectory(mcDescription.mcIncludes.GetDirectory(i), mcDescription.mcIncludes.HasSubDirectories(i), false);
	}
	for (i = 0; i < mcDescription.NumProjects(); i++)
	{
		pcProject = mcDescription.GetProject(i);
		for (j = 0; j < pcProject->mcIncludes.NumIncludes(); j++)
		{
			mcBuilder.AddIncludeDirectory(pcProject->mcIncludes.GetDirectory(j), pcProject->mcIncludes.HasSubDirectories(j), false);
		}

		szLine.Init(pcProject->mszName);
		if (!pcProject->mszLabel.Empty())
		{
			szLine.Append(": ");
			szLine.Append(pcProject->mszLabel);
		}
		paszLines->Add(szLine.Text());
		szLine.Kill();
		mcBuilder.AddProjectSources(pcProject->mszName.Text(), pcProject->mszDirectory.Text(), &pcProject->maszSources, pcProject->mbLibrary);

		for (j = 0; j < pcProject->maszDefines.NumElements(); j++)
		{
			mcBuilder.AddDefine(pcProject->mszName.Text(), pcProject->maszDefines.GetText(j));
		}
		SetOwnOptions(pcProject);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A program with threads: one whose own project (not a library) defines
// CPP65_THREADS_NAME, with or without a value.  The builder then gives the
// define to every library it links, Libc65 too, where a project's other
// defines are its own.
//
//////////////////////////////////////////////////////////////////////////
bool CHCP65Build::IsThreadsProgram(void)
{
	CHCP65BuildProject*	pcProject;
	const char*			szDefine;
	size				uiName;
	size				i;
	size				j;

	uiName = strlen(CPP65_THREADS_NAME);
	for (i = 0; i < mcDescription.NumProjects(); i++)
	{
		pcProject = mcDescription.GetProject(i);
		if (!pcProject->mbLibrary)
		{
			for (j = 0; j < pcProject->maszDefines.NumElements(); j++)
			{
				szDefine = pcProject->maszDefines.GetText(j);
				if ((strncmp(szDefine, CPP65_THREADS_NAME, uiName) == 0) && ((szDefine[uiName] == '\0') || (szDefine[uiName] == '=')))
				{
					return true;
				}
			}
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// A project's own compile options given to the builder, if it has any:
// the configuration's with the project's in place of them.
//
//////////////////////////////////////////////////////////////////////////
void CHCP65Build::SetOwnOptions(CHCP65BuildProject* pcProject)
{
	CCPPCompileOptions	cOptions;
	bool				bUnoptimised;
	size				i;

	if (pcProject->maszOptions.NumElements() == 0)
	{
		return;
	}
	cOptions = *mcBuilder.GetOptions();
	bUnoptimised = false;
	for (i = 0; i < pcProject->maszOptions.NumElements(); i++)
	{
		CBuildConfiguration::SetOwnOption(pcProject->maszOptions.GetText(i), &cOptions, &bUnoptimised);
	}
	mcBuilder.SetLibraryOptions(pcProject->mszName.Text(), &cOptions);
	if (bUnoptimised)
	{
		mcBuilder.SetUnoptimised(pcProject->mszName.Text());
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The projects the configuration compiles without the optimiser.
//
//////////////////////////////////////////////////////////////////////////
void CHCP65Build::SetUnoptimised(void)
{
	CArrayChars	aszProjects;
	size		ui;

	aszProjects.Init();
	mpcConfiguration->GetUnoptimisedProjects(&aszProjects);
	for (ui = 0; ui < aszProjects.NumElements(); ui++)
	{
		mcBuilder.SetUnoptimised(aszProjects.GetText(ui));
	}
	aszProjects.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// What the build compiles: the solution's projects (Describe) unless it
// was given before Start.
//
//////////////////////////////////////////////////////////////////////////
CHCP65BuildDescription* CHCP65Build::GetDescription(void)
{
	return &mcDescription;
}


//////////////////////////////////////////////////////////////////////////
//
// The build's thread: compiles the units, and links them if there is a
// program to make.
//
//////////////////////////////////////////////////////////////////////////
void CHCP65Build::CompileThread(void* pvBuild)
{
	CHCP65Build*	pcBuild;
	int64			iStart;

	pcBuild = (CHCP65Build*)pvBuild;
	if (pcBuild->miDelay > 0)
	{
		iStart = GetDebugTickCount();
		while (!pcBuild->mcBuilder.IsCancelled() && (GetDebugTickCount() - iStart < pcBuild->miDelay))
		{
			ThreadSleep(10);
		}
	}
	if (pcBuild->mpcConfiguration->IsLinked())
	{
		pcBuild->mbResult = pcBuild->mcBuilder.Link();
	}
	else
	{
		pcBuild->mbResult = pcBuild->mcBuilder.Compile();
	}
	pcBuild->mbCompiled = true;
}


//////////////////////////////////////////////////////////////////////////
//
// Each unit that has compiled since the last poll is a line, its name and
// how many have compiled, followed by its warnings and errors.  Once they
// all have, adds the errors and warnings that aren't a unit's (the
// link's).  Returns true while the build is running.
//
//////////////////////////////////////////////////////////////////////////
bool CHCP65Build::Poll(CArrayChars* paszLines)
{
	CChars	szProgress;
	size	uiFinished;
	size	uiUnits;

	if (meState != BS_Running)
	{
		return false;
	}
	if (!mbCompiled)
	{
		AddUnitReports(paszLines);
		uiUnits = mcBuilder.NumUnitsToCompile();
		uiFinished = mcBuilder.NumUnitsFinished();
		SetSteps(uiFinished, uiUnits);
		if ((uiFinished >= uiUnits) && mpcConfiguration->IsLinked())
		{
			SetProgress("Linking.");
			return true;
		}
		szProgress.Init("Compiling ");
		szProgress.Append((uint32)((uiFinished < uiUnits) ? uiFinished : uiUnits));
		szProgress.Append(" of ");
		szProgress.Append((uint32)uiUnits);
		szProgress.Append(" units.");
		SetProgress(szProgress.Text());
		szProgress.Kill();
		return true;
	}

	Wait();
	AddUnitReports(paszLines);
	if (mbResult && (mcBuilder.NumReused() != 0))
	{
		szProgress.Init();
		szProgress.Append((uint32)mcBuilder.NumReused())->Append(" of ")->Append((uint32)mcBuilder.NumUnitsToCompile())->Append(" units were already compiled.");
		paszLines->Add(szProgress.Text());
		szProgress.Kill();
	}
	AddLines(mcBuilder.GetWarnings(), paszLines);
	AddLines(mcBuilder.GetErrors(), paszLines);
	if (mbResult && !mbCancel && mpcConfiguration->IsLinked())
	{
		mbResult = CheckMissing(paszLines) && WriteProgram(paszLines);
	}
	Finish(mbCancel ? BS_Cancelled : (mbResult ? BS_Succeeded : BS_Failed), paszLines);
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Each function the program calls and no unit defines, which the linker
// made a stub that stops the program, told in the Build tab: an error, so
// the build fails, unless the configuration wants stubs (StubMissing),
// naming the unit that uses it.  A module's are its imports, which the
// kernal's loader finds (CAsm65Module).  A coprocessor program has no
// kernal, so a unit calling it (Libc65's stdio) is one of these.
//
//////////////////////////////////////////////////////////////////////////
bool CHCP65Build::CheckMissing(CArrayChars* paszLines)
{
	CAsm65Linker*	pcLinker;
	CChars*			pszLine;
	size			ui;

	if (mpcConfiguration->GetProgram() == BP_Module)
	{
		return true;
	}
	pcLinker = mcBuilder.GetLinker();
	for (ui = 0; ui < pcLinker->NumMissing(); ui++)
	{
		pszLine = paszLines->Add(mpcConfiguration->IsStubMissing() ? "warning: " : "error: ");
		pszLine->Append(pcLinker->GetMissing(ui))->Append(" is used by ")->Append(pcLinker->GetMissingUser(ui))->Append(" but no unit defines it: the program stops if it gets there.");
	}
	return mpcConfiguration->IsStubMissing() || (pcLinker->NumMissing() == 0);
}


//////////////////////////////////////////////////////////////////////////
//
// The linked program made as the configuration's image, executable,
// module or coprocessor program, its errors appended to pszErrors.
//
//////////////////////////////////////////////////////////////////////////
bool CHCP65Build::MakeProgram(CChars* pszErrors)
{
	CAsm65Output*	pcOutput;

	pcOutput = mcBuilder.GetOutput();
	switch (mpcConfiguration->GetProgram())
	{
	case BP_Image:
		if (!mpcConfiguration->GetImage()->Make(pcOutput, pszErrors))
		{
			return false;
		}
		return !mpcConfiguration->GetImage()->HasSeldom() || mpcConfiguration->GetImage()->MakeSeldom(mcBuilder.GetLinker(), pszErrors);
	case BP_Executable:
		return mpcConfiguration->GetExecutable()->Make(pcOutput, mcBuilder.GetLinker(), pszErrors);
	case BP_Module:
		return mpcConfiguration->GetModule()->Make(pcOutput, mcBuilder.GetLinker(), pszErrors);
	case BP_Coprocessor:
		return mpcConfiguration->GetCoprocessor()->Make(pcOutput, mcBuilder.GetLinker(), pszErrors);
	default:
		return false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The program MakeProgram made to szPath; *puiSize is its size.
//
//////////////////////////////////////////////////////////////////////////
bool CHCP65Build::WriteProgramFile(const char* szPath, size* puiSize)
{
	switch (mpcConfiguration->GetProgram())
	{
	case BP_Image:
		*puiSize = mpcConfiguration->GetImage()->GetSize();
		return mpcConfiguration->GetImage()->Write(szPath);
	case BP_Executable:
		*puiSize = mpcConfiguration->GetExecutable()->GetSize();
		return mpcConfiguration->GetExecutable()->Write(szPath);
	case BP_Module:
		*puiSize = mpcConfiguration->GetModule()->GetSize();
		return mpcConfiguration->GetModule()->Write(szPath);
	case BP_Coprocessor:
		*puiSize = mpcConfiguration->GetCoprocessor()->GetSize();
		return mpcConfiguration->GetCoprocessor()->Write(szPath);
	default:
		*puiSize = 0;
		return false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The linked program as the configuration's image, executable, module or
// coprocessor program, in the Output folder.  Says where each linked segment went and where it
// was written, or why it couldn't be.  Beside it its line table: a
// module's addresses are from its start, which a debugger adds to where
// the kernal put it, and its map (<program>.map, at its link addresses).
//
//////////////////////////////////////////////////////////////////////////
bool CHCP65Build::WriteProgram(CArrayChars* paszLines)
{
	CAsm65Output*	pcOutput;
	SAsm65Segment*	psSegment;
	CChars			szErrors;
	CChars			szPath;
	CFileUtil		cFileUtil;
	CTextFile		cMap;
	CChars			szSeldom;
	CChars			szHex;
	char			szLine[128];
	size			uiSize;
	size			i;
	bool			bResult;

	pcOutput = mcBuilder.GetOutput();
	for (i = 0; i < pcOutput->NumSegments(); i++)
	{
		psSegment = pcOutput->GetSegment(i);
		paszLines->Add("Segment $")->AppendHex((uint32)psSegment->uiAddress, 6)->Append(", ")->Append((uint32)psSegment->cBytes.NumElements())->Append(" bytes.");
	}

	szErrors.Init();
	bResult = MakeProgram(&szErrors);
	AddLines(szErrors.Text(), paszLines);
	szErrors.Kill();
	if (!bResult)
	{
		return false;
	}

	szPath.Init();
	GetOutputDirectory(&szPath);
	cFileUtil.TouchDir(szPath.Text());
	GetProgramPath(&szPath);
	bResult = WriteProgramFile(szPath.Text(), &uiSize);
	snprintf(szLine, sizeof(szLine), bResult ? "Wrote %u bytes to " : "Could not write %u bytes to ", (unsigned int)uiSize);
	szErrors.Init(szLine);
	szErrors.Append(szPath);
	szErrors.Append(".");
	paszLines->Add(szErrors.Text());
	szErrors.Kill();

	//Beside it, what a debugger needs: which source line each address is for, its functions' frames and variables, its
	//globals and their types.
	if (bResult)
	{
		if (mpcConfiguration->HasModule())
		{
			mcBuilder.GetDebugInfo()->Move(-(int64)mpcConfiguration->GetModule()->GetBase());
		}
		GetProgramPath(&szPath);
		szPath.Append(ASM_DEBUG_INFO_EXTENSION);
		bResult = mcBuilder.GetDebugInfo()->WriteFile(szPath.Text());
		szErrors.Init(bResult ? "Wrote its debug info to " : "Could not write its debug info to ");
		szErrors.Append(szPath);
		szErrors.Append(".");
		paszLines->Add(szErrors.Text());
		szErrors.Kill();
	}

	//An image's hex file was written beside it (CAsm65Image::Write).
	if (bResult && mpcConfiguration->HasImage() && mpcConfiguration->GetImage()->HasHex())
	{
		GetProgramPath(&szPath);
		mpcConfiguration->GetImage()->HexPath(szPath.Text(), &szHex);
		szErrors.Init("Wrote it as Intel hex to ");
		szErrors.Append(szHex);
		szErrors.Append(".");
		paszLines->Add(szErrors.Text());
		szErrors.Kill();
		szHex.Kill();
	}

	//An image's seldom code was written beside it (CAsm65Image::Write), and its debug info goes beside that, its
	//addresses from the module's start, which a debugger adds to where the kernal put it.
	if (bResult && mpcConfiguration->HasImage() && mpcConfiguration->GetImage()->HasSeldom())
	{
		GetProgramPath(&szPath);
		szSeldom.Init(szPath);
		szPath.Kill();
		mpcConfiguration->GetImage()->SeldomPath(szSeldom.Text(), &szPath);
		szSeldom.Kill();
		snprintf(szLine, sizeof(szLine), "Wrote its seldom code, %u bytes, to ", (unsigned int)mpcConfiguration->GetImage()->GetSeldom()->GetSize());
		szErrors.Init(szLine);
		szErrors.Append(szPath);
		szErrors.Append(".");
		paszLines->Add(szErrors.Text());
		szErrors.Kill();
		szPath.Append(ASM_DEBUG_INFO_EXTENSION);
		bResult = mcBuilder.GetLinker()->GetSeldomDebugInfo()->WriteFile(szPath.Text());
		szErrors.Init(bResult ? "Wrote its seldom code's debug info to " : "Could not write its seldom code's debug info to ");
		szErrors.Append(szPath);
		szErrors.Append(".");
		paszLines->Add(szErrors.Text());
		szErrors.Kill();
	}

	//And the linker's map, where each function's code is: what the IDE's Profile command counts the program by.
	if (bResult)
	{
		GetProgramPath(&szPath);
		szPath.Append(HCP65_BUILD_MAP_EXTENSION);
		cMap.Init(mcBuilder.GetMap());
		bResult = cMap.Write(szPath.Text());
		cMap.Kill();
		if (!bResult)
		{
			szErrors.Init("Could not write its map to ");
			szErrors.Append(szPath);
			szErrors.Append(".");
			paszLines->Add(szErrors.Text());
			szErrors.Kill();
		}
	}
	szPath.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The compiler starts no more units: those compiling finish, nothing is
// linked or written, and Poll says the build was cancelled once they have
// (CCPP65Builder::Cancel).
//
//////////////////////////////////////////////////////////////////////////
void CHCP65Build::Cancel(void)
{
	if (meState == BS_Running)
	{
		mbCancel = true;
		mcBuilder.Cancel();
		SetProgress("Cancelling: the units compiling finish first.");
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Waits for the build's thread, if it was started.
//
//////////////////////////////////////////////////////////////////////////
void CHCP65Build::Wait(void)
{
	if (mcThread.IsStarted())
	{
		mcThread.Join();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The units that have compiled since the last time: each a line, its name
// and how many of the units have compiled ("Main.cpp (12/40)"), or that
// it was compiled again (a W65C816 unit that calls a function exported
// after it compiled), then its warnings and errors.
//
//////////////////////////////////////////////////////////////////////////
void CHCP65Build::AddUnitReports(CArrayChars* paszLines)
{
	CArrayCPP65UnitReports	asReports;
	SCPP65UnitReport*		psReport;
	CChars					szLine;
	size					i;

	asReports.Init();
	mcBuilder.TakeUnitReports(&asReports);
	for (i = 0; i < asReports.NumElements(); i++)
	{
		psReport = asReports.Get(i);
		if (!psReport->bCompiled && psReport->szWarnings.Empty() && psReport->szErrors.Empty())
		{
			//As the last build left it, which is told in all at the end.
			muiReported += psReport->bAgain ? 0 : 1;
			continue;
		}
		szLine.Init(psReport->szName);
		if (psReport->bAgain)
		{
			szLine.Append(" (compiled again)");
		}
		else
		{
			muiReported++;
			szLine.Append(" (");
			szLine.Append((uint32)muiReported);
			szLine.Append('/');
			szLine.Append((uint32)mcBuilder.NumUnitsToCompile());
			szLine.Append(')');
		}
		paszLines->Add(szLine.Text());
		szLine.Kill();
		AddLines(psReport->szWarnings.Text(), paszLines);
		AddLines(psReport->szErrors.Text(), paszLines);
	}
	CCPP65Builder::KillUnitReports(&asReports);
}


//////////////////////////////////////////////////////////////////////////
//
// szText a line at a time.
//
//////////////////////////////////////////////////////////////////////////
void CHCP65Build::AddLines(const char* szText, CArrayChars* paszLines)
{
	const char*	szLine;
	const char*	szEnd;

	for (szLine = szText; *szLine != '\0'; szLine = (*szEnd == '\n') ? szEnd + 1 : szEnd)
	{
		szEnd = strchr(szLine, '\n');
		if (!szEnd)
		{
			szEnd = szLine + strlen(szLine);
		}
		paszLines->Add(szLine, 0, (size)(szEnd - szLine));
	}
}

