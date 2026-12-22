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
#include "LargeClass.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CLargeClass::GetName(void)
{
	return "LargeClass";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CLargeClass::GetFinds(void)
{
	return "A class with 80 member functions or more defined in the analysed code: a class of many jobs.  The "
		"finding says too how many of them only forward to one field (their whole body calls a member of it), "
		"when five or more do: a job the class could hand out whole.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CLargeClass::GetDo(void)
{
	return "Split it by its jobs, each a class it holds (Extract Class).";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EInspectionTier CLargeClass::GetTier(void)
{
	return IT_Review;
}


//////////////////////////////////////////////////////////////////////////
//
// The class, if it has LARGE_CLASS_FEWEST_MEMBERS bodies or more, at its
// declaration.
//
//////////////////////////////////////////////////////////////////////////
void CLargeClass::InspectClass(SClassBodies* psClass)
{
	CChars	szMessage;

	if (psClass->NumBodies() < LARGE_CLASS_FEWEST_MEMBERS)
	{
		return;
	}
	szMessage.Init(psClass->szClass.Text());
	szMessage.Append(" has ");
	szMessage.Append((int32)psClass->NumBodies());
	szMessage.Append(" member functions: a class of many jobs, each harder to find and to change alone.");
	AppendForwards(psClass, &szMessage);
	szMessage.Append("  Split it by its jobs, each a class it holds (Extract Class).");
	CClassBodies::AddFinding(mpcAnalysis, this, psClass, szMessage.Text());
	szMessage.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// "  8 of them only forward to mpcMain (IsFill, ...)." for the field the
// most members forward to, when LARGE_CLASS_FEWEST_FORWARDS or more do.
//
//////////////////////////////////////////////////////////////////////////
void CLargeClass::AppendForwards(SClassBodies* psClass, CChars* pszDest)
{
	CArrayInt		aiFields;
	CArrayInt		aiCounts;
	size			i;
	size			uiFound;
	size			uiBest;
	size			uiNamed;
	int32			iField;
	SCPPIndexBody*	psBody;

	aiFields.Init();
	aiCounts.Init();
	for (i = 0; i < psClass->NumBodies(); i++)
	{
		iField = FindForwardedField(psClass->GetBody(i));
		if (iField < 0)
		{
			continue;
		}
		uiFound = aiFields.Find(iField);
		if (uiFound == ARRAY_ELEMENT_NOT_FOUND)
		{
			aiFields.Add(iField);
			aiCounts.Add(1);
		}
		else
		{
			(*aiCounts.Get(uiFound))++;
		}
	}
	uiBest = ARRAY_ELEMENT_NOT_FOUND;
	for (i = 0; i < aiCounts.NumElements(); i++)
	{
		if ((aiCounts.GetValue(i) >= LARGE_CLASS_FEWEST_FORWARDS) && ((uiBest == ARRAY_ELEMENT_NOT_FOUND) || (aiCounts.GetValue(i) > aiCounts.GetValue(uiBest))))
		{
			uiBest = i;
		}
	}
	if (uiBest != ARRAY_ELEMENT_NOT_FOUND)
	{
		pszDest->Append("  ");
		pszDest->Append(aiCounts.GetValue(uiBest));
		pszDest->Append(" of them only forward to ");
		pszDest->Append(mpcBodies->GetText(aiFields.GetValue(uiBest)));
		pszDest->Append(" (");
		uiNamed = 0;
		for (i = 0; i < psClass->NumBodies(); i++)
		{
			psBody = psClass->GetBody(i);
			if (FindForwardedField(psBody) != aiFields.GetValue(uiBest))
			{
				continue;
			}
			if (uiNamed == LARGE_CLASS_NAMED_FORWARDS)
			{
				pszDest->Append(", ...");
				break;
			}
			if (uiNamed > 0)
			{
				pszDest->Append(", ");
			}
			pszDest->Append(CClassBodies::GetLocalName(psBody));
			uiNamed++;
		}
		pszDest->Append("): a job it could hand out whole.");
	}
	aiCounts.Kill();
	aiFields.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The field (its token) a body only forwards to: its whole body is
// "{ field->Member(...); }", "." for "->" and a return before it allowed.
// -1 if it does more.
//
//////////////////////////////////////////////////////////////////////////
int32 CLargeClass::FindForwardedField(SCPPIndexBody* psBody)
{
	size	uiTokens;
	size	uiAt;
	size	i;
	int32	iDepth;
	int32	iField;

	uiTokens = psBody->maiTokens.NumElements();
	uiAt = 1;
	if ((uiAt < uiTokens) && (StringCompare(mpcBodies->GetText(psBody->maiTokens.GetValue(uiAt)), "return") == 0))
	{
		uiAt++;
	}
	if (uiAt + 4 >= uiTokens)
	{
		return -1;
	}
	iField = psBody->maiTokens.GetValue(uiAt);
	if (((iField & CPP_BODY_TOKEN_KIND_MASK) != CPPBT_Fixed) || !CAnalysis::IsFieldName(mpcBodies->GetText(iField)))
	{
		return -1;
	}
	if (((StringCompare(mpcBodies->GetText(psBody->maiTokens.GetValue(uiAt + 1)), "->") != 0) && (StringCompare(mpcBodies->GetText(psBody->maiTokens.GetValue(uiAt + 1)), ".") != 0)) ||
		(StringCompare(mpcBodies->GetText(psBody->maiTokens.GetValue(uiAt + 3)), "(") != 0))
	{
		return -1;
	}
	iDepth = 0;
	for (i = uiAt + 3; i < uiTokens; i++)
	{
		if (StringCompare(mpcBodies->GetText(psBody->maiTokens.GetValue(i)), "(") == 0)
		{
			iDepth++;
		}
		else if (StringCompare(mpcBodies->GetText(psBody->maiTokens.GetValue(i)), ")") == 0)
		{
			iDepth--;
			if (iDepth == 0)
			{
				break;
			}
		}
	}
	return (i + 3 == uiTokens) && (StringCompare(mpcBodies->GetText(psBody->maiTokens.GetValue(i + 1)), ";") == 0) ? iField : -1;
}
