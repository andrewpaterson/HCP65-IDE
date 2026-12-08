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
#include "BaseLib/XMLFile.h"
#include "BaseLib/XMLWriter.h"
#include "VisualStudioLib/VcxProject.h"
#include "ProjectProperties.h"


#define PROJECT_PROPERTIES_TAG			"HCP65Project"
#define PROJECT_LICENCE_ATTRIBUTE		"Licence"
#define PROJECT_DOCS_SITE_ATTRIBUTE		"DocsSite"
#define PROJECT_TEST_DATA_ATTRIBUTE		"TestData"


//////////////////////////////////////////////////////////////////////////
//
// A project's properties file: its .vcxproj's path with .hcp65project in
// place of .vcxproj.
//
//////////////////////////////////////////////////////////////////////////
char* AppendProjectPropertiesFile(const char* szProjectFile, CChars* pszDest)
{
	const char*	szDot;
	const char*	szSlash;

	szDot = strrchr(szProjectFile, '.');
	szSlash = strrchr(szProjectFile, '/');
	if (!szSlash || (strrchr(szProjectFile, '\\') > szSlash))
	{
		szSlash = strrchr(szProjectFile, '\\');
	}
	if (szDot && (!szSlash || (szDot > szSlash)))
	{
		pszDest->AppendSubString(szProjectFile, szDot);
	}
	else
	{
		pszDest->Append(szProjectFile);
	}
	return pszDest->Append(".hcp65project")->Text();
}


//////////////////////////////////////////////////////////////////////////
//
// A project's properties, from its properties file read once
// (CleanupPlan3 G3: it was read again for each attribute): the licence
// its files are written with (<HCP65Project Licence="None"/>, LGPL 3 if
// it says none), the mkdocs.yml of the website its pages are part of
// (DocsSite, relative to the project's folder, for a workspace without
// one as an item: CIDECodeModel::FindDocsSite), empty if it says none,
// and its test data (TestData: IsTestData).  False if it has no
// properties file.
//
//////////////////////////////////////////////////////////////////////////
void SProjectProperties::Init(void)
{
	szLicence.Init(PROJECT_LICENCE_DEFAULT);
	szDocsSite.Init();
	szTestData.Init();
}


void SProjectProperties::Kill(void)
{
	szTestData.Kill();
	szDocsSite.Kill();
	szLicence.Kill();
}


bool SProjectProperties::Read(const char* szProjectFile)
{
	CXMLFile	cFile;
	CChars		szPath;
	CMarkupTag*	pcRoot;
	char*		szValue;
	bool		bResult;

	szLicence.Set(PROJECT_LICENCE_DEFAULT);
	szDocsSite.Set("");
	szTestData.Set("");
	szPath.Init();
	AppendProjectPropertiesFile(szProjectFile, &szPath);
	cFile.Init();
	bResult = false;
	if (ReadVcxXMLFileIfThere(&cFile, szPath.Text()))
	{
		pcRoot = cFile.mcMarkup.mpcDoc->GetRootTag();
		bResult = pcRoot && (strcmp(pcRoot->GetName(), PROJECT_PROPERTIES_TAG) == 0);
		if (bResult)
		{
			szValue = pcRoot->GetAttribute(PROJECT_LICENCE_ATTRIBUTE);
			if (szValue && (szValue[0] != '\0'))
			{
				szLicence.Set(szValue);
			}
			szValue = pcRoot->GetAttribute(PROJECT_DOCS_SITE_ATTRIBUTE);
			szDocsSite.Set(szValue ? szValue : "");
			szValue = pcRoot->GetAttribute(PROJECT_TEST_DATA_ATTRIBUTE);
			szTestData.Set(szValue ? szValue : "");
		}
	}
	cFile.Kill();
	szPath.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The properties written to the project's properties file (Properties...
// in the IDE's Solution Explorer): the website and the test data only if
// they are given.  False if they couldn't be.
//
//////////////////////////////////////////////////////////////////////////
bool SProjectProperties::Write(const char* szProjectFile)
{
	CXMLWriter	cWriter;
	CChars		szPath;
	bool		bResult;

	szPath.Init();
	AppendProjectPropertiesFile(szProjectFile, &szPath);
	cWriter.Init();
	cWriter.Begin(PROJECT_PROPERTIES_TAG);
	cWriter.Attribute(PROJECT_LICENCE_ATTRIBUTE, szLicence.Text());
	if (!szDocsSite.Empty())
	{
		cWriter.Attribute(PROJECT_DOCS_SITE_ATTRIBUTE, szDocsSite.Text());
	}
	if (!szTestData.Empty())
	{
		cWriter.Attribute(PROJECT_TEST_DATA_ATTRIBUTE, szTestData.Text());
	}
	cWriter.End();
	bResult = cWriter.Write(szPath.Text());
	cWriter.Kill();
	szPath.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether szName matches szPattern, both lower case: * is any run of
// characters but /, ? any one but /.
//
//////////////////////////////////////////////////////////////////////////
static bool MatchesProjectPattern(const char* szPattern, const char* szName)
{
	if (*szPattern == '\0')
	{
		return *szName == '\0';
	}
	if (*szPattern == '*')
	{
		for (;;)
		{
			if (MatchesProjectPattern(szPattern + 1, szName))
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
	return MatchesProjectPattern(szPattern + 1, szName + 1);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the file is one of the project's test data, as szTestData
// names them: paths relative to the project's folder, ; between them, in
// any case and with / or \.  One ending in / is a folder and all that is
// in it; * and ? match within a name; one with no / matches a file of
// that name in any of the project's folders.  "TestUnit*.cpp;Input/".
//
//////////////////////////////////////////////////////////////////////////
bool SProjectProperties::IsTestData(const char* szProjectFile, const char* szFileName)
{
	CFileUtil	cFileUtil;
	CChars		szFolder;
	CChars		szRelative;
	CChars		szPattern;
	const char*	szStart;
	const char*	szEnd;
	const char*	szName;
	bool		bTestData;

	if (szTestData.Empty())
	{
		return false;
	}
	szFolder.Init(szProjectFile);
	cFileUtil.FixSeparators(&szFolder);
	cFileUtil.RemoveLastFromPath(&szFolder);
	szFolder.Replace('\\', '/');
	szFolder.Append('/');
	szRelative.Init(szFileName);
	szRelative.Replace('\\', '/');
	bTestData = false;
	if ((szRelative.Length() > szFolder.Length()) && (MemICmp(szRelative.Text(), szFolder.Text(), szFolder.Length()) == 0))
	{
		szRelative.RemoveFromStart(szFolder.Length());
		szRelative.LowerCase();
		szName = strrchr(szRelative.Text(), '/');
		szName = szName ? szName + 1 : szRelative.Text();
		for (szStart = szTestData.Text(); !bTestData && (*szStart != '\0'); szStart = (*szEnd == ';') ? szEnd + 1 : szEnd)
		{
			szEnd = strchr(szStart, ';');
			szEnd = szEnd ? szEnd : szStart + strlen(szStart);
			szPattern.Init();
			szPattern.AppendSubString(szStart, szEnd);
			szPattern.StripWhitespace();
			szPattern.Replace('\\', '/');
			szPattern.LowerCase();
			if (szPattern.StartsWith("./"))
			{
				szPattern.RemoveFromStart(2);
			}
			if (szPattern.Empty())
			{
			}
			else if (szPattern.EndsWith("/"))
			{
				bTestData = szRelative.StartsWith(szPattern.Text());
			}
			else if (szPattern.Contains('/'))
			{
				bTestData = MatchesProjectPattern(szPattern.Text(), szRelative.Text());
			}
			else
			{
				bTestData = MatchesProjectPattern(szPattern.Text(), szName);
			}
			szPattern.Kill();
		}
	}
	szRelative.Kill();
	szFolder.Kill();
	return bTestData;
}
