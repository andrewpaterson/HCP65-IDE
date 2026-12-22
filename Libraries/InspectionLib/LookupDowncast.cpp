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
#include "BaseLib/ArrayChars.h"
#include "BaseLib/TextNavigation.h"
#include "CppCompilerLib/CPPSymbol.h"
#include "Analysis.h"
#include "LookupDowncast.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CLookupDowncast::GetName(void)
{
	return "LookupDowncast";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CLookupDowncast::GetFinds(void)
{
	return "A function returning a pointer to a class with derived classes whose result is cast to a derived class "
		"(a C cast, `static_cast` or `reinterpret_cast`; `dynamic_cast` checks) at three of its calls or more, "
		"to two derived classes or more, and that takes a key: not one taking nothing (a pointer's object, a "
		"node's parent) or one integer (a collection's position), nor one of a class that is what it returns or "
		"derives from it (a collection of its own kind, as a map that is a `#!text CUnknown` of them).  Reported "
		"at the function, or at the first cast if the function isn't the analysed code's.  A cast written over "
		"two lines isn't seen.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CLookupDowncast::GetDo(void)
{
	return "Give it a lookup that returns the class it finds, checking the type once (a function for each class, or "
		"a template), and call that.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EInspectionTier CLookupDowncast::GetTier(void)
{
	return IT_Review;
}


//////////////////////////////////////////////////////////////////////////
//
// Every function of the index: those returning a pointer to a class
// with derived classes are looked at.  Its casts are counted wherever the
// function is declared, but only where the code is analysed.
//
//////////////////////////////////////////////////////////////////////////
//noinspection NearDuplicate: each check's walk over the index's functions, its own state set up around it.
void CLookupDowncast::Inspect(CAnalysis* pcAnalysis)
{
	CCPPIndexSymbol*	pcSymbol;
	size				i;

	mpcAnalysis = pcAnalysis;
	mpcIndex = pcAnalysis->GetIndex();
	mcLines.Init();
	mcBases.Init();
	FindBases();
	for (i = 0; i < mpcIndex->NumSymbols(); i++)
	{
		pcSymbol = mpcIndex->GetSymbol(i);
		if (IsCPPFunctionKind(pcSymbol->meKind))
		{
			InspectFunction(pcSymbol);
		}
	}
	mcBases.Kill();
	mcLines.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// mcBases: each class with a derived class, by its name.
//
//////////////////////////////////////////////////////////////////////////
void CLookupDowncast::FindBases(void)
{
	CCPPIndexSymbol*	pcSymbol;
	const char*			szName;
	size				i;

	for (i = 0; i < mpcIndex->NumSymbols(); i++)
	{
		pcSymbol = mpcIndex->GetSymbol(i);
		if (IsCPPClassKind(pcSymbol->meKind) && (pcSymbol->maiDerived.NumElements() > 0))
		{
			szName = CAnalysis::GetLocalName(pcSymbol);
			mcBases.Put(szName, (mcBases.Get(szName, -2) == -2) ? (int32)i : -1);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// pcFunction's calls whose results are cast to a class derived from the
// one it returns, counted and reported.
//
//////////////////////////////////////////////////////////////////////////
void CLookupDowncast::InspectFunction(CCPPIndexSymbol* pcFunction)
{
	SCPPIndexLocation*	psDeclaration;
	SCPPIndexLocation*	psPlace;
	SCPPIndexLocation*	psFirst;
	CCPPIndexSymbol*	pcBase;
	const char*			szFileName;
	const char*			szLine;
	CChars				szType;
	CArrayChars			aszClasses;
	size				uiCasts;
	size				i;

	if (!IsKeyedLookup(pcFunction->mszKey.Text()))
	{
		return;
	}
	psDeclaration = CAnalysis::GetDeclaredPlace(pcFunction);
	if (psDeclaration == NULL)
	{
		return;
	}
	pcBase = FindReturnedBase(psDeclaration);
	if ((pcBase == NULL) || IsOwnKind(pcFunction, pcBase))
	{
		return;
	}
	aszClasses.Init();
	uiCasts = 0;
	psFirst = NULL;
	for (i = 0; i < pcFunction->NumLocations(); i++)
	{
		psPlace = pcFunction->GetLocation(i);
		if ((psPlace->uiUsage != CPPUT_Call) || (psPlace->uiFlags & CPPIF_MACRO))
		{
			continue;
		}
		szFileName = mpcIndex->GetFileName(psPlace->uiFile);
		if (!mpcAnalysis->IsAnalysedCode(szFileName))
		{
			continue;
		}
		szLine = mcLines.GetLine(szFileName, psPlace->iLine);
		if ((szLine == NULL) || !MatchCast(szLine, psPlace->iColumn, &szType))
		{
			continue;
		}
		if (CAnalysis::FindDerivedClass(mpcIndex, pcBase, szType.Text(), 0) != NULL)
		{
			uiCasts++;
			if (!aszClasses.Contains(szType.Text()))
			{
				aszClasses.Add(szType.Text());
			}
			if ((psFirst == NULL) || (CAnalysis::ComparePlaces(szFileName, psPlace->iLine, psPlace->iColumn, mpcIndex->GetFileName(psFirst->uiFile), psFirst->iLine, psFirst->iColumn) < 0))
			{
				psFirst = psPlace;
			}
		}
		szType.Kill();
	}
	if ((uiCasts >= LOOKUP_DOWNCAST_FEWEST_CASTS) && (aszClasses.NumElements() >= LOOKUP_DOWNCAST_FEWEST_CLASSES))
	{
		Report(pcFunction, psDeclaration, pcBase, psFirst, uiCasts, &aszClasses);
	}
	aszClasses.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a function's key ("CMainboard::FindBoard(char const*)") takes
// a key to look up: not nothing (a pointer's object, a node's parent),
// nor one integer (a container's position).  What those return is the
// container's business, and is what it holds.
//
//////////////////////////////////////////////////////////////////////////
bool CLookupDowncast::IsKeyedLookup(const char* szKey)
{
	const char*		aszPositions[] = {"int", "size", "int32", "uint32", "int64", "uint64", "int16", "uint16", "unsigned int", "long", "unsigned long", "size_t", NULL};
	size			uiOpen;
	size			uiClose;
	CChars			szParameters;
	bool			bKeyed;
	size			i;

	CAnalysis::FindFunctionName(szKey, &uiOpen);
	uiClose = CAnalysis::FindParametersClose(szKey, uiOpen);
	if (uiClose == 0)
	{
		return false;
	}
	szParameters.Init(szKey, uiOpen + 1, uiClose);
	if (szParameters.Empty() || szParameters.Equals("void"))
	{
		bKeyed = false;
	}
	else
	{
		bKeyed = true;
		for (i = 0; aszPositions[i] != NULL; i++)
		{
			if (szParameters.Equals(aszPositions[i]))
			{
				bKeyed = false;
				break;
			}
		}
	}
	szParameters.Kill();
	return bKeyed;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether pcFunction's class is pcBase, the class it returns, or one
// derived from it: a collection of its own kind (StandardLib's maps and
// arrays are CUnknowns holding CUnknowns, a tree's node gives its parent
// node).  What it holds is cast by the collection's own users.
//
//////////////////////////////////////////////////////////////////////////
bool CLookupDowncast::IsOwnKind(CCPPIndexSymbol* pcFunction, CCPPIndexSymbol* pcBase)
{
	const char*			szKey;
	size				uiName;
	size				uiOpen;
	CChars				szClass;
	CCPPIndexSymbol*	pcClass;

	szKey = pcFunction->mszKey.Text();
	uiName = CAnalysis::FindFunctionName(szKey, &uiOpen);
	if (uiName < 2)
	{
		return false;
	}
	szClass.Init(szKey, 0, uiName - 2);
	pcClass = mpcIndex->FindSymbol(szClass.Text());
	szClass.Kill();
	if (pcClass == NULL)
	{
		return false;
	}
	return (pcClass == pcBase) || (CAnalysis::FindDerivedClass(mpcIndex, pcBase, CAnalysis::GetLocalName(pcClass), 0) == pcClass);
}


//////////////////////////////////////////////////////////////////////////
//
// The class a function's declaration returns a pointer or reference to,
// if it has derived classes and no other class has its name; else NULL.
//
//////////////////////////////////////////////////////////////////////////
CCPPIndexSymbol* CLookupDowncast::FindReturnedBase(SCPPIndexLocation* psDeclaration)
{
	const char*		szLine;
	CChars			szType;
	bool			bIndirect;
	int32			iBase;

	szLine = mcLines.GetPlaceLine(mpcIndex, psDeclaration);
	if ((szLine == NULL) || !CSourceLines::ReadTypeBefore(szLine, psDeclaration->iColumn, &szType, &bIndirect))
	{
		return NULL;
	}
	iBase = bIndirect ? mcBases.Get(szType.Text(), -1) : -1;
	szType.Kill();
	return (iBase >= 0) ? mpcIndex->GetSymbol((size)iBase) : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The finding, at the function's declaration if its code is analysed,
// else at the first cast.
//
//////////////////////////////////////////////////////////////////////////
void CLookupDowncast::Report(CCPPIndexSymbol* pcFunction, SCPPIndexLocation* psDeclaration, CCPPIndexSymbol* pcBase, SCPPIndexLocation* psFirst, size uiCasts, CArrayChars* paszClasses)
{
	SCPPIndexLocation*	psAt;
	CChars				szMessage;
	size				i;
	size				uiNamed;

	szMessage.Init(pcFunction->mszKey.Text());
	szMessage.Append("'s result, a ");
	szMessage.Append(CAnalysis::GetLocalName(pcBase));
	szMessage.Append("*, is cast to a class derived from it ");
	szMessage.Append((int32)uiCasts);
	szMessage.Append(" times, to ");
	szMessage.Append((int32)paszClasses->NumElements());
	szMessage.Append(" classes (");
	uiNamed = (paszClasses->NumElements() < LOOKUP_DOWNCAST_NAMED_CLASSES) ? paszClasses->NumElements() : LOOKUP_DOWNCAST_NAMED_CLASSES;
	for (i = 0; i < uiNamed; i++)
	{
		if (i > 0)
		{
			szMessage.Append(", ");
		}
		szMessage.Append(paszClasses->GetText(i));
	}
	if (paszClasses->NumElements() > uiNamed)
	{
		szMessage.Append(" and ");
		szMessage.Append((int32)(paszClasses->NumElements() - uiNamed));
		szMessage.Append(" more");
	}
	szMessage.Append("), as at ");
	CAnalysis::AppendPlace("the first", mpcIndex->GetFileName(psFirst->uiFile), psFirst->iLine, &szMessage);
	szMessage.Append(": no cast checks the object is one.  Give it a lookup that returns the class it finds, checking the type once (a function for each class, or a template), and call that.");
	psAt = (mpcAnalysis->GetAnalysedDeclaredPlace(pcFunction) != NULL) ? psDeclaration : psFirst;
	mpcAnalysis->AddPlaceFinding(this, psAt, szMessage.Text());
	szMessage.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the call whose name is at iColumn of szLine has its result
// cast: (T*), static_cast<T*>( or reinterpret_cast<T*>( before the call
// and the objects it is called on (pc->, mcBoard., CFoo::, a()->, a[i].).
// *pszType (initialised if so) is T without its scope or arguments.
//
//////////////////////////////////////////////////////////////////////////
bool CLookupDowncast::MatchCast(const char* szLine, int32 iColumn, CChars* pszType)
{
	int32	iEnd;
	int32	iStart;
	int32	iNext;
	bool	bStatic;
	bool	bCast;
	CChars	szCast;

	//Back over the objects the call is on: a name, or a bracket's group, or both, before each . -> or ::.
	iEnd = iColumn;
	for (;;)
	{
		iNext = SkipBack(szLine, iEnd);
		if ((iNext >= 1) && (szLine[iNext - 1] == '.'))
		{
			iNext -= 1;
		}
		else if ((iNext >= 2) && (((szLine[iNext - 2] == '-') && (szLine[iNext - 1] == '>')) || ((szLine[iNext - 2] == ':') && (szLine[iNext - 1] == ':'))))
		{
			iNext -= 2;
		}
		else
		{
			break;
		}
		iNext = SkipBack(szLine, iNext);
		iStart = SkipGroupBack(szLine, iNext);
		if (iStart < 0)
		{
			return false;
		}
		iStart = SkipNameBack(szLine, iStart);
		if (iStart == iNext)
		{
			return false;
		}
		iEnd = iStart;
	}

	//The cast: "( T * )" just before, or "_cast < T * > (" around.
	iEnd = SkipBack(szLine, iEnd);
	bStatic = (iEnd >= 1) && (szLine[iEnd - 1] == '(');
	if (!bStatic && ((iEnd < 1) || (szLine[iEnd - 1] != ')')))
	{
		return false;
	}
	iEnd = SkipBack(szLine, iEnd - 1);
	if (bStatic)
	{
		if ((iEnd < 1) || (szLine[iEnd - 1] != '>'))
		{
			return false;
		}
		iEnd = SkipBack(szLine, iEnd - 1);
	}
	if ((iEnd < 1) || (szLine[iEnd - 1] != '*'))
	{
		return false;
	}
	iEnd = SkipBack(szLine, iEnd - 1);
	iStart = SkipNameBack(szLine, iEnd);
	if (iStart == iEnd)
	{
		return false;
	}
	iNext = SkipBack(szLine, iStart);
	while ((iNext >= 2) && (szLine[iNext - 1] == ':') && (szLine[iNext - 2] == ':'))
	{
		iNext = SkipNameBack(szLine, iNext - 2);
	}
	iNext = SkipBack(szLine, iNext);
	if (bStatic)
	{
		if ((iNext < 1) || (szLine[iNext - 1] != '<'))
		{
			return false;
		}
		iNext = SkipBack(szLine, iNext - 1);
		szCast.Init(szLine, (size)SkipNameBack(szLine, iNext), (size)iNext);
		bCast = szCast.Equals("static_cast") || szCast.Equals("reinterpret_cast");
		szCast.Kill();
		if (!bCast)
		{
			return false;
		}
	}
	else if ((iNext < 1) || (szLine[iNext - 1] != '(') || ((iNext >= 2) && CTextNavigation::IsWordChar(szLine[iNext - 2])))
	{
		return false;
	}
	pszType->Init(szLine, (size)iStart, (size)iEnd);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Where the spaces and tabs before iEnd start.
//
//////////////////////////////////////////////////////////////////////////
int32 CLookupDowncast::SkipBack(const char* szLine, int32 iEnd)
{
	while ((iEnd > 0) && CTextNavigation::IsSpaceOrTab(szLine[iEnd - 1]))
	{
		iEnd--;
	}
	return iEnd;
}


//////////////////////////////////////////////////////////////////////////
//
// Where the bracket's group ending just before iEnd, ( ) or [ ], starts;
// iEnd if there is none there, -1 if its brackets don't balance.
//
//////////////////////////////////////////////////////////////////////////
//noinspection NearDuplicate: FindParametersClose counts brackets forwards in a key, this backwards in a line, over [ ] too.
int32 CLookupDowncast::SkipGroupBack(const char* szLine, int32 iEnd)
{
	int32	iDepth;
	int32	i;

	if ((iEnd < 1) || ((szLine[iEnd - 1] != ')') && (szLine[iEnd - 1] != ']')))
	{
		return iEnd;
	}
	iDepth = 0;
	for (i = iEnd - 1; i >= 0; i--)
	{
		if ((szLine[i] == ')') || (szLine[i] == ']'))
		{
			iDepth++;
		}
		else if ((szLine[i] == '(') || (szLine[i] == '['))
		{
			iDepth--;
			if (iDepth == 0)
			{
				return i;
			}
		}
	}
	return -1;
}


//////////////////////////////////////////////////////////////////////////
//
// Where the name ending just before iEnd starts; iEnd if there is none.
//
//////////////////////////////////////////////////////////////////////////
int32 CLookupDowncast::SkipNameBack(const char* szLine, int32 iEnd)
{
	while ((iEnd > 0) && CTextNavigation::IsWordChar(szLine[iEnd - 1]))
	{
		iEnd--;
	}
	return iEnd;
}
