/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela ClaudeLib

Codaphela ClaudeLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela ClaudeLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela ClaudeLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include <stdlib.h>
#ifdef _WIN32
#include <process.h>
#else
#include <unistd.h>
#endif // _WIN32
#include "BaseLib/FileUtil.h"
#include "BaseLib/JSONDocument.h"
#include "BaseLib/JSONWriter.h"
#include "BaseLib/PointerFunctions.h"
#include "BaseLib/StringHelper.h"
#include "BaseLib/Timer.h"
#include "IndexServerFile.h"


#define INDEX_FILE_EXTENSION	"json"


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexServerFile::Init(void)
{
	mszFileName.Init();
	miPort = 0;
	mszToken.Init();
	mszWorkspace.Init();
	maszRoots.Init();
	miUsed = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexServerFile::Kill(void)
{
	maszRoots.Kill();
	mszWorkspace.Kill();
	mszToken.Kill();
	mszFileName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Writes the file szFileName, that only the user can read, as used now.
//
//////////////////////////////////////////////////////////////////////////
bool CIndexServerFile::Write(const char* szFileName)
{
	CFileUtil	cFileUtil;
	CJSONWriter	cWriter;
	CChars		szFile;
	size		i;
	bool		bWritten;

	miUsed = GetDebugTickCount();
	szFile.Init();
	cWriter.Init(&szFile);
	cWriter.StartObject();
	cWriter.WriteInt("port", miPort);
	cWriter.WriteString("token", mszToken.Text());
	cWriter.WriteString("workspace", mszWorkspace.Text());
	cWriter.WriteInt("used", miUsed);
	cWriter.StartArray("roots");
	for (i = 0; i < maszRoots.NumElements(); i++)
	{
		cWriter.WriteString(NULL, maszRoots.GetText(i));
	}
	cWriter.EndArray();
	cWriter.EndObject();
	cWriter.Kill();
	bWritten = cFileUtil.WritePrivate(szFileName, szFile.Text(), szFile.Length());
	szFile.Kill();
	return bWritten;
}


//////////////////////////////////////////////////////////////////////////
//
// False if there is no such file or it isn't one the IDE wrote.
//
//////////////////////////////////////////////////////////////////////////
bool CIndexServerFile::Read(const char* szFileName)
{
	CFileUtil		cFileUtil;
	CJSONDocument	cDocument;
	char*			szFile;
	char*			szToken;
	char*			szWorkspace;
	size			uiSize;
	size			uiRoot;
	size			uiPort;
	size			uiUsed;
	size			uiElement;
	bool			bRead;

	szFile = (char*)cFileUtil.ReadAll(szFileName, &uiSize);
	if (szFile == NULL)
	{
		return false;
	}
	mszFileName.Set(szFileName);
	cDocument.Init();
	bRead = cDocument.Parse(szFile, uiSize) && (cDocument.GetType(cDocument.GetRoot()) == JT_Object);
	free(szFile);
	if (bRead)
	{
		uiRoot = cDocument.GetRoot();
		szToken = cDocument.GetString(uiRoot, "token");
		szWorkspace = cDocument.GetString(uiRoot, "workspace");
		uiPort = cDocument.GetMember(uiRoot, "port");
		uiUsed = cDocument.GetMember(uiRoot, "used");
		bRead = (szToken != NULL) && (szWorkspace != NULL) && (uiPort != JSON_NONE) && (cDocument.GetType(uiPort) == JT_Number) && (uiUsed != JSON_NONE) && (cDocument.GetType(uiUsed) == JT_Number);
		if (bRead)
		{
			miPort = atoi(cDocument.GetText(uiPort));
			miUsed = atoll(cDocument.GetText(uiUsed));
			mszToken.Set(szToken);
			mszWorkspace.Set(szWorkspace);
			uiElement = cDocument.GetMember(uiRoot, "roots");
			for (uiElement = (uiElement == JSON_NONE) ? JSON_NONE : cDocument.GetFirst(uiElement); uiElement != JSON_NONE; uiElement = cDocument.GetNext(uiElement))
			{
				if (cDocument.GetType(uiElement) == JT_String)
				{
					maszRoots.Add(cDocument.GetText(uiElement));
				}
			}
		}
	}
	cDocument.Kill();
	return bRead;
}


//////////////////////////////////////////////////////////////////////////
//
// A folder with one kind of separator and one at its end, and in lower
// case where the case of a name doesn't matter, so that one that starts
// with another is it or is in it.
//
//////////////////////////////////////////////////////////////////////////
static void MakeComparableFolder(CChars* pszDest, const char* szFolder)
{
	CFileUtil	cFileUtil;

	pszDest->Init(szFolder);
	cFileUtil.FixSeparators(pszDest);
	if (!pszDest->EndsWith(FILE_SEPARATOR))
	{
		pszDest->Append(FILE_SEPARATOR);
	}
#ifdef _WIN32
	pszDest->LowerCase();
#endif // _WIN32
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the IDE's code is in szFolder, or szFolder is in the IDE's code:
// Claude Code is started inside a repository, or in the folder above
// several.
//
//////////////////////////////////////////////////////////////////////////
bool CIndexServerFile::IsFor(const char* szFolder)
{
	CChars	szComparable;
	CChars	szRoot;
	size	i;
	bool	bFor;

	MakeComparableFolder(&szComparable, szFolder);
	bFor = false;
	for (i = 0; !bFor && (i < maszRoots.NumElements()); i++)
	{
		MakeComparableFolder(&szRoot, maszRoots.GetText(i));
		bFor = szRoot.StartsWith(szComparable.Text()) || szComparable.StartsWith(szRoot.Text());
		szRoot.Kill();
	}
	szComparable.Kill();
	return bFor;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the file still says what was read.  An IDE that stopped serving
// its index and started again has written it anew, with another port.
//
//////////////////////////////////////////////////////////////////////////
bool CIndexServerFile::IsUnchanged(void)
{
	CIndexServerFile	cNow;
	bool				bUnchanged;

	cNow.Init();
	bUnchanged = cNow.Read(mszFileName.Text()) && (cNow.miPort == miPort) && cNow.mszToken.Equals(mszToken.Text());
	cNow.Kill();
	return bUnchanged;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexServerFiles::Init(void)
{
	mapcFiles.Init();
	mbNamed = false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexServerFiles::Kill(void)
{
	CIndexServerFile*	pcFile;
	size				i;

	for (i = 0; i < mapcFiles.NumElements(); i++)
	{
		pcFile = mapcFiles.GetPtr(i);
		SafeKill(pcFile);
	}
	mapcFiles.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Reads the file HCP65_IDE_INDEX names if it is set, whatever its IDE has
// open, or else every one of the folder.
//
//////////////////////////////////////////////////////////////////////////
void CIndexServerFiles::Read(void)
{
	CChars		szFolder;
	const char*	szNamed;

	szNamed = getenv(INDEX_FILE_VARIABLE);
	if (!StrEmpty(szNamed))
	{
		mbNamed = true;
		ReadFile(szNamed);
		return;
	}
	GetIndexFolder(&szFolder);
	if (!szFolder.Empty())
	{
		ReadFolder(szFolder.Text());
	}
	szFolder.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexServerFiles::ReadFolder(const char* szFolder)
{
	CFileUtil	cFileUtil;
	CArrayChars	aszFiles;
	size		i;

	if (!cFileUtil.IsDirectory(szFolder))
	{
		return;
	}
	aszFiles.Init();
	cFileUtil.FindFilesWithExtension(szFolder, INDEX_FILE_EXTENSION, &aszFiles);
	for (i = 0; i < aszFiles.NumElements(); i++)
	{
		ReadFile(aszFiles.GetText(i));
	}
	aszFiles.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Adds the file before those used before it.
//
//////////////////////////////////////////////////////////////////////////
bool CIndexServerFiles::ReadFile(const char* szFileName)
{
	CIndexServerFile*	pcFile;
	size				uiPos;

	pcFile = NewMalloc<CIndexServerFile>();
	pcFile->Init();
	if (!pcFile->Read(szFileName))
	{
		SafeKill(pcFile);
		return false;
	}
	for (uiPos = 0; (uiPos < mapcFiles.NumElements()) && (mapcFiles.GetPtr(uiPos)->miUsed >= pcFile->miUsed); )
	{
		uiPos++;
	}
	mapcFiles.InsertAt(&pcFile, uiPos);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The folder the IDE keeps the user's files in: %APPDATA%\HCP65IDE, or
// ~/.config/HCP65IDE on Linux.  Empty if there's no such place.
//
//////////////////////////////////////////////////////////////////////////
void GetIDEUserFolder(CChars* pszDest)
{
	CFileUtil	cFileUtil;
	const char*	szBase;

	pszDest->Init();
#ifdef _WIN32
	szBase = getenv("APPDATA");
#else
	szBase = getenv("HOME");
#endif // _WIN32
	if (szBase == NULL)
	{
		return;
	}
	//noinspection RepeatedExpression: each program's own folder in the user's settings.
	pszDest->Set(szBase);
#ifndef _WIN32
	cFileUtil.AppendToPath(pszDest, ".config");
#endif // !_WIN32
	cFileUtil.AppendToPath(pszDest, "HCP65IDE");
}


//////////////////////////////////////////////////////////////////////////
//
// The folder the running IDEs' files are in: HCP65_IDE_INDEX_FOLDER, or
// Index in the user's.  Empty if there's no such place.
//
//////////////////////////////////////////////////////////////////////////
//noinspection NearDuplicate: a folder, for which a variable set to nothing is as good as none; the IDE's files are none then.
void GetIndexFolder(CChars* pszDest)
{
	CFileUtil	cFileUtil;

	if (!StrEmpty(getenv(INDEX_FOLDER_VARIABLE)))
	{
		pszDest->Init(getenv(INDEX_FOLDER_VARIABLE));
		return;
	}
	GetIDEUserFolder(pszDest);
	if (!pszDest->Empty())
	{
		cFileUtil.AppendToPath(pszDest, "Index");
	}
}


//////////////////////////////////////////////////////////////////////////
//
// This process's file in that folder.  Empty if there's no such place.
//
//////////////////////////////////////////////////////////////////////////
void GetIndexFileName(CChars* pszDest)
{
	CFileUtil	cFileUtil;
	CChars		szName;

	GetIndexFolder(pszDest);
	if (!pszDest->Empty())
	{
		szName.Init();
#ifdef _WIN32
		szName.Append((int64)_getpid());
#else
		szName.Append((int64)getpid());
#endif // _WIN32
		szName.Append("." INDEX_FILE_EXTENSION);
		cFileUtil.AppendToPath(pszDest, szName.Text());
		szName.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexServerFiles::IsNamed(void) const { return mbNamed; }
size CIndexServerFiles::NumElements(void) const { return mapcFiles.NumElements(); }
CIndexServerFile* CIndexServerFiles::Get(size uiIndex) { return mapcFiles.GetPtr(uiIndex); }

