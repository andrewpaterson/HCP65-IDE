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
#include "BaseLib/StringHelper.h"
#include "Analysis.h"
#include "ChangeHistory.h"
#include "ClassCohesion.h"
#include "CoChange.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CCoChange::GetName(void)
{
	return "CoChange";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CCoChange::GetFinds(void)
{
	return "Functions the last 1,000 commits of their repository changed together, 5 times or more and in half or "
		"more of the commits that changed the one changed less, when neither names the other: what they share (a "
		"list of options, of boards, of fields) is written in each.  Functions that start or end an object, or "
		"load or save it, are left out.  Each group is reported once.  It reads git's history, so it finds "
		"nothing outside a repository.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CCoChange::GetDo(void)
{
	return "Keep what they share in one place they all use: a table, or a function.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EInspectionTier CCoChange::GetTier(void)
{
	return IT_Review;
}


//////////////////////////////////////////////////////////////////////////
//
// The history, and a place for each of its functions' bodies.
//
//////////////////////////////////////////////////////////////////////////
void CCoChange::Start(void)
{
	size	i;

	mpcHistory = mpcAnalysis->GetHistory();
	mapsBodies.Init();
	if (mpcHistory == NULL)
	{
		return;
	}
	mapsBodies.Resize(mpcHistory->NumFunctions());
	for (i = 0; i < mapsBodies.NumElements(); i++)
	{
		*mapsBodies.Get(i) = NULL;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The body, if the history changed a function of its name: the first of
// overloads.
//
//////////////////////////////////////////////////////////////////////////
void CCoChange::InspectBody(void)
{
	int32	iFunction;

	if (mpcHistory == NULL)
	{
		return;
	}
	iFunction = mpcHistory->Find(mpsBody->szName.Text());
	if ((iFunction >= 0) && (*mapsBodies.Get((size)iFunction) == NULL))
	{
		*mapsBodies.Get((size)iFunction) = mpsBody;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The pairs changed together that don't name each other, joined into
// groups, each group reported.
//
//////////////////////////////////////////////////////////////////////////
void CCoChange::Stop(void)
{
	CArrayInt	aiParent;
	CArrayInt	aiPairs;
	CArrayInt	aiGroup;
	size		uiFirst;
	size		uiSecond;
	size		i;
	size		j;
	int32		iRoot;

	if (mpcHistory == NULL)
	{
		mapsBodies.Kill();
		return;
	}
	aiParent.Init();
	aiPairs.Init();
	for (i = 0; i < mpcHistory->NumFunctions(); i++)
	{
		aiParent.Add((int)i);
		aiPairs.Add(0);
	}
	for (i = 0; i < mpcHistory->NumPairs(); i++)
	{
		mpcHistory->GetPair(i, &uiFirst, &uiSecond);
		if (IsCoupled(uiFirst, uiSecond))
		{
			CClassCohesion::Union(&aiParent, (int32)uiFirst, (int32)uiSecond);
			aiPairs.SetValue(uiFirst, aiPairs.GetValue(uiFirst) + 1);
			aiPairs.SetValue(uiSecond, aiPairs.GetValue(uiSecond) + 1);
		}
	}
	aiGroup.Init();
	for (i = 0; i < aiParent.NumElements(); i++)
	{
		if ((aiPairs.GetValue(i) == 0) || (CClassCohesion::FindRoot(&aiParent, (int32)i) != (int32)i))
		{
			continue;
		}
		aiGroup.ReInit();
		for (j = 0; j < aiParent.NumElements(); j++)
		{
			iRoot = CClassCohesion::FindRoot(&aiParent, (int32)j);
			if ((aiPairs.GetValue(j) > 0) && (iRoot == (int32)i))
			{
				aiGroup.Add((int)j);
			}
		}
		Report(&aiGroup, &aiPairs);
	}
	aiGroup.Kill();
	aiPairs.Kill();
	aiParent.Kill();
	mapsBodies.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the history's functions uiFirst and uiSecond changed together
// often enough, both have analysed bodies, neither starts or ends an
// object, and neither names the other.
//
//////////////////////////////////////////////////////////////////////////
bool CCoChange::IsCoupled(size uiFirst, size uiSecond)
{
	SCPPIndexBody*	psFirst;
	SCPPIndexBody*	psSecond;
	const char*		szFirst;
	const char*		szSecond;
	int32			iTogether;
	int32			iFewer;

	iTogether = mpcHistory->GetTogether(uiFirst, uiSecond);
	iFewer = mpcHistory->GetChanges(uiFirst);
	if (mpcHistory->GetChanges(uiSecond) < iFewer)
	{
		iFewer = mpcHistory->GetChanges(uiSecond);
	}
	psFirst = *mapsBodies.Get(uiFirst);
	psSecond = *mapsBodies.Get(uiSecond);
	if ((iTogether < CO_CHANGE_FEWEST_TOGETHER) || (psFirst == NULL) || (psSecond == NULL) || (iTogether * 2 < iFewer))
	{
		return false;
	}
	szFirst = GetLocalName(mpcHistory->GetFunction(uiFirst));
	szSecond = GetLocalName(mpcHistory->GetFunction(uiSecond));
	if (CClassCohesion::IsLifecycleName(szFirst) || CClassCohesion::IsLifecycleName(szSecond))
	{
		return false;
	}
	return !Names(mpcBodies, psFirst, szSecond) && !Names(mpcBodies, psSecond, szFirst);
}


//////////////////////////////////////////////////////////////////////////
//
// A group, at the function in the most of its pairs, naming the others
// with the commits that changed each with it.
//
//////////////////////////////////////////////////////////////////////////
void CCoChange::Report(CArrayInt* paiGroup, CArrayInt* paiPairs)
{
	SCPPIndexBody*	psBody;
	SCPPIndexBody*	psOther;
	CChars			szMessage;
	size			uiAt;
	size			uiFunction;
	size			uiListed;
	size			i;

	uiAt = (size)paiGroup->GetValue(0);
	for (i = 1; i < paiGroup->NumElements(); i++)
	{
		uiFunction = (size)paiGroup->GetValue(i);
		if (paiPairs->GetValue(uiFunction) > paiPairs->GetValue(uiAt))
		{
			uiAt = uiFunction;
		}
	}
	psBody = *mapsBodies.Get(uiAt);
	szMessage.Init(mpcHistory->GetFunction(uiAt));
	szMessage.Append(" changed in the same commits as ");
	uiListed = 0;
	for (i = 0; i < paiGroup->NumElements(); i++)
	{
		uiFunction = (size)paiGroup->GetValue(i);
		if ((uiFunction == uiAt) || (uiListed == CO_CHANGE_MOST_LISTED))
		{
			continue;
		}
		psOther = *mapsBodies.Get(uiFunction);
		szMessage.Append((uiListed > 0) ? ", " : "");
		CAnalysis::AppendPlace(mpcHistory->GetFunction(uiFunction), mpcIndex->GetFileName(psOther->uiFile), psOther->iLine, &szMessage);
		szMessage.Append(' ');
		szMessage.Append(mpcHistory->GetTogether(uiAt, uiFunction));
		szMessage.Append((uiListed == 0) ? " times" : "");
		uiListed++;
	}
	CAnalysis::AppendOtherPlaces(paiGroup->NumElements() - 1 - uiListed, &szMessage);
	szMessage.Append(", of the ");
	szMessage.Append(mpcHistory->GetChanges(uiAt));
	szMessage.Append(" commits that changed it, and they don't call each other: what they share is written in each.  Keep it in one place they all use (a table, a function).");
	mpcAnalysis->AddBodyFinding(this, psBody, psBody->iLine, psBody->iColumn, szMessage.Text());
	szMessage.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether psBody has a token szName: a call to it, or its address taken.
//
//////////////////////////////////////////////////////////////////////////
bool CCoChange::Names(CCPPIndexBodies* pcBodies, SCPPIndexBody* psBody, const char* szName)
{
	size	i;

	for (i = 0; i < psBody->maiTokens.NumElements(); i++)
	{
		if (StringCompare(pcBodies->GetTokenText(psBody, (int32)i), szName) == 0)
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// szName's own name, after its last "::".
//
//////////////////////////////////////////////////////////////////////////
const char* CCoChange::GetLocalName(const char* szName)
{
	const char*	szScope;

	szScope = strrchr(szName, ':');
	return (szScope != NULL) ? szScope + 1 : szName;
}

