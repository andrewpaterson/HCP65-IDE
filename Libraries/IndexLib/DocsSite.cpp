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
#include "BaseLib/FileUtil.h"
#include "BaseLib/TextFile.h"
#include "BaseLib/YAMLFile.h"
#include "BaseLib/TypeNames.h"
#include "DocsSite.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDocsSite::Init(void)
{
	masSources.Init();
	maszSnippetFolders.Init();
	mbRead = false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDocsSite::Kill(void)
{
	size	i;

	for (i = 0; i < masSources.NumElements(); i++)
	{
		masSources.Get(i)->szSite.Kill();
		masSources.Get(i)->szFolder.Kill();
	}
	masSources.Kill();
	maszSnippetFolders.Kill();
	mbRead = false;
}


//////////////////////////////////////////////////////////////////////////
//
// The website's map from its mkdocs.yml.  False if it can't be read or
// has no extra.sources.
//
//////////////////////////////////////////////////////////////////////////
bool CDocsSite::Read(const char* szMkdocsFile)
{
	CYAMLFile			cFile;
	CFileUtil			cFileUtil;
	CChars				szName;
	CChars				szWebsite;
	CChars				szRoot;
	CMarkupTag*			pcRoot;
	CMarkupTag*			pcExtra;
	CMarkupTag*			pcSources;
	CMarkupTag*			pcSource;
	STagIterator		sIter;
	SDocsSiteSource*	psSource;
	const char*			szFolder;
	const char*			szSite;

	szName.Init();
	szWebsite.Init();
	cFileUtil.SplitPath(szMkdocsFile, &szName, &szWebsite);
	cFileUtil.FullPath(&szWebsite);
	szRoot.Init(szWebsite);
	cFileUtil.AppendToPath(&szRoot, "..");
	cFileUtil.AppendToPath(&szRoot, "..");
	cFileUtil.FullPath(&szRoot);

	cFile.Init();
	pcExtra = NULL;
	pcSources = NULL;
	pcRoot = NULL;
	if (cFile.Read(szName.Text(), szWebsite.Text()) && cFile.mcMarkup.mpcDoc)
	{
		pcRoot = cFile.mcMarkup.mpcDoc->GetRootTag();
		pcExtra = pcRoot ? pcRoot->GetTag("extra") : NULL;
		pcSources = pcExtra ? pcExtra->GetTag("sources") : NULL;
	}
	for (pcSource = pcSources ? pcSources->GetTag(&sIter) : NULL; pcSource != NULL; pcSource = pcSources->GetNextTag(&sIter))
	{
		szFolder = pcSource->GetStringAttribute("folder");
		szSite = pcSource->GetStringAttribute("site");
		if (szFolder == NULL)
		{
			continue;
		}
		psSource = masSources.Add();
		psSource->szFolder.Init(szRoot);
		cFileUtil.AppendToPath(&psSource->szFolder, szFolder);
		cFileUtil.FixSeparators(&psSource->szFolder);
		cFileUtil.FullPath(&psSource->szFolder);
		while (psSource->szFolder.EndsWith(FILE_SEPARATOR[0]))
		{
			psSource->szFolder.RemoveFromEnd(1);
		}
		psSource->szSite.Init(szSite ? szSite : "");
		while (psSource->szSite.StartsWith('/'))
		{
			psSource->szSite.RemoveFromStart(1);
		}
		while (psSource->szSite.EndsWith('/'))
		{
			psSource->szSite.RemoveFromEnd(1);
		}
	}
	if (pcRoot)
	{
		ReadSnippetFolders(pcRoot, szWebsite.Text());
	}
	mbRead = masSources.NumElements() > 0;

	cFile.Kill();
	szRoot.Kill();
	szWebsite.Kill();
	szName.Kill();
	return mbRead;
}


//////////////////////////////////////////////////////////////////////////
//
// pymdownx.snippets' base_path: a folder, or a list of them, relative to
// the website's folder, under markdown_extensions.
//
//////////////////////////////////////////////////////////////////////////
void CDocsSite::ReadSnippetFolders(CMarkupTag* pcRoot, const char* szWebsite)
{
	CMarkupTag*		pcExtensions;
	CMarkupTag*		pcExtension;
	CMarkupTag*		pcSnippets;
	CMarkupTag*		pcBasePath;
	STagIterator	sIter;
	CFileUtil		cFileUtil;
	CChars*			pszFolder;
	const char*		szBasePath;
	char*			szName;
	void*			pvValue;
	uint			uiType;
	size			i;

	pcExtensions = pcRoot->GetTag("markdown_extensions");
	for (pcExtension = pcExtensions ? pcExtensions->GetTag(&sIter) : NULL; pcExtension != NULL; pcExtension = pcExtensions->GetNextTag(&sIter))
	{
		pcSnippets = pcExtension->GetTag("pymdownx.snippets");
		if (pcSnippets == NULL)
		{
			continue;
		}
		szBasePath = pcSnippets->GetStringAttribute("base_path");
		if (szBasePath)
		{
			pszFolder = maszSnippetFolders.Add(szWebsite);
			cFileUtil.AppendToPath(pszFolder, szBasePath);
			cFileUtil.FixSeparators(pszFolder);
			cFileUtil.FullPath(pszFolder);
		}
		pcBasePath = pcSnippets->GetTag("base_path");
		for (i = 0; (pcBasePath != NULL) && (i < pcBasePath->GetNumAttributes()); i++)
		{
			szName = NULL;
			pvValue = pcBasePath->GetAttribute(i, &uiType, &szName);
			if ((uiType == PT_char8Pointer) && pvValue)
			{
				pszFolder = maszSnippetFolders.Add(szWebsite);
				cFileUtil.AppendToPath(pszFolder, (const char*)pvValue);
				cFileUtil.FixSeparators(pszFolder);
				cFileUtil.FullPath(pszFolder);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Where szFile lands in the website ("ide/editor.md"), false if no folder
// of the map has it.
//
//////////////////////////////////////////////////////////////////////////
bool CDocsSite::GetSitePath(const char* szFile, CChars* pszDest)
{
	CFileUtil			cFileUtil;
	CChars				szFull;
	SDocsSiteSource*	psSource;
	size				i;
	bool				bFound;

	szFull.Init(szFile);
	cFileUtil.FullPath(&szFull);
	bFound = false;
	for (i = 0; (i < masSources.NumElements()) && !bFound; i++)
	{
		psSource = masSources.Get(i);
		if (szFull.StartsWith(psSource->szFolder.Text()) && (szFull.GetChar(psSource->szFolder.Length()) == FILE_SEPARATOR[0]))
		{
			pszDest->Set(psSource->szSite);
			if (!pszDest->Empty())
			{
				pszDest->Append('/');
			}
			pszDest->Append(&szFull.Text()[psSource->szFolder.Length() + 1]);
			pszDest->Replace(FILE_SEPARATOR[0], '/');
			bFound = true;
		}
	}
	szFull.Kill();
	return bFound;
}


//////////////////////////////////////////////////////////////////////////
//
// The file that lands at szSitePath, the first folder of the map that has
// it; false if none has.
//
//////////////////////////////////////////////////////////////////////////
bool CDocsSite::GetFile(const char* szSitePath, CChars* pszDest)
{
	CFileUtil			cFileUtil;
	SDocsSiteSource*	psSource;
	size				i;
	size				uiSite;
	const char*			szInside;

	for (i = 0; i < masSources.NumElements(); i++)
	{
		psSource = masSources.Get(i);
		uiSite = psSource->szSite.Length();
		if (uiSite == 0)
		{
			szInside = szSitePath;
		}
		else if ((strncmp(szSitePath, psSource->szSite.Text(), uiSite) == 0) && (szSitePath[uiSite] == '/'))
		{
			szInside = &szSitePath[uiSite + 1];
		}
		else
		{
			continue;
		}
		pszDest->Set(psSource->szFolder);
		cFileUtil.AppendToPath(pszDest, szInside);
		cFileUtil.FixSeparators(pszDest);
		if (cFileUtil.Exists(pszDest->Text()) && !cFileUtil.IsDirectory(pszDest->Text()))
		{
			return true;
		}
	}
	return FindClassPage(szSitePath, pszDest);
}


//////////////////////////////////////////////////////////////////////////
//
// The description a class page the website makes as it builds
// (libraries/<library>/classes/<Class>.md) is made from: Name.md beside
// Name.h in the folder of a library whose Docs folder the map lists (one
// in a Libraries folder), the folder named <library> but for case, with a
// "## [`<Class>`]" section.  The library's Classes page
// (libraries/<library>/classes/index.md), which the website makes for a
// library with any class page, is its first description (by path), with
// any "## [`" section.  False (and pszDest empty) if none is.
//
//////////////////////////////////////////////////////////////////////////
bool CDocsSite::FindClassPage(const char* szSitePath, CChars* pszDest)
{
	CFileUtil	cFileUtil;
	CChars		szLibrary;
	CChars		szClass;
	CChars		szHeading;
	CChars		szName;
	CArrayChars	aszFiles;
	const char*	szAfter;
	const char*	szEnd;
	size		i;
	size		j;
	bool		bFound;
	bool		bIndex;

	pszDest->Clear();
	if (!StringStartsWith(szSitePath, "libraries/"))
	{
		return false;
	}
	szAfter = strchr(&szSitePath[10], '/');
	if ((szAfter == NULL) || !StringStartsWith(szAfter, "/classes/"))
	{
		return false;
	}
	szEnd = strstr(&szAfter[9], ".md");
	if ((szEnd == NULL) || (szEnd[3] != '\0') || (szEnd == &szAfter[9]) || (strchr(&szAfter[9], '/') != NULL))
	{
		return false;
	}

	szLibrary.Init(&szSitePath[10], 0, szAfter - &szSitePath[10]);
	szClass.Init(&szAfter[9], 0, szEnd - &szAfter[9]);
	szHeading.Init("## [`");
	bIndex = szClass.Equals("index");
	if (!bIndex)
	{
		szHeading.Append(szClass);
		szHeading.Append("`]");
	}
	bFound = false;
	for (i = 0; (i < masSources.NumElements()) && !bFound; i++)
	{
		szName.Init();
		if (IsLibraryDocs(masSources.Get(i)->szFolder.Text(), &szName))
		{
			aszFiles.Init();
			cFileUtil.FindFilesWithExtension(szName.Text(), "md", &aszFiles, true);
			aszFiles.QuickSort();
			for (j = 0; (j < aszFiles.NumElements()) && !bFound; j++)
			{
				bFound = IsClassDescription(aszFiles.GetText(j), masSources.Get(i)->szFolder.Text(), szLibrary.Text(), szHeading.Text(), bIndex);
				if (bFound)
				{
					pszDest->Set(aszFiles.GetText(j));
				}
			}
			aszFiles.Kill();
		}
		szName.Kill();
	}
	szHeading.Kill();
	szClass.Kill();
	szLibrary.Kill();
	return bFound;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether szFolder is a library's Docs folder (Libraries/<Library>/Docs),
// the library's folder in pszLibrary.
//
//////////////////////////////////////////////////////////////////////////
bool CDocsSite::IsLibraryDocs(const char* szFolder, CChars* pszLibrary)
{
	CFileUtil	cFileUtil;
	CChars		szName;
	bool		bLibrary;

	szName.Init(szFolder);
	cFileUtil.RemovePath(&szName);
	bLibrary = szName.Equals("Docs");
	pszLibrary->Set(szFolder);
	cFileUtil.RemoveLastFromPath(pszLibrary);
	szName.Set(*pszLibrary);
	cFileUtil.RemoveLastFromPath(&szName);
	cFileUtil.RemovePath(&szName);
	bLibrary = bLibrary && szName.Equals("Libraries");
	szName.Kill();
	return bLibrary;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether szFile, a .md in a library's folder, is a description (outside
// szDocs, beside its header) in a folder named szLibrary but for case,
// with the line szHeading, or with bStart a line starting with it.
//
//////////////////////////////////////////////////////////////////////////
bool CDocsSite::IsClassDescription(const char* szFile, const char* szDocs, const char* szLibrary, const char* szHeading, bool bStart)
{
	CFileUtil	cFileUtil;
	CChars		szName;
	CTextFile	cFile;
	const char*	szText;
	const char*	szLine;
	size		uiHeading;
	bool		bFound;

	if (StringStartsWith(szFile, szDocs) && IsPathSeparator(szFile[strlen(szDocs)]))
	{
		return false;
	}
	szName.Init(szFile);
	cFileUtil.RemoveExtension(&szName);
	szName.Append(".h");
	bFound = cFileUtil.Exists(szName.Text());
	szName.Set(szFile);
	cFileUtil.RemoveLastFromPath(&szName);
	cFileUtil.RemovePath(&szName);
	bFound = bFound && (StringInsensitiveCompare(szName.Text(), szLibrary) == 0);
	szName.Kill();
	if (!bFound)
	{
		return false;
	}

	bFound = false;
	cFile.Init();
	if (cFile.Read(szFile))
	{
		uiHeading = strlen(szHeading);
		szText = cFile.Text();
		for (szLine = szText; (szLine != NULL) && !bFound; szLine = strchr(szLine, '\n'))
		{
			if (*szLine == '\n')
			{
				szLine++;
			}
			bFound = (strncmp(szLine, szHeading, uiHeading) == 0) && (bStart || (szLine[uiHeading] == '\0') || (szLine[uiHeading] == '\n') || (szLine[uiHeading] == '\r'));
		}
	}
	cFile.Kill();
	return bFound;
}


//////////////////////////////////////////////////////////////////////////
//
// The file a link in szPage names: its target relative to the page's
// place in the website, or without a map to the page's folder.  False if
// it names no file (another website, an anchor in the page, a folder, a
// file that isn't there).
//
//////////////////////////////////////////////////////////////////////////
bool CDocsSite::ResolveLink(const char* szPage, const char* szTarget, CChars* pszDest)
{
	CFileUtil	cFileUtil;
	CChars		szPath;
	CChars		szSitePath;
	CChars		szName;
	CChars		szFolder;
	size		uiSlash;
	bool		bFound;

	if (!IsLocalLink(szTarget))
	{
		return false;
	}
	szPath.Init();
	GetLinkPath(szTarget, &szPath);
	bFound = false;
	szSitePath.Init();
	if (!szPath.Empty() && mbRead && GetSitePath(szPage, &szSitePath))
	{
		uiSlash = szSitePath.FindFromEnd('/');
		szSitePath.SetLength((uiSlash == ARRAY_ELEMENT_NOT_FOUND) ? 0 : uiSlash + 1);
		szSitePath.Append(szPath);
		bFound = Normalise(&szSitePath) && GetFile(szSitePath.Text(), pszDest);
	}
	else if (!szPath.Empty() && !mbRead)
	{
		szName.Init();
		szFolder.Init();
		cFileUtil.SplitPath(szPage, &szName, &szFolder);
		pszDest->Set(szFolder);
		cFileUtil.AppendToPath(pszDest, szPath.Text());
		cFileUtil.FixSeparators(pszDest);
		cFileUtil.FullPath(pszDest);
		bFound = cFileUtil.Exists(pszDest->Text()) && !cFileUtil.IsDirectory(pszDest->Text());
		szFolder.Kill();
		szName.Kill();
	}
	szSitePath.Kill();
	szPath.Kill();
	return bFound;
}


//////////////////////////////////////////////////////////////////////////
//
// The file a snippet's path names (without its :section or :lines): in
// the first of the snippets' folders that has it.  False if none has (or
// there is no map).
//
//////////////////////////////////////////////////////////////////////////
bool CDocsSite::ResolveSnippet(const char* szPage, const char* szPath, CChars* pszDest)
{
	CFileUtil	cFileUtil;
	CChars		szFile;
	size		i;

	szFile.Init();
	GetSnippetPath(szPath, &szFile);
	for (i = 0; i < maszSnippetFolders.NumElements(); i++)
	{
		pszDest->Set(maszSnippetFolders.GetText(i));
		cFileUtil.AppendToPath(pszDest, szFile.Text());
		cFileUtil.FixSeparators(pszDest);
		cFileUtil.FullPath(pszDest);
		if (cFileUtil.Exists(pszDest->Text()) && !cFileUtil.IsDirectory(pszDest->Text()))
		{
			szFile.Kill();
			return true;
		}
	}
	szFile.Kill();
	pszDest->Clear();
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// A link to a file of the website: not to another website (a scheme),
// nor an anchor in its own page, nor from the website's top (/).
//
//////////////////////////////////////////////////////////////////////////
bool CDocsSite::IsLocalLink(const char* szTarget)
{
	return (szTarget[0] != '\0') && (szTarget[0] != '#') && (szTarget[0] != '/') && (strstr(szTarget, "://") == NULL) && (strncmp(szTarget, "mailto:", 7) != 0);
}


//////////////////////////////////////////////////////////////////////////
//
// A link's target without its #anchor or ?query.
//
//////////////////////////////////////////////////////////////////////////
void CDocsSite::GetLinkPath(const char* szTarget, CChars* pszDest)
{
	size	uiLength;

	uiLength = strcspn(szTarget, "#?");
	pszDest->Clear();
	pszDest->AppendSubString(szTarget, uiLength);
}


//////////////////////////////////////////////////////////////////////////
//
// A snippet's path without its section or lines (Test.cpp:example,
// Test.cpp:3:9): what follows the first ':' after its last folder (not a
// drive's).
//
//////////////////////////////////////////////////////////////////////////
void CDocsSite::GetSnippetPath(const char* szTarget, CChars* pszDest)
{
	const char*	szName;
	const char*	szColon;

	szName = FindPathFileName(szTarget);
	if ((szName == szTarget) && (szTarget[0] != '\0') && (szTarget[1] == ':'))
	{
		szName += 2;
	}
	szColon = strchr(szName, ':');
	pszDest->Clear();
	pszDest->AppendSubString(szTarget, szColon ? (size)(szColon - szTarget) : strlen(szTarget));
}


//////////////////////////////////////////////////////////////////////////
//
// A site path's "." and ".." taken out.  False if it climbs out of the
// website.
//
//////////////////////////////////////////////////////////////////////////
bool CDocsSite::Normalise(CChars* pszSitePath)
{
	CArrayChars	aszParts;
	CArrayChars	aszKept;
	size		i;
	bool		bInside;

	aszParts.Init();
	aszParts.Split(pszSitePath->Text(), '/');
	aszKept.Init();
	bInside = true;
	for (i = 0; (i < aszParts.NumElements()) && bInside; i++)
	{
		if ((aszParts.GetText(i)[0] == '\0') || (StringCompare(aszParts.GetText(i), ".") == 0))
		{
			continue;
		}
		if (StringCompare(aszParts.GetText(i), "..") == 0)
		{
			bInside = aszKept.NumElements() > 0;
			if (bInside)
			{
				aszKept.RemoveTail();
			}
			continue;
		}
		aszKept.Add(aszParts.GetText(i));
	}
	pszSitePath->Clear();
	for (i = 0; i < aszKept.NumElements(); i++)
	{
		if (i > 0)
		{
			pszSitePath->Append('/');
		}
		pszSitePath->Append(aszKept.GetText(i));
	}
	aszKept.Kill();
	aszParts.Kill();
	return bInside;
}


bool CDocsSite::IsRead(void) const { return mbRead; }
size CDocsSite::NumSources(void) const { return masSources.NumElements(); }
const char* CDocsSite::GetSourceFolder(size uiIndex) { return masSources.Get(uiIndex)->szFolder.Text(); }

