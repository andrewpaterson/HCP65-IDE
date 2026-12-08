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
#include "CppCompilerLib/CPPSymbol.h"
#include "SourceText.h"
#include "WorkspaceIndex.h"
#include "WorkspaceIncludes.h"


//////////////////////////////////////////////////////////////////////////
//
// Where the next comment starts on a line from uiStart (before uiEnd),
// past any string or character literal (SkipSourceNonCode's: CleanupPlan3
// A16, a digit separator was taken for a character's quote, which hid a
// /* after it): MAX_SIZE if none.  pbBlock says if it is a /* comment,
// rather than a // one.
//
//////////////////////////////////////////////////////////////////////////
static size FindIncludeLineComment(const char* szText, size uiStart, size uiEnd, bool* pbBlock)
{
	size	i;
	size	uiSkipped;
	int		iSkipped;

	for (i = uiStart; i + 1 < uiEnd; i++)
	{
		uiSkipped = i;
		iSkipped = SkipSourceNonCode(szText, uiEnd, &uiSkipped);
		if (iSkipped == SOURCE_SKIPPED_COMMENT)
		{
			*pbBlock = (szText[i + 1] == '*');
			return i;
		}
		if (iSkipped == SOURCE_SKIPPED_LITERAL)
		{
			i = uiSkipped - 1;
		}
	}
	return MAX_SIZE;
}


//////////////////////////////////////////////////////////////////////////
//
// Each #include in a file's text, as written: the text isn't
// preprocessed, so an #include an #if leaves out is one too, but one in a
// comment isn't.  "# include" and indented ones are found.
//
//////////////////////////////////////////////////////////////////////////
void FindIncludeDirectives(const char* szText, size uiLength, CArrayIncludeDirectives* pasDest)
{
	size					uiLineStart;
	size					uiLineEnd;
	size					p;
	size					uiComment;
	const char*				szNewLine;
	const char*				szClose;
	char					cClose;
	bool					bInBlock;
	bool					bBlock;
	int32					iLine;
	SIncludeDirective*		psDirective;

	bInBlock = false;
	iLine = 0;
	for (uiLineStart = 0; uiLineStart < uiLength; uiLineStart = uiLineEnd + 1, iLine++)
	{
		szNewLine = (const char*)memchr(&szText[uiLineStart], '\n', uiLength - uiLineStart);
		uiLineEnd = szNewLine ? (size)(szNewLine - szText) : uiLength;
		p = uiLineStart;
		if (bInBlock)
		{
			szClose = strstr(&szText[p], "*/");
			if ((szClose == NULL) || ((size)(szClose - szText) >= uiLineEnd))
			{
				continue;
			}
			p = (size)(szClose - szText) + 2;
			bInBlock = false;
		}

		while ((p < uiLineEnd) && ((szText[p] == ' ') || (szText[p] == '\t')))
		{
			p++;
		}
		if ((p < uiLineEnd) && (szText[p] == '#'))
		{
			p++;
			while ((p < uiLineEnd) && ((szText[p] == ' ') || (szText[p] == '\t')))
			{
				p++;
			}
			if ((p + 7 < uiLineEnd) && (strncmp(&szText[p], "include", 7) == 0) && ((szText[p + 7] == ' ') || (szText[p + 7] == '\t') || (szText[p + 7] == '"') || (szText[p + 7] == '<')))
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
						p = psDirective->uiNameEnd + 1;
					}
				}
			}
		}

		//A /* comment left open at the end of the line hides the lines after it.
		for (;;)
		{
			uiComment = FindIncludeLineComment(szText, p, uiLineEnd, &bBlock);
			if ((uiComment == MAX_SIZE) || !bBlock)
			{
				break;
			}
			szClose = strstr(&szText[uiComment + 2], "*/");
			if ((szClose == NULL) || ((size)(szClose - szText) >= uiLineEnd))
			{
				bInBlock = true;
				break;
			}
			p = (size)(szClose - szText) + 2;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The file an #include names, as the compiler would find it: "" includes
// next to the file that includes them first, then each in project
// uiProject's include directories, then the compiler's.  False if it
// isn't found.
//
//////////////////////////////////////////////////////////////////////////
bool CWorkspaceIndex::FindIncludeFile(size uiProject, const char* szIncluder, const char* szName, bool bSystem, CChars* pszDest)
{
	CFileUtil			cFileUtil;
	CArrayChars			aszDirectories;
	CChars				szPath;
	size				i;
	bool				bFound;

	aszDirectories.Init();
	GetIncludeDirectories(uiProject, szIncluder, bSystem, &aszDirectories);

	bFound = false;
	for (i = 0; (i < aszDirectories.NumElements()) && !bFound; i++)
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
	size				i;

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
	for (i = 0; i < maszSystemDirectories.NumElements(); i++)
	{
		paszDest->Add(maszSystemDirectories.GetText(i));
	}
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
	CChars	szUnit;
	size	uiProject;

	uiProject = FindProjectOfFile(szIncluder);
	if (uiProject == WORKSPACE_NO_PROJECT)
	{
		szUnit.Init();
		if (!GetIncluder(szIncluder, &uiProject, &szUnit))
		{
			uiProject = WORKSPACE_NO_PROJECT;
		}
		szUnit.Kill();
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
// Each #include a file's text writes (as FindIncludesOf reads them: one
// an #if leaves out is one too), in the text's order, with the file it
// finds and whether it is inside an #if.  The #ifndef of an include
// guard (the text's first directive, with its #define next) isn't an #if
// here.  The number found.
//
//////////////////////////////////////////////////////////////////////////
size CWorkspaceIndex::FindIncludesIn(const char* szFileName, const char* szText, CArrayWorkspaceIncludes* pasDest)
{
	CArrayIncludeDirectives		asDirectives;
	SIncludeDirective*			psDirective;
	SWorkspaceInclude*			psInclude;
	CChars						szName;
	const char*					szNewLine;
	size						uiProject;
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
	uiProject = FindIncludeProject(szFileName);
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
			psInclude->szFileName.Init();
			szName.Init();
			szName.AppendSubString(szText, psDirective->uiNameStart, psDirective->uiNameEnd);
			szName.Replace('\\', '/');
			FindIncludeFile(uiProject, szFileName, szName.Text(), psDirective->bSystem, &psInclude->szFileName);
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
			for (uiLength = 0; IsSourceNameChar(szText[uiGuard + uiLength]) && (szText[uiGuard + uiLength] == szText[uiAfter + uiLength]); uiLength++)
			{
			}
			if (!IsSourceNameChar(szText[uiGuard + uiLength]) && !IsSourceNameChar(szText[uiAfter + uiLength]))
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
		if ((uiLength > 0) && (strlen(szTarget) > uiLength + 1) && (MemICmp(szDirectory.Text(), szTarget, uiLength) == 0) && ((szTarget[uiLength] == '/') || (szTarget[uiLength] == '\\')))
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
// doesn't define it does (bDeclaredByUser).  The number added.
//
//////////////////////////////////////////////////////////////////////////
size CWorkspaceIndex::FindNeeds(const char* szUser, CArrayChars* paszDeclared, CArrayWorkspaceNeeds* pasDest)
{
	size	uiAdded;

	mcIndexMutex.Lock();
	uiAdded = FindNeedsHeld(szUser, paszDeclared, pasDest);
	mcIndexMutex.Unlock();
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
	iUser = -1;
	for (i = 0; szUser && (i < mcIndex.NumFiles()); i++)
	{
		if (StringInsensitiveCompare(mcIndex.GetFileName(i), szUser) == 0)
		{
			iUser = (int)i;
			break;
		}
	}
	if (szUser && (iUser == -1))
	{
		return 0;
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
			else if ((psLocation->uiRole == CPPIR_Definition) ? !bClass : !(psLocation->uiFlags & CPPIF_INSTANCE))
			{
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
			if (!bWanted)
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
	return uiAdded;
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
	psFile->aiIncludes.Init();
	return (int)(masFiles.NumElements() - 1);
}


char* CIncludeGraph::GetFileName(int iFile) { return masFiles.Get((size)iFile)->szFileName.Text(); }
bool CIncludeGraph::IsOpaque(int iFile) { return masFiles.Get((size)iFile)->bOpaque; }
size CIncludeGraph::NumFiles(void) { return masFiles.NumElements(); }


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
// The files a file #includes, read from its text once.
//
//////////////////////////////////////////////////////////////////////////
void CIncludeGraph::Read(int iFile)
{
	CTextFile				cFile;
	CArrayWorkspaceIncludes	asIncludes;
	SWorkspaceInclude*		psInclude;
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
	if (masFiles.Get((size)iFile)->bOpaque)
	{
		return;
	}

	szFileName.Init(masFiles.Get((size)iFile)->szFileName);
	cFile.Init();
	if (mpcTexts->GetFileText(szFileName.Text(), &cFile, &szText, &uiLength))
	{
		asIncludes.Init();
		mpcIndex->FindIncludesIn(szFileName.Text(), szText, &asIncludes);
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
			masFiles.Get((size)iFile)->aiIncludes.AddIfUnique(iIncluded);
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
// Which of a file's #includes (paiIncluded, the files they find, -1 for
// none) a thing declared in iDeclared comes from: the one of iDeclared
// itself, else the first that reaches it.  -1 if none does.
//
//////////////////////////////////////////////////////////////////////////
int CIncludeGraph::FindProvider(CArrayInt* paiIncluded, int iDeclared)
{
	size	j;

	for (j = 0; j < paiIncluded->NumElements(); j++)
	{
		if (paiIncluded->GetValue(j) == iDeclared)
		{
			return (int)j;
		}
	}
	for (j = 0; j < paiIncluded->NumElements(); j++)
	{
		if ((paiIncluded->GetValue(j) != -1) && Reaches(paiIncluded->GetValue(j), iDeclared, -1, NULL))
		{
			return (int)j;
		}
	}
	return -1;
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
				for (j = uiAfter; IsSourceNameChar(szFile[j]); j++)
				{
					szName.Append(szFile[j]);
				}
				if (!szName.Empty() && HasSourceWord(szText, szName.Text()))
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
