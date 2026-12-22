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
#ifndef __OPTIONAL_COLLABORATOR_H__
#define __OPTIONAL_COLLABORATOR_H__
#include "BaseLib/ArrayChars.h"
#include "CppCompilerLib/CPPIndex.h"
#include "SourceLines.h"
#include "Inspection.h"


class CAnalysis;


#define OPTIONAL_COLLABORATOR_FEWEST	3	//The fewest branches over one class that are reported.
#define OPTIONAL_COLLABORATOR_NAMED		4	//The most members a finding names.


//A branch over an optional pointer: the class it points at (or its name, if it isn't a field's), where, and the
//member called.
struct SOptionalBranch
{
	CChars	szType;
	CChars	szPointer;
	CChars	szMember;
	size	uiBody;
	int32	iLine;
	int32	iColumn;
};


typedef CArrayTemplate<SOptionalBranch>	CArrayOptionalBranches;


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//An optional collaborator: a pointer tested for NULL, the branch where it is set calling one of its members and the
//other branch the same member of another object (mpcMachine ? mpcMachine->IsStopped() : mpcHCP65->IsStopped(), or
//if (mpcMachine) { mpcMachine->Reset(); } else { mpcHCP65->Reset(); }), OPTIONAL_COLLABORATOR_FEWEST times or more over
//pointers to one class.  Each such branch is the choice of object made again.  Review.
class COptionalCollaborator : public CInspection
{
protected:
	CAnalysis*				mpcAnalysis;
	CCPPIndex*				mpcIndex;
	CCPPIndexBodies*		mpcBodies;
	SCPPIndexBody*			mpsBody;
	size					muiBody;
	CSourceLines			mcLines;
	CArrayOptionalBranches	masBranches;

public:
	const char*		GetName(void) override;
	const char*		GetFinds(void) override;
	const char*		GetDo(void) override;
	EInspectionTier	GetTier(void) override;
	void			Inspect(CAnalysis* pcAnalysis) override;

protected:
	void			InspectBody(void);
	void			MatchTernary(int32 iToken);
	void			MatchIf(int32 iToken);
	void			MatchCalls(int32 iPointer, int32 iOwnFirst, int32 iOwnLast, int32 iOtherFirst, int32 iOtherLast);
	bool			CallsOnOther(int32 iPointer, const char* szMember, int32 iFirst, int32 iLast);
	void			AddBranch(int32 iPointer, const char* szMember);
	void			Report(void);
	void			GetPointerType(const char* szPointer, CChars* pszDest);
	int32			FindClose(int32 iOpen, const char* szOpen, const char* szClose);
	const char*		GetText(int32 iToken);
	bool			IsText(int32 iToken, const char* szText);
	bool			IsName(int32 iToken);
};


#endif // __OPTIONAL_COLLABORATOR_H__

