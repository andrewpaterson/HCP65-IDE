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
// beside it), adding to szProfile.  False, with why in pszMessage, if the
// program's files aren't there or the profile can't be read.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEProfileRun::Prepare(const char* szProgram, const char* szProfile, const char* szRegisterLetters, CChars* pszMessage)
{
	CFileUtil	cFileUtil;
	CTextFile	cMap;
	CChars		szFile;

	Clear();
	szFile.Init(szProgram);
	szFile.Append(ASM65_DEBUG_INFO_EXTENSION);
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
CAsm65ProfileProgram* CIDEProfileRun::GetProgram(void)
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
bool CIDEProfileRun::Save(CAsm65ProfileCounts* pcCounts, CChars* pszMessage)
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
}


bool CIDEProfileRun::IsReady(void) const			{ return mbReady; }
CAsm65Profile* CIDEProfileRun::GetProfile(void)		{ return &mcProfile; }
const char* CIDEProfileRun::GetFile(void) const		{ return mszFile.Text(); }

