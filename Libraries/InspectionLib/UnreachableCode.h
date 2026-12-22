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
#ifndef __UNREACHABLE_CODE_H__
#define __UNREACHABLE_CODE_H__
#include "CppCompilerLib/CPPIndex.h"
#include "Inspection.h"


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//A statement after a return, break, continue, goto or throw in the same block: nothing can reach it.  Not one a case,
//default or label starts (a jump reaches it), an empty one, nor one after a jump inside an #if (another configuration
//goes on).
class CUnreachableCode : public CInspection
{
public:
	const char*		GetName(void) override;
	const char*		GetFinds(void) override;
	const char*		GetDo(void) override;
	EInspectionTier	GetTier(void) override;
	void			Inspect(CAnalysis* pcAnalysis) override;

protected:
	bool			IsJump(CCPPIndexBodies* pcBodies, SCPPIndexBody* psBody, SCPPIndexStatement* psStatement);
	bool			IsReachable(CCPPIndexBodies* pcBodies, SCPPIndexBody* psBody, SCPPIndexStatement* psStatement);
};


#endif // __UNREACHABLE_CODE_H__

