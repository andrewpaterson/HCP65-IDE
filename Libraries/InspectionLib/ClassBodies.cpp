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
#include "BaseLib/MapStringInt.h"
#include "Analysis.h"
#include "ClassBodies.h"


//////////////////////////////////////////////////////////////////////////
//
// Each analysed body's class, its bodies gathered in order.
//
//////////////////////////////////////////////////////////////////////////
void CClassBodies::Init(CAnalysis* pcAnalysis)
{
	CCPPIndex*			pcIndex;
	CCPPIndexBodies*	pcBodies;
	SCPPIndexBody*		psBody;
	CCPPIndexSymbol*	pcClass;
	SClassBodies*		psClass;
	CMapStringInt		cClasses;
	CChars				szClass;
	size				i;
	int					iScope;
	int32				iClass;

	masClasses.Init();
	cClasses.Init();
	//noinspection RepeatedExpression: the index and its bodies, as each walk over the bodies starts.
	pcIndex = pcAnalysis->GetIndex();
	pcBodies = pcIndex->GetBodies();
	for (i = 0; i < pcBodies->NumBodies(); i++)
	{
		psBody = pcBodies->GetBody(i);
		iScope = (int)psBody->szName.FindFromEnd("::");
		if ((iScope <= 0) || !pcAnalysis->IsAnalysedBody(psBody))
		{
			continue;
		}
		szClass.Init(psBody->szName.Text(), 0, (size)iScope);
		iClass = cClasses.Get(szClass.Text(), -1);
		if (iClass == -1)
		{
			pcClass = pcIndex->FindSymbol(szClass.Text());
			if ((pcClass != NULL) && IsCPPClassKind(pcClass->meKind))
			{
				iClass = (int32)masClasses.NumElements();
				psClass = masClasses.Add();
				psClass->pcClass = pcClass;
				psClass->szClass.Init(szClass);
				psClass->aiBodies.Init();
				psClass->pcBodies = pcBodies;
			}
			else
			{
				iClass = -2;
			}
			cClasses.Put(szClass.Text(), iClass);
		}
		if (iClass >= 0)
		{
			masClasses.Get((size)iClass)->aiBodies.Add((int)i);
		}
		szClass.Kill();
	}
	cClasses.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CClassBodies::Kill(void)
{
	size	i;

	for (i = 0; i < masClasses.NumElements(); i++)
	{
		masClasses.Get(i)->szClass.Kill();
		masClasses.Get(i)->aiBodies.Kill();
	}
	masClasses.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CClassBodies::NumClasses(void)
{
	return masClasses.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SClassBodies* CClassBodies::GetClass(size uiIndex)
{
	return masClasses.Get(uiIndex);
}


//////////////////////////////////////////////////////////////////////////
//
// A body's own name, without its class's: "Run" for "CApp::Run".
//
//////////////////////////////////////////////////////////////////////////
const char* CClassBodies::GetLocalName(SCPPIndexBody* psBody)
{
	const char*	szColon;

	szColon = strrchr(psBody->szName.Text(), ':');
	return (szColon != NULL) ? szColon + 1 : psBody->szName.Text();
}


//////////////////////////////////////////////////////////////////////////
//
// A class's finding, at its declaration if the analysed code has it, else
// at its first body's definition.
//
//////////////////////////////////////////////////////////////////////////
void CClassBodies::AddFinding(CAnalysis* pcAnalysis, CInspection* pcInspection, SClassBodies* psClass, const char* szMessage)
{
	SCPPIndexLocation*	psPlace;
	SCPPIndexBody*		psBody;

	psPlace = pcAnalysis->GetAnalysedDeclaredPlace(psClass->pcClass);
	if (psPlace != NULL)
	{
		pcAnalysis->AddPlaceFinding(pcInspection, psPlace, szMessage);
		return;
	}
	psBody = psClass->GetBody(0);
	pcAnalysis->AddBodyFinding(pcInspection, psBody, psBody->iLine, psBody->iColumn, szMessage);
}
