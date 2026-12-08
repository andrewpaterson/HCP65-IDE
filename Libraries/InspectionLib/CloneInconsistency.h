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
#ifndef __CLONE_INCONSISTENCY_H__
#define __CLONE_INCONSISTENCY_H__
#include "Inspection.h"
#include "NearDuplicates.h"


#define CLONE_INCONSISTENCY_MINIMUM_RENAMES	2	//The fewest places a name must be renamed in for one left as it was to be a slip.


class CAnalysis;


//A place where one body of a near pair has a name the other has another for: the name in each, and the token's index
//in each body's tokens (between its braces).
struct SCloneRename
{
	int32	iFrom;
	int32	iTo;
	int32	iFromToken;
	int32	iToToken;
};


typedef CArrayTemplate<SCloneRename>	CArrayCloneRenames;


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//CloneInconsistency of AnalysisPlan.txt (R2's), the slip of a copy changed by hand: in a near pair (CNearDuplicates),
//a name the copy renames in CLONE_INCONSISTENCY_MINIMUM_RENAMES places or more but leaves as it was in one (CP-Miner's
//renaming rule).  Review.
class CCloneInconsistency : public CInspection
{
protected:
	CAnalysis*		mpcAnalysis;
	CNearDuplicates	mcNear;
	CArrayInt		maiReported;	//Each name reported: its body, then its token.

public:
	const char*		GetName(void) override;
	EInspectionTier	GetTier(void) override;
	void			Inspect(CAnalysis* pcAnalysis) override;

protected:
	void			InspectPair(SNearPair* psPair);
	void			InspectRenames(int32 iFrom, int32 iTo, CArrayCloneRenames* pasRenames);
	void			AddRenames(SCPPIndexBody* psLeft, SCPPIndexBody* psRight, CArrayInt* paiMatched, CArrayCloneRenames* pasRenames);
	int32			CountToken(SCPPIndexBody* psBody, int32 iToken);
	bool			IsMirrored(int32 iFrom, int32 iTo, CArrayCloneRenames* pasRenames);
	bool			IsRenameable(int* piTokens, int32 iIndex);
	void			Report(int32 iBody, int32 iToken, int32 iOther, const char* szName, const char* szRenamed, int32 iRenames);
	SCPPIndexStatement*	FindStatement(SCPPIndexBody* psBody, int32 iBodyToken);
};


#endif // __CLONE_INCONSISTENCY_H__
