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
#ifndef __CHARACTER_TEST_H__
#define __CHARACTER_TEST_H__
#include "BaseLib/ArrayInt.h"
#include "CppCompilerLib/CPPIndexBodies.h"
#include "Inspection.h"
#include "StatementTokens.h"


class CAnalysis;


//A letter test found: where in the body it starts, the statement it was found in (the innermost wins) and the
//helper that does it.
struct SCharacterTestFound
{
	int32		iBodyIndex;
	size		uiStatement;
	int32		iSpan;
	const char*	szHelper;
	int32		iSubjectFirst;	//The subject's tokens, as body indices.
	int32		iSubjectLast;
};

typedef CArrayTemplate<SCharacterTestFound> CArrayCharacterTestFound;


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//A letter-or-'_' test (and a digit's) written out as character ranges joined by ||: ((c >= 'a') && (c <= 'z')) ||
//((c >= 'A') && (c <= 'Z')) || (c == '_'), where BaseLib's IsAsciiNameStart, or IsAsciiNameCharacter with the
//digits, does it (CommonLibraries' ExistingFacilitiesPlan.txt step 4a, the survey's b2, question 21).  Review.
class CCharacterTest : public CInspection
{
protected:
	CAnalysis*					mpcAnalysis;
	CCPPIndexBodies*			mpcBodies;
	CStatementTokens			mcTokens;	//A statement's, its grouping parentheses left out.
	CArrayCharacterTestFound	masFound;	//The body's.

public:
	const char*		GetName(void) override;
	EInspectionTier	GetTier(void) override;
	void			Inspect(CAnalysis* pcAnalysis) override;

protected:
	void			InspectBody(SCPPIndexBody* psBody);
	void			InspectStatement(SCPPIndexStatement* psStatement, size uiStatement);
	void			AddFound(int32 iBodyIndex, size uiStatement, int32 iSpan, const char* szHelper, size uiSubjectFirst, size uiSubjectEnd);
	size			FindSubjectStart(size uiOperator);
	bool			MatchTerm(size uiSubjectFirst, size uiSubjectEnd, char cLow, char cHigh, size* puiEnd);
	size			FindTerm(size uiSubjectFirst, size uiSubjectEnd, char cLow, char cHigh, size* puiEnd);
	bool			IsJoined(size uiFirst, size uiEnd);
	bool			IsOneCondition(size uiFirst, size uiEnd);
	bool			IsCharacter(size uiIndex, char c);
};


#endif // __CHARACTER_TEST_H__

