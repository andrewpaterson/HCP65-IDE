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
#include <string.h>
#include "BaseLib/StringHelper.h"
#include "BaseLib/TextFile.h"
#include "CppCompilerLib/CPPIndex.h"
#include "BuildLib/BuildWorkspace.h"
#include "WorkspaceIndex.h"
#include "ClassRelations.h"


//The kinds' names, in EClassRelationKind's order (Print).
static const char* gaszClassRelationKinds[] = { "base", "value", "pointer", "contains", "uses", NULL };


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CClassRelations::Init(void)
{
	mpcIndex = NULL;
	masClasses.Init();
	masRelations.Init();
	maiClassOf.Init();
	mcRelationOf.Init();
	mcFieldLines.Init();
	mcTypedefLines.Init();
	maaiTypedefTargets.Init();
	mcTypedefTargetsOf.Init();
	maszTexts.Init();
	maaiLines.Init();
	maiTextOf.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CClassRelations::Kill(void)
{
	size	i;

	maiTextOf.Kill();
	for (i = 0; i < maaiLines.NumElements(); i++)
	{
		maaiLines.Get(i)->Kill();
	}
	maaiLines.Kill();
	maszTexts.Kill();
	mcTypedefTargetsOf.Kill();
	for (i = 0; i < maaiTypedefTargets.NumElements(); i++)
	{
		maaiTypedefTargets.Get(i)->Kill();
	}
	maaiTypedefTargets.Kill();
	mcTypedefLines.Kill();
	mcFieldLines.Kill();
	mcRelationOf.Kill();
	maiClassOf.Kill();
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
	FindLinks();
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
				mcFieldLines.Put(GetLineKey(psLocation->uiFile, psLocation->iLine), &iClass);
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
// The classes each typedef names, and how: "typedef CArrayTemplate<SFoo>
// CArrayFoos;" contains SFoo, "typedef SFoo* PFoo;" points at it.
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
			eKind = FindHeldKind(psLocation, psLocation->uiUsage);
			piTargets = mcTypedefTargetsOf.Get(*piTypedef);
			if (piTargets == NULL)
			{
				iTargets = (int32)maaiTypedefTargets.NumElements();
				maaiTypedefTargets.Add()->Init();
				mcTypedefTargetsOf.Put(*piTypedef, &iTargets);
				piTargets = &iTargets;
			}
			paiTargets = maaiTypedefTargets.Get(*piTargets);
			paiTargets->AddIfUnique((int)((i << 3) | eKind));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The links: each class's bases, then each place in a class's body that
// names a class or a typedef of classes.
//
//////////////////////////////////////////////////////////////////////////
void CClassRelations::FindLinks(void)
{
	CCPPIndexSymbol*	pcSymbol;
	SCPPIndexLocation*	psLocation;
	int32*				piClass;
	size				i;
	size				j;
	int32				iTo;
	int32				iFrom;
	int32				iBase;
	bool				bTypedef;
	EClassRelationKind	eKind;

	for (i = 0; i < masClasses.NumElements(); i++)
	{
		pcSymbol = mpcIndex->GetSymbol(masClasses.Get(i)->iSymbol);
		for (j = 0; j < pcSymbol->maiBases.NumElements(); j++)
		{
			iBase = maiClassOf.GetValue(pcSymbol->maiBases.GetValue(j));
			if (iBase >= 0)
			{
				AddLink((int32)i, iBase, CRK_Base);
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
			if (iFrom < 0)
			{
				continue;
			}
			if (psLocation->uiUsage == CPPUT_Field)
			{
				eKind = FindHeldKind(psLocation, CPPUT_Field);
			}
			else if (psLocation->uiUsage == CPPUT_TemplateArgument)
			{
				if (mcTypedefLines.Get(GetLineKey(psLocation->uiFile, psLocation->iLine)))
				{
					continue;
				}
				piClass = mcFieldLines.Get(GetLineKey(psLocation->uiFile, psLocation->iLine));
				eKind = (piClass && (*piClass == iFrom)) ? FindHeldKind(psLocation, CPPUT_TemplateArgument) : CRK_Uses;
			}
			else if ((psLocation->uiUsage == CPPUT_Parameter) || (psLocation->uiUsage == CPPUT_Function))
			{
				eKind = CRK_Uses;
			}
			else
			{
				continue;
			}

			if (bTypedef)
			{
				AddTypedefLinks(iFrom, (int32)i, eKind);
			}
			else
			{
				AddLink(iFrom, iTo, eKind);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A link from one class to another by a kind, counted again if found
// before.  A class's links to itself are left out.
//
//////////////////////////////////////////////////////////////////////////
void CClassRelations::AddLink(int32 iFrom, int32 iTo, EClassRelationKind eKind)
{
	SClassRelation*	psRelation;
	int32*			piRelation;
	int32			iRelation;

	if (iFrom == iTo)
	{
		return;
	}
	piRelation = mcRelationOf.Get(GetRelationKey(iFrom, iTo, eKind));
	if (piRelation)
	{
		masRelations.Get(*piRelation)->iCount++;
		return;
	}
	iRelation = (int32)masRelations.NumElements();
	mcRelationOf.Put(GetRelationKey(iFrom, iTo, eKind), &iRelation);
	psRelation = masRelations.Add();
	psRelation->iFrom = iFrom;
	psRelation->iTo = iTo;
	psRelation->iCount = 1;
	psRelation->uiKind = (uint8)eKind;
}


//////////////////////////////////////////////////////////////////////////
//
// The links a typedef used by a class makes: to each class it names, as
// the typedef holds it unless it holds it by value, when it is as the
// typedef is used; a typedef only used (a parameter's) is used.
//
//////////////////////////////////////////////////////////////////////////
void CClassRelations::AddTypedefLinks(int32 iFrom, int32 iTypedef, EClassRelationKind eUsed)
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
		if ((eUsed == CRK_Uses) || (eKind == CRK_Value))
		{
			eKind = eUsed;
		}
		AddLink(iFrom, (int32)(iTarget >> 3), eKind);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How a field's type holds the class a place names: a pointer if a * or
// & follows it, or if it is Ptr<>'s argument; in a template if it is
// another template's argument; else by value.
//
//////////////////////////////////////////////////////////////////////////
EClassRelationKind CClassRelations::FindHeldKind(SCPPIndexLocation* psLocation, uint8 uiUsage)
{
	const char*	szText;
	size		uiLine;
	size		uiAt;
	size		uiEnd;

	szText = GetText(psLocation->uiFile, psLocation->iLine, &uiLine);
	if (uiUsage == CPPUT_TemplateArgument)
	{
		if (szText == NULL)
		{
			return CRK_Contains;
		}
		uiAt = uiLine + (size)psLocation->iColumn;
		while ((uiAt > uiLine) && ((szText[uiAt - 1] == ' ') || (szText[uiAt - 1] == '\t')))
		{
			uiAt--;
		}
		if ((uiAt == uiLine) || (szText[uiAt - 1] != '<'))
		{
			return CRK_Contains;
		}
		uiEnd = uiAt - 1;
		while ((uiEnd > uiLine) && ((szText[uiEnd - 1] == ' ') || (szText[uiEnd - 1] == '\t')))
		{
			uiEnd--;
		}
		uiAt = uiEnd;
		while ((uiAt > uiLine) && IsAsciiNameCharacter(szText[uiAt - 1]))
		{
			uiAt--;
		}
		return ((uiEnd - uiAt == 3) && (memcmp(&szText[uiAt], "Ptr", 3) == 0)) ? CRK_Pointer : CRK_Contains;
	}

	if (szText == NULL)
	{
		return CRK_Value;
	}
	uiAt = uiLine + (size)psLocation->iColumn + (size)psLocation->iLength;
	while ((szText[uiAt] == ' ') || (szText[uiAt] == '\t'))
	{
		uiAt++;
	}
	if (StringStartsWith(&szText[uiAt], "const") && !IsAsciiNameCharacter(szText[uiAt + 5]))
	{
		uiAt += 5;
		while ((szText[uiAt] == ' ') || (szText[uiAt] == '\t'))
		{
			uiAt++;
		}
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
	return mpcIndex->GetSymbol(masClasses.Get(uiIndex)->iSymbol)->mszKey.Text();
}


//////////////////////////////////////////////////////////////////////////
//
// A class's place by its key, -1 if it isn't one of the classes.
//
//////////////////////////////////////////////////////////////////////////
int32 CClassRelations::FindClass(const char* szKey)
{
	int	iSymbol;

	iSymbol = mpcIndex ? mpcIndex->FindSymbolIndex(szKey) : -1;
	return (iSymbol >= 0) ? maiClassOf.GetValue(iSymbol) : -1;
}


//////////////////////////////////////////////////////////////////////////
//
// How many places link the two classes by the kind, 0 if none do.
//
//////////////////////////////////////////////////////////////////////////
int32 CClassRelations::GetCount(int32 iFrom, int32 iTo, EClassRelationKind eKind)
{
	int32*	piRelation;

	piRelation = mcRelationOf.Get(GetRelationKey(iFrom, iTo, eKind));
	return piRelation ? masRelations.Get(*piRelation)->iCount : 0;
}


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
	while ((uiRoot > 0) && ((szRoot[uiRoot - 1] == '/') || (szRoot[uiRoot - 1] == '\\')))
	{
		uiRoot--;
	}
	aszLines.Init();
	for (i = 0; i < masClasses.NumElements(); i++)
	{
		psClass = masClasses.Get(i);
		szFile = mpcIndex->GetFileName(psClass->uiFile);
		if ((uiRoot > 0) && (memcmp(szFile, szRoot, uiRoot) == 0) && ((szFile[uiRoot] == '/') || (szFile[uiRoot] == '\\')))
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
		if ((szFileName[i] == '/') || (szFileName[i] == '\\'))
		{
			uiShared = i + 1;
		}
	}
	for (i = uiShared; szFileName[i] != '\0'; i++)
	{
		if (((i == uiShared) || (szFileName[i - 1] == '/') || (szFileName[i - 1] == '\\')) &&
			StringStartsWith(&szFileName[i], "Tests") && ((szFileName[i + 5] == '/') || (szFileName[i + 5] == '\\')))
		{
			return true;
		}
	}
	return false;
}
