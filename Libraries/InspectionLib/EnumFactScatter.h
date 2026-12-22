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
#ifndef __ENUM_FACT_SCATTER_H__
#define __ENUM_FACT_SCATTER_H__
#include "BaseLib/ArrayInt.h"
#include "Inspection.h"
#include "ValueTests.h"


#define ENUM_FACT_SCATTER_MINIMUM_FACTS		2	//The fewest case groups of facts a function's switches on it have.
#define ENUM_FACT_SCATTER_MINIMUM_FUNCTIONS	4	//The fewest functions outside its files reported.


class CAnalysis;
class CCPPIndexSymbol;


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//An enum whose facts are written in N functions outside its own files (those of its file's name): a switch on it whose
//case groups return or assign what calls nothing (a size, a name, another value), or an || chain testing a set of
//its values.  Fowler's Repeated Switches, with the reading of its first sample: a switch
//that does different work for each value is dispatch, not a fact.  Not a result's type (ETristate: more functions
//return it than anything else declares it).  Reported once, at the enum, with its places.
class CEnumFactScatter : public CInspection
{
protected:
	CValueTests		mcTests;
	CAnalysis*		mpcAnalysis;

public:
	const char*		GetName(void) override;
	const char*		GetFinds(void) override;
	const char*		GetDo(void) override;
	EInspectionTier	GetTier(void) override;
	void			Inspect(CAnalysis* pcAnalysis) override;

protected:
	void			AddBodyFacts(size uiFirst, size uiEnd, CArrayInt* paiEnumBodies);
	void			Report(int32 iEnum, CArrayInt* paiBodies);
	bool			IsResultEnum(CCPPIndexSymbol* pcEnum);
	bool			IsOwnFile(const char* szEnumFile, const char* szFile);
	void			GetBaseName(const char* szFile, CChars* pszDest);
};


#endif // __ENUM_FACT_SCATTER_H__
