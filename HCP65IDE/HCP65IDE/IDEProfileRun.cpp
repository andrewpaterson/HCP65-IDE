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
#include "BaseLib/TextFile.h"
#include "IDEProfileRun.h"
#include "BuildLib/HCP65Build.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEProfileRun::Init(void)
{
	mcProfile.Init();
	mcDebug.Init();
	mszFile.Init();
	mbReady = false;
	muiModuleBase = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEProfileRun::Kill(void)
{
	Clear();
	mszFile.Kill();
	mcDebug.Kill();
	mcProfile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Ready to profile the program built at szProgram (its map and debug file
// beside it; bModule a module's, its line table moved to its map's
// addresses), adding to szProfile.  False, with why in pszMessage, if the
// program's files aren't there or the profile can't be read.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEProfileRun::Prepare(const char* szProgram, bool bModule, const char* szProfile, const char* szRegisterLetters, CChars* pszMessage)
{
	CFileUtil	cFileUtil;
	CTextFile	cMap;
	CChars		szFile;
	const char*	szBase;

	Clear();
	szFile.Init(szProgram);
	szFile.Append(ASM_DEBUG_INFO_EXTENSION);
	if (!mcDebug.ReadFile(szFile.Text()))
	{
		pszMessage->Set("Could not read ");
		pszMessage->Append(szFile);
		pszMessage->Append(": build the program again to profile it.");
		szFile.Kill();
		return false;
	}
	szFile.Set(szProgram);
	szFile.Append(HCP65_BUILD_MAP_EXTENSION);
	cMap.Init();
	if (!cMap.Read(szFile.Text()))
	{
		pszMessage->Set("Could not read ");
		pszMessage->Append(szFile);
		pszMessage->Append(": build the program again to profile it.");
		cMap.Kill();
		szFile.Kill();
		return false;
	}
	if (bModule)
	{
		//The link's first address, as the map's symbols give it: "  0x00010000 G __text_start (linker)".
		szBase = strstr(cMap.Text(), " G __text_start ");
		while (szBase && (szBase > cMap.Text()) && (szBase[-1] != '\n'))
		{
			szBase--;
		}
		if (!szBase || (sscanf(szBase, " 0x%x", &muiModuleBase) != 1))
		{
			pszMessage->Set("Could not find where ");
			pszMessage->Append(szFile);
			pszMessage->Append(" says the module starts: build it again to profile it.");
			cMap.Kill();
			szFile.Kill();
			return false;
		}
		mcDebug.Move((int64)muiModuleBase);
	}
	szFile.Kill();
	if (cFileUtil.Exists(szProfile) && !mcProfile.Read(szProfile))
	{
		pszMessage->Set("Could not read the profile ");
		pszMessage->Append(szProfile);
		pszMessage->Append('.');
		cMap.Kill();
		return false;
	}
	mcRecorder.Init(&mcProfile, cMap.Text(), mcDebug.GetLines(), szRegisterLetters);
	cMap.Kill();
	mszFile.Set(szProfile);
	mbReady = true;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The program as the emulator is told it.
//
//////////////////////////////////////////////////////////////////////////
CAsmProfileProgram* CIDEProfileRun::GetProgram(void)
{
	return mbReady ? mcRecorder.GetProgram() : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The run's counts added to the profile and its file written.  False, with
// why in pszMessage, if they aren't this program's or the file can't be
// written.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEProfileRun::Save(CAsmProfileCounts* pcCounts, CChars* pszMessage)
{
	if (!mbReady || !mcRecorder.AddCounts(pcCounts))
	{
		pszMessage->Set("The profile's counts aren't the program's: nothing was written.");
		return false;
	}
	if (!mcProfile.Write(mszFile.Text()))
	{
		pszMessage->Set("Could not write the profile ");
		pszMessage->Append(mszFile);
		pszMessage->Append('.');
		return false;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Nothing is being profiled.
//
//////////////////////////////////////////////////////////////////////////
void CIDEProfileRun::Clear(void)
{
	if (mbReady)
	{
		mcRecorder.Kill();
		mbReady = false;
	}
	mcProfile.Kill();
	mcProfile.Init();
	mcDebug.Kill();
	mcDebug.Init();
	mszFile.Set("");
	muiModuleBase = 0;
}


bool CIDEProfileRun::IsReady(void) const			{ return mbReady; }
uint32 CIDEProfileRun::GetModuleBase(void) const	{ return muiModuleBase; }
CAsmProfile* CIDEProfileRun::GetProfile(void)		{ return &mcProfile; }
const char* CIDEProfileRun::GetFile(void) const		{ return mszFile.Text(); }

