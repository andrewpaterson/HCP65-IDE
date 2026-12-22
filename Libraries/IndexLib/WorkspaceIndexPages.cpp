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
#include <ctype.h>
#include "BaseLib/FileUtil.h"
#include "BaseLib/TextFile.h"
#include "BaseLib/StringHelper.h"
#include "BaseLib/HashSetString.h"
#include "WorkspaceIndex.h"


//////////////////////////////////////////////////////////////////////////
//
// A documentation page: a Markdown file.
//
//////////////////////////////////////////////////////////////////////////
bool CWorkspaceIndex::IsPageFile(const char* szFileName)
{
	CChars	szName;

	szName.Fake(szFileName);
	return szName.EndsWithIgnoreCase(".md");
}


//////////////////////////////////////////////////////////////////////////
//
// The website's symbol table (Website/.symbols/symbols.txt, which
// hcp65index makes), the list of files beside it and the folder both are
// relative to: references to what the workspace doesn't have are resolved
// with them, and references to files always are, as the website does.
// False, with none kept, if they can't be read.  Before StartIndexing.
//
//////////////////////////////////////////////////////////////////////////
bool CWorkspaceIndex::SetSiteSymbols(const char* szTable, const char* szFiles, const char* szRoot)
{
	CFileUtil	cFileUtil;

	mcSiteTable.Kill();
	maszSiteFiles.ReInit();
	mcSiteTable.Init(NULL);
	mbSiteSymbols = mcSiteTable.Read(szTable) && CReferenceResolver::ReadFiles(szFiles, &maszSiteFiles);
	if (!mbSiteSymbols)
	{
		mcSiteTable.Kill();
		mcSiteTable.Init(NULL);
		maszSiteFiles.ReInit();
	}
	mszSiteRoot.Set(szRoot);
	cFileUtil.FullPath(&mszSiteRoot);
	if (!mszSiteRoot.EndsWith(FILE_SEPARATOR))
	{
		mszSiteRoot.Append(FILE_SEPARATOR);
	}
	return mbSiteSymbols;
}


//////////////////////////////////////////////////////////////////////////
//
// The website whose mkdocs.yml is szMkdocsFile: its map of pages
// (GetDocsSiteMap), and its symbol table and list of files (made by its
// build in .symbols beside it), relative to the folder holding the
// repositories, two up.  False if there are none.
//
//////////////////////////////////////////////////////////////////////////
bool CWorkspaceIndex::SetDocsSite(const char* szMkdocsFile)
{
	CFileUtil	cFileUtil;
	CChars		szFolder;
	CChars		szName;
	CChars		szTable;
	CChars		szFiles;
	CChars		szRoot;
	bool		bSet;

	szFolder.Init();
	szName.Init();
	mszDocsSite.Set(szMkdocsFile);
	cFileUtil.FullPath(&mszDocsSite);
	mcDocsSite.Kill();
	mcDocsSite.Init();
	mcDocsSite.Read(mszDocsSite.Text());
	cFileUtil.SplitPath(szMkdocsFile, &szName, &szFolder);
	cFileUtil.FullPath(&szFolder);
	szTable.Init(szFolder);
	cFileUtil.AppendToPath(&szTable, ".symbols");
	szFiles.Init(szTable);
	cFileUtil.AppendToPath(&szTable, "symbols.txt");
	cFileUtil.AppendToPath(&szFiles, "files.txt");
	szRoot.Init(szFolder);
	cFileUtil.AppendToPath(&szRoot, "..");
	cFileUtil.AppendToPath(&szRoot, "..");
	cFileUtil.FullPath(&szRoot);
	bSet = SetSiteSymbols(szTable.Text(), szFiles.Text(), szRoot.Text());
	szRoot.Kill();
	szFiles.Kill();
	szTable.Kill();
	szName.Kill();
	szFolder.Kill();
	return bSet;
}


//////////////////////////////////////////////////////////////////////////
//
// The website the workspace's pages are part of: an mkdocs.yml that is an
// item of one of its projects (Website.vcxproj has it).  False if none
// is.  The HCP65 IDE also asks its projects' properties.
//
//////////////////////////////////////////////////////////////////////////
bool CWorkspaceIndex::FindDocsSite(CChars* pszMkdocsFile)
{
	size			i;
	size			j;
	CVcxProject*	pcProject;
	CFileUtil		cFileUtil;
	CChars			szName;
	CChars			szFolder;
	bool			bFound;

	bFound = false;
	szName.Init();
	szFolder.Init();
	for (i = 0; (i < mpcWorkspace->NumProjects()) && !bFound; i++)
	{
		pcProject = mpcWorkspace->GetSolutionProject(i)->GetProject();
		for (j = 0; (pcProject != NULL) && (j < pcProject->NumItems()) && !bFound; j++)
		{
			pszMkdocsFile->Clear();
			pcProject->GetFullPath(pcProject->GetItem(j), pszMkdocsFile);
			szName.Clear();
			szFolder.Clear();
			cFileUtil.SplitPath(pszMkdocsFile->Text(), &szName, &szFolder);
			bFound = szName.EqualsIgnoreCase("mkdocs.yml");
		}
	}
	szFolder.Kill();
	szName.Kill();
	if (!bFound)
	{
		pszMkdocsFile->Clear();
	}
	return bFound;
}


//////////////////////////////////////////////////////////////////////////
//
// The first of the workspace's projects that has szFileName as an item,
// by any path to it (relative, with ".." or "\\" in it, in any case);
// WORKSPACE_NO_PROJECT if none has.  The items' paths are worked out once
// (FindProjectFiles): finding each on the disk, for its case, took Find
// Usages 95ms a usage.  Before, the Solution Explorer, the code model and
// the index each had an answer that differed on case and paths.
//
//////////////////////////////////////////////////////////////////////////
size CWorkspaceIndex::FindProjectOfFile(const char* szFileName)
{
	int32*		piProject;
	CChars		szPath;
	CFileUtil	cFileUtil;

	FindProjectFiles();
	piProject = mcProjectFiles.Get(szFileName);
	if (piProject == NULL)
	{
		//As the items' paths are made (ResolveVcxPath): full, with no "." or ".." folders.
		szPath.Init(szFileName);
		szPath.Replace('\\', FILE_SEPARATOR[0]);
		cFileUtil.FullPath(&szPath);
		cFileUtil.CollapsePath(&szPath);
		piProject = mcProjectFiles.Get(szPath.Text());
		szPath.Kill();
	}
	return piProject ? (size)*piProject : WORKSPACE_NO_PROJECT;
}


//////////////////////////////////////////////////////////////////////////
//
// The workspace's projects, numbered as FindProjectOfFile numbers them,
// and each one's name as its solution gives it.
//
//////////////////////////////////////////////////////////////////////////
size CWorkspaceIndex::NumProjects(void)
{
	return mpcWorkspace->NumProjects();
}


const char* CWorkspaceIndex::GetProjectName(size uiProject)
{
	return mpcWorkspace->GetSolutionProject(uiProject)->GetName();
}


//////////////////////////////////////////////////////////////////////////
//
// The workspace's projects' files, each once by its full path, in the
// projects' order: what Go to File searches, what Go to Class and Go to
// Symbol show symbols from, and what Rename can edit.
//
//////////////////////////////////////////////////////////////////////////
size CWorkspaceIndex::NumProjectFiles(void)
{
	FindProjectFiles();
	return mcProjectFiles.NumElements();
}


const char* CWorkspaceIndex::GetProjectFile(size uiIndex)
{
	FindProjectFiles();
	return mcProjectFiles.GetKey(uiIndex);
}


//////////////////////////////////////////////////////////////////////////
//
// The index of the file szFileName among the projects' files (GetProjectFile),
// whatever its case, MAX_SIZE if no project has it.
//
//////////////////////////////////////////////////////////////////////////
size CWorkspaceIndex::FindProjectFileIndex(const char* szFileName)
{
	size	uiIndex;

	FindProjectFiles();
	uiIndex = mcProjectFiles.Find(szFileName);
	return (uiIndex == ARRAY_ELEMENT_NOT_FOUND) ? MAX_SIZE : uiIndex;
}


//////////////////////////////////////////////////////////////////////////
//
// Every item of the workspace's projects by its full path, to the first
// project that has it, found if they haven't been since the workspace
// changed (ForgetProjectFiles).
//
//////////////////////////////////////////////////////////////////////////
void CWorkspaceIndex::FindProjectFiles(void)
{
	size			i;
	size			j;
	CVcxProject*	pcProject;
	CChars			szPath;
	int32*			piProject;
	bool			bAdded;

	if (mbProjectFiles)
	{
		return;
	}
	mcProjectFiles.ReInit();
	for (i = 0; i < mpcWorkspace->NumProjects(); i++)
	{
		pcProject = mpcWorkspace->GetSolutionProject(i)->GetProject();
		if (pcProject == NULL)
		{
			continue;
		}
		for (j = 0; j < pcProject->NumItems(); j++)
		{
			szPath.Init();
			pcProject->GetFullPath(pcProject->GetItem(j), &szPath);
			piProject = mcProjectFiles.FindOrAdd(szPath.Text(), szPath.Length(), &bAdded);
			if (bAdded && piProject)
			{
				*piProject = (int32)i;
			}
			szPath.Kill();
		}
	}
	//Found only once they all are (it used to be said before they were).
	mbProjectFiles = true;
}

//////////////////////////////////////////////////////////////////////////
//
// The projects' items are found again the next time they are wanted: the
// workspace's solutions, or a project's items, have changed.
//
//////////////////////////////////////////////////////////////////////////
void CWorkspaceIndex::ForgetProjectFiles(void)
{
	mbProjectFiles = false;
}


//////////////////////////////////////////////////////////////////////////
//
// The workspace's Markdown items, none resolved yet (StartIndexing).
//
//////////////////////////////////////////////////////////////////////////
void CWorkspaceIndex::AddPages(void)
{
	size			i;
	size			j;
	CVcxProject*	pcProject;
	CVcxItem*		pcItem;
	SWorkspacePage*	psPage;
	CChars			szFile;
	CFileUtil		cFileUtil;

	szFile.Init();
	mcIndexMutex.Lock();
	KillPages();
	muiIndexChanges++;
	for (i = 0; i < mpcWorkspace->NumProjects(); i++)
	{
		pcProject = mpcWorkspace->GetSolutionProject(i)->GetProject();
		for (j = 0; (pcProject != NULL) && (j < pcProject->NumItems()); j++)
		{
			pcItem = pcProject->GetItem(j);
			szFile.Clear();
			pcProject->GetFullPath(pcItem, &szFile);
			cFileUtil.FullPath(&szFile);
			if (IsPageFile(szFile.Text()) && (FindPage(szFile.Text()) == NULL))
			{
				psPage = NewMalloc<SWorkspacePage>();
				psPage->szFile.Init(szFile.Text());
				psPage->uiProject = i;
				psPage->asReferences.Init();
				mapsPages.Add(psPage);
			}
		}
	}
	mcIndexMutex.Unlock();
	szFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// With the index's mutex.
//
//////////////////////////////////////////////////////////////////////////
void CWorkspaceIndex::KillPages(void)
{
	size			i;
	SWorkspacePage*	psPage;

	for (i = 0; i < mapsPages.NumElements(); i++)
	{
		psPage = mapsPages.GetPtr(i);
		CReferenceResolver::KillPageReferences(&psPage->asReferences);
		psPage->szFile.Kill();
		SafeFree(psPage);
	}
	mapsPages.ReInit();
}


//////////////////////////////////////////////////////////////////////////
//
// With the index's mutex; NULL if szFileName isn't a page of the
// workspace.
//
//////////////////////////////////////////////////////////////////////////
SWorkspacePage* CWorkspaceIndex::FindPage(const char* szFileName)
{
	size			i;
	SWorkspacePage*	psPage;

	for (i = 0; i < mapsPages.NumElements(); i++)
	{
		psPage = mapsPages.GetPtr(i);
		if (psPage->szFile.Equals(szFileName))
		{
			return psPage;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The files a reference can name when the website's list isn't there:
// the index's and the projects' items, each once, full paths with '/'
// between folders.
//
//////////////////////////////////////////////////////////////////////////
void CWorkspaceIndex::GetResolvableFiles(CArrayChars* paszDest)
{
	size				i;
	size				j;
	CVcxProject*		pcProject;
	CArrayChars			aszFiles;
	CChars*				pszFile;
	CFileUtil			cFileUtil;
	CHashSetString<>	cSeen;
	bool				bAdded;

	aszFiles.Init();
	mcIndexMutex.LockShared();
	for (i = 0; i < mcIndex.NumFiles(); i++)
	{
		aszFiles.Add(mcIndex.GetFileName(i));
	}
	mcIndexMutex.UnlockShared();
	for (i = 0; i < mpcWorkspace->NumProjects(); i++)
	{
		pcProject = mpcWorkspace->GetSolutionProject(i)->GetProject();
		for (j = 0; (pcProject != NULL) && (j < pcProject->NumItems()); j++)
		{
			pszFile = aszFiles.Add("");
			pcProject->GetFullPath(pcProject->GetItem(j), pszFile);
			cFileUtil.FullPath(pszFile);
		}
	}

	cSeen.Init();
	for (i = 0; i < aszFiles.NumElements(); i++)
	{
		pszFile = aszFiles.Get(i);
		pszFile->Replace(FILE_SEPARATOR[0], '/');
		cSeen.FindOrAddIndex(pszFile->Text(), &bAdded);
		if (bAdded)
		{
			paszDest->Add(pszFile->Text());
		}
	}
	cSeen.Kill();
	aszFiles.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Ready to resolve pages: the index as it is gathered into a table of its
// own (the jobs go on changing it), with the files a page may name, and
// the website's table if there is one (before, IndexPages and IndexPage
// each did this).  StopResolving undoes it.
//
//////////////////////////////////////////////////////////////////////////
void CWorkspaceIndex::StartResolving(SWorkspaceResolvers* psResolvers)
{
	psResolvers->cLive.Init(NULL);
	mcIndexMutex.LockShared();
	psResolvers->cLive.Gather(&mcIndex);
	mcIndexMutex.UnlockShared();
	psResolvers->aszFiles.Init();
	GetResolvableFiles(&psResolvers->aszFiles);
	psResolvers->cLiveResolver.Init(&psResolvers->cLive, &psResolvers->aszFiles);
	psResolvers->bSite = mbSiteSymbols;
	if (psResolvers->bSite)
	{
		psResolvers->cSiteResolver.Init(&mcSiteTable, &maszSiteFiles);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CWorkspaceIndex::StopResolving(SWorkspaceResolvers* psResolvers)
{
	if (psResolvers->bSite)
	{
		psResolvers->cSiteResolver.Kill();
	}
	psResolvers->cLiveResolver.Kill();
	psResolvers->aszFiles.Kill();
	psResolvers->cLive.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Every page's references resolved from its file, once the C++ is indexed
// (on the worker thread that indexed the last unit).  The index is read
// once for them all.
//
//////////////////////////////////////////////////////////////////////////
void CWorkspaceIndex::IndexPages(void)
{
	SWorkspaceResolvers	sResolvers;
	CTextFile			cText;
	size				i;
	SWorkspacePage*		psPage;

	StartResolving(&sResolvers);

	//Only StartIndexing changes the pages, and it waits for the jobs first.
	for (i = 0; i < mapsPages.NumElements(); i++)
	{
		psPage = mapsPages.GetPtr(i);
		cText.Init();
		if (cText.Read(psPage->szFile.Text()))
		{
			ResolvePage(psPage, cText.Text(), &sResolvers.cLiveResolver, sResolvers.bSite ? &sResolvers.cSiteResolver : NULL);
		}
		cText.Kill();
	}

	StopResolving(&sResolvers);
}


//////////////////////////////////////////////////////////////////////////
//
// After Reset, with the solutions read again but the workspace not
// indexed again (only their items changed, outside the IDE): the
// projects' pages found again and their references resolved, on the
// caller's thread, as the index is now.
//
//////////////////////////////////////////////////////////////////////////
void CWorkspaceIndex::ReindexPages(void)
{
	AddPages();
	IndexPages();
	mcCountsMutex.Lock();
	mbPagesIndexed = true;
	mcCountsMutex.Unlock();
}


//////////////////////////////////////////////////////////////////////////
//
// One page's references resolved again from szText (its editor's), as
// the index is now.  False if szFileName isn't a page of the workspace.
//
//////////////////////////////////////////////////////////////////////////
bool CWorkspaceIndex::IndexPage(const char* szFileName, const char* szText)
{
	SWorkspaceResolvers	sResolvers;
	SWorkspacePage*		psPage;

	mcIndexMutex.LockShared();
	psPage = FindPage(szFileName);
	mcIndexMutex.UnlockShared();
	if (psPage == NULL)
	{
		return false;
	}

	StartResolving(&sResolvers);
	ResolvePage(psPage, szText, &sResolvers.cLiveResolver, sResolvers.bSite ? &sResolvers.cSiteResolver : NULL);
	StopResolving(&sResolvers);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A page's references resolved: a symbol by the workspace's index (pcLive)
// first, then the website's table (pcSite, NULL if there is none); a file
// by the website's list of files when there is one, as the website does.
// Each reference to something the index has becomes its places in the
// page; the page's places before are forgotten.
//
//////////////////////////////////////////////////////////////////////////
void CWorkspaceIndex::ResolvePage(SWorkspacePage* psPage, const char* szText, CReferenceResolver* pcLive, CReferenceResolver* pcSite)
{
	CArrayPageReferences	asFound;
	CCPPIndexUnit			cPlaces;
	SPageReference*			psReference;
	size					i;
	bool					bSite;

	asFound.Init();
	pcLive->SetPage(psPage->szFile.Text());
	if (pcSite)
	{
		pcSite->SetPage(psPage->szFile.Text());
	}
	pcLive->ResolvePage(szText, &asFound);
	cPlaces.Init();
	for (i = 0; i < asFound.NumElements(); i++)
	{
		psReference = asFound.Get(i);
		if (psReference->eKind == PRK_Warning)
		{
			psReference->psSymbol = NULL;
			continue;
		}

		bSite = false;
		if (pcSite && (CReferenceResolver::IsFileReference(psReference->szText.Text()) || (psReference->eKind == PRK_Error)))
		{
			psReference->szMessage.Clear();
			psReference->szFile.Clear();
			pcSite->ResolveReference(psReference->szText.Text(), psReference);
			bSite = psReference->eKind == PRK_Link;
		}
		if (bSite)
		{
			//The website's files are relative to its root, with '/' between folders.
			psReference->szFile.Insert(0, mszSiteRoot.Text());
			psReference->szFile.Replace('/', FILE_SEPARATOR[0]);
		}
		else if (psReference->eKind == PRK_Link)
		{
			if (psReference->psSymbol)
			{
				AddPagePlaces(&cPlaces, psPage->szFile.Text(), psReference, pcLive);
			}
			else
			{
				psReference->szFile.Replace('/', FILE_SEPARATOR[0]);
			}
		}
		psReference->psSymbol = NULL;
	}
	pcLive->SetPage(NULL);
	if (pcSite)
	{
		pcSite->SetPage(NULL);
	}

	mcIndexMutex.Lock();
	mcIndex.RemoveFile(psPage->szFile.Text());
	mcIndex.Merge(&cPlaces);
	muiIndexChanges++;
	CReferenceResolver::KillPageReferences(&psPage->asReferences);
	memcpy(&psPage->asReferences, &asFound, sizeof(CArrayPageReferences));
	mcIndexMutex.Unlock();
	cPlaces.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The places a reference to an indexed symbol makes: one for each name in
// it ([`CShape::Init`] is a place of CShape and one of CShape::Init) and
// one for each type its parameters name, so a rename of any of them
// changes the reference.
//
//////////////////////////////////////////////////////////////////////////
void CWorkspaceIndex::AddPagePlaces(CCPPIndexUnit* pcUnit, const char* szPage, SPageReference* psReference, CReferenceResolver* pcLive)
{
	CChars				szName;
	CChars				szRest;
	CChars				szPrefix;
	SSymbolTableEntry*	psEntry;
	const char*			szText;
	size				uiStart;
	size				uiEnd;
	size				uiRest;
	size				i;

	szName.Init();
	szRest.Init();
	CReferenceResolver::SplitName(psReference->szText.Text(), &szName, &szRest);

	//The names: each "::" ends one.
	szPrefix.Init();
	uiStart = 0;
	while (uiStart < szName.Length())
	{
		uiEnd = szName.Find(uiStart, "::");
		if (uiEnd == ARRAY_ELEMENT_NOT_FOUND)
		{
			uiEnd = szName.Length();
		}
		szPrefix.Clear();
		szPrefix.AppendSubString(szName.Text(), uiEnd);
		psEntry = (uiEnd == szName.Length()) ? psReference->psSymbol : pcLive->ResolveSymbol(szPrefix.Text());
		if (psEntry && (uiEnd > uiStart))
		{
			AddPagePlace(pcUnit, psEntry, szPage, psReference->iLine, psReference->iText + (int)uiStart, (int)(uiEnd - uiStart));
		}
		uiStart = uiEnd + 2;
	}

	//The types the parameters name: a run of a name's characters and "::".
	szText = psReference->szText.Text();
	uiRest = psReference->szText.Length() - szRest.Length();
	for (i = uiRest; i < psReference->szText.Length();)
	{
		if (!(isalpha((unsigned char)szText[i]) || (szText[i] == '_')))
		{
			i++;
			continue;
		}
		for (uiEnd = i; isalnum((unsigned char)szText[uiEnd]) || (szText[uiEnd] == '_') || ((szText[uiEnd] == ':') && (szText[uiEnd + 1] == ':')) || ((szText[uiEnd] == ':') && (uiEnd > 0) && (szText[uiEnd - 1] == ':')); uiEnd++)
		{
		}
		szPrefix.Clear();
		szPrefix.AppendSubString(&szText[i], uiEnd - i);
		psEntry = pcLive->ResolveSymbol(szPrefix.Text());
		if (psEntry && (IsCPPClassKind(psEntry->eKind) || (psEntry->eKind == CPPSK_Enum) || (psEntry->eKind == CPPSK_Typedef) || (psEntry->eKind == CPPSK_AliasTemplate)))
		{
			AddPagePlace(pcUnit, psEntry, szPage, psReference->iLine, psReference->iText + (int)i, (int)(uiEnd - i));
		}
		i = uiEnd;
	}
	szPrefix.Kill();
	szRest.Kill();
	szName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CWorkspaceIndex::AddPagePlace(CCPPIndexUnit* pcUnit, SSymbolTableEntry* psEntry, const char* szPage, int iLine, int iColumn, int iLength)
{
	pcUnit->AddDocumentationPlace(psEntry->szKey.Text(), psEntry->eKind, szPage, iLine, iColumn, iLength);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CWorkspaceIndex::NumPages(void)
{
	size	uiPages;

	mcIndexMutex.LockShared();
	uiPages = mapsPages.NumElements();
	mcIndexMutex.UnlockShared();
	return uiPages;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CWorkspaceIndex::IsPage(const char* szFileName)
{
	bool	bPage;

	mcIndexMutex.LockShared();
	bPage = FindPage(szFileName) != NULL;
	mcIndexMutex.UnlockShared();
	return bPage;
}


//////////////////////////////////////////////////////////////////////////
//
// A copy of what a page's spans were found to be, added to pasDest (to be
// killed with CReferenceResolver::KillPageReferences); how many.
//
//////////////////////////////////////////////////////////////////////////
size CWorkspaceIndex::GetPageReferences(const char* szFileName, CArrayPageReferences* pasDest)
{
	SWorkspacePage*	psPage;
	size			i;
	size			uiCopied;

	uiCopied = 0;
	mcIndexMutex.LockShared();
	psPage = FindPage(szFileName);
	for (i = 0; (psPage != NULL) && (i < psPage->asReferences.NumElements()); i++)
	{
		pasDest->Add()->Init(psPage->asReferences.Get(i));
		uiCopied++;
	}
	mcIndexMutex.UnlockShared();
	return uiCopied;
}


//////////////////////////////////////////////////////////////////////////
//
// Where the reference at a page's iLine and iColumn (0 based) links to:
// its file and 1 based line (0 for a file).  False if there is no linked
// reference there.  A reference to an indexed symbol is a place in the
// index too.
//
//////////////////////////////////////////////////////////////////////////
bool CWorkspaceIndex::FindPageReference(const char* szFileName, int iLine, int iColumn, CChars* pszFile, int* piLine)
{
	SWorkspacePage*	psPage;
	SPageReference*	psReference;
	size			i;
	bool			bFound;

	bFound = false;
	mcIndexMutex.LockShared();
	psPage = FindPage(szFileName);
	for (i = 0; (psPage != NULL) && (i < psPage->asReferences.NumElements()) && !bFound; i++)
	{
		psReference = psPage->asReferences.Get(i);
		if ((psReference->eKind == PRK_Link) && (psReference->iLine == iLine) && (iColumn >= psReference->iColumn) && (iColumn < psReference->iEnd))
		{
			pszFile->Set(psReference->szFile.Text());
			*piLine = psReference->iTargetLine;
			bFound = true;
		}
	}
	mcIndexMutex.UnlockShared();
	return bFound;
}


//////////////////////////////////////////////////////////////////////////
//
// Each of the workspace's pages, added to paszDest.
//
//////////////////////////////////////////////////////////////////////////
void CWorkspaceIndex::GetPageFiles(CArrayChars* paszDest)
{
	size	i;

	mcIndexMutex.LockShared();
	for (i = 0; i < mapsPages.NumElements(); i++)
	{
		paszDest->Add(mapsPages.GetPtr(i)->szFile.Text());
	}
	mcIndexMutex.UnlockShared();
}


bool CWorkspaceIndex::HasSiteSymbols(void) const { return mbSiteSymbols; }
const char* CWorkspaceIndex::GetDocsSite(void) const { return mszDocsSite.Text(); }
CDocsSite* CWorkspaceIndex::GetDocsSiteMap(void) { return mcDocsSite.IsRead() ? &mcDocsSite : NULL; }

