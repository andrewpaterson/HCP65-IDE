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
#ifndef __UNUSED_PARAMETER_H__
#define __UNUSED_PARAMETER_H__
#include "CppCompilerLib/CPPIndex.h"
#include "BaseLib/MapStringInt.h"
#include "BaseLib/ArrayTemplate.h"
#include "Inspection.h"


//A parameter of a function's definition, with its place among the function's parameters.
struct SParameterPlace
{
	int32	iSymbol;
	int32	iFunction;
	int32	iLine;
	int32	iColumn;
	int32	iPosition;
	bool	bCandidate;
};


typedef CArrayTemplate<SParameterPlace>	CArrayParameterPlaces;


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//A parameter of a function's definition its body never names.  Not a virtual function's or an override's (the
//signature is the family's), nor one whose address is taken (a function pointer's type sets it), nor main's.  Not
//one of an overload with as many parameters (the types choose it), nor of a member whose signature another class
//has too and whose same parameter it uses (a template's or a macro's contract, Load(CFileReader*)).  A function
//type's parameter isn't one.
class CUnusedParameter : public CInspection
{
public:
	const char*		GetName(void) override;
	EInspectionTier	GetTier(void) override;
	void			Inspect(CAnalysis* pcAnalysis) override;

protected:
	bool			IsSignatureFixed(CCPPIndex* pcIndex, CCPPIndexSymbol* pcFunction);
	bool			IsInFunctionType(CCPPIndexSymbol* pcParameter, CCPPIndexSymbol* pcFunction);
	void			FindParameters(CAnalysis* pcAnalysis, CArrayParameterPlaces* pasDest);
	void			CountShapes(CCPPIndex* pcIndex, CMapStringInt* pcDest);
	void			FindUsedPositions(CCPPIndex* pcIndex, CArrayParameterPlaces* pasParameters, CMapStringInt* pcDest);
	bool			IsSharedShape(CMapStringInt* pcShapes, CMapStringInt* pcUsedPositions, CCPPIndexSymbol* pcFunction, int32 iPosition);
	void			AppendOverloadShape(CCPPIndexSymbol* pcFunction, CChars* pszDest);
	bool			AppendSignatureShape(CCPPIndexSymbol* pcFunction, CChars* pszDest);
};


#endif // __UNUSED_PARAMETER_H__

