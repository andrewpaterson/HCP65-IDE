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
#ifndef __CONSTANT_PARAMETER_H__
#define __CONSTANT_PARAMETER_H__
#include "BaseLib/ArrayChars.h"
#include "BaseLib/ArrayInt.h"
#include "BaseLib/MapStringInt.h"
#include "CppCompilerLib/CPPIndex.h"
#include "Inspection.h"


//A function's calls found in the bodies: its symbol, how many (-1 when one isn't understood), and each parameter's
//constant argument, the first call's, cleared to "" where a call passes another or no constant.
struct SConstantCalls
{
	int32		iFunction;
	int32		iCalls;
	CArrayChars	aszArguments;
	CArrayInt	aiFiles;		//The files of the bodies the calls are in, each once.
};


typedef CArrayTemplate<SConstantCalls>	CArrayConstantCalls;


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//A parameter every call passes the same constant to (a literal, true, false, NULL or an enumerator): it isn't a
//choice, so it can go, the body using the constant (CLion's global inspection).  Three calls or more, every one seen
//in a body, of a program's function or a static or private one (another solution may call a library's).  Not when a
//function of the same file has a parameter of the name that calls pass different values (a family of encoders), when
//the parameter's partner (iLow and iHigh) varies, when its files or its calls' have an #if (a call may be compiled
//out), nor a test's helper (parameterised on purpose).  Only a function whose name no other symbol has, so that a call written with its name is its call; not a
//virtual function or an override, a special member, main, one with C linkage, a macro wrote, or whose address is
//taken.
class CConstantParameter : public CInspection
{
protected:
	CAnalysis*				mpcAnalysis;
	CCPPIndex*				mpcIndex;
	CCPPIndexBodies*		mpcBodies;
	CMapStringInt			mcNames;		//A name to the function that has it, -1 if any other symbol has it too.
	CMapStringInt			mcEnumerators;	//CAnalysis::FindEnumerators.
	CArrayConstantCalls		masCalls;
	CMapStringInt			mcCalls;		//A function's name to its masCalls.
	CArrayInt				maiParameters;	//Each symbol's parameters' symbols, in order, from maiFirstParameter.
	CArrayInt				maiFirstParameter;	//Each function symbol's first in maiParameters, -1 if none; then how many.
	CMapStringInt			mcConditional;	//A file's name to 1 if it has an #if (CAnalysis::HasConditional), else 0.

public:
	const char*		GetName(void) override;
	const char*		GetFinds(void) override;
	const char*		GetDo(void) override;
	EInspectionTier	GetTier(void) override;
	void			Inspect(CAnalysis* pcAnalysis) override;

protected:
	void			IndexNames(void);
	void			AddName(const char* szName, int32 iFunction);
	bool			IsCandidate(CCPPIndexSymbol* pcFunction);
	bool			IsEveryCallSeen(CCPPIndexSymbol* pcFunction);
	void			FindCalls(void);
	bool			AddCall(SCPPIndexBody* psBody, int32 iName, SConstantCalls* psCalls);
	int32			CountCalls(CCPPIndexSymbol* pcFunction);
	void			Report(CAnalysis* pcAnalysis, SConstantCalls* psCalls);
	void			IndexParameters(void);
	const char*		GetParameterName(int32 iFunction, size uiParameter);
	bool			IsSiblingVaried(SConstantCalls* psCalls, const char* szParameter);
	bool			IsPartnerVaried(SConstantCalls* psCalls, const char* szParameter);
	bool			IsConfigured(SConstantCalls* psCalls);
	bool			HasConditional(const char* szFileName);
};


#endif // __CONSTANT_PARAMETER_H__

