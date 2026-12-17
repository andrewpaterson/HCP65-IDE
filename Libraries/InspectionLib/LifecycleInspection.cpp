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
#include "CppCompilerLib/CPPNameCharacters.h"
#include "CppCompilerLib/CPPSymbol.h"
#include "Analysis.h"
#include "LifecycleInspection.h"


//////////////////////////////////////////////////////////////////////////
//
// Each analysed class with an Init body, given to InspectClass with its
// Init and Kill bodies found.
//
//////////////////////////////////////////////////////////////////////////
void CLifecycleInspection::Inspect(CAnalysis* pcAnalysis)
{
	CClassBodies	cClasses;
	const char*		szName;
	size			i;
	size			j;

	mpcAnalysis = pcAnalysis;
	mpcIndex = pcAnalysis->GetIndex();
	mpcBodies = mpcIndex->GetBodies();
	mcLines.Init();
	maiInits.Init();
	maiKills.Init();
	Start();
	cClasses.Init(pcAnalysis);
	for (i = 0; i < cClasses.NumClasses(); i++)
	{
		mpsClass = cClasses.GetClass(i);
		maiInits.ReInit();
		maiKills.ReInit();
		for (j = 0; j < mpsClass->NumBodies(); j++)
		{
			szName = CClassBodies::GetLocalName(mpsClass->GetBody(j));
			if (StringCompare(szName, "Init") == 0)
			{
				maiInits.Add((int)j);
			}
			else if (StringCompare(szName, "Kill") == 0)
			{
				maiKills.Add((int)j);
			}
		}
		if (maiInits.NumElements() > 0)
		{
			InspectClass();
		}
	}
	cClasses.Kill();
	Stop();
	maiKills.Kill();
	maiInits.Kill();
	mcLines.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Before the classes, for a check's own tables.
//
//////////////////////////////////////////////////////////////////////////
void CLifecycleInspection::Start(void)
{
}


//////////////////////////////////////////////////////////////////////////
//
// After the classes.
//
//////////////////////////////////////////////////////////////////////////
void CLifecycleInspection::Stop(void)
{
}


//////////////////////////////////////////////////////////////////////////
//
// The class's bodies paiStarts names and those of its own member
// functions they call, at any depth (by name, so every overload of a name
// called): a call is a name followed by ( that isn't after . or ->.
//
//////////////////////////////////////////////////////////////////////////
void CLifecycleInspection::FindReached(CArrayInt* paiStarts, CArrayInt* paiDest)
{
	SCPPIndexBody*	psBody;
	const char*		szText;
	const char*		szBefore;
	size			uiDone;
	size			j;
	int32			i;

	paiDest->Copy(paiStarts);
	for (uiDone = 0; uiDone < paiDest->NumElements(); uiDone++)
	{
		psBody = GetListedBody(paiDest, uiDone);
		for (i = 1; i + 1 < (int32)psBody->maiTokens.NumElements(); i++)
		{
			szBefore = mpcBodies->GetTokenText(psBody, i - 1);
			if ((StringCompare(mpcBodies->GetTokenText(psBody, i + 1), "(") != 0) || (StringCompare(szBefore, ".") == 0) || (StringCompare(szBefore, "->") == 0))
			{
				continue;
			}
			szText = mpcBodies->GetTokenText(psBody, i);
			for (j = 0; j < mpsClass->NumBodies(); j++)
			{
				if (StringCompare(CClassBodies::GetLocalName(mpsClass->GetBody(j)), szText) == 0)
				{
					paiDest->AddIfUnique((int)j);
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The names of the class's fields the bodies paiBodies (as SClassBodies
// numbers them) name, put in pcDest.
//
//////////////////////////////////////////////////////////////////////////
void CLifecycleInspection::AddNames(CArrayInt* paiBodies, CMapStringInt* pcDest)
{
	SCPPIndexBody*	psBody;
	const char*		szText;
	size			j;
	int32			i;

	for (j = 0; j < paiBodies->NumElements(); j++)
	{
		psBody = GetListedBody(paiBodies, j);
		for (i = 0; i < (int32)psBody->maiTokens.NumElements(); i++)
		{
			szText = mpcBodies->GetTokenText(psBody, i);
			if ((pcDest->Get(szText, 0) == 0) && (FindField(szText) != NULL))
			{
				pcDest->Put(szText, 1);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The class's field named szName, NULL if it has none.
//
//////////////////////////////////////////////////////////////////////////
CCPPIndexSymbol* CLifecycleInspection::FindField(const char* szName)
{
	CCPPIndexSymbol*	pcField;
	int					iField;

	if (!IsCPPNameStart(szName[0]))
	{
		return NULL;
	}
	iField = CAnalysis::FindScopedSymbolIndex(mpcIndex, mpsClass->szClass.Text(), mpsClass->szClass.Length(), szName);
	pcField = (iField >= 0) ? mpcIndex->GetSymbol((size)iField) : NULL;
	return ((pcField != NULL) && (pcField->meKind == CPPSK_Field)) ? pcField : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The class's field at iToken if szCall is called on it there:
// "mcList . Init (", not after . or -> (another object's field).
//
//////////////////////////////////////////////////////////////////////////
CCPPIndexSymbol* CLifecycleInspection::FindFieldCall(SCPPIndexBody* psBody, int32 iToken, const char* szCall)
{
	const char*	szBefore;

	if ((StringCompare(mpcBodies->GetTokenText(psBody, iToken + 1), ".") != 0) || (StringCompare(mpcBodies->GetTokenText(psBody, iToken + 2), szCall) != 0) || (StringCompare(mpcBodies->GetTokenText(psBody, iToken + 3), "(") != 0))
	{
		return NULL;
	}
	szBefore = mpcBodies->GetTokenText(psBody, iToken - 1);
	if ((StringCompare(szBefore, ".") == 0) || (StringCompare(szBefore, "->") == 0))
	{
		return NULL;
	}
	return FindField(mpcBodies->GetTokenText(psBody, iToken));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether iToken's statement is one of the body's own block, not inside an
// if, a loop or another block: what runs every time the function does.
//
//////////////////////////////////////////////////////////////////////////
bool CLifecycleInspection::IsTopStatement(SCPPIndexBody* psBody, int32 iToken)
{
	SCPPIndexStatement*	psStatement;

	psStatement = CAnalysis::FindInnermostStatement(psBody, iToken);
	return (psStatement != NULL) && (psStatement->iBlock == 0);
}


//////////////////////////////////////////////////////////////////////////
//
// The body paiBodies lists at uiIndex, as SClassBodies numbers them.
//
//////////////////////////////////////////////////////////////////////////
SCPPIndexBody* CLifecycleInspection::GetListedBody(CArrayInt* paiBodies, size uiIndex)
{
	return mpsClass->GetBody((size)paiBodies->GetValue(uiIndex));
}


//////////////////////////////////////////////////////////////////////////
//
// The class's name, for the messages.
//
//////////////////////////////////////////////////////////////////////////
const char* CLifecycleInspection::GetClassName(void)
{
	return mpsClass->szClass.Text();
}

