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
#include "BaseLib/ArrayRecords.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/StringHelper.h"
#include "BaseLib/PointerFunctions.h"
#include "StandardLib/Orderer.h"
#include "StandardLib/String.h"
#include "StandardLib/Array.h"
#include "InspectionLib/IncludeHygiene.h"
#include "BaseLib/XMLWriter.h"
#include "BaseLib/MarkupTag.h"
#include "IDEContent.h"
#include "IDERefactorUnit.h"
#include "IDERename.h"
#include "IDESafeDelete.h"
#include "IDESettings.h"
#include "IDEIncludes.h"
#include "IDEContextActions.h"


//Optimise #includes' settings (ReadSettings): <OptimiseIncludes UnitsChecked="20"/>.
#define IDE_INCLUDES_SETTINGS_TAG		"OptimiseIncludes"
#define IDE_INCLUDES_UNITS_ATTRIBUTE	"UnitsChecked"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SIDEIncludeUse::Init(void)
{
	iWhat = IDE_INCLUDE_KEPT;
	szWritten.Init();
	szWhy.Init();
	aszClasses.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SIDEIncludeUse::Kill(void)
{
	aszClasses.Kill();
	szWhy.Kill();
	szWritten.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SIDEIncludeHeader::Init(const char* szHeaderFile, const char* szReason)
{
	szHeader.Init(szHeaderFile);
	szWhy.Init(szReason);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SIDEIncludeHeader::Kill(void)
{
	szWhy.Kill();
	szHeader.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SIDEIncludeDependant::Init(const char* szDependant, const char* szHeaderFile)
{
	szFile.Init(szDependant);
	szHeader.Init(szHeaderFile);
	uiOrder = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SIDEIncludeDependant::Kill(void)
{
	szHeader.Kill();
	szFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SIDEIncludeUnit::Init(const char* szUnit)
{
	szFile.Init(szUnit);
	szErrors.Init();
	bFound = false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SIDEIncludeUnit::Kill(void)
{
	szErrors.Kill();
	szFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A header added to pasDest, with why.
//
//////////////////////////////////////////////////////////////////////////
static void AddIDEIncludeHeader(CArrayIDEIncludeHeaders* pasDest, const char* szHeader, const char* szWhy)
{
	pasDest->Add()->Init(szHeader, szWhy);
}


//////////////////////////////////////////////////////////////////////////
//
// pasSource's headers but those paiTaken marks (none if it is NULL),
// copied to pasDest, which is emptied first.
//
//////////////////////////////////////////////////////////////////////////
static void CopyIDEIncludeHeaders(CArrayIDEIncludeHeaders* pasDest, CArrayIDEIncludeHeaders* pasSource, CArrayInt* paiTaken)
{
	size				i;
	SIDEIncludeHeader*	psHeader;

	ClearRecords(pasDest);
	for (i = 0; i < pasSource->NumElements(); i++)
	{
		if (!paiTaken || !paiTaken->GetValue(i))
		{
			psHeader = pasSource->Get(i);
			AddIDEIncludeHeader(pasDest, psHeader->szHeader.Text(), psHeader->szWhy.Text());
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The unit szFile of pasUnits, or NULL.
//
//////////////////////////////////////////////////////////////////////////
static SIDEIncludeUnit* FindIDEIncludeUnit(CArrayIDEIncludeUnits* pasUnits, const char* szFile)
{
	size	i;

	for (i = 0; i < pasUnits->NumElements(); i++)
	{
		if (StringCompare(pasUnits->Get(i)->szFile.Text(), szFile) == 0)
		{
			return pasUnits->Get(i);
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SIDEIncludePlan::Init(void)
{
	szFileName.Init();
	asIncludes.Init();
	asUses.Init();
	asAdded.Init();
	asNotAdded.Init();
	aszDeclared.Init();
	asDependants.Init();
	asUnits.Init();
	szBroken.Init();
	uiUnitsWalked = 0;
	uiUnitsReaching = 0;
	aszErrors.Init();
	bOrder = true;
	bReordered = false;
	bTestData = false;
	bExported = false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SIDEIncludePlan::Kill(void)
{
	size	i;

	aszErrors.Kill();
	szBroken.Kill();
	ClearRecords(&asUnits);
	asUnits.Kill();
	ClearRecords(&asDependants);
	asDependants.Kill();
	aszDeclared.Kill();
	ClearRecords(&asNotAdded);
	asNotAdded.Kill();
	ClearRecords(&asAdded);
	asAdded.Kill();
	for (i = 0; i < asUses.NumElements(); i++)
	{
		asUses.Get(i)->Kill();
	}
	asUses.Kill();
	KillWorkspaceIncludes(&asIncludes);
	szFileName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEIncludes::Init(CIDEContent* pcContent)
{
	PreInit();
	mpcContent = pcContent;
	muiUnitsChecked = IDE_INCLUDES_UNITS_CHECKED;
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEIncludes::Class(void)
{
	CIDEFeature::Class();
	U_UInt32(muiUnitsChecked);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEIncludes::Free(void)
{
}


//////////////////////////////////////////////////////////////////////////
//
// Ctrl+Alt+O is IntelliJ's Optimize Imports, which its Project view has
// for a folder or module too.
//
//////////////////////////////////////////////////////////////////////////
void CIDEIncludes::AddCommands(Ptr<CCommandSet> pCommands)
{
	pCommands->AddPosted("Refactor.OptimiseIncludes", "Optimise #includes", "Control+Alt+O", Ptr<CImageCel>(), this, &CIDEIncludes::OptimiseQueued)->SetEnabledCheck(this, &CIDEIncludes::CanOptimise);
	pCommands->AddPosted("Explorer.OptimiseIncludes", "Optimise #includes", "", Ptr<CImageCel>(), this, &CIDEIncludes::ExplorerOptimiseQueued)->SetEnabledCheck(this, &CIDEIncludes::CanOptimiseExplorerSelection);
}


void CIDEIncludes::ExplorerOptimiseQueued(void) { OptimiseExplorerSelection(); }
bool CIDEIncludes::CanOptimiseExplorerSelection(void) { return mpcContent->GetSolutions()->GetExplorer()->IsCodeSelected(); }


//////////////////////////////////////////////////////////////////////////
//
// The C and C++ files under a node of Solution Explorer's tree: the
// node's own, or those of everything in it.
//
//////////////////////////////////////////////////////////////////////////
void CIDEIncludes::FindExplorerFiles(int32 iNode, CArrayChars* paszFiles)
{
	Ptr<CTreeContainer>	pTree;
	CChars				szFile;
	int32				iChild;

	pTree = mpcContent->GetSolutions()->GetExplorer()->GetTree();
	szFile.Init();
	if (mpcContent->GetSolutions()->GetExplorer()->GetNodeFilePath(iNode, &szFile) && (FindSourceFileKind(szFile.Text()) != SFK_Other) && (paszFiles->GetIndex(szFile.Text()) == ARRAY_ELEMENT_NOT_FOUND))
	{
		paszFiles->Add(szFile.Text());
	}
	szFile.Kill();
	for (iChild = pTree->GetFirstChild(iNode); iChild != TREE_NO_NODE; iChild = pTree->GetNextSibling(iChild))
	{
		FindExplorerFiles(iChild, paszFiles);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Solution Explorer's Optimise #includes: the
// selected file, or every C and C++ file of the selected folder, project
// or solution, each in turn as Control+Alt+O does it, as one undo each,
// with what other files are given shown first.  The headers go first, so
// that a source file is judged with what they no longer bring.  A file
// that changes is opened, not shown, and left changed; one that doesn't
// is closed again, if it wasn't open.  How many files changed; the
// status line says.
//
//////////////////////////////////////////////////////////////////////////
size CIDEIncludes::OptimiseExplorerSelection(void)
{
	SIDEIncludePlan		sPlan;
	CArrayChars			aszFiles;
	CArrayChars			aszOrdered;
	CArrayChars			aszWereOpen;
	CChars				szStatus;
	Ptr<CIDEEditorTab>	pTab;
	size				uiChanged;
	size				uiTestData;
	size				uiExported;
	size				uiUnread;
	size				i;
	int					iPass;

	aszFiles.Init();
	if (CanOptimiseExplorerSelection())
	{
		FindExplorerFiles(mpcContent->GetSolutions()->GetExplorer()->GetTree()->GetSelectedNode(), &aszFiles);
	}
	if (aszFiles.NumElements() == 0)
	{
		aszFiles.Kill();
		mpcContent->ShowStatus("Optimise #includes is for C and C++: select a source file or a header, or a folder or project that has some.");
		return 0;
	}
	aszOrdered.Init();
	for (iPass = 0; iPass < 2; iPass++)
	{
		for (i = 0; i < aszFiles.NumElements(); i++)
		{
			if ((FindSourceFileKind(aszFiles.GetText(i)) == SFK_Header) == (iPass == 0))
			{
				aszOrdered.Add(aszFiles.GetText(i));
			}
		}
	}
	aszFiles.Kill();
	aszWereOpen.Init();
	for (i = 0; i < aszOrdered.NumElements(); i++)
	{
		if (mpcContent->GetDocuments()->FindTab(aszOrdered.GetText(i)).IsNotNull())
		{
			aszWereOpen.Add(aszOrdered.GetText(i));
		}
	}

	uiChanged = 0;
	uiTestData = 0;
	uiExported = 0;
	uiUnread = 0;
	for (i = 0; i < aszOrdered.NumElements(); i++)
	{
		sPlan.Init();
		if (FindFilePlan(aszOrdered.GetText(i), &sPlan))
		{
			uiTestData += sPlan.bTestData ? 1 : 0;
			uiExported += sPlan.bExported ? 1 : 0;
			if (Optimise(&sPlan))
			{
				uiChanged++;
			}
		}
		else
		{
			uiUnread++;
		}
		sPlan.Kill();
		pTab = mpcContent->GetDocuments()->FindTab(aszOrdered.GetText(i));
		if (pTab.IsNotNull() && !pTab->IsModified() && (aszWereOpen.GetIndex(aszOrdered.GetText(i)) == ARRAY_ELEMENT_NOT_FOUND))
		{
			mpcContent->GetDocuments()->CloseFile(aszOrdered.GetText(i));
		}
	}
	pTab = NULL;
	aszWereOpen.Kill();

	szStatus.Init();
	if (aszOrdered.NumElements() == 1)
	{
		szStatus.Append("Optimise #includes: ")->Append(FindPathFileName(aszOrdered.GetText(0)))->Append((uiUnread > 0) ? " can't be read as a project compiles it, so it is left as it is." : ((uiChanged > 0) ? " changed." : " is as it should be."));
	}
	else
	{
		szStatus.Append("Optimise #includes: ")->Append((uint64)uiChanged)->Append(" of ")->Append((uint64)aszOrdered.NumElements())->Append(" files changed");
		if (uiTestData > 0)
		{
			AppendIDECount(szStatus.Append("; "), uiTestData, " left as it is, its solution's test data", " left as they are, their solutions' test data");
		}
		if (uiExported > 0)
		{
			AppendIDECount(szStatus.Append("; "), uiExported, " exported header left as it is", " exported headers left as they are");
		}
		if (uiUnread > 0)
		{
			AppendIDECount(szStatus.Append("; "), uiUnread, " left as it is, as it can't be read as a project compiles it", " left as they are, as they can't be read as a project compiles them");
		}
		szStatus.Append('.');
	}
	if (uiChanged > 0)
	{
		szStatus.Append("  Save All keeps them.");
	}
	mpcContent->ShowStatus(szStatus.Text());
	szStatus.Kill();
	aszOrdered.Kill();
	return uiChanged;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEIncludes::AddEditorItems(Ptr<CMenuContainer> pRefactor)
{
	pRefactor->AddItem(mpcContent->GetCommands()->Find("Refactor.OptimiseIncludes"));
}


//////////////////////////////////////////////////////////////////////////
//
// Show Context Actions: Optimise #includes is offered on an #include.
//
//////////////////////////////////////////////////////////////////////////
void CIDEIncludes::AddContextActions(SIDECaretContext* psContext)
{
	if (psContext->bInclude)
	{
		psContext->Offer("Refactor.OptimiseIncludes");
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The editor has a C or C++ file.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEIncludes::CanOptimise(void)
{
	ESourceFileKind	eType;

	if (!HasActiveTab())
	{
		return false;
	}
	eType = FindSourceFileKind(mpcContent->GetDocuments()->GetActiveTab()->GetFileName());
	return eType != SFK_Other;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEIncludes::OptimiseQueued(void)
{
	SIDEIncludePlan	sPlan;

	sPlan.Init();
	if (FindPlanOrSay(&sPlan))
	{
		Optimise(&sPlan);
	}
	sPlan.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a line of a text starts with a word (after any white space, and
// after its # if it starts with one), followed by something that isn't
// part of a name.
//
//////////////////////////////////////////////////////////////////////////
static bool IsIDELineOf(const char* szText, size uiLine, const char* szWord, size* puiAfter)
{
	size	uiLength;

	uiLine = SkipSourceBlanks(szText, uiLine);
	if ((szWord[0] == '#') && (szText[uiLine] == '#'))
	{
		szWord++;
		uiLine = SkipSourceBlanks(szText, uiLine + 1);
	}
	uiLength = strlen(szWord);
	if ((strncmp(&szText[uiLine], szWord, uiLength) != 0) || IsAsciiNameCharacter(szText[uiLine + uiLength]))
	{
		return false;
	}
	for (uiLine += uiLength; (szText[uiLine] == ' ') || (szText[uiLine] == '\t'); uiLine++)
	{
	}
	*puiAfter = uiLine;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Where a file that has no #include gets its first: after its include
// guard's #define, or its #pragma once, or else after the comment it
// opens with.
//
//////////////////////////////////////////////////////////////////////////
static size FindIDEIncludeTop(const char* szText)
{
	SSourceIncludeGuard	sGuard;
	const char*			szEnd;
	size				uiAt;
	size				uiAfter;

	uiAt = 0;
	for (;;)
	{
		uiAt = SkipIDEWhiteSpace(szText, uiAt);
		if ((szText[uiAt] == '/') && (szText[uiAt + 1] == '*'))
		{
			szEnd = strstr(&szText[uiAt + 2], "*/");
			if (!szEnd)
			{
				return 0;
			}
			uiAt = FindIDENextLine(szText, (size)(szEnd - szText));
		}
		else if ((szText[uiAt] == '/') && (szText[uiAt + 1] == '/'))
		{
			uiAt = FindIDENextLine(szText, uiAt);
		}
		else
		{
			break;
		}
	}
	if (FindSourceIncludeGuard(szText, uiAt, &sGuard))
	{
		return sGuard.uiAfter;
	}
	if (IsIDELineOf(szText, uiAt, "#pragma", &uiAfter))
	{
		return FindIDENextLine(szText, uiAt);
	}
	return uiAt;
}


//////////////////////////////////////////////////////////////////////////
//
// Where a file gets another #include: after the last it has outside any
// #if that isn't code included as text, or where its first goes.
//
//////////////////////////////////////////////////////////////////////////
static size FindIDEIncludePlace(CArrayWorkspaceIncludes* pasIncludes, const char* szText)
{
	size	i;

	for (i = pasIncludes->NumElements(); i > 0; i--)
	{
		if (!pasIncludes->Get(i - 1)->bConditional && !pasIncludes->Get(i - 1)->bText)
		{
			return pasIncludes->Get(i - 1)->uiLineEnd;
		}
	}
	return FindIDEIncludeTop(szText);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether every place the file names the class szKey names it as a
// pointer's or a reference's type in a declaration ("CGauge* pcGauge",
// "const CGauge& cGauge"): all it needs of the class is its forward
// declaration.  A member of the class named is another symbol, which the
// caller sees.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEIncludes::IsOnlyPointedTo(CIDERefactorUnit* pcUnit, const char* szFileName, const char* szKey)
{
	CArrayIDELocations	asLocations;
	SIDELocation*		psLocation;
	size				i;
	int32				iToken;
	uint8				uiKind;
	bool				bOnly;

	if (!pcUnit->IsParsed())
	{
		return false;
	}
	asLocations.Init();
	mpcContent->GetCodeModel()->GetSymbolLocations(szKey, &asLocations, &uiKind);
	bOnly = true;
	for (i = 0; (i < asLocations.NumElements()) && bOnly; i++)
	{
		psLocation = asLocations.Get(i);
		if ((psLocation->uiRole != CPPIR_Reference) || (StringInsensitiveCompare(psLocation->szFileName.Text(), szFileName) != 0))
		{
			continue;
		}
		bOnly = !(psLocation->uiFlags & CPPIF_MACRO) && ((psLocation->uiUsage == CPPUT_Field) || (psLocation->uiUsage == CPPUT_Local) || (psLocation->uiUsage == CPPUT_Global) ||
				(psLocation->uiUsage == CPPUT_Parameter) || (psLocation->uiUsage == CPPUT_Function) || (psLocation->uiUsage == CPPUT_Alias));
		iToken = bOnly ? pcUnit->FindTokenAt(psLocation->iLine, psLocation->iColumn) : -1;
		if (iToken == -1)
		{
			bOnly = false;
			break;
		}
		for (iToken++; pcUnit->IsToken(iToken, "const") || pcUnit->IsToken(iToken, "volatile"); iToken++)
		{
		}
		bOnly = pcUnit->IsToken(iToken, "*") || pcUnit->IsToken(iToken, "&") || pcUnit->IsToken(iToken, "&&");
	}
	KillIDELocations(&asLocations);
	return bOnly;
}


//////////////////////////////////////////////////////////////////////////
//
// A class's forward declaration, "class CGauge;" or "struct SMark;" as
// its definition in szDeclared says.  False if it can't have one: it is
// in a class or a namespace, or is defined some other way (a typedef of
// an unnamed struct).
//
//////////////////////////////////////////////////////////////////////////
bool CIDEIncludes::AppendForwardDeclaration(const char* szKey, const char* szDeclared, CChars* pszDest)
{
	CArrayIDELocations	asLocations;
	SIDELocation*		psLocation;
	CTextFile			cFile;
	const char*			szWord;
	const char*			szText;
	size				uiLength;
	size				uiAt;
	size				i;
	uint8				uiKind;

	if (strchr(szKey, ':') || strchr(szKey, '<') || strchr(szKey, '('))
	{
		return false;
	}
	szWord = NULL;
	asLocations.Init();
	mpcContent->GetCodeModel()->GetSymbolLocations(szKey, &asLocations, &uiKind);
	for (i = 0; (i < asLocations.NumElements()) && !szWord; i++)
	{
		psLocation = asLocations.Get(i);
		if ((psLocation->uiRole != CPPIR_Definition) || (StringInsensitiveCompare(psLocation->szFileName.Text(), szDeclared) != 0))
		{
			continue;
		}
		cFile.Init();
		if (mpcContent->GetDocuments()->GetFileText(szDeclared, &cFile, &szText, &uiLength))
		{
			//The word before its name.
			uiAt = FindIDETextOffset(szText, psLocation->iLine, psLocation->iColumn);
			uiAt = SkipIDEBlanksBack(szText, uiAt);
			if ((uiAt >= 5) && (strncmp(&szText[uiAt - 5], "class", 5) == 0) && ((uiAt == 5) || !IsAsciiNameCharacter(szText[uiAt - 6])))
			{
				szWord = "class";
			}
			else if ((uiAt >= 6) && (strncmp(&szText[uiAt - 6], "struct", 6) == 0) && ((uiAt == 6) || !IsAsciiNameCharacter(szText[uiAt - 7])))
			{
				szWord = "struct";
			}
		}
		cFile.Kill();
		break;
	}
	KillIDELocations(&asLocations);
	if (szWord)
	{
		pszDest->Append(szWord)->Append(' ')->Append(szKey)->Append(';');
	}
	return szWord != NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The headers #defining the macros the file expands that none of its
// #includes reaches (CWorkspaceIndex::FindFileMacroNeeds), each given an
// #include: a macro #defined in one header only, one of the solution's,
// that doesn't #include the file itself.
//
//////////////////////////////////////////////////////////////////////////
void CIDEIncludes::AddMacroHeaders(SIDEIncludePlan* psPlan, CIncludeGraph* pcGraph, int iFile, CArrayInt* paiNodes)
{
	CIDECodeModel*			pcModel;
	CArrayWorkspaceNeeds	asNeeds;
	SWorkspaceNeed*			psNeed;
	CChars					szWhy;
	size					i;
	size					j;
	size					uiDefiners;
	int						iDeclared;
	bool					bReached;

	pcModel = mpcContent->GetCodeModel();
	asNeeds.Init();
	pcModel->FindFileMacroNeeds(psPlan->szFileName.Text(), &asNeeds);
	for (i = 0; i < asNeeds.NumElements(); i = j)
	{
		//A macro's needs are together, one for each file that #defines it.
		psNeed = asNeeds.Get(i);
		bReached = false;
		uiDefiners = 0;
		for (j = i; (j < asNeeds.NumElements()) && asNeeds.Get(j)->szKey.Equals(psNeed->szKey); j++)
		{
			uiDefiners++;
			iDeclared = pcGraph->Get(asNeeds.Get(j)->szDeclared.Text());
			bReached |= (pcGraph->FindProvider(paiNodes, iDeclared) != -1);
		}
		if (bReached || (uiDefiners != 1))
		{
			continue;
		}
		iDeclared = pcGraph->Get(psNeed->szDeclared.Text());
		if ((FindSourceFileKind(psNeed->szDeclared.Text()) != SFK_Header) || (pcModel->FindProjectOfFile(psNeed->szDeclared.Text()) == WORKSPACE_NO_PROJECT) ||
			pcGraph->IsOpaque(iDeclared) || pcGraph->Reaches(iDeclared, iFile, -1, NULL))
		{
			continue;
		}
		szWhy.Init("its macro ");
		szWhy.Append(psNeed->szKey.Text() + ((psNeed->szKey.Text()[0] == '#') ? 1 : 0))->Append(" is used here");
		AddPlannedWhy(psPlan, psNeed->szDeclared.Text(), szWhy.Text());
		szWhy.Kill();
	}
	KillWorkspaceNeeds(&asNeeds);
}


//////////////////////////////////////////////////////////////////////////
//
// The file is to be given an #include of a header, for the thing szKey
// that comes from it.
//
//////////////////////////////////////////////////////////////////////////
void CIDEIncludes::AddPlanned(SIDEIncludePlan* psPlan, const char* szHeader, const char* szKey)
{
	CChars	szWhy;

	szWhy.Init();
	GetIDEScopedName(szKey, &szWhy);
	szWhy.Append(" comes from it");
	AddPlannedWhy(psPlan, szHeader, szWhy.Text());
	szWhy.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The file is to be given an #include of a header, for the reason szWhy.
// Once for each header.
//
//////////////////////////////////////////////////////////////////////////
void CIDEIncludes::AddPlannedWhy(SIDEIncludePlan* psPlan, const char* szHeader, const char* szWhy)
{
	CChars	szName;
	size	i;
	bool	bFound;

	for (i = 0; i < psPlan->asAdded.NumElements(); i++)
	{
		if (StringInsensitiveCompare(psPlan->asAdded.Get(i)->szHeader.Text(), szHeader) == 0)
		{
			return;
		}
	}
	for (i = 0; i < psPlan->asNotAdded.NumElements(); i++)
	{
		if (StringCompare(psPlan->asNotAdded.Get(i)->szHeader.Text(), szHeader) == 0)
		{
			return;
		}
	}

	//Only with a name the file's own build finds it by.
	szName.Init();
	bFound = mpcContent->GetCodeModel()->MakeIncludeName(psPlan->szFileName.Text(), szHeader, &szName);
	szName.Kill();
	if (!bFound)
	{
		AddIDEIncludeHeader(&psPlan->asNotAdded, szHeader, "its project's include directories don't find it");
		return;
	}
	AddIDEIncludeHeader(&psPlan->asAdded, szHeader, szWhy);
}


//////////////////////////////////////////////////////////////////////////
//
// Two dependants (SIDEIncludeDependant): by where the solution lists their
// files, then by their headers' names.
//
//////////////////////////////////////////////////////////////////////////
static int CompareIDEDependants(const void* pvLeft, const void* pvRight)
{
	SIDEIncludeDependant*	psLeft;
	SIDEIncludeDependant*	psRight;

	psLeft = (SIDEIncludeDependant*)pvLeft;
	psRight = (SIDEIncludeDependant*)pvRight;
	if (psLeft->uiOrder != psRight->uiOrder)
	{
		return (psLeft->uiOrder < psRight->uiOrder) ? -1 : 1;
	}
	return StringInsensitiveCompare(psLeft->szHeader.Text(), psRight->szHeader.Text());
}


//////////////////////////////////////////////////////////////////////////
//
// The files given #includes, in an order that is always the same: as
// the solution lists the files, and each file's headers by name.  (The
// index gives the needs in the order it happened to read the files.)
//
//////////////////////////////////////////////////////////////////////////
void CIDEIncludes::SortDependants(SIDEIncludePlan* psPlan)
{
	CIDECodeModel*			pcModel;
	SIDEIncludeDependant*	psDependant;
	size					uiFile;
	size					i;

	pcModel = mpcContent->GetCodeModel();
	for (i = 0; i < psPlan->asDependants.NumElements(); i++)
	{
		//One no project has after all those they have.
		psDependant = psPlan->asDependants.Get(i);
		uiFile = pcModel->FindProjectFileIndex(psDependant->szFile.Text());
		psDependant->uiOrder = (uiFile == MAX_SIZE) ? pcModel->NumProjectFiles() : uiFile;
	}
	//Stable: a file's two needs of one header keep their order.
	psPlan->asDependants.TimSort(&CompareIDEDependants);
}


//////////////////////////////////////////////////////////////////////////
//
// The names the file doesn't know, that exactly one header of the
// solution declares and the file doesn't reach: each header is given an
// #include.  A name it doesn't know is one the index has nothing for
// where it is written, on a line the file's parse or its check has an
// error at ("CValve cValve;" with no CValve: the error is at cValve), and
// that isn't named through anything (after a ., a -> or a ::).
//
//////////////////////////////////////////////////////////////////////////
void CIDEIncludes::FindUnknownNames(SIDEIncludePlan* psPlan, CIDERefactorUnit* pcUnit, CIncludeGraph* pcGraph, const char* szText)
{
	CIDECodeModel*		pcModel;
	CCPPErrors*			pcErrors;
	CCPPTokeniser*		pcTokeniser;
	SPreprocessedToken*	psSource;
	CArrayInt			aiLines;
	CArrayChars			aszHeaders;
	CChars				szName;
	CChars				szKey;
	size				uiList;
	size				i;
	uint8				uiKind;

	if (!pcUnit->IsChecked())
	{
		return;
	}
	pcModel = mpcContent->GetCodeModel();
	aiLines.Init();
	for (uiList = 0; uiList < 2; uiList++)
	{
		pcErrors = (uiList == 0) ? pcUnit->GetTree()->GetErrors() : pcUnit->GetPass()->GetErrors();
		for (i = 0; i < pcErrors->NumErrors(); i++)
		{
			if (pcErrors->GetFile(i) && (StringInsensitiveCompare(FindPathFileName(pcErrors->GetFile(i)), FindPathFileName(psPlan->szFileName.Text())) == 0))
			{
				aiLines.AddIfUnique(pcErrors->GetLine(i));
			}
		}
	}

	pcTokeniser = pcUnit->GetTokeniser();
	for (i = 0; (aiLines.NumElements() > 0) && (i < pcTokeniser->NumTokens()); i++)
	{
		psSource = pcTokeniser->GetSource(pcTokeniser->Get(i));
		if ((psSource->pcFile != pcUnit->GetFile()) || (psSource->iExpansion != -1) || !psSource->IsIdentifier() || (aiLines.Find(psSource->iLine) == ARRAY_ELEMENT_NOT_FOUND) ||
			pcUnit->IsToken((int32)i - 1, ".") || pcUnit->IsToken((int32)i - 1, "->") || pcUnit->IsToken((int32)i - 1, "::"))
		{
			continue;
		}
		szKey.Init();
		szName.Init();
		szName.AppendSubString(psSource->szText, 0, psSource->uiLength);
		aszHeaders.Init();
		if (!pcModel->GetSymbolAt(psPlan->szFileName.Text(), psSource->iLine, psSource->iColumn, &szKey, &uiKind) && (pcModel->FindHeadersDeclaring(szName.Text(), &aszHeaders) == 1) &&
			(StringInsensitiveCompare(aszHeaders.GetText(0), psPlan->szFileName.Text()) != 0) && (pcModel->FindProjectOfFile(aszHeaders.GetText(0)) != WORKSPACE_NO_PROJECT) &&
			!pcGraph->Reaches(pcGraph->Get(psPlan->szFileName.Text()), pcGraph->Get(aszHeaders.GetText(0)), -1, NULL))
		{
			AddPlanned(psPlan, aszHeaders.GetText(0), szName.Text());
		}
		aszHeaders.Kill();
		szName.Kill();
		szKey.Kill();
	}
	aiLines.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// What Optimise #includes would do to the file in the editor.  False if
// the editor has no C or C++ file.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEIncludes::FindPlan(SIDEIncludePlan* psDest)
{
	if (!CanOptimise())
	{
		return false;
	}
	return FindFilePlan(mpcContent->GetDocuments()->GetActiveTab()->GetFileName(), psDest);
}


//////////////////////////////////////////////////////////////////////////
//
// FindPlan for a command: why there is none is the status.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEIncludes::FindPlanOrSay(SIDEIncludePlan* psDest)
{
	if (!FindPlan(psDest))
	{
		mpcContent->ShowStatus("Optimise #includes: the file can't be read as a project compiles it, so it is left as it is.");
		return false;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a project's header that gave the unit it was indexed in no code
// can be planned for all the same: it is still #included there, so it has
// only macros or #includes, or it has no #include for the plan to take
// away.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEIncludes::IsReadWithoutCode(const char* szFileName)
{
	CIDECodeModel*			pcModel;
	CIncludeGraph			cGraph;
	CArrayWorkspaceIncludes	asIncludes;
	CTextFile				cFile;
	CChars					szUnit;
	const char*				szText;
	size					uiLength;
	size					uiProject;
	bool					bPlanned;

	pcModel = mpcContent->GetCodeModel();
	if ((FindSourceFileKind(szFileName) != SFK_Header) || (pcModel->FindProjectOfFile(szFileName) == WORKSPACE_NO_PROJECT))
	{
		return false;
	}
	szUnit.Init();
	bPlanned = false;
	if (pcModel->GetIncluder(szFileName, &uiProject, &szUnit))
	{
		cGraph.Init(pcModel, &mpcContent->GetDocuments());
		bPlanned = cGraph.Reaches(cGraph.Get(szUnit.Text()), cGraph.Get(szFileName), -1, NULL);
		cGraph.Kill();
	}
	szUnit.Kill();
	cFile.Init();
	if (!bPlanned && mpcContent->GetDocuments()->GetFileText(szFileName, &cFile, &szText, &uiLength))
	{
		asIncludes.Init();
		pcModel->FindIncludesIn(szFileName, szText, &asIncludes);
		bPlanned = asIncludes.NumElements() == 0;
		asIncludes.Kill();
	}
	cFile.Kill();
	return bPlanned;
}


//////////////////////////////////////////////////////////////////////////
//
// What Optimise #includes would do to a C or C++ file, open or not.
// False if it can't be read as its project compiles it: it isn't in
// one, its text can't be had, or the unit it was indexed in no longer
// includes it.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEIncludes::FindFilePlan(const char* szFileName, SIDEIncludePlan* psDest)
{
	CIDECodeModel*			pcModel;
	CWorkspaceFileTexts*	pcTexts;
	CIDERefactorUnit		cUnit;
	CIncludeGraph			cGraph;
	CTextFile				cFile;
	CArrayWorkspaceNeeds	asNeeds;
	CArrayWorkspaceNeeds	asWritten;
	CWrittenNames			cWritten;
	CArrayInt				aiNodes;
	CArrayInt				aiCredits;
	CArrayInt				aiOthers;
	CArrayChars				aszWritten;
	SWorkspaceNeed*			psNeed;
	SWorkspaceInclude*		psInclude;
	SIDEIncludeUse*			psUse;
	CChars					szLine;
	CChars					szMacro;
	CChars					szThrough;
	const char*				szText;
	size					uiLength;
	size					i;
	size					j;
	int						iFile;
	int						iDeclared;
	int						iProvider;
	bool					bForward;
	bool					bHeader;

	pcModel = mpcContent->GetCodeModel();
	pcTexts = &mpcContent->GetDocuments();
	mpcContent->GetEditedFiles()->UpdateEditedTabsNow();
	psDest->szFileName.Set(szFileName);
	bHeader = FindSourceFileKind(psDest->szFileName.Text()) == SFK_Header;
	psDest->bTestData = pcModel->IsTestData(psDest->szFileName.Text());
	psDest->bExported = !psDest->bTestData && bHeader && pcModel->IsExported(psDest->szFileName.Text());
	if (psDest->bTestData || psDest->bExported)
	{
		//A test reads it as it is, or its #includes are what it gives its includers (its solution's settings say).
		cFile.Init();
		if (pcTexts->GetFileText(psDest->szFileName.Text(), &cFile, &szText, &uiLength))
		{
			pcModel->FindIncludesIn(psDest->szFileName.Text(), szText, &psDest->asIncludes);
			for (i = 0; i < psDest->asIncludes.NumElements(); i++)
			{
				psInclude = psDest->asIncludes.Get(i);
				psUse = psDest->asUses.Add();
				psUse->Init();
				psUse->iWhat = IDE_INCLUDE_LEFT;
				psUse->szWritten.AppendSubString(szText, psInclude->uiNameStart - 1, psInclude->uiNameEnd + 1);
				psUse->szWhy.Set(psDest->bTestData ? "its solution's test data" : "an exported header");
			}
		}
		cFile.Kill();
		return true;
	}

	cUnit.Init();
	if (!cUnit.Parse(pcModel, pcTexts, psDest->szFileName.Text(), true) && !IsReadWithoutCode(psDest->szFileName.Text()))
	{
		//What it names isn't known: every #include would look like one nothing comes from.
		cUnit.Kill();
		return false;
	}
	cUnit.FindErrorKeys(&psDest->aszErrors);
	cFile.Init();
	if (!pcTexts->GetFileText(psDest->szFileName.Text(), &cFile, &szText, &uiLength))
	{
		cFile.Kill();
		cUnit.Kill();
		return false;
	}
	pcModel->FindIncludesIn(psDest->szFileName.Text(), szText, &psDest->asIncludes);

	cGraph.Init(pcModel, pcTexts);
	iFile = cGraph.Get(psDest->szFileName.Text());
	aiNodes.Init();
	aiCredits.Init();
	aiOthers.Init();
	aszWritten.Init();
	for (i = 0; i < psDest->asIncludes.NumElements(); i++)
	{
		psInclude = psDest->asIncludes.Get(i);
		psDest->asUses.Add()->Init();
		psDest->asUses.Get(i)->szWritten.AppendSubString(szText, psInclude->uiNameStart - 1, psInclude->uiNameEnd + 1);
		aiNodes.Add(psInclude->szFileName.Empty() ? -1 : cGraph.Get(psInclude->szFileName.Text()));
		aiCredits.Add(0);
		aiOthers.Add(0);
		aszWritten.Add("");
	}

	//What the file names, and the #include each thing comes from: the one of its header, or the first that reaches it.
	asNeeds.Init();
	pcModel->FindNeeds(psDest->szFileName.Text(), NULL, &asNeeds);
	for (i = 0; i < asNeeds.NumElements(); i++)
	{
		psNeed = asNeeds.Get(i);
		iDeclared = cGraph.Get(psNeed->szDeclared.Text());
		iProvider = cGraph.FindProvider(&aiNodes, iDeclared);

		szLine.Init();
		bForward = (psNeed->uiKind == CPPSK_Class) && IsOnlyPointedTo(&cUnit, psDest->szFileName.Text(), psNeed->szKey.Text()) &&
				   AppendForwardDeclaration(psNeed->szKey.Text(), psNeed->szDeclared.Text(), &szLine);
		if (iProvider != -1)
		{
			psUse = psDest->asUses.Get((size)iProvider);
			aiCredits.SetValue((size)iProvider, aiCredits.GetValue((size)iProvider) + 1);
			if (psUse->szWhy.Empty())
			{
				GetIDEScopedName(psNeed->szKey.Text(), &psUse->szWhy);
			}
			if (bForward)
			{
				if (!psNeed->bDeclaredByUser)
				{
					psUse->aszClasses.Add(szLine.Text());
				}
			}
			else
			{
				aiOthers.SetValue((size)iProvider, 1);
			}
		}
		else if (pcModel->FindProjectOfFile(psNeed->szDeclared.Text()) == WORKSPACE_NO_PROJECT)
		{
			//Not one of the solution's: it may be past a <> #include, which isn't followed.  Whatever reaches one may bring it.
			for (j = 0; j < aiNodes.NumElements(); j++)
			{
				if (aiNodes.GetValue(j) == -1)
				{
					continue;
				}
				if (cGraph.ReachesOpaque(aiNodes.GetValue(j)))
				{
					aiCredits.SetValue(j, aiCredits.GetValue(j) + 1);
					aiOthers.SetValue(j, 1);
					if (psDest->asUses.Get(j)->szWhy.Empty())
					{
						GetIDEScopedName(psNeed->szKey.Text(), &psDest->asUses.Get(j)->szWhy);
					}
				}
			}
		}
		else if (bForward)
		{
			//Nothing the file #includes reaches its header, and its forward declaration is all the file needs.
			if (!psNeed->bDeclaredByUser)
			{
				psDest->aszDeclared.AddIfUnique(szLine.Text());
			}
		}
		else if ((FindSourceFileKind(psNeed->szDeclared.Text()) == SFK_Header) && !cGraph.Reaches(iDeclared, iFile, -1, NULL))
		{
			//...or it needs the header (which doesn't #include the file itself).
			AddPlanned(psDest, psNeed->szDeclared.Text(), psNeed->szKey.Text());
		}
		szLine.Kill();
	}

	//Macros the file expands, in its code or in its own macros' bodies, that nothing it #includes #defines: the header
	//that does is #included (ScratchPad.h's SCRATCH_PAD_CHUNK_SIZE uses Numbers.h's MB).
	AddMacroHeaders(psDest, &cGraph, iFile, &aiNodes);

	//The word net: a name of something an #include brings that the file writes, though the index
	//has no use of it here (in a macro's body, a template's, or code an #if leaves out), keeps that #include.
	cWritten.Init();
	pcModel->FindWrittenNames(&cWritten);
	asWritten.Init();
	cWritten.Find(psDest->szFileName.Text(), szText, &asWritten);
	for (i = 0; i < asWritten.NumElements(); i++)
	{
		psNeed = asWritten.Get(i);
		bForward = false;
		for (j = 0; (j < asNeeds.NumElements()) && !bForward; j++)
		{
			bForward = psNeed->szKey.Equals(asNeeds.Get(j)->szKey);
		}
		if (bForward)
		{
			//The index has the file using it: judged above.
			continue;
		}
		iProvider = cGraph.FindProvider(&aiNodes, cGraph.Get(psNeed->szDeclared.Text()));
		if ((iProvider != -1) && !aiOthers.GetValue((size)iProvider))
		{
			aiOthers.SetValue((size)iProvider, 1);
			GetIDEScopedName(psNeed->szKey.Text(), aszWritten.Get((size)iProvider));
		}
	}
	KillWorkspaceNeeds(&asWritten);
	cWritten.Kill();

	for (i = 0; i < psDest->asIncludes.NumElements(); i++)
	{
		psInclude = psDest->asIncludes.Get(i);
		psUse = psDest->asUses.Get(i);
		if (psInclude->bSystem || psInclude->bConditional || psInclude->bText || psInclude->szFileName.Empty())
		{
			psUse->iWhat = IDE_INCLUDE_LEFT;
			if (psInclude->bSystem)
			{
				psUse->szWhy.Set("a <> #include");
			}
			else if (psInclude->bText)
			{
				psUse->szWhy.Set(IsSourceDeclarationsFile(psUse->szWritten.Text() + 1, psUse->szWritten.Length() - 2) ? "code included as text: inside braces" : "code included as text: not a header of declarations");
			}
			else
			{
				psUse->szWhy.Set(psInclude->bConditional ? "inside an #if" : "its file isn't found");
			}
		}
		else if (!bHeader && IsSourceOwnHeader(psDest->szFileName.Text(), psInclude->szFileName.Text()))
		{
			psUse->szWhy.Set("the file's own header");
		}
		else if (CIncludeHygiene::IsKept(szText, psInclude->uiLineStart))
		{
			psUse->iWhat = IDE_INCLUDE_LEFT;
			psUse->szWhy.Set("the noinspection comment above it keeps it");
		}
		else if ((aiCredits.GetValue(i) == 0) && !aszWritten.Get(i)->Empty())
		{
			psUse->szWhy.Set(aszWritten.GetText(i));
			psUse->szWhy.Append(" is written here (in a macro, a template or code an #if leaves out)");
		}
		else if (aiCredits.GetValue(i) == 0)
		{
			szMacro.Init();
			szThrough.Init();
			if (cGraph.FindUsedMacro(aiNodes.GetValue(i), szText, &szMacro))
			{
				psUse->szWhy.Set("its macro ");
				psUse->szWhy.Append(szMacro)->Append(" is used");
			}
			else if (cGraph.FindUsedThroughMacro(iFile, &aiNodes, aiNodes.GetValue(i), szText, &szMacro, &szThrough))
			{
				//A macro's body uses it, of a macro the file uses.
				psUse->szWhy.Set("its macro ");
				psUse->szWhy.Append(szMacro)->Append(" is used, through ")->Append(szThrough);
			}
			else
			{
				psUse->iWhat = IDE_INCLUDE_REMOVED;
				psUse->szWhy.Set("nothing named here comes from it");
			}
			szThrough.Kill();
			szMacro.Kill();
		}
		else if (!aiOthers.GetValue(i))
		{
			psUse->iWhat = IDE_INCLUDE_FORWARD;
			psUse->szWhy.Clear();
		}
		else
		{
			if (aiCredits.GetValue(i) > 1)
			{
				psUse->szWhy.Append(" and ")->Append((int32)(aiCredits.GetValue(i) - 1))->Append(" more");
			}
			psUse->szWhy.Append((aiCredits.GetValue(i) > 1) ? " come from it" : " comes from it");
		}
	}
	KillWorkspaceNeeds(&asNeeds);
	aszWritten.Kill();
	aiOthers.Kill();
	aiCredits.Kill();
	aiNodes.Kill();

	FindUnknownNames(psDest, &cUnit, &cGraph, szText);
	cGraph.Kill();
	cUnit.Kill();
	FindDependants(psDest);
	FindWholeClasses(psDest, szText);
	cFile.Kill();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Each #include the plan makes a forward declaration tried alone in the
// file's check: one it has a new error with is
// needed, as the file uses the whole class (converts a pointer to it to
// a base's, deletes it, names a member or measures it), in a macro's
// expansion too.  The type checker reports each of those uses of a class
// not yet defined; a forward declaration's place in the text can't say.
//
//////////////////////////////////////////////////////////////////////////
void CIDEIncludes::FindWholeClasses(SIDEIncludePlan* psPlan, const char* szText)
{
	CArrayInt		aiWhats;
	SIDEIncludeUse*	psUse;
	size			i;
	size			j;

	aiWhats.Init();
	for (i = 0; i < psPlan->asUses.NumElements(); i++)
	{
		aiWhats.Add(psPlan->asUses.Get(i)->iWhat);
	}
	for (i = 0; i < psPlan->asUses.NumElements(); i++)
	{
		if (aiWhats.GetValue(i) != IDE_INCLUDE_FORWARD)
		{
			continue;
		}
		for (j = 0; j < psPlan->asUses.NumElements(); j++)
		{
			psUse = psPlan->asUses.Get(j);
			psUse->iWhat = ((j != i) && ((aiWhats.GetValue(j) == IDE_INCLUDE_FORWARD) || (aiWhats.GetValue(j) == IDE_INCLUDE_REMOVED))) ? IDE_INCLUDE_KEPT : aiWhats.GetValue(j);
		}
		FindDependants(psPlan);
		if (IsFileWorse(psPlan, szText))
		{
			aiWhats.SetValue(i, IDE_INCLUDE_NEEDED);
			psPlan->asUses.Get(i)->szWhy.Set("a forward declaration doesn't do: the file uses the whole class");
		}
	}
	for (i = 0; i < psPlan->asUses.NumElements(); i++)
	{
		psPlan->asUses.Get(i)->iWhat = aiWhats.GetValue(i);
	}
	aiWhats.Kill();
	FindDependants(psPlan);
}


//////////////////////////////////////////////////////////////////////////
//
// The files that got a name through one of the header's #includes that
// go (they #include the header, name something declared in what the
// #include brought or use a macro #defined there, and reach that no
// other way): each is given its own #include of the thing's header.  An #include that brought one of the
// compiler's own headers (a <> #include, somewhere in what it reaches) is
// kept instead: who names what of those isn't known.
//
//////////////////////////////////////////////////////////////////////////
void CIDEIncludes::FindDependants(SIDEIncludePlan* psPlan)
{
	CIDECodeModel*			pcModel;
	CIncludeGraph			cGraph;
	CArrayWorkspaceNeeds	asNeeds;
	CArrayInt				aiCut;
	CArrayInt				aiKept;
	CArrayInt				aiLost;
	CArrayInt				aiReached;
	CArrayChars				aszLost;
	SWorkspaceNeed*			psNeed;
	SWorkspaceInclude*		psInclude;
	SIDEIncludeUse*			psUse;
	size					i;
	size					j;
	size					k;
	int						iFile;
	int						iUser;
	int						iLost;
	bool					bHas;
	bool					bAgain;
	CChars					szName;

	ClearRecords(&psPlan->asDependants);
	if (FindSourceFileKind(psPlan->szFileName.Text()) != SFK_Header)
	{
		return;
	}
	pcModel = mpcContent->GetCodeModel();
	cGraph.Init(pcModel, &mpcContent->GetDocuments());
	iFile = cGraph.Get(psPlan->szFileName.Text());
	aiCut.Init();
	aiKept.Init();
	aiLost.Init();
	do
	{
		//What the header no longer reaches.
		bAgain = false;
		aiCut.ReInit();
		aiKept.ReInit();
		aiLost.ReInit();
		for (i = 0; i < psPlan->asIncludes.NumElements(); i++)
		{
			psUse = psPlan->asUses.Get(i);
			if ((psUse->iWhat == IDE_INCLUDE_REMOVED) || (psUse->iWhat == IDE_INCLUDE_FORWARD))
			{
				aiCut.AddIfUnique(cGraph.Get(psPlan->asIncludes.Get(i)->szFileName.Text()));
			}
		}
		cGraph.FindReached(iFile, iFile, &aiCut, &aiKept);
		for (i = 0; (i < psPlan->asIncludes.NumElements()) && !bAgain; i++)
		{
			psInclude = psPlan->asIncludes.Get(i);
			psUse = psPlan->asUses.Get(i);
			if ((psUse->iWhat != IDE_INCLUDE_REMOVED) && (psUse->iWhat != IDE_INCLUDE_FORWARD))
			{
				continue;
			}
			aiReached.Init();
			aiReached.Add(cGraph.Get(psInclude->szFileName.Text()));
			cGraph.FindReached(aiReached.GetValue(0), -1, NULL, &aiReached);
			for (j = 0; (j < aiReached.NumElements()) && !bAgain; j++)
			{
				iLost = aiReached.GetValue(j);
				bHas = false;
				for (k = 0; (k < aiKept.NumElements()) && !bHas; k++)
				{
					bHas = (aiKept.GetValue(k) == iLost);
				}
				if (bHas || (iLost == iFile))
				{
					continue;
				}
				if (cGraph.IsOpaque(iLost))
				{
					psUse->iWhat = IDE_INCLUDE_KEPT;
					psUse->szWhy.Set("it brings <");
					psUse->szWhy.Append(FindPathFileName(cGraph.GetFileName(iLost)))->Append("> to the files that #include this one");
					bAgain = true;
				}
				else
				{
					aiLost.AddIfUnique(iLost);
				}
			}
			aiReached.Kill();
		}
	}
	while (bAgain);

	if (aiLost.NumElements() > 0)
	{
		aszLost.Init();
		for (i = 0; i < aiLost.NumElements(); i++)
		{
			aszLost.Add(cGraph.GetFileName(aiLost.GetValue(i)));
		}
		asNeeds.Init();
		pcModel->FindNeeds(NULL, &aszLost, &asNeeds);
		pcModel->FindMacroNeeds(&aszLost, &asNeeds);
		for (i = 0; i < asNeeds.NumElements(); i++)
		{
			psNeed = asNeeds.Get(i);
			if ((StringInsensitiveCompare(psNeed->szUser.Text(), psPlan->szFileName.Text()) == 0) || (pcModel->FindProjectOfFile(psNeed->szUser.Text()) == WORKSPACE_NO_PROJECT))
			{
				continue;
			}
			bHas = false;
			for (j = 0; (j < psPlan->asDependants.NumElements()) && !bHas; j++)
			{
				bHas = (StringInsensitiveCompare(psPlan->asDependants.Get(j)->szFile.Text(), psNeed->szUser.Text()) == 0) &&
					   (StringInsensitiveCompare(psPlan->asDependants.Get(j)->szHeader.Text(), psNeed->szDeclared.Text()) == 0);
			}
			if (bHas)
			{
				continue;
			}
			iUser = cGraph.Get(psNeed->szUser.Text());
			if (cGraph.Reaches(iUser, iFile, -1, NULL) && !cGraph.Reaches(iUser, cGraph.Get(psNeed->szDeclared.Text()), iFile, &aiCut))
			{
				szName.Init();
				if (pcModel->MakeIncludeName(psNeed->szUser.Text(), psNeed->szDeclared.Text(), &szName))
				{
					psPlan->asDependants.Add()->Init(psNeed->szUser.Text(), psNeed->szDeclared.Text());
				}
				else
				{
					//Its build doesn't find the header: the #includes that bring it stay.
					bAgain |= KeepBringing(psPlan, &cGraph, cGraph.Get(psNeed->szDeclared.Text()), psNeed->szUser.Text());
				}
				szName.Kill();
			}
		}
		KillWorkspaceNeeds(&asNeeds);
		aszLost.Kill();
		if (bAgain)
		{
			aiLost.Kill();
			aiKept.Kill();
			aiCut.Kill();
			cGraph.Kill();
			FindDependants(psPlan);
			return;
		}
		SortDependants(psPlan);
	}
	aiLost.Kill();
	aiKept.Kill();
	aiCut.Kill();
	cGraph.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The #includes the plan takes away that reach the header iHeader are
// kept: szUser, which got a name from it through them, can't be given its
// own (its build doesn't find the header).  Whether any was.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEIncludes::KeepBringing(SIDEIncludePlan* psPlan, CIncludeGraph* pcGraph, int iHeader, const char* szUser)
{
	SIDEIncludeUse*	psUse;
	CArrayInt		aiReached;
	size			i;
	int				iInclude;
	bool			bKept;

	bKept = false;
	for (i = 0; i < psPlan->asIncludes.NumElements(); i++)
	{
		psUse = psPlan->asUses.Get(i);
		if ((psUse->iWhat != IDE_INCLUDE_REMOVED) && (psUse->iWhat != IDE_INCLUDE_FORWARD))
		{
			continue;
		}
		iInclude = pcGraph->Get(psPlan->asIncludes.Get(i)->szFileName.Text());
		aiReached.Init();
		aiReached.Add(iInclude);
		pcGraph->FindReached(iInclude, -1, NULL, &aiReached);
		if (aiReached.Find(iHeader) != ARRAY_ELEMENT_NOT_FOUND)
		{
			psUse->iWhat = IDE_INCLUDE_KEPT;
			psUse->aszClasses.ReInit();
			psUse->szWhy.Set("it brings ");
			psUse->szWhy.Append(FindPathFileName(pcGraph->GetFileName(iHeader)))->Append(" to ")->Append(FindPathFileName(szUser));
			psUse->szWhy.Append(", whose build doesn't find it to #include it itself");
			bKept = true;
		}
		aiReached.Kill();
	}
	return bKept;
}


//One of the #includes MakeOrderedEdits puts in order.
struct SIDEOrderedInclude
{
	CChars	szLine;		//Its line, with its end.
	CChars	szLibrary;	//The directory its name is written with, in lower case ("baselib/"); empty if none.
	CChars	szFileName;	//The file it finds; empty if none.
	int		iRank;		//Where its kind goes: 0 a <> one, then a library's by its library's place, then one of the file's own directory.
	bool	bStays;		//It stays where it is: the file's own header, or one the comment above it keeps.
};


typedef CArrayTemplate<SIDEOrderedInclude>	CArrayIDEOrderedIncludes;


//////////////////////////////////////////////////////////////////////////
//
// Libraries (the directories #includes are written with) in the order
// their #includes go: the lowest first, one whose headers reach another's
// directory after it; those that don't reach each other in the order they
// are given.  paszLibraryFiles has the files the #includes find and
// paszFileLibraries the library of each.  COrderer orders them: each
// fulfils its own name and requires the names of those it reaches; two
// that reach each other can't be ordered and go last, as they are.
//
//////////////////////////////////////////////////////////////////////////
void CIDEIncludes::OrderLibraries(CArrayChars* paszLibraries, CArrayChars* paszLibraryFiles, CArrayChars* paszFileLibraries, CArrayChars* paszDest)
{
	CIncludeGraph				cGraph;
	Ptr<COrderer>				pOrderer;
	Ptr<CArray<CString>>		pLibraries;
	Ptr<CArray<CBaseObject>>	pOrdered;
	Ptr<CArray<CBaseObject>>	pUnordered;
	Ptr<CString>				pLibrary;
	CArrayInt					aiReached;
	CArrayChars					aszDirectories;
	CChars						szDirectory;
	const char*					szReached;
	size						uiPass;
	size						i;
	size						j;
	size						k;

	if (paszLibraries->NumElements() < 2)
	{
		for (i = 0; i < paszLibraries->NumElements(); i++)
		{
			paszDest->Add(paszLibraries->GetText(i));
		}
		return;
	}

	//Each file's directory, as the library's.
	aszDirectories.Init();
	for (i = 0; i < paszLibraryFiles->NumElements(); i++)
	{
		szDirectory.Init(paszLibraryFiles->GetText(i));
		szDirectory.RemoveEnd((size)(FindPathFileName(szDirectory.Text()) - szDirectory.Text()));
		aszDirectories.Add(szDirectory.Text());
		szDirectory.Kill();
	}

	cGraph.Init(mpcContent->GetCodeModel(), &mpcContent->GetDocuments());
	pOrderer = OTMalloc<COrderer>();
	pLibraries = OTMalloc<CArray<CString>>();
	for (i = 0; i < paszLibraries->NumElements(); i++)
	{
		pLibrary = OTMalloc<CString>(paszLibraries->GetText(i));
		pLibraries->Add(pLibrary);
		pOrderer->AddFulfilment(pLibrary, paszLibraries->GetText(i));
	}
	for (i = 0; i < paszLibraryFiles->NumElements(); i++)
	{
		aiReached.Init();
		cGraph.FindReached(cGraph.Get(paszLibraryFiles->GetText(i)), -1, NULL, &aiReached);
		for (j = 0; j < aiReached.NumElements(); j++)
		{
			szReached = cGraph.GetFileName(aiReached.GetValue(j));
			for (k = 0; k < aszDirectories.NumElements(); k++)
			{
				if (!paszFileLibraries->Get(k)->Equals(paszFileLibraries->GetText(i)) && ((size)(FindPathFileName(szReached) - szReached) == aszDirectories.Get(k)->Length()) &&
					(MemICmp(szReached, aszDirectories.GetText(k), aszDirectories.Get(k)->Length()) == 0))
				{
					pOrderer->AddRequirement(pLibraries->Get((size)paszLibraries->GetIndex(paszFileLibraries->GetText(i))), paszFileLibraries->GetText(k));
				}
			}
		}
		aiReached.Kill();
	}
	pOrdered = OTMalloc<CArray<CBaseObject>>();
	pUnordered = OTMalloc<CArray<CBaseObject>>();
	pOrderer->Order(pOrdered, pUnordered);
	for (uiPass = 0; uiPass < 2; uiPass++)
	{
		for (i = 0; i < ((uiPass == 0) ? pOrdered->NumElements() : pUnordered->NumElements()); i++)
		{
			for (j = 0; j < pLibraries->NumElements(); j++)
			{
				if ((CBaseObject*)&pLibraries->Get(j) == ((uiPass == 0) ? &pOrdered->Get(i) : &pUnordered->Get(i)))
				{
					paszDest->Add(paszLibraries->GetText(j));
				}
			}
		}
	}
	cGraph.Kill();
	aszDirectories.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A file's #includes with some gone (paiGone, by their number; NULL for
// none) and some added (paszAdded, the headers' files), in the order
// they go, as an edit of the run of lines the file's last #include is in
// (*puiFirst to *puiLast of them; the caller takes out those that go
// elsewhere).  bSort: all of them are put in order, the <> ones, then
// each library's from the lowest up (OrderLibraries), then the file's own
// directory's, each kind in the order it is with those added after; the
// file's own header, and one a comment keeps (its comment is above it),
// stay where they are.  Without bSort those it has stay
// as they are and each added goes after the last that it would come
// after.  *pbReordered: those it had change their order.  False, with no
// edit, if the file has no #include outside an #if.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEIncludes::MakeOrderedEdits(const char* szFileName, const char* szText, CArrayWorkspaceIncludes* pasIncludes, CArrayInt* paiGone, CArrayChars* paszAdded, bool bSort, CIDETextEdits* pcEdits, size* puiFirst, size* puiLast,
									bool* pbReordered)
{
	CIDECodeModel*				pcModel;
	CArrayIDEOrderedIncludes	asEntries;
	SIDEOrderedInclude*			psEntry;
	SWorkspaceInclude*			psInclude;
	CArrayChars					aszLibraries;
	CArrayChars					aszOrdered;
	CArrayChars					aszLibraryFiles;
	CArrayChars					aszFileLibraries;
	CArrayInt					aiOrder;
	CArrayInt					aiSorted;
	CChars						szName;
	CChars						szRun;
	CChars						szOld;
	size						uiFirst;
	size						uiLast;
	size						uiExisting;
	size						uiSlash;
	size						uiPlace;
	size						uiNext;
	size						i;
	size						j;
	int							iRank;
	int							iRanks;
	bool						bHeader;
	bool						bSystem;

	*pbReordered = false;
	uiLast = MAX_SIZE;
	for (i = pasIncludes->NumElements(); (i > 0) && (uiLast == MAX_SIZE); i--)
	{
		if (!pasIncludes->Get(i - 1)->bConditional && !pasIncludes->Get(i - 1)->bText)
		{
			uiLast = i - 1;
		}
	}
	if (uiLast == MAX_SIZE)
	{
		return false;
	}
	for (uiFirst = uiLast; (uiFirst > 0) && !pasIncludes->Get(uiFirst - 1)->bConditional && !pasIncludes->Get(uiFirst - 1)->bText && (pasIncludes->Get(uiFirst - 1)->uiLineEnd == pasIncludes->Get(uiFirst)->uiLineStart); uiFirst--)
	{
	}
	*puiFirst = uiFirst;
	*puiLast = uiLast;

	//Those that stay, then those added: each one's line, library and file.
	pcModel = mpcContent->GetCodeModel();
	bHeader = FindSourceFileKind(szFileName) == SFK_Header;
	asEntries.Init();
	uiExisting = 0;
	for (i = uiFirst; i <= uiLast + paszAdded->NumElements(); i++)
	{
		psInclude = (i <= uiLast) ? pasIncludes->Get(i) : NULL;
		if (psInclude && paiGone && (paiGone->GetValue(i) != 0))
		{
			continue;
		}
		psEntry = asEntries.Add();
		psEntry->szLine.Init();
		psEntry->szLibrary.Init();
		psEntry->szFileName.Init();
		psEntry->iRank = 0;
		psEntry->bStays = false;
		szName.Init();
		if (psInclude)
		{
			uiExisting++;
			psEntry->szLine.AppendSubString(szText, psInclude->uiLineStart, psInclude->uiLineEnd);
			if (!psEntry->szLine.EndsWith("\n"))
			{
				psEntry->szLine.Append('\n');
			}
			szName.AppendSubString(szText, psInclude->uiNameStart, psInclude->uiNameEnd);
			psEntry->szFileName.Set(psInclude->szFileName);
			psEntry->bStays = CIncludeHygiene::IsKept(szText, psInclude->uiLineStart) || (!bHeader && !psInclude->szFileName.Empty() && IsSourceOwnHeader(szFileName, psInclude->szFileName.Text()));
			bSystem = psInclude->bSystem;
		}
		else
		{
			pcModel->MakeIncludeName(szFileName, paszAdded->GetText(i - uiLast - 1), &szName);
			psEntry->szLine.Append("#include \"")->Append(szName)->Append("\"\n");
			psEntry->szFileName.Set(paszAdded->GetText(i - uiLast - 1));
			bSystem = false;
		}
		for (uiSlash = szName.Length(); (uiSlash > 0) && (szName.GetChar(uiSlash - 1) != '/') && (szName.GetChar(uiSlash - 1) != '\\'); uiSlash--)
		{
		}
		if (bSystem)
		{
			psEntry->iRank = 0;
		}
		else if (uiSlash > 0)
		{
			psEntry->szLibrary.AppendSubString(szName.Text(), 0, uiSlash);
			psEntry->szLibrary.LowerCase();
			psEntry->szLibrary.Replace('\\', '/');
			psEntry->iRank = 1;
		}
		else
		{
			psEntry->iRank = -1;
		}
		szName.Kill();
	}

	//The libraries' order, and each #include's rank by it.
	aszLibraries.Init();
	aszLibraryFiles.Init();
	aszFileLibraries.Init();
	for (i = 0; i < asEntries.NumElements(); i++)
	{
		psEntry = asEntries.Get(i);
		if (psEntry->iRank == 1)
		{
			aszLibraries.AddIfUnique(psEntry->szLibrary.Text());
			if (!psEntry->szFileName.Empty())
			{
				aszLibraryFiles.Add(psEntry->szFileName.Text());
				aszFileLibraries.Add(psEntry->szLibrary.Text());
			}
		}
	}
	aszOrdered.Init();
	OrderLibraries(&aszLibraries, &aszLibraryFiles, &aszFileLibraries, &aszOrdered);
	iRanks = (int)aszOrdered.NumElements() + 2;
	for (i = 0; i < asEntries.NumElements(); i++)
	{
		psEntry = asEntries.Get(i);
		if (psEntry->iRank == 1)
		{
			psEntry->iRank = 1 + (int)aszOrdered.GetIndex(psEntry->szLibrary.Text());
		}
		else if (psEntry->iRank == -1)
		{
			psEntry->iRank = iRanks - 1;
		}
	}
	aszOrdered.Kill();
	aszFileLibraries.Kill();
	aszLibraryFiles.Kill();
	aszLibraries.Kill();

	aiOrder.Init();
	if (bSort)
	{
		//By rank, each rank's as they are; the file's own header, and one a comment keeps, keep their places among them.
		aiSorted.Init();
		for (iRank = 0; iRank < iRanks; iRank++)
		{
			for (i = 0; i < asEntries.NumElements(); i++)
			{
				if ((asEntries.Get(i)->iRank == iRank) && !asEntries.Get(i)->bStays)
				{
					aiSorted.Add((int)i);
				}
			}
		}
		uiNext = 0;
		for (i = 0; i < asEntries.NumElements(); i++)
		{
			if (asEntries.Get(i)->bStays)
			{
				aiOrder.Add((int)i);
			}
			else
			{
				aiOrder.Add(aiSorted.GetValue(uiNext));
				uiNext++;
			}
		}
		aiSorted.Kill();
	}
	else
	{
		//As they are; each added after the last it would come after (and after the file's own header, or one a comment keeps, at the top).
		for (i = 0; i < uiExisting; i++)
		{
			aiOrder.Add((int)i);
		}
		for (i = uiExisting; i < asEntries.NumElements(); i++)
		{
			uiPlace = 0;
			for (j = 0; j < aiOrder.NumElements(); j++)
			{
				psEntry = asEntries.Get((size)aiOrder.GetValue(j));
				if ((psEntry->iRank <= asEntries.Get(i)->iRank) || (psEntry->bStays && (j == 0)))
				{
					uiPlace = j + 1;
				}
			}
			aiOrder.Add((int)i);
			for (j = aiOrder.NumElements() - 1; j > uiPlace; j--)
			{
				aiOrder.SetValue(j, aiOrder.GetValue(j - 1));
			}
			aiOrder.SetValue(uiPlace, (int)i);
		}
	}

	szRun.Init();
	uiNext = 0;
	for (i = 0; i < aiOrder.NumElements(); i++)
	{
		szRun.Append(asEntries.Get((size)aiOrder.GetValue(i))->szLine);
		if ((size)aiOrder.GetValue(i) < uiExisting)
		{
			//Those it had, in the order they come now.
			*pbReordered |= ((size)aiOrder.GetValue(i) < uiNext);
			uiNext = (size)aiOrder.GetValue(i);
		}
	}
	szOld.Init();
	szOld.AppendSubString(szText, pasIncludes->Get(uiFirst)->uiLineStart, pasIncludes->Get(uiLast)->uiLineEnd);
	if (!szOld.Equals(szRun.Text()))
	{
		pcEdits->Replace(pasIncludes->Get(uiFirst)->uiLineStart, pasIncludes->Get(uiLast)->uiLineEnd, szRun.Text());
	}
	szOld.Kill();
	szRun.Kill();
	aiOrder.Kill();
	for (i = 0; i < asEntries.NumElements(); i++)
	{
		asEntries.Get(i)->szFileName.Kill();
		asEntries.Get(i)->szLibrary.Kill();
		asEntries.Get(i)->szLine.Kill();
	}
	asEntries.Kill();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The plan's edits of the file's own text: the #includes that go taken
// out, those added put where they belong with the rest in order
// (MakeOrderedEdits; after the last it has, if the plan doesn't order
// them), and the forward declarations after them (with those the text
// has there already, or two lines down).
//
//////////////////////////////////////////////////////////////////////////
void CIDEIncludes::MakeEdits(SIDEIncludePlan* psPlan, const char* szText, CIDETextEdits* pcEdits)
{
	CIDECodeModel*	pcModel;
	CArrayChars		aszDeclared;
	CArrayChars		aszAdded;
	CArrayInt		aiGone;
	SIDEIncludeUse*	psUse;
	CChars			szAdded;
	CChars			szName;
	const char*		szSemicolon;
	const char*		szLineEnd;
	size			uiPlace;
	size			uiAfter;
	size			uiWord;
	size			uiFirst;
	size			uiLast;
	size			i;
	size			j;
	bool			bOrdered;

	pcModel = mpcContent->GetCodeModel();
	aiGone.Init();
	for (i = 0; i < psPlan->asIncludes.NumElements(); i++)
	{
		psUse = psPlan->asUses.Get(i);
		aiGone.Add(((psUse->iWhat == IDE_INCLUDE_REMOVED) || (psUse->iWhat == IDE_INCLUDE_FORWARD)) ? 1 : 0);
	}
	uiFirst = 0;
	uiLast = 0;
	psPlan->bReordered = false;
	aszAdded.Init();
	for (i = 0; i < psPlan->asAdded.NumElements(); i++)
	{
		aszAdded.Add(psPlan->asAdded.Get(i)->szHeader.Text());
	}
	bOrdered = psPlan->bOrder && MakeOrderedEdits(psPlan->szFileName.Text(), szText, &psPlan->asIncludes, &aiGone, &aszAdded, true, pcEdits, &uiFirst, &uiLast, &psPlan->bReordered);
	aszAdded.Kill();
	aiGone.Kill();

	aszDeclared.Init();
	for (i = 0; i < psPlan->asIncludes.NumElements(); i++)
	{
		psUse = psPlan->asUses.Get(i);
		if (((psUse->iWhat == IDE_INCLUDE_REMOVED) || (psUse->iWhat == IDE_INCLUDE_FORWARD)) && !(bOrdered && (i >= uiFirst) && (i <= uiLast)))
		{
			pcEdits->Replace(psPlan->asIncludes.Get(i)->uiLineStart, psPlan->asIncludes.Get(i)->uiLineEnd, "");
		}
		for (j = 0; (psUse->iWhat == IDE_INCLUDE_FORWARD) && (j < psUse->aszClasses.NumElements()); j++)
		{
			aszDeclared.AddIfUnique(psUse->aszClasses.GetText(j));
		}
	}
	for (i = 0; i < psPlan->aszDeclared.NumElements(); i++)
	{
		aszDeclared.AddIfUnique(psPlan->aszDeclared.GetText(i));
	}

	uiPlace = FindIDEIncludePlace(&psPlan->asIncludes, szText);
	szAdded.Init();
	for (i = 0; !bOrdered && (i < psPlan->asAdded.NumElements()); i++)
	{
		szName.Init();
		pcModel->MakeIncludeName(psPlan->szFileName.Text(), psPlan->asAdded.Get(i)->szHeader.Text(), &szName);
		szAdded.Append("#include \"")->Append(szName)->Append("\"\n");
		szName.Kill();
	}
	if (aszDeclared.NumElements() > 0)
	{
		//The forward declarations the text has after its #includes, if any: these go before them.
		//(A class or struct line with no ; after it, as when mid-edit, isn't one.)
		uiAfter = SkipIDEWhiteSpace(szText, uiPlace);
		szSemicolon = strchr(&szText[uiAfter], ';');
		szLineEnd = strchr(&szText[uiAfter], '\n');
		if ((IsIDELineOf(szText, uiAfter, "class", &uiWord) || IsIDELineOf(szText, uiAfter, "struct", &uiWord)) && (szSemicolon != NULL) && ((szLineEnd == NULL) || (szSemicolon < szLineEnd)) &&
			(memchr(&szText[uiAfter], '{', (size)(szSemicolon - &szText[uiAfter])) == NULL))
		{
			if (!szAdded.Empty())
			{
				if ((uiPlace > 0) && (szText[uiPlace - 1] != '\n'))
				{
					szAdded.Insert(0, '\n');
				}
				pcEdits->Insert(uiPlace, szAdded.Text());
				szAdded.Clear();
			}
			uiPlace = uiAfter;
		}
		else
		{
			szAdded.Append("\n\n");
		}
		for (i = 0; i < aszDeclared.NumElements(); i++)
		{
			szAdded.Append(aszDeclared.GetText(i))->Append('\n');
		}
	}
	if (!szAdded.Empty())
	{
		if ((uiPlace > 0) && (szText[uiPlace - 1] != '\n'))
		{
			//After a last line with no line end: on a line of its own, not joined to it.
			szAdded.Insert(0, '\n');
		}
		pcEdits->Insert(uiPlace, szAdded.Text());
	}
	szAdded.Kill();
	aszDeclared.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The #includes a file that depended on the header's is given
// (AddIncludes): the edits of its text.  False if it is given none.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEIncludes::MakeDependantEdits(SIDEIncludePlan* psPlan, const char* szFileName, const char* szText, CIDETextEdits* pcEdits)
{
	SIDEIncludeDependant*	psDependant;
	CArrayChars				aszHeaders;
	size					i;
	bool					bAdded;

	aszHeaders.Init();
	for (i = 0; i < psPlan->asDependants.NumElements(); i++)
	{
		psDependant = psPlan->asDependants.Get(i);
		if (StringInsensitiveCompare(psDependant->szFile.Text(), szFileName) == 0)
		{
			aszHeaders.AddIfUnique(psDependant->szHeader.Text());
		}
	}
	bAdded = AddIncludes(szFileName, szText, &aszHeaders, pcEdits);
	aszHeaders.Kill();
	return bAdded;
}


//////////////////////////////////////////////////////////////////////////
//
// A file given a <> #include of each of paszNames ("string.h"), after its
// last one, or before its first #include if it has none, as an edit of its
// text.  False if there are none to add.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEIncludes::AddSystemIncludes(const char* szFileName, const char* szText, CArrayChars* paszNames, CIDETextEdits* pcEdits)
{
	CArrayWorkspaceIncludes	asIncludes;
	SWorkspaceInclude*		psInclude;
	CChars					szAdded;
	size					uiPlace;
	size					i;
	bool					bPlaced;

	if (paszNames->NumElements() == 0)
	{
		return false;
	}
	asIncludes.Init();
	mpcContent->GetCodeModel()->FindIncludesIn(szFileName, szText, &asIncludes);
	uiPlace = FindIDEIncludePlace(&asIncludes, szText);
	bPlaced = false;
	for (i = 0; i < asIncludes.NumElements(); i++)
	{
		psInclude = asIncludes.Get(i);
		if (!psInclude->bConditional && !psInclude->bText && (psInclude->bSystem || !bPlaced))
		{
			uiPlace = psInclude->bSystem ? psInclude->uiLineEnd : psInclude->uiLineStart;
			if (!psInclude->bSystem)
			{
				//Above the comment that keeps it, if there is one.
				CIncludeHygiene::IsKept(szText, psInclude->uiLineStart, &uiPlace);
			}
			bPlaced = true;
		}
	}
	szAdded.Init();
	for (i = 0; i < paszNames->NumElements(); i++)
	{
		szAdded.Append("#include <")->Append(paszNames->GetText(i))->Append(">\n");
	}
	pcEdits->Insert(uiPlace, szAdded.Text());
	szAdded.Kill();
	KillWorkspaceIncludes(&asIncludes);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A file given an #include of each of the headers it hasn't one of, each
// after the last of its own that it would come after (MakeOrderedEdits;
// its own stay in their order), as edits of its text.  False if it has
// them all.  Inline Function's too, for what a body names in the files it
// goes into.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEIncludes::AddIncludes(const char* szFileName, const char* szText, CArrayChars* paszHeaders, CIDETextEdits* pcEdits)
{
	CIDECodeModel*			pcModel;
	CArrayWorkspaceIncludes	asIncludes;
	CArrayChars				aszAdded;
	CChars					szAdded;
	CChars					szName;
	size					uiFirst;
	size					uiLast;
	size					i;
	size					j;
	bool					bHas;
	bool					bReordered;

	pcModel = mpcContent->GetCodeModel();
	asIncludes.Init();
	pcModel->FindIncludesIn(szFileName, szText, &asIncludes);
	aszAdded.Init();
	szAdded.Init();
	for (i = 0; i < paszHeaders->NumElements(); i++)
	{
		bHas = false;
		for (j = 0; (j < asIncludes.NumElements()) && !bHas; j++)
		{
			bHas = !asIncludes.Get(j)->bConditional && (StringInsensitiveCompare(asIncludes.Get(j)->szFileName.Text(), paszHeaders->GetText(i)) == 0);
		}
		if (!bHas)
		{
			szName.Init();
			pcModel->MakeIncludeName(szFileName, paszHeaders->GetText(i), &szName);
			szAdded.Append("#include \"")->Append(szName)->Append("\"\n");
			szName.Kill();
			aszAdded.Add(paszHeaders->GetText(i));
		}
	}
	bHas = !szAdded.Empty();
	if (bHas && !MakeOrderedEdits(szFileName, szText, &asIncludes, NULL, &aszAdded, false, pcEdits, &uiFirst, &uiLast, &bReordered))
	{
		pcEdits->Insert(FindIDEIncludePlace(&asIncludes, szText), szAdded.Text());
	}
	aszAdded.Kill();
	szAdded.Kill();
	KillWorkspaceIncludes(&asIncludes);
	return bHas;
}


//////////////////////////////////////////////////////////////////////////
//
// The errors a file's check has (its parse's too), as keys
// (CIDERefactorUnit::FindErrorKeys), with szText as its text (as it is, if
// NULL) and szUnitText as its unit's, and each of paszHeaderFiles with
// its text of paszHeaderTexts.
//
//////////////////////////////////////////////////////////////////////////
void CIDEIncludes::FindErrors(const char* szFileName, char* szText, const char* szUnit, char* szUnitText, CArrayChars* paszDest, CArrayChars* paszHeaderFiles, CArrayChars* paszHeaderTexts)
{
	FindIDETrialErrors(mpcContent->GetCodeModel(), &mpcContent->GetDocuments(), szFileName, szText, szUnit, szUnitText, paszDest, paszHeaderFiles, paszHeaderTexts);
}


//////////////////////////////////////////////////////////////////////////
//
// The plan's dependants as it would leave them: each file that is given
// an #include, and its text with it (MakeDependantEdits).  A unit the
// plan is tried in includes some of them, and compiles only if they have
// their #includes too: a trial that gave only the unit its own would
// fail on the headers', and the #include would be kept for nothing.
//
//////////////////////////////////////////////////////////////////////////
void CIDEIncludes::MakeDependantTexts(SIDEIncludePlan* psPlan, CArrayChars* paszFiles, CArrayChars* paszTexts)
{
	CIDETextEdits	cEdits;
	CTextFile		cFile;
	CChars			szNew;
	const char*		szFile;
	const char*		szText;
	size			uiLength;
	size			i;

	for (i = 0; i < psPlan->asDependants.NumElements(); i++)
	{
		szFile = psPlan->asDependants.Get(i)->szFile.Text();
		if (paszFiles->GetIndex(szFile) != ARRAY_ELEMENT_NOT_FOUND)
		{
			continue;
		}
		cFile.Init();
		if (mpcContent->GetDocuments()->GetFileText(szFile, &cFile, &szText, &uiLength))
		{
			cEdits.Init();
			if (MakeDependantEdits(psPlan, szFile, szText, &cEdits))
			{
				szNew.Init();
				cEdits.ApplyTo(szText, &szNew);
				paszFiles->Add(szFile);
				paszTexts->Add(szNew.Text());
				szNew.Kill();
			}
			cEdits.Kill();
		}
		cFile.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The errors the file's check would have with the plan done (the file's
// text, and its unit's if the unit is given an #include), as keys.
//
//////////////////////////////////////////////////////////////////////////
void CIDEIncludes::FindPlanErrors(SIDEIncludePlan* psPlan, const char* szText, CArrayChars* paszDest)
{
	CIDECodeModel*	pcModel;
	CIDETextEdits	cEdits;
	CIDETextEdits	cUnitEdits;
	CTextFile		cFile;
	CChars			szNew;
	CChars			szUnitNew;
	CChars			szUnit;
	CArrayChars		aszFiles;
	CArrayChars		aszTexts;
	const char*		szUnitText;
	size			uiLength;
	size			uiProject;
	bool			bUnit;

	pcModel = mpcContent->GetCodeModel();
	cEdits.Init();
	MakeEdits(psPlan, szText, &cEdits);
	szNew.Init();
	cEdits.ApplyTo(szText, &szNew);
	cEdits.Kill();
	aszFiles.Init();
	aszTexts.Init();
	MakeDependantTexts(psPlan, &aszFiles, &aszTexts);

	szUnit.Init();
	szUnitNew.Init();
	bUnit = false;
	if (pcModel->GetIncluder(psPlan->szFileName.Text(), &uiProject, &szUnit) && (StringInsensitiveCompare(szUnit.Text(), psPlan->szFileName.Text()) != 0))
	{
		cFile.Init();
		if (mpcContent->GetDocuments()->GetFileText(szUnit.Text(), &cFile, &szUnitText, &uiLength))
		{
			cUnitEdits.Init();
			bUnit = MakeDependantEdits(psPlan, szUnit.Text(), szUnitText, &cUnitEdits);
			if (bUnit)
			{
				cUnitEdits.ApplyTo(szUnitText, &szUnitNew);
			}
			cUnitEdits.Kill();
		}
		cFile.Kill();
	}
	FindErrors(psPlan->szFileName.Text(), szNew.Text(), szUnit.Text(), bUnit ? szUnitNew.Text() : NULL, paszDest, &aszFiles, &aszTexts);
	aszTexts.Kill();
	aszFiles.Kill();
	szUnitNew.Kill();
	szUnit.Kill();
	szNew.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the file's check with the plan done has an error it hasn't as
// it is (not more errors, an error more).
//
//////////////////////////////////////////////////////////////////////////
bool CIDEIncludes::IsFileWorse(SIDEIncludePlan* psPlan, const char* szText)
{
	CArrayChars	aszErrors;
	bool		bWorse;

	aszErrors.Init();
	FindPlanErrors(psPlan, szText, &aszErrors);
	bWorse = HasIDENewErrors(&psPlan->aszErrors, &aszErrors);
	aszErrors.Kill();
	return bWorse;
}


//////////////////////////////////////////////////////////////////////////
//
// The units a header's change is checked in besides the one that indexed
// it, which FindPlanErrors checks: those that
// #include it, directly or through other headers, the nearest first and
// its own project's before others' at each step, as many as Settings'
// Refactoring page says (0: all of them); and every dependant that is a
// unit, whatever that says.
//
//////////////////////////////////////////////////////////////////////////
void CIDEIncludes::FindUnitsChecked(SIDEIncludePlan* psPlan)
{
	CIDECodeModel*	pcModel;
	CIncludeGraph	cGraph;
	CArrayInt		aiTo;			//Each #include of the projects' files: the file it finds,
	CArrayInt		aiFrom;			//and the file that writes it.
	CArrayInt		aiSeen;
	CArrayInt		aiLevel;
	CArrayInt		aiNextLevel;
	CArrayChars		aszOwn;
	CArrayChars		aszOthers;
	CArrayChars*	paszFound;
	CChars			szIndexed;
	const char*		szFile;
	size			uiProject;
	size			uiIndexedProject;
	size			i;
	size			j;
	size			k;
	int				iFrom;
	bool			bFull;

	ClearRecords(&psPlan->asUnits);
	psPlan->szBroken.Clear();
	psPlan->uiUnitsReaching = 0;
	psPlan->uiUnitsWalked = 0;
	if (FindSourceFileKind(psPlan->szFileName.Text()) != SFK_Header)
	{
		return;
	}
	pcModel = mpcContent->GetCodeModel();
	szIndexed.Init();
	pcModel->GetIncluder(psPlan->szFileName.Text(), &uiIndexedProject, &szIndexed);

	//Which file #includes which, read once for all the projects' files.
	cGraph.Init(pcModel, &mpcContent->GetDocuments());
	aiTo.Init();
	aiFrom.Init();
	for (i = 0; i < pcModel->NumProjectFiles(); i++)
	{
		szFile = pcModel->GetProjectFile(i);
		if (FindSourceFileKind(szFile) == SFK_Other)
		{
			continue;
		}
		iFrom = cGraph.Get(szFile);
		for (j = 0; j < cGraph.NumIncludes(iFrom); j++)
		{
			aiTo.Add(cGraph.GetInclude(iFrom, j));
			aiFrom.Add(iFrom);
		}
	}

	//Out from the header a step at a time.
	uiProject = pcModel->FindProjectOfFile(psPlan->szFileName.Text());
	aiSeen.Init();
	aiLevel.Init();
	aiNextLevel.Init();
	aiLevel.Add(cGraph.Get(psPlan->szFileName.Text()));
	aiSeen.Add(aiLevel.GetValue(0));
	bFull = false;
	while (aiLevel.NumElements() > 0)
	{
		aszOwn.Init();
		aszOthers.Init();
		aiNextLevel.ReInit();
		for (i = 0; i < aiLevel.NumElements(); i++)
		{
			for (k = 0; k < aiTo.NumElements(); k++)
			{
				if ((aiTo.GetValue(k) != aiLevel.GetValue(i)) || (aiSeen.Find(aiFrom.GetValue(k)) != ARRAY_ELEMENT_NOT_FOUND))
				{
					continue;
				}
				aiSeen.Add(aiFrom.GetValue(k));
				aiNextLevel.Add(aiFrom.GetValue(k));
				szFile = cGraph.GetFileName(aiFrom.GetValue(k));
				if (IsSourceUnitFile(szFile) && (StringInsensitiveCompare(szFile, szIndexed.Text()) != 0))
				{
					paszFound = (pcModel->FindProjectOfFile(szFile) == uiProject) ? &aszOwn : &aszOthers;
					paszFound->Add(szFile);
				}
			}
		}
		//Past the limit the walk goes on, counting the units it doesn't check, for the status.
		for (i = 0; i < aszOwn.NumElements() + aszOthers.NumElements(); i++)
		{
			psPlan->uiUnitsReaching++;
			bFull = (muiUnitsChecked != 0) && (psPlan->asUnits.NumElements() >= muiUnitsChecked);
			if (!bFull)
			{
				psPlan->asUnits.Add()->Init((i < aszOwn.NumElements()) ? aszOwn.GetText(i) : aszOthers.GetText(i - aszOwn.NumElements()));
			}
		}
		psPlan->uiUnitsWalked = psPlan->asUnits.NumElements();
		aszOthers.Kill();
		aszOwn.Kill();
		aiLevel.ReInit();
		for (i = 0; i < aiNextLevel.NumElements(); i++)
		{
			aiLevel.Add(aiNextLevel.GetValue(i));
		}
	}
	for (i = 0; i < psPlan->asDependants.NumElements(); i++)
	{
		szFile = psPlan->asDependants.Get(i)->szFile.Text();
		if (IsSourceUnitFile(szFile) && (StringInsensitiveCompare(szFile, szIndexed.Text()) != 0) && !FindIDEIncludeUnit(&psPlan->asUnits, szFile))
		{
			psPlan->asUnits.Add()->Init(szFile);
		}
	}
	aiNextLevel.Kill();
	aiLevel.Kill();
	aiSeen.Kill();
	aiFrom.Kill();
	aiTo.Kill();
	cGraph.Kill();
	szIndexed.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Lines kept as one text ("" for none), and back.
//
//////////////////////////////////////////////////////////////////////////
static void JoinIDELines(CArrayChars* paszLines, CChars* pszDest)
{
	size	i;

	pszDest->Clear();
	for (i = 0; i < paszLines->NumElements(); i++)
	{
		pszDest->Append(paszLines->GetText(i))->Append('\n');
	}
}


static void SplitIDELines(const char* szText, CArrayChars* paszDest)
{
	const char*	szLine;
	const char*	szEnd;

	for (szLine = szText; *szLine; szLine = szEnd + 1)
	{
		szEnd = strchr(szLine, '\n');
		if (!szEnd)
		{
			paszDest->Add(szLine);
			return;
		}
		paszDest->Add(szLine, 0, szEnd - szLine);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the plan done leaves an error there isn't (errors compared, not
// counted): in the file's check (IsFileWorse), or in one of the units a
// header's change is checked in (FindUnitsChecked), each given its own
// #include if it is a dependant.  A unit's errors as it is are found only
// when it has some with the plan done.  szBroken is the unit that had an
// error more, if it was one of those.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEIncludes::IsPlanWorse(SIDEIncludePlan* psPlan, const char* szText)
{
	CIDECodeModel*		pcModel;
	CIDETextEdits		cEdits;
	CIDETextEdits		cUnitEdits;
	CTextFile			cFile;
	CChars				szNew;
	CChars				szUnitNew;
	CChars				szOld;
	const char*			szUnit;
	const char*			szUnitText;
	CArrayChars			aszErrors;
	CArrayChars			aszBefore;
	CArrayChars			aszFiles;
	CArrayChars			aszTexts;
	SIDEIncludeUnit*	psUnit;
	size				uiLength;
	size				i;
	bool				bWorse;
	bool				bEdited;

	psPlan->szBroken.Clear();
	if (IsFileWorse(psPlan, szText))
	{
		return true;
	}
	if (psPlan->asUnits.NumElements() == 0)
	{
		return false;
	}
	pcModel = mpcContent->GetCodeModel();
	cEdits.Init();
	MakeEdits(psPlan, szText, &cEdits);
	szNew.Init();
	cEdits.ApplyTo(szText, &szNew);
	cEdits.Kill();
	szOld.Init(szText);
	aszFiles.Init();
	aszTexts.Init();
	MakeDependantTexts(psPlan, &aszFiles, &aszTexts);
	bWorse = false;
	for (i = 0; (i < psPlan->asUnits.NumElements()) && !bWorse; i++)
	{
		psUnit = psPlan->asUnits.Get(i);
		szUnit = psUnit->szFile.Text();
		szUnitNew.Init();
		bEdited = false;
		cFile.Init();
		if (mpcContent->GetDocuments()->GetFileText(szUnit, &cFile, &szUnitText, &uiLength))
		{
			cUnitEdits.Init();
			bEdited = MakeDependantEdits(psPlan, szUnit, szUnitText, &cUnitEdits);
			if (bEdited)
			{
				cUnitEdits.ApplyTo(szUnitText, &szUnitNew);
			}
			cUnitEdits.Kill();
		}
		cFile.Kill();
		aszErrors.Init();
		FindIDEUnitTrialErrors(pcModel, &mpcContent->GetDocuments(), szUnit, bEdited ? szUnitNew.Text() : NULL, psPlan->szFileName.Text(), szNew.Text(), &aszErrors, &aszFiles, &aszTexts);
		if (aszErrors.NumElements() > 0)
		{
			aszBefore.Init();
			if (!psUnit->bFound)
			{
				FindIDEUnitTrialErrors(pcModel, &mpcContent->GetDocuments(), szUnit, NULL, psPlan->szFileName.Text(), szOld.Text(), &aszBefore);
				JoinIDELines(&aszBefore, &psUnit->szErrors);
				psUnit->bFound = true;
			}
			else
			{
				SplitIDELines(psUnit->szErrors.Text(), &aszBefore);
			}
			bWorse = HasIDENewErrors(&aszBefore, &aszErrors);
			if (bWorse)
			{
				psPlan->szBroken.Set(szUnit);
			}
			aszBefore.Kill();
		}
		aszErrors.Kill();
		szUnitNew.Kill();
	}
	aszTexts.Kill();
	aszFiles.Kill();
	szOld.Kill();
	szNew.Kill();
	return bWorse;
}


//////////////////////////////////////////////////////////////////////////
//
// The #includes the plan adds, each tried: one the
// file's check has an error with that it hasn't without is taken back
// (TestMap.cpp declares its own CMapIntInt, so MapIntInt.h's conflicts).
// Last first, each against the plan as the later ones left it.  Whether
// any was tried.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEIncludes::TakeBackAdditions(SIDEIncludePlan* psPlan, const char* szText)
{
	CArrayIDEIncludeHeaders	asAll;
	CArrayChars				aszWith;
	CArrayChars				aszWithout;
	CArrayInt				aiTaken;
	size					i;

	if (psPlan->asAdded.NumElements() == 0)
	{
		return false;
	}
	asAll.Init();
	CopyIDEIncludeHeaders(&asAll, &psPlan->asAdded, NULL);
	aiTaken.Init();
	for (i = 0; i < asAll.NumElements(); i++)
	{
		aiTaken.Add(0);
	}
	aszWith.Init();
	FindPlanErrors(psPlan, szText, &aszWith);
	for (i = asAll.NumElements(); i > 0; i--)
	{
		//The plan without this one, and without those taken back already.
		aiTaken.SetValue(i - 1, 1);
		CopyIDEIncludeHeaders(&psPlan->asAdded, &asAll, &aiTaken);
		aszWithout.Init();
		FindPlanErrors(psPlan, szText, &aszWithout);
		if (HasIDENewErrors(&aszWithout, &aszWith))
		{
			AddIDEIncludeHeader(&psPlan->asNotAdded, asAll.Get(i - 1)->szHeader.Text(), "the file doesn't compile with it");
			aszWith.ReInit();
			aszWith.Copy(&aszWithout);
		}
		else
		{
			aiTaken.SetValue(i - 1, 0);
		}
		aszWithout.Kill();
	}
	CopyIDEIncludeHeaders(&psPlan->asAdded, &asAll, &aiTaken);
	aszWith.Kill();
	aiTaken.Kill();
	ClearRecords(&asAll);
	asAll.Kill();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Settings' Refactoring page: how many units a header's change is
// checked in (0 for all of them).
//
//////////////////////////////////////////////////////////////////////////
uint32 CIDEIncludes::GetUnitsChecked(void) const { return muiUnitsChecked; }
void CIDEIncludes::SetUnitsChecked(uint32 uiUnits) { muiUnitsChecked = uiUnits; mpcContent->GetSettings()->WriteSettings(); }


//////////////////////////////////////////////////////////////////////////
//
// Optimise #includes' part of how the IDE was left, in the settings'
// file (see CIDESettings): <OptimiseIncludes UnitsChecked="20"/>.  One
// the file doesn't say stays as it is.
//
//////////////////////////////////////////////////////////////////////////
void CIDEIncludes::ReadSettings(CMarkupTag* pcSettings)
{
	CMarkupTag*	pcTag;
	char*		szValue;
	int			iValue;

	pcTag = pcSettings->GetTag(IDE_INCLUDES_SETTINGS_TAG);
	szValue = pcTag ? pcTag->GetStringAttribute(IDE_INCLUDES_UNITS_ATTRIBUTE) : NULL;
	if (szValue != NULL)
	{
		iValue = atoi(szValue);
		muiUnitsChecked = (iValue >= 0) ? (uint32)iValue : IDE_INCLUDES_UNITS_CHECKED;
	}
}


void CIDEIncludes::WriteSettings(CXMLWriter* pcWriter)
{
	pcWriter->Begin(IDE_INCLUDES_SETTINGS_TAG);
	pcWriter->Attribute(IDE_INCLUDES_UNITS_ATTRIBUTE, (int32)muiUnitsChecked);
	pcWriter->End();
}


//////////////////////////////////////////////////////////////////////////
//
// The plan done, as one undo.  The file is checked as it would be first:
// if it would have an error it hasn't, the #includes that go are tried
// one at a time, and those it has a new error without are kept.  Then
// its #includes are put in order, unless it would have a new error so.  Where other files are given #includes, what each is given is
// shown first (not to a script, which gives pszStatus), and Cancel
// changes nothing.  False if there was nothing to do.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEIncludes::Optimise(SIDEIncludePlan* psPlan, CChars* pszStatus)
{
	CIDEFileEdits			cFiles;
	CIDETextEdits			cTrial;
	CArrayInt				aiWhats;
	CArrayInt				aiMade;
	CArrayChars				aszBroken;
	CArrayChars				aszEdited;
	CArrayChars				aszAsked;
	CArrayChars				aszNeeded;
	SIDEIncludeUse*			psUse;
	SIDEIncludeDependant*	psDependant;
	CChars					szMessage;
	CChars					szName;
	CChars					szLine;
	const char*				szText;
	const char*				szOther;
	const char*				szDependant;
	size					uiRemoved;
	size					uiForward;
	size					uiNeeded;
	size					uiParts;
	size					i;
	bool					bResult;
	bool					bTried;
	bool					bUnordered;
	bool					bReordered;
	bool					bCancelled;
	bool					bOverlap;

	cFiles.Init(mpcContent);
	szText = cFiles.GetText(psPlan->szFileName.Text());
	psPlan->bOrder = false;
	uiRemoved = 0;
	for (i = 0; i < psPlan->asUses.NumElements(); i++)
	{
		psUse = psPlan->asUses.Get(i);
		uiRemoved += ((psUse->iWhat == IDE_INCLUDE_REMOVED) || (psUse->iWhat == IDE_INCLUDE_FORWARD)) ? 1 : 0;
	}
	if (szText && (uiRemoved > 0))
	{
		FindUnitsChecked(psPlan);
	}
	//The #includes kept here that the plan had go (not those it found needed itself: FindWholeClasses).
	aiMade.Init();
	for (i = 0; i < psPlan->asUses.NumElements(); i++)
	{
		aiMade.Add(0);
	}
	if (szText && (uiRemoved > 0) && IsPlanWorse(psPlan, szText))
	{
		//Each alone; then those that could go alone, together.
		aiWhats.Init();
		aszBroken.Init();
		for (i = 0; i < psPlan->asUses.NumElements(); i++)
		{
			aszBroken.Add("");
			aiWhats.Add(psPlan->asUses.Get(i)->iWhat);
			if ((aiWhats.GetValue(i) == IDE_INCLUDE_REMOVED) || (aiWhats.GetValue(i) == IDE_INCLUDE_FORWARD))
			{
				psPlan->asUses.Get(i)->iWhat = IDE_INCLUDE_KEPT;
			}
		}
		for (i = 0; i < psPlan->asUses.NumElements(); i++)
		{
			if ((aiWhats.GetValue(i) != IDE_INCLUDE_REMOVED) && (aiWhats.GetValue(i) != IDE_INCLUDE_FORWARD))
			{
				continue;
			}
			psPlan->asUses.Get(i)->iWhat = aiWhats.GetValue(i);
			FindDependants(psPlan);
			if (IsPlanWorse(psPlan, szText))
			{
				aiWhats.SetValue(i, IDE_INCLUDE_NEEDED);
				aiMade.SetValue(i, 1);
				aszBroken.Get(i)->Set(psPlan->szBroken);
			}
			psPlan->asUses.Get(i)->iWhat = IDE_INCLUDE_KEPT;
		}
		for (i = 0; i < psPlan->asUses.NumElements(); i++)
		{
			if (psPlan->asUses.Get(i)->szWhy.StartsWith("it brings <"))
			{
				continue;
			}
			psPlan->asUses.Get(i)->iWhat = aiWhats.GetValue(i);
		}
		FindDependants(psPlan);
		if (IsPlanWorse(psPlan, szText))
		{
			for (i = 0; i < psPlan->asUses.NumElements(); i++)
			{
				psUse = psPlan->asUses.Get(i);
				if ((psUse->iWhat == IDE_INCLUDE_REMOVED) || (psUse->iWhat == IDE_INCLUDE_FORWARD))
				{
					psUse->iWhat = IDE_INCLUDE_NEEDED;
					aiMade.SetValue(i, 1);
					aszBroken.Get(i)->Set(psPlan->szBroken);
				}
			}
			FindDependants(psPlan);
		}
		for (i = 0; i < psPlan->asUses.NumElements(); i++)
		{
			if (aiMade.GetValue(i))
			{
				if (aszBroken.Get(i)->Empty())
				{
					psPlan->asUses.Get(i)->szWhy.Set("the file doesn't compile without it");
				}
				else
				{
					psPlan->asUses.Get(i)->szWhy.Set(FindPathFileName(aszBroken.GetText(i)));
					psPlan->asUses.Get(i)->szWhy.Append(", which #includes this file, doesn't compile without it");
				}
			}
		}
		aszBroken.Kill();
		aiWhats.Kill();
	}

	//Each #include the plan adds that brings an error is taken back.
	bTried = (uiRemoved > 0);
	if (szText && TakeBackAdditions(psPlan, szText))
	{
		bTried = true;
	}

	//In order, unless the file has a new error that way (test data and an exported header are left as they are).
	bUnordered = false;
	if (szText && !psPlan->bTestData && !psPlan->bExported)
	{
		psPlan->bOrder = true;
		cTrial.Init();
		MakeEdits(psPlan, szText, &cTrial);
		cTrial.Kill();
		if (psPlan->bReordered)
		{
			bTried = true;
			if (IsPlanWorse(psPlan, szText))
			{
				psPlan->bOrder = false;
				psPlan->bReordered = false;
				bUnordered = true;
			}
		}
	}
	bReordered = psPlan->bReordered;
	if (szText && bTried && (FindSourceFileKind(psPlan->szFileName.Text()) == SFK_Header))
	{
		//The checks gave the code model the header's text as it would be.
		mpcContent->GetCodeModel()->SetHeaderText(psPlan->szFileName.Text(), szText);
	}

	uiRemoved = 0;
	uiForward = 0;
	uiNeeded = 0;
	for (i = 0; i < psPlan->asUses.NumElements(); i++)
	{
		psUse = psPlan->asUses.Get(i);
		uiRemoved += (psUse->iWhat == IDE_INCLUDE_REMOVED) ? 1 : 0;
		uiForward += (psUse->iWhat == IDE_INCLUDE_FORWARD) ? 1 : 0;
		uiNeeded += aiMade.GetValue(i) ? 1 : 0;
	}
	if (szText && !psPlan->bTestData && !psPlan->bExported)
	{
		//What the file needs though it names nothing of it, kept for IncludeHygiene.
		aszNeeded.Init();
		for (i = 0; i < psPlan->asUses.NumElements(); i++)
		{
			psUse = psPlan->asUses.Get(i);
			if ((aiMade.GetValue(i) || psUse->szWhy.StartsWith("it brings <")) && (psUse->szWritten.Length() > 2))
			{
				szName.Init(psUse->szWritten.Text(), 1, psUse->szWritten.Length() - 1);
				aszNeeded.Add(szName.Text());
				szName.Kill();
			}
		}
		mpcContent->GetCodeModel()->SetNeededIncludes(psPlan->szFileName.Text(), &aszNeeded);
		aszNeeded.Kill();
	}
	bResult = szText && ((uiRemoved + uiForward + psPlan->asAdded.NumElements() + psPlan->aszDeclared.NumElements() + (bReordered ? 1 : 0)) > 0);
	bCancelled = false;
	bOverlap = false;
	aszEdited.Init();
	if (bResult)
	{
		MakeEdits(psPlan, szText, cFiles.GetEdits(psPlan->szFileName.Text()));
		for (i = 0; i < psPlan->asDependants.NumElements(); i++)
		{
			szDependant = psPlan->asDependants.Get(i)->szFile.Text();
			if (aszEdited.GetIndex(szDependant) != ARRAY_ELEMENT_NOT_FOUND)
			{
				continue;
			}
			szOther = cFiles.GetText(szDependant);
			if (szOther && MakeDependantEdits(psPlan, szDependant, szOther, cFiles.GetEdits(szDependant)))
			{
				aszEdited.Add(szDependant);
			}
		}
		if (!pszStatus && (aszEdited.NumElements() > 0))
		{
			//Other files than the one asked about: what each is given, first.
			aszAsked.Init();
			for (i = 0; i < psPlan->asDependants.NumElements(); i++)
			{
				psDependant = psPlan->asDependants.Get(i);
				if (aszEdited.GetIndex(psDependant->szFile.Text()) != ARRAY_ELEMENT_NOT_FOUND)
				{
					szName.Init();
					mpcContent->GetCodeModel()->MakeIncludeName(psDependant->szFile.Text(), psDependant->szHeader.Text(), &szName);
					szLine.Init(FindPathFileName(psDependant->szFile.Text()));
					szLine.Append(" is given #include \"")->Append(szName)->Append("\": it got a name through an #include that goes.");
					aszAsked.AddIfUnique(szLine.Text());
					szLine.Kill();
					szName.Kill();
				}
			}
			bCancelled = !mpcContent->GetConflicts()->ShowConflicts(&aszAsked);
			bResult = !bCancelled;
			aszAsked.Kill();
		}
		if (bResult && !cFiles.Apply())
		{
			bOverlap = true;
			bResult = false;
		}
	}

	szMessage.Init();
	if (bOverlap)
	{
		szMessage.Append("Can't optimise the #includes of ")->Append(FindPathFileName(psPlan->szFileName.Text()))->Append(": ")->Append(IDE_EDITS_OVERLAP);
	}
	else if (bCancelled)
	{
		szMessage.Append("The #includes of ")->Append(FindPathFileName(psPlan->szFileName.Text()))->Append(" are left as they were");
	}
	else if (bResult)
	{
		szMessage.Append("Optimised the #includes of ")->Append(FindPathFileName(psPlan->szFileName.Text()))->Append(": ");
		uiParts = 0;
		if (uiRemoved > 0)
		{
			szMessage.Append((uint32)uiRemoved)->Append(" removed");
			uiParts++;
		}
		if (uiForward > 0)
		{
			AppendIDECount(szMessage.Append((uiParts > 0) ? ", " : ""), uiForward, " made a forward declaration", " made forward declarations");
			uiParts++;
		}
		if (psPlan->asAdded.NumElements() > 0)
		{
			szMessage.Append((uiParts > 0) ? ", " : "")->Append((uint32)psPlan->asAdded.NumElements())->Append(" added");
			uiParts++;
		}
		if (psPlan->aszDeclared.NumElements() > 0)
		{
			AppendIDECount(szMessage.Append((uiParts > 0) ? ", " : ""), psPlan->aszDeclared.NumElements(), " forward declaration added", " forward declarations added");
			uiParts++;
		}
		if (bReordered)
		{
			szMessage.Append((uiParts > 0) ? ", " : "")->Append("put in order");
		}
		if (aszEdited.NumElements() > 0)
		{
			AppendIDECount(szMessage.Append("; "), aszEdited.NumElements(), " file that got a name through it given its own #include", " files that got names through it given their own #includes");
		}
	}
	else if (psPlan->bTestData)
	{
		szMessage.Append("The #includes of ")->Append(FindPathFileName(psPlan->szFileName.Text()))->Append(" are left as they are: it is its solution's test data (its .hcp65solution says)");
	}
	else if (psPlan->bExported)
	{
		szMessage.Append("The #includes of ")->Append(FindPathFileName(psPlan->szFileName.Text()))->Append(" are left as they are: it is an exported header (its .hcp65solution says)");
	}
	else
	{
		szMessage.Append("The #includes of ")->Append(FindPathFileName(psPlan->szFileName.Text()))->Append(" are as they should be");
	}
	if (bUnordered)
	{
		szMessage.Append("; left in the order they are: the file doesn't compile with them in order (a header needs another before it)");
	}
	if (psPlan->uiUnitsReaching > psPlan->uiUnitsWalked)
	{
		szMessage.Append("; checked in ")->Append((uint32)psPlan->uiUnitsWalked)->Append(" of ")->Append((uint32)psPlan->uiUnitsReaching)->Append(" files that #include it (Settings, Refactoring)");
	}
	for (i = 0; i < psPlan->asNotAdded.NumElements(); i++)
	{
		szMessage.Append("; not given #include of ")->Append(FindPathFileName(psPlan->asNotAdded.Get(i)->szHeader.Text()))->Append(": ")->Append(psPlan->asNotAdded.Get(i)->szWhy);
	}
	if (uiNeeded > 0)
	{
		szMessage.Append("; ")->Append((uint32)uiNeeded)->Append(" kept that nothing named here comes from: ");
		for (i = 0; i < psPlan->asUses.NumElements(); i++)
		{
			if ((uiNeeded == 1) && aiMade.GetValue(i))
			{
				szMessage.Append(psPlan->asUses.Get(i)->szWhy);
			}
		}
		if (uiNeeded > 1)
		{
			szMessage.Append("the file, or one that #includes it, doesn't compile without them");
		}
	}
	szMessage.Append('.');
	mpcContent->ShowStatus(szMessage.Text(), pszStatus);
	szMessage.Kill();
	aszEdited.Kill();
	aiMade.Kill();
	cFiles.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// What was found, for the checks.
//
//////////////////////////////////////////////////////////////////////////
char* CIDEIncludes::PrintPlan(SIDEIncludePlan* psPlan, CChars* pszDest)
{
	CIDECodeModel*		pcModel;
	SWorkspaceInclude*	psInclude;
	SIDEIncludeUse*		psUse;
	CChars				szName;
	size				i;
	size				j;

	pcModel = mpcContent->GetCodeModel();
	pszDest->Append("Optimise #includes: ")->Append(FindPathFileName(psPlan->szFileName.Text()))->AppendNewLine();
	{
		for (i = 0; i < psPlan->asIncludes.NumElements(); i++)
		{
			psInclude = psPlan->asIncludes.Get(i);
			psUse = psPlan->asUses.Get(i);
			pszDest->Append("  ")->Append(psUse->szWritten);
			pszDest->Append(" (line ")->Append((int32)(psInclude->iLine + 1))->Append("): ");
			//noinspection DuplicatedCode: a switch that writes a word for each kind, as others do for other kinds.
			switch (psUse->iWhat)
			{
			case IDE_INCLUDE_KEPT:
				pszDest->Append("kept, ");
				break;
			case IDE_INCLUDE_LEFT:
				pszDest->Append("left, ");
				break;
			case IDE_INCLUDE_REMOVED:
				pszDest->Append("removed, ");
				break;
			case IDE_INCLUDE_NEEDED:
				pszDest->Append("needed, ");
				break;
			default:
				pszDest->Append("a forward declaration");
				for (j = 0; j < psUse->aszClasses.NumElements(); j++)
				{
					pszDest->Append((j == 0) ? ": " : " ")->Append(psUse->aszClasses.GetText(j));
				}
				break;
			}
			pszDest->Append(psUse->szWhy)->AppendNewLine();
		}
	}
	for (i = 0; i < psPlan->asAdded.NumElements(); i++)
	{
		szName.Init();
		pcModel->MakeIncludeName(psPlan->szFileName.Text(), psPlan->asAdded.Get(i)->szHeader.Text(), &szName);
		pszDest->Append("  added: #include \"")->Append(szName)->Append("\", ")->Append(psPlan->asAdded.Get(i)->szWhy)->AppendNewLine();
		szName.Kill();
	}
	for (i = 0; i < psPlan->asNotAdded.NumElements(); i++)
	{
		szName.Init();
		pcModel->MakeIncludeName(psPlan->szFileName.Text(), psPlan->asNotAdded.Get(i)->szHeader.Text(), &szName);
		pszDest->Append("  not added: #include \"")->Append(szName)->Append("\", ")->Append(psPlan->asNotAdded.Get(i)->szWhy)->AppendNewLine();
		szName.Kill();
	}
	for (i = 0; i < psPlan->aszDeclared.NumElements(); i++)
	{
		pszDest->Append("  added: ")->Append(psPlan->aszDeclared.GetText(i))->AppendNewLine();
	}
	for (i = 0; i < psPlan->asDependants.NumElements(); i++)
	{
		szName.Init();
		pcModel->MakeIncludeName(psPlan->asDependants.Get(i)->szFile.Text(), psPlan->asDependants.Get(i)->szHeader.Text(), &szName);
		pszDest->Append("  ")->Append(FindPathFileName(psPlan->asDependants.Get(i)->szFile.Text()))->Append(" is given #include \"")->Append(szName)->Append("\"")->AppendNewLine();
		szName.Kill();
	}
	return pszDest->Text();
}
