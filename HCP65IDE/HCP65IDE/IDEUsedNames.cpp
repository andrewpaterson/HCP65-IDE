/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela HCP65IDE

Codaphela HCP65IDE is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela HCP65IDE is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela HCP65IDE.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "BaseLib/FileUtil.h"
#include "BaseLib/TextFile.h"
#include "CppCompilerLib/CPPIndex.h"
#include "IndexLib/WorkspaceIncludes.h"
#include "IDEText.h"
#include "IDEUsedNames.h"


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void SIDEUsedName::Init(const char* szSymbol)
{
	szKey.Init(szSymbol);
	uiKind = CPPSK_Namespace;
	asDeclared.Init();
	iAccess = -1;
	iInherited = -1;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void SIDEUsedName::Kill(void)
{
	KillIDELocations(&asDeclared);
	szKey.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEUsedNames::Init(CIDECodeModel* pcModel)
{
	mpcModel = pcModel;
	masNames.Init();
	mszFileName.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEUsedNames::Kill(void)
{
	size	i;

	mszFileName.Kill();
	for (i = 0; i < masNames.NumElements(); i++)
	{
		masNames.Get(i)->Kill();
	}
	masNames.Kill();
	mpcModel = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// What the range names, but its macros (FindMacros).
//
//////////////////////////////////////////////////////////////////////////
void CIDEUsedNames::Find(SIDEFileRange* psRange)
{
	CArrayIDEFileRanges	asRanges;
	CArrayChars			aszKeys;

	mszFileName.Set(psRange->szFileName);
	asRanges.Init();
	asRanges.Add()->Init(psRange->szFileName.Text(), psRange->iLine, psRange->iColumn, psRange->iEndLine, psRange->iEndColumn);
	aszKeys.Init();
	mpcModel->FindSymbolsUsedIn(&asRanges, &aszKeys);
	AddNames(&aszKeys, psRange);
	aszKeys.Kill();
	KillIDEFileRanges(&asRanges);
}


//////////////////////////////////////////////////////////////////////////
//
// The macros the range names, and what their bodies name in turn, which
// the file that expands them needs too: macros and things of no class (a
// member in a macro's body is whichever class's each expansion is in).
//
//////////////////////////////////////////////////////////////////////////
void CIDEUsedNames::FindMacros(SIDEFileRange* psRange, CWorkspaceFileTexts* pcTexts)
{
	CArrayIDEFileRanges	asRanges;
	CArrayChars			aszKeys;
	CArrayChars			aszBodyKeys;
	CTextFile			cFile;
	CChars				szScope;
	SIDEUsedName*		psName;
	SIDELocation*		psLocation;
	const char*			szText;
	size				uiLength;
	size				uiNames;
	size				i;
	size				j;
	int32				iEndLine;

	mszFileName.Set(psRange->szFileName);
	asRanges.Init();
	asRanges.Add()->Init(psRange->szFileName.Text(), psRange->iLine, psRange->iColumn, psRange->iEndLine, psRange->iEndColumn);
	aszKeys.Init();
	mpcModel->FindMacrosUsedIn(&asRanges, &aszKeys);
	while (aszKeys.NumElements() > 0)
	{
		//Those that are new (AddNames leaves out those it has, so this ends), then what the bodies of the solution's name.
		uiNames = masNames.NumElements();
		AddNames(&aszKeys, psRange);
		aszKeys.ReInit();
		KillIDEFileRanges(&asRanges);
		asRanges.Init();
		for (i = uiNames; i < masNames.NumElements(); i++)
		{
			psName = masNames.Get(i);
			for (j = 0; (psName->uiKind == CPPSK_Macro) && (j < psName->asDeclared.NumElements()); j++)
			{
				psLocation = psName->asDeclared.Get(j);
				cFile.Init();
				if ((mpcModel->FindProjectOfFile(psLocation->szFileName.Text()) != WORKSPACE_NO_PROJECT) && pcTexts->GetFileText(psLocation->szFileName.Text(), &cFile, &szText, &uiLength))
				{
					iEndLine = FindMacroEndLine(szText, psLocation->iLine);
					asRanges.Add()->Init(psLocation->szFileName.Text(), psLocation->iLine, psLocation->iColumn + psLocation->iLength, iEndLine, 0);
				}
				cFile.Kill();
			}
		}
		if (asRanges.NumElements() > 0)
		{
			mpcModel->FindMacrosUsedIn(&asRanges, &aszKeys);
			aszBodyKeys.Init();
			mpcModel->FindSymbolsUsedIn(&asRanges, &aszBodyKeys);
			for (i = 0; i < aszBodyKeys.NumElements(); i++)
			{
				szScope.Init();
				GetIDESymbolScope(aszBodyKeys.GetText(i), &szScope);
				if (szScope.Empty())
				{
					aszKeys.Add(aszBodyKeys.GetText(i));
				}
				szScope.Kill();
			}
			aszBodyKeys.Kill();
		}
	}
	aszKeys.Kill();
	KillIDEFileRanges(&asRanges);
}


//////////////////////////////////////////////////////////////////////////
//
// The line after the last of the #define that starts on iLine: the lines
// a backslash continues it on to are its own.
//
//////////////////////////////////////////////////////////////////////////
int32 CIDEUsedNames::FindMacroEndLine(const char* szText, int32 iLine)
{
	size	uiLine;
	size	uiNext;
	size	uiEnd;
	bool	bContinued;

	uiLine = FindIDETextOffset(szText, iLine, 0);
	do
	{
		uiNext = FindIDENextLine(szText, uiLine);
		for (uiEnd = uiNext; (uiEnd > uiLine) && ((szText[uiEnd - 1] == '\n') || (szText[uiEnd - 1] == '\r')); uiEnd--)
		{
		}
		bContinued = (uiEnd > uiLine) && (szText[uiEnd - 1] == '\\') && (szText[uiNext] != '\0');
		uiLine = uiNext;
		iLine++;
	}
	while (bContinued);
	return iLine;
}


//////////////////////////////////////////////////////////////////////////
//
// The symbols paszKeys added, each with where it is declared, but those
// there already, a function's parameters and locals, and what the range
// itself declares.
//
//////////////////////////////////////////////////////////////////////////
void CIDEUsedNames::AddNames(CArrayChars* paszKeys, SIDEFileRange* psRange)
{
	SIDEUsedName*	psName;
	SIDELocation*	psLocation;
	CChars			szScope;
	size			i;
	size			j;
	bool			bSkip;

	for (i = 0; i < paszKeys->NumElements(); i++)
	{
		szScope.Init();
		GetIDESymbolScope(paszKeys->GetText(i), &szScope);
		bSkip = szScope.Contains("(") || (paszKeys->GetText(i)[0] == '@');
		szScope.Kill();
		for (j = 0; (j < masNames.NumElements()) && !bSkip; j++)
		{
			bSkip = masNames.Get(j)->szKey.Equals(paszKeys->GetText(i));
		}
		if (bSkip)
		{
			continue;
		}
		psName = masNames.Add();
		psName->Init(paszKeys->GetText(i));
		mpcModel->GetSymbolDeclarations(paszKeys->GetText(i), &psName->asDeclared, &psName->uiKind);
		for (j = 0; (j < psName->asDeclared.NumElements()) && !bSkip; j++)
		{
			psLocation = psName->asDeclared.Get(j);
			bSkip = psRange->Has(psLocation->szFileName.Text(), psLocation->iLine, psLocation->iColumn);
		}
		if (bSkip)
		{
			psName->Kill();
			masNames.RemoveAt(masNames.NumElements() - 1);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// One function the code is to name, as if the code were in the file that
// defines the function (Merge Duplicates' call of the one it keeps).
//
//////////////////////////////////////////////////////////////////////////
void CIDEUsedNames::AddFunction(const char* szKey, const char* szFileName)
{
	SIDEUsedName*	psName;

	mszFileName.Set(szFileName);
	psName = masNames.Add();
	psName->Init(szKey);
	mpcModel->GetSymbolDeclarations(szKey, &psName->asDeclared, &psName->uiKind);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
size CIDEUsedNames::NumNames(void) const
{
	return masNames.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
// A name taken out: one that goes where the code goes.
//
//////////////////////////////////////////////////////////////////////////
void CIDEUsedNames::Remove(size uiIndex)
{
	masNames.Get(uiIndex)->Kill();
	masNames.RemoveAt(uiIndex);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
SIDEUsedName* CIDEUsedNames::Get(size uiIndex)
{
	return masNames.Get(uiIndex);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a file is a header of an open solution, that code can #include.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEUsedNames::IsSolutionHeader(const char* szFileName)
{
	return IsSourceHeaderFile(szFileName) && (mpcModel->FindProjectOfFile(szFileName) != WORKSPACE_NO_PROJECT);
}


//////////////////////////////////////////////////////////////////////////
//
// What the file szFileName lacks of what the code names, if the code were
// written in it: the headers to #include (paszHeaders), and the names that
// no #include can give it (paszNames), each with the file that has it
// (paszNamesFiles): the code's own file, if it is a source file that has
// the name for itself (a static function; a class, a variable or a macro
// no header has), or a header that #includes szFileName.  Not a member of
// a class that is there itself.
//
//////////////////////////////////////////////////////////////////////////
void CIDEUsedNames::FindMissing(const char* szFileName, CIncludeGraph* pcGraph, CArrayChars* paszHeaders, CArrayChars* paszNames, CArrayChars* paszNamesFiles)
{
	SIDEUsedName*	psName;
	SIDELocation*	psOwn;
	CArrayInt		aiHeaders;
	CChars			szName;
	const char*		szHeader;
	size			uiNames;
	size			i;
	size			j;
	int				iFile;
	int				iHeader;
	bool			bCircular;
	bool			bOwn;

	iFile = pcGraph->Get(szFileName);
	uiNames = paszNames->NumElements();
	aiHeaders.Init();
	for (i = 0; i < masNames.NumElements(); i++)
	{
		psName = masNames.Get(i);
		if ((psName->uiKind == CPPSK_Namespace) || (psName->uiKind == CPPSK_TypeParameter) || (psName->uiKind == CPPSK_BuiltinType))
		{
			//Declared wherever it is named.
			continue;
		}
		psOwn = (IsSourceHeaderFile(mszFileName.Text()) || pcGraph->Reaches(iFile, pcGraph->Get(mszFileName.Text()), -1, NULL)) ? NULL : FindOwn(psName, mszFileName.Text());
		bOwn = psOwn && (psOwn->uiFlags & CPPIF_INTERNAL);
		bCircular = false;
		szHeader = NULL;
		if (!bOwn)
		{
			if (!IsHeaderNeeded(psName, iFile, pcGraph, &szHeader, &bCircular))
			{
				continue;
			}
			//No header has it: the file may declare it too, but a definition in each is two things of one name.
			bOwn = !szHeader && psOwn && (!FindOwn(psName, szFileName) || ((psOwn->uiRole == CPPIR_Definition) && (FindOwn(psName, szFileName)->uiRole == CPPIR_Definition)));
		}
		if (szHeader && !bCircular)
		{
			aiHeaders.AddIfUnique(pcGraph->Get(szHeader));
		}
		else if (szHeader || bOwn)
		{
			szName.Init();
			GetIDEScopedName(psName->szKey.Text() + ((psName->uiKind == CPPSK_Macro) ? 1 : 0), &szName);
			paszNames->Add(szName.Text());
			paszNamesFiles->Add(szHeader ? szHeader : mszFileName.Text());
			szName.Kill();
		}
	}

	RemoveMembers(paszNames, paszNamesFiles, uiNames);

	//One that another of them reaches comes with it.
	for (i = 0; i < aiHeaders.NumElements(); i++)
	{
		iHeader = aiHeaders.GetValue(i);
		for (j = 0; (j < aiHeaders.NumElements()) && (iHeader != -1); j++)
		{
			if ((j != i) && (aiHeaders.GetValue(j) != -1) && pcGraph->Reaches(aiHeaders.GetValue(j), iHeader, -1, NULL))
			{
				iHeader = -1;
				aiHeaders.SetValue(i, -1);
			}
		}
		if (iHeader != -1)
		{
			paszHeaders->Add(pcGraph->GetFileName(iHeader));
		}
	}
	aiHeaders.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The compiler's headers that <> #includes of a file, or of the
// solution's headers it reaches, find, and the name each is #included by
// ("string.h"; empty for one the file is only to be given).
//
//////////////////////////////////////////////////////////////////////////
void CIDEUsedNames::FindSystemIncludes(int iFile, CIncludeGraph* pcGraph, CArrayInt* paiSystem, CArrayChars* paszSystem)
{
	CArrayInt	aiFiles;
	const char*	szSystem;
	size		i;
	size		j;
	int			iIncluded;

	aiFiles.Init();
	aiFiles.Add(iFile);
	for (i = 0; i < aiFiles.NumElements(); i++)
	{
		for (j = 0; j < pcGraph->NumIncludes(aiFiles.GetValue(i)); j++)
		{
			iIncluded = pcGraph->GetInclude(aiFiles.GetValue(i), j);
			szSystem = pcGraph->GetSystemName(aiFiles.GetValue(i), j);
			if ((szSystem[0] == '\0') && !pcGraph->IsOpaque(iIncluded))
			{
				aiFiles.AddIfUnique(iIncluded);
			}
			else if (paiSystem->Find(iIncluded) == ARRAY_ELEMENT_NOT_FOUND)
			{
				paiSystem->Add(iIncluded);
				paszSystem->Add(szSystem);
			}
		}
	}
	aiFiles.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// What the file szFileName lacks of the compiler's own things the code
// names (strlen), if the code were written in it: the <> #includes that
// bring them ("string.h"), of those the code's own file has, or has
// through its headers.  The one the fewest #includes lead from to the
// header that declares the thing, so <math.h> brings sin and not
// <stdlib.h>.  The file has a thing if one of its <> #includes leads to
// it as shortly, or by none in an #if.  pcGraph follows the compiler's
// headers (FollowSystem), and is given them.
//
//////////////////////////////////////////////////////////////////////////
void CIDEUsedNames::FindMissingSystem(const char* szFileName, CIncludeGraph* pcGraph, CArrayChars* paszIncludes)
{
	SIDEUsedName*	psName;
	SIDELocation*	psLocation;
	CArrayInt		aiSystem;
	CArrayInt		aiHad;
	CArrayInt		aiFound;
	CArrayInt		aiDeclared;
	CArrayChars		aszSystem;
	CArrayChars		aszHad;
	size			i;
	size			j;
	size			uiNearest;
	int				iFile;
	int				iPass;
	int				iDistance;
	int				iNearest;
	bool			bHas;

	iFile = pcGraph->Get(szFileName);
	aiSystem.Init();
	aszSystem.Init();
	FindSystemIncludes(pcGraph->Get(mszFileName.Text()), pcGraph, &aiSystem, &aszSystem);
	aiHad.Init();
	aszHad.Init();
	FindSystemIncludes(iFile, pcGraph, &aiHad, &aszHad);

	//First what an #include finds the header of; then what only comes with one, if none of those has it.
	aiFound.Init();
	for (iPass = 0; iPass < 2; iPass++)
	{
		for (i = 0; i < masNames.NumElements(); i++)
		{
			psName = masNames.Get(i);
			if ((psName->uiKind == CPPSK_Namespace) || (psName->uiKind == CPPSK_TypeParameter) || (psName->uiKind == CPPSK_BuiltinType))
			{
				continue;
			}
			aiDeclared.Init();
			bHas = false;
			for (j = 0; (j < psName->asDeclared.NumElements()) && !bHas; j++)
			{
				psLocation = psName->asDeclared.Get(j);
				aiDeclared.AddIfUnique(pcGraph->Get(psLocation->szFileName.Text()));
				bHas = (mpcModel->FindProjectOfFile(psLocation->szFileName.Text()) != WORKSPACE_NO_PROJECT);
			}

			iNearest = -1;
			uiNearest = 0;
			for (j = 0; (j < aiSystem.NumElements()) && !bHas; j++)
			{
				iDistance = aszSystem.GetText(j)[0] ? pcGraph->FindDistance(aiSystem.GetValue(j), &aiDeclared, true) : -1;
				if ((iDistance != -1) && ((iNearest == -1) || (iDistance < iNearest)))
				{
					iNearest = iDistance;
					uiNearest = j;
				}
			}
			bHas = bHas || (iNearest == -1) || ((iPass == 0) && (iNearest > 0));
			for (j = 0; (j < aiHad.NumElements()) && !bHas; j++)
			{
				iDistance = pcGraph->FindDistance(aiHad.GetValue(j), &aiDeclared, true);
				bHas = (iDistance != -1) && ((iDistance <= iNearest) || (pcGraph->FindDistance(aiHad.GetValue(j), &aiDeclared, false) != -1));
			}
			if (!bHas)
			{
				aiFound.Add(aiSystem.GetValue(uiNearest));
				aiHad.Add(aiSystem.GetValue(uiNearest));
			}
			aiDeclared.Kill();
		}
	}
	for (i = 0; i < aiSystem.NumElements(); i++)
	{
		if (aiFound.Find(aiSystem.GetValue(i)) != ARRAY_ELEMENT_NOT_FOUND)
		{
			paszIncludes->Add(aszSystem.GetText(i));
			pcGraph->AddInclude(iFile, aiSystem.GetValue(i));
		}
	}
	aiFound.Kill();
	aszHad.Kill();
	aiHad.Kill();
	aszSystem.Kill();
	aiSystem.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// What the code names that its own file declares only after iLine, and has
// from no header: what code written there can't name.  Not a member of the
// class szInClass, whose functions can name what it declares after them.
//
//////////////////////////////////////////////////////////////////////////
void CIDEUsedNames::FindLater(int32 iLine, const char* szInClass, CIncludeGraph* pcGraph, CArrayChars* paszNames)
{
	SIDEUsedName*	psName;
	SIDELocation*	psLocation;
	CChars			szScope;
	const char*		szHeader;
	size			uiNames;
	size			i;
	size			j;
	int				iFile;
	bool			bLater;
	bool			bBefore;

	iFile = pcGraph->Get(mszFileName.Text());
	uiNames = paszNames->NumElements();
	for (i = 0; i < masNames.NumElements(); i++)
	{
		psName = masNames.Get(i);
		bLater = false;
		bBefore = false;
		for (j = 0; j < psName->asDeclared.NumElements(); j++)
		{
			psLocation = psName->asDeclared.Get(j);
			if (StringInsensitiveCompare(psLocation->szFileName.Text(), mszFileName.Text()) == 0)
			{
				bLater |= (psLocation->iLine > iLine);
				bBefore |= (psLocation->iLine <= iLine);
			}
		}
		szScope.Init();
		GetIDESymbolScope(psName->szKey.Text(), &szScope);
		if (bLater && !bBefore && (psName->uiKind != CPPSK_Namespace) && (szScope.Empty() || !szScope.Equals(szInClass)))
		{
			//A header that isn't the file itself may declare it.
			for (j = 0; (j < psName->asDeclared.NumElements()) && bLater; j++)
			{
				szHeader = psName->asDeclared.Get(j)->szFileName.Text();
				bLater = (StringInsensitiveCompare(szHeader, mszFileName.Text()) == 0) || !pcGraph->Reaches(iFile, pcGraph->Get(szHeader), -1, NULL);
			}
			if (bLater)
			{
				szScope.Clear();
				GetIDEScopedName(psName->szKey.Text() + ((psName->uiKind == CPPSK_Macro) ? 1 : 0), &szScope);
				paszNames->Add(szScope.Text());
			}
		}
		szScope.Kill();
	}
	RemoveMembers(paszNames, NULL, uiNames);
}


//////////////////////////////////////////////////////////////////////////
//
// The names from uiFirst on that are members of a class that is among them
// taken out, as they say no more than it does, with the file of each
// (paszNamesFiles, if not NULL).
//
//////////////////////////////////////////////////////////////////////////
void CIDEUsedNames::RemoveMembers(CArrayChars* paszNames, CArrayChars* paszNamesFiles, size uiFirst)
{
	CChars	szScope;
	size	i;

	for (i = paszNames->NumElements(); i > uiFirst; i--)
	{
		szScope.Init();
		GetIDESymbolScope(paszNames->GetText(i - 1), &szScope);
		if (!szScope.Empty() && paszNames->Contains(szScope.Text()))
		{
			paszNames->Remove(i - 1);
			if (paszNamesFiles)
			{
				paszNamesFiles->Remove(i - 1);
			}
		}
		szScope.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Where a file declares a name: its definition of it, if it has one.  NULL
// if it doesn't.
//
//////////////////////////////////////////////////////////////////////////
SIDELocation* CIDEUsedNames::FindOwn(SIDEUsedName* psName, const char* szFileName)
{
	SIDELocation*	psLocation;
	SIDELocation*	psFound;
	size			i;

	psFound = NULL;
	for (i = 0; i < psName->asDeclared.NumElements(); i++)
	{
		psLocation = psName->asDeclared.Get(i);
		if ((StringInsensitiveCompare(psLocation->szFileName.Text(), szFileName) == 0) && (!psFound || (psLocation->uiRole == CPPIR_Definition)))
		{
			psFound = psLocation;
		}
	}
	return psFound;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether nothing iFile #includes has the name: true, with the header of
// the solution that declares it (a class's or an enum's is the one that
// defines it, if one does), or none if no header of it does.  *pbCircular:
// each that does #includes iFile, so can't be #included by it.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEUsedNames::IsHeaderNeeded(SIDEUsedName* psName, int iFile, CIncludeGraph* pcGraph, const char** pszHeader, bool* pbCircular)
{
	SIDELocation*	psLocation;
	size			i;
	int				iDeclared;
	bool			bDefined;

	bDefined = false;
	for (i = 0; (i < psName->asDeclared.NumElements()) && !bDefined; i++)
	{
		psLocation = psName->asDeclared.Get(i);
		bDefined = (IsCPPClassKind(psName->uiKind) || (psName->uiKind == CPPSK_Enum)) && (psLocation->uiRole == CPPIR_Definition) && IsSourceHeaderFile(psLocation->szFileName.Text());
	}
	*pszHeader = NULL;
	*pbCircular = false;
	for (i = 0; i < psName->asDeclared.NumElements(); i++)
	{
		psLocation = psName->asDeclared.Get(i);
		if (!IsSourceHeaderFile(psLocation->szFileName.Text()) || (bDefined && (psLocation->uiRole != CPPIR_Definition)))
		{
			continue;
		}
		iDeclared = pcGraph->Get(psLocation->szFileName.Text());
		if ((iDeclared == iFile) || pcGraph->Reaches(iFile, iDeclared, -1, NULL))
		{
			return false;
		}
		if ((*pszHeader && !*pbCircular) || !IsSolutionHeader(psLocation->szFileName.Text()))
		{
			continue;
		}
		*pszHeader = psLocation->szFileName.Text();
		*pbCircular = pcGraph->Reaches(iDeclared, iFile, -1, NULL);
	}
	return true;
}
