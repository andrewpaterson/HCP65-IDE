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
#include "BaseLib/StringHelper.h"
#include "IDEContent.h"
#include "IDERefactorUnit.h"
#include "IDEScope.h"


//The scopes' names, by EIDEScope: as the settings keep them (without the spaces) and as they are shown.
static const char*	gaszIDEScopeNames[] = { "Solution", "Startup Solution", "Project", "Current File", "Open Files", "Directory", "This Class", "Uncommitted Files" };
static_assert(sizeof(gaszIDEScopeNames) / sizeof(const char*) == IS_Count, "Each EIDEScope needs its name in gaszIDEScopeNames.");


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEScope::Init(void)
{
	meScope = IS_Solution;
	muiProject = WORKSPACE_NO_PROJECT;
	muiSolution = MAX_SIZE;
	mszFile.Init();
	mszDirectory.Init();
	maszOpenFiles.Init();
	mszClass.Init();
	maszClassFiles.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEScope::Kill(void)
{
	maszClassFiles.Kill();
	mszClass.Kill();
	maszOpenFiles.Kill();
	mszDirectory.Kill();
	mszFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEScope::Copy(CIDEScope* pcSource)
{
	size	i;

	meScope = pcSource->meScope;
	muiProject = pcSource->muiProject;
	muiSolution = pcSource->muiSolution;
	mszFile.Set(pcSource->mszFile);
	mszDirectory.Set(pcSource->mszDirectory);
	maszOpenFiles.ReInit();
	for (i = 0; i < pcSource->maszOpenFiles.NumElements(); i++)
	{
		maszOpenFiles.Add(pcSource->maszOpenFiles.GetText(i));
	}
	mszClass.Set(pcSource->mszClass);
	maszClassFiles.ReInit();
	for (i = 0; i < pcSource->maszClassFiles.NumElements(); i++)
	{
		maszClassFiles.Add(pcSource->maszClassFiles.GetText(i));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The scope eScope as the IDE is now: the active file and its project,
// the startup solution, the files that are open, szDirectory (the one
// typed, for IS_Directory) and the class the caret is in.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScope::Capture(CIDEContent* pcContent, EIDEScope eScope, const char* szDirectory)
{
	Ptr<CIDEEditorTab>	pTab;
	CIDEDocuments*		pcDocuments;
	CChars				szClass;
	size				i;

	meScope = eScope;
	pcDocuments = &pcContent->GetDocuments();
	muiSolution = pcContent->GetWorkspace()->GetStartup();
	muiProject = WORKSPACE_NO_PROJECT;
	mszFile.Set("");
	pTab = pcDocuments->GetActiveTab();
	if (pTab.IsNotNull())
	{
		mszFile.Set(pTab->GetFileName());
		muiProject = pcContent->GetCodeModel()->FindProjectOfFile(pTab->GetFileName());
		if ((muiProject == WORKSPACE_NO_PROJECT) && (pTab->GetProject() < pcContent->GetWorkspace()->NumProjects()))
		{
			muiProject = pTab->GetProject();
		}
	}

	maszOpenFiles.ReInit();
	for (i = 0; i < pcDocuments->NumTabs(); i++)
	{
		maszOpenFiles.Add(pcDocuments->GetTab(i)->GetFileName());
	}

	mszDirectory.Set(szDirectory ? szDirectory : "");
	mszDirectory.StripWhitespace();
	while ((mszDirectory.Length() > 1) && IsPathSeparator(mszDirectory.Text()[mszDirectory.Length() - 1]))
	{
		mszDirectory.SetLength(mszDirectory.Length() - 1);
	}

	szClass.Init();
	FindIDECaretClass(pcContent, &szClass);
	SetClass(pcContent, szClass.Text());
	szClass.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// This Class's class, by its key (empty for none), and its files.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScope::SetClass(CIDEContent* pcContent, const char* szClass)
{
	mszClass.Set(szClass);
	maszClassFiles.ReInit();
	if (!mszClass.Empty())
	{
		pcContent->GetCodeModel()->FindClassFiles(mszClass.Text(), &maszClassFiles);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a file is in a directory or under it, whatever the case of
// their letters.  The directory has no separator at its end, unless it is
// only one.
//
//////////////////////////////////////////////////////////////////////////
static bool IsInIDEDirectory(const char* szDirectory, const char* szFileName)
{
	size	uiLength;
	size	i;

	uiLength = strlen(szDirectory);
	if ((uiLength == 0) || (strlen(szFileName) <= uiLength))
	{
		return false;
	}
	for (i = 0; i < uiLength; i++)
	{
		if (ToLower(szDirectory[i]) != ToLower(szFileName[i]))
		{
			return false;
		}
	}
	return IsPathSeparator(szFileName[uiLength]) || (uiLength == 1);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a file is in the scope.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEScope::Contains(CIDEContent* pcContent, const char* szFileName)
{
	EGitFileState	eState;
	size			uiProject;

	switch (meScope)
	{
	case IS_Solution:
		return true;
	case IS_StartupSolution:
		uiProject = pcContent->GetCodeModel()->FindProjectOfFile(szFileName);
		return (uiProject != WORKSPACE_NO_PROJECT) && (pcContent->GetWorkspace()->GetProject(uiProject)->uiSolution == muiSolution);
	case IS_Project:
		return (muiProject != WORKSPACE_NO_PROJECT) && (pcContent->GetCodeModel()->FindProjectOfFile(szFileName) == muiProject);
	case IS_CurrentFile:
		return !mszFile.Empty() && (StringInsensitiveCompare(mszFile.Text(), szFileName) == 0);
	case IS_OpenFiles:
		return maszOpenFiles.ContainsIgnoreCase(szFileName);
	case IS_Directory:
		return IsInIDEDirectory(mszDirectory.Text(), szFileName);
	case IS_ThisClass:
		return maszClassFiles.ContainsIgnoreCase(szFileName);
	case IS_Uncommitted:
		eState = pcContent->GetGitStatus()->GetGit()->GetFileState(szFileName);
		return (eState != GFS_Unmodified) && (eState != GFS_Ignored);
	default:
		return false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a place the index knows (a usage, a call) is in the scope: for
// This Class, whether the class it is in is the class or one inside it;
// for the others, whether its file is.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEScope::ContainsLocation(CIDEContent* pcContent, SIDELocation* psLocation)
{
	CChars	szProject;
	CChars	szClass;
	bool	bIn;

	if (meScope != IS_ThisClass)
	{
		return Contains(pcContent, psLocation->szFileName.Text());
	}
	if (mszClass.Empty())
	{
		return false;
	}
	pcContent->GetCodeModel()->GetUsageGroup(psLocation, &szProject, &szClass);
	bIn = szClass.Equals(mszClass) || (szClass.StartsWith(mszClass.Text()) && (szClass.Length() > mszClass.Length() + 2) && (szClass.GetChar(mszClass.Length()) == ':'));
	szClass.Kill();
	szProject.Kill();
	return bIn;
}


//////////////////////////////////////////////////////////////////////////
//
// The key of what an outline's entry declares (the symbol its name's last
// part names), and its kind.  False if the index hasn't it.
//
//////////////////////////////////////////////////////////////////////////
static bool GetIDEOutlineEntryKey(CIDEContent* pcContent, const char* szFileName, SIDEOutlineEntry* psEntry, CChars* pszKey, uint8* puiKind)
{
	if (psEntry->sName.iEndColumn <= 0)
	{
		return false;
	}
	pszKey->Clear();
	return pcContent->GetCodeModel()->GetSymbolAt(szFileName, psEntry->sName.iEndLine, psEntry->sName.iEndColumn - 1, pszKey, puiKind);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether what an outline's entry declares is the class szClass, or one
// of its members: a function's scope is the class.
//
//////////////////////////////////////////////////////////////////////////
static bool IsIDEEntryOfClass(CIDEContent* pcContent, const char* szFileName, SIDEOutlineEntry* psEntry, const char* szClass)
{
	CChars	szKey;
	CChars	szScope;
	CChars	szName;
	CChars	szParameters;
	uint8	uiKind;
	bool	bOf;

	szKey.Init();
	bOf = false;
	if (GetIDEOutlineEntryKey(pcContent, szFileName, psEntry, &szKey, &uiKind))
	{
		if (IsCPPClassKind(uiKind))
		{
			bOf = szKey.Equals(szClass);
		}
		else if (IsCPPFunctionKind(uiKind))
		{
			SplitIDESymbolKey(szKey.Text(), &szScope, &szName, &szParameters);
			bOf = szScope.Equals(szClass);
			szParameters.Kill();
			szName.Kill();
			szScope.Kill();
		}
	}
	szKey.Kill();
	return bOf;
}


//////////////////////////////////////////////////////////////////////////
//
// This Class's text in a file: its definition and its member functions'
// definitions, from a parse of the file as it is now, added to pasDest.
// False if the file can't be parsed.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEScope::FindClassRanges(CIDEContent* pcContent, const char* szFileName, CArrayCPPSyntaxRanges* pasDest)
{
	CIDERefactorUnit	cUnit;
	CIDEOutline			cOutline;
	SIDEOutlineEntry*	psEntry;
	size				i;
	bool				bParsed;

	if (mszClass.Empty())
	{
		return false;
	}
	cUnit.Init();
	cOutline.Init();
	bParsed = cUnit.Parse(pcContent->GetCodeModel(), &pcContent->GetDocuments(), szFileName, false);
	if (bParsed)
	{
		cOutline.Gather(cUnit.GetFile(), cUnit.GetTokeniser(), cUnit.GetTree());
		for (i = 0; i < cOutline.NumEntries(); i++)
		{
			psEntry = cOutline.Get(i);
			if (psEntry->bDefinition && ((psEntry->eKind == IOK_Class) || (psEntry->eKind == IOK_Function)) && IsIDEEntryOfClass(pcContent, szFileName, psEntry, mszClass.Text()))
			{
				pasDest->Add(&psEntry->sRange);
			}
		}
	}
	cOutline.Kill();
	cUnit.Kill();
	return bParsed;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a place is in one of the ranges (their ends exclusive).
//
//////////////////////////////////////////////////////////////////////////
bool IsIDEPlaceInRanges(CArrayCPPSyntaxRanges* pasRanges, int32 iLine, int32 iColumn)
{
	SCPPSyntaxRange*	psRange;
	size				i;

	for (i = 0; i < pasRanges->NumElements(); i++)
	{
		psRange = pasRanges->Get(i);
		if (!ComesBeforeIDEPlace(iLine, iColumn, psRange->iLine, psRange->iColumn) && ComesBeforeIDEPlace(iLine, iColumn, psRange->iEndLine, psRange->iEndColumn))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The class the active editor's caret is in: the class of the member
// function it is in, or the class whose definition it is in; or, in
// neither, the class named at the caret, or the class of the member named
// there.  Its key in pszDest; false if there is none.  The file's outline
// is the last one parsed, so just after an edit it can be a parse behind.
//
//////////////////////////////////////////////////////////////////////////
bool FindIDECaretClass(CIDEContent* pcContent, CChars* pszDest)
{
	Ptr<CIDEEditorTab>	pTab;
	CIDEOutline*		pcOutline;
	SIDEOutlineEntry*	psEntry;
	CChars				szKey;
	CChars				szScope;
	CChars				szName;
	CChars				szParameters;
	uint8				uiKind;
	uint8				uiRole;
	int32				iEntry;
	int					iLine;
	int					iColumn;
	bool				bFound;

	pTab = pcContent->GetDocuments()->GetActiveTab();
	if (pTab.IsNull() || !pTab->GetCaretPlace(&iLine, &iColumn))
	{
		return false;
	}

	//The outline as it was last parsed: asking what can be chosen (IsOffered) mustn't make the edits thread's work
	//happen now, which would index an edited file early.
	szKey.Init();
	bFound = false;
	pcOutline = pTab->GetLastOutline();
	iEntry = pcOutline->FindEntryAt(iLine, iColumn);
	while ((iEntry >= 0) && !bFound)
	{
		psEntry = pcOutline->Get((size)iEntry);
		if (((psEntry->eKind == IOK_Class) || ((psEntry->eKind == IOK_Function) && psEntry->bDefinition)) && GetIDEOutlineEntryKey(pcContent, pTab->GetFileName(), psEntry, &szKey, &uiKind))
		{
			if (IsCPPClassKind(uiKind))
			{
				pszDest->Set(szKey);
				bFound = true;
			}
			else if (IsCPPFunctionKind(uiKind))
			{
				SplitIDESymbolKey(szKey.Text(), &szScope, &szName, &szParameters);
				if (!szScope.Empty() && pcContent->GetCodeModel()->IsClassKey(szScope.Text()))
				{
					pszDest->Set(szScope);
					bFound = true;
				}
				szParameters.Kill();
				szName.Kill();
				szScope.Kill();
			}
		}
		iEntry = psEntry->iParent;
	}

	//The symbol at the caret, from the index as it is (CIDEFeature::FindCaretSymbol would make the edits happen now).
	if (!bFound && pcContent->GetDocuments()->FindSymbolPlace(&iLine, &iColumn, &uiRole) && pcContent->GetCodeModel()->GetSymbolAt(pTab->GetFileName(), iLine, iColumn, &szKey, &uiKind))
	{
		if (IsCPPClassKind(uiKind))
		{
			pszDest->Set(szKey);
			bFound = true;
		}
		else if (IsCPPFunctionKind(uiKind) || (uiKind == CPPSK_Field))
		{
			SplitIDESymbolKey(szKey.Text(), &szScope, &szName, &szParameters);
			if (!szScope.Empty() && pcContent->GetCodeModel()->IsClassKey(szScope.Text()))
			{
				pszDest->Set(szScope);
				bFound = true;
			}
			szParameters.Kill();
			szName.Kill();
			szScope.Kill();
		}
	}
	szKey.Kill();
	return bFound;
}


//////////////////////////////////////////////////////////////////////////
//
// The scope's files, added to paszFiles.  A directory's aren't known
// until it is listed: it is added to paszDirectories, if it is there, for
// whoever wants them to list.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScope::ListFiles(CIDEContent* pcContent, CArrayChars* paszFiles, CArrayChars* paszDirectories)
{
	CIDECodeModel*	pcCodeModel;
	CFileUtil		cFileUtil;
	size			i;

	pcCodeModel = pcContent->GetCodeModel();
	switch (meScope)
	{
	case IS_Solution:
	case IS_StartupSolution:
	case IS_Project:
	case IS_Uncommitted:
		for (i = 0; i < pcCodeModel->NumProjectFiles(); i++)
		{
			if (Contains(pcContent, pcCodeModel->GetProjectFile(i)))
			{
				paszFiles->Add(pcCodeModel->GetProjectFile(i));
			}
		}
		break;
	case IS_CurrentFile:
		if (!mszFile.Empty())
		{
			paszFiles->Add(mszFile.Text());
		}
		break;
	case IS_OpenFiles:
		for (i = 0; i < maszOpenFiles.NumElements(); i++)
		{
			paszFiles->Add(maszOpenFiles.GetText(i));
		}
		break;
	case IS_Directory:
		if (!mszDirectory.Empty() && cFileUtil.IsDirectory(mszDirectory.Text()))
		{
			paszDirectories->Add(mszDirectory.Text());
		}
		break;
	case IS_ThisClass:
		for (i = 0; i < maszClassFiles.NumElements(); i++)
		{
			paszFiles->Add(maszClassFiles.GetText(i));
		}
		break;
	default:
		break;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The scope after what was looked for: "in the solution", "in BaseLib",
// "in Calculator.cpp", "in the open files", "in <directory>", "in
// CShape".
//
//////////////////////////////////////////////////////////////////////////
void CIDEScope::AppendName(CIDEContent* pcContent, CChars* pszDest)
{
	CBuildWorkspace*	pcWorkspace;

	pcWorkspace = pcContent->GetWorkspace();
	pszDest->Append("in ");
	switch (meScope)
	{
	case IS_StartupSolution:
		pszDest->Append((muiSolution < pcWorkspace->NumSolutions()) ? pcWorkspace->GetSolution(muiSolution)->mcSolution.GetName() : "no solution");
		break;
	case IS_Project:
		pszDest->Append((muiProject < pcWorkspace->NumProjects()) ? pcWorkspace->GetSolutionProject(muiProject)->GetName() : "no project");
		break;
	case IS_CurrentFile:
		pszDest->Append(mszFile.Empty() ? "no file" : FindPathFileName(mszFile.Text()));
		break;
	case IS_OpenFiles:
		pszDest->Append("the open files");
		break;
	case IS_Directory:
		pszDest->Append(mszDirectory);
		break;
	case IS_ThisClass:
		if (mszClass.Empty())
		{
			pszDest->Append("no class");
		}
		else
		{
			GetIDEScopedName(mszClass.Text(), pszDest);
		}
		break;
	case IS_Uncommitted:
		pszDest->Append("the uncommitted files");
		break;
	default:
		pszDest->Append("the solution");
		break;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What the scope looks in, as a line under its tab says: "Every project's
// files", "The files of BaseLib", "Calculator.cpp", "The 3 open files",
// "The class CShape".
//
//////////////////////////////////////////////////////////////////////////
void CIDEScope::AppendDescription(CIDEContent* pcContent, CChars* pszDest)
{
	CBuildWorkspace*	pcWorkspace;

	pcWorkspace = pcContent->GetWorkspace();
	switch (meScope)
	{
	case IS_StartupSolution:
		if (muiSolution < pcWorkspace->NumSolutions())
		{
			pszDest->Append("The files of the startup solution, ");
			pszDest->Append(pcWorkspace->GetSolution(muiSolution)->mcSolution.GetName());
		}
		else
		{
			pszDest->Append("No solution is open");
		}
		break;
	case IS_Project:
		if (muiProject < pcWorkspace->NumProjects())
		{
			pszDest->Append("The files of ");
			pszDest->Append(pcWorkspace->GetSolutionProject(muiProject)->GetName());
		}
		else
		{
			pszDest->Append("The active file isn't in a project");
		}
		break;
	case IS_CurrentFile:
		pszDest->Append(mszFile.Empty() ? "No file is open" : mszFile.Text());
		break;
	case IS_OpenFiles:
		pszDest->Append("The ");
		AppendIDECount(pszDest, maszOpenFiles.NumElements(), " open file", " open files");
		break;
	case IS_Directory:
		pszDest->Append(mszDirectory);
		break;
	case IS_ThisClass:
		if (mszClass.Empty())
		{
			pszDest->Append("The caret isn't in a class");
		}
		else
		{
			pszDest->Append("The class ");
			GetIDEScopedName(mszClass.Text(), pszDest);
		}
		break;
	case IS_Uncommitted:
		pszDest->Append("The uncommitted files");
		break;
	default:
		pszDest->Append("Every project's files");
		break;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A scope's name, as it is shown and kept, and the scope of a name: false
// if it is none's.
//
//////////////////////////////////////////////////////////////////////////
const char* CIDEScope::GetScopeName(EIDEScope eScope)
{
	return ((size)eScope < IS_Count) ? gaszIDEScopeNames[eScope] : "";
}


bool CIDEScope::FindScope(const char* szName, EIDEScope* peScope)
{
	size	i;

	i = FindStringInListIgnoreCase(szName, gaszIDEScopeNames, IS_Count);
	if (i == ARRAY_ELEMENT_NOT_FOUND)
	{
		return false;
	}
	*peScope = (EIDEScope)i;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a scope is one to choose now: the startup solution's while the
// workspace has a solution (with only one, it is the startup solution),
// and This Class while the caret is in a class.  Uncommitted Files never
// is: Analyse Scope, whose it is, adds it.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEScope::IsOffered(CIDEContent* pcContent, EIDEScope eScope)
{
	CChars	szClass;
	bool	bOffered;

	if (eScope == IS_StartupSolution)
	{
		return pcContent->GetWorkspace()->NumSolutions() > 0;
	}
	if (eScope == IS_ThisClass)
	{
		szClass.Init();
		bOffered = FindIDECaretClass(pcContent, &szClass);
		szClass.Kill();
		return bOffered;
	}
	return eScope != IS_Uncommitted;
}


//////////////////////////////////////////////////////////////////////////
//
// The scopes to choose now (IsOffered), in their order, in paeDest (room
// for IS_Count), and their names in paszNames if it is given.  Returns
// how many there are.
//
//////////////////////////////////////////////////////////////////////////
size CIDEScope::ListOffered(CIDEContent* pcContent, EIDEScope* paeDest, const char** paszNames)
{
	size	i;
	size	uiScopes;

	uiScopes = 0;
	for (i = 0; i < IS_Count; i++)
	{
		if (IsOffered(pcContent, (EIDEScope)i))
		{
			paeDest[uiScopes] = (EIDEScope)i;
			if (paszNames)
			{
				paszNames[uiScopes] = GetScopeName((EIDEScope)i);
			}
			uiScopes++;
		}
	}
	return uiScopes;
}


//////////////////////////////////////////////////////////////////////////
//
// Where eScope is in paeScopes, uiScopes of them; the first's if it isn't there.
//
//////////////////////////////////////////////////////////////////////////
int CIDEScope::FindScope(EIDEScope* paeScopes, size uiScopes, EIDEScope eScope)
{
	size	i;

	for (i = 0; i < uiScopes; i++)
	{
		if (paeScopes[i] == eScope)
		{
			return (int)i;
		}
	}
	return 0;
}


void CIDEScope::SetScope(EIDEScope eScope) { meScope = eScope; }  //The kind alone: what was captured is kept.
EIDEScope CIDEScope::GetScope(void) const { return meScope; }
const char* CIDEScope::GetDirectory(void) const { return mszDirectory.Text(); }
size CIDEScope::GetProject(void) { return muiProject; }
const char* CIDEScope::GetFile(void) const { return mszFile.Text(); }
const char* CIDEScope::GetClass(void) const { return mszClass.Text(); }

