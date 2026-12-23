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
#include "BaseLib/FileUtil.h"
#include "BaseLib/StringHelper.h"
#include "BaseLib/HashSetString.h"
#include "CppCompilerLib/CPPSymbol.h"
#include "SolutionSettings.h"
#include "SourceText.h"
#include "WorkspaceIndex.h"
#include "WorkspaceIncludes.h"


//////////////////////////////////////////////////////////////////////////
//
// Whether the literal from uiStart to uiEnd is "C" or "C++", as
// extern "C" { } writes it.
//
//////////////////////////////////////////////////////////////////////////
static bool IsIncludeLinkageLiteral(const char* szText, size uiStart, size uiEnd)
{
	return (((uiEnd - uiStart) == 3) && (strncmp(&szText[uiStart], "\"C\"", 3) == 0)) || (((uiEnd - uiStart) == 5) && (strncmp(&szText[uiStart], "\"C++\"", 5) == 0));
}


//////////////////////////////////////////////////////////////////////////
//
// The braces open at an #if, #elif, #else or #endif, as the branches
// leave them: szBraces has a '1' for each brace of code that is open and
// a '0' for each of extern "C"'s.  A branch starts with the braces open
// at its #if (two branches that each open a function's body, its
// declaration differing, open one), and after the #endif they are as the
// first branch left them.
//
//////////////////////////////////////////////////////////////////////////
static void FollowIncludeBranches(const char* szText, size uiName, size uiDirective, CArrayChars* paszAtIf, CArrayChars* paszFirstEnd, CChars* pszBraces)
{
	size	uiLast;

	if ((uiDirective >= 2) && (strncmp(&szText[uiName], "if", 2) == 0))
	{
		paszAtIf->Add(pszBraces->Text());
		paszFirstEnd->Add("");
		return;
	}
	if (paszAtIf->NumElements() == 0)
	{
		return;
	}
	uiLast = paszAtIf->NumElements() - 1;
	if (((uiDirective == 4) && ((strncmp(&szText[uiName], "elif", 4) == 0) || (strncmp(&szText[uiName], "else", 4) == 0))) ||
		((uiDirective >= 6) && (strncmp(&szText[uiName], "elifdef", 7) == 0)) || ((uiDirective == 8) && (strncmp(&szText[uiName], "elifndef", 8) == 0)))
	{
		if (paszFirstEnd->Get(uiLast)->Empty())
		{
			//The first branch's braces, marked as set by the '#' before them.
			paszFirstEnd->Get(uiLast)->Set("#");
			paszFirstEnd->Get(uiLast)->Append(*pszBraces);
		}
		pszBraces->Set(paszAtIf->GetText(uiLast));
	}
	else if ((uiDirective == 5) && (strncmp(&szText[uiName], "endif", 5) == 0))
	{
		if (!paszFirstEnd->Get(uiLast)->Empty())
		{
			pszBraces->Set(paszFirstEnd->GetText(uiLast) + 1);
		}
		paszAtIf->RemoveTail();
		paszFirstEnd->RemoveTail();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Each #include in a file's text, as written: the text isn't
// preprocessed, so an #include an #if leaves out is one too, but one in a
// comment or a literal isn't.  A string continued onto the lines after it
// with a \, a raw string and a /* comment are stepped over whole, lines
// and all (TestPreprocessor.cpp's strings have lines that start
// #include).  "# include" and indented ones are found, and GCC's
// #include_next, which its C++ headers have the C ones by (<math.h>), which
// says it is one.  Each says whether
// it is inside braces (code included as text): those of code, not those
// on a directive's lines nor extern "C"'s.
//
//////////////////////////////////////////////////////////////////////////
void FindIncludeDirectives(const char* szText, size uiLength, CArrayIncludeDirectives* pasDest)
{
	CArrayChars				aszAtIf;
	CArrayChars				aszFirstEnd;
	CChars					szBraces;
	size					uiLineStart;
	size					uiLineEnd;
	size					uiResume;
	size					uiSkipped;
	size					uiName;
	size					uiAfter;
	size					uiDirective;
	size					p;
	const char*				szNewLine;
	const char*				szClose;
	char					cClose;
	int32					iLine;
	int						iSkipped;
	bool					bDirective;
	bool					bContinued;
	bool					bLinkage;
	bool					bNext;
	SIncludeDirective*		psDirective;

	aszAtIf.Init();
	aszFirstEnd.Init();
	szBraces.Init();
	uiResume = 0;
	bContinued = false;
	bLinkage = false;
	iLine = 0;
	for (uiLineStart = 0; uiLineStart < uiLength; uiLineStart = uiLineEnd + 1, iLine++)
	{
		szNewLine = (const char*)memchr(&szText[uiLineStart], '\n', uiLength - uiLineStart);
		uiLineEnd = szNewLine ? (size)(szNewLine - szText) : uiLength;
		if (uiResume > uiLineEnd)
		{
			//All of it in a comment or a literal begun on a line before.
			continue;
		}

		p = uiLineStart;
		bDirective = bContinued;
		if ((uiResume > uiLineStart) || bContinued)
		{
			p = (uiResume > uiLineStart) ? uiResume : uiLineStart;
		}
		else
		{
			uiDirective = FindSourceDirective(szText, uiLineStart, &uiName, &uiAfter);
			while ((p < uiLineEnd) && ((szText[p] == ' ') || (szText[p] == '\t')))
			{
				p++;
			}
			if ((p < uiLineEnd) && (szText[p] == '#'))
			{
				bDirective = true;
				FollowIncludeBranches(szText, uiName, uiDirective, &aszAtIf, &aszFirstEnd, &szBraces);
				p++;
				while ((p < uiLineEnd) && ((szText[p] == ' ') || (szText[p] == '\t')))
				{
					p++;
				}
				bNext = (p + 12 < uiLineEnd) && (strncmp(&szText[p], "include_next", 12) == 0);
				p += bNext ? 5 : 0;
				if ((p + 7 < uiLineEnd) && (bNext || (strncmp(&szText[p], "include", 7) == 0)) && ((szText[p + 7] == ' ') || (szText[p + 7] == '\t') || (szText[p + 7] == '"') || (szText[p + 7] == '<')))
				{
					p += 7;
					while ((p < uiLineEnd) && ((szText[p] == ' ') || (szText[p] == '\t')))
					{
						p++;
					}
					if ((p < uiLineEnd) && ((szText[p] == '"') || (szText[p] == '<')))
					{
						cClose = (szText[p] == '"') ? '"' : '>';
						szClose = (const char*)memchr(&szText[p + 1], cClose, uiLineEnd - (p + 1));
						if (szClose && ((size)(szClose - szText) > p + 1))
						{
							psDirective = pasDest->Add();
							psDirective->uiNameStart = p + 1;
							psDirective->uiNameEnd = (size)(szClose - szText);
							psDirective->iLine = iLine;
							psDirective->uiLineStart = uiLineStart;
							psDirective->bSystem = (cClose == '>');
							psDirective->bNext = bNext;
							psDirective->bInBraces = szBraces.Contains('1');
							p = psDirective->uiNameEnd + 1;
						}
					}
				}
			}
		}

		//The rest of the line: its comments and literals stepped over (one may run on over the lines after it), and
		//its braces counted, unless it is a directive's.
		while (p < uiLineEnd)
		{
			uiSkipped = p;
			iSkipped = SkipSourceNonCode(szText, uiLength, &uiSkipped);
			if (iSkipped != SOURCE_SKIPPED_NOTHING)
			{
				if (iSkipped == SOURCE_SKIPPED_LITERAL)
				{
					bLinkage = IsIncludeLinkageLiteral(szText, p, uiSkipped);
				}
				p = uiSkipped;
				continue;
			}
			if (!bDirective && (szText[p] == '{'))
			{
				szBraces.Append(bLinkage ? '0' : '1');
			}
			else if (!bDirective && (szText[p] == '}') && !szBraces.Empty())
			{
				szBraces.RemoveLastCharacter();
			}
			if ((szText[p] != ' ') && (szText[p] != '\t') && (szText[p] != '\r'))
			{
				bLinkage = false;
			}
			p++;
		}
		uiResume = p;
		bContinued = bDirective && (uiLineEnd > uiLineStart) && ((szText[uiLineEnd - 1] == '\\') || ((szText[uiLineEnd - 1] == '\r') && (uiLineEnd - 1 > uiLineStart) && (szText[uiLineEnd - 2] == '\\')));
	}
	szBraces.Kill();
	aszFirstEnd.Kill();
	aszAtIf.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Where in the include directories #include_next in the file szIncluder
// looks from: after the first that the file is in.
//
//////////////////////////////////////////////////////////////////////////
static size FindNextIncludeDirectory(CArrayChars* paszDirectories, const char* szIncluder)
{
	CFileUtil	cFileUtil;
	CChars		szDirectory;
	size		uiLength;
	size		i;
	bool		bIn;

	bIn = false;
	for (i = 0; (i < paszDirectories->NumElements()) && !bIn; i++)
	{
		szDirectory.Init(paszDirectories->GetText(i));
		cFileUtil.FixSeparators(&szDirectory);
		cFileUtil.FullPath(&szDirectory);
		uiLength = szDirectory.Length();
		bIn = (uiLength > 0) && (strlen(szIncluder) > uiLength) && (MemICmp(szDirectory.Text(), szIncluder, uiLength) == 0) && IsPathSeparator(szIncluder[uiLength]);
		szDirectory.Kill();
	}
	return bIn ? i : 0;
}


//////////////////////////////////////////////////////////////////////////
//
// The file an #include names, as the compiler would find it: "" includes
// next to the file that includes them first, then each in project
// uiProject's include directories, then the compiler's.  False if it
// isn't found.
//
//////////////////////////////////////////////////////////////////////////
bool CWorkspaceIndex::FindIncludeFile(size uiProject, const char* szIncluder, const char* szName, bool bSystem, CChars* pszDest, bool bNext)
{
	CFileUtil			cFileUtil;
	CArrayChars			aszDirectories;
	CChars				szPath;
	size				i;
	bool				bFound;

	aszDirectories.Init();
	GetIncludeDirectories(uiProject, szIncluder, bSystem, &aszDirectories);

	bFound = false;
	for (i = bNext ? FindNextIncludeDirectory(&aszDirectories, szIncluder) : 0; (i < aszDirectories.NumElements()) && !bFound; i++)
	{
		szPath.Init(aszDirectories.GetText(i));
		cFileUtil.AppendToPath(&szPath, szName);
		if (cFileUtil.Exists(szPath.Text()))
		{
			//The name's separators are the #include's; a path with both kinds isn't collapsed ("Sub/../Engine.h" on Windows).
			cFileUtil.FixSeparators(&szPath);
			cFileUtil.FullPath(&szPath);
			pszDest->Set(szPath);
			bFound = true;
		}
		szPath.Kill();
	}
	aszDirectories.Kill();
	return bFound;
}


//////////////////////////////////////////////////////////////////////////
//
// Where an #include is looked for, in order: "" includes next to the
// file that includes them first, then project uiProject's include
// directories, then the compiler's.
//
//////////////////////////////////////////////////////////////////////////
void CWorkspaceIndex::GetIncludeDirectories(size uiProject, const char* szIncluder, bool bSystem, CArrayChars* paszDest)
{
	CFileUtil			cFileUtil;
	CChars				szDirectory;
	CChars				szFileName;
	CVcxConfiguration*	pcConfiguration;

	if (!bSystem && szIncluder)
	{
		szFileName.Init();
		szDirectory.Init();
		cFileUtil.SplitPath(szIncluder, &szFileName, &szDirectory);
		paszDest->Add(szDirectory.Text());
		szDirectory.Kill();
		szFileName.Kill();
	}
	if (uiProject < mpcWorkspace->NumProjects())
	{
		pcConfiguration = GetProjectConfiguration(uiProject);
		if (pcConfiguration && mpcWorkspace->GetSolutionProject(uiProject)->GetProject())
		{
			mpcWorkspace->GetSolutionProject(uiProject)->GetProject()->GetIncludeDirectories(pcConfiguration, mpcWorkspace->GetProjectSolution(uiProject)->GetDirectory(), paszDest);
		}
	}
	mcProjectsMutex.Lock();
	FindSystemDirectories(uiProject, paszDest);
	mcProjectsMutex.Unlock();
}


//////////////////////////////////////////////////////////////////////////
//
// The project whose include directories a file's #includes are looked
// for in: its own, or (a header no project has as an item) that of the
// first unit indexed that included it.  MAX_SIZE if neither.
//
//////////////////////////////////////////////////////////////////////////
size CWorkspaceIndex::FindIncludeProject(const char* szIncluder)
{
	SWorkspaceIndexJob*	psJob;
	size				uiProject;

	uiProject = FindProjectOfFile(szIncluder);
	if (uiProject == WORKSPACE_NO_PROJECT)
	{
		psJob = FindIncluder(szIncluder);
		uiProject = psJob ? psJob->uiProject : WORKSPACE_NO_PROJECT;
	}
	return uiProject;
}


//////////////////////////////////////////////////////////////////////////
//
// FindIncludeProject, called with the index's mutex held.
//
//////////////////////////////////////////////////////////////////////////
size CWorkspaceIndex::FindIncludeProjectHeld(const char* szIncluder)
{
	SWorkspaceIndexJob*	psJob;
	size				uiProject;

	uiProject = FindProjectOfFile(szIncluder);
	if (uiProject == WORKSPACE_NO_PROJECT)
	{
		psJob = FindIncluderHeld(szIncluder);
		uiProject = psJob ? psJob->uiProject : WORKSPACE_NO_PROJECT;
	}
	return uiProject;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void KillWorkspaceIncludes(CArrayWorkspaceIncludes* pasIncludes)
{
	size	i;

	for (i = 0; i < pasIncludes->NumElements(); i++)
	{
		pasIncludes->Get(i)->szFileName.Kill();
	}
	pasIncludes->Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void KillWorkspaceNeeds(CArrayWorkspaceNeeds* pasNeeds)
{
	size	i;

	for (i = 0; i < pasNeeds->NumElements(); i++)
	{
		pasNeeds->Get(i)->szDeclared.Kill();
		pasNeeds->Get(i)->szKey.Kill();
		pasNeeds->Get(i)->szUser.Kill();
	}
	pasNeeds->Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CWrittenNames::Init(void)
{
	mcFirst.Init();
	maiNext.Init();
	maiKinds.Init();
	maszKeys.Init();
	maszDeclared.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CWrittenNames::Kill(void)
{
	maszDeclared.Kill();
	maszKeys.Kill();
	maiKinds.Kill();
	maiNext.Kill();
	mcFirst.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A symbol szName (uiNameLength characters) names, and the file that
// declares it.
//
//////////////////////////////////////////////////////////////////////////
void CWrittenNames::Add(const char* szName, size uiNameLength, const char* szKey, int iKind, const char* szDeclared)
{
	int32*	piFirst;
	bool	bAdded;

	piFirst = mcFirst.FindOrAdd(szName, uiNameLength, &bAdded);
	if (piFirst == NULL)
	{
		return;
	}
	maiNext.Add(bAdded ? -1 : *piFirst);
	*piFirst = (int32)maszKeys.NumElements();
	maiKinds.Add(iKind);
	maszKeys.Add(szKey);
	maszDeclared.Add(szDeclared);
}


size CWrittenNames::NumNames(void) { return maszKeys.NumElements(); }


//////////////////////////////////////////////////////////////////////////
//
// Each symbol whose name szText writes, outside its comments and
// literals, that another file than szUser declares: a need of szUser's
// (bDeclaredByUser false) whether the index has szUser using it or not.
// The number added.
//
//////////////////////////////////////////////////////////////////////////
size CWrittenNames::Find(const char* szUser, const char* szText, CArrayWorkspaceNeeds* pasDest)
{
	CHashSetString<>	cWords;
	SWorkspaceNeed*		psNeed;
	int32*				piFirst;
	size				uiLength;
	size				uiSkipped;
	size				uiStart;
	size				uiAdded;
	size				i;
	int32				iName;
	bool				bAdded;

	uiLength = strlen(szText);
	uiAdded = 0;
	cWords.Init();
	i = 0;
	while (i < uiLength)
	{
		uiSkipped = i;
		if (SkipSourceNonCode(szText, uiLength, &uiSkipped) != SOURCE_SKIPPED_NOTHING)
		{
			i = uiSkipped;
			continue;
		}
		if (!IsAsciiNameCharacter(szText[i]))
		{
			i++;
			continue;
		}
		if ((szText[i] >= '0') && (szText[i] <= '9'))
		{
			//A number's digits and letters are no name (0x1F, 10u).
			for (i++; (i < uiLength) && IsAsciiNameCharacter(szText[i]); i++)
			{
			}
			continue;
		}
		uiStart = i;
		for (i++; (i < uiLength) && IsAsciiNameCharacter(szText[i]); i++)
		{
		}
		cWords.FindOrAddIndex(&szText[uiStart], i - uiStart, &bAdded);
		if (!bAdded)
		{
			continue;
		}
		piFirst = mcFirst.Get(&szText[uiStart], i - uiStart);
		for (iName = piFirst ? *piFirst : -1; iName != -1; iName = maiNext.GetValue((size)iName))
		{
			if (StringInsensitiveCompare(maszDeclared.GetText((size)iName), szUser) == 0)
			{
				continue;
			}
			psNeed = pasDest->Add();
			psNeed->szUser.Init(szUser);
			psNeed->szKey.Init(maszKeys.GetText((size)iName));
			psNeed->uiKind = (uint8)maiKinds.GetValue((size)iName);
			psNeed->szDeclared.Init(maszDeclared.GetText((size)iName));
			psNeed->bDeclaredByUser = false;
			uiAdded++;
		}
	}
	cWords.Kill();
	return uiAdded;
}


//////////////////////////////////////////////////////////////////////////
//
// What a file can name that another declares, by name (CWrittenNames):
// the index's classes, enums, typedefs, free functions and function
// templates, globals and enumerators, each by its name without its
// scope, parameters or template arguments.  Not a class's members, not a
// function's own names, not an operator.
//
//////////////////////////////////////////////////////////////////////////
void CWorkspaceIndex::FindWrittenNames(CWrittenNames* pcDest)
{
	mcIndexMutex.LockShared();
	FindWrittenNamesHeld(pcDest);
	mcIndexMutex.UnlockShared();
}


//////////////////////////////////////////////////////////////////////////
//
// The files that use a macro #defined in one of paszDeclared (expand it,
// test it with #ifdef or defined(), #undef it), each once for each such
// macro, as needs of the file that #defines it: a macro isn't a need
// FindNeeds gives (Optimise #includes reads a file's own macros from the
// texts), but a header's #include that goes may have brought one to the
// files that #include the header.  The number
// added.
//
//////////////////////////////////////////////////////////////////////////
size CWorkspaceIndex::FindMacroNeeds(CArrayChars* paszDeclared, CArrayWorkspaceNeeds* pasDest)
{
	CCPPIndexSymbol*	pcSymbol;
	SCPPIndexLocation*	psLocation;
	SWorkspaceNeed*		psNeed;
	CArrayInt			aiDefiners;
	CArrayInt			aiUsers;
	size				uiAdded;
	size				i;
	size				j;
	size				k;
	const char*			szFile;

	uiAdded = 0;
	aiDefiners.Init();
	aiUsers.Init();
	mcIndexMutex.LockShared();
	for (i = 0; i < mcIndex.NumSymbols(); i++)
	{
		pcSymbol = mcIndex.GetSymbol(i);
		if (pcSymbol->meKind != CPPSK_Macro)
		{
			continue;
		}
		aiDefiners.ReInit();
		aiUsers.ReInit();
		for (j = 0; j < pcSymbol->NumLocations(); j++)
		{
			psLocation = pcSymbol->GetLocation(j);
			if (psLocation->uiRole != CPPIR_Reference)
			{
				szFile = mcIndex.GetFileName(psLocation->uiFile);
				for (k = 0; k < paszDeclared->NumElements(); k++)
				{
					if (StringInsensitiveCompare(paszDeclared->GetText(k), szFile) == 0)
					{
						aiDefiners.AddIfUnique((int)psLocation->uiFile);
					}
				}
			}
			else
			{
				aiUsers.AddIfUnique((int)psLocation->uiFile);
			}
		}
		for (j = 0; j < aiDefiners.NumElements(); j++)
		{
			for (k = 0; k < aiUsers.NumElements(); k++)
			{
				if (aiUsers.GetValue(k) == aiDefiners.GetValue(j))
				{
					continue;
				}
				psNeed = pasDest->Add();
				psNeed->szUser.Init(mcIndex.GetFileName((size)aiUsers.GetValue(k)));
				psNeed->szKey.Init(pcSymbol->mszKey);
				psNeed->uiKind = CPPSK_Macro;
				psNeed->szDeclared.Init(mcIndex.GetFileName((size)aiDefiners.GetValue(j)));
				psNeed->bDeclaredByUser = false;
				uiAdded++;
			}
		}
	}
	mcIndexMutex.UnlockShared();
	aiUsers.Kill();
	aiDefiners.Kill();
	return uiAdded;
}


//////////////////////////////////////////////////////////////////////////
//
// The macros szFile expands (in its code, or in the body of a macro of
// its own that a unit expanded: the index places a macro a body uses at
// the body's token), each as a need of szFile on a file that #defines it,
// one need for each such file.  A macro szFile #defines itself isn't one.
// A header whose macro's body uses another's then gets the #include it
// lacks.  The number added.
//
//////////////////////////////////////////////////////////////////////////
size CWorkspaceIndex::FindFileMacroNeeds(const char* szFile, CArrayWorkspaceNeeds* pasDest)
{
	CCPPIndexSymbol*	pcSymbol;
	SCPPIndexLocation*	psLocation;
	SWorkspaceNeed*		psNeed;
	CArrayInt			aiDefiners;
	size				uiAdded;
	size				i;
	size				j;
	bool				bUsed;
	bool				bOwn;

	uiAdded = 0;
	aiDefiners.Init();
	mcIndexMutex.LockShared();
	for (i = 0; i < mcIndex.NumSymbols(); i++)
	{
		pcSymbol = mcIndex.GetSymbol(i);
		if (pcSymbol->meKind != CPPSK_Macro)
		{
			continue;
		}
		aiDefiners.ReInit();
		bUsed = false;
		bOwn = false;
		for (j = 0; j < pcSymbol->NumLocations(); j++)
		{
			psLocation = pcSymbol->GetLocation(j);
			if (StringInsensitiveCompare(mcIndex.GetFileName(psLocation->uiFile), szFile) != 0)
			{
				if (psLocation->uiRole != CPPIR_Reference)
				{
					aiDefiners.AddIfUnique((int)psLocation->uiFile);
				}
			}
			else if (psLocation->uiRole != CPPIR_Reference)
			{
				bOwn = true;
			}
			else if (psLocation->uiUsage == CPPUT_MacroUse)
			{
				bUsed = true;
			}
		}
		if (!bUsed || bOwn)
		{
			continue;
		}
		for (j = 0; j < aiDefiners.NumElements(); j++)
		{
			psNeed = pasDest->Add();
			psNeed->szUser.Init(szFile);
			psNeed->szKey.Init(pcSymbol->mszKey);
			psNeed->uiKind = CPPSK_Macro;
			psNeed->szDeclared.Init(mcIndex.GetFileName((size)aiDefiners.GetValue(j)));
			psNeed->bDeclaredByUser = false;
			uiAdded++;
		}
	}
	mcIndexMutex.UnlockShared();
	aiDefiners.Kill();
	return uiAdded;
}


//////////////////////////////////////////////////////////////////////////
//
// FindWrittenNames, called with the index's mutex held.
//
//////////////////////////////////////////////////////////////////////////
void CWorkspaceIndex::FindWrittenNamesHeld(CWrittenNames* pcDest)
{
	CCPPIndexSymbol*	pcSymbol;
	CCPPIndexSymbol*	pcOuter;
	CChars				szOuter;
	const char*			szKey;
	size				i;
	size				uiEnd;
	size				uiStart;
	size				j;
	int					iDeclared;
	int					iKind;

	for (i = 0; i < mcIndex.NumSymbols(); i++)
	{
		pcSymbol = mcIndex.GetSymbol(i);
		iKind = pcSymbol->meKind;
		if (!IsCPPClassKind(iKind) && !IsCPPFunctionKind(iKind) && (iKind != CPPSK_Enum) && (iKind != CPPSK_Typedef) && (iKind != CPPSK_AliasTemplate) &&
			(iKind != CPPSK_Variable) && (iKind != CPPSK_VariableTemplate) && (iKind != CPPSK_Enumerator))
		{
			continue;
		}
		szKey = pcSymbol->mszKey.Text();
		if (strchr(szKey, '@') != NULL)
		{
			//A function's own: a local.
			continue;
		}
		uiEnd = FindCPPKeyNameEnd(szKey, 0);
		uiStart = 0;
		for (j = 0; j + 1 < uiEnd; j++)
		{
			if ((szKey[j] == ':') && (szKey[j + 1] == ':'))
			{
				uiStart = j + 2;
			}
		}
		if ((uiStart >= uiEnd) || !IsAsciiNameCharacter(szKey[uiStart]) || (strncmp(&szKey[uiStart], "operator", 8) == 0))
		{
			continue;
		}
		if (uiStart > 0)
		{
			//A member of a class is named through its object or its class, which is named too.
			szOuter.Init();
			szOuter.AppendSubString(szKey, uiStart - 2);
			pcOuter = mcIndex.FindSymbol(szOuter.Text());
			szOuter.Kill();
			if (pcOuter && IsCPPClassKind(pcOuter->meKind))
			{
				continue;
			}
		}
		iDeclared = FindDeclaringFile(pcSymbol);
		if (iDeclared != -1)
		{
			pcDest->Add(&szKey[uiStart], uiEnd - uiStart, szKey, iKind, mcIndex.GetFileName((size)iDeclared));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The solution a file is judged by: the solution
// of the project it is an item of, else the first open solution whose
// folder it is in.  *pbHas: the solution has the file as an item.  NULL
// if no open solution has it.
//
//////////////////////////////////////////////////////////////////////////
CBuildWorkspaceSolution* CWorkspaceIndex::FindSolutionOfFile(const char* szFileName, bool* pbHas)
{
	SBuildWorkspaceProject*		psProject;
	CBuildWorkspaceSolution*	pcSolution;
	size						uiProject;
	size						uiSolution;
	size						uiNumSolutions;

	*pbHas = false;
	if (mpcWorkspace == NULL)
	{
		return NULL;
	}
	uiProject = FindProjectOfFile(szFileName);
	if (uiProject != WORKSPACE_NO_PROJECT)
	{
		psProject = mpcWorkspace->GetProject(uiProject);
		pcSolution = psProject ? mpcWorkspace->GetSolution(psProject->uiSolution) : NULL;
		if (pcSolution)
		{
			*pbHas = true;
			return pcSolution;
		}
	}
	uiNumSolutions = mpcWorkspace->NumSolutions();
	for (uiSolution = 0; uiSolution < uiNumSolutions; uiSolution++)
	{
		pcSolution = mpcWorkspace->GetSolution(uiSolution);
		if (IsInSolutionFolder(pcSolution->mszFile.Text(), szFileName))
		{
			return pcSolution;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the file is one of the files its solution's settings name
// (SSolutionSettings, its .hcp65solution): test data, which a test reads
// as it is, so Optimise #includes and IncludeHygiene leave it alone; or
// an exported header (B4), whose #includes are what it gives its
// includers, so they are never taken out and an includer has all they
// bring.
//
//////////////////////////////////////////////////////////////////////////
bool CWorkspaceIndex::IsTestData(const char* szFileName)
{
	return IsSolutionFile(szFileName, false);
}


bool CWorkspaceIndex::IsExported(const char* szFileName)
{
	return IsSolutionFile(szFileName, true);
}


bool CWorkspaceIndex::IsSolutionFile(const char* szFileName, bool bExported)
{
	SSolutionSettings			sSettings;
	CBuildWorkspaceSolution*	pcSolution;
	const char*					szSolutionFile;
	bool						bHas;
	bool						bResult;

	pcSolution = FindSolutionOfFile(szFileName, &bHas);
	if (pcSolution == NULL)
	{
		return false;
	}
	szSolutionFile = pcSolution->mszFile.Text();
	sSettings.Init();
	bResult = false;
	if (sSettings.Read(szSolutionFile))
	{
		bResult = bExported ? sSettings.IsExported(szSolutionFile, szFileName, bHas) : sSettings.IsTestData(szSolutionFile, szFileName, bHas);
	}
	sSettings.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the file's solution's settings say it needs the #include
// szInclude (as written, without its quotes) though nothing it names
// comes from it: Optimise #includes found it didn't compile without
// (SetNeededIncludes), so IncludeHygiene, which makes no such trial,
// doesn't report it.
//
//////////////////////////////////////////////////////////////////////////
bool CWorkspaceIndex::IsNeededInclude(const char* szFileName, const char* szInclude)
{
	SSolutionSettings			sSettings;
	CBuildWorkspaceSolution*	pcSolution;
	bool						bHas;
	bool						bResult;

	pcSolution = FindSolutionOfFile(szFileName, &bHas);
	if (pcSolution == NULL)
	{
		return false;
	}
	sSettings.Init();
	bResult = sSettings.Read(pcSolution->mszFile.Text()) && sSettings.IsNeeded(pcSolution->mszFile.Text(), szFileName, szInclude);
	sSettings.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The #includes the file needs though it names nothing of theirs, as
// Optimise #includes has just found them, kept in its solution's
// settings in place of those it had for the file.  The settings are
// written only if they change.  False if they couldn't be.
//
//////////////////////////////////////////////////////////////////////////
bool CWorkspaceIndex::SetNeededIncludes(const char* szFileName, CArrayChars* paszIncludes)
{
	SSolutionSettings			sSettings;
	CBuildWorkspaceSolution*	pcSolution;
	bool						bHas;
	bool						bResult;

	pcSolution = FindSolutionOfFile(szFileName, &bHas);
	if (pcSolution == NULL)
	{
		return false;
	}
	sSettings.Init();
	sSettings.Read(pcSolution->mszFile.Text());
	bResult = true;
	if (sSettings.SetNeeded(pcSolution->mszFile.Text(), szFileName, paszIncludes))
	{
		bResult = sSettings.Write(pcSolution->mszFile.Text());
	}
	sSettings.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Each #include a file's text writes (as FindIncludesOf reads them: one
// an #if leaves out is one too), in the text's order, with the file it
// finds and whether it is inside an #if.  The #ifndef of an include
// guard (the text's first directive, with its #define next) isn't an #if
// here.  The number found.
//
//////////////////////////////////////////////////////////////////////////
size CWorkspaceIndex::FindIncludesIn(const char* szFileName, const char* szText, CArrayWorkspaceIncludes* pasDest)
{
	return FindIncludesInProject(FindIncludeProject(szFileName), szFileName, szText, pasDest);
}


//////////////////////////////////////////////////////////////////////////
//
// FindIncludesIn, called with the index's mutex held (the Analyse
// command's checks run with it held).
//
//////////////////////////////////////////////////////////////////////////
size CWorkspaceIndex::FindIncludesInHeld(const char* szFileName, const char* szText, CArrayWorkspaceIncludes* pasDest)
{
	return FindIncludesInProject(FindIncludeProjectHeld(szFileName), szFileName, szText, pasDest);
}


//////////////////////////////////////////////////////////////////////////
//
// FindIncludesIn's work, its #includes looked for as project uiProject's
// (FindIncludeProject).
//
//////////////////////////////////////////////////////////////////////////
size CWorkspaceIndex::FindIncludesInProject(size uiProject, const char* szFileName, const char* szText, CArrayWorkspaceIncludes* pasDest)
{
	CArrayIncludeDirectives		asDirectives;
	SIncludeDirective*			psDirective;
	SWorkspaceInclude*			psInclude;
	CChars						szName;
	const char*					szNewLine;
	size						uiLength;
	size						uiLine;
	size						uiNext;
	size						uiName;
	size						uiAfter;
	size						uiDirective;
	size						uiDirectives;
	size						uiGuard;
	size						i;
	int							iDepth;
	int							iGuardDepth;

	uiLength = strlen(szText);
	asDirectives.Init();
	FindIncludeDirectives(szText, uiLength, &asDirectives);

	iDepth = 0;
	iGuardDepth = 0;
	uiDirectives = 0;
	uiGuard = 0;
	i = 0;
	for (uiLine = 0; (uiLine < uiLength) && (i < asDirectives.NumElements()); uiLine = uiNext)
	{
		szNewLine = strchr(&szText[uiLine], '\n');
		uiNext = szNewLine ? (size)(szNewLine - szText) + 1 : uiLength;
		psDirective = asDirectives.Get(i);
		if (psDirective->uiLineStart == uiLine)
		{
			psInclude = pasDest->Add();
			psInclude->uiLineStart = uiLine;
			psInclude->uiLineEnd = uiNext;
			psInclude->uiNameStart = psDirective->uiNameStart;
			psInclude->uiNameEnd = psDirective->uiNameEnd;
			psInclude->iLine = psDirective->iLine;
			psInclude->bSystem = psDirective->bSystem;
			psInclude->bConditional = (iDepth > iGuardDepth);
			psInclude->bText = psDirective->bInBraces || (!psDirective->bSystem && !IsSourceDeclarationsFile(&szText[psDirective->uiNameStart], psDirective->uiNameEnd - psDirective->uiNameStart));
			psInclude->szFileName.Init();
			szName.Init();
			szName.AppendSubString(szText, psDirective->uiNameStart, psDirective->uiNameEnd);
			szName.Replace('\\', '/');
			FindIncludeFile(uiProject, szFileName, szName.Text(), psDirective->bSystem, &psInclude->szFileName, psDirective->bNext);
			szName.Kill();
			i++;
			uiDirectives++;
			continue;
		}

		uiDirective = FindSourceDirective(szText, uiLine, &uiName, &uiAfter);
		if (uiDirective == 0)
		{
			continue;
		}
		uiDirectives++;
		if ((uiDirective >= 2) && (strncmp(&szText[uiName], "if", 2) == 0))
		{
			iDepth++;
			if ((uiDirectives == 1) && (uiDirective == 6) && (strncmp(&szText[uiName], "ifndef", 6) == 0))
			{
				uiGuard = uiAfter;
			}
		}
		else if ((uiDirective == 5) && (strncmp(&szText[uiName], "endif", 5) == 0))
		{
			iDepth--;
		}
		else if ((uiDirectives == 2) && (uiGuard != 0) && (uiDirective == 6) && (strncmp(&szText[uiName], "define", 6) == 0))
		{
			//The guard's #define: the same name as its #ifndef.
			for (uiLength = 0; IsAsciiNameCharacter(szText[uiGuard + uiLength]) && (szText[uiGuard + uiLength] == szText[uiAfter + uiLength]); uiLength++)
			{
			}
			if (!IsAsciiNameCharacter(szText[uiGuard + uiLength]) && !IsAsciiNameCharacter(szText[uiAfter + uiLength]))
			{
				iGuardDepth = 1;
			}
			uiLength = strlen(szText);
		}
	}
	asDirectives.Kill();
	return pasDest->NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
// What an #include in szIncluder writes to find the file szTarget: its
// path from the first of the directories #includes are looked for in
// that it is under, the shortest there is ("Gauge.h" beside it,
// "BaseLib/Chars.h" from a project's include directory).  False if it is
// under none of them (pszDest is then its name alone).
//
//////////////////////////////////////////////////////////////////////////
bool CWorkspaceIndex::MakeIncludeName(const char* szIncluder, const char* szTarget, CChars* pszDest)
{
	CFileUtil	cFileUtil;
	CArrayChars	aszDirectories;
	CChars		szName;
	CChars		szFound;
	CChars		szDirectory;
	size		uiProject;
	size		uiLength;
	size		i;
	bool		bFound;

	uiProject = FindIncludeProject(szIncluder);
	aszDirectories.Init();
	GetIncludeDirectories(uiProject, szIncluder, false, &aszDirectories);
	bFound = false;
	for (i = 0; i < aszDirectories.NumElements(); i++)
	{
		szDirectory.Init(aszDirectories.GetText(i));
		cFileUtil.FixSeparators(&szDirectory);
		cFileUtil.FullPath(&szDirectory);
		uiLength = szDirectory.Length();
		if ((uiLength > 0) && (strlen(szTarget) > uiLength + 1) && (MemICmp(szDirectory.Text(), szTarget, uiLength) == 0) && IsPathSeparator(szTarget[uiLength]))
		{
			szName.Init(&szTarget[uiLength + 1]);
			szName.Replace('\\', '/');
			szFound.Init();
			if ((!bFound || (szName.Length() < pszDest->Length())) && FindIncludeFile(uiProject, szIncluder, szName.Text(), false, &szFound) && (StringInsensitiveCompare(szFound.Text(), szTarget) == 0))
			{
				pszDest->Set(szName);
				bFound = true;
			}
			szFound.Kill();
			szName.Kill();
		}
		szDirectory.Kill();
	}
	aszDirectories.Kill();
	if (!bFound)
	{
		for (i = strlen(szTarget); (i > 0) && (szTarget[i - 1] != '/') && (szTarget[i - 1] != '\\'); i--)
		{
		}
		pszDest->Set(&szTarget[i]);
	}
	return bFound;
}


//////////////////////////////////////////////////////////////////////////
//
// The file that declares a symbol, as the index numbers it: what a file
// that names the symbol must #include.  A class's, a class template's or
// an enum's is the one that defines it; anything else's is the first
// header that declares it, or the first file if no header does.  -1 if
// nothing declares it, or it is declared wherever it is named (a
// namespace, a function's own names).  Call it with the index's mutex
// held.
//
//////////////////////////////////////////////////////////////////////////
int CWorkspaceIndex::FindDeclaringFile(CCPPIndexSymbol* pcSymbol)
{
	SCPPIndexLocation*	psLocation;
	size				i;
	int					iFirst;

	if ((pcSymbol->mszKey.Text()[0] == '@') || (pcSymbol->meKind == CPPSK_Namespace) || (pcSymbol->meKind == CPPSK_TypeParameter) || (pcSymbol->meKind == CPPSK_Parameter) ||
		(pcSymbol->meKind == CPPSK_ValueParameter) || (pcSymbol->meKind == CPPSK_TemplateTemplateParameter) || (pcSymbol->meKind == CPPSK_Label) || (pcSymbol->meKind == CPPSK_BuiltinType) ||
		(pcSymbol->meKind == CPPSK_Macro))
	{
		return -1;
	}
	if (IsCPPClassKind(pcSymbol->meKind) || (pcSymbol->meKind == CPPSK_Enum))
	{
		psLocation = pcSymbol->GetDefinition();
		if (psLocation)
		{
			return (int)psLocation->uiFile;
		}
	}
	iFirst = -1;
	for (i = 0; i < pcSymbol->NumLocations(); i++)
	{
		psLocation = pcSymbol->GetLocation(i);
		if (psLocation->uiRole == CPPIR_Reference)
		{
			continue;
		}
		if (FindSourceFileKind(mcIndex.GetFileName(psLocation->uiFile)) == SFK_Header)
		{
			return (int)psLocation->uiFile;
		}
		if (iFirst == -1)
		{
			iFirst = (int)psLocation->uiFile;
		}
	}
	return iFirst;
}


//////////////////////////////////////////////////////////////////////////
//
// What files need of other files: each symbol that the file szUser (any
// file, if NULL) names, or defines out of the header that declares it,
// and that another file declares (one of paszDeclared, if not NULL), once
// for each file that names it.  A name in a template's declaration that
// only its instances resolve isn't a need of the template's file: the
// #include goes where the instance is (Refactorings.txt, 15).  What a
// file declares for itself it doesn't need, but a class it declares and
// doesn't define it does (bDeclaredByUser).  A name the file declares
// with a typedef or an alias (CPPIF_TYPEDEF), or a member of one, is
// never a need, whatever kind the index made the symbol (a typedef and a
// class of the same key are one symbol).  The number added.
//
//////////////////////////////////////////////////////////////////////////
size CWorkspaceIndex::FindNeeds(const char* szUser, CArrayChars* paszDeclared, CArrayWorkspaceNeeds* pasDest)
{
	size	uiAdded;

	mcIndexMutex.LockShared();
	uiAdded = FindNeedsHeld(szUser, paszDeclared, pasDest);
	mcIndexMutex.UnlockShared();
	return uiAdded;
}


//////////////////////////////////////////////////////////////////////////
//
// FindNeeds, called with the index's mutex held (the Analyse command's
// checks run with it held).
//
//////////////////////////////////////////////////////////////////////////
size CWorkspaceIndex::FindNeedsHeld(const char* szUser, CArrayChars* paszDeclared, CArrayWorkspaceNeeds* pasDest)
{
	CCPPIndexSymbol*	pcSymbol;
	SCPPIndexLocation*	psLocation;
	SWorkspaceNeed*		psNeed;
	CArrayInt			aiUsers;
	CArrayInt			aiDeclarers;
	CHashSetString<>	cTypedefs;
	CChars				szTypedef;
	size				uiAdded;
	size				i;
	size				j;
	size				k;
	int					iUser;
	int					iDeclared;
	int					iFile;
	bool				bClass;
	bool				bWanted;

	uiAdded = 0;
	iUser = szUser ? mcIndex.FindFileIndex(szUser) : -1;
	if (szUser && (iUser == -1))
	{
		return 0;
	}

	//Each file's typedefs and aliases, as "<file>|<key>".
	cTypedefs.Init();
	szTypedef.Init();
	for (i = 0; i < mcIndex.NumSymbols(); i++)
	{
		pcSymbol = mcIndex.GetSymbol(i);
		for (j = 0; j < pcSymbol->NumLocations(); j++)
		{
			psLocation = pcSymbol->GetLocation(j);
			if ((psLocation->uiFlags & CPPIF_TYPEDEF) && ((iUser == -1) || ((int)psLocation->uiFile == iUser)))
			{
				szTypedef.Clear();
				szTypedef.Append((int)psLocation->uiFile)->Append('|')->Append(pcSymbol->mszKey.Text());
				cTypedefs.FindOrAddIndex(szTypedef.Text());
			}
		}
	}

	aiUsers.Init();
	aiDeclarers.Init();
	for (i = 0; i < mcIndex.NumSymbols(); i++)
	{
		pcSymbol = mcIndex.GetSymbol(i);
		iDeclared = FindDeclaringFile(pcSymbol);
		if (iDeclared == -1)
		{
			continue;
		}
		if (paszDeclared)
		{
			bWanted = false;
			for (j = 0; (j < paszDeclared->NumElements()) && !bWanted; j++)
			{
				bWanted = StringInsensitiveCompare(mcIndex.GetFileName((size)iDeclared), paszDeclared->GetText(j)) == 0;
			}
			if (!bWanted)
			{
				continue;
			}
		}
		bClass = IsCPPClassKind(pcSymbol->meKind) || (pcSymbol->meKind == CPPSK_Enum);

		//The files that name it, and those that declare it.
		aiUsers.ReInit();
		aiDeclarers.ReInit();
		for (j = 0; j < pcSymbol->NumLocations(); j++)
		{
			psLocation = pcSymbol->GetLocation(j);
			iFile = (int)psLocation->uiFile;
			if ((iFile == iDeclared) || ((iUser != -1) && (iFile != iUser)))
			{
				continue;
			}
			if (psLocation->uiRole == CPPIR_Declaration)
			{
				aiDeclarers.AddIfUnique(iFile);
			}
			else if ((psLocation->uiRole == CPPIR_Definition) ? !bClass : !(psLocation->uiFlags & CPPIF_INSTANCE) && !((psLocation->uiFlags & CPPIF_MACRO_BODY) && mcIndex.IsSharedPlace(psLocation)))
			{
				//Not a name a template's instances or a macro's expansions resolve differently: the file can't need them all.
				aiUsers.AddIfUnique(iFile);
			}
		}
		for (j = 0; j < aiUsers.NumElements(); j++)
		{
			iFile = aiUsers.GetValue(j);
			bWanted = true;
			for (k = 0; k < aiDeclarers.NumElements(); k++)
			{
				if (aiDeclarers.GetValue(k) == iFile)
				{
					//It declares it for itself: enough, unless it is a class (it may need all of it).
					bWanted = bClass;
				}
			}
			if (!bWanted || ((cTypedefs.NumElements() > 0) && IsTypedefOf(&cTypedefs, iFile, pcSymbol->mszKey.Text(), &szTypedef)))
			{
				continue;
			}
			psNeed = pasDest->Add();
			psNeed->szUser.Init(mcIndex.GetFileName((size)iFile));
			psNeed->szKey.Init(pcSymbol->mszKey);
			psNeed->uiKind = (uint8)pcSymbol->meKind;
			psNeed->szDeclared.Init(mcIndex.GetFileName((size)iDeclared));
			psNeed->bDeclaredByUser = false;
			for (k = 0; k < aiDeclarers.NumElements(); k++)
			{
				psNeed->bDeclaredByUser |= (aiDeclarers.GetValue(k) == iFile);
			}
			uiAdded++;
		}
	}
	aiDeclarers.Kill();
	aiUsers.Kill();
	szTypedef.Kill();
	cTypedefs.Kill();
	return uiAdded;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the file iFile declares szKey, or what it is a member of (each
// part before a "::"), with a typedef or an alias (FindNeedsHeld's
// pcTypedefs).
//
//////////////////////////////////////////////////////////////////////////
bool CWorkspaceIndex::IsTypedefOf(CHashSetString<>* pcTypedefs, int iFile, const char* szKey, CChars* pszScratch)
{
	const char*	szAt;

	pszScratch->Clear();
	pszScratch->Append(iFile)->Append('|');
	for (szAt = strstr(szKey, "::"); szAt; szAt = strstr(szAt + 2, "::"))
	{
		pszScratch->Append(szKey, (size)(szAt - szKey));
		if (pcTypedefs->HasKey(pszScratch->Text()))
		{
			return true;
		}
		pszScratch->SetLength(pszScratch->Length() - (size)(szAt - szKey));
	}
	pszScratch->Append(szKey);
	return pcTypedefs->HasKey(pszScratch->Text());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIncludeGraph::Init(CWorkspaceIndex* pcIndex, CWorkspaceFileTexts* pcTexts)
{
	mpcIndex = pcIndex;
	mpcTexts = pcTexts;
	masFiles.Init();
	mbIndexHeld = false;
	mbFollowSystem = false;
}


//////////////////////////////////////////////////////////////////////////
//
// As Init, for a graph read while its owner holds the index's mutex (the
// Analyse command's checks).
//
//////////////////////////////////////////////////////////////////////////
void CIncludeGraph::InitHeld(CWorkspaceIndex* pcIndex, CWorkspaceFileTexts* pcTexts)
{
	Init(pcIndex, pcTexts);
	mbIndexHeld = true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIncludeGraph::Kill(void)
{
	size	i;

	for (i = 0; i < masFiles.NumElements(); i++)
	{
		masFiles.Get(i)->aszSystem.Kill();
		masFiles.Get(i)->acConditional.Kill();
		masFiles.Get(i)->aiIncludes.Kill();
		masFiles.Get(i)->szFileName.Kill();
	}
	masFiles.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A file's number here, given one if it has none.
//
//////////////////////////////////////////////////////////////////////////
int CIncludeGraph::Get(const char* szFileName)
{
	SIncludeGraphFile*	psFile;
	size				i;

	for (i = 0; i < masFiles.NumElements(); i++)
	{
		if (StringInsensitiveCompare(masFiles.Get(i)->szFileName.Text(), szFileName) == 0)
		{
			return (int)i;
		}
	}
	psFile = masFiles.Add();
	psFile->szFileName.Init(szFileName);
	psFile->bRead = false;
	psFile->bOpaque = false;
	psFile->iExported = -1;
	psFile->aiIncludes.Init();
	psFile->aszSystem.Init();
	psFile->acConditional.Init();
	return (int)(masFiles.NumElements() - 1);
}


char* CIncludeGraph::GetFileName(int iFile) { return masFiles.Get((size)iFile)->szFileName.Text(); }
bool CIncludeGraph::IsOpaque(int iFile) { return masFiles.Get((size)iFile)->bOpaque; }
size CIncludeGraph::NumFiles(void) { return masFiles.NumElements(); }


//////////////////////////////////////////////////////////////////////////
//
// Whether the file is an exported header: its
// solution's settings say it bundles others on purpose, so its #includes
// are what it gives its includers.  Asked of its solution once.
//
//////////////////////////////////////////////////////////////////////////
bool CIncludeGraph::IsExported(int iFile)
{
	SIncludeGraphFile*	psFile;

	psFile = masFiles.Get((size)iFile);
	if (psFile->iExported == -1)
	{
		psFile->iExported = mpcIndex->IsExported(psFile->szFileName.Text()) ? 1 : 0;
	}
	return psFile->iExported == 1;
}


//////////////////////////////////////////////////////////////////////////
//
// The files a file #includes (its text read once, as it is asked), each
// once, in the order it first #includes them.
//
//////////////////////////////////////////////////////////////////////////
size CIncludeGraph::NumIncludes(int iFile)
{
	Read(iFile);
	return masFiles.Get((size)iFile)->aiIncludes.NumElements();
}


int CIncludeGraph::GetInclude(int iFile, size uiIndex)
{
	Read(iFile);
	return masFiles.Get((size)iFile)->aiIncludes.GetValue(uiIndex);
}


//////////////////////////////////////////////////////////////////////////
//
// The name a file's <> #include gives what it #includes ("string.h"),
// empty if it is a "" one.
//
//////////////////////////////////////////////////////////////////////////
char* CIncludeGraph::GetSystemName(int iFile, size uiIndex)
{
	Read(iFile);
	return masFiles.Get((size)iFile)->aszSystem.GetText(uiIndex);
}


//////////////////////////////////////////////////////////////////////////
//
// The compiler's own headers' #includes are followed too: asked before
// any file is.
//
//////////////////////////////////////////////////////////////////////////
void CIncludeGraph::FollowSystem(void)
{
	mbFollowSystem = true;
}


//////////////////////////////////////////////////////////////////////////
//
// An #include a file is to be given, as if it had it.
//
//////////////////////////////////////////////////////////////////////////
void CIncludeGraph::AddInclude(int iFile, int iIncluded)
{
	Read(iFile);
	if (masFiles.Get((size)iFile)->aiIncludes.Find(iIncluded) == ARRAY_ELEMENT_NOT_FOUND)
	{
		masFiles.Get((size)iFile)->aiIncludes.Add(iIncluded);
		masFiles.Get((size)iFile)->aszSystem.Add("");
		masFiles.Get((size)iFile)->acConditional.Add(0);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The files a file #includes, read from its text once.
//
//////////////////////////////////////////////////////////////////////////
void CIncludeGraph::Read(int iFile)
{
	CTextFile				cFile;
	CArrayWorkspaceIncludes	asIncludes;
	SWorkspaceInclude*		psInclude;
	CChars					szName;
	CChars					szFileName;
	const char*				szText;
	size					uiLength;
	size					i;
	int						iIncluded;

	if (masFiles.Get((size)iFile)->bRead)
	{
		return;
	}
	masFiles.Get((size)iFile)->bRead = true;
	if (masFiles.Get((size)iFile)->bOpaque && !mbFollowSystem)
	{
		return;
	}

	szFileName.Init(masFiles.Get((size)iFile)->szFileName);
	cFile.Init();
	if (mpcTexts->GetFileText(szFileName.Text(), &cFile, &szText, &uiLength))
	{
		asIncludes.Init();
		if (mbIndexHeld)
		{
			mpcIndex->FindIncludesInHeld(szFileName.Text(), szText, &asIncludes);
		}
		else
		{
			mpcIndex->FindIncludesIn(szFileName.Text(), szText, &asIncludes);
		}
		for (i = 0; i < asIncludes.NumElements(); i++)
		{
			psInclude = asIncludes.Get(i);
			if (psInclude->szFileName.Empty())
			{
				continue;
			}
			iIncluded = Get(psInclude->szFileName.Text());
			if (psInclude->bSystem && !masFiles.Get((size)iIncluded)->bRead)
			{
				masFiles.Get((size)iIncluded)->bOpaque = true;
			}
			if (masFiles.Get((size)iFile)->aiIncludes.Find(iIncluded) == ARRAY_ELEMENT_NOT_FOUND)
			{
				masFiles.Get((size)iFile)->aiIncludes.Add(iIncluded);
				szName.Init();
				if (psInclude->bSystem)
				{
					szName.AppendSubString(szText, psInclude->uiNameStart, psInclude->uiNameEnd);
				}
				masFiles.Get((size)iFile)->aszSystem.Add(szName.Text());
				masFiles.Get((size)iFile)->acConditional.Add(psInclude->bConditional ? 1 : 0);
				szName.Kill();
			}
			else if (!psInclude->bConditional)
			{
				masFiles.Get((size)iFile)->acConditional.SetValue((size)masFiles.Get((size)iFile)->aiIncludes.Find(iIncluded), 0);
			}
		}
		KillWorkspaceIncludes(&asIncludes);
	}
	cFile.Kill();
	szFileName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Every file iFrom reaches through #includes (not itself, unless one of
// them #includes it), added to paiDest.  The #includes that iCutFrom has
// of the files of paiCutTo aren't followed (if it isn't NULL): what would
// be reached without them.
//
//////////////////////////////////////////////////////////////////////////
void CIncludeGraph::FindReached(int iFrom, int iCutFrom, CArrayInt* paiCutTo, CArrayInt* paiDest)
{
	CArrayInt	aiStack;
	CArrayChar	acSeen;
	size		i;
	size		j;
	int			iFile;
	int			iIncluded;
	bool		bCut;

	acSeen.Init();
	aiStack.Init();
	aiStack.Add(iFrom);
	while (aiStack.NumElements() > 0)
	{
		iFile = aiStack.GetValue(aiStack.NumElements() - 1);
		aiStack.RemoveAt(aiStack.NumElements() - 1);
		Read(iFile);
		for (i = 0; i < masFiles.Get((size)iFile)->aiIncludes.NumElements(); i++)
		{
			iIncluded = masFiles.Get((size)iFile)->aiIncludes.GetValue(i);
			bCut = false;
			for (j = 0; paiCutTo && (iFile == iCutFrom) && (j < paiCutTo->NumElements()) && !bCut; j++)
			{
				bCut = (paiCutTo->GetValue(j) == iIncluded);
			}
			while (acSeen.NumElements() < masFiles.NumElements())
			{
				acSeen.Add(0);
			}
			if (bCut || acSeen.GetValue((size)iIncluded))
			{
				continue;
			}
			acSeen.SetValue((size)iIncluded, 1);
			paiDest->Add(iIncluded);
			aiStack.Add(iIncluded);
		}
	}
	aiStack.Kill();
	acSeen.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIncludeGraph::Reaches(int iFrom, int iTo, int iCutFrom, CArrayInt* paiCutTo)
{
	CArrayInt	aiReached;
	size		i;
	bool		bReaches;

	aiReached.Init();
	FindReached(iFrom, iCutFrom, paiCutTo, &aiReached);
	bReaches = false;
	for (i = 0; (i < aiReached.NumElements()) && !bReaches; i++)
	{
		bReaches = (aiReached.GetValue(i) == iTo);
	}
	aiReached.Kill();
	return bReaches;
}


//////////////////////////////////////////////////////////////////////////
//
// The fewest #includes that lead from iFrom to one of paiTo: 0 if it is
// one, -1 if none do.  Only those not in an #if, unless bConditional: what
// one in an #if brings may be left out where the file is compiled, as
// GCC's <stdlib.h> leaves out <math.h>.
//
//////////////////////////////////////////////////////////////////////////
int CIncludeGraph::FindDistance(int iFrom, CArrayInt* paiTo, bool bConditional)
{
	CArrayInt	aiQueue;
	CArrayInt	aiDistance;
	CArrayChar	acSeen;
	size		i;
	size		j;
	int			iFile;
	int			iIncluded;
	int			iFound;

	aiQueue.Init();
	aiDistance.Init();
	acSeen.Init();
	aiQueue.Add(iFrom);
	aiDistance.Add(0);
	iFound = -1;
	for (i = 0; (i < aiQueue.NumElements()) && (iFound == -1); i++)
	{
		iFile = aiQueue.GetValue(i);
		if (paiTo->Find(iFile) != ARRAY_ELEMENT_NOT_FOUND)
		{
			iFound = aiDistance.GetValue(i);
			continue;
		}
		Read(iFile);
		while (acSeen.NumElements() < masFiles.NumElements())
		{
			acSeen.Add(0);
		}
		acSeen.SetValue((size)iFile, 1);
		for (j = 0; j < masFiles.Get((size)iFile)->aiIncludes.NumElements(); j++)
		{
			iIncluded = masFiles.Get((size)iFile)->aiIncludes.GetValue(j);
			if (!acSeen.GetValue((size)iIncluded) && (bConditional || !masFiles.Get((size)iFile)->acConditional.GetValue(j)))
			{
				acSeen.SetValue((size)iIncluded, 1);
				aiQueue.Add(iIncluded);
				aiDistance.Add(aiDistance.GetValue(i) + 1);
			}
		}
	}
	acSeen.Kill();
	aiDistance.Kill();
	aiQueue.Kill();
	return iFound;
}



//////////////////////////////////////////////////////////////////////////
//
// Which of a file's #includes (paiIncluded, the files they find, -1 for
// none) a thing declared in iDeclared comes from: the one of iDeclared
// itself, else the first exported header that reaches it (B4: a file
// that #includes one has what it brings), else the first that reaches
// it.  -1 if none does.
//
//////////////////////////////////////////////////////////////////////////
int CIncludeGraph::FindProvider(CArrayInt* paiIncluded, int iDeclared)
{
	size	j;
	int		iFirst;

	for (j = 0; j < paiIncluded->NumElements(); j++)
	{
		if (paiIncluded->GetValue(j) == iDeclared)
		{
			return (int)j;
		}
	}
	iFirst = -1;
	for (j = 0; j < paiIncluded->NumElements(); j++)
	{
		if ((paiIncluded->GetValue(j) != -1) && Reaches(paiIncluded->GetValue(j), iDeclared, -1, NULL))
		{
			if (IsExported(paiIncluded->GetValue(j)))
			{
				return (int)j;
			}
			iFirst = (iFirst == -1) ? (int)j : iFirst;
		}
	}
	return iFirst;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether iFile is, or reaches, a file a <> #include found: one of the
// compiler's own headers, whose #includes aren't followed, so anything
// not the solution's may come from it.
//
//////////////////////////////////////////////////////////////////////////
bool CIncludeGraph::ReachesOpaque(int iFile)
{
	CArrayInt	aiReached;
	size		k;
	bool		bOpaque;

	aiReached.Init();
	aiReached.Add(iFile);
	FindReached(iFile, -1, NULL, &aiReached);
	bOpaque = false;
	for (k = 0; (k < aiReached.NumElements()) && !bOpaque; k++)
	{
		bOpaque = IsOpaque(aiReached.GetValue(k));
	}
	aiReached.Kill();
	return bOpaque;
}


//////////////////////////////////////////////////////////////////////////
//
// A macro #defined in the file iInclude finds, or in what it reaches,
// that szText names (a macro isn't a need: the #defines are read from the
// texts).  False if none is.
//
//////////////////////////////////////////////////////////////////////////
bool CIncludeGraph::FindUsedMacro(int iInclude, const char* szText, CChars* pszDest)
{
	CArrayInt	aiFiles;
	CTextFile	cFile;
	CChars		szName;
	const char*	szFile;
	const char*	szNewLine;
	size		uiLength;
	size		uiLine;
	size		uiName;
	size		uiAfter;
	size		i;
	size		j;
	bool		bFound;

	aiFiles.Init();
	aiFiles.Add(iInclude);
	FindReached(iInclude, -1, NULL, &aiFiles);
	bFound = false;
	for (i = 0; (i < aiFiles.NumElements()) && !bFound; i++)
	{
		if (IsOpaque(aiFiles.GetValue(i)))
		{
			continue;
		}
		cFile.Init();
		if (mpcTexts->GetFileText(GetFileName(aiFiles.GetValue(i)), &cFile, &szFile, &uiLength))
		{
			for (uiLine = 0; (szFile[uiLine] != '\0') && !bFound; uiLine = szNewLine ? (size)(szNewLine - szFile) + 1 : strlen(szFile))
			{
				szNewLine = strchr(&szFile[uiLine], '\n');
				if ((FindSourceDirective(szFile, uiLine, &uiName, &uiAfter) != 6) || (strncmp(&szFile[uiName], "define", 6) != 0))
				{
					continue;
				}
				szName.Init();
				for (j = uiAfter; IsAsciiNameCharacter(szFile[j]); j++)
				{
					szName.Append(szFile[j]);
				}
				if (!szName.Empty() && ContainsWholeWord(szText, szName.Text()))
				{
					pszDest->Set(szName);
					bFound = true;
				}
				szName.Kill();
			}
		}
		cFile.Kill();
	}
	aiFiles.Kill();
	return bFound;
}

//////////////////////////////////////////////////////////////////////////
//
// The macros #defined in paiFiles (a file's reach) that szText uses, and
// those their bodies use in turn: each one's name in paszNames and its
// body in paszBodies.  A file that expands a macro needs what the body
// names (ScratchPad.h's SCRATCH_PAD_CHUNK_SIZE is (6 MB), and MB is
// Numbers.h's) until the macro's header #includes it.
//
//////////////////////////////////////////////////////////////////////////
void CIncludeGraph::FindUsedMacroBodies(CArrayInt* paiFiles, const char* szText, CArrayChars* paszNames, CArrayChars* paszBodies)
{
	CTextFile	cFile;
	CChars		szName;
	CChars		szBody;
	const char*	szFile;
	const char*	szNewLine;
	size		uiLength;
	size		uiLine;
	size		uiName;
	size		uiAfter;
	size		uiEnd;
	size		i;
	size		j;
	size		uiFound;
	bool		bUsed;

	do
	{
		uiFound = paszNames->NumElements();
		for (i = 0; i < paiFiles->NumElements(); i++)
		{
			if ((paiFiles->GetValue(i) == -1) || IsOpaque(paiFiles->GetValue(i)))
			{
				continue;
			}
			cFile.Init();
			if (mpcTexts->GetFileText(GetFileName(paiFiles->GetValue(i)), &cFile, &szFile, &uiLength))
			{
				for (uiLine = 0; szFile[uiLine] != '\0'; uiLine = szNewLine ? (size)(szNewLine - szFile) + 1 : strlen(szFile))
				{
					szNewLine = strchr(&szFile[uiLine], '\n');
					if ((FindSourceDirective(szFile, uiLine, &uiName, &uiAfter) != 6) || (strncmp(&szFile[uiName], "define", 6) != 0))
					{
						continue;
					}
					szName.Init();
					for (j = uiAfter; IsAsciiNameCharacter(szFile[j]); j++)
					{
						szName.Append(szFile[j]);
					}
					bUsed = !szName.Empty() && (paszNames->GetIndex(szName.Text()) == ARRAY_ELEMENT_NOT_FOUND) && ContainsWholeWord(szText, szName.Text());
					for (j = 0; (j < paszBodies->NumElements()) && !bUsed && !szName.Empty() && (paszNames->GetIndex(szName.Text()) == ARRAY_ELEMENT_NOT_FOUND); j++)
					{
						bUsed = ContainsWholeWord(paszBodies->GetText(j), szName.Text());
					}
					if (bUsed)
					{
						//Its body: the rest of the line, and the lines a backslash continues it on to.
						szBody.Init();
						for (uiEnd = uiAfter + szName.Length(); szFile[uiEnd] != '\0'; uiEnd++)
						{
							if ((szFile[uiEnd] == '\n') && ((uiEnd == 0) || (szFile[uiEnd - 1] != '\\')) && !((uiEnd >= 2) && (szFile[uiEnd - 1] == '\r') && (szFile[uiEnd - 2] == '\\')))
							{
								break;
							}
							szBody.Append(szFile[uiEnd]);
						}
						szNewLine = strchr(&szFile[uiEnd], '\n');
						paszNames->Add(szName.Text());
						paszBodies->Add(szBody.Text());
						szBody.Kill();
					}
					szName.Kill();
				}
			}
			cFile.Kill();
		}
	}
	while (paszNames->NumElements() > uiFound);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a macro #defined in what the #include iInclude finds (of iFile,
// whose #includes find paiNodes, -1 for none) is used in the body of a
// macro szText (iFile's text) uses, and no other of iFile's #includes
// brings it: ScratchPad.cpp expands SCRATCH_PAD_CHUNK_SIZE, ScratchPad.h's,
// whose body uses Numbers.h's MB, so its #include of Numbers.h is kept
// until ScratchPad.h has one.  The macro in
// pszMacro, the one whose body uses it in pszThrough.
//
//////////////////////////////////////////////////////////////////////////
bool CIncludeGraph::FindUsedThroughMacro(int iFile, CArrayInt* paiNodes, int iInclude, const char* szText, CChars* pszMacro, CChars* pszThrough)
{
	CArrayInt	aiReach;
	CArrayInt	aiReached;
	CArrayChars	aszNames;
	CArrayChars	aszBodies;
	CChars		szMacro;
	CChars		szOther;
	size		i;
	size		j;
	bool		bFound;

	aiReach.Init();
	aiReach.Add(iFile);
	aiReached.Init();
	for (i = 0; i < paiNodes->NumElements(); i++)
	{
		if (paiNodes->GetValue(i) != -1)
		{
			aiReached.ReInit();
			aiReached.Add(paiNodes->GetValue(i));
			FindReached(paiNodes->GetValue(i), -1, NULL, &aiReached);
			for (j = 0; j < aiReached.NumElements(); j++)
			{
				if (aiReach.Find(aiReached.GetValue(j)) == ARRAY_ELEMENT_NOT_FOUND)
				{
					aiReach.Add(aiReached.GetValue(j));
				}
			}
		}
	}
	aiReached.Kill();
	aszNames.Init();
	aszBodies.Init();
	FindUsedMacroBodies(&aiReach, szText, &aszNames, &aszBodies);
	bFound = false;
	for (i = 0; (i < aszBodies.NumElements()) && !bFound; i++)
	{
		szMacro.Init();
		if (FindUsedMacro(iInclude, aszBodies.GetText(i), &szMacro))
		{
			//Not if another of the file's #includes brings it (once the macro's header #includes it).
			bFound = true;
			for (j = 0; (j < paiNodes->NumElements()) && bFound; j++)
			{
				szOther.Init();
				bFound = (paiNodes->GetValue(j) == iInclude) || (paiNodes->GetValue(j) == -1) || !FindUsedMacro(paiNodes->GetValue(j), szMacro.Text(), &szOther);
				szOther.Kill();
			}
			if (bFound)
			{
				pszMacro->Set(szMacro);
				pszThrough->Set(aszNames.GetText(i));
			}
		}
		szMacro.Kill();
	}
	aszBodies.Kill();
	aszNames.Kill();
	aiReach.Kill();
	return bFound;
}


//////////////////////////////////////////////////////////////////////////
//
// The file's text from the disk, kept by pcFile.  False if it can't be
// read.
//
//////////////////////////////////////////////////////////////////////////
bool CDiskFileTexts::GetFileText(const char* szFileName, CTextFile* pcFile, const char** pszText, size* puiLength)
{
	if (!pcFile->Read(szFileName))
	{
		return false;
	}
	*pszText = pcFile->Text();
	*puiLength = (size)pcFile->Length();
	return true;
}
