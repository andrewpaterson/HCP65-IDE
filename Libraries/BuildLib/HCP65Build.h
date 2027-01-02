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
#ifndef __H_C_P_65_BUILD_H__
#define __H_C_P_65_BUILD_H__
#include "BaseLib/NativeThread.h"
#include "ThreadLib/WorkerThreadJobs.h"
#include "CppCompiler65Lib/CPP65Builder.h"
#include "Build.h"
#include "HCP65BuildDescription.h"
#include "BaseLib/ThreadRole.h"


THREAD_NAME(Build);			//An HCP65 build's thread, CHCP65Build::mcThread.
THREAD_NAME(BuildUnits);	//The threads it compiles the units on, CHCP65Build::mcJobs.


#define HCP65_BUILD_MAP_EXTENSION	".map"		//The linker's map, beside the program (the IDE profiles by it).


//Compiles the solution's projects for the W65C816 or the 65C64 with the HCP65 compiler (CCPP65Builder), on a thread of
//its own with the units compiled on the jobs' threads, each unit's listing written with its source lines (.line) in
//Listing\<toolchain>\<configuration>.  <stdint.h> and the other system headers are Libc65's.  A configuration with an
//image or an executable (CBuildConfiguration::IsLinked) is linked with Libc65's runtime, unused code removed, and the image written to
//Output\<toolchain>\<configuration>; one without is only compiled.  A build can't be stopped part way; cancelling it
//says so once the compile (or link) it was in has finished.  What is compiled is the build's description: the
//solution's projects (Describe), unless the description was filled before Start (hcp65build's plain command line,
//with no solution).  A W65C816 build is given the profile beside the startup project,
//<project>.<configuration>-<platform>.profile (the build configuration's: "Release|HCP65C816"), when it is there and the configuration uses it (UseProfile); a plain
//command line names its own (SetProfileFile).  The 65C64's build is the same with one or without.
//Beside the program is a .objects folder, its units' objects, for its next build to compile only what changed
//(SetUnitsDirectory), and beside each library project one for every program's builds (SetLibraryDirectory).
class CHCP65Build : public CBuild
{
protected:
	CChars					mszLibc65;
	CArrayChars				maszLibc65Includes;	//The Libc65 project's include directories, when it is the solution's.
	CCPP65Builder			mcBuilder;
	THREAD_ROLE(BuildUnits);
	CWorkerThreadJobs		mcJobs;
	THREAD_ROLE(Build);
	CNativeThread			mcThread;
	volatile bool			mbCompiled;		//Set by the thread when it has finished.
	bool					mbResult;
	bool					mbCancel;
	size					muiReported;	//Units reported (each a line, its name and how many have compiled).
	CHCP65BuildDescription	mcDescription;
	CChars					mszProfile;		//The profile's file, if the build has one; empty if not.
	CAsmProfile				mcProfile;		//Read from it when it is there.

public:
	void		Init(CVcxSolution* pcSolution, CBuildConfiguration* pcConfiguration, const char* szRoot) override;
	void		Kill(void) override;

	void		SetLibc65Directory(const char* szDirectory);
	void		SetProfileFile(const char* szFile);
	const char*	GetProfileFile(void) const;
	const char*	GetUsedProfileFile(void) const;
	static void	GetProfileFile(CVcxProject* pcProject, CBuildConfiguration* pcConfiguration, CChars* pszDest);
	void		Describe(void);
	CHCP65BuildDescription*	GetDescription(void);

	bool		Start(CArrayChars* paszLines) override;
	bool		Poll(CArrayChars* paszLines) override;
	void		Cancel(void) override;

protected:
	static void	CompileThread(void* pvBuild);
	void		AddDescription(CArrayChars* paszLines);
	void		SetUnoptimised(void);
	void		SetOwnOptions(CHCP65BuildProject* pcProject);
	bool		IsThreadsProgram(void);
	bool		ReadStartupProject(CArrayChars* paszLines);
	bool		FindLibc65(CArrayChars* paszLines);
	bool		ReadProfile(CArrayChars* paszLines);
	void		SetUnitsDirectory(bool bLibraries);
	void		SetLibraryDirectory(const char* szLibrary, const char* szProject, const char* szCompiler);
	bool		WriteProgram(CArrayChars* paszLines);
	bool		CheckMissing(CArrayChars* paszLines);
	bool		MakeProgram(CChars* pszErrors);
	bool		WriteProgramFile(const char* szPath, size* puiSize);
	void		AddLines(const char* szText, CArrayChars* paszLines);
	void		AddUnitReports(CArrayChars* paszLines);
	void		Wait(void);
};


#endif // __H_C_P_65_BUILD_H__

