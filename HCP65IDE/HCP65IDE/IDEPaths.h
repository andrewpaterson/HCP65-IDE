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
#ifndef __IDE_PATHS_H__
#define __IDE_PATHS_H__
#include "BaseLib/Chars.h"
#include "BaseLib/MapStringString.h"
#include "StandardLib/Object.h"
#include "IDEFeature.h"


class CIDEContent;


//How the IDE shows a file's or a folder's path, wherever it shows one (NextIDEWork.txt item 18): a path in a git
//repository from the folder above the repository (CommonLibraries/Libraries/BaseLib/Calculator.cpp, the repositories
//being side by side there), else from an open solution's folder when it is in one, else as it was given.  Shown with
//the platform's separators.  The folder above a repository is found from git, not configured.  Only what is shown
//changes: the IDE keeps full paths for everything it does, and Copy Path, Solution Explorer's Copy Full Path and Find in
//Files' Directory are full.  Solution Explorer's Copy Relative Path gives the path as it is shown.
//The repositories found are kept for each path asked about, until the solutions are closed (Forget).
//Design page: Docs/ide/design/navigation.md
class CIDEPaths : public CIDEFeature
{
CONSTRUCTABLE(CIDEPaths);
DESTRUCTABLE(CIDEPaths);
protected:
	CMapStringString	mcShownFrom;	//Each full path asked about, and the folder it is shown from ("" if none, '/' at its end).

public:
	void	Init(CIDEContent* pcContent);
	void	Class(void) override;
	void	Free(void) override;

	void	AppendShown(CChars* pszDest, const char* szPath);
	void	Forget(void);

protected:
	bool	AppendFromRepository(CChars* pszDest, const char* szFullPath);
	bool	AppendFromSolution(CChars* pszDest, const char* szFullPath);
	void	AppendShownRest(CChars* pszDest, const char* szRest);
};


#endif // __IDE_PATHS_H__

