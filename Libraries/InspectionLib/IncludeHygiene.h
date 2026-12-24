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
#ifndef __INCLUDE_HYGIENE_H__
#define __INCLUDE_HYGIENE_H__
#include "BaseLib/ArrayInt.h"
#include "BaseLib/MapStringInt.h"
#include "IndexLib/WorkspaceIncludes.h"
#include "Inspection.h"


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//clang-tidy's misc-include-cleaner and misc-definitions-in-headers (Tran: 98.95% of Google's coupling findings): an
//#include nothing the file names comes from, decided as Optimise #includes decides it (CIDEIncludes::FindPlan, through
//the same IndexLib parts), and a function defined in a header without inline, static or a template, nor in its class,
//which every unit that #includes the header defines again.  Review.  A //noinspection comment on the lines above an
//#include keeps it out (IsKept), and Optimise #includes leaves that #include as it is.
class CIncludeHygiene : public CInspection
{
protected:
	CAnalysis*			mpcAnalysis;
	CWorkspaceIndex*	mpcWorkspace;
	CIncludeGraph*		mpcGraph;
	CMapStringInt		mcFirstNeed;	//Each file that needs something, to its first need's index + 1 in the needs found,
	CArrayInt			maiNextNeed;	//and each need to the same file's next need's index + 1, 0 after its last.
	CWrittenNames		mcWritten;		//What a file can name that another declares, by name: the word net (Optimise's too).

public:
	const char*		GetName(void) override;
	const char*		GetFinds(void) override;
	const char*		GetDo(void) override;
	EInspectionTier	GetTier(void) override;
	void			Inspect(CAnalysis* pcAnalysis) override;
	static bool		IsKept(const char* szText, size uiLineStart, size* puiComment = NULL);

protected:
	void			InspectIncludes(const char* szFileName, CArrayWorkspaceNeeds* pasNeeds);
	bool			IsUmbrellaHeader(const char* szText, size uiLength);
	void			InspectDefinitions(void);
	bool			IsDeclaredInline(const char* szText, size uiAt);
	bool			IsDefinedInClass(const char* szKey, const char* szText, size uiAt);
	int				CountUnits(CArrayInt* paiUnits, const char* szHeader);
};


#endif // __INCLUDE_HYGIENE_H__

