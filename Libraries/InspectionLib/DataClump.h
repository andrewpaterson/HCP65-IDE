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
#ifndef __DATA_CLUMP_H__
#define __DATA_CLUMP_H__
#include "BaseLib/ArrayInt.h"
#include "BaseLib/ArrayChars.h"
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/MapStringInt.h"
#include "CppCompilerLib/CPPIndex.h"
#include "Inspection.h"


#define DATA_CLUMP_MINIMUM_PARAMETERS	3	//The fewest parameters, the same type and name, a clump has.
#define DATA_CLUMP_MINIMUM_FUNCTIONS	3	//The fewest functions a clump is passed to.
#define DATA_CLUMP_HELPERS_PARAMETERS	5	//The fewest parameters that make a clump of one class's or file's helpers one.
#define DATA_CLUMP_HELPERS_FUNCTIONS	6	//The fewest functions that make a clump of one class's or file's helpers one.
#define DATA_CLUMP_FAMILY_PREFIX		4	//The fewest letters of the words its functions' names begin with that make them a family.


class CAnalysis;


//A parameter of a function's definition, by its function and place.
struct SDataClumpParameter
{
	int32	iSymbol;
	int32	iFunction;
	int32	iLine;
	int32	iColumn;
};


typedef CArrayTemplate<SDataClumpParameter>	CArrayDataClumpParameters;
typedef CArrayTemplate<CArrayInt>			CArrayDataClumpSlots;


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//Parameters passed together (Hall et al.'s data clump): DATA_CLUMP_MINIMUM_PARAMETERS or more
//with the same types and names in DATA_CLUMP_MINIMUM_FUNCTIONS functions or more; clumps passed to the same functions
//are one.  A virtual family, and a name's overloads, count once.  A buffer's plumbing (a pointer, its size or
//stride, data, an address) isn't counted, nor three of one type with component names (r, g, b; x, y, z) or one letter
//and a number (psA, psB; x1, y2), nor an output (pszDest), nor a test's.  A function is in the largest clump only; a
//clump whose functions begin with one name (a family's Init, LoadBMP and LoadPNG), or a small one of one class's or
//file's helpers, isn't reported.  Review.
class CDataClump : public CInspection
{
protected:
	CAnalysis*				mpcAnalysis;
	CCPPIndex*				mpcIndex;
	CMapStringInt			mcIdentities;			//A function's identity (GetIdentity) to its number.
	CArrayInt				maiIdentityFunctions;	//Each identity's first function, by symbol.
	CMapStringInt			mcTriples;				//Three parameters, "type name|type name|type name", to their slot.
	CArrayChars				maszTriples;			//Each slot's three parameters.
	CArrayDataClumpSlots	maaiSlots;				//Each slot's identities.
	CArrayDataClumpSlots	maaiSlotFunctions;		//Each slot's identities' functions with its three (an overload's, not the first).

public:
	const char*		GetName(void) override;
	const char*		GetFinds(void) override;
	const char*		GetDo(void) override;
	EInspectionTier	GetTier(void) override;
	void			Inspect(CAnalysis* pcAnalysis) override;

protected:
	void			FindParameters(CArrayDataClumpParameters* pasDest);
	void			AddFunction(int32 iFunction, CArrayChars* paszParameters);
	void			FindClumps(void);
	bool			IsLargerClump(CArrayChars* paszParameters, CArrayInt* paiFunctions, CArrayChars* paszOtherParameters, CArrayInt* paiOtherFunctions);
	bool			IsOneName(CArrayInt* paiFunctions);
	bool			IsHelpers(CArrayChars* paszParameters, CArrayInt* paiFunctions);
	bool			IsWordBoundary(const char* szName, size uiEnd);
	bool			IsOutput(const char* szParameter);
	void			GetIdentity(CCPPIndexSymbol* pcFunction, CChars* pszDest);
	bool			IsPlumbing(const char* szParameter);
	bool			IsComponents(const char* szFirst, const char* szSecond, const char* szThird);
	const char*		GetStem(const char* szParameter);
	void			Report(CArrayChars* paszParameters, CArrayInt* paiFunctions);
	bool			GetPlace(CCPPIndexSymbol* pcFunction, SCPPIndexLocation** ppsPlace);
};


#endif // __DATA_CLUMP_H__

