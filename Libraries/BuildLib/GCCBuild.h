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
#ifndef __G_C_C_BUILD_H__
#define __G_C_C_BUILD_H__
#include "CommandBuild.h"


//Builds the solution with GCC (g++ and ar on the path): each project's sources compiled with its include directories
//and defines into Output\GCC-x64\<configuration>\Objects\<project>\, each static library archived (lib<project>.a), then each
//application linked with all the solution's libraries.  The compiles run side by side, then the archives do; the links run
//one at a time.  A Makefile project's command runs alone, after the compiles before it and before those after.
class CGCCBuild : public CCommandBuild
{
public:
	static	void	GetExecutablePath(const char* szRoot, CBuildConfiguration* pcConfiguration, const char* szProject, CChars* pszDest);

protected:
	bool	AddCommands(CArrayChars* paszLines) override;
	void	AddCompile(SBuildProject* psProject, const char* szSource, const char* szObject, CArrayChars* paszIncludes, CArrayChars* paszDefines);
	void	GetObjectName(const char* szProjectOutput, const char* szSource, CChars* pszDest);
	void	AddOptions(SBuildProject* psProject, const char* szTool, CArrayChars* paszArguments);
	void	AddDependencies(SBuildProject* psProject, CArrayChars* paszArguments);
	void	AddWithoutConfiguration(CArrayBuildProjects* pasProjects, CArrayChars* paszLines);
	bool	KeepOutput(const char* szOutput, CArrayChars* paszInputs);
	void	GetProjectDirectory(SBuildProject* psProject, const char* szOutput, CChars* pszDest);
};


#endif // __G_C_C_BUILD_H__

