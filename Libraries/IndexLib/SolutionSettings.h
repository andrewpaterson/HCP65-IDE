/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela IndexLib

Codaphela IndexLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela IndexLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela IndexLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __SOLUTION_SETTINGS_H__
#define __SOLUTION_SETTINGS_H__
#include "BaseLib/ArrayChars.h"
#include "BaseLib/Chars.h"


//A solution's settings, shared by everyone who opens it: <solution>.hcp65solution beside its .sln, committed with it
//(IncludesPlan.txt B3, B4), as Settings' Solution page shows them.  The .hcp65workspace beside it is a user's own
//(which solutions are open, the startup solution, the configuration chosen).
//
//Each is a list of files, ; between: a path relative to the solution's folder (../ climbs out of it), with * and ?
//within a name and any case, / or \; one ending in / is a folder and all that is in it; a name alone is a file of
//that name the solution has (in its folder, or an item of one of its projects).
//Design page: Docs/ide/design/refactoring.md
struct SSolutionSettings
{
	CChars	szTestData;		//The files Optimise #includes and IncludeHygiene leave as they are: a test reads them as they are.
	CChars	szExported;		//The headers that bundle others on purpose: their #includes are what they give their includers.
	CChars	szNeeded;		//The #includes Optimise #includes found a file needs though nothing it names comes from them
							//(it tried the file without): "Folder/File.h>Other.h", the file as the lists above have one and
							//the #include as it is written.  Optimise keeps the list; IncludeHygiene doesn't report them.

	void	Init(void);
	void	Kill(void);
	bool	Read(const char* szSolutionFile);
	bool	Write(const char* szSolutionFile);
	bool	IsTestData(const char* szSolutionFile, const char* szFileName, bool bHas);
	bool	IsExported(const char* szSolutionFile, const char* szFileName, bool bHas);
	bool	IsNeeded(const char* szSolutionFile, const char* szFileName, const char* szInclude);
	bool	SetNeeded(const char* szSolutionFile, const char* szFileName, CArrayChars* paszIncludes);
};


char*	AppendSolutionSettingsFile(const char* szSolutionFile, CChars* pszDest);
bool	IsInSolutionFolder(const char* szSolutionFile, const char* szFileName);
bool	MatchesSolutionFiles(const char* szSolutionFile, const char* szFiles, const char* szFileName, bool bHas);


#endif // __SOLUTION_SETTINGS_H__
