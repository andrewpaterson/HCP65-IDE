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
#include "BaseLib/FileUtil.h"
#include "BaseLib/StringHelper.h"
#include "BaseLib/TextFile.h"
#include "IndexLib/ClassQuery.h"
#include "IndexLib/MethodCallers.h"
#include "ChangedLines.h"
#include "Analysis.h"
#include "UndescribedMethod.h"


//////////////////////////////////////////////////////////////////////////
//
// A file's name, after its folders.
//
//////////////////////////////////////////////////////////////////////////
static const char* FindFileName(const char* szPath)
{
	const char*	szName;

	szName = szPath + strlen(szPath);
	while ((szName > szPath) && (szName[-1] != '/') && (szName[-1] != '\\'))
	{
		szName--;
	}
	return szName;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CUndescribedMethod::GetName(void)
{
	return "UndescribedMethod";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CUndescribedMethod::GetFinds(void)
{
	return "A call that gives a public method of a described class (one with a description, `Name.md` beside its "
		"`Name.h`, that the website makes the class's page from) its first caller from another class, while the "
		"description has no `### [`Class::Method`]` section for it: the methods other classes call are the ones "
		"a reader of the class's page looks for.  An override counts the calls of what it overrides; Init, Kill, "
		"Free, Class, Save, Load and constructors are left out.  Only in a run with changed lines, and only when "
		"every other class's call is on them.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CUndescribedMethod::GetDo(void)
{
	return "Describe the method in the class's description, under its own `###` heading.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EInspectionTier CUndescribedMethod::GetTier(void)
{
	return IT_Review;
}


//////////////////////////////////////////////////////////////////////////
//
// Each member function another class calls only on changed lines, and
// no other class's call elsewhere: if it is a public method of a
// described class that its description has no section for, a finding at
// each of those calls in an analysed file.  Nothing without changed
// lines.
//
//////////////////////////////////////////////////////////////////////////
void CUndescribedMethod::Inspect(CAnalysis* pcAnalysis)
{
	CChangedLines*		pcChanged;
	CCPPIndex*			pcIndex;
	CCPPIndexSymbol*	pcSymbol;
	SCPPIndexLocation*	psLocation;
	CArrayInt			aiFunctions;
	CArrayInt			aiCalls;
	CArrayInt			aiCallers;
	CChars				szDescription;
	CChars				szMessage;
	const char*			szFileName;
	const char*			szKey;
	size				i;
	size				j;
	size				k;
	int32				iClass;
	int32				iCaller;
	bool				bEarlier;

	pcChanged = pcAnalysis->GetChanged();
	if (pcChanged == NULL)
	{
		return;
	}
	pcIndex = pcAnalysis->GetIndex();
	for (i = 0; i < pcIndex->NumSymbols(); i++)
	{
		iClass = FindMethodClass(pcIndex, (int32)i);
		if ((iClass < 0) || ((size)pcIndex->FindSymbolIndex(pcIndex->GetSymbol(i)->mszKey.Text()) != i) || IsHouseMethod(pcIndex->GetSymbol(i)->mszKey.Text()))
		{
			continue;
		}

		//The other classes' calls, each a function's symbol << 16 | its location (few have more than 65535).
		aiFunctions.Init();
		GatherOverridden(pcIndex, (int32)i, &aiFunctions);
		aiCalls.Init();
		aiCallers.Init();
		bEarlier = false;
		for (j = 0; (j < aiFunctions.NumElements()) && !bEarlier; j++)
		{
			pcSymbol = pcIndex->GetSymbol(aiFunctions.GetValue(j));
			for (k = 0; (k < pcSymbol->NumLocations()) && !bEarlier; k++)
			{
				psLocation = pcSymbol->GetLocation(k);
				iCaller = (psLocation->uiUsage == CPPUT_Call) ? FindCallerClass(pcIndex, psLocation) : -1;
				if ((iCaller < 0) || (iCaller == iClass))
				{
					continue;
				}
				szFileName = pcIndex->GetFileName(psLocation->uiFile);
				bEarlier = !pcChanged->IsChanged(szFileName, psLocation->iLine);
				aiCalls.Add((int)((j << 16) | k));
				aiCallers.Add(iCaller);
			}
		}

		szDescription.Init();
		if (!bEarlier && (aiCalls.NumElements() > 0) && IsUndescribedPublic(pcIndex, (int32)i, iClass, &szDescription))
		{
			szKey = pcIndex->GetSymbol(i)->mszKey.Text();
			for (j = 0; j < aiCalls.NumElements(); j++)
			{
				psLocation = pcIndex->GetSymbol(aiFunctions.GetValue((size)aiCalls.GetValue(j) >> 16))->GetLocation((size)aiCalls.GetValue(j) & 0xFFFF);
				szFileName = pcIndex->GetFileName(psLocation->uiFile);
				if (!pcAnalysis->IsAnalysed(szFileName))
				{
					continue;
				}
				szMessage.Init();
				szMessage.AppendSubString(szKey, 0, (size)(strchr(szKey, '(') ? strchr(szKey, '(') - szKey : (ptrdiff_t)strlen(szKey)));
				szMessage.Append(" is called from another class (");
				szMessage.Append(pcIndex->GetSymbol(aiCallers.GetValue(j))->mszKey);
				szMessage.Append(") for the first time and its class's description, ");
				szMessage.Append(FindFileName(szDescription.Text()));
				szMessage.Append(", has no ### section for it: describe it there.");
				pcAnalysis->AddFinding(this, szFileName, psLocation->iLine, psLocation->iColumn, szMessage.Text());
				szMessage.Kill();
			}
		}
		szDescription.Kill();
		aiCallers.Kill();
		aiCalls.Kill();
		aiFunctions.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether iFunction is a public method of iClass, a described class
// (FindDescription), whose description has no ### section for it; the
// description in pszDescription.
//
//////////////////////////////////////////////////////////////////////////
bool CUndescribedMethod::IsUndescribedPublic(CCPPIndex* pcIndex, int32 iFunction, int32 iClass, CChars* pszDescription)
{
	CChars				szHeader;
	CTextFile			cFile;
	SCPPIndexLocation*	psClass;
	SCPPIndexLocation*	psMember;
	CCPPIndexSymbol*	pcFunction;
	bool				bResult;

	szHeader.Init();
	bResult = FindDescription(pcIndex, iClass, &szHeader, pszDescription) && !IsMethodDescribed(pcIndex, iFunction, pszDescription->Text());
	if (bResult)
	{
		pcFunction = pcIndex->GetSymbol(iFunction);
		psMember = pcFunction->GetDeclaration();
		if (psMember == NULL)
		{
			psMember = pcFunction->GetDefinition();
		}
		psClass = pcIndex->GetSymbol(iClass)->GetDefinition();
		cFile.Init();
		bResult = (psMember != NULL) && (psClass != NULL) && (psMember->uiFile == psClass->uiFile) && cFile.Read(szHeader.Text()) &&
				  (StringCompare(FindMemberAccess(cFile.Text(), psClass->iLine, psMember->iLine), "public") == 0);
		cFile.Kill();
	}
	szHeader.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether szDescription has a section for iFunction, or for an overload
// of it: a page names a method without its parameters, which the index
// keeps as one of the overloads.
//
//////////////////////////////////////////////////////////////////////////
bool CUndescribedMethod::IsMethodDescribed(CCPPIndex* pcIndex, int32 iFunction, const char* szDescription)
{
	const char*	szKey;
	const char*	szOther;
	const char*	szOpen;
	size		uiName;
	size		i;

	szKey = pcIndex->GetSymbol(iFunction)->mszKey.Text();
	szOpen = strchr(szKey, '(');
	uiName = szOpen ? (size)(szOpen - szKey) : strlen(szKey);
	for (i = 0; i < pcIndex->NumSymbols(); i++)
	{
		szOther = pcIndex->GetSymbol(i)->mszKey.Text();
		if ((strncmp(szOther, szKey, uiName) == 0) && ((szOther[uiName] == '(') || (szOther[uiName] == '\0')) && HasHeading(pcIndex, (int32)i, szDescription, "### [`"))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// A class's description: Name.md beside the Name.h that defines it, with
// a ## [`Class`] section; its header and description in pszHeader and
// pszDescription.
//
//////////////////////////////////////////////////////////////////////////
bool CUndescribedMethod::FindDescription(CCPPIndex* pcIndex, int32 iClass, CChars* pszHeader, CChars* pszDescription)
{
	SCPPIndexLocation*	psClass;

	psClass = pcIndex->GetSymbol(iClass)->GetDefinition();
	if (psClass == NULL)
	{
		return false;
	}
	pszHeader->Set(pcIndex->GetFileName(psClass->uiFile));
	if (!pszHeader->EndsWith(".h"))
	{
		return false;
	}
	pszDescription->Set(*pszHeader);
	pszDescription->RemoveFromEnd(2);
	pszDescription->Append(".md");
	return HasHeading(pcIndex, iClass, pszDescription->Text(), "## [`");
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a page's reference to iSymbol in szDescription is on a line
// starting szHeading.
//
//////////////////////////////////////////////////////////////////////////
bool CUndescribedMethod::HasHeading(CCPPIndex* pcIndex, int32 iSymbol, const char* szDescription, const char* szHeading)
{
	CCPPIndexSymbol*	pcSymbol;
	SCPPIndexLocation*	psLocation;
	CTextFile			cFile;
	size				i;
	size				uiLine;
	bool				bRead;
	bool				bFound;

	pcSymbol = pcIndex->GetSymbol(iSymbol);
	bRead = false;
	bFound = false;
	cFile.Init();
	for (i = 0; (i < pcSymbol->NumLocations()) && !bFound; i++)
	{
		psLocation = pcSymbol->GetLocation(i);
		if ((psLocation->uiUsage != CPPUT_Documentation) || (StringCompare(pcIndex->GetFileName(psLocation->uiFile), szDescription) != 0))
		{
			continue;
		}
		if (!bRead && !cFile.Read(szDescription))
		{
			break;
		}
		bRead = true;
		uiLine = CClassQuery::FindLine(cFile.Text(), psLocation->iLine);
		bFound = StringStartsWith(&cFile.Text()[uiLine], szHeading);
	}
	cFile.Kill();
	return bFound;
}

