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
#ifndef __BUILD_COMMAND_LINE_H__
#define __BUILD_COMMAND_LINE_H__
#include "BaseLib/Chars.h"
#include "BaseLib/ArrayChars.h"
#include "BuildWorkspace.h"
#include "WorkspaceBuild.h"
#include "BuildPlain.h"


#define BUILD_EXIT_SUCCEEDED	0		//Every solution built.
#define BUILD_EXIT_FAILED		1		//A solution didn't build, or its program couldn't be put on its card.
#define BUILD_EXIT_USAGE		2		//The command line was wrong, or the file or configuration couldn't be found.


//hcp65build: builds a solution (.sln), a project (.vcxproj) or a workspace (.hcp65workspace) in one of its build
//configurations without the IDE, as the IDE's Build does: every solution of a workspace in dependency
//order, each compiled and linked whole by CSolutionBuild, its output in Output\<toolchain>\<configuration> beside it.
//Optionally each program and driver the kernal runs is put on the configuration's card as the debugger does.
//
//	hcp65build <file> [-config "Release|HCP65C816"] [-startup <project>] [-card] [-libc65 <directory>] [-quiet]
//	           [-show-plain <file>] [-layouts <file>] [-no-profile]
//	hcp65build -program <name> [-dir <dir>] [-D <define>]... <source>... [-lib ...]... [options]
//
//The second is a plain command line (CBuildPlain): what to compile and link given as options, with no solution.  It is
//chosen by a -program or -lib.  -show-plain writes a solution's build as one, instead of building it, and prints it as
//one PowerShell command line.  @file reads arguments from a file, one a line (blank lines and lines starting with # are
//skipped); files can read others.
//
//A solution with several applications builds its startup project into its program (see CBuildWorkspaceSolution): the
//one its workspace file says, else its first; -startup <project> chooses another, in the solution that has it.
//
//Options start with - or -- (or / on Windows).  Without -config the workspace's last chosen configuration is built,
//else the first HCP65 one.  Without -libc65 Libc65 is HCP65\Libraries\Libc65 in a directory above the one given
//to Run (the tool's own), or else above the file (the current directory for a plain command line).  Each line is
//written by WriteLine (to stdout unless overridden).
class CBuildCommandLine : public CWorkspaceBuildListener
{
protected:
	CChars				mszFile;
	CChars				mszConfiguration;
	CChars				mszRun;				//-run's run configuration, empty if not given.
	bool				mbRebuild;			//-rebuild: everything is built, up to date or not.
	bool				mbNoProfile;		//-no-profile: a W65C816 build isn't given its profile.
	CChars				mszLibc65;
	CChars				mszLayouts;
	CChars				mszShowPlain;
	CChars				mszStartupProject;
	bool				mbCard;
	bool				mbQuiet;
	bool				mbHelp;
	bool				mbPlain;
	CBuildPlain			mcPlain;
	CBuildWorkspace		mcWorkspace;
	CWorkspaceBuild		mcBuild;

public:
			void		Init(void);
	virtual	void		Kill(void);

			bool		Parse(int iArgc, const char* const* aszArgv);
			int			Run(const char* szToolDirectory);

			const char*	GetFile(void) const;
			const char*	GetConfiguration(void) const;
			const char*	GetStartupProject(void) const;
			const char*	GetLibc65(void) const;
			const char*	GetLayouts(void) const;
			bool		IsCard(void) const;
			bool		IsQuiet(void) const;
			bool		IsHelp(void) const;
			bool		IsPlain(void) const;
			CBuildPlain*	GetPlain(void);

	static	bool		FindLibc65(const char* szDirectory, CChars* pszDest);
	static	bool		IsProgressLine(const char* szLine);

protected:
	virtual	void		WriteLine(const char* szLine);
			void		WriteLines(CArrayChars* paszLines);
			void		WriteUsage(void);
			bool		ExpandArguments(const char* szArgument, CArrayChars* paszDest, size uiDepth);
			bool		ResolveLibc65(const char* szToolDirectory, const char* szFile);
			bool		ChooseConfiguration(void);
			bool		ChooseRunConfiguration(void);
			bool		ChooseStartupProject(void);
			bool		CheckCard(CRunConfiguration* pcRun);
			bool		PutOnCard(size uiSolution, CBuildConfiguration* pcConfiguration);
			bool		SolutionBuilt(size uiSolution, CBuildConfiguration* pcConfiguration, CArrayChars* paszLines) override;
			int			RunPlain(const char* szToolDirectory);
			int			ShowPlain(CArrayInt* paiOrder, const char* szToolDirectory);
			bool		IsOption(const char* szArgument, const char* szName);
};


#endif // __BUILD_COMMAND_LINE_H__

