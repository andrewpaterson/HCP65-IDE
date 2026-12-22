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
#ifndef __UNGUARDED_PARAMETER_H__
#define __UNGUARDED_PARAMETER_H__
#include "BaseLib/HashMapString.h"
#include "Inspection.h"
#include "LocalFlow.h"


class CAnalysis;
class CCPPIndex;
class CCPPSyntaxDeclarator;
struct SCPPIndexFinding;


//Tokens a condition on a parameter controls: an if's branches, a loop's body, the right of && and ||, a ?:'s arms.
struct SUnguardedControl
{
	int32			iFirst;
	int32			iLast;
	CCPPSymbol*		pcParameter;
};


typedef CArrayTemplate<SUnguardedControl>	CArrayUnguardedControls;


//A name assigned or initialised from an expression naming a parameter: a condition naming it names the parameter.
struct SUnguardedCopy
{
	CCPPSymbol*		pcName;
	CCPPSymbol*		pcParameter;
};


typedef CArrayTemplate<SUnguardedCopy>	CArrayUnguardedCopies;


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//A function's parameters used where nothing tested them first (may: on some path from the entry): a pointer
//dereferenced (*p, p->m, p[i]) and an integer divided by (/, %).  A condition naming the parameter tests it (if,
//while, for, &&, ||, ?:), and assigning it or taking its address ends the following.  Each parameter's first such use
//is kept in the unit's findings, latent: "use", the function's key (FunctionKey), the parameter's place among its
//parameters, its name and what was done, tab separated.  FindPasses keeps each call passing NULL or 0, as "pass", the
//callee's key, the argument's place and the literal.  CUnguardedParameter matches the two across the units.  A use
//another parameter's condition controls isn't kept: if (bTextured) psUVs[i], if (ppcBegin) *ppcEnd = ..., a loop to
//uiLength over puiBytes[i] are passed NULL by callers passing false, NULL or 0 beside it (a path-insensitive flow
//can't tell those paths apart, so it leaves them).  A name assigned from parameters stands for them in a condition:
//if (mpcImage) after mpcImage = pcImage tests pcImage, and bTextured = pcTexture != NULL makes if (bTextured) one on
//pcTexture.
class CUnguardedParameterFlow : public CLocalFlow
{
protected:
	CArrayCPPSymbols		mapcParameters;	//All the function's parameters, kept or not.
	CArrayUnguardedControls	masControls;
	CArrayUnguardedCopies	masCopies;
	CArrayInt	maiPointers;	//Each parameter kept: 1 a pointer, 0 an integer.
	CArrayInt	maiIndices;		//Each parameter kept: its place among the function's parameters.
	CArrayInt	maiFound;		//Each parameter kept: 1 once its use is kept.
	CChars		mszFunction;	//The function's key (FunctionKey).

public:
	void	Init(CFlowGraph* pcGraph, SLocalFlowUnit* psUnit);
	void	Kill(void) override;
	void	EntryWorld(uint32* puiState) override;
	void	Walk(CCPPSyntax* pcNode, uint32* puiState, bool bReport) override;
	void	EdgeWorld(CCPPSyntax* pcCondition, bool bTrue, uint32* puiState) override;

	static void		FindPasses(CCPPSyntaxFunctionDefinition* pcFunction, SLocalFlowUnit* psUnit);
	static bool		FunctionKey(CCPPTokeniser* pcTokeniser, CCPPSymbol* pcFunction, CCPPSyntaxDeclarator* pcDeclarator, CChars* pszDest);
	static bool		IsPassedLiteral(CCPPTokeniser* pcTokeniser, CCPPSyntax* pcArgument, bool* pbNull);

protected:
	bool	Keeps(CCPPSyntaxInitDeclarator* pcDeclarator, ELocalFlowKind eKind, CCPPSymbol* pcClass) override;
	bool	KeepsParameter(CCPPSyntaxParameter* pcParameter, size uiIndex, ELocalFlowKind eKind) override;
	void	Used(CCPPSyntax* pcExpression, bool bPointer, uint32* puiState, bool bReport);
	void	Tested(CCPPSyntax* pcCondition, uint32* puiState);
	void	FindControls(CCPPSyntax* pcNode);
	void	FindCopies(CArraySyntax* papcNodes);
	void	AddCopies(CCPPSymbol* pcName, CCPPSyntax* pcValue);
	void	NamedParameters(CCPPSyntax* pcExpression, bool bCopies, CArrayCPPSymbols* papcDest);
	void	AddControls(CCPPSyntax* pcCondition, CCPPSyntax* pcControlled);
	bool	IsControlled(int iToken, CCPPSymbol* pcParameter);
};


//Where a call passes a literal to a parameter: a file of the index and a line, -1 if none does.
struct SUnguardedPass
{
	int32	iNullFile;
	int32	iNullLine;
	int32	iZeroFile;
	int32	iZeroLine;
};


typedef CHashMapString<SUnguardedPass>	CMapUnguardedPasses;


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//A parameter used where nothing tested it first (CUnguardedParameterFlow), reported only where a call in the index
//passes it NULL (a pointer) or 0 (an integer): Infer Pulse's manifest rule, without which every function warns.  A
//call and a function are matched by the function's first declaration's place and its parameter count, as the units
//resolved the call.  Review.
class CUnguardedParameter : public CInspection
{
protected:
	CMapUnguardedPasses	mcPasses;

public:
	const char*		GetName(void) override;
	const char*		GetFinds(void) override;
	const char*		GetDo(void) override;
	EInspectionTier	GetTier(void) override;
	void			Inspect(CAnalysis* pcAnalysis) override;
	void			AddUnitFinding(CAnalysis* pcAnalysis, SCPPIndexFinding* psFinding, const char* szFileName) override;

protected:
	void			FindPasses(CCPPIndex* pcIndex);
};


#endif // __UNGUARDED_PARAMETER_H__
