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
#include "BaseLib/Chars.h"
#include "BaseLib/StringHelper.h"
#include "Analysis.h"
#include "FeatureEnvy.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SFeatureEnvyUses::Init(void)
{
	aiOwn.Init();
	aiProviders.Init();
	aiForeign.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SFeatureEnvyUses::Kill(void)
{
	aiForeign.Kill();
	aiProviders.Kill();
	aiOwn.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The fields of the object named iProvider that are used.
//
//////////////////////////////////////////////////////////////////////////
size SFeatureEnvyUses::CountProvided(int32 iProvider)
{
	size	uiCount;
	size	i;

	uiCount = 0;
	for (i = 0; i < aiProviders.NumElements(); i++)
	{
		if (aiProviders.GetValue(i) == iProvider)
		{
			uiCount++;
		}
	}
	return uiCount;
}


//////////////////////////////////////////////////////////////////////////
//
// The other objects whose fields are used.
//
//////////////////////////////////////////////////////////////////////////
size SFeatureEnvyUses::CountProviders(void)
{
	CArrayInt	aiDistinct;
	size		uiCount;
	size		i;

	aiDistinct.Init();
	for (i = 0; i < aiProviders.NumElements(); i++)
	{
		aiDistinct.AddIfUnique(aiProviders.GetValue(i));
	}
	uiCount = aiDistinct.NumElements();
	aiDistinct.Kill();
	return uiCount;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CFeatureEnvy::GetName(void)
{
	return "FeatureEnvy";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CFeatureEnvy::GetFinds(void)
{
	return "A member function that uses 5 or more fields of one other object, under a third of its fields its own "
		"class's, and no more than 3 other objects' (Lanza and Marinescu's Feature Envy).  Only the house's "
		"fields (`#!text mszName`) count: a struct's plain members are data.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CFeatureEnvy::GetDo(void)
{
	return "Move the function, or the part using the other object's fields, to that object's class (Move Method, "
		"Extract Method).";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EInspectionTier CFeatureEnvy::GetTier(void)
{
	return IT_Review;
}


//////////////////////////////////////////////////////////////////////////
//
// Each class's fields, by name.
//
//////////////////////////////////////////////////////////////////////////
void CFeatureEnvy::Start(void)
{
	mcFields.Init(mpcAnalysis->GetIndex());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFeatureEnvy::Stop(void)
{
	mcFields.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The class's functions that use another object's fields more than their
// own.
//
//////////////////////////////////////////////////////////////////////////
void CFeatureEnvy::InspectClass(SClassBodies* psClass)
{
	CHashSetString<>	cOwnNames;
	SFeatureEnvyUses	sUses;
	SCPPIndexBody*		psBody;
	size				uiForeign;
	size				i;
	size				j;

	cOwnNames.Init();
	AddOwnNames(psClass, &cOwnNames);
	for (i = 0; i < psClass->NumBodies(); i++)
	{
		psBody = psClass->GetBody(i);
		sUses.Init();
		FindUses(psBody, &cOwnNames, &sUses);
		uiForeign = 0;
		for (j = 0; j < sUses.aiProviders.NumElements(); j++)
		{
			uiForeign = Max(uiForeign, sUses.CountProvided(sUses.aiProviders.GetValue(j)));
		}
		if ((uiForeign >= FEATURE_ENVY_FEWEST_FOREIGN) && (sUses.aiOwn.NumElements() * 3 < sUses.aiOwn.NumElements() + sUses.aiForeign.NumElements()) && (sUses.CountProviders() <= FEATURE_ENVY_MOST_PROVIDERS))
		{
			Report(psClass, psBody, &sUses);
		}
		sUses.Kill();
	}
	cOwnNames.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The names of the class's own fields.
//
//////////////////////////////////////////////////////////////////////////
void CFeatureEnvy::AddOwnNames(SClassBodies* psClass, CHashSetString<>* pcDest)
{
	CCPPIndex*	pcIndex;
	int			iField;

	pcIndex = mpcAnalysis->GetIndex();
	for (iField = mcFields.GetFirst(psClass->szClass.Text()); iField != -1; iField = mcFields.GetNext(iField))
	{
		pcDest->FindOrAddIndex(CAnalysis::GetLocalName(pcIndex->GetSymbol((size)iField)));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The distinct fields psBody uses: its own (named alone, through this,
// or one of its class's through another object) and each other object's,
// by the name before the -> or . (a local, a parameter or a field).
//
//////////////////////////////////////////////////////////////////////////
void CFeatureEnvy::FindUses(SCPPIndexBody* psBody, CHashSetString<>* pcOwnNames, SFeatureEnvyUses* psDest)
{
	const char*	szBefore;
	const char*	szText;
	int32		iToken;
	int32		iProvider;
	size		i;
	size		j;
	bool		bFound;

	for (i = 0; i < psBody->maiTokens.NumElements(); i++)
	{
		iToken = psBody->maiTokens.GetValue(i);
		szText = mpcBodies->GetText(iToken);
		if (((iToken & CPP_BODY_TOKEN_KIND_MASK) != CPPBT_Fixed) || !CAnalysis::IsFieldName(szText))
		{
			continue;
		}
		szBefore = (i > 0) ? mpcBodies->GetText(psBody->maiTokens.GetValue(i - 1)) : "";
		if (((StringCompare(szBefore, "->") != 0) && (StringCompare(szBefore, ".") != 0)) || (i < 2) || pcOwnNames->HasKey(szText))
		{
			psDest->aiOwn.AddIfUnique(iToken);
			continue;
		}
		iProvider = psBody->maiTokens.GetValue(i - 2);
		if (StringCompare(mpcBodies->GetText(iProvider), "this") == 0)
		{
			psDest->aiOwn.AddIfUnique(iToken);
			continue;
		}
		if (!IsAsciiNameStart(mpcBodies->GetText(iProvider)[0]))
		{
			continue;
		}
		bFound = false;
		for (j = 0; (j < psDest->aiForeign.NumElements()) && !bFound; j++)
		{
			bFound = (psDest->aiForeign.GetValue(j) == iToken) && (psDest->aiProviders.GetValue(j) == iProvider);
		}
		if (!bFound)
		{
			psDest->aiProviders.Add(iProvider);
			psDest->aiForeign.Add(iToken);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// psBody, naming the object whose fields it uses most.
//
//////////////////////////////////////////////////////////////////////////
void CFeatureEnvy::Report(SClassBodies* psClass, SCPPIndexBody* psBody, SFeatureEnvyUses* psUses)
{
	CChars	szMessage;
	int32	iProvider;
	size	uiMost;
	size	i;

	iProvider = psUses->aiProviders.GetValue(0);
	uiMost = 0;
	for (i = 0; i < psUses->aiProviders.NumElements(); i++)
	{
		if (psUses->CountProvided(psUses->aiProviders.GetValue(i)) > uiMost)
		{
			iProvider = psUses->aiProviders.GetValue(i);
			uiMost = psUses->CountProvided(iProvider);
		}
	}
	szMessage.Init(psBody->szName.Text());
	szMessage.Append(" uses ");
	szMessage.Append((int)uiMost);
	szMessage.AppendList(" fields of ", mpcBodies->GetText(iProvider), " and ", NULL);
	szMessage.Append((int)psUses->aiOwn.NumElements());
	szMessage.AppendList(" of ", psClass->szClass.Text(), "'s: the work is that object's class's.  Move it there, or the part that uses them (Move Method, Extract Method).", NULL);
	mpcAnalysis->AddBodyFinding(this, psBody, psBody->iLine, psBody->iColumn, szMessage.Text());
	szMessage.Kill();
}

