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
#include "BaseLib/MapStringInt.h"
#include "BaseLib/TextNavigation.h"
#include "CppCompilerLib/CPPSymbol.h"
#include "Analysis.h"
#include "VariableTypes.h"


//////////////////////////////////////////////////////////////////////////
//
// A field's or local's uses, as CAnalysis::GetUses has them, but that one
// whose only reads are in its class's Class() is ANALYSIS_USE_LISTED and
// not read: FindReports leaves it out unless it is a Ptr.
//
//////////////////////////////////////////////////////////////////////////
int CVariableTypes::GetUses(CCPPIndex* pcIndex, CCPPIndexSymbol* pcVariable)
{
	CChars		szClassFunction;
	const char*	szKey;
	const char*	szName;
	int			iClassFunction;
	int			iUses;

	iUses = CAnalysis::GetUses(pcVariable, -1);
	szKey = pcVariable->mszKey.Text();
	szName = CAnalysis::GetLocalName(pcVariable);
	if (!(iUses & ANALYSIS_USE_READ) || (pcVariable->meKind != CPPSK_Field) || (szName < &szKey[2]))
	{
		return iUses;
	}
	szClassFunction.Init(szKey, 0, (size)(szName - szKey));
	szClassFunction.Append("Class()");
	iClassFunction = pcIndex->FindSymbolIndex(szClassFunction.Text());
	szClassFunction.Kill();
	if ((iClassFunction >= 0) && !(CAnalysis::GetUses(pcVariable, iClassFunction) & ANALYSIS_USE_READ))
	{
		iUses = (iUses & ~ANALYSIS_USE_READ) | ANALYSIS_USE_LISTED;
	}
	return iUses;
}


//////////////////////////////////////////////////////////////////////////
//
// How each of paiVariables (symbols of the index: fields and locals) is
// reported, an EVariableReport in its place in paiDest.  paiUses are their
// uses (GetUses): a reference nothing writes does nothing,
// unless it keeps an object with a destructor until its scope ends.  A
// function is always reported.
//
//////////////////////////////////////////////////////////////////////////
void CVariableTypes::FindReports(CCPPIndex* pcIndex, CSourceLines* pcLines, CArrayInt* paiVariables, CArrayInt* paiUses, CArrayInt* paiDest)
{
	CArrayInt			aiClasses;
	CArrayChars*		paszLines;
	CCPPIndexSymbol*	pcVariable;
	CCPPIndexSymbol*	pcClass;
	SCPPIndexLocation*	psDeclaration;
	const char*			szLine;
	size				i;
	bool				bIndirect;
	bool				bReference;
	bool				bVolatile;
	bool				bDestructor;
	bool				bLeftOut;

	aiClasses.Init();
	FindClasses(pcIndex, paiVariables, &aiClasses);
	for (i = 0; i < paiVariables->NumElements(); i++)
	{
		pcVariable = pcIndex->GetSymbol((size)paiVariables->GetValue(i));
		if (IsCPPFunctionKind(pcVariable->meKind))
		{
			//UnusedPrivateMember's: what comes before its name is what it returns.
			paiDest->Add(VR_Report);
			continue;
		}
		psDeclaration = pcVariable->GetDeclarationOrDefinition();
		bIndirect = false;
		bReference = false;
		bVolatile = false;
		szLine = pcLines->GetPlaceLine(pcIndex, psDeclaration);
		if ((szLine != NULL) && (psDeclaration->iColumn >= 0) && ((size)psDeclaration->iColumn <= strlen(szLine)))
		{
			ReadDeclarator(szLine, (size)psDeclaration->iColumn, &bIndirect, &bReference, &bVolatile);
		}
		pcClass = (aiClasses.GetValue(i) >= 0) ? pcIndex->GetSymbol((size)aiClasses.GetValue(i)) : NULL;
		bDestructor = (pcClass != NULL) && HasDestructor(pcIndex, pcClass);
		if (bDestructor && !bIndirect && !bVolatile && (pcVariable->mszKey.Text()[0] != '@') && pcClass->mszKey.Equals("Ptr"))
		{
			paiDest->Add(VR_NoFix);
			continue;
		}
		bLeftOut = (paiUses->GetValue(i) & ANALYSIS_USE_LISTED) || bVolatile || (bReference && ((paiUses->GetValue(i) & ANALYSIS_USE_WRITE) || bDestructor)) || (!bIndirect && bDestructor);
		if (!bLeftOut && (szLine != NULL) && (pcVariable->meKind == CPPSK_Field))
		{
			paszLines = pcLines->Get(pcIndex->GetFileName(psDeclaration->uiFile));
			bLeftOut = (paszLines != NULL) && IsInUnion(paszLines, psDeclaration->iLine, psDeclaration->iColumn);
		}
		paiDest->Add(bLeftOut ? VR_LeftOut : VR_Report);
	}
	aiClasses.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Ends the message of a field nothing reads (iUses, CAnalysis::GetUses)
// with what to do about it, and returns the fix that does it.  bFix is
// false for one a person has to look at, a Ptr (VR_NoFix): it has none.
//
//////////////////////////////////////////////////////////////////////////
EInspectionFix CVariableTypes::AppendRemedy(int iUses, bool bFix, CChars* pszDest)
{
	if (!bFix)
	{
		pszDest->Append(".  It is a Ptr, so it may be there to keep its object alive: if nothing needs that, remove it by hand.");
		return IF_None;
	}
	if (iUses & ANALYSIS_USE_WRITE)
	{
		pszDest->Append(".  Remove it and its writes (Remove field), keeping any calls in them.");
		return IF_RemoveVariable;
	}
	pszDest->Append(".  Delete it (Safe Delete).");
	return IF_SafeDelete;
}


//////////////////////////////////////////////////////////////////////////
//
// What a declaration says of the name at uiName in szLine, from what comes
// before it: whether it is a pointer or a reference (*pbIndirect), a
// reference, and volatile itself ("volatile int* pi" isn't: what it points
// at is).  A template's arguments aren't looked at, and what another
// declarator of the declaration has isn't this one's ("int* a, b").
//
//////////////////////////////////////////////////////////////////////////
void CVariableTypes::ReadDeclarator(const char* szLine, size uiName, bool* pbIndirect, bool* pbReference, bool* pbVolatile)
{
	size	uiStart;
	size	uiWord;
	size	i;
	int		iDepth;
	bool	bVolatile;
	bool	bVolatileType;

	//From the statement's start: past what ends another, or an access specifier.
	for (uiStart = uiName; uiStart > 0; uiStart--)
	{
		if ((szLine[uiStart - 1] == ';') || (szLine[uiStart - 1] == '{') || (szLine[uiStart - 1] == '}'))
		{
			break;
		}
		if ((szLine[uiStart - 1] == ':') && (szLine[uiStart] != ':') && ((uiStart < 2) || (szLine[uiStart - 2] != ':')))
		{
			break;
		}
	}

	*pbIndirect = false;
	*pbReference = false;
	bVolatile = false;
	bVolatileType = false;
	iDepth = 0;
	for (i = uiStart; i < uiName; i++)
	{
		if (CTextNavigation::IsWordChar(szLine[i]))
		{
			uiWord = i;
			while ((i + 1 < uiName) && CTextNavigation::IsWordChar(szLine[i + 1]))
			{
				i++;
			}
			if ((iDepth == 0) && (i + 1 - uiWord == 8) && (strncmp(&szLine[uiWord], "volatile", 8) == 0))
			{
				bVolatile |= *pbIndirect;
				bVolatileType |= !*pbIndirect;
			}
		}
		else if ((szLine[i] == '<') || (szLine[i] == '>'))
		{
			iDepth += (szLine[i] == '<') ? 1 : -1;
		}
		else if ((iDepth == 0) && ((szLine[i] == '*') || (szLine[i] == '&')))
		{
			*pbReference |= (szLine[i] == '&');
			*pbIndirect = true;
			bVolatile = false;
		}
		else if ((iDepth == 0) && (szLine[i] == ','))
		{
			*pbIndirect = false;
			*pbReference = false;
			bVolatile = false;
		}
	}
	*pbVolatile = *pbIndirect ? bVolatile : bVolatileType;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the place is inside a union's braces, however deep, read from
// the file's lines (a line's // comment left out).
//
//////////////////////////////////////////////////////////////////////////
bool CVariableTypes::IsInUnion(CArrayChars* paszLines, int32 iLine, int32 iColumn)
{
	const char*	szLine;
	const char*	szComment;
	size		uiAt;
	size		uiEnd;
	int			iClosed;
	bool		bHead;

	iClosed = 0;
	bHead = false;
	for (; (iLine >= 0) && ((size)iLine < paszLines->NumElements()); iLine--)
	{
		szLine = paszLines->GetText((size)iLine);
		szComment = strstr(szLine, "//");
		uiEnd = (szComment != NULL) ? (size)(szComment - szLine) : strlen(szLine);
		if ((iColumn >= 0) && ((size)iColumn < uiEnd))
		{
			uiEnd = (size)iColumn;
		}
		iColumn = -1;
		for (uiAt = uiEnd; uiAt > 0; uiAt--)
		{
			switch (szLine[uiAt - 1])
			{
			case '}':
				iClosed++;
				bHead = false;
				break;
			case '{':
				//One that isn't closed before the place holds it: what is written before it says what it opens.
				bHead = (iClosed == 0);
				iClosed -= (iClosed > 0) ? 1 : 0;
				break;
			case ';':
				bHead = false;
				break;
			case 'n':
				if (bHead && (uiAt >= 5) && (strncmp(&szLine[uiAt - 5], "union", 5) == 0) && ((uiAt == 5) || !CTextNavigation::IsWordChar(szLine[uiAt - 6])) && !CTextNavigation::IsWordChar(szLine[uiAt]))
				{
					return true;
				}
				break;
			default:
				break;
			}
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the class pcClass has a destructor of its own.  The index keeps
// a destructor's name as its class's: a second definition of the class,
// its destructor's, or, where that isn't in the solution, a declaration
// after the class's definition begins, in its file (a forward declaration
// comes before it).
//
//////////////////////////////////////////////////////////////////////////
static bool HasOwnDestructor(CCPPIndexSymbol* pcClass, const void*)
{
	SCPPIndexLocation*	psClass;
	SCPPIndexLocation*	psLocation;
	size				i;

	psClass = pcClass->GetDefinition();
	for (i = 0; (i < pcClass->NumLocations()) && (psClass != NULL); i++)
	{
		psLocation = pcClass->GetLocation(i);
		if ((psLocation->uiRole == CPPIR_Definition) && (psLocation != psClass))
		{
			return true;
		}
		if ((psLocation->uiRole == CPPIR_Declaration) && (psLocation->uiFile == psClass->uiFile) && ((psLocation->iLine > psClass->iLine) || ((psLocation->iLine == psClass->iLine) && (psLocation->iColumn > psClass->iColumn))))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the class pcClass has a destructor, its own or a base class's:
// Ptr's is CPointer's.
//
//////////////////////////////////////////////////////////////////////////
bool CVariableTypes::HasDestructor(CCPPIndex* pcIndex, CCPPIndexSymbol* pcClass)
{
	return pcIndex->AnyBase(pcClass, HasOwnDestructor, NULL);
}


//////////////////////////////////////////////////////////////////////////
//
// Each variable's class (paiDest, in the order of paiVariables), -1 if it
// has none: the class named as a local's or a field's type on its
// declaration's line, nearest before its name.  A template's argument
// isn't its type (CPPUT_TemplateArgument).
//
//////////////////////////////////////////////////////////////////////////
void CVariableTypes::FindClasses(CCPPIndex* pcIndex, CArrayInt* paiVariables, CArrayInt* paiDest)
{
	CMapStringInt		cLines;
	CArrayInt			aiColumns;
	CCPPIndexSymbol*	pcSymbol;
	SCPPIndexLocation*	psLocation;
	SCPPIndexLocation*	psDeclaration;
	CChars				szLine;
	size				i;
	size				j;
	size				k;

	cLines.Init();
	aiColumns.Init();
	for (i = 0; i < paiVariables->NumElements(); i++)
	{
		psDeclaration = pcIndex->GetSymbol((size)paiVariables->GetValue(i))->GetDeclarationOrDefinition();
		AppendLine(psDeclaration, &szLine);
		cLines.Put(szLine.Text(), 1);
		szLine.Kill();
		paiDest->Add(-1);
		aiColumns.Add(-1);
	}
	for (i = 0; (i < pcIndex->NumSymbols()) && (paiVariables->NumElements() > 0); i++)
	{
		pcSymbol = pcIndex->GetSymbol(i);
		if (!IsCPPClassKind(pcSymbol->meKind))
		{
			continue;
		}
		for (j = 0; j < pcSymbol->NumLocations(); j++)
		{
			psLocation = pcSymbol->GetLocation(j);
			if ((psLocation->uiRole != CPPIR_Reference) || ((psLocation->uiUsage != CPPUT_Local) && (psLocation->uiUsage != CPPUT_Field)))
			{
				continue;
			}
			AppendLine(psLocation, &szLine);
			if (cLines.Get(szLine.Text(), 0) != 0)
			{
				for (k = 0; k < paiVariables->NumElements(); k++)
				{
					psDeclaration = pcIndex->GetSymbol((size)paiVariables->GetValue(k))->GetDeclarationOrDefinition();
					if ((psDeclaration->uiFile == psLocation->uiFile) && (psDeclaration->iLine == psLocation->iLine) && (psLocation->iColumn < psDeclaration->iColumn) && (psLocation->iColumn > aiColumns.GetValue(k)))
					{
						aiColumns.SetValue(k, psLocation->iColumn);
						paiDest->SetValue(k, (int)i);
					}
				}
			}
			szLine.Kill();
		}
	}
	aiColumns.Kill();
	cLines.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A place's file and line as a key, "3:41", in pszDest (initialised).
//
//////////////////////////////////////////////////////////////////////////
void CVariableTypes::AppendLine(SCPPIndexLocation* psLocation, CChars* pszDest)
{
	pszDest->Init();
	pszDest->Append(psLocation->uiFile);
	pszDest->Append(':');
	pszDest->Append(psLocation->iLine);
}

