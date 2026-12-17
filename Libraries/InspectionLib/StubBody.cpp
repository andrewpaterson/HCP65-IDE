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
#include <string.h>
#include "BaseLib/Chars.h"
#include "BaseLib/StringHelper.h"
#include "CppCompilerLib/CPPIndex.h"
#include "Analysis.h"
#include "StubBody.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CStubBody::GetName(void)
{
	return "StubBody";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EInspectionTier CStubBody::GetTier(void)
{
	return IT_Review;
}


//////////////////////////////////////////////////////////////////////////
//
// The bodies, with the functions by their names (FindBodyFunctions).
//
//////////////////////////////////////////////////////////////////////////
void CStubBody::Inspect(CAnalysis* pcAnalysis)
{
	mcFunctions.Init();
	CAnalysis::FindBodyFunctions(pcAnalysis->GetIndex(), &mcFunctions);
	CBodyPattern::Inspect(pcAnalysis);
	mcFunctions.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// { } or { return constant; }, its function's shape free.
//
//////////////////////////////////////////////////////////////////////////
void CStubBody::InspectBody(void)
{
	int32		iSymbol;
	CChars		szMessage;

	if (!Is(0, "{") || !((miTokens == 2) || ((miTokens == 5) && Is(1, "return") && IsLiteral(2) && !IsString(2) && Is(3, ";"))) || IsSpecial())
	{
		return;
	}
	iSymbol = mcFunctions.Get(mpsBody->szName.Text(), -1);
	if ((iSymbol < 0) || IsShapeFixed(mpcAnalysis->GetIndex()->GetSymbol((size)iSymbol)))
	{
		return;
	}
	if (miTokens == 2)
	{
		szMessage.Init("This function's body is empty: a placeholder.");
	}
	else
	{
		szMessage.Init("This function only returns ");
		szMessage.Append(Text(2));
		szMessage.Append(": a placeholder.");
	}
	szMessage.Append("  Write it, or delete it and its calls.");
	ReportBody(szMessage.Text());
	szMessage.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the function is a constructor, a destructor, an operator, or an
// Init or a Kill: an object's start and end, which the house writes for
// every class, empty or not.
//
//////////////////////////////////////////////////////////////////////////
bool CStubBody::IsSpecial(void)
{
	const char*	szName;
	const char*	szFull;
	size		uiLength;

	szName = GetFunctionName();
	szFull = mpsBody->szName.Text();
	if ((szName[0] == '~') || StringStartsWith(szName, "operator") || (StringCompare(szName, "Init") == 0) || (StringCompare(szName, "Kill") == 0))
	{
		return true;
	}
	uiLength = strlen(szName);
	if ((size)(szName - szFull) < uiLength + 2)
	{
		return false;
	}
	return (memcmp(szName - 2 - uiLength, szName, uiLength) == 0) && ((szName - 2 - uiLength == szFull) || (szName[-3 - (int)uiLength] == ':'));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether something else decides the function's shape: it is virtual,
// overrides or is overridden, or its address is taken.
//
//////////////////////////////////////////////////////////////////////////
bool CStubBody::IsShapeFixed(CCPPIndexSymbol* pcFunction)
{
	SCPPIndexLocation*	psLocation;
	CArrayInt			aiOverrides;
	bool				bOverrides;
	size				i;

	if (pcFunction->mbVirtual)
	{
		return true;
	}
	for (i = 0; i < pcFunction->NumLocations(); i++)
	{
		psLocation = pcFunction->GetLocation(i);
		if ((psLocation->uiRole == CPPIR_Reference) && (psLocation->uiUsage != CPPUT_Call) && (psLocation->uiUsage != CPPUT_Documentation))
		{
			return true;
		}
	}
	aiOverrides.Init();
	bOverrides = mpcAnalysis->GetIndex()->FindOverrides(pcFunction, &aiOverrides);
	aiOverrides.Kill();
	return bOverrides;
}

