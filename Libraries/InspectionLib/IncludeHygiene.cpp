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
#include "BaseLib/FileUtil.h"
#include "BaseLib/TextFile.h"
#include "CppCompilerLib/CPPIndex.h"
#include "CppCompilerLib/CPPSymbol.h"
#include "IndexLib/SourceText.h"
#include "IndexLib/WorkspaceIndex.h"
#include "Analysis.h"
#include "IncludeHygiene.h"


#define INCLUDE_HYGIENE_NAME	"IncludeHygiene"	//The check's, which a //noinspection comment gives.


//////////////////////////////////////////////////////////////////////////
//
// Where a line and column (from 0) are in a text; uiLength if past it.
//
//////////////////////////////////////////////////////////////////////////
static size FindIncludeHygieneOffset(const char* szText, size uiLength, int32 iLine, int32 iColumn)
{
	size	uiAt;
	int32	i;

	uiAt = 0;
	for (i = 0; (i < iLine) && (uiAt < uiLength); i++)
	{
		while ((uiAt < uiLength) && (szText[uiAt] != '\n'))
		{
			uiAt++;
		}
		uiAt++;
	}
	uiAt += (size)iColumn;
	return (uiAt < uiLength) ? uiAt : uiLength;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CIncludeHygiene::GetName(void)
{
	return INCLUDE_HYGIENE_NAME;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CIncludeHygiene::GetFinds(void)
{
	return "An #include that nothing the file names comes from, nor any macro of it, as Optimise #includes decides "
		"it (each thing the file names is credited to the #include that brings it first); not a <> one; one "
		"inside an #if; a source file's of its own header; one in a header that is only #includes, or in an "
		"exported header; nor one in the solution's test data ([Settings' Solution "
		"page](settings.md#solution)).  Also a function defined in a header without inline (or a word ending in "
		"it, as [`FORCE_INLINE`]), static or a template, nor in its class, that two or more source files "
		"#include: each defines it.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CIncludeHygiene::GetDo(void)
{
	return "Remove the #include: Optimise #includes (Ctrl+Alt+O) does, and gives the files that needed it through a "
		"header their own.  Make the function inline, or move its body to a source file.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EInspectionTier CIncludeHygiene::GetTier(void)
{
	return IT_Review;
}


//////////////////////////////////////////////////////////////////////////
//
// What every file needs of others (found once for all of them), then
// each analysed project file's #includes against its needs; then the
// headers' definitions.
//
//////////////////////////////////////////////////////////////////////////
void CIncludeHygiene::Inspect(CAnalysis* pcAnalysis)
{
	CArrayWorkspaceNeeds	asNeeds;
	SWorkspaceNeed*			psNeed;
	const char*				szFileName;
	size					i;
	int						iFirst;

	mpcAnalysis = pcAnalysis;
	mpcWorkspace = pcAnalysis->GetWorkspace();
	mpcGraph = pcAnalysis->GetIncludeGraph();
	if (!mpcGraph)
	{
		return;
	}

	//The needs, each file's chained from its first.
	asNeeds.Init();
	mpcWorkspace->FindNeedsHeld(NULL, NULL, &asNeeds);
	mcFirstNeed.Init();
	maiNextNeed.Init();
	mcWritten.Init();
	mpcWorkspace->FindWrittenNamesHeld(&mcWritten);
	for (i = 0; i < asNeeds.NumElements(); i++)
	{
		maiNextNeed.Add(0);
	}
	for (i = asNeeds.NumElements(); i > 0; i--)
	{
		psNeed = asNeeds.Get(i - 1);
		iFirst = mcFirstNeed.Get(psNeed->szUser.Text(), 0);
		maiNextNeed.SetValue(i - 1, iFirst);
		mcFirstNeed.Put(psNeed->szUser.Text(), (int)i);
	}

	for (i = 0; i < mpcWorkspace->NumProjectFiles(); i++)
	{
		if (pcAnalysis->IsCancelled())
		{
			break;
		}
		szFileName = mpcWorkspace->GetProjectFile(i);
		if (pcAnalysis->IsAnalysed(szFileName) && (FindSourceFileKind(szFileName) != SFK_Other) && !mpcWorkspace->IsTestData(szFileName))
		{
			InspectIncludes(szFileName, &asNeeds);
		}
	}
	mcWritten.Kill();
	maiNextNeed.Kill();
	mcFirstNeed.Kill();
	KillWorkspaceNeeds(&asNeeds);

	InspectDefinitions();
}


//////////////////////////////////////////////////////////////////////////
//
// The file's #includes that nothing it names comes from, as Optimise
// #includes decides it: each thing the file names is credited to the
// #include of its header, else to the first that reaches it (a thing of no
// project's to each #include that reaches a <> one).  Not a <> one, one
// inside an #if, code included as text (inside braces, or an .inl), one that
// finds nothing, a source's of its own header, one whose macro the file uses
// (or a macro the file uses uses in its body), nor one bringing a name the
// file writes (the word net).  One a comment keeps (IsKept) is found, and
// counted as suppressed.
//
//////////////////////////////////////////////////////////////////////////
void CIncludeHygiene::InspectIncludes(const char* szFileName, CArrayWorkspaceNeeds* pasNeeds)
{
	CTextFile				cFile;
	CArrayWorkspaceIncludes	asIncludes;
	CArrayWorkspaceNeeds	asWritten;
	SWorkspaceInclude*		psInclude;
	SWorkspaceNeed*			psNeed;
	SInspectionFinding*		psFinding;
	CArrayInt				aiNodes;
	CArrayInt				aiCredits;
	CChars					szMacro;
	CChars					szThrough;
	CChars					szMessage;
	CChars					szName;
	const char*				szText;
	size					uiLength;
	size					j;
	int						iNeed;
	int						iDeclared;
	int						iProvider;
	bool					bHeader;

	cFile.Init();
	if (!mpcAnalysis->GetFileTexts()->GetFileText(szFileName, &cFile, &szText, &uiLength))
	{
		cFile.Kill();
		return;
	}
	bHeader = FindSourceFileKind(szFileName) == SFK_Header;
	if (bHeader && (IsUmbrellaHeader(szText, uiLength) || mpcWorkspace->IsExported(szFileName)))
	{
		cFile.Kill();
		return;
	}
	asIncludes.Init();
	mpcWorkspace->FindIncludesInHeld(szFileName, szText, &asIncludes);
	aiNodes.Init();
	aiCredits.Init();
	for (j = 0; j < asIncludes.NumElements(); j++)
	{
		psInclude = asIncludes.Get(j);
		aiNodes.Add(psInclude->szFileName.Empty() ? -1 : mpcGraph->Get(psInclude->szFileName.Text()));
		aiCredits.Add(0);
	}

	for (iNeed = mcFirstNeed.Get(szFileName, 0); iNeed != 0; iNeed = maiNextNeed.GetValue((size)iNeed - 1))
	{
		psNeed = pasNeeds->Get((size)iNeed - 1);
		iDeclared = mpcGraph->Get(psNeed->szDeclared.Text());
		iProvider = mpcGraph->FindProvider(&aiNodes, iDeclared);
		if (iProvider != -1)
		{
			aiCredits.SetValue((size)iProvider, aiCredits.GetValue((size)iProvider) + 1);
		}
		else if (mpcWorkspace->FindProjectOfFile(psNeed->szDeclared.Text()) == WORKSPACE_NO_PROJECT)
		{
			for (j = 0; j < aiNodes.NumElements(); j++)
			{
				if ((aiNodes.GetValue(j) != -1) && mpcGraph->ReachesOpaque(aiNodes.GetValue(j)))
				{
					aiCredits.SetValue(j, aiCredits.GetValue(j) + 1);
				}
			}
		}
	}

	//The word net: a name the file writes of something an #include brings keeps it, used or not as the index has it.
	asWritten.Init();
	mcWritten.Find(szFileName, szText, &asWritten);
	for (j = 0; j < asWritten.NumElements(); j++)
	{
		iProvider = mpcGraph->FindProvider(&aiNodes, mpcGraph->Get(asWritten.Get(j)->szDeclared.Text()));
		if (iProvider != -1)
		{
			aiCredits.SetValue((size)iProvider, aiCredits.GetValue((size)iProvider) + 1);
		}
	}
	KillWorkspaceNeeds(&asWritten);

	for (j = 0; j < asIncludes.NumElements(); j++)
	{
		psInclude = asIncludes.Get(j);
		if (psInclude->bSystem || psInclude->bConditional || psInclude->bText || psInclude->szFileName.Empty() || (aiCredits.GetValue(j) != 0) ||
			(!bHeader && IsSourceOwnHeader(szFileName, psInclude->szFileName.Text())))
		{
			continue;
		}
		szMacro.Init();
		szThrough.Init();
		if (!mpcGraph->FindUsedMacro(aiNodes.GetValue(j), szText, &szMacro) &&
			!mpcGraph->FindUsedThroughMacro(mpcGraph->Get(szFileName), &aiNodes, aiNodes.GetValue(j), szText, &szMacro, &szThrough))
		{
			szName.Init();
			szName.AppendSubString(szText, psInclude->uiNameStart, psInclude->uiNameEnd);
			if (mpcWorkspace->IsNeededInclude(szFileName, szName.Text()))
			{
				//Optimise #includes tried the file without it, and it didn't compile.
				szName.Kill();
				szThrough.Kill();
				szMacro.Kill();
				continue;
			}
			szMessage.Init();
			szMessage.Append("Nothing this file names comes from \"")->Append(szName)->Append("\", nor any macro of it: remove the #include (Optimise #includes, Ctrl+Alt+O, does");
			if (bHeader)
			{
				szMessage.Append(", and gives the files that needed it through this one their own");
			}
			szMessage.Append(").");
			psFinding = mpcAnalysis->AddFinding(this, szFileName, psInclude->iLine, (int32)(psInclude->uiNameStart - psInclude->uiLineStart), szMessage.Text(), IF_OptimiseIncludes);
			if (psFinding)
			{
				psFinding->bSuppressed = IsKept(szText, psInclude->uiLineStart);
			}
			szMessage.Kill();
			szName.Kill();
		}
		szThrough.Kill();
		szMacro.Kill();
	}
	aiCredits.Kill();
	aiNodes.Kill();
	KillWorkspaceIncludes(&asIncludes);
	cFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a "//noinspection IncludeHygiene" comment keeps the #include
// whose line starts at uiLineStart: one on the comment lines directly
// above it.  The index keeps a comment with the declaration or statement
// after it, which an #include isn't, so it is read from the text, for
// this check and for Optimise #includes.  *puiComment, if given, is where
// the comment's line starts.
//
//////////////////////////////////////////////////////////////////////////
bool CIncludeHygiene::IsKept(const char* szText, size uiLineStart, size* puiComment)
{
	CChars	szNames;
	size	uiFirst;
	size	uiStart;
	size	uiComment;
	bool	bKept;

	bKept = false;
	uiStart = uiLineStart;
	uiFirst = FindSourceCommentStart(szText, uiLineStart);
	while (!bKept && (uiStart > uiFirst))
	{
		uiStart = FindSourceLineStart(szText, uiStart - 1);
		uiComment = SkipSourceBlanks(szText, uiStart);
		szNames.Init();
		bKept = CCPPIndex::ReadSuppressedNames(&szText[uiComment], (int32)strcspn(&szText[uiComment], "\n"), &szNames) && CAnalysis::NamesInclude(szNames.Text(), INCLUDE_HYGIENE_NAME);
		szNames.Kill();
	}
	if (bKept && puiComment)
	{
		*puiComment = uiStart;
	}
	return bKept;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the header is only #includes and its guard (one #define at most,
// and #if, #endif, #pragma): one that gathers others for its #includers,
// which names nothing itself.
//
//////////////////////////////////////////////////////////////////////////
bool CIncludeHygiene::IsUmbrellaHeader(const char* szText, size uiLength)
{
	size	i;
	bool	bInclude;
	int		iDefines;

	bInclude = false;
	iDefines = 0;
	i = 0;
	while (i < uiLength)
	{
		if (SkipSourceNonCode(szText, uiLength, &i) != SOURCE_SKIPPED_NOTHING)
		{
			continue;
		}
		if ((szText[i] == ' ') || (szText[i] == '\t') || (szText[i] == '\r') || (szText[i] == '\n'))
		{
			i++;
		}
		else if (szText[i] == '#')
		{
			i = SkipSourceBlanks(szText, i + 1);
			if ((i + 7 <= uiLength) && (strncmp(&szText[i], "include", 7) == 0))
			{
				bInclude = true;
			}
			else if ((i + 6 <= uiLength) && (strncmp(&szText[i], "define", 6) == 0))
			{
				iDefines++;
			}
			while ((i < uiLength) && ((szText[i] != '\n') || (szText[i - 1] == '\\')))
			{
				i++;
			}
		}
		else
		{
			return false;
		}
	}
	return bInclude && (iDefines <= 1);
}


//////////////////////////////////////////////////////////////////////////
//
// Each function defined in an analysed header outside a class's body,
// not a template's nor an instance's, written without inline, static,
// constexpr or template before it, that two or more units reach: each
// defines it again.
//
//////////////////////////////////////////////////////////////////////////
void CIncludeHygiene::InspectDefinitions(void)
{
	CCPPIndex*			pcIndex;
	CCPPIndexSymbol*	pcSymbol;
	SCPPIndexLocation*	psDefinition;
	CTextFile			cFile;
	CChars				szMessage;
	const char*			szFileName;
	const char*			szText;
	size				uiLength;
	size				uiAt;
	size				i;
	int					iUnits;
	CArrayInt			aiUnits;

	pcIndex = mpcAnalysis->GetIndex();
	aiUnits.Init();
	for (i = 0; i < pcIndex->NumSymbols(); i++)
	{
		pcSymbol = pcIndex->GetSymbol(i);
		if ((pcSymbol->meKind != CPPSK_Function) || (strchr(pcSymbol->mszKey.Text(), '<') != NULL))
		{
			continue;
		}
		psDefinition = pcSymbol->GetDefinition();
		if (!psDefinition || ((psDefinition->iContainer != -1) && (psDefinition->iContainer != (int32)i)) || (psDefinition->uiFlags & (CPPIF_MACRO | CPPIF_INTERNAL)))
		{
			continue;
		}
		szFileName = pcIndex->GetFileName(psDefinition->uiFile);
		if (!mpcAnalysis->IsAnalysed(szFileName) || (FindSourceFileKind(szFileName) != SFK_Header))
		{
			continue;
		}
		cFile.Init();
		if (mpcAnalysis->GetFileTexts()->GetFileText(szFileName, &cFile, &szText, &uiLength))
		{
			uiAt = FindIncludeHygieneOffset(szText, uiLength, psDefinition->iLine, psDefinition->iColumn);
			iUnits = 0;
			if ((uiAt < uiLength) && !IsDeclaredInline(szText, uiAt) && !IsDefinedInClass(pcSymbol->mszKey.Text(), szText, uiAt))
			{
				iUnits = CountUnits(&aiUnits, szFileName);
			}
			if (iUnits >= 2)
			{
				szMessage.Init();
				szMessage.Append(pcSymbol->mszKey)->Append(" is defined in a header without inline, and ")->Append(iUnits)->Append(" units #include it: each defines it, so two linked into one program don't link.  Make it inline, or move its body to a source file.");
				mpcAnalysis->AddFinding(this, szFileName, psDefinition->iLine, psDefinition->iColumn, szMessage.Text());
				szMessage.Kill();
			}
		}
		cFile.Kill();
	}
	aiUnits.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// How many of the projects' units reach szHeader through #includes: each
// file's count is worked out into paiUnits the first time one is asked.
//
//////////////////////////////////////////////////////////////////////////
int CIncludeHygiene::CountUnits(CArrayInt* paiUnits, const char* szHeader)
{
	CArrayInt	aiReached;
	const char*	szFileName;
	size		i;
	size		j;
	int			iFile;
	int			iReached;

	if (paiUnits->IsEmpty())
	{
		for (i = 0; i < mpcGraph->NumFiles(); i++)
		{
			paiUnits->Add(0);
		}
		for (i = 0; i < mpcWorkspace->NumProjectFiles(); i++)
		{
			szFileName = mpcWorkspace->GetProjectFile(i);
			iFile = IsSourceUnitFile(szFileName) ? mpcGraph->Get(szFileName) : -1;
			if (iFile < 0)
			{
				continue;
			}
			aiReached.Init();
			mpcGraph->FindReached(iFile, -1, NULL, &aiReached);
			for (j = 0; j < aiReached.NumElements(); j++)
			{
				iReached = aiReached.GetValue(j);
				if ((iReached >= 0) && ((size)iReached < paiUnits->NumElements()))
				{
					paiUnits->SetValue((size)iReached, paiUnits->GetValue((size)iReached) + 1);
				}
			}
			aiReached.Kill();
		}
	}
	iFile = mpcGraph->Get(szHeader);
	return ((iFile >= 0) && ((size)iFile < paiUnits->NumElements())) ? paiUnits->GetValue((size)iFile) : 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the member function with szKey, its definition's name at uiAt,
// is defined in its class (so inline): its name not qualified there.
//
//////////////////////////////////////////////////////////////////////////
bool CIncludeHygiene::IsDefinedInClass(const char* szKey, const char* szText, size uiAt)
{
	CCPPIndexSymbol*	pcOwner;
	CChars				szOwner;
	const char*			szParameters;
	size				uiOwner;
	size				i;

	szParameters = strchr(szKey, '(');
	uiOwner = 0;
	for (i = 0; (szKey[i] != '\0') && (&szKey[i] != szParameters); i++)
	{
		if ((szKey[i] == ':') && (szKey[i + 1] == ':'))
		{
			uiOwner = i;
		}
	}
	if (uiOwner == 0)
	{
		return false;
	}
	szOwner.Init();
	szOwner.AppendSubString(szKey, 0, uiOwner);
	pcOwner = mpcAnalysis->GetIndex()->FindSymbol(szOwner.Text());
	szOwner.Kill();
	if (!pcOwner || !IsCPPClassKind(pcOwner->meKind))
	{
		return false;
	}
	while ((uiAt > 0) && ((szText[uiAt - 1] == ' ') || (szText[uiAt - 1] == '\t')))
	{
		uiAt--;
	}
	return !((uiAt >= 2) && (szText[uiAt - 1] == ':') && (szText[uiAt - 2] == ':'));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the declaration the name at uiAt is in (back to the ;, { or }
// before it, or the line of a directive) says inline (or a word ending in
// it, as __inline and FORCE_INLINE), static, constexpr or template.
//
//////////////////////////////////////////////////////////////////////////
bool CIncludeHygiene::IsDeclaredInline(const char* szText, size uiAt)
{
	size		uiStart;
	size		uiEnd;
	size		i;
	CChars		szWord;
	bool		bInline;

	for (uiStart = uiAt; uiStart > 0; uiStart--)
	{
		if ((szText[uiStart - 1] == ';') || (szText[uiStart - 1] == '{') || (szText[uiStart - 1] == '}') || (szText[uiStart - 1] == '#'))
		{
			break;
		}
	}
	bInline = false;
	for (i = uiStart; (i < uiAt) && !bInline; i = uiEnd)
	{
		uiEnd = i + 1;
		if (!IsAsciiNameCharacter(szText[i]) || ((i > 0) && IsAsciiNameCharacter(szText[i - 1])))
		{
			continue;
		}
		for (uiEnd = i; IsAsciiNameCharacter(szText[uiEnd]); uiEnd++)
		{
		}
		szWord.Init();
		szWord.AppendSubString(szText, i, uiEnd);
		bInline = szWord.EndsWithIgnoreCase("inline") || szWord.Equals("static") || szWord.Equals("constexpr") || szWord.Equals("template");
		szWord.Kill();
	}
	return bInline;
}
