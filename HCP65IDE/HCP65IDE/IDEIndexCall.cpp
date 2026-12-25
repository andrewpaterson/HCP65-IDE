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
// having answered shows, then what the tool found.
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
	default:				Refuse("This IDE doesn't answer ", mpcRequest->mszTool.Text(), " yet.");
	}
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
	szText.Append(szFirst)->Append(szSecond)->Append(szThird)->Append(szFourth);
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
// What the uses are of: the symbols asked for, each on a line, and the
// functions taken with them.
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

	if (paszOverrides->NumElements() > 0)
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

