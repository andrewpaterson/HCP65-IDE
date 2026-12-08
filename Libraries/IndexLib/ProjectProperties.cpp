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
#include "BaseLib/XMLFile.h"
#include "BaseLib/XMLWriter.h"
#include "VisualStudioLib/VcxProject.h"
#include "ProjectProperties.h"


#define PROJECT_PROPERTIES_TAG			"HCP65Project"
#define PROJECT_LICENCE_ATTRIBUTE		"Licence"
#define PROJECT_DOCS_SITE_ATTRIBUTE		"DocsSite"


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
// one as an item: CIDECodeModel::FindDocsSite), empty if it says none.
// False if it has no properties file.  (Its test data are its
// solution's: SSolutionSettings.)
//
//////////////////////////////////////////////////////////////////////////
void SProjectProperties::Init(void)
{
	szLicence.Init(PROJECT_LICENCE_DEFAULT);
	szDocsSite.Init();
}


void SProjectProperties::Kill(void)
{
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
		}
	}
	cFile.Kill();
	szPath.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The properties written to the project's properties file (Properties...
// in the IDE's Solution Explorer): the website only if it is given.  False if they couldn't be.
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
	cWriter.End();
	bResult = cWriter.Write(szPath.Text());
	cWriter.Kill();
	szPath.Kill();
	return bResult;
}
