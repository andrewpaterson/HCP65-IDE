/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela BuildLib

Codaphela BuildLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela BuildLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela BuildLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "BaseLib/FileUtil.h"
#include "BaseLib/DiskFile.h"
#include "BaseLib/StringHelper.h"
#include "BaseLib/StdRandom.h"
#include "BaseLib/Timer.h"
#include "BaseLib/XMLFile.h"
#include "VisualStudioLib/VcxProject.h"
#include "BuildWorkspace.h"
#include "ProjectTemplate.h"


#define PROJECT_TEMPLATE_TAG			"ProjectTemplate"
#define PROJECT_TEMPLATE_NAME			"Name"
#define PROJECT_TEMPLATE_WORD			"Word"
#define PROJECT_TEMPLATE_OPEN			"Open"
#define PROJECT_TEMPLATE_DESCRIPTION	"Description"
#define PROJECT_TEMPLATE_KEEP			"Keep"
#define PROJECT_TEMPLATE_RUN_FOLDER		".run"
#define PROJECT_TEMPLATE_GUID_LENGTH	36


//What builds, runs and the IDE leave in a template's folder, which isn't copied: folders by name, files by extension
//(as HCP65's .gitignore lists them).
static const char* gaszProjectTemplateSkippedFolders[] = { "Output", "Listing", ".vs", ".git", "x64", "Debug", "Release" };
static const char* gaszProjectTemplateSkippedFiles[] = { ".hcp65user", ".layout.user", ".suo", ".sdf", ".opensdf", ".VC.db", ".plain", ".units" };

//The files whose text the name is put in; any other is copied as it is.
static const char* gaszProjectTemplateTextFiles[] = { ".cpp", ".c", ".h", ".hpp", ".asm", ".inc", ".vcxproj", ".filters", ".sln", ".props", ".hcp65workspace", ".hcp65card", ".hcp65run", ".md", ".txt", ".xml" };

//The XML attributes whose values are paths, in the files that have them (a project's items, imports and references; a
//workspace's solutions; a card's image, base, programs, folders and files; a run configuration's card and loads).
static const char* gaszProjectTemplatePathAttributes[] = { "Include", "Project", "File", "Image", "Base", "Source", "Card", "KeepCard" };

//A project's elements whose text is a list of folders, separated by ';'.
static const char* gaszProjectTemplatePathLists[] = { "AdditionalIncludeDirectories", "IncludePath", "NMakeIncludeSearchPath" };

//The files whose text has paths in it (a .sln's too, read by its own rule).
static const char* gaszProjectTemplatePathFiles[] = { ".vcxproj", ".filters", ".props", ".hcp65workspace", ".hcp65card", ".hcp65run" };

#define PROJECT_TEMPLATE_COUNT(a)		(sizeof(a) / sizeof(a[0]))


static bool IsTemplateLower(char c) { return (c >= 'a') && (c <= 'z'); }
static bool IsTemplateUpper(char c) { return (c >= 'A') && (c <= 'Z'); }
static bool IsTemplateLetter(char c) { return IsTemplateLower(c) || IsTemplateUpper(c); }
static bool IsTemplateDigit(char c) { return (c >= '0') && (c <= '9'); }


//////////////////////////////////////////////////////////////////////////
//
// The index of szString in paszArray, ARRAY_ELEMENT_NOT_FOUND if it
// isn't there.
//
//////////////////////////////////////////////////////////////////////////
static size FindTemplateText(CArrayChars* paszArray, const char* szString)
{
	size	i;

	for (i = 0; i < paszArray->NumElements(); i++)
	{
		if (StringCompare(paszArray->GetText(i), szString) == 0)
		{
			return i;
		}
	}
	return ARRAY_ELEMENT_NOT_FOUND;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CProjectTemplate::Init(void)
{
	mszDirectory.Init();
	mszName.Init();
	mszDescription.Init();
	mszWord.Init();
	mszOpen.Init();
	maszKeep.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CProjectTemplate::Kill(void)
{
	maszKeep.Kill();
	mszOpen.Kill();
	mszWord.Kill();
	mszDescription.Kill();
	mszName.Kill();
	mszDirectory.Kill();
}


const char* CProjectTemplate::GetDirectory(void) const { return mszDirectory.Text(); }
const char* CProjectTemplate::GetName(void) const { return mszName.Text(); }
const char* CProjectTemplate::GetDescription(void) const { return mszDescription.Text(); }
const char* CProjectTemplate::GetWord(void) const { return mszWord.Text(); }
const char* CProjectTemplate::GetOpen(void) const { return mszOpen.Text(); }


//////////////////////////////////////////////////////////////////////////
//
// The template in szDirectory, from its Template.xml.  False, with why
// in pszWhyNot, if there is none, or it has no name, no word made of
// letters and digits, or no file to open that is in the folder.
//
//////////////////////////////////////////////////////////////////////////
bool CProjectTemplate::Read(const char* szDirectory, CChars* pszWhyNot)
{
	CXMLFile		cFile;
	CFileUtil		cFileUtil;
	CChars			szFile;
	CChars			szText;
	CMarkupTag*		pcRoot;
	CMarkupTag*		pcTag;
	STagIterator	sIterator;
	char*			szName;
	char*			szWord;
	char*			szOpen;
	bool			bResult;
	size			i;

	Kill();
	Init();
	mszDirectory.Set(szDirectory);
	cFileUtil.FixSeparators(&mszDirectory);
	cFileUtil.FullPath(&mszDirectory);
	szFile.Init(mszDirectory);
	cFileUtil.AppendToPath(&szFile, PROJECT_TEMPLATE_FILE);
	cFile.Init();
	pcRoot = ReadVcxXMLFileIfThere(&cFile, szFile.Text()) ? cFile.mcMarkup.mpcDoc->GetRootTag() : NULL;
	bResult = false;
	if ((pcRoot == NULL) || !pcRoot->Is(PROJECT_TEMPLATE_TAG))
	{
		pszWhyNot->Set("");
		pszWhyNot->Append(szFile.Text())->Append(" isn't a project template's description.");
	}
	else
	{
		szName = pcRoot->GetStringAttribute(PROJECT_TEMPLATE_NAME);
		szWord = pcRoot->GetStringAttribute(PROJECT_TEMPLATE_WORD);
		szOpen = pcRoot->GetStringAttribute(PROJECT_TEMPLATE_OPEN);
		mszName.Set(szName ? szName : "");
		mszWord.Set(szWord ? szWord : "");
		mszOpen.Set(szOpen ? szOpen : "");
		pcTag = pcRoot->GetTag(PROJECT_TEMPLATE_DESCRIPTION);
		if (pcTag)
		{
			GetVcxTagText(pcTag, NULL, &mszDescription);
		}
		for (pcTag = pcRoot->GetTag(PROJECT_TEMPLATE_KEEP, &sIterator); pcTag; pcTag = pcRoot->GetNextTag(&sIterator))
		{
			szText.Init();
			GetVcxTagText(pcTag, NULL, &szText);
			if (!szText.Empty())
			{
				maszKeep.Add(szText.Text());
			}
			szText.Kill();
		}

		bResult = !mszWord.Empty();
		for (i = 0; bResult && (i < mszWord.Length()); i++)
		{
			bResult = IsTemplateLetter(mszWord.GetChar(i)) || IsTemplateDigit(mszWord.GetChar(i));
		}
		szText.Init(mszDirectory);
		cFileUtil.AppendToPath(&szText, mszOpen.Text());
		if (mszName.Empty())
		{
			pszWhyNot->Set("");
			pszWhyNot->Append(szFile.Text())->Append(" has no Name.");
			bResult = false;
		}
		else if (!bResult)
		{
			pszWhyNot->Set("");
			pszWhyNot->Append(szFile.Text())->Append("'s Word isn't letters and digits.");
		}
		else if (mszOpen.Empty() || !cFileUtil.Exists(szText.Text()))
		{
			pszWhyNot->Set("");
			pszWhyNot->Append(szFile.Text())->Append("'s Open isn't a file of the template.");
			bResult = false;
		}
		szText.Kill();
	}
	cFile.Kill();
	szFile.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// A project made from the template, named szName, in szLocation/szName
// (see the class).  pszOpen is set to the made file to open (the
// template's Open, renamed).  False, with why in pszWhyNot and nothing
// left behind, if the name or the location won't do or a file couldn't
// be read or written.
//
//////////////////////////////////////////////////////////////////////////
bool CProjectTemplate::Make(const char* szName, const char* szLocation, CChars* pszOpen, CChars* pszWhyNot)
{
	CFileUtil	cFileUtil;
	CArrayChars	aszRelative;
	CArrayChars	aszOldGuids;
	CArrayChars	aszNewGuids;
	CChars		szFullLocation;
	CChars		szTarget;
	CChars		szTemporary;
	CChars		szHidden;
	CChars		szOpen;
	bool		bResult;
	size		i;

	if (!IsProjectNameUsable(szName, pszWhyNot) || !IsProjectLocationUsable(szLocation, szName, pszWhyNot))
	{
		return false;
	}

	szFullLocation.Init(szLocation);
	cFileUtil.FixSeparators(&szFullLocation);
	cFileUtil.FullPath(&szFullLocation);
	szTarget.Init(szFullLocation);
	cFileUtil.AppendToPath(&szTarget, szName);
	szHidden.Init(".");
	szHidden.Append(szName)->Append(".new");
	szTemporary.Init(szFullLocation);
	cFileUtil.AppendToPath(&szTemporary, szHidden.Text());
	szHidden.Kill();

	aszRelative.Init();
	aszOldGuids.Init();
	aszNewGuids.Init();
	bResult = FindFiles(&aszRelative);
	if (!bResult)
	{
		pszWhyNot->Set("");
		pszWhyNot->Append("The template's files couldn't be listed: ")->Append(mszDirectory.Text())->Append('.');
	}
	bResult = bResult && FindGuids(&aszRelative, &aszOldGuids, &aszNewGuids);

	if (bResult)
	{
		if (cFileUtil.Exists(szTemporary.Text()))
		{
			cFileUtil.RemoveDir(szTemporary.Text());
		}
		cFileUtil.TouchDir(szTemporary.Text());
		bResult = cFileUtil.IsDirectory(szTemporary.Text());
		if (!bResult)
		{
			pszWhyNot->Set("");
			pszWhyNot->Append("The folder ")->Append(szTemporary.Text())->Append(" couldn't be made.");
		}
	}
	for (i = 0; bResult && (i < aszRelative.NumElements()); i++)
	{
		bResult = MakeFile(aszRelative.GetText(i), szName, szTemporary.Text(), szTarget.Text(), &aszOldGuids, &aszNewGuids, pszWhyNot);
	}

	//An empty folder where the project goes is taken away, then the made one renamed to it (as one step, a whole
	//project or none).
	if (bResult && cFileUtil.Exists(szTarget.Text()))
	{
		bResult = cFileUtil.RemoveDir(szTarget.Text());
		if (!bResult)
		{
			pszWhyNot->Set("");
			pszWhyNot->Append("The empty folder ")->Append(szTarget.Text())->Append(" couldn't be replaced.");
		}
	}
	if (bResult)
	{
		bResult = (rename(szTemporary.Text(), szTarget.Text()) == 0);
		if (!bResult)
		{
			pszWhyNot->Set("");
			pszWhyNot->Append(szTemporary.Text())->Append(" couldn't be renamed to ")->Append(szTarget.Text())->Append('.');
		}
	}
	if (!bResult && cFileUtil.Exists(szTemporary.Text()))
	{
		cFileUtil.RemoveDir(szTemporary.Text());
	}

	if (bResult)
	{
		szOpen.Init();
		MadeFileName(mszOpen.Text(), szName, &szOpen);
		pszOpen->Set(szTarget);
		cFileUtil.AppendToPath(pszOpen, szOpen.Text());
		szOpen.Kill();
	}

	aszNewGuids.Kill();
	aszOldGuids.Kill();
	aszRelative.Kill();
	szTemporary.Kill();
	szTarget.Kill();
	szFullLocation.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The template's files, relative to its folder, sorted: all but
// Template.xml and what builds and the IDE leave there.
//
//////////////////////////////////////////////////////////////////////////
bool CProjectTemplate::FindFiles(CArrayChars* paszRelative)
{
	CFileUtil	cFileUtil;
	CArrayChars	aszFull;
	CArrayChars	aszParts;
	CChars		szFull;
	CChars		szRelative;
	char*		szFile;
	bool		bSkipped;
	size		i;
	size		j;
	size		k;

	aszFull.Init();
	if (!cFileUtil.FindAllFiles(mszDirectory.Text(), &aszFull, true, true))
	{
		aszFull.Kill();
		return false;
	}
	for (i = 0; i < aszFull.NumElements(); i++)
	{
		szFull.Init(aszFull.GetText(i));
		cFileUtil.FullPath(&szFull);
		szRelative.Init();
		if ((szFull.Length() > mszDirectory.Length() + 1) && szFull.StartsWith(mszDirectory.Text()))
		{
			szRelative.Set(szFull.Text() + mszDirectory.Length() + 1);
		}
		bSkipped = szRelative.Empty() || (StringCompare(szRelative.Text(), PROJECT_TEMPLATE_FILE) == 0);
		aszParts.Init();
		cFileUtil.SplitPath(szRelative.Text(), &aszParts);
		for (j = 0; !bSkipped && (j + 1 < aszParts.NumElements()); j++)
		{
			for (k = 0; k < PROJECT_TEMPLATE_COUNT(gaszProjectTemplateSkippedFolders); k++)
			{
				if (StringCompare(aszParts.GetText(j), gaszProjectTemplateSkippedFolders[k]) == 0)
				{
					bSkipped = true;
				}
			}
		}
		szFile = (aszParts.NumElements() > 0) ? aszParts.GetText(aszParts.NumElements() - 1) : NULL;
		for (k = 0; !bSkipped && (k < PROJECT_TEMPLATE_COUNT(gaszProjectTemplateSkippedFiles)); k++)
		{
			bSkipped = szRelative.EndsWithIgnoreCase(gaszProjectTemplateSkippedFiles[k]);
		}
		bSkipped = bSkipped || (szFile && (StringCompare(szFile, "Log.txt") == 0));
		if (!bSkipped)
		{
			paszRelative->Add(szRelative.Text());
		}
		aszParts.Kill();
		szRelative.Kill();
		szFull.Kill();
	}
	aszFull.Kill();
	paszRelative->QuickSort();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The GUIDs the made project has new ones of: each .vcxproj's
// ProjectGuid and each .sln's SolutionGuid, in paszOld (upper case,
// without braces), and the new ones in paszNew.
//
//////////////////////////////////////////////////////////////////////////
bool CProjectTemplate::FindGuids(CArrayChars* paszRelative, CArrayChars* paszOld, CArrayChars* paszNew)
{
	CFileUtil	cFileUtil;
	CChars		szFull;
	CChars		szText;
	CChars		szGuid;
	CChars		szNew;
	const char*	aszMarks[2] = { "<ProjectGuid>{", "SolutionGuid = {" };
	char*		pcText;
	size		uiSize;
	size		uiMark;
	size		i;
	size		j;
	size		iFound;

	for (i = 0; i < paszRelative->NumElements(); i++)
	{
		if (!cFileUtil.IsExtension(paszRelative->GetText(i), "vcxproj", true) && !cFileUtil.IsExtension(paszRelative->GetText(i), "sln", true))
		{
			continue;
		}
		szFull.Init(mszDirectory);
		cFileUtil.AppendToPath(&szFull, paszRelative->GetText(i));
		pcText = (char*)cFileUtil.ReadAll(szFull.Text(), &uiSize);
		szFull.Kill();
		if (pcText == NULL)
		{
			continue;
		}
		szText.Init();
		szText.Append(pcText, uiSize);
		free(pcText);
		for (j = 0; j < 2; j++)
		{
			iFound = szText.Find(aszMarks[j]);
			if ((iFound != ARRAY_ELEMENT_NOT_FOUND) && (iFound + strlen(aszMarks[j]) + PROJECT_TEMPLATE_GUID_LENGTH <= szText.Length()))
			{
				uiMark = iFound + strlen(aszMarks[j]);
				szGuid.Init(szText.Text(), uiMark, uiMark + PROJECT_TEMPLATE_GUID_LENGTH);
				ToUpper(szGuid.Text());
				if (FindTemplateText(paszOld, szGuid.Text()) == ARRAY_ELEMENT_NOT_FOUND)
				{
					szNew.Init();
					MakeProjectGuid(&szNew);
					paszOld->Add(szGuid.Text());
					paszNew->Add(szNew.Text());
					szNew.Kill();
				}
				szGuid.Kill();
			}
		}
		szText.Kill();
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// szRelative's file made in szTemporary (the folder renamed to szTarget
// after): its name renamed, and its text changed if it is a text file.
//
//////////////////////////////////////////////////////////////////////////
bool CProjectTemplate::MakeFile(const char* szRelative, const char* szName, const char* szTemporary, const char* szTarget, CArrayChars* paszOldGuids, CArrayChars* paszNewGuids, CChars* pszWhyNot)
{
	CFileUtil	cFileUtil;
	CDiskFile	cFile;
	CChars		szSource;
	CChars		szMade;
	CChars		szDest;
	CChars		szText;
	char*		pcData;
	size		uiSize;
	bool		bText;
	bool		bResult;
	size		i;

	szSource.Init(mszDirectory);
	cFileUtil.AppendToPath(&szSource, szRelative);
	szMade.Init();
	MadeFileName(szRelative, szName, &szMade);
	szDest.Init(szTemporary);
	cFileUtil.AppendToPath(&szDest, szMade.Text());
	szMade.Kill();

	pcData = (char*)cFileUtil.ReadAll(szSource.Text(), &uiSize);
	bResult = (pcData != NULL);
	if (!bResult)
	{
		pszWhyNot->Set("");
		pszWhyNot->Append(szSource.Text())->Append(" couldn't be read.");
	}
	else
	{
		bText = (memchr(pcData, '\0', uiSize) == NULL);
		for (i = 0; bText && (i < PROJECT_TEMPLATE_COUNT(gaszProjectTemplateTextFiles)); i++)
		{
			if (cFileUtil.IsExtension(szRelative, gaszProjectTemplateTextFiles[i] + 1, true))
			{
				break;
			}
		}
		bText = bText && (i < PROJECT_TEMPLATE_COUNT(gaszProjectTemplateTextFiles));
		szText.Init();
		szText.Append(pcData, uiSize);
		free(pcData);
		if (bText)
		{
			ChangeText(szRelative, szName, szTarget, &szText, paszOldGuids, paszNewGuids);
		}

		cFileUtil.TouchDir(szDest.Text(), true);
		cFile.Init(szDest.Text());
		bResult = cFile.Open(EFM_Write_Replace);
		bResult = bResult && ((szText.Length() == 0) || (cFile.Write(szText.Text(), szText.Length(), 1) == 1));
		if (cFile.IsOpen())
		{
			bResult = cFile.Close() && bResult;
		}
		cFile.Kill();
		szText.Kill();
		if (!bResult)
		{
			pszWhyNot->Set("");
			pszWhyNot->Append(szDest.Text())->Append(" couldn't be written.");
		}
	}
	szDest.Kill();
	szSource.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// szRelative's path with the word in each of its parts replaced by the
// name.
//
//////////////////////////////////////////////////////////////////////////
void CProjectTemplate::MadeFileName(const char* szRelative, const char* szName, CChars* pszDest)
{
	ReplaceWord(szRelative, szName, pszDest, false);
}


//////////////////////////////////////////////////////////////////////////
//
// The word's three forms in szText replaced by szName's, each only where
// it is a whole word or a whole part of an identifier: "Squares" not
// next to a lower case letter or a digit (SSquaresJob), "squares" not
// next to a letter or digit (squares.cop), "SQUARES" not next to an upper
// case letter or a digit (SQUARES_ID).  With bKeep, the template's Keep
// texts are left as they are.
//
//////////////////////////////////////////////////////////////////////////
void CProjectTemplate::ReplaceWord(const char* szText, const char* szName, CChars* pszDest, bool bKeep)
{
	CChars		aszWords[3];
	CChars		aszNames[3];
	const char*	szKeep;
	size		uiLength;
	size		uiKeep;
	size		uiPos;
	size		uiForm;
	size		uiWord;
	size		i;
	char		cBefore;
	char		cAfter;
	bool		bBoundary;

	aszWords[0].Init(mszWord);
	aszWords[1].Init(mszWord);
	aszWords[1].LowerCase();
	aszWords[2].Init(mszWord);
	aszWords[2].UpperCase();
	aszNames[0].Init(szName);
	aszNames[1].Init(szName);
	aszNames[1].LowerCase();
	aszNames[2].Init(szName);
	aszNames[2].UpperCase();

	pszDest->Set("");
	uiLength = strlen(szText);
	uiWord = mszWord.Length();
	uiPos = 0;
	while (uiPos < uiLength)
	{
		//A Keep text is copied whole.
		uiKeep = 0;
		for (i = 0; bKeep && (i < maszKeep.NumElements()); i++)
		{
			szKeep = maszKeep.GetText(i);
			if (strncmp(szText + uiPos, szKeep, strlen(szKeep)) == 0)
			{
				uiKeep = strlen(szKeep);
				break;
			}
		}
		if (uiKeep > 0)
		{
			pszDest->AppendSubString(szText + uiPos, uiKeep);
			uiPos += uiKeep;
			continue;
		}

		for (uiForm = 0; uiForm < 3; uiForm++)
		{
			if ((uiWord > 0) && (strncmp(szText + uiPos, aszWords[uiForm].Text(), uiWord) == 0))
			{
				cBefore = (uiPos > 0) ? szText[uiPos - 1] : ' ';
				cAfter = szText[uiPos + uiWord];
				if (uiForm == 0)
				{
					bBoundary = !IsTemplateLower(cBefore) && !IsTemplateDigit(cBefore) && !IsTemplateLower(cAfter) && !IsTemplateDigit(cAfter);
				}
				else if (uiForm == 1)
				{
					bBoundary = !IsTemplateLetter(cBefore) && !IsTemplateDigit(cBefore) && !IsTemplateLetter(cAfter) && !IsTemplateDigit(cAfter);
				}
				else
				{
					bBoundary = !IsTemplateUpper(cBefore) && !IsTemplateDigit(cBefore) && !IsTemplateUpper(cAfter) && !IsTemplateDigit(cAfter);
				}
				if (bBoundary)
				{
					break;
				}
			}
		}
		if (uiForm < 3)
		{
			pszDest->Append(aszNames[uiForm].Text());
			uiPos += uiWord;
		}
		else
		{
			pszDest->Append(szText[uiPos]);
			uiPos++;
		}
	}

	for (i = 0; i < 3; i++)
	{
		aszNames[i].Kill();
		aszWords[i].Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The folder szRelative's paths are relative to, under szRoot: its own
// folder, or for a run configuration (in a solution's .run folder) the
// solution's.
//
//////////////////////////////////////////////////////////////////////////
void CProjectTemplate::GetPathBase(const char* szRelative, const char* szRoot, CChars* pszDest)
{
	CFileUtil	cFileUtil;
	CChars		szFolder;

	pszDest->Set(szRoot);
	cFileUtil.AppendToPath(pszDest, szRelative);
	cFileUtil.RemoveLastFromPath(pszDest);
	if (cFileUtil.IsExtension(szRelative, "hcp65run", true))
	{
		szFolder.Init();
		cFileUtil.GetFileName(&szFolder, pszDest->Text());
		if (StringCompare(szFolder.Text(), PROJECT_TEMPLATE_RUN_FOLDER) == 0)
		{
			cFileUtil.RemoveLastFromPath(pszDest);
		}
		szFolder.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// True if szFullPath is the template's folder or in it.
//
//////////////////////////////////////////////////////////////////////////
bool CProjectTemplate::IsInTemplate(const char* szFullPath)
{
	size	uiLength;

	uiLength = mszDirectory.Length();
	return (StringInsensitiveCompare(szFullPath, mszDirectory.Text()) == 0) ||
		   ((strlen(szFullPath) > uiLength) && (MemICmp(szFullPath, mszDirectory.Text(), uiLength) == 0) && ((szFullPath[uiLength] == '/') || (szFullPath[uiLength] == '\\')));
}


//////////////////////////////////////////////////////////////////////////
//
// A path from a template file, read from szOldBase, as the made file
// (read from szNewBase) has it: one into the template has the word
// replaced; one out of it reaches the same file from szNewBase, written
// with the separator it had (absolute if there's no relative path).  A
// path with a macro, an absolute one, or a value that isn't a path (as
// a configuration's "Debug|Win32") only has the word replaced.
//
//////////////////////////////////////////////////////////////////////////
void CProjectTemplate::ChangePath(const char* szPath, const char* szName, const char* szOldBase, const char* szNewBase, CChars* pszDest)
{
	CFileUtil	cFileUtil;
	CChars		szFull;
	CChars		szRelative;
	char		cSeparator;
	size		uiLength;
	bool		bTrailing;

	uiLength = strlen(szPath);
	if ((uiLength == 0) || (strchr(szPath, '$') != NULL) || (strchr(szPath, '%') != NULL) || (strchr(szPath, '|') != NULL) || cFileUtil.IsAbsolutePath(szPath))
	{
		ReplaceWord(szPath, szName, pszDest, true);
		return;
	}

	szFull.Init();
	FullPathFrom(szOldBase, szPath, &szFull);
	if (IsInTemplate(szFull.Text()))
	{
		ReplaceWord(szPath, szName, pszDest, true);
	}
	else
	{
		cSeparator = (strchr(szPath, '\\') != NULL) ? '\\' : '/';
		bTrailing = (szPath[uiLength - 1] == '\\') || (szPath[uiLength - 1] == '/');
		szRelative.Init();
		MakeRelativePath(szNewBase, szFull.Text(), &szRelative);
		if (!cFileUtil.IsAbsolutePath(szRelative.Text()))
		{
			szRelative.Replace(cSeparator == '\\' ? '/' : '\\', cSeparator);
		}
		if (bTrailing && !szRelative.EndsWith(cSeparator))
		{
			szRelative.Append(cSeparator);
		}
		pszDest->Set(szRelative);
		szRelative.Kill();
	}
	szFull.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The text of szRelative's file as the made project has it: its paths
// (ChangePath), the word everywhere else, and the new GUIDs.
//
//////////////////////////////////////////////////////////////////////////
void CProjectTemplate::ChangeText(const char* szRelative, const char* szName, const char* szTarget, CChars* pszText, CArrayChars* paszOldGuids, CArrayChars* paszNewGuids)
{
	CFileUtil	cFileUtil;
	CChars		szOldBase;
	CChars		szNewBase;
	CChars		szMadeRelative;
	CChars		szResult;
	CChars		szPiece;
	CChars		szChanged;
	CChars		szMark;
	const char*	szText;
	const char*	szValue;
	const char*	szEnd;
	const char*	szEntryEnd;
	const char*	szDone;
	bool		bSolution;
	bool		bPaths;
	const char*	szFound;
	size		uiQuotes;
	size		i;

	szOldBase.Init();
	GetPathBase(szRelative, mszDirectory.Text(), &szOldBase);
	szMadeRelative.Init();
	MadeFileName(szRelative, szName, &szMadeRelative);
	szNewBase.Init();
	GetPathBase(szMadeRelative.Text(), szTarget, &szNewBase);
	szMadeRelative.Kill();

	bSolution = cFileUtil.IsExtension(szRelative, "sln", true);
	bPaths = bSolution;
	for (i = 0; !bPaths && (i < PROJECT_TEMPLATE_COUNT(gaszProjectTemplatePathFiles)); i++)
	{
		bPaths = cFileUtil.IsExtension(szRelative, gaszProjectTemplatePathFiles[i] + 1, true);
	}

	szResult.Init();
	szText = pszText->Text();
	szDone = szText;
	while (bPaths && (*szDone != '\0'))
	{
		//The next path value: a solution's project row's third quoted string, an attribute's value, or an entry of a
		//list of folders.
		szValue = NULL;
		szEnd = NULL;
		if (bSolution)
		{
			szValue = strstr(szDone, "Project(\"");
			if (szValue)
			{
				for (uiQuotes = 0; (*szValue != '\0') && (*szValue != '\n') && (uiQuotes < 5); szValue++)
				{
					uiQuotes += (*szValue == '"') ? 1 : 0;
				}
				szEnd = (uiQuotes == 5) ? strchr(szValue, '"') : NULL;
				if (szEnd == NULL)
				{
					szValue = NULL;
				}
			}
		}
		else
		{
			for (i = 0; i < PROJECT_TEMPLATE_COUNT(gaszProjectTemplatePathAttributes); i++)
			{
				szMark.Init(" ");
				szMark.Append(gaszProjectTemplatePathAttributes[i])->Append("=\"");
				szFound = strstr(szDone, szMark.Text());
				if ((szFound != NULL) && ((szValue == NULL) || (szFound + szMark.Length() < szValue)))
				{
					szValue = szFound + szMark.Length();
					szEnd = strchr(szValue, '"');
				}
				szMark.Kill();
			}
			for (i = 0; i < PROJECT_TEMPLATE_COUNT(gaszProjectTemplatePathLists); i++)
			{
				szMark.Init("<");
				szMark.Append(gaszProjectTemplatePathLists[i])->Append(">");
				szFound = strstr(szDone, szMark.Text());
				if ((szFound != NULL) && ((szValue == NULL) || (szFound + szMark.Length() < szValue)))
				{
					szValue = szFound + szMark.Length();
					szEnd = strchr(szValue, '<');
				}
				szMark.Kill();
			}
			if (szEnd == NULL)
			{
				szValue = NULL;
			}
		}
		if (szValue == NULL)
		{
			break;
		}

		szPiece.Init();
		szPiece.AppendSubString(szDone, szValue);
		szChanged.Init();
		ReplaceWord(szPiece.Text(), szName, &szChanged, true);
		szResult.Append(szChanged);
		szChanged.Kill();
		szPiece.Kill();

		//A list's entries one by one, each path changed.
		while (szValue < szEnd)
		{
			szEntryEnd = szValue;
			while ((szEntryEnd < szEnd) && (*szEntryEnd != ';'))
			{
				szEntryEnd++;
			}
			szPiece.Init();
			szPiece.AppendSubString(szValue, szEntryEnd);
			szChanged.Init();
			ChangePath(szPiece.Text(), szName, szOldBase.Text(), szNewBase.Text(), &szChanged);
			szResult.Append(szChanged);
			szChanged.Kill();
			szPiece.Kill();
			szValue = szEntryEnd;
			if (szValue < szEnd)
			{
				szResult.Append(';');
				szValue++;
			}
		}
		szDone = szEnd;
	}
	szChanged.Init();
	ReplaceWord(szDone, szName, &szChanged, true);
	szResult.Append(szChanged);
	szChanged.Kill();

	//The new GUIDs, however the old ones were written (Replace finds either case; the new one is upper case, which is
	//the same GUID to Visual Studio).
	for (i = 0; i < paszOldGuids->NumElements(); i++)
	{
		szResult.Replace(paszOldGuids->GetText(i), paszNewGuids->GetText(i));
	}

	pszText->Set(szResult);
	szResult.Kill();
	szNewBase.Kill();
	szOldBase.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// True if szName can name a project: letters and digits, starting with
// a capital letter (NewProjectPlan.txt Q9), since it becomes file names,
// a struct's (SMandelJob) and macros' (MANDEL_ID).  Else why, in
// pszWhyNot.
//
//////////////////////////////////////////////////////////////////////////
bool IsProjectNameUsable(const char* szName, CChars* pszWhyNot)
{
	size	i;

	if ((szName == NULL) || (szName[0] == '\0'))
	{
		pszWhyNot->Set("A name is needed.");
		return false;
	}
	if (!IsTemplateUpper(szName[0]))
	{
		pszWhyNot->Set("A name starts with a capital letter.");
		return false;
	}
	for (i = 1; szName[i] != '\0'; i++)
	{
		if (!IsTemplateLetter(szName[i]) && !IsTemplateDigit(szName[i]))
		{
			pszWhyNot->Set("A name has only letters and digits.");
			return false;
		}
	}
	if (i > PROJECT_TEMPLATE_MAX_NAME)
	{
		pszWhyNot->Set("");
		pszWhyNot->Append("A name is at most ")->Append((int32)PROJECT_TEMPLATE_MAX_NAME)->Append(" letters and digits.");
		return false;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// True if a project named szName can be made in szLocation: szLocation
// is a folder or can be made, and szLocation/szName isn't there or is an
// empty folder (NewProjectPlan.txt Q10).  Else why, in pszWhyNot.
//
//////////////////////////////////////////////////////////////////////////
bool IsProjectLocationUsable(const char* szLocation, const char* szName, CChars* pszWhyNot)
{
	CFileUtil	cFileUtil;
	CChars		szTarget;
	CArrayChars	aszFiles;
	bool		bResult;

	if ((szLocation == NULL) || (szLocation[0] == '\0'))
	{
		pszWhyNot->Set("A location is needed.");
		return false;
	}
	if (cFileUtil.Exists(szLocation) && !cFileUtil.IsDirectory(szLocation))
	{
		pszWhyNot->Set("");
		pszWhyNot->Append(szLocation)->Append(" isn't a folder.");
		return false;
	}

	bResult = true;
	szTarget.Init(szLocation);
	cFileUtil.FixSeparators(&szTarget);
	cFileUtil.AppendToPath(&szTarget, szName);
	if (cFileUtil.Exists(szTarget.Text()))
	{
		if (!cFileUtil.IsDirectory(szTarget.Text()))
		{
			pszWhyNot->Set("");
			pszWhyNot->Append(szTarget.Text())->Append(" is a file already.");
			bResult = false;
		}
		else
		{
			aszFiles.Init();
			cFileUtil.FindAllFiles(szTarget.Text(), &aszFiles, true, true);
			if (aszFiles.NumElements() > 0)
			{
				pszWhyNot->Set("");
				pszWhyNot->Append(szTarget.Text())->Append(" has files in it already.");
				bResult = false;
			}
			aszFiles.Kill();
		}
	}
	szTarget.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The folders in szDirectory that are project templates (have a
// Template.xml), full and sorted.
//
//////////////////////////////////////////////////////////////////////////
void FindProjectTemplates(const char* szDirectory, CArrayChars* paszDirectories)
{
	CFileUtil	cFileUtil;
	CArrayChars	aszFolders;
	CChars		szFile;
	CChars		szFolder;
	size		i;

	aszFolders.Init();
	cFileUtil.FindAllDirectories(szDirectory, &aszFolders, false);
	for (i = 0; i < aszFolders.NumElements(); i++)
	{
		szFolder.Init(aszFolders.GetText(i));
		cFileUtil.FullPath(&szFolder);
		szFile.Init(szFolder);
		cFileUtil.AppendToPath(&szFile, PROJECT_TEMPLATE_FILE);
		if (cFileUtil.Exists(szFile.Text()))
		{
			paszDirectories->Add(szFolder.Text());
		}
		szFile.Kill();
		szFolder.Kill();
	}
	aszFolders.Kill();
	paszDirectories->QuickSort();
}


//////////////////////////////////////////////////////////////////////////
//
// A new GUID, as Visual Studio writes them without braces: upper case,
// 8-4-4-4-12 hexadecimal digits, a random (version 4) one.
//
//////////////////////////////////////////////////////////////////////////
void MakeProjectGuid(CChars* pszDest)
{
	static uint32	suiMade = 0;
	CRandom			cRandom;
	uint8			auiBytes[16];
	size			i;

	suiMade++;
	cRandom.Init((uint32)GetDebugMicroseconds() ^ (uint32)time(NULL) ^ (suiMade * 0x9E3779B9));
	for (i = 0; i < 16; i++)
	{
		auiBytes[i] = (uint8)cRandom.Next(0, 255);
	}
	cRandom.Kill();
	auiBytes[6] = (uint8)((auiBytes[6] & 0x0F) | 0x40);
	auiBytes[8] = (uint8)((auiBytes[8] & 0x3F) | 0x80);

	pszDest->Set("");
	for (i = 0; i < 16; i++)
	{
		if ((i == 4) || (i == 6) || (i == 8) || (i == 10))
		{
			pszDest->Append('-');
		}
		pszDest->AppendHexHiLo(&auiBytes[i], 1);
	}
	ToUpper(pszDest->Text());
}

