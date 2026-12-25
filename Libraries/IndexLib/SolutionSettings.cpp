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
#include "BaseLib/XMLFile.h"
#include "BaseLib/XMLWriter.h"
#include "VisualStudioLib/VcxProject.h"
#include "SolutionSettings.h"


#define SOLUTION_SETTINGS_TAG			"HCP65Solution"
#define SOLUTION_TEST_DATA_ATTRIBUTE	"TestData"
#define SOLUTION_EXPORTED_ATTRIBUTE		"Exported"
#define SOLUTION_NEEDED_ATTRIBUTE		"Needed"


//////////////////////////////////////////////////////////////////////////
//
// A solution's settings file: its .sln's path with .hcp65solution in
// place of .sln.
//
//////////////////////////////////////////////////////////////////////////
char* AppendSolutionSettingsFile(const char* szSolutionFile, CChars* pszDest)
{
	pszDest->AppendSubString(szSolutionFile, FindPathStemEnd(szSolutionFile));
	return pszDest->Append(".hcp65solution")->Text();
}


//////////////////////////////////////////////////////////////////////////
//
// The settings, from the settings file: <HCP65Solution TestData="..."
// Exported="..."/>.  False if the solution has none (they are empty).
//
//////////////////////////////////////////////////////////////////////////
void SSolutionSettings::Init(void)
{
	szTestData.Init();
	szExported.Init();
	szNeeded.Init();
}


void SSolutionSettings::Kill(void)
{
	szNeeded.Kill();
	szExported.Kill();
	szTestData.Kill();
}


bool SSolutionSettings::Read(const char* szSolutionFile)
{
	CXMLFile	cFile;
	CChars		szPath;
	CMarkupTag*	pcRoot;
	char*		szValue;
	bool		bResult;

	szTestData.Set("");
	szExported.Set("");
	szNeeded.Set("");
	szPath.Init();
	AppendSolutionSettingsFile(szSolutionFile, &szPath);
	cFile.Init();
	bResult = false;
	if (ReadVcxXMLFileIfThere(&cFile, szPath.Text()))
	{
		pcRoot = cFile.mcMarkup.mpcDoc->GetRootTag();
		bResult = pcRoot && (StringCompare(pcRoot->GetName(), SOLUTION_SETTINGS_TAG) == 0);
		if (bResult)
		{
			szValue = pcRoot->GetStringAttribute(SOLUTION_TEST_DATA_ATTRIBUTE);
			szTestData.Set(szValue ? szValue : "");
			szValue = pcRoot->GetStringAttribute(SOLUTION_EXPORTED_ATTRIBUTE);
			szExported.Set(szValue ? szValue : "");
			szValue = pcRoot->GetStringAttribute(SOLUTION_NEEDED_ATTRIBUTE);
			szNeeded.Set(szValue ? szValue : "");
		}
	}
	cFile.Kill();
	szPath.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The settings written to the settings file, each only if it is given.
// False if they couldn't be.
//
//////////////////////////////////////////////////////////////////////////
bool SSolutionSettings::Write(const char* szSolutionFile)
{
	CXMLWriter	cWriter;
	CChars		szPath;
	bool		bResult;

	szPath.Init();
	AppendSolutionSettingsFile(szSolutionFile, &szPath);
	cWriter.Init();
	cWriter.Begin(SOLUTION_SETTINGS_TAG);
	if (!szTestData.Empty())
	{
		cWriter.Attribute(SOLUTION_TEST_DATA_ATTRIBUTE, szTestData.Text());
	}
	if (!szExported.Empty())
	{
		cWriter.Attribute(SOLUTION_EXPORTED_ATTRIBUTE, szExported.Text());
	}
	if (!szNeeded.Empty())
	{
		cWriter.Attribute(SOLUTION_NEEDED_ATTRIBUTE, szNeeded.Text());
	}
	cWriter.End();
	bResult = cWriter.Write(szPath.Text());
	cWriter.Kill();
	szPath.Kill();
	return bResult;
}


bool SSolutionSettings::IsTestData(const char* szSolutionFile, const char* szFileName, bool bHas) { return MatchesSolutionFiles(szSolutionFile, szTestData.Text(), szFileName, bHas); }
bool SSolutionSettings::IsExported(const char* szSolutionFile, const char* szFileName, bool bHas) { return MatchesSolutionFiles(szSolutionFile, szExported.Text(), szFileName, bHas); }


//////////////////////////////////////////////////////////////////////////
//
// Whether szName matches szPattern, both lower case: * is any run of
// characters but /, ? any one but /.
//
//////////////////////////////////////////////////////////////////////////
static bool MatchesSolutionPattern(const char* szPattern, const char* szName)
{
	if (*szPattern == '\0')
	{
		return *szName == '\0';
	}
	if (*szPattern == '*')
	{
		for (;;)
		{
			if (MatchesSolutionPattern(szPattern + 1, szName))
			{
				return true;
			}
			if ((*szName == '\0') || (*szName == '/'))
			{
				return false;
			}
			szName++;
		}
	}
	if ((*szName == '\0') || ((*szPattern != '?') && (*szPattern != *szName)) || ((*szPattern == '?') && (*szName == '/')))
	{
		return false;
	}
	return MatchesSolutionPattern(szPattern + 1, szName + 1);
}


//////////////////////////////////////////////////////////////////////////
//
// A path made whole from a folder ending in /, with / between its parts,
// lower case, its ./ and ../ taken out.  A path starting with either
// slash is whole already: on Windows IsAbsolutePath knows only its own
// separator, so the GCC headers' UNC path, \\wsl$\Ubuntu\usr\include, was taken
// as relative once its slashes were turned, and was in every solution's
// folder.
//
//////////////////////////////////////////////////////////////////////////
static void MakeSolutionPath(const char* szFolder, const char* szPath, CChars* pszDest)
{
	CFileUtil	cFileUtil;

	pszDest->Init(szPath);
	pszDest->Replace('\\', '/');
	if (!IsPathSeparator(szPath[0]) && !cFileUtil.IsAbsolutePath(szPath))
	{
		pszDest->Insert(0, szFolder);
	}
	cFileUtil.FixSeparators(pszDest);
	cFileUtil.CollapsePath(pszDest);
	pszDest->Replace('\\', '/');
	pszDest->LowerCase();
}


//////////////////////////////////////////////////////////////////////////
//
// szSolutionFile's folder and szFileName, as MakeSolutionPath writes a path.
//
//////////////////////////////////////////////////////////////////////////
static void MakeSolutionPaths(const char* szSolutionFile, const char* szFileName, CChars* pszFolder, CChars* pszFile)
{
	CFileUtil	cFileUtil;

	pszFolder->Init(szSolutionFile);
	cFileUtil.FixSeparators(pszFolder);
	cFileUtil.RemoveLastFromPath(pszFolder);
	pszFolder->Replace('\\', '/');
	pszFolder->Append('/');
	MakeSolutionPath(pszFolder->Text(), szFileName, pszFile);
	pszFolder->LowerCase();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether szFileName is one of the files szFiles names (as
// SSolutionSettings says), the solution's folder that of szSolutionFile.
// bHas: the solution has the file (an item of one of its projects), which
// a name alone needs if the file isn't in the solution's folder.
//
//////////////////////////////////////////////////////////////////////////
bool MatchesSolutionFiles(const char* szSolutionFile, const char* szFiles, const char* szFileName, bool bHas)
{
	CChars		szFolder;
	CChars		szFile;
	CChars		szPattern;
	CChars		szWhole;
	const char*	szStart;
	const char*	szEnd;
	const char*	szName;
	bool		bMatch;

	if ((szFiles == NULL) || (szFiles[0] == '\0'))
	{
		return false;
	}
	MakeSolutionPaths(szSolutionFile, szFileName, &szFolder, &szFile);
	bHas = bHas || szFile.StartsWith(szFolder.Text());
	szName = FindPathFileName(szFile.Text());
	bMatch = false;
	for (szStart = szFiles; !bMatch && (*szStart != '\0'); szStart = (*szEnd == ';') ? szEnd + 1 : szEnd)
	{
		szEnd = strchr(szStart, ';');
		szEnd = szEnd ? szEnd : szStart + strlen(szStart);
		szPattern.Init();
		szPattern.AppendSubString(szStart, szEnd);
		szPattern.StripWhitespace();
		szPattern.Replace('\\', '/');
		szPattern.LowerCase();
		if (szPattern.Empty())
		{
		}
		else if (!szPattern.Contains('/'))
		{
			bMatch = bHas && MatchesSolutionPattern(szPattern.Text(), szName);
		}
		else
		{
			MakeSolutionPath(szFolder.Text(), szPattern.Text(), &szWhole);
			if (szPattern.EndsWith("/"))
			{
				szWhole.Append('/');
				bMatch = szFile.StartsWith(szWhole.Text());
			}
			else
			{
				bMatch = MatchesSolutionPattern(szWhole.Text(), szFile.Text());
			}
			szWhole.Kill();
		}
		szPattern.Kill();
	}
	szFile.Kill();
	szFolder.Kill();
	return bMatch;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether szFileName is in the folder of szSolutionFile, or one below it.
//
//////////////////////////////////////////////////////////////////////////
bool IsInSolutionFolder(const char* szSolutionFile, const char* szFileName)
{
	CChars		szFolder;
	CChars		szFile;
	bool		bIn;

	MakeSolutionPaths(szSolutionFile, szFileName, &szFolder, &szFile);
	bIn = szFile.StartsWith(szFolder.Text());
	szFile.Kill();
	szFolder.Kill();
	return bIn;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether szNeeded has the #include szInclude (as written, without its
// quotes) for the file: an entry "File>Include" whose file names it.
//
//////////////////////////////////////////////////////////////////////////
bool SSolutionSettings::IsNeeded(const char* szSolutionFile, const char* szFileName, const char* szInclude)
{
	CChars		szEntry;
	const char*	szStart;
	const char*	szEnd;
	const char*	szSplit;
	bool		bNeeded;

	bNeeded = false;
	for (szStart = szNeeded.Text(); !bNeeded && (*szStart != '\0'); szStart = (*szEnd == ';') ? szEnd + 1 : szEnd)
	{
		szEnd = strchr(szStart, ';');
		szEnd = szEnd ? szEnd : szStart + strlen(szStart);
		szEntry.Init();
		szEntry.AppendSubString(szStart, szEnd);
		szEntry.StripWhitespace();
		szSplit = strchr(szEntry.Text(), '>');
		if (szSplit && (StringCompare(szSplit + 1, szInclude) == 0))
		{
			szEntry.SetLength((size)(szSplit - szEntry.Text()));
			bNeeded = MatchesSolutionFiles(szSolutionFile, szEntry.Text(), szFileName, true);
		}
		szEntry.Kill();
	}
	return bNeeded;
}


//////////////////////////////////////////////////////////////////////////
//
// The file's needed #includes made paszIncludes: its entries that were
// there go, and one for each of paszIncludes is added, the file written
// from the solution's folder.  Whether szNeeded changed.
//
//////////////////////////////////////////////////////////////////////////
bool SSolutionSettings::SetNeeded(const char* szSolutionFile, const char* szFileName, CArrayChars* paszIncludes)
{
	CFileUtil	cFileUtil;
	CChars		szFolder;
	CChars		szFile;
	CChars		szEntry;
	CChars		szNew;
	const char*	szStart;
	const char*	szEnd;
	const char*	szSplit;
	size		i;
	size		uiSame;
	size		uiPart;
	bool		bChanged;

	//The file from the solution's folder: past what they share, ../ for each folder left of the solution's.
	szFolder.Init(szSolutionFile);
	cFileUtil.FixSeparators(&szFolder);
	cFileUtil.RemoveLastFromPath(&szFolder);
	szFolder.Replace('\\', '/');
	szFolder.Append('/');
	szFile.Init(szFileName);
	szFile.Replace('\\', '/');
	uiSame = 0;
	for (i = 0; (i < szFolder.Length()) && (i < szFile.Length()) && (ToLower(szFolder.GetChar(i)) == ToLower(szFile.GetChar(i))); i++)
	{
		uiSame = (szFolder.GetChar(i) == '/') ? i + 1 : uiSame;
	}
	szEntry.Init();
	for (uiPart = uiSame; uiPart < szFolder.Length(); uiPart++)
	{
		if (szFolder.GetChar(uiPart) == '/')
		{
			szEntry.Append("../");
		}
	}
	szEntry.Append(szFile.Text() + uiSame);
	szFile.Kill();
	szFolder.Kill();

	szNew.Init();
	for (szStart = szNeeded.Text(); *szStart != '\0'; szStart = (*szEnd == ';') ? szEnd + 1 : szEnd)
	{
		szEnd = strchr(szStart, ';');
		szEnd = szEnd ? szEnd : szStart + strlen(szStart);
		szFile.Init();
		szFile.AppendSubString(szStart, szEnd);
		szFile.StripWhitespace();
		szSplit = strchr(szFile.Text(), '>');
		if (!szFile.Empty() && !(szSplit && ((size)(szSplit - szFile.Text()) == szEntry.Length()) && szFile.StartsWithIgnoreCase(szEntry.Text())))
		{
			szNew.Append(szNew.Empty() ? "" : ";")->Append(szFile);
		}
		szFile.Kill();
	}
	for (i = 0; i < paszIncludes->NumElements(); i++)
	{
		szNew.Append(szNew.Empty() ? "" : ";")->Append(szEntry)->Append('>')->Append(paszIncludes->GetText(i));
	}
	bChanged = !szNew.Equals(szNeeded);
	szNeeded.Set(szNew);
	szNew.Kill();
	szEntry.Kill();
	return bChanged;
}
