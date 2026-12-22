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
#ifndef __LONG_FUNCTION_H__
#define __LONG_FUNCTION_H__
#include "CppCompilerLib/CPPIndexBodies.h"
#include "Inspection.h"


#define LONG_FUNCTION_MOST_LINES		150	//The most lines between a body's braces not reported.
#define LONG_FUNCTION_LINES_A_BRANCH	10	//A body of more lines than this for each branch is a table of rows.


class CAnalysis;


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//A function of more than LONG_FUNCTION_MOST_LINES lines between its braces: a reader has to hold all of it at once,
//and a change to it is a change to every job it does.  Not a table: a body with fewer branches (if, for, while, case,
//&& and ||) than one for each LONG_FUNCTION_LINES_A_BRANCH lines is mostly rows of data, which are read one at a
//time.  Review.
class CLongFunction : public CInspection
{
public:
	const char*		GetName(void) override;
	const char*		GetFinds(void) override;
	const char*		GetDo(void) override;
	EInspectionTier	GetTier(void) override;
	void			Inspect(CAnalysis* pcAnalysis) override;

	static int32	CountLines(SCPPIndexBody* psBody);
	static int32	CountBranches(CCPPIndexBodies* pcBodies, SCPPIndexBody* psBody);
};


#endif // __LONG_FUNCTION_H__

