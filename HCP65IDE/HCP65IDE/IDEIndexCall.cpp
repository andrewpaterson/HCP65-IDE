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
#include <stdlib.h>
#include <string.h>
#include "BaseLib/StringHelper.h"
#include "ClaudeLib/IndexTools.h"
#include "CppCompilerLib/CPPNameCharacters.h"
#include "IndexLib/SymbolTable.h"
#include "IDEContent.h"
#include "IDEHierarchy.h"
#include "IDEIndexCall.h"


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEIndexCall::Init(CIDEContent* pcContent, CIndexRequest* pcRequest, CIndexAnswer* pcAnswer)
{
	mpcContent = pcContent;
	mpcRequest = pcRequest;
	mpcAnswer = pcAnswer;
	mcLines.Init(&pcContent->GetDocuments());
	maszKeys.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEIndexCall::Kill(void)
{
	maszKeys.Kill();
	mcLines.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The answer written: the workspace's name first, so that the wrong IDE
// having answered shows, then what the tool found, then what is to be known
// of it: the lines that aren't the files' own, and what isn't in it.
//
//////////////////////////////////////////////////////////////////////////
void CIDEIndexCall::Answer(const char* szWorkspace)
{
	EIndexTool	eTool;
	CChars		szLine;

	szLine.Init("Workspace ");
	szLine.Append(szWorkspace)->Append('.');
	mpcAnswer->AddLine(szLine.Text());
	szLine.Kill();

	if (!FindIndexTool(mpcRequest->mszTool.Text(), &eTool))
	{
		Refuse("There is no tool called ", mpcRequest->mszTool.Text(), ".");
		return;
	}
	switch (eTool)
	{
	case IT_FindSymbol:		FindSymbol();		break;
	case IT_FindDefinition:	FindDefinition();	break;
	case IT_FindUsages:		FindUsages();		break;
	case IT_FindPages:		FindPages();		break;
	case IT_FindHierarchy:	FindHierarchy();	break;
	case IT_FindCallers:	FindCallers();		break;
	default:				break;
	}
	AddUnsaved();
	AddNotIndexed();
}


//////////////////////////////////////////////////////////////////////////
//
// The call fails, for a reason in up to four parts, after the workspace's
// name.
//
//////////////////////////////////////////////////////////////////////////
void CIDEIndexCall::Refuse(const char* szFirst, const char* szSecond, const char* szThird, const char* szFourth)
{
	CChars	szText;

	szText.Init(mpcAnswer->GetText());
	szText.Append(szFirst)->Append(szSecond)->Append(szThird)->Append(szFourth)->Append('\n');
	mpcAnswer->SetError(szText.Text());
	szText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The symbols the call's arguments name (maszKeys).  False, and the call
// refused, if they name none.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEIndexCall::FindSymbols(void)
{
	const char*	szSymbol;
	const char*	szAt;

	szSymbol = mpcRequest->mcArguments.Get(INDEX_ARGUMENT_SYMBOL);
	szAt = mpcRequest->mcArguments.Get(INDEX_ARGUMENT_AT);
	if (!StrEmpty(szAt))
	{
		return FindSymbolsAt(szAt, szSymbol);
	}
	if (StrEmpty(szSymbol))
	{
		Refuse("Say which symbol: \"symbol\", its name, or \"at\", a file and line it is written on.");
		return false;
	}
	return FindSymbolsNamed(szSymbol);
}


//////////////////////////////////////////////////////////////////////////
//
// The symbols szName names.  False if it names none, the call refused, or
// several things, which are listed for one of them to be asked for.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEIndexCall::FindSymbolsNamed(const char* szName)
{
	CArrayIDETargets	asTargets;
	CChars				szLine;
	ESymbolNameFound	eFound;
	size				i;

	eFound = mpcContent->GetCodeModel()->FindNamed(szName, &maszKeys);
	if (eFound == SNF_None)
	{
		Refuse("The index has no symbol called ", szName, ". find_symbol finds one by part of its name.");
	}
	else if (eFound == SNF_Several)
	{
		szLine.Init(szName);
		szLine.Append(" is several things. Ask for one by its name here, or with \"at\", its file and line:");
		mpcAnswer->AddLine(szLine.Text());
		szLine.Kill();
		asTargets.Init();
		for (i = 0; (i < maszKeys.NumElements()) && (i < IDE_INDEX_SYMBOLS); i++)
		{
			mpcContent->GetCodeModel()->FindTarget(maszKeys.GetText(i), &asTargets);
		}
		AddTargets(&asTargets, maszKeys.NumElements());
		KillIDETargets(&asTargets);
	}
	return eFound == SNF_One;
}


//////////////////////////////////////////////////////////////////////////
//
// The symbols of the line szAt names ("BaseLib/Chars.cpp:120"): with szName
// (NULL or empty for none given) those of that name, else what the line
// declares, or if it declares nothing everything named on it.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEIndexCall::FindSymbolsAt(const char* szAt, const char* szName)
{
	CChars		szFile;
	CArrayChars	aszNamed;
	CArrayChars	aszDeclared;
	int32		iLine;
	bool		bFound;

	szFile.Init();
	if (!FindPlace(szAt, &szFile, &iLine))
	{
		szFile.Kill();
		return false;
	}

	aszNamed.Init();
	aszDeclared.Init();
	FindSymbolsOnLine(szFile.Text(), iLine, &aszNamed, &aszDeclared);
	if (!StrEmpty(szName))
	{
		KeepNamed(&aszNamed, szName);
		maszKeys.Copy(&aszNamed);
	}
	else
	{
		maszKeys.Copy((aszDeclared.NumElements() > 0) ? &aszDeclared : &aszNamed);
	}
	bFound = maszKeys.NumElements() > 0;
	if (!bFound)
	{
		if (!StrEmpty(szName))
		{
			Refuse(szName, " isn't named on the line ", szAt, ".");
		}
		else
		{
			Refuse("The index has no symbol named on the line ", szAt, ".");
		}
	}
	aszDeclared.Kill();
	aszNamed.Kill();
	szFile.Kill();
	return bFound;
}


//////////////////////////////////////////////////////////////////////////
//
// The file and line (0 based) szAt names, the file by its path or the end of
// it.  False, and the call refused, if it isn't a file and a line, or names
// no file or more than one.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEIndexCall::FindPlace(const char* szAt, CChars* pszFile, int32* piLine)
{
	CArrayChars	aszFiles;
	CChars		szName;
	CChars		szFound;
	const char*	szColon;
	size		i;
	bool		bFound;

	szColon = strrchr(szAt, ':');
	*piLine = szColon ? atoi(szColon + 1) - 1 : -1;
	if ((*piLine < 0) || (szColon == szAt))
	{
		Refuse("\"at\" is a file and a line, \"BaseLib/Chars.cpp:120\", not ", szAt, ".");
		return false;
	}

	szName.Init();
	szName.AppendSubString(szAt, szColon);
	aszFiles.Init();
	mpcContent->GetCodeModel()->FindFilesNamed(szName.Text(), &aszFiles);
	bFound = aszFiles.NumElements() == 1;
	if (bFound)
	{
		pszFile->Set(aszFiles.GetText(0));
	}
	else if (aszFiles.NumElements() == 0)
	{
		Refuse("The open solutions have no file called ", szName.Text(), ".");
	}
	else
	{
		szFound.Init();
		for (i = 0; i < aszFiles.NumElements(); i++)
		{
			szFound.Append('\n')->Append(aszFiles.GetText(i));
		}
		Refuse(szName.Text(), " is several files; give more of the path:", szFound.Text());
		szFound.Kill();
	}
	aszFiles.Kill();
	szName.Kill();
	return bFound;
}


//////////////////////////////////////////////////////////////////////////
//
// The symbols the index has on a line, each once in the order they are
// written: all of them, and those the line declares or defines.  Of those a
// function's parameters are left out when it declares the function too.
//
//////////////////////////////////////////////////////////////////////////
void CIDEIndexCall::FindSymbolsOnLine(const char* szFile, int32 iLine, CArrayChars* paszNamed, CArrayChars* paszDeclared)
{
	CChars		szCode;
	CChars		szKey;
	CArrayChars	aszLocals;
	size		uiTrimmed;
	size		i;
	int			iColumn;
	uint8		uiKind;
	uint8		uiRole;
	bool		bBefore;
	bool		bName;

	szCode.Init();
	mcLines.AppendLine(szFile, iLine, &szCode, &uiTrimmed);
	aszLocals.Init();
	bBefore = false;
	for (i = 0; i < (size)szCode.Length(); i++)
	{
		bName = IsIdentifierCharacter(szCode.GetChar(i));
		if (bName && !bBefore)
		{
			iColumn = (int)(uiTrimmed + i);
			szKey.Init();
			if (mpcContent->GetCodeModel()->GetSymbolAt(szFile, iLine, iColumn, &szKey, &uiKind))
			{
				paszNamed->AddIfUnique(szKey.Text());
				if (mpcContent->GetCodeModel()->FindRoleAt(szFile, iLine, iColumn, &uiRole) && (uiRole != CPPIR_Reference))
				{
					((szKey.GetChar(0) == '@') ? &aszLocals : paszDeclared)->AddIfUnique(szKey.Text());
				}
			}
			szKey.Kill();
		}
		bBefore = bName;
	}
	if (paszDeclared->NumElements() == 0)
	{
		paszDeclared->Copy(&aszLocals);
	}
	aszLocals.Kill();
	szCode.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Those of the keys whose symbol is called szName: its name alone, or with
// its scopes, or its whole key.
//
//////////////////////////////////////////////////////////////////////////
void CIDEIndexCall::KeepNamed(CArrayChars* paszKeys, const char* szName)
{
	CChars		szSymbol;
	CChars		szScoped;
	const char*	szKey;
	size		i;

	for (i = paszKeys->NumElements(); i > 0; i--)
	{
		szKey = paszKeys->GetText(i - 1);
		szSymbol.Init();
		GetIDESymbolName(szKey, &szSymbol);
		szScoped.Init();
		GetIDEScopedName(szKey, &szScoped);
		if (!szSymbol.Equals(szName) && !szScoped.Equals(szName) && (StringCompare(szKey, szName) != 0))
		{
			paszKeys->Remove(i - 1);
		}
		szScoped.Kill();
		szSymbol.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// find_definition: where each of the symbols is defined and declared, and
// what it overrides.
//
//////////////////////////////////////////////////////////////////////////
void CIDEIndexCall::FindDefinition(void)
{
	size	i;

	if (!FindSymbols())
	{
		return;
	}
	for (i = 0; i < maszKeys.NumElements(); i++)
	{
		AddDefinition(maszKeys.GetText(i));
	}
	mpcAnswer->AddCut("Ask for one of the symbols by its whole name.");
}


//////////////////////////////////////////////////////////////////////////
//
// A symbol's definitions, then its declarations.  A class that is defined
// has its other declarations only counted: a class named in many headers
// is declared in each.
//
//////////////////////////////////////////////////////////////////////////
void CIDEIndexCall::AddDefinition(const char* szKey)
{
	CArrayIDELocations	asLocations;
	SIDELocation*		psLocation;
	CChars				szLine;
	size				uiDefined;
	size				i;
	uint8				uiKind;

	asLocations.Init();
	if (mpcContent->GetCodeModel()->GetSymbolDeclarations(szKey, &asLocations, &uiKind))
	{
		SortIDELocations(&asLocations);
		AddSymbolLine(szKey, uiKind);
		uiDefined = 0;
		for (i = 0; i < asLocations.NumElements(); i++)
		{
			psLocation = asLocations.Get(i);
			if (psLocation->uiRole == CPPIR_Definition)
			{
				AddPlace(psLocation, "definition");
				uiDefined++;
			}
		}
		//noinspection HelperBypassed: the kinds whose declarations have no members, not those a naming check looks at.
		if ((uiDefined > 0) && (IsCPPClassKind(uiKind) || (uiKind == CPPSK_Enum)))
		{
			if (asLocations.NumElements() > uiDefined)
			{
				szLine.Init("Named before that, without its members, in ");
				szLine.Append((uint64)(asLocations.NumElements() - uiDefined))->Append((asLocations.NumElements() - uiDefined == 1) ? " place." : " places.");
				mpcAnswer->AddLine(szLine.Text());
				szLine.Kill();
			}
		}
		else
		{
			for (i = 0; i < asLocations.NumElements(); i++)
			{
				psLocation = asLocations.Get(i);
				if (psLocation->uiRole != CPPIR_Definition)
				{
					AddPlace(psLocation, "declaration");
				}
			}
		}
		if (IsCPPFunctionKind(uiKind))
		{
			AddOverridden(szKey);
		}
	}
	KillIDELocations(&asLocations);
}


//////////////////////////////////////////////////////////////////////////
//
// The functions of its class's bases that a virtual function overrides, the
// nearest first.
//
//////////////////////////////////////////////////////////////////////////
void CIDEIndexCall::AddOverridden(const char* szKey)
{
	CArrayIDETargets	asTargets;
	SIDETarget*			psTarget;
	CChars				szWhat;
	size				i;

	asTargets.Init();
	if (mpcContent->GetCodeModel()->FindSuperMethods(szKey, &asTargets) > 0)
	{
		mpcAnswer->AddLine("It overrides:");
		for (i = 0; i < asTargets.NumElements(); i++)
		{
			psTarget = asTargets.Get(i);
			szWhat.Init();
			GetIDEIndexName(psTarget->szKey.Text(), &szWhat);
			AddPlace(&psTarget->sLocation, szWhat.Text());
			szWhat.Kill();
		}
	}
	KillIDETargets(&asTargets);
}


//////////////////////////////////////////////////////////////////////////
//
// find_symbol: the symbols whose names match a pattern, the best first.
//
//////////////////////////////////////////////////////////////////////////
void CIDEIndexCall::FindSymbol(void)
{
	CArrayIDETargets	asTargets;
	const char*			szPattern;
	size				uiFound;

	szPattern = mpcRequest->mcArguments.Get(INDEX_ARGUMENT_PATTERN);
	if (StrEmpty(szPattern))
	{
		Refuse("Say what to find: \"pattern\", part of a symbol's name.");
		return;
	}
	asTargets.Init();
	uiFound = mpcContent->GetCodeModel()->FindMatching(szPattern, IDE_INDEX_SYMBOLS, &asTargets);
	if (uiFound == 0)
	{
		Refuse("No symbol in the open solutions' files has a name that matches ", szPattern, ".");
	}
	AddTargets(&asTargets, uiFound);
	KillIDETargets(&asTargets);
}


//////////////////////////////////////////////////////////////////////////
//
// Symbols listed, each with its kind and where it is defined, or declared:
// the first of uiFound.
//
//////////////////////////////////////////////////////////////////////////
void CIDEIndexCall::AddTargets(CArrayIDETargets* pasTargets, size uiFound)
{
	SIDETarget*	psTarget;
	CChars		szLine;
	size		i;

	for (i = 0; i < pasTargets->NumElements(); i++)
	{
		psTarget = pasTargets->Get(i);
		szLine.Init();
		AppendSymbol(&szLine, psTarget->szKey.Text(), psTarget->uiKind);
		szLine.Append(": ")->Append(psTarget->sLocation.szFileName)->Append(':')->Append(psTarget->sLocation.iLine + 1);
		mpcAnswer->AddItem(szLine.Text());
		szLine.Kill();
	}
	mpcAnswer->AddLeftOut((uiFound > pasTargets->NumElements()) ? uiFound - pasTargets->NumElements() : 0);
	mpcAnswer->AddCut("Give more of the name.");
}


//////////////////////////////////////////////////////////////////////////
//
// find_usages: the uses of the symbols, each with the function it is in and
// how it uses them; only those in a folder and of some kinds if asked.
//
//////////////////////////////////////////////////////////////////////////
void CIDEIndexCall::FindUsages(void)
{
	CArrayMemberUsages	asUsages;
	CArrayChars			aszOverrides;
	CArrayInt			aiKinds;
	const char*			szFolder;
	size				uiUses;

	aiKinds.Init();
	if (FindKinds(&aiKinds) && FindSymbols())
	{
		szFolder = mpcRequest->mcArguments.Get(INDEX_ARGUMENT_FOLDER);
		asUsages.Init();
		aszOverrides.Init();
		uiUses = mpcContent->GetCodeModel()->FindUses(&maszKeys, &aszOverrides, &asUsages);
		KeepUsages(&asUsages, szFolder, &aiKinds);
		AddUsedSymbols(&aszOverrides);
		AddUsageCount(uiUses, asUsages.NumElements(), szFolder, mpcRequest->mcArguments.Get(INDEX_ARGUMENT_KIND));
		AddUsages(&asUsages, maszKeys.NumElements() + aszOverrides.NumElements() > 1);
		aszOverrides.Kill();
		KillRecords(&asUsages);
	}
	aiKinds.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The kinds of use asked for (ECPPUsageType), none for all.  False, and the
// call refused, if one isn't a kind.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEIndexCall::FindKinds(CArrayInt* paiKinds)
{
	CArrayChars	aszKinds;
	const char*	szKinds;
	size		i;
	uint8		uiKind;
	bool		bKinds;

	szKinds = mpcRequest->mcArguments.Get(INDEX_ARGUMENT_KIND);
	bKinds = true;
	aszKinds.Init();
	SplitMemberNames(szKinds ? szKinds : "", &aszKinds);
	for (i = 0; bKinds && (i < aszKinds.NumElements()); i++)
	{
		bKinds = FindMemberUsageName(aszKinds.GetText(i), &uiKind);
		if (bKinds)
		{
			paiKinds->Add(uiKind);
		}
		else
		{
			Refuse("There is no kind of use called ", aszKinds.GetText(i), ". The tool's \"kind\" lists them.");
		}
	}
	aszKinds.Kill();
	return bKinds;
}


//////////////////////////////////////////////////////////////////////////
//
// Only the uses in files under szFolder (NULL or empty for all) and of the
// kinds (none for all) kept.
//
//////////////////////////////////////////////////////////////////////////
void CIDEIndexCall::KeepUsages(CArrayMemberUsages* pasUsages, const char* szFolder, CArrayInt* paiKinds)
{
	CArrayMemberUsages	asKept;
	SMemberUsage*		psUsage;
	size				i;
	int					iKind;

	if (StrEmpty(szFolder) && (paiKinds->NumElements() == 0))
	{
		return;
	}
	asKept.Init();
	for (i = 0; i < pasUsages->NumElements(); i++)
	{
		psUsage = pasUsages->Get(i);
		iKind = psUsage->uiUsage;
		if (((paiKinds->NumElements() == 0) || paiKinds->Contains(&iKind)) && (StrEmpty(szFolder) || IsIDEIndexFileIn(psUsage->szFile.Text(), szFolder)))
		{
			asKept.Add(psUsage);
		}
		else
		{
			psUsage->Kill();
		}
	}
	pasUsages->Kill();
	*pasUsages = asKept;
}


//////////////////////////////////////////////////////////////////////////
//
// What the answer is of: the symbols asked for, each on a line, and the
// functions taken with them (NULL for none).
//
//////////////////////////////////////////////////////////////////////////
void CIDEIndexCall::AddUsedSymbols(CArrayChars* paszOverrides)
{
	CChars	szLine;
	size	i;
	uint8	uiKind;

	for (i = 0; (i < maszKeys.NumElements()) && (i < IDE_INDEX_USED); i++)
	{
		if (mpcContent->GetCodeModel()->GetSymbolKind(maszKeys.GetText(i), &uiKind))
		{
			AddSymbolLine(maszKeys.GetText(i), uiKind);
		}
	}
	if (maszKeys.NumElements() > IDE_INDEX_USED)
	{
		szLine.Init("and ");
		szLine.Append((uint64)(maszKeys.NumElements() - IDE_INDEX_USED))->Append(" more of that name");
		mpcAnswer->AddLine(szLine.Text());
		szLine.Kill();
	}

	if (paszOverrides && (paszOverrides->NumElements() > 0))
	{
		szLine.Init("With what overrides it and what it overrides: ");
		for (i = 0; (i < paszOverrides->NumElements()) && (i < IDE_INDEX_USED); i++)
		{
			szLine.Append((i == 0) ? "" : ", ")->Append(paszOverrides->GetText(i));
		}
		if (paszOverrides->NumElements() > IDE_INDEX_USED)
		{
			szLine.Append(" and ")->Append((uint64)(paszOverrides->NumElements() - IDE_INDEX_USED))->Append(" more");
		}
		mpcAnswer->AddLine(szLine.Text());
		szLine.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// "41 uses.", or if some weren't asked for how many were: "41 uses, 7 of
// them under Libraries/WindowLib and of kind call."
//
//////////////////////////////////////////////////////////////////////////
void CIDEIndexCall::AddUsageCount(size uiUses, size uiKept, const char* szFolder, const char* szKinds)
{
	CChars	szLine;

	szLine.Init();
	szLine.Append((uint64)uiUses)->Append((uiUses == 1) ? " use" : " uses");
	if (!StrEmpty(szFolder) || !StrEmpty(szKinds))
	{
		szLine.Append(", ")->Append((uint64)uiKept)->Append(" of them");
		if (!StrEmpty(szFolder))
		{
			szLine.Append(" under ")->Append(szFolder);
		}
		if (!StrEmpty(szKinds))
		{
			szLine.Append(StrEmpty(szFolder) ? " of kind " : " and of kind ")->Append(szKinds);
		}
	}
	szLine.Append('.');
	mpcAnswer->AddLine(szLine.Text());
	szLine.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Each use: "CRoom::Light(CLamp*) call: pcLamp->Switch();", with the symbol
// it uses if the answer is of several.  When there are too many for the
// answer it says how many each folder has.
//
//////////////////////////////////////////////////////////////////////////
void CIDEIndexCall::AddUsages(CArrayMemberUsages* pasUsages, bool bSeveral)
{
	SMemberUsage*	psUsage;
	SIDELocation	sLocation;
	CChars			szWhat;
	size			i;

	for (i = 0; (i < pasUsages->NumElements()) && (mpcAnswer->NumLeftOut() == 0); i++)
	{
		psUsage = pasUsages->Get(i);
		szWhat.Init();
		if (!psUsage->szContainer.Empty())
		{
			GetIDEIndexName(psUsage->szContainer.Text(), &szWhat);
			szWhat.Append(' ');
		}
		szWhat.Append(GetMemberUsageName(psUsage->uiUsage));
		if (bSeveral)
		{
			szWhat.Append(' ');
			GetIDEIndexName(psUsage->szSymbol.Text(), &szWhat);
		}
		sLocation.Init(psUsage->szFile.Text());
		sLocation.iLine = psUsage->iLine;
		AddPlace(&sLocation, szWhat.Text());
		sLocation.Kill();
		szWhat.Kill();
	}

	if (mpcAnswer->NumLeftOut() > 0)
	{
		mpcAnswer->AddLeftOut(pasUsages->NumElements() - i);
		mpcAnswer->AddCut("Narrow it with \"folder\" or \"kind\".");
		AddFolders(pasUsages);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How many of the uses are in each folder, the most first.
//
//////////////////////////////////////////////////////////////////////////
void CIDEIndexCall::AddFolders(CArrayMemberUsages* pasUsages)
{
	CArrayChars	aszFolders;
	CArrayInt	aiUses;
	CChars		szLine;
	const char*	szFile;
	size		uiFolder;
	size		uiListed;
	size		i;

	//The uses are in their files' order, so a folder's are mostly together: its last one is looked at first.
	aszFolders.Init();
	aiUses.Init();
	uiFolder = 0;
	for (i = 0; i < pasUsages->NumElements(); i++)
	{
		szFile = pasUsages->Get(i)->szFile.Text();
		szLine.Init();
		szLine.AppendSubString(szFile, FindPathFileName(szFile) - szFile);
		if ((uiFolder >= aszFolders.NumElements()) || !szLine.Equals(aszFolders.GetText(uiFolder)))
		{
			uiFolder = aszFolders.GetIndex(szLine.Text());
			if (uiFolder == ARRAY_ELEMENT_NOT_FOUND)
			{
				uiFolder = aszFolders.NumElements();
				aszFolders.Add(szLine.Text());
				aiUses.Add(0);
			}
		}
		(*aiUses.Get(uiFolder))++;
		szLine.Kill();
	}

	mpcAnswer->AddLine("How many are in each folder:");
	for (uiListed = 0; (uiListed < IDE_INDEX_FOLDERS) && (uiListed < aszFolders.NumElements()); uiListed++)
	{
		uiFolder = 0;
		for (i = 1; i < aiUses.NumElements(); i++)
		{
			uiFolder = (aiUses.GetValue(i) > aiUses.GetValue(uiFolder)) ? i : uiFolder;
		}
		szLine.Init("  ");
		szLine.Append(aiUses.GetValue(uiFolder))->Append(": ")->Append(aszFolders.GetText(uiFolder));
		mpcAnswer->AddLine(szLine.Text());
		szLine.Kill();
		aiUses.SetValue(uiFolder, 0);
	}
	if (aszFolders.NumElements() > uiListed)
	{
		szLine.Init("  and ");
		szLine.Append((uint64)(aszFolders.NumElements() - uiListed))->Append(" more folders");
		mpcAnswer->AddLine(szLine.Text());
		szLine.Kill();
	}
	aiUses.Kill();
	aszFolders.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// find_pages: what describes the symbols, and each place in a documentation
// page that names one of them.
//
//////////////////////////////////////////////////////////////////////////
void CIDEIndexCall::FindPages(void)
{
	CArrayMemberUsages	asPlaces;
	CArrayInt			aiKinds;
	CChars				szLine;

	if (!FindSymbols())
	{
		return;
	}
	aiKinds.Init();
	aiKinds.Add(CPPUT_Documentation);
	asPlaces.Init();
	mpcContent->GetCodeModel()->FindUses(&maszKeys, NULL, &asPlaces);
	KeepUsages(&asPlaces, NULL, &aiKinds);
	AddUsedSymbols(NULL);
	AddDescriptions();
	szLine.Init();
	szLine.Append((uint64)asPlaces.NumElements())->Append((asPlaces.NumElements() == 1) ? " place in the pages names it." : " places in the pages name it.");
	mpcAnswer->AddLine(szLine.Text());
	szLine.Kill();
	AddUsages(&asPlaces, maszKeys.NumElements() > 1);
	KillRecords(&asPlaces);
	aiKinds.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The descriptions (Name.md beside Name.h) of the files the symbols are
// declared in, and the design pages those files name, each once.
//
//////////////////////////////////////////////////////////////////////////
void CIDEIndexCall::AddDescriptions(void)
{
	CArrayIDELocations	asLocations;
	CArrayChars			aszFiles;
	CArrayChars			aszAdded;
	CFileUtil			cFileUtil;
	CChars				szPage;
	CChars				szLine;
	size				i;
	size				j;
	uint8				uiKind;
	uint8				uiRole;

	//A class is described where it is defined, anything else where it is declared.
	aszFiles.Init();
	for (i = 0; i < maszKeys.NumElements(); i++)
	{
		asLocations.Init();
		if (mpcContent->GetCodeModel()->GetSymbolDeclarations(maszKeys.GetText(i), &asLocations, &uiKind))
		{
			uiRole = IsCPPClassKind(uiKind) ? CPPIR_Definition : CPPIR_Declaration;
			for (j = 0; j < asLocations.NumElements(); j++)
			{
				if ((asLocations.Get(j)->uiRole == uiRole) || (asLocations.NumElements() == 1))
				{
					aszFiles.AddIfUnique(asLocations.Get(j)->szFileName.Text());
				}
			}
		}
		KillIDELocations(&asLocations);
	}

	aszAdded.Init();
	for (i = 0; i < aszFiles.NumElements(); i++)
	{
		szPage.Init(aszFiles.GetText(i));
		cFileUtil.RemoveExtension(&szPage);
		szPage.Append(".md");
		if (cFileUtil.Exists(szPage.Text()))
		{
			szLine.Init("Its description: ");
			szLine.Append(szPage);
			mpcAnswer->AddLine(szLine.Text());
			szLine.Kill();
		}
		szPage.Kill();
		AddDesignPages(aszFiles.GetText(i), &aszAdded);
	}
	aszAdded.Kill();
	aszFiles.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The design pages a file's "//Design page:" comments name that aren't in
// paszAdded: the page's full path if the index has it, else as it is
// written.
//
//////////////////////////////////////////////////////////////////////////
void CIDEIndexCall::AddDesignPages(const char* szFileName, CArrayChars* paszAdded)
{
	CTextFile	cFile;
	CArrayChars	aszPages;
	CChars		szPage;
	CChars		szLine;
	const char*	szText;
	const char*	szFound;
	size		uiLength;

	cFile.Init();
	if (mpcContent->GetDocuments()->GetFileText(szFileName, &cFile, &szText, &uiLength))
	{
		for (szFound = strstr(szText, IDE_INDEX_DESIGN); szFound; szFound = strstr(szFound, IDE_INDEX_DESIGN))
		{
			szFound += strlen(IDE_INDEX_DESIGN);
			szPage.Init();
			szPage.AppendSubString(szFound, strcspn(szFound, "\r\n"));
			szPage.StripWhitespace();
			if (!szPage.Empty() && !paszAdded->Contains(szPage.Text()))
			{
				paszAdded->Add(szPage.Text());
				aszPages.Init();
				szLine.Init("Its design page: ");
				szLine.Append((mpcContent->GetCodeModel()->FindFilesNamed(szPage.Text(), &aszPages) == 1) ? aszPages.GetText(0) : szPage.Text());
				mpcAnswer->AddLine(szLine.Text());
				szLine.Kill();
				aszPages.Kill();
			}
			szPage.Kill();
		}
	}
	cFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// find_hierarchy: a class's bases and what is derived from it, or what a
// virtual function overrides and what overrides it.
//
//////////////////////////////////////////////////////////////////////////
void CIDEIndexCall::FindHierarchy(void)
{
	const char*	szKey;
	size		i;
	uint8		uiKind;

	if (!FindSymbols())
	{
		return;
	}
	for (i = 0; i < maszKeys.NumElements(); i++)
	{
		szKey = maszKeys.GetText(i);
		if (!mpcContent->GetCodeModel()->GetSymbolKind(szKey, &uiKind))
		{
			continue;
		}
		AddSymbolLine(szKey, uiKind);
		if (IsCPPClassKind(uiKind))
		{
			AddClassTree("Its bases:", szKey, true);
			AddClassTree("Derived from it:", szKey, false);
		}
		else if (IsCPPFunctionKind(uiKind))
		{
			AddOverridden(szKey);
			AddOverriders(szKey);
		}
		else
		{
			mpcAnswer->AddLine("Only classes and member functions have a hierarchy.");
		}
	}
	mpcAnswer->AddCut("Ask for a class further down.");
}


//////////////////////////////////////////////////////////////////////////
//
// A class's bases or the classes derived from it, theirs under them.
//
//////////////////////////////////////////////////////////////////////////
void CIDEIndexCall::AddClassTree(const char* szTitle, const char* szKey, bool bBases)
{
	CArrayChars	aszAdded;
	CChars		szLine;

	aszAdded.Init();
	if ((bBases ? mpcContent->GetCodeModel()->FindClassBases(szKey, false, &aszAdded) : mpcContent->GetCodeModel()->FindClassDerived(szKey, false, &aszAdded)) == 0)
	{
		szLine.Init(szTitle);
		szLine.Append(" none.");
		mpcAnswer->AddLine(szLine.Text());
		szLine.Kill();
	}
	else
	{
		mpcAnswer->AddLine(szTitle);
		aszAdded.ReInit();
		AddClassRows(szKey, bBases, 1, &aszAdded);
	}
	aszAdded.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The classes next to one in its tree, each with its own under it, indented.
// One that is in the tree twice (paszAdded) has its own the first time.
//
//////////////////////////////////////////////////////////////////////////
void CIDEIndexCall::AddClassRows(const char* szKey, bool bBases, int32 iDepth, CArrayChars* paszAdded)
{
	CArrayIDETargets	asTargets;
	CArrayChars			aszKeys;
	CChars				szLine;
	const char*			szNext;
	size				i;

	aszKeys.Init();
	if (bBases)
	{
		mpcContent->GetCodeModel()->FindClassBases(szKey, false, &aszKeys);
	}
	else
	{
		mpcContent->GetCodeModel()->FindClassDerived(szKey, false, &aszKeys);
	}
	for (i = 0; i < aszKeys.NumElements(); i++)
	{
		szNext = aszKeys.GetText(i);
		szLine.Init(' ', iDepth * 2);
		szLine.Append(szNext);
		asTargets.Init();
		if (mpcContent->GetCodeModel()->FindTarget(szNext, &asTargets))
		{
			szLine.Append(": ")->Append(asTargets.Get(0)->sLocation.szFileName)->Append(':')->Append(asTargets.Get(0)->sLocation.iLine + 1);
		}
		KillIDETargets(&asTargets);
		mpcAnswer->AddItem(szLine.Text());
		szLine.Kill();
		if (!paszAdded->Contains(szNext))
		{
			paszAdded->Add(szNext);
			AddClassRows(szNext, bBases, iDepth + 1, paszAdded);
		}
	}
	aszKeys.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The functions of its class's derived classes that override a virtual
// function.
//
//////////////////////////////////////////////////////////////////////////
void CIDEIndexCall::AddOverriders(const char* szKey)
{
	CArrayIDETargets	asTargets;
	SIDETarget*			psTarget;
	CChars				szWhat;
	size				i;
	bool				bAny;

	asTargets.Init();
	bAny = false;
	mpcContent->GetCodeModel()->FindImplementations(szKey, &asTargets);
	for (i = 0; i < asTargets.NumElements(); i++)
	{
		//Asked of a function nothing overrides, it gives that function.
		psTarget = asTargets.Get(i);
		if (!psTarget->szKey.Equals(szKey))
		{
			if (!bAny)
			{
				mpcAnswer->AddLine("Overridden by:");
				bAny = true;
			}
			szWhat.Init();
			GetIDEIndexName(psTarget->szKey.Text(), &szWhat);
			AddPlace(&psTarget->sLocation, szWhat.Text());
			szWhat.Kill();
		}
	}
	if (!bAny)
	{
		mpcAnswer->AddLine("Nothing overrides it.");
	}
	KillIDETargets(&asTargets);
}


//////////////////////////////////////////////////////////////////////////
//
// find_callers: the functions that call the symbols, and those that call
// what they override; or with "callees" the functions they call.
//
//////////////////////////////////////////////////////////////////////////
void CIDEIndexCall::FindCallers(void)
{
	CArrayIDECallRelations	asRelations;
	size					i;
	uint8					uiKind;

	if (!FindSymbols())
	{
		return;
	}
	for (i = 0; i < maszKeys.NumElements(); i++)
	{
		if (!mpcContent->GetCodeModel()->GetSymbolKind(maszKeys.GetText(i), &uiKind) || !IsCPPFunctionKind(uiKind))
		{
			Refuse("Only a function is called: find_usages gives the uses of anything else.");
			return;
		}
	}

	AddUsedSymbols(NULL);
	asRelations.Init();
	if (mpcRequest->mcArguments.GetBool(INDEX_ARGUMENT_CALLEES))
	{
		mpcContent->GetCodeModel()->FindCallees(&maszKeys, &asRelations);
		AddCalls("Functions it calls: ", &asRelations, true);
	}
	else
	{
		mpcContent->GetCodeModel()->FindCallers(&maszKeys, &asRelations);
		AddCalls("Functions that call it: ", &asRelations, false);
		for (i = 0; i < maszKeys.NumElements(); i++)
		{
			AddSuperCallers(maszKeys.GetText(i));
		}
	}
	KillIDECallRelations(&asRelations);
	mpcAnswer->AddCut("find_usages can be narrowed to a folder, with \"kind\" call.");
}


//////////////////////////////////////////////////////////////////////////
//
// The functions that call a function this one overrides, as such a call may
// land in this one.  A call that names the class it means can't, and is left
// out; so many callers that they are cut anyway aren't looked through for
// those.
//
//////////////////////////////////////////////////////////////////////////
void CIDEIndexCall::AddSuperCallers(const char* szKey)
{
	CArrayIDETargets		asSupers;
	CArrayIDECallRelations	asRelations;
	CChars					szTitle;
	size					i;

	asSupers.Init();
	mpcContent->GetCodeModel()->FindSuperMethods(szKey, &asSupers);
	for (i = 0; i < asSupers.NumElements(); i++)
	{
		asRelations.Init();
		mpcContent->GetCodeModel()->FindCallers(asSupers.Get(i)->szKey.Text(), &asRelations);
		if (asRelations.NumElements() <= INDEX_ANSWER_PLACES)
		{
			CIDEHierarchy::RemoveQualifiedCalls(&mcLines, &asRelations);
		}
		szTitle.Init("Functions that call ");
		szTitle.Append(asSupers.Get(i)->szKey)->Append(", which it overrides: ");
		AddCalls(szTitle.Text(), &asRelations, false);
		szTitle.Kill();
		KillIDECallRelations(&asRelations);
	}
	KillIDETargets(&asSupers);
}


//////////////////////////////////////////////////////////////////////////
//
// The functions, each where it is and the lines of the calls: its own of the
// function asked about, or with bCallees that function's of it.
//
//////////////////////////////////////////////////////////////////////////
void CIDEIndexCall::AddCalls(const char* szTitle, CArrayIDECallRelations* pasRelations, bool bCallees)
{
	SIDECallRelation*	psRelation;
	CChars				szLine;
	size				i;
	size				j;

	szLine.Init(szTitle);
	szLine.Append((uint64)pasRelations->NumElements())->Append('.');
	mpcAnswer->AddLine(szLine.Text());
	szLine.Kill();
	for (i = 0; i < pasRelations->NumElements(); i++)
	{
		psRelation = pasRelations->Get(i);
		szLine.Init("  ");
		GetIDEIndexName(psRelation->szKey.Text(), &szLine);
		if (!psRelation->sPlace.szFileName.Empty())
		{
			szLine.Append(": ")->Append(psRelation->sPlace.szFileName)->Append(':')->Append(psRelation->sPlace.iLine + 1);
		}
		szLine.Append(bCallees ? ", called on line" : ", calls it on line")->Append((psRelation->asCalls.NumElements() == 1) ? " " : "s ");
		for (j = 0; (j < psRelation->asCalls.NumElements()) && (j < IDE_INDEX_CALLS); j++)
		{
			szLine.Append((j == 0) ? "" : ", ")->Append(psRelation->asCalls.Get(j)->iLine + 1);
		}
		if (psRelation->asCalls.NumElements() > IDE_INDEX_CALLS)
		{
			szLine.Append(" and ")->Append((uint64)(psRelation->asCalls.NumElements() - IDE_INDEX_CALLS))->Append(" more");
		}
		mpcAnswer->AddItem(szLine.Text());
		szLine.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The files the answer names that have edits in the IDE that aren't saved:
// their lines in it are the editor's, not the file's.
//
//////////////////////////////////////////////////////////////////////////
void CIDEIndexCall::AddUnsaved(void)
{
	Ptr<CIDEEditorTab>	pTab;
	CArrayChars			aszUnsaved;
	size				i;

	aszUnsaved.Init();
	for (i = 0; i < mpcContent->GetDocuments()->NumTabs(); i++)
	{
		pTab = mpcContent->GetDocuments()->GetTab(i);
		if (pTab->IsModified() && (strstr(mpcAnswer->GetText(), pTab->GetFileName()) != NULL))
		{
			aszUnsaved.Add(pTab->GetFileName());
		}
	}
	AddNamed("Not saved in the IDE, so the lines above are the editor's and not the file's: ", &aszUnsaved);
	aszUnsaved.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// What the index the answer was found in hasn't got: open files' edits,
// files changed on the disk, and the rest of a workspace being indexed.
//
//////////////////////////////////////////////////////////////////////////
void CIDEIndexCall::AddNotIndexed(void)
{
	Ptr<CIDEEditorTab>		pTab;
	CDirectoryWatcherPaths*	pcNoticed;
	CArrayChars				aszFiles;
	CChars					szLine;
	size					i;
	size					uiIndexed;
	size					uiToIndex;

	aszFiles.Init();
	for (i = 0; i < mpcContent->GetDocuments()->NumTabs(); i++)
	{
		pTab = mpcContent->GetDocuments()->GetTab(i);
		if ((pTab->GetProject() != WORKSPACE_NO_PROJECT) && (!pTab->IsIndexCurrent() || !pTab->IsEditsGiven()))
		{
			aszFiles.Add(pTab->GetFileName());
		}
	}
	pcNoticed = mpcContent->GetExternalChanges()->GetNoticed();
	for (i = 0; i < pcNoticed->NumElements(); i++)
	{
		aszFiles.AddIfUnique(pcNoticed->GetKey(i));
	}
	AddNamed("Changed, and not in the index yet as they are now: ", &aszFiles);
	if ((aszFiles.NumElements() == 0) && !mpcContent->GetEditedFiles()->IsCaughtUp())
	{
		mpcAnswer->AddLine("Files changed a moment ago are being indexed again, and this may not have them as they are now.");
	}
	else if ((aszFiles.NumElements() > 0) && mpcContent->GetCodeModel()->IsAnalysing())
	{
		mpcAnswer->AddLine("Analyse Solution is running in the IDE: they are indexed once it ends.");
	}
	aszFiles.Kill();

	if (mpcContent->GetCodeModel()->IsIndexing())
	{
		//noinspection RepeatedExpression: how far the indexing is, asked where it is told.
		mpcContent->GetCodeModel()->GetIndexingProgress(&uiIndexed, &uiToIndex);
		szLine.Init("Indexing: ");
		szLine.Append((uint64)uiIndexed)->Append(" of ")->Append((uint64)uiToIndex)->Append(" files. This may not be everything, and edits since it began aren't in it.");
		mpcAnswer->AddLine(szLine.Text());
		szLine.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A line naming files, the first IDE_INDEX_FILES of them.  Nothing for none.
//
//////////////////////////////////////////////////////////////////////////
void CIDEIndexCall::AddNamed(const char* szTitle, CArrayChars* paszNames)
{
	CChars	szLine;
	size	i;

	if (paszNames->NumElements() == 0)
	{
		return;
	}
	szLine.Init(szTitle);
	for (i = 0; (i < paszNames->NumElements()) && (i < IDE_INDEX_FILES); i++)
	{
		szLine.Append((i == 0) ? "" : ", ")->Append(paszNames->GetText(i));
	}
	if (paszNames->NumElements() > IDE_INDEX_FILES)
	{
		szLine.Append(" and ")->Append((uint64)(paszNames->NumElements() - IDE_INDEX_FILES))->Append(" more");
	}
	mpcAnswer->AddLine(szLine.Text());
	szLine.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// "CShape::Draw(), function" on a line of its own.
//
//////////////////////////////////////////////////////////////////////////
void CIDEIndexCall::AddSymbolLine(const char* szKey, uint8 uiKind)
{
	CChars	szLine;

	szLine.Init();
	AppendSymbol(&szLine, szKey, uiKind);
	mpcAnswer->AddLine(szLine.Text());
	szLine.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEIndexCall::AppendSymbol(CChars* pszDest, const char* szKey, uint8 uiKind)
{
	GetIDEIndexName(szKey, pszDest);
	pszDest->Append(", ")->Append(GetIDEIndexKindName(uiKind));
}


//////////////////////////////////////////////////////////////////////////
//
// A place with what is said of it and its line of code.  False if the
// answer has no room for it.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEIndexCall::AddPlace(SIDELocation* psLocation, const char* szWhat)
{
	CChars	szCode;
	bool	bAdded;

	szCode.Init();
	mcLines.AppendLine(psLocation->szFileName.Text(), psLocation->iLine, &szCode);
	bAdded = mpcAnswer->AddPlace(psLocation->szFileName.Text(), psLocation->iLine, szWhat, szCode.Text());
	szCode.Kill();
	return bAdded;
}


//////////////////////////////////////////////////////////////////////////
//
// The name a call would give for the symbol with the key szKey, appended: a
// macro's without the '#', a local's without where it is, anything else's
// key.
//
//////////////////////////////////////////////////////////////////////////
void GetIDEIndexName(const char* szKey, CChars* pszDest)
{
	if ((szKey[0] == '@') || (szKey[0] == '#'))
	{
		GetIDESymbolName(szKey, pszDest);
		return;
	}
	pszDest->Append(szKey);
}


//////////////////////////////////////////////////////////////////////////
//
// What an answer calls a kind of symbol: as the symbol table has it, and
// the kinds it leaves out.
//
//////////////////////////////////////////////////////////////////////////
const char* GetIDEIndexKindName(uint8 uiKind)
{
	switch (uiKind)
	{
	case CPPSK_Namespace:					return "namespace";
	case CPPSK_Parameter:					return "parameter";
	case CPPSK_Label:						return "label";
	case CPPSK_TypeParameter:
	case CPPSK_ValueParameter:
	case CPPSK_TemplateTemplateParameter:	return "template-parameter";
	default:								return CSymbolTable::GetKindName((ECPPSymbolKind)uiKind);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a file is in the folder or one inside it: the folder is a full
// path, or the end of one ("Libraries/WindowLib").
//
//////////////////////////////////////////////////////////////////////////
bool IsIDEIndexFileIn(const char* szFileName, const char* szFolder)
{
	CChars	szPath;
	CChars	szWanted;
	bool	bIn;

	szPath.Init("/");
	szPath.Append(szFileName);
	szPath.Replace('\\', '/');
	szWanted.Init(szFolder);
	szWanted.Replace('\\', '/');
	if (!szWanted.StartsWith("/"))
	{
		szWanted.Insert(0, '/');
	}
	if (!szWanted.EndsWith("/"))
	{
		szWanted.Append('/');
	}
	bIn = szPath.ContainsIgnoreCase(szWanted.Text());
	szWanted.Kill();
	szPath.Kill();
	return bIn;
}

