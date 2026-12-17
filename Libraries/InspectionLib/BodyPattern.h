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
#ifndef __BODY_PATTERN_H__
#define __BODY_PATTERN_H__
#include "BaseLib/Chars.h"
#include "BaseLib/HashMapString.h"
#include "CppCompilerLib/CPPIndexBodies.h"
#include "Inspection.h"


class CAnalysis;
class CCPPIndexSymbol;


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//A check of a pattern of a body's tokens (the slips and unsafe buffers: SelfAssignment, UnboundedFormat ...): each
//analysed body's tokens given to InspectToken one at a time, with what reading them needs (an operand's extent, an
//operator's rank, a bracket's match), and each finding reported once, at the innermost statement holding its token.
//The tests' bodies are left out, or only theirs read (IsForTests).
class CBodyPattern : public CInspection
{
protected:
	CAnalysis*			mpcAnalysis;
	CCPPIndexBodies*	mpcBodies;
	SCPPIndexBody*		mpsBody;
	int32				miTokens;
	int32				miReported;		//The statement last reported, as its first token: one finding a statement.

public:
	void			Inspect(CAnalysis* pcAnalysis) override;

protected:
	virtual bool	IsForTests(void);
	virtual void	InspectBody(void);
	virtual void	InspectToken(int32 iToken);

	const char*			Text(int32 iToken);
	bool				Is(int32 iToken, const char* szText);
	bool				IsName(int32 iToken);
	bool				IsLocal(int32 iToken);
	bool				IsLiteral(int32 iToken);
	bool				IsNumber(int32 iToken, const char* szText);
	bool				IsNumberKind(int32 iToken);
	bool				IsString(int32 iToken);
	static bool			IsCapitals(const char* szText);
	bool				IsCall(int32 iToken, const char* szName);
	bool				IsOperandEnd(int32 iToken);
	bool				IsCastClose(int32 iClose);
	int32				SkipCasts(int32 iFirst);
	int32				GetRank(int32 iToken);
	int32				FindClose(int32 iOpen);
	int32				FindOpen(int32 iClose);
	int32				FindMatch(int32 iFrom, int32 iStep);
	int32				FindOperandStart(int32 iLast);
	int32				FindOperandEnd(int32 iFirst);
	bool				FindOperands(int32 iOperator, int32* piLeft, int32* piRight);
	int32				FindArgument(int32 iOpen, int32 iArgument, int32* piLast);
	int32				FindArgumentClose(int32 iToken);
	bool				IsSame(int32 iFirst, int32 iLast, int32 iOtherFirst, int32 iOtherLast);
	bool				Mentions(int32 iFirst, int32 iLast, const char* szText);
	void				AppendTokens(CChars* pszDest, int32 iFirst, int32 iLast);
	void				Report(int32 iToken, const char* szMessage);
	void				ReportBody(const char* szMessage);
	const char*			GetFunctionName(void);
	CCPPIndexSymbol*	GetBodySymbol(CHashMapString<int32>* pcFunctions);
	int32				FindLocal(int32 iFrom, int32 iLast, const char* szName);
	bool				IsStatementStart(int32 iToken);
	int32				FindStatementEnd(int32 iFirst);
};


#endif // __BODY_PATTERN_H__
