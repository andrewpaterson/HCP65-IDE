/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela IndexLib

Codaphela IndexLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela IndexLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela IndexLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include <stdlib.h>
#include <string.h>
#include "BaseLib/StringHelper.h"
#include "BaseLib/TextFile.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/ArrayRecords.h"
#include "CppCompilerLib/CPPIndex.h"
#include "BuildLib/BuildWorkspace.h"
#include "SourceText.h"
#include "WorkspaceIndex.h"
#include "ClassQuery.h"
#include "ClassRelations.h"


//The kinds' names, in EClassRelationKind's order (Print).
static const char* gaszClassRelationKinds[] = { "base", "overrides", "value", "pointer", "contains", "uses", "body", NULL };


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CClassRelations::Init(void)
{
	mpcIndex = NULL;
	masClasses.Init();
	masRelations.Init();
	masMembers.Init();
	mcMemberOf.Init();
	maiMemberStarts.Init();
	maaiClassFunctions.Init();
	maaiClassFields.Init();
	maiClassOf.Init();
	maiClassOfFunction.Init();
	maiSignatureEnds.Init();
	mcRelationOf.Init();
	mcFieldLines.Init();
	mcFieldSymbolLines.Init();
	mcTypedefLines.Init();
	maaiTypedefTargets.Init();
	mcTypedefTargetsOf.Init();
	maszTexts.Init();
	maaiLines.Init();
	maiTextOf.Init();
	maszReadKeys.Init();
	maszReadFiles.Init();
	mcReadClasses.Init();
	mcReadFiles.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CClassRelations::Kill(void)
{
	mcReadFiles.Kill();
	mcReadClasses.Kill();
	maszReadFiles.Kill();
	maszReadKeys.Kill();
	maiTextOf.Kill();
	KillLines(&maaiLines);
	maszTexts.Kill();
	mcTypedefTargetsOf.Kill();
	KillLines(&maaiTypedefTargets);
	mcTypedefLines.Kill();
	mcFieldSymbolLines.Kill();
	mcFieldLines.Kill();
	mcRelationOf.Kill();
	maiSignatureEnds.Kill();
	maiClassOfFunction.Kill();
	maiClassOf.Kill();
	KillLines(&maaiClassFields);
	KillLines(&maaiClassFunctions);
	maiMemberStarts.Kill();
	mcMemberOf.Kill();
	masMembers.Kill();
	masRelations.Kill();
	masClasses.Kill();
	mpcIndex = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Every link of the workspace's indexed classes (indexing finished):
// the number of links found.
//
//////////////////////////////////////////////////////////////////////////
size CClassRelations::Run(CWorkspaceIndex* pcWorkspace)
{
	mpcIndex = pcWorkspace->GetIndex();
	maiTextOf.Resize(mpcIndex->NumFiles());
	maiTextOf.SetArrayValues(-1);
	FindClasses(pcWorkspace);
	FindLines();
	FindTypedefTargets();
	FindFunctionClasses();
	FindLinks();
	FindOverrides();
	SortMembers();
	return masRelations.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
// The classes defined in the workspace's solutions' files, not a
// template's specialisations.
//
//////////////////////////////////////////////////////////////////////////
void CClassRelations::FindClasses(CWorkspaceIndex* pcWorkspace)
{
	CCPPIndexSymbol*		pcSymbol;
	SCPPIndexLocation*		psLocation;
	SClassRelationClass*	psClass;
	CBuildWorkspaceSolution*	pcSolution;
	CArrayInt				aiOwnFile;
	size					i;
	int						iOwn;
	bool					bHas;
	const char*				szFile;

	aiOwnFile.Init();
	aiOwnFile.Resize(mpcIndex->NumFiles());
	aiOwnFile.SetArrayValues(-1);
	maiClassOf.Resize(mpcIndex->NumSymbols());
	maiClassOf.SetArrayValues(-1);
	for (i = 0; i < mpcIndex->NumSymbols(); i++)
	{
		pcSymbol = mpcIndex->GetSymbol(i);
		psLocation = pcSymbol->GetDefinition();
		if (!IsCPPClassKind(pcSymbol->meKind) || (psLocation == NULL) || (strchr(pcSymbol->mszKey.Text(), '<') != NULL))
		{
			continue;
		}
		//Each file: 0 if no solution has it, 1 if one does, 2 if it is a test's.
		iOwn = aiOwnFile.GetValue(psLocation->uiFile);
		szFile = mpcIndex->GetFileName(psLocation->uiFile);
		if (iOwn == -1)
		{
			pcSolution = pcWorkspace->FindSolutionOfFile(szFile, &bHas);
			iOwn = (pcSolution == NULL) ? 0 : (IsClassRelationTestFile(szFile, pcSolution->mszFile.Text()) ? 2 : 1);
			aiOwnFile.SetValue(psLocation->uiFile, iOwn);
		}
		if (iOwn > 0)
		{
			maiClassOf.SetValue(i, (int)masClasses.NumElements());
			psClass = masClasses.Add();
			psClass->iSymbol = (int32)i;
			psClass->uiFile = psLocation->uiFile;
			psClass->iLine = psLocation->iLine;
			psClass->bTest = iOwn == 2;
		}
	}
	aiOwnFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The lines the classes' fields are declared on, and the lines the
// typedefs are.
//
//////////////////////////////////////////////////////////////////////////
void CClassRelations::FindLines(void)
{
	CCPPIndexSymbol*	pcSymbol;
	SCPPIndexLocation*	psLocation;
	size				i;
	int32				iClass;
	int32				iSymbol;

	for (i = 0; i < masClasses.NumElements(); i++)
	{
		maaiClassFields.Add()->Init();
	}
	for (i = 0; i < mpcIndex->NumSymbols(); i++)
	{
		pcSymbol = mpcIndex->GetSymbol(i);
		psLocation = pcSymbol->GetDefinition() ? pcSymbol->GetDefinition() : pcSymbol->GetDeclaration();
		if (psLocation == NULL)
		{
			continue;
		}
		if ((pcSymbol->meKind == CPPSK_Field) && (psLocation->iContainer >= 0))
		{
			iClass = maiClassOf.GetValue(psLocation->iContainer);
			if (iClass >= 0)
			{
				iSymbol = (int32)i;
				mcFieldLines.Put(GetLineKey(psLocation->uiFile, psLocation->iLine), &iClass);
				mcFieldSymbolLines.Put(GetLineKey(psLocation->uiFile, psLocation->iLine), &iSymbol);
				maaiClassFields.Get(iClass)->Add(iSymbol);
			}
		}
		else if (pcSymbol->meKind == CPPSK_Typedef)
		{
			iSymbol = (int32)i;
			mcTypedefLines.Put(GetLineKey(psLocation->uiFile, psLocation->iLine), &iSymbol);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The classes each typedef names, and how: CArrayIndexSymbols, a typedef
// of CArrayTemplatePtr<CCPPIndexSymbol>, contains CCPPIndexSymbol; a
// typedef of a class's pointer points at it.
//
//////////////////////////////////////////////////////////////////////////
void CClassRelations::FindTypedefTargets(void)
{
	CCPPIndexSymbol*	pcClass;
	SCPPIndexLocation*	psLocation;
	CArrayInt*			paiTargets;
	int32*				piTypedef;
	int32*				piTargets;
	int32				iTargets;
	size				i;
	size				j;
	EClassRelationKind	eKind;
	bool				bPointers;

	for (i = 0; i < masClasses.NumElements(); i++)
	{
		pcClass = mpcIndex->GetSymbol(masClasses.Get(i)->iSymbol);
		for (j = 0; j < pcClass->NumLocations(); j++)
		{
			psLocation = pcClass->GetLocation(j);
			if ((psLocation->uiUsage != CPPUT_Alias) && (psLocation->uiUsage != CPPUT_TemplateArgument))
			{
				continue;
			}
			piTypedef = mcTypedefLines.Get(GetLineKey(psLocation->uiFile, psLocation->iLine));
			if (piTypedef == NULL)
			{
				continue;
			}
			eKind = FindHeldKind(psLocation, psLocation->uiUsage, &bPointers);
			piTargets = mcTypedefTargetsOf.Get(*piTypedef);
			if (piTargets == NULL)
			{
				iTargets = (int32)maaiTypedefTargets.NumElements();
				maaiTypedefTargets.Add()->Init();
				mcTypedefTargetsOf.Put(*piTypedef, &iTargets);
				piTargets = &iTargets;
			}
			paiTargets = maaiTypedefTargets.Get(*piTargets);
			paiTargets->AddIfUnique((int)((i << 4) | (bPointers ? 8 : 0) | eKind));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The links: each class's bases, then each place in a class's body, or in
// a body of one of its member functions, that names a class or a typedef
// of classes.
//
//////////////////////////////////////////////////////////////////////////
void CClassRelations::FindLinks(void)
{
	CCPPIndexSymbol*	pcSymbol;
	SCPPIndexLocation*	psLocation;
	size				i;
	size				j;
	int32				iTo;
	int32				iFrom;
	int32				iBase;
	int32				iMember;
	bool				bTypedef;
	bool				bPointers;
	EClassRelationKind	eKind;

	for (i = 0; i < masClasses.NumElements(); i++)
	{
		pcSymbol = mpcIndex->GetSymbol(masClasses.Get(i)->iSymbol);
		for (j = 0; j < pcSymbol->maiBases.NumElements(); j++)
		{
			iBase = maiClassOf.GetValue(pcSymbol->maiBases.GetValue(j));
			if (iBase >= 0)
			{
				AddLink((int32)i, iBase, CRK_Base, -1, false);
			}
		}
	}

	for (i = 0; i < mpcIndex->NumSymbols(); i++)
	{
		iTo = maiClassOf.GetValue(i);
		bTypedef = (iTo < 0) && (mcTypedefTargetsOf.Get((int32)i) != NULL);
		if ((iTo < 0) && !bTypedef)
		{
			continue;
		}
		pcSymbol = mpcIndex->GetSymbol(i);
		for (j = 0; j < pcSymbol->NumLocations(); j++)
		{
			psLocation = pcSymbol->GetLocation(j);
			if (psLocation->iContainer < 0)
			{
				continue;
			}
			iFrom = maiClassOf.GetValue(psLocation->iContainer);
			bPointers = false;
			if (iFrom >= 0)
			{
				eKind = FindMemberKind(psLocation, iFrom, &bPointers);
				iMember = FindMember(psLocation, iFrom, eKind);
			}
			else
			{
				iFrom = maiClassOfFunction.GetValue(psLocation->iContainer);
				eKind = (iFrom >= 0) ? FindBodyKind(psLocation) : CRK_NumKinds;
				iMember = psLocation->iContainer;
			}
			if (eKind == CRK_NumKinds)
			{
				continue;
			}

			if (bTypedef)
			{
				AddTypedefLinks(iFrom, (int32)i, eKind, iMember);
			}
			else
			{
				AddLink(iFrom, iTo, eKind, iMember, bPointers);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How a place in a class's body (iFrom's) links the class to the class
// it names: held if it is a field's type or a template argument on a
// field's line, used if a member function's declaration names it.
// CRK_NumKinds if it doesn't link them.
//
//////////////////////////////////////////////////////////////////////////
EClassRelationKind CClassRelations::FindMemberKind(SCPPIndexLocation* psLocation, int32 iFrom, bool* pbPointers)
{
	int32*	piClass;

	if (psLocation->uiUsage == CPPUT_Field)
	{
		return FindHeldKind(psLocation, CPPUT_Field, pbPointers);
	}
	if (psLocation->uiUsage == CPPUT_TemplateArgument)
	{
		if (mcTypedefLines.Get(GetLineKey(psLocation->uiFile, psLocation->iLine)))
		{
			return CRK_NumKinds;
		}
		piClass = mcFieldLines.Get(GetLineKey(psLocation->uiFile, psLocation->iLine));
		return (piClass && (*piClass == iFrom)) ? FindHeldKind(psLocation, CPPUT_TemplateArgument, pbPointers) : CRK_Uses;
	}
	if ((psLocation->uiUsage == CPPUT_Parameter) || (psLocation->uiUsage == CPPUT_Function))
	{
		return CRK_Uses;
	}
	return CRK_NumKinds;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a place in a member function's definition is a body link: a
// local's type (or its template's argument), a type in an expression (a
// cast, new, sizeof, or the class of a C::F named), not in the
// definition's parameters, which the class's declaration of it links.
// CRK_NumKinds if it isn't.
//
//////////////////////////////////////////////////////////////////////////
EClassRelationKind CClassRelations::FindBodyKind(SCPPIndexLocation* psLocation)
{
	if ((psLocation->uiUsage != CPPUT_Local) && (psLocation->uiUsage != CPPUT_TypeInExpression) &&
		(psLocation->uiUsage != CPPUT_TemplateArgument))
	{
		return CRK_NumKinds;
	}
	if (mcTypedefLines.Get(GetLineKey(psLocation->uiFile, psLocation->iLine)) || IsInSignature(psLocation))
	{
		return CRK_NumKinds;
	}
	return CRK_Body;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a place in a function's definition (its container) is before
// the ) that ends the definition's parameters.
//
//////////////////////////////////////////////////////////////////////////
bool CClassRelations::IsInSignature(SCPPIndexLocation* psLocation)
{
	int32	iEnd;
	size	uiLine;

	iEnd = maiSignatureEnds.GetValue(psLocation->iContainer);
	if (iEnd == -2)
	{
		iEnd = FindSignatureEnd(psLocation->iContainer);
		maiSignatureEnds.SetValue(psLocation->iContainer, iEnd);
	}
	if ((iEnd < 0) || (mpcIndex->GetSymbol(psLocation->iContainer)->GetDefinition()->uiFile != psLocation->uiFile) ||
		(GetText(psLocation->uiFile, psLocation->iLine, &uiLine) == NULL))
	{
		return false;
	}
	return uiLine + (size)psLocation->iColumn < (size)iEnd;
}


//////////////////////////////////////////////////////////////////////////
//
// Where a function's definition's parameters end in its file's text: the
// place after the ) matching the first ( after its name.  -1 if it can't
// be found.
//
//////////////////////////////////////////////////////////////////////////
int32 CClassRelations::FindSignatureEnd(int32 iFunction)
{
	SCPPIndexLocation*	psDefinition;
	const char*			szText;
	size				uiAt;
	int					iDepth;

	psDefinition = mpcIndex->GetSymbol(iFunction)->GetDefinition();
	if (psDefinition == NULL)
	{
		return -1;
	}
	szText = GetText(psDefinition->uiFile, psDefinition->iLine, &uiAt);
	if (szText == NULL)
	{
		return -1;
	}
	uiAt += (size)psDefinition->iColumn + (size)psDefinition->iLength;
	while ((szText[uiAt] != '\0') && (szText[uiAt] != '('))
	{
		uiAt++;
	}
	iDepth = 0;
	for (; szText[uiAt] != '\0'; uiAt++)
	{
		if (szText[uiAt] == '(')
		{
			iDepth++;
		}
		else if (szText[uiAt] == ')')
		{
			iDepth--;
			if (iDepth == 0)
			{
				return (int32)(uiAt + 1);
			}
		}
	}
	return -1;
}


//////////////////////////////////////////////////////////////////////////
//
// Each member function's class: its key's scope (CMap::Add(Ptr<CImage>)
// is CMap's), if that is one of the classes.
//
//////////////////////////////////////////////////////////////////////////
void CClassRelations::FindFunctionClasses(void)
{
	CCPPIndexSymbol*	pcSymbol;
	CChars				szScope;
	size				i;
	size				uiName;
	int					iScope;
	int					iClass;

	maiClassOfFunction.Resize(mpcIndex->NumSymbols());
	maiClassOfFunction.SetArrayValues(-1);
	for (i = 0; i < masClasses.NumElements(); i++)
	{
		maaiClassFunctions.Add()->Init();
	}
	maiSignatureEnds.Resize(mpcIndex->NumSymbols());
	maiSignatureEnds.SetArrayValues(-2);
	for (i = 0; i < mpcIndex->NumSymbols(); i++)
	{
		pcSymbol = mpcIndex->GetSymbol(i);
		if (!IsCPPFunctionKind(pcSymbol->meKind))
		{
			continue;
		}
		uiName = FindCPPMemberNameStart(pcSymbol->mszKey.Text());
		if (uiName == 0)
		{
			continue;
		}
		szScope.Init();
		szScope.AppendSubString(pcSymbol->mszKey.Text(), 0, uiName - 2);
		iScope = mpcIndex->FindSymbolIndex(szScope.Text());
		szScope.Kill();
		iClass = (iScope >= 0) ? maiClassOf.GetValue(iScope) : -1;
		if (iClass >= 0)
		{
			maiClassOfFunction.SetValue(i, iClass);
			maaiClassFunctions.Get(iClass)->Add((int)i);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The override links: each member function of a class that has the name
// and parameters of an ancestor's virtual function.
//
//////////////////////////////////////////////////////////////////////////
void CClassRelations::FindOverrides(void)
{
	CCPPIndexSymbol*	pcSymbol;
	CArrayInt			aiAncestors;
	size				i;
	int32				iClass;

	aiAncestors.Init();
	for (i = 0; i < mpcIndex->NumSymbols(); i++)
	{
		iClass = maiClassOfFunction.GetValue(i);
		if (iClass < 0)
		{
			continue;
		}
		pcSymbol = mpcIndex->GetSymbol(i);
		if (mpcIndex->FindSymbolIndex(pcSymbol->mszKey.Text()) != (int)i)
		{
			continue;
		}
		aiAncestors.ReInit();
		AddAncestors(masClasses.Get(iClass)->iSymbol, &aiAncestors);
		AddOverrideLinks((int32)i, iClass, &aiAncestors);
	}
	aiAncestors.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The links of one member function (iFunction, of iClass) to the
// ancestors (paiAncestors, its class's) declaring it virtual: to the
// topmost, those with no ancestor of their own declaring it virtual.
//
//////////////////////////////////////////////////////////////////////////
void CClassRelations::AddOverrideLinks(int32 iFunction, int32 iClass, CArrayInt* paiAncestors)
{
	CCPPIndexSymbol*	pcMember;
	const char*			szKey;
	CChars				szMember;
	CArrayInt			aiFound;
	CArrayInt			aiAbove;
	size				uiName;
	size				i;
	size				j;
	bool				bTopmost;
	int32				iTo;

	szKey = mpcIndex->GetSymbol(iFunction)->mszKey.Text();
	uiName = FindCPPMemberNameStart(szKey);
	aiFound.Init();
	for (i = 1; i < paiAncestors->NumElements(); i++)
	{
		szMember.Init(mpcIndex->GetSymbol(paiAncestors->GetValue(i))->mszKey);
		szMember.Append(&szKey[uiName - 2]);
		pcMember = mpcIndex->FindSymbol(szMember.Text());
		szMember.Kill();
		if (pcMember && pcMember->mbVirtual)
		{
			aiFound.Add(paiAncestors->GetValue(i));
		}
	}
	aiAbove.Init();
	for (i = 0; i < aiFound.NumElements(); i++)
	{
		aiAbove.ReInit();
		AddAncestors(aiFound.GetValue(i), &aiAbove);
		bTopmost = true;
		for (j = 0; (j < aiFound.NumElements()) && bTopmost; j++)
		{
			bTopmost = (j == i) || (aiAbove.Find(aiFound.GetValue(j)) == ARRAY_ELEMENT_NOT_FOUND);
		}
		iTo = maiClassOf.GetValue(aiFound.GetValue(i));
		if (bTopmost && (iTo >= 0))
		{
			AddLink(iClass, iTo, CRK_Overrides, iFunction, false);
		}
	}
	aiAbove.Kill();
	aiFound.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The class iSymbol, then every class it derives from, nearest first,
// each added to paiDest once (symbol indices).
//
//////////////////////////////////////////////////////////////////////////
void CClassRelations::AddAncestors(int32 iSymbol, CArrayInt* paiDest)
{
	CArrayInt*	paiBases;
	size		uiNext;
	size		i;

	paiDest->Add(iSymbol);
	for (uiNext = 0; uiNext < paiDest->NumElements(); uiNext++)
	{
		paiBases = &mpcIndex->GetSymbol(paiDest->GetValue(uiNext))->maiBases;
		for (i = 0; i < paiBases->NumElements(); i++)
		{
			paiDest->AddIfUnique(paiBases->GetValue(i));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A link from one class to another by a kind, counted again if found
// before, and the member making it (iMember, -1 if none: a base), counted
// as its own.  A class's links to itself are left out.
//
//////////////////////////////////////////////////////////////////////////
void CClassRelations::AddLink(int32 iFrom, int32 iTo, EClassRelationKind eKind, int32 iMember, bool bPointers)
{
	SClassRelation*			psRelation;
	SClassRelationMember*	psMember;
	int32*					piRelation;
	int32*					piMember;
	int32					iRelation;
	int32					iPlace;
	int64					lliKey;

	if (iFrom == iTo)
	{
		return;
	}
	piRelation = mcRelationOf.Get(GetRelationKey(iFrom, iTo, eKind));
	if (piRelation)
	{
		iRelation = *piRelation;
		masRelations.Get(iRelation)->iCount++;
	}
	else
	{
		iRelation = (int32)masRelations.NumElements();
		mcRelationOf.Put(GetRelationKey(iFrom, iTo, eKind), &iRelation);
		psRelation = masRelations.Add();
		psRelation->iFrom = iFrom;
		psRelation->iTo = iTo;
		psRelation->iCount = 1;
		psRelation->uiKind = (uint8)eKind;
	}
	if (iMember < 0)
	{
		return;
	}

	lliKey = ((int64)iRelation << 32) | (uint32)iMember;
	piMember = mcMemberOf.Get(lliKey);
	if (piMember)
	{
		psMember = masMembers.Get(*piMember);
		psMember->iCount++;
		psMember->bPointers = psMember->bPointers || bPointers;
		return;
	}
	iPlace = (int32)masMembers.NumElements();
	mcMemberOf.Put(lliKey, &iPlace);
	psMember = masMembers.Add();
	psMember->iRelation = iRelation;
	psMember->iMember = iMember;
	psMember->iCount = 1;
	psMember->bPointers = bPointers;
}


//////////////////////////////////////////////////////////////////////////
//
// Two members by their links, then by their symbols.
//
//////////////////////////////////////////////////////////////////////////
static int CompareClassRelationMembers(const void* pvLeft, const void* pvRight)
{
	const SClassRelationMember*	psLeft;
	const SClassRelationMember*	psRight;

	psLeft = (const SClassRelationMember*)pvLeft;
	psRight = (const SClassRelationMember*)pvRight;
	if (psLeft->iRelation != psRight->iRelation)
	{
		return (psLeft->iRelation < psRight->iRelation) ? -1 : 1;
	}
	if (psLeft->iMember != psRight->iMember)
	{
		return (psLeft->iMember < psRight->iMember) ? -1 : 1;
	}
	return 0;
}


//////////////////////////////////////////////////////////////////////////
//
// The members sorted by their links, and where each link's start: the
// lookup that found them while linking isn't needed again.
//
//////////////////////////////////////////////////////////////////////////
void CClassRelations::SortMembers(void)
{
	size	i;
	int32	iRelation;

	masMembers.QuickSort(&CompareClassRelationMembers);
	mcMemberOf.Kill();
	mcMemberOf.Init();
	maiMemberStarts.ReInit();
	maiMemberStarts.Resize(masRelations.NumElements() + 1);
	iRelation = 0;
	for (i = 0; i < masMembers.NumElements(); i++)
	{
		while (iRelation <= masMembers.Get(i)->iRelation)
		{
			maiMemberStarts.SetValue(iRelation++, (int)i);
		}
	}
	while ((size)iRelation <= masRelations.NumElements())
	{
		maiMemberStarts.SetValue(iRelation++, (int)masMembers.NumElements());
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The member of iFrom making a link of a place in its body: the field
// declared on the place's line if it holds the class, else the member
// function whose declaration the place is in.  -1 if there is none.
//
//////////////////////////////////////////////////////////////////////////
int32 CClassRelations::FindMember(SCPPIndexLocation* psLocation, int32 iFrom, EClassRelationKind eKind)
{
	int32*	piField;

	if ((eKind == CRK_Value) || (eKind == CRK_Pointer) || (eKind == CRK_Contains))
	{
		piField = mcFieldSymbolLines.Get(GetLineKey(psLocation->uiFile, psLocation->iLine));
		return piField ? *piField : -1;
	}
	if (eKind == CRK_Uses)
	{
		return FindDeclaringFunction(psLocation, iFrom);
	}
	return -1;
}


//////////////////////////////////////////////////////////////////////////
//
// The member function of iFrom whose declaration a place in its class
// body is in: the one declared last at or before the place, in its file
// (a declaration's parameters may run on over lines).  -1 if none is.
//
//////////////////////////////////////////////////////////////////////////
int32 CClassRelations::FindDeclaringFunction(SCPPIndexLocation* psLocation, int32 iFrom)
{
	CArrayInt*			paiFunctions;
	CCPPIndexSymbol*	pcFunction;
	SCPPIndexLocation*	psDeclaration;
	size				i;
	int32				iBest;
	int32				iBestLine;

	paiFunctions = maaiClassFunctions.Get(iFrom);
	iBest = -1;
	iBestLine = -1;
	for (i = 0; i < paiFunctions->NumElements(); i++)
	{
		pcFunction = mpcIndex->GetSymbol(paiFunctions->GetValue(i));
		psDeclaration = pcFunction->GetDeclaration() ? pcFunction->GetDeclaration() : pcFunction->GetDefinition();
		if ((psDeclaration == NULL) || (psDeclaration->uiFile != psLocation->uiFile) || (psDeclaration->iLine > psLocation->iLine) ||
			(psDeclaration->iLine <= iBestLine))
		{
			continue;
		}
		iBest = paiFunctions->GetValue(i);
		iBestLine = psDeclaration->iLine;
	}
	return iBest;
}


//////////////////////////////////////////////////////////////////////////
//
// The links a typedef used by a class makes: to each class it names, as
// the typedef holds it unless it holds it by value, when it is as the
// typedef is used; a typedef only used (a parameter's) is used.
//
//////////////////////////////////////////////////////////////////////////
void CClassRelations::AddTypedefLinks(int32 iFrom, int32 iTypedef, EClassRelationKind eUsed, int32 iMember)
{
	CArrayInt*			paiTargets;
	size				i;
	int					iTarget;
	EClassRelationKind	eKind;

	paiTargets = maaiTypedefTargets.Get(*mcTypedefTargetsOf.Get(iTypedef));
	for (i = 0; i < paiTargets->NumElements(); i++)
	{
		iTarget = paiTargets->GetValue(i);
		eKind = (EClassRelationKind)(iTarget & 7);
		if ((eUsed == CRK_Uses) || (eUsed == CRK_Body) || (eKind == CRK_Value))
		{
			eKind = eUsed;
		}
		AddLink(iFrom, (int32)(iTarget >> 4), eKind, iMember, (eKind == CRK_Contains) && ((iTarget & 8) != 0));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How a field's type holds the class a place names: a pointer if a * or
// & follows it, or if it is Ptr<>'s argument; in a template if it is
// another template's argument (*pbPointers if that template holds
// pointers, IsClassRelationPointerTemplate, or the argument is one:
// CHashMapTemplate<CImageCel*, size>); else by value.
//
//////////////////////////////////////////////////////////////////////////
EClassRelationKind CClassRelations::FindHeldKind(SCPPIndexLocation* psLocation, uint8 uiUsage, bool* pbPointers)
{
	const char*	szText;
	size		uiLine;
	size		uiAt;
	size		uiEnd;

	*pbPointers = false;
	szText = GetText(psLocation->uiFile, psLocation->iLine, &uiLine);
	if (uiUsage == CPPUT_TemplateArgument)
	{
		if (szText == NULL)
		{
			return CRK_Contains;
		}
		uiAt = SkipBlanksBack(szText, uiLine + (size)psLocation->iColumn, uiLine);
		if ((uiAt == uiLine) || (szText[uiAt - 1] != '<'))
		{
			return CRK_Contains;
		}
		uiEnd = SkipBlanksBack(szText, uiAt - 1, uiLine);
		uiAt = uiEnd;
		while ((uiAt > uiLine) && IsAsciiNameCharacter(szText[uiAt - 1]))
		{
			uiAt--;
		}
		if ((uiEnd - uiAt == 3) && (memcmp(&szText[uiAt], "Ptr", 3) == 0))
		{
			return CRK_Pointer;
		}
		*pbPointers = IsClassRelationPointerTemplate(&szText[uiAt], uiEnd - uiAt);
		uiAt = SkipSourceBlanks(szText, uiLine + (size)psLocation->iColumn + (size)psLocation->iLength);
		*pbPointers = *pbPointers || (szText[uiAt] == '*') || (szText[uiAt] == '&');
		return CRK_Contains;
	}

	if (szText == NULL)
	{
		return CRK_Value;
	}
	uiAt = SkipSourceBlanks(szText, uiLine + (size)psLocation->iColumn + (size)psLocation->iLength);
	if (StringStartsWith(&szText[uiAt], "const") && !IsAsciiNameCharacter(szText[uiAt + 5]))
	{
		uiAt = SkipSourceBlanks(szText, uiAt + 5);
	}
	return ((szText[uiAt] == '*') || (szText[uiAt] == '&')) ? CRK_Pointer : CRK_Value;
}


//////////////////////////////////////////////////////////////////////////
//
// A file's text, read once, and where its line (0 based) starts in it;
// NULL if it can't be read or is shorter.
//
//////////////////////////////////////////////////////////////////////////
const char* CClassRelations::GetText(uint32 uiFile, int32 iLine, size* puiLineStart)
{
	CTextFile	cFile;
	CArrayInt*	paiLines;
	const char*	szText;
	int			iText;
	size		i;

	iText = maiTextOf.GetValue(uiFile);
	if (iText == -1)
	{
		cFile.Init();
		iText = -2;
		if (cFile.Read(mpcIndex->GetFileName(uiFile)))
		{
			iText = (int)maszTexts.NumElements();
			maszTexts.Add(cFile.Text());
			paiLines = maaiLines.Add();
			paiLines->Init();
			szText = maszTexts.GetText(iText);
			paiLines->Add(0);
			for (i = 0; szText[i] != '\0'; i++)
			{
				if (szText[i] == '\n')
				{
					paiLines->Add((int)(i + 1));
				}
			}
		}
		cFile.Kill();
		maiTextOf.SetValue(uiFile, iText);
	}
	if ((iText < 0) || (iLine < 0) || ((size)iLine >= maaiLines.Get(iText)->NumElements()))
	{
		return NULL;
	}
	*puiLineStart = (size)maaiLines.Get(iText)->GetValue(iLine);
	return maszTexts.GetText(iText);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int64 CClassRelations::GetLineKey(uint32 uiFile, int32 iLine)
{
	return ((int64)uiFile << 32) | (uint32)iLine;
}


//////////////////////////////////////////////////////////////////////////
//
// A link's key: its classes' places (fewer than 2^28 each) and its kind.
//
//////////////////////////////////////////////////////////////////////////
int64 CClassRelations::GetRelationKey(int32 iFrom, int32 iTo, int iKind)
{
	return ((int64)iFrom << 35) | ((int64)iTo << 3) | iKind;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
//noinspection DuplicatedCode: the others kill arrays of other types (each its elements, then itself); one for all would be a BaseLib template.
void CClassRelations::KillLines(CArrayClassRelationLines* paaiLines)
{
	KillRecords(paaiLines);
}


size CClassRelations::NumClasses(void) const { return masClasses.NumElements(); }
SClassRelationClass* CClassRelations::GetClass(size uiIndex) { return masClasses.SafeGet(uiIndex); }
size CClassRelations::NumRelations(void) const { return masRelations.NumElements(); }
SClassRelation* CClassRelations::GetRelation(size uiIndex) { return masRelations.SafeGet(uiIndex); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CClassRelations::GetClassKey(size uiIndex)
{
	if (mpcIndex == NULL)
	{
		return maszReadKeys.GetText((size)masClasses.Get(uiIndex)->iSymbol);
	}
	return mpcIndex->GetSymbol(masClasses.Get(uiIndex)->iSymbol)->mszKey.Text();
}


//////////////////////////////////////////////////////////////////////////
//
// The file a class is defined in: the index's full path, or as Print
// wrote it when read.
//
//////////////////////////////////////////////////////////////////////////
const char* CClassRelations::GetClassFileName(size uiIndex)
{
	if (mpcIndex == NULL)
	{
		return maszReadFiles.GetText(masClasses.Get(uiIndex)->uiFile);
	}
	return mpcIndex->GetFileName(masClasses.Get(uiIndex)->uiFile);
}


//////////////////////////////////////////////////////////////////////////
//
// A class's place by its key, -1 if it isn't one of the classes.
//
//////////////////////////////////////////////////////////////////////////
int32 CClassRelations::FindClass(const char* szKey)
{
	int		iSymbol;
	int32*	piClass;

	if (mpcIndex == NULL)
	{
		piClass = mcReadClasses.Get(szKey);
		return piClass ? *piClass : -1;
	}
	iSymbol = mpcIndex->FindSymbolIndex(szKey);
	return (iSymbol >= 0) ? maiClassOf.GetValue(iSymbol) : -1;
}


//////////////////////////////////////////////////////////////////////////
//
// The link's place from one class to another by the kind, -1 if there is
// none.
//
//////////////////////////////////////////////////////////////////////////
int32 CClassRelations::FindRelation(int32 iFrom, int32 iTo, EClassRelationKind eKind)
{
	int32*	piRelation;

	piRelation = mcRelationOf.Get(GetRelationKey(iFrom, iTo, eKind));
	return piRelation ? *piRelation : -1;
}


//////////////////////////////////////////////////////////////////////////
//
// How many places link the two classes by the kind, 0 if none do.
//
//////////////////////////////////////////////////////////////////////////
int32 CClassRelations::GetCount(int32 iFrom, int32 iTo, EClassRelationKind eKind)
{
	int32	iRelation;

	iRelation = FindRelation(iFrom, iTo, eKind);
	return (iRelation >= 0) ? masRelations.Get(iRelation)->iCount : 0;
}


//////////////////////////////////////////////////////////////////////////
//
// The members making a link (Run finished), added to pasDest by their
// symbols: the fields holding the other class, the member functions
// naming it or overriding its virtual functions.
//
//////////////////////////////////////////////////////////////////////////
void CClassRelations::GetMembers(int32 iRelation, CArrayClassRelationMembers* pasDest)
{
	size	i;
	size	uiEnd;

	if ((iRelation < 0) || ((size)iRelation + 1 >= maiMemberStarts.NumElements()))
	{
		return;
	}
	uiEnd = (size)maiMemberStarts.GetValue(iRelation + 1);
	for (i = (size)maiMemberStarts.GetValue(iRelation); i < uiEnd; i++)
	{
		*pasDest->Add() = *masMembers.Get(i);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Where a field is declared, as one number to order a class's fields by.
//
//////////////////////////////////////////////////////////////////////////
int64 CClassRelations::GetFieldPlace(int32 iField)
{
	CCPPIndexSymbol*	pcField;
	SCPPIndexLocation*	psLocation;

	pcField = mpcIndex->GetSymbol(iField);
	psLocation = pcField->GetDefinition() ? pcField->GetDefinition() : pcField->GetDeclaration();
	return psLocation ? ((GetLineKey(psLocation->uiFile, psLocation->iLine) << 12) | (psLocation->iColumn & 0xfff)) : 0;
}


//////////////////////////////////////////////////////////////////////////
//
// A class's fields' symbols, added to paiDest as they are declared.  How
// many were added.
//
//////////////////////////////////////////////////////////////////////////
size CClassRelations::GetFields(int32 iClass, CArrayInt* paiDest)
{
	CArrayInt*	paiFields;
	size		uiFirst;
	size		i;
	size		j;
	int64		lliPlace;
	int			iField;

	if ((iClass < 0) || ((size)iClass >= maaiClassFields.NumElements()))
	{
		return 0;
	}
	paiFields = maaiClassFields.Get(iClass);
	uiFirst = paiDest->NumElements();
	for (i = 0; i < paiFields->NumElements(); i++)
	{
		iField = paiFields->GetValue(i);
		lliPlace = GetFieldPlace(iField);
		for (j = uiFirst; (j < paiDest->NumElements()) && (GetFieldPlace(paiDest->GetValue(j)) <= lliPlace); j++)
		{
		}
		paiDest->InsertAt(iField, (int)j);
	}
	return paiFields->NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
// The class's member functions' symbols added to paiDest, as the index
// has them; how many.
//
//////////////////////////////////////////////////////////////////////////
size CClassRelations::GetFunctions(int32 iClass, CArrayInt* paiDest)
{
	CArrayInt*	paiFunctions;
	size		i;

	if ((iClass < 0) || ((size)iClass >= maaiClassFunctions.NumElements()))
	{
		return 0;
	}
	paiFunctions = maaiClassFunctions.Get(iClass);
	for (i = 0; i < paiFunctions->NumElements(); i++)
	{
		paiDest->Add(paiFunctions->GetValue(i));
	}
	return paiFunctions->NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
// The type written before a field's name (ReadClassQueryFieldType), false
// if its file can't be read.
//
//////////////////////////////////////////////////////////////////////////
bool CClassRelations::ReadFieldType(int32 iField, CChars* pszDest)
{
	CCPPIndexSymbol*	pcField;
	SCPPIndexLocation*	psLocation;
	const char*			szText;
	size				uiLine;

	pcField = mpcIndex->GetSymbol(iField);
	psLocation = pcField->GetDefinition() ? pcField->GetDefinition() : pcField->GetDeclaration();
	szText = psLocation ? GetText(psLocation->uiFile, psLocation->iLine, &uiLine) : NULL;
	if (szText == NULL)
	{
		return false;
	}
	ReadClassQueryFieldType(szText, uiLine, psLocation->iColumn, pszDest);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A file's whole text, read once (GetText); NULL if it can't be read.
//
//////////////////////////////////////////////////////////////////////////
const char* CClassRelations::GetFileText(uint32 uiFile)
{
	size	uiStart;

	return GetText(uiFile, 0, &uiStart);
}


CCPPIndex* CClassRelations::GetIndex(void) { return mpcIndex; }


//////////////////////////////////////////////////////////////////////////
//
// The classes, each a line "class TAB <key> TAB <file> TAB <line> TAB
// <test: 1 or 0>", then the links, each "link TAB <from> TAB <to> TAB
// <kind> TAB <count>", each sorted.  A file under szRoot (if it isn't
// NULL) is written relative to it.
//
//////////////////////////////////////////////////////////////////////////
void CClassRelations::Print(CChars* pszDest, const char* szRoot)
{
	SClassRelationClass*	psClass;
	SClassRelation*			psRelation;
	CArrayChars				aszLines;
	CChars					szLine;
	const char*				szFile;
	size					uiRoot;
	size					i;

	uiRoot = szRoot ? StrLen(szRoot) : 0;
	while ((uiRoot > 0) && IsPathSeparator(szRoot[uiRoot - 1]))
	{
		uiRoot--;
	}
	aszLines.Init();
	for (i = 0; i < masClasses.NumElements(); i++)
	{
		psClass = masClasses.Get(i);
		szFile = mpcIndex->GetFileName(psClass->uiFile);
		if ((uiRoot > 0) && (memcmp(szFile, szRoot, uiRoot) == 0) && IsPathSeparator(szFile[uiRoot]))
		{
			szFile += uiRoot + 1;
		}
		szLine.Init("class\t");
		szLine.Append(GetClassKey(i))->Append('\t')->Append(szFile)->Append('\t')->Append(psClass->iLine + 1);
		szLine.Append('\t')->Append(psClass->bTest ? '1' : '0');
		aszLines.InsertIntoSorted(&szLine);
		szLine.Kill();
	}
	for (i = 0; i < aszLines.NumElements(); i++)
	{
		pszDest->Append(aszLines.Get(i))->AppendNewLine();
	}
	aszLines.ReInit();

	for (i = 0; i < masRelations.NumElements(); i++)
	{
		psRelation = masRelations.Get(i);
		szLine.Init("link\t");
		szLine.Append(GetClassKey(psRelation->iFrom))->Append('\t')->Append(GetClassKey(psRelation->iTo))->Append('\t');
		szLine.Append(GetKindName(psRelation->uiKind))->Append('\t')->Append(psRelation->iCount);
		aszLines.InsertIntoSorted(&szLine);
		szLine.Kill();
	}
	for (i = 0; i < aszLines.NumElements(); i++)
	{
		pszDest->Append(aszLines.Get(i))->AppendNewLine();
	}
	aszLines.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CClassRelations::GetKindName(int iKind)
{
	return ((iKind >= 0) && (iKind < CRK_NumKinds)) ? gaszClassRelationKinds[iKind] : "?";
}


//////////////////////////////////////////////////////////////////////////
//
// A kind by its name as Print writes it, -1 for none.
//
//////////////////////////////////////////////////////////////////////////
int CClassRelations::FindKind(const char* szName, size uiLength)
{
	int	i;

	for (i = 0; i < CRK_NumKinds; i++)
	{
		if ((StrLen(gaszClassRelationKinds[i]) == uiLength) && (memcmp(gaszClassRelationKinds[i], szName, uiLength) == 0))
		{
			return i;
		}
	}
	return -1;
}


//////////////////////////////////////////////////////////////////////////
//
// Print's text taken back (Init called, Run not), its classes and links;
// the members aren't in it.  False if a line isn't one it writes, or a
// link names a class it doesn't list.
//
//////////////////////////////////////////////////////////////////////////
bool CClassRelations::Read(const char* szText)
{
	CArrayChars				aszLines;
	CArrayChars				aszFields;
	SClassRelationClass*	psClass;
	SClassRelation*			psRelation;
	const char*				szLine;
	int32*					piFile;
	int32					iPlace;
	int32					iFrom;
	int32					iTo;
	int						iKind;
	size					i;
	bool					bRead;

	aszLines.Init();
	aszLines.Split(szText, '\n');
	bRead = true;
	for (i = 0; (i < aszLines.NumElements()) && bRead; i++)
	{
		szLine = aszLines.GetText(i);
		if (szLine[0] == '\0')
		{
			continue;
		}
		aszFields.Init();
		aszFields.Split(szLine, '\t');
		if ((aszFields.NumElements() == 5) && (StringCompare(aszFields.GetText(0), "class") == 0))
		{
			iPlace = (int32)masClasses.NumElements();
			piFile = mcReadFiles.Get(aszFields.GetText(2));
			if (piFile == NULL)
			{
				iFrom = (int32)maszReadFiles.NumElements();
				maszReadFiles.Add(aszFields.GetText(2));
				mcReadFiles.Put(aszFields.GetText(2), &iFrom);
				piFile = mcReadFiles.Get(aszFields.GetText(2));
			}
			psClass = masClasses.Add();
			psClass->iSymbol = (int32)maszReadKeys.NumElements();
			psClass->uiFile = (uint32)*piFile;
			psClass->iLine = atoi(aszFields.GetText(3)) - 1;
			psClass->bTest = aszFields.GetText(4)[0] == '1';
			maszReadKeys.Add(aszFields.GetText(1));
			mcReadClasses.Put(aszFields.GetText(1), &iPlace);
		}
		else if ((aszFields.NumElements() == 5) && (StringCompare(aszFields.GetText(0), "link") == 0))
		{
			iFrom = FindClass(aszFields.GetText(1));
			iTo = FindClass(aszFields.GetText(2));
			iKind = FindKind(aszFields.GetText(3), StrLen(aszFields.GetText(3)));
			bRead = (iFrom >= 0) && (iTo >= 0) && (iKind >= 0);
			if (bRead)
			{
				iPlace = (int32)masRelations.NumElements();
				mcRelationOf.Put(GetRelationKey(iFrom, iTo, iKind), &iPlace);
				psRelation = masRelations.Add();
				psRelation->iFrom = iFrom;
				psRelation->iTo = iTo;
				psRelation->iCount = atoi(aszFields.GetText(4));
				psRelation->uiKind = (uint8)iKind;
			}
		}
		else
		{
			bRead = false;
		}
		aszFields.Kill();
	}
	aszLines.Kill();
	return bRead;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a template, by its name, holds pointers to its argument:
// BaseLib's pointer collections (CArrayTemplatePtr, any name ending Ptr)
// and StandardLib's object collections, which hold Ptrs (CArray, CSet,
// CIndex).
//
//////////////////////////////////////////////////////////////////////////
bool IsClassRelationPointerTemplate(const char* szName, size uiLength)
{
	if ((uiLength >= 3) && (memcmp(&szName[uiLength - 3], "Ptr", 3) == 0))
	{
		return true;
	}
	return ((uiLength == 6) && (memcmp(szName, "CArray", 6) == 0)) || ((uiLength == 4) && (memcmp(szName, "CSet", 4) == 0)) ||
		   ((uiLength == 6) && (memcmp(szName, "CIndex", 6) == 0));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a file is a test's: a folder named Tests is in its path below
// the folder it shares with its solution (a solution's own test input,
// under a Tests folder, isn't all tests).
//
//////////////////////////////////////////////////////////////////////////
bool IsClassRelationTestFile(const char* szFileName, const char* szSolutionFile)
{
	size	uiShared;
	size	i;

	uiShared = 0;
	for (i = 0; (szFileName[i] != '\0') && (szFileName[i] == szSolutionFile[i]); i++)
	{
		if (IsPathSeparator(szFileName[i]))
		{
			uiShared = i + 1;
		}
	}
	for (i = uiShared; szFileName[i] != '\0'; i++)
	{
		if (((i == uiShared) || IsPathSeparator(szFileName[i - 1])) && StringStartsWith(&szFileName[i], "Tests") &&
			IsPathSeparator(szFileName[i + 5]))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// A member's name from its key, without its class or parameters:
// CMap::Draw(CImage*) is Draw, CMap::mcBack mcBack.
//
//////////////////////////////////////////////////////////////////////////
void AppendClassRelationMemberName(const char* szKey, CChars* pszDest)
{
	size	uiEnd;
	size	uiStart;
	size	i;

	for (uiEnd = 0; (szKey[uiEnd] != '\0') && (szKey[uiEnd] != '('); uiEnd++)
	{
	}
	uiStart = 0;
	for (i = 0; i + 1 < uiEnd; i++)
	{
		if ((szKey[i] == ':') && (szKey[i + 1] == ':'))
		{
			uiStart = i + 2;
		}
	}
	pszDest->AppendSubString(szKey, uiStart, uiEnd);
}
