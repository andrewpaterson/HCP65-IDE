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
#ifndef __MALLOC_OBJECT_H__
#define __MALLOC_OBJECT_H__
#include "BaseLib/Chars.h"
#include "CppCompilerLib/CPPIndexBodies.h"
#include "Inspection.h"


class CAnalysis;


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//One object allocated with a cast and its size: (T*)malloc(sizeof(T)) or (T*)calloc(1, sizeof(T)), where BaseLib's
//NewMalloc<T>() allocates it, zeroes it and runs its constructor (CommonLibraries' ExistingFacilitiesPlan.txt step
//4a, the survey's b3).  Review.
class CMallocObject : public CInspection
{
protected:
	CAnalysis*			mpcAnalysis;
	CCPPIndexBodies*	mpcBodies;
	SCPPIndexBody*		mpsBody;

public:
	const char*			GetName(void) override;
	EInspectionTier		GetTier(void) override;
	void				Inspect(CAnalysis* pcAnalysis) override;

protected:
	virtual void		InspectBody(void);
	bool				MatchCast(int32 iOpen, int32* piTypeFirst, int32* piTypeEnd);
	int32				MatchAllocation(int32 iFirst, int32 iTypeFirst, int32 iTypeEnd);
	bool				IsSameTokens(int32 iFirst, int32 iOtherFirst, int32 iLength);
	void				Report(int32 iToken, CChars* pszMessage, int32 iTypeFirst, int32 iTypeEnd, const char* szBetween, const char* szAfter);
	bool				Is(int32 iToken, const char* szText);
	void				AppendTokens(int32 iFirst, int32 iEnd, CChars* pszDest);
};


#endif // __MALLOC_OBJECT_H__

