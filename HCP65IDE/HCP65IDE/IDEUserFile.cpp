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
#include "BaseLib/FileUtil.h"
#include "BaseLib/StringHelper.h"
#include "BaseLib/XMLFile.h"
#include "BaseLib/XMLWriter.h"
#include "StandardLib/ClassDefines.h"
#include "IDEContent.h"
#include "IDEDebugger.h"
#include "IDEUserFile.h"


#define IDE_USER_SETTINGS_EXTENSION	".hcp65user"	//The per-user file beside the workspace file, or the solution.


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEUserFile::Init(CIDEContent* pcContent)
{
	PreInit();
	mpcContent = pcContent;
	mapcParts.Init();
	mbChanged = false;
	miChanged = 0;
	PostInit();
}


void CIDEUserFile::Class(void)
{
	CIDEFeature::Class();
	U_Unknown(CArrayIDEUserParts, mapcParts);
	U_Bool(mbChanged);
	U_Int64(miChanged);
}


void CIDEUserFile::Free(void)
{
	mapcParts.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Something that keeps a part of the file.  The parts are written in the
// order they are added.
//
//////////////////////////////////////////////////////////////////////////
void CIDEUserFile::AddPart(CIDEUserPart* pcPart)
{
	mapcParts.Add(&pcPart);
}


//////////////////////////////////////////////////////////////////////////
//
// <workspace>.hcp65user beside the workspace file, or the solution if
// there isn't one; empty with no solution open.
//
//////////////////////////////////////////////////////////////////////////
void CIDEUserFile::GetFileName(CChars* pszDest)
{
	CFileUtil	cFileUtil;

	//(CleanupPlan3 G2: the debugger worked it out.)
	if (!mpcContent->GetSolutions()->GetSettingsBaseFile(pszDest))
	{
		pszDest->Set("");
		return;
	}
	cFileUtil.RemoveExtension(pszDest);
	pszDest->Append(IDE_USER_SETTINGS_EXTENSION);
}


//////////////////////////////////////////////////////////////////////////
//
// The place a part's tag names, File="..." Line="12": the file into
// pszPath (Init'ed here, only when the tag has one), its folders
// separated as the open files' are (a file written elsewhere, or by
// hand, may separate them otherwise); the line into piLine, counted from
// 1, or 0 if the tag hasn't one.  False if the tag names no file.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEUserPart::ReadPlace(CMarkupTag* pcTag, CChars* pszPath, int* piLine)
{
	char*		szFile;
	char*		szLine;
	CFileUtil	cFileUtil;

	szFile = pcTag->GetStringAttribute("File");
	szLine = pcTag->GetStringAttribute("Line");
	*piLine = szLine ? atoi(szLine) : 0;
	if (szFile == NULL)
	{
		return false;
	}
	pszPath->Init(szFile);
	cFileUtil.FixSeparators(pszPath);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A solution has opened: each part takes what it wrote from the file,
// or has nothing if there is no file or it isn't one.  False if there
// wasn't one to read.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEUserFile::Read(void)
{
	CXMLFile	cFile;
	CChars		szFileName;
	CMarkupTag*	pcRoot;
	size		i;
	bool		bResult;

	szFileName.Init();
	GetFileName(&szFileName);
	cFile.Init();
	pcRoot = ReadVcxXMLFileIfThere(&cFile, szFileName.Text()) ? cFile.mcMarkup.mpcDoc->GetRootTag() : NULL;
	bResult = pcRoot && (StringCompare(pcRoot->GetName(), IDE_USER_SETTINGS_TAG) == 0);
	for (i = 0; i < mapcParts.NumElements(); i++)
	{
		(*mapcParts.Get(i))->ReadUser(bResult ? pcRoot : NULL);
	}
	mbChanged = false;
	cFile.Kill();
	szFileName.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The file written, each part its own: when the IDE keeps its settings
// and a solution is open.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEUserFile::Write(void)
{
	CXMLWriter	cWriter;
	CChars		szFileName;
	size		i;
	bool		bResult;

	mbChanged = false;
	if (!mpcContent->IsKeepingSettings() || !mpcContent->GetSolutions()->IsSolutionOpen())
	{
		return false;
	}
	szFileName.Init();
	GetFileName(&szFileName);
	if (szFileName.Empty())
	{
		szFileName.Kill();
		return false;
	}
	cWriter.Init();
	cWriter.Begin(IDE_USER_SETTINGS_TAG);
	for (i = 0; i < mapcParts.NumElements(); i++)
	{
		(*mapcParts.Get(i))->WriteUser(&cWriter);
	}
	cWriter.End();
	bResult = cWriter.Write(szFileName.Text());
	cWriter.Kill();
	szFileName.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// A part's tags have changed: the file is written once the changes stop
// (Poll), or when the solution is let go of (LetGo).
//
//////////////////////////////////////////////////////////////////////////
void CIDEUserFile::Changed(void)
{
	mbChanged = true;
	miChanged = GetDebugTickCount();
}


//////////////////////////////////////////////////////////////////////////
//
// Each tick: the file written once the parts' changes have stopped for
// IDE_USER_FILE_WRITE.  Milliseconds until it should be looked at again,
// -1 if not until something changes.
//
//////////////////////////////////////////////////////////////////////////
int64 CIDEUserFile::Poll(int64 iNow)
{
	if (!mbChanged)
	{
		return -1;
	}
	if (iNow - miChanged < IDE_USER_FILE_WRITE)
	{
		return IDE_USER_FILE_WRITE - (iNow - miChanged);
	}
	Write();
	return -1;
}


//////////////////////////////////////////////////////////////////////////
//
// The solution is being let go of (or the IDE closed): what has changed
// is written now, while the parts still have it.
//
//////////////////////////////////////////////////////////////////////////
void CIDEUserFile::LetGo(void)
{
	if (mbChanged)
	{
		Write();
	}
}
