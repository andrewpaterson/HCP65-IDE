/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela InspectionLib

Codaphela InspectionLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela InspectionLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela InspectionLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __CHANGE_HISTORY_H__
#define __CHANGE_HISTORY_H__
#include "BaseLib/ArrayChars.h"
#include "BaseLib/ArrayInt.h"
#include "BaseLib/HashMapString.h"
#include "BaseLib/HashMapPrimitiveTemplate.h"


#define CHANGE_HISTORY_COMMITS			1000	//The most recent commits of each repository read (AddLogArguments).
#define CHANGE_HISTORY_MOST_FUNCTIONS	30		//A commit changing more functions (a rename, a sweep) pairs none of them.


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//The functions each commit changed, read from "git log -p -U0": git's hunk headers name the function a hunk is in, so
//no history needs indexing (CoChange).  Only names with a scope (CFoo::Bar) are kept: a file's static functions'
//names say nothing of where they are.  Each function's commits, and each pair's: the commits that changed both.
class CChangeHistory
{
protected:
	CHashMapString<int32>		mcFunctions;	//Each function's name, as the commits changing it, in the order found.
	CHashMapLongTemplate<int32>	mcPairs;		//The commits changing both of two functions, by GetPairKey.
	CArrayInt					maiCommit;		//The functions the commit being read changed.
	size						muiCommits;

public:
	void		Init(void);
	void		Kill(void);

	void		AddLog(const char* szLog);
	size		NumCommits(void);
	size		NumFunctions(void);
	const char*	GetFunction(size uiIndex);
	int32		GetChanges(size uiIndex);
	int32		GetTogether(size uiFirst, size uiSecond);
	int32		Find(const char* szName);
	size		NumPairs(void);
	int32		GetPair(size uiIndex, size* puiFirst, size* puiSecond);

	static void	AddLogArguments(CArrayChars* paszArguments);
	static bool	ReadDefinedName(const char* szLine, size uiLength, size* puiStart, size* puiNameLength);

protected:
	void		AddHunk(const char* szHeader, size uiHeaderLength, const char* szLines, size uiLength);
	void		AddFunction(const char* szName, size uiLength);
	void		EndCommit(void);
	static int64	GetPairKey(size uiFirst, size uiSecond);
	static bool	IsCommentOrBlank(const char* szLine, size uiLength);
};


#endif // __CHANGE_HISTORY_H__

