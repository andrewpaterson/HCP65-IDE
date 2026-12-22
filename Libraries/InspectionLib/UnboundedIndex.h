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
#ifndef __UNBOUNDED_INDEX_H__
#define __UNBOUNDED_INDEX_H__
#include "CppCompilerLib/CPPSyntax.h"
#include "Inspection.h"


class CCPPSymbol;
class CCPPSyntaxForStatement;
class CCPPSyntaxFunctionDefinition;
class CCPPTokeniser;
class CCPPIndexUnit;


//What a for loop's head says of its counter: what bounds it (i < n's n), whether n takes something off (n - 1),
//where it starts (-1 if not a literal) and its step (i++ 1, i += 2 2, -1 if not a literal).
struct SUnboundedLoop
{
	CCPPSymbol*	pcCounter;
	CCPPSyntax*	pcBound;
	bool		bStopsSooner;
	int			iStart;
	int			iStep;
};


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//An index past a loop's bounds (Nogueira: 60% of generated C++'s run time errors): in a for loop counting i up
//(i < n, i <= n), a[i - k] where i starts below k, which is before any array's start, and a[i + k] or a.Get(i + k)
//(a member function whose name starts Get) where n counts a itself (i < a.NumElements()), doesn't stop i k sooner
//(n - k), and i steps by k or less (i += 2 over pairs reads i + 1 within the pair): an array one longer than the
//bound (a sentinel's, a copy shifted by one, a string's terminator) is the house's way, not a fault.  Nothing else may
//test i round the access or before it in the body (an if's, a loop's, &&'s, ||'s or ?:'s condition naming it), and
//&a[i + 1] reads nothing.  The loop's own condition and initialiser are the bound: no flow is needed for the loop
//form, which is the one the measure counts first.  Review.
class CUnboundedIndex : public CInspection
{
public:
	const char*		GetName(void) override;
	const char*		GetFinds(void) override;
	const char*		GetDo(void) override;
	EInspectionTier	GetTier(void) override;
	void			Inspect(CAnalysis* pcAnalysis) override;

	static void		CheckFunction(CCPPSyntaxFunctionDefinition* pcFunction, CCPPTokeniser* pcTokeniser, CCPPIndexUnit* pcDest);

protected:
	static void			CheckLoop(CCPPSyntaxForStatement* pcFor, CCPPTokeniser* pcTokeniser, CCPPIndexUnit* pcDest);
	static CCPPSymbol*	FindCounter(CCPPSyntaxForStatement* pcFor, CCPPSyntax** ppcBound, bool* pbStopsSooner);
	static void			CheckAccess(CCPPSyntax* pcObject, CCPPSyntax* pcIndex, SUnboundedLoop* psLoop, CArraySyntax* papcNodes, CCPPTokeniser* pcTokeniser, CCPPIndexUnit* pcDest);
	static int			FindStart(CCPPSyntax* pcInitialiser, CCPPSymbol* pcCounter, CCPPTokeniser* pcTokeniser);
	static int			FindStep(CCPPSyntax* pcIncrement, CCPPSymbol* pcCounter, CCPPTokeniser* pcTokeniser);
	static int			Offset(CCPPSyntax* pcIndex, CCPPSymbol* pcCounter, CCPPTokeniser* pcTokeniser);
	static int			LiteralValue(CCPPSyntax* pcExpression, CCPPTokeniser* pcTokeniser);
	static bool			IsTested(CArraySyntax* papcNodes, CCPPSymbol* pcCounter, int iToken);
	static CCPPSyntax*	ConditionOf(CCPPSyntax* pcNode);
	static bool			Names(CCPPSyntax* pcExpression, CCPPSymbol* pcSymbol);
};


#endif // __UNBOUNDED_INDEX_H__
