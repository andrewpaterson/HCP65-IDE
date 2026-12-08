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
#include "BaseLib/XMLFile.h"
#include "BaseLib/XMLWriter.h"
#include "VisualStudioLib/VcxProject.h"
#include "SolutionSettings.h"


#define SOLUTION_SETTINGS_TAG			"HCP65Solution"
#define SOLUTION_TEST_DATA_ATTRIBUTE	"TestData"
#define SOLUTION_EXPORTED_ATTRIBUTE		"Exported"


//////////////////////////////////////////////////////////////////////////
//
// A solution's settings file: its .sln's path with .hcp65solution in
// place of .sln.
//
//////////////////////////////////////////////////////////////////////////
char* AppendSolutionSettingsFile(const char* szSolutionFile, CChars* pszDest)
{
	const char*	szDot;
	const char*	szSlash;

	szDot = strrchr(szSolutionFile, '.');
	szSlash = strrchr(szSolutionFile, '/');
	if (!szSlash || (strrchr(szSolutionFile, '\\') > szSlash))
	{
		szSlash = strrchr(szSolutionFile, '\\');
	}
	if (szDot && (!szSlash || (szDot > szSlash)))
	{
		pszDest->AppendSubString(szSolutionFile, szDot);
	}
	else
	{
		pszDest->Append(szSolutionFile);
	}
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
}


void SSolutionSettings::Kill(void)
{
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
	szPath.Init();
	AppendSolutionSettingsFile(szSolutionFile, &szPath);
	cFile.Init();
	bResult = false;
	if (ReadVcxXMLFileIfThere(&cFile, szPath.Text()))
	{
		pcRoot = cFile.mcMarkup.mpcDoc->GetRootTag();
		bResult = pcRoot && (strcmp(pcRoot->GetName(), SOLUTION_SETTINGS_TAG) == 0);
		if (bResult)
		{
			szValue = pcRoot->GetAttribute(SOLUTION_TEST_DATA_ATTRIBUTE);
			szTestData.Set(szValue ? szValue : "");
			szValue = pcRoot->GetAttribute(SOLUTION_EXPORTED_ATTRIBUTE);
			szExported.Set(szValue ? szValue : "");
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
// lower case, its ./ and ../ taken out.
//
//////////////////////////////////////////////////////////////////////////
static void MakeSolutionPath(const char* szFolder, const char* szPath, CChars* pszDest)
{
	CFileUtil	cFileUtil;

	pszDest->Init(szPath);
	pszDest->Replace('\\', '/');
	if (!cFileUtil.IsAbsolutePath(pszDest->Text()))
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
// Whether szFileName is one of the files szFiles names (as
// SSolutionSettings says), the solution's folder that of szSolutionFile.
// bHas: the solution has the file (an item of one of its projects), which
// a name alone needs if the file isn't in the solution's folder.
//
//////////////////////////////////////////////////////////////////////////
bool MatchesSolutionFiles(const char* szSolutionFile, const char* szFiles, const char* szFileName, bool bHas)
{
	CFileUtil	cFileUtil;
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
	szFolder.Init(szSolutionFile);
	cFileUtil.FixSeparators(&szFolder);
	cFileUtil.RemoveLastFromPath(&szFolder);
	szFolder.Replace('\\', '/');
	szFolder.Append('/');
	MakeSolutionPath(szFolder.Text(), szFileName, &szFile);
	szFolder.LowerCase();
	bHas = bHas || szFile.StartsWith(szFolder.Text());
	szName = strrchr(szFile.Text(), '/');
	szName = szName ? szName + 1 : szFile.Text();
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
	CFileUtil	cFileUtil;
	CChars		szFolder;
	CChars		szFile;
	bool		bIn;

	szFolder.Init(szSolutionFile);
	cFileUtil.FixSeparators(&szFolder);
	cFileUtil.RemoveLastFromPath(&szFolder);
	szFolder.Replace('\\', '/');
	szFolder.Append('/');
	MakeSolutionPath(szFolder.Text(), szFileName, &szFile);
	szFolder.LowerCase();
	bIn = szFile.StartsWith(szFolder.Text());
	szFile.Kill();
	szFolder.Kill();
	return bIn;
}
