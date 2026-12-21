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
#include "BaseLib/Timer.h"
#include "EmulatorDebugLib/DebugLaunch.h"
#include "IDEDebugger.h"
#include "IDEPaths.h"
#include "IDERunLoader.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDERunLoader::Init(CIDEPaths* pcPaths)
{
	mcChannel.Init();
	mbClient = false;
	mszChannel.Init();
	mszProcessor.Init();
	maszFiles.Init();
	mauiAddresses.Init();
	mpcPaths = pcPaths;
	miStartTime = 0;
	mbLoading = false;
	mbReset = false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDERunLoader::Kill(void)
{
	End();
	mauiAddresses.Kill();
	maszFiles.Kill();
	mszProcessor.Kill();
	mszChannel.Kill();
	mcChannel.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Loads paszFiles, each at its address in pauiAddresses, into the
// emulator for szProcessor about to be started: adds to paszArguments the
// debug channel it is to make and holds it before its first instruction.
// Poll does the rest once it has started.
//
//////////////////////////////////////////////////////////////////////////
void CIDERunLoader::Start(const char* szProcessor, CArrayChars* paszFiles, CArrayUint32* pauiAddresses, CArrayChars* paszArguments)
{
	size	i;

	End();
	mszProcessor.Set(szProcessor);
	maszFiles.Kill();
	maszFiles.Init();
	mauiAddresses.Kill();
	mauiAddresses.Init();
	for (i = 0; i < paszFiles->NumElements(); i++)
	{
		maszFiles.Add(paszFiles->GetText(i));
		mauiAddresses.Add(*pauiAddresses->Get(i));
	}
	MakeIDEDebugChannel(&mszChannel);
	paszArguments->Add(DEBUG_ARGUMENT_SHARED_MEMORY);
	paszArguments->Add(mszChannel.Text());
	paszArguments->Add(DEBUG_ARGUMENT_WAIT);
	miStartTime = GetDebugTickCount();
	mbLoading = true;
	mbReset = false;
}


//////////////////////////////////////////////////////////////////////////
//
// The next step, once the emulator is ready for it: connects when it has
// made its channel, loads the files when it has welcomed the loader, and
// lets it go when the reset runs.  What was done goes in paszLines.
//
//////////////////////////////////////////////////////////////////////////
EIDERunLoad CIDERunLoader::Poll(CArrayChars* paszLines)
{
	CChars	sz;

	if (!mbLoading)
	{
		return IRL_Running;
	}

	if (!mbClient)
	{
		//The emulator makes the channel once it has started.
		if (CSharedMemoryChannel::Exists(mszChannel.Text()))
		{
			if (!mcChannel.Connect(mszChannel.Text()))
			{
				//Made but not finished: tried again next time.
				mcChannel.Kill();
				mcChannel.Init();
				return IRL_Loading;
			}
			mcClient.Init(&mcChannel);
			mbClient = true;
			if (mcClient.Hello() == 0)
			{
				return Fail(paszLines, "Could not greet the emulator to load its program.");
			}
		}
		else if (GetDebugTickCount() - miStartTime > IDE_DEBUG_START_WAIT)
		{
			return Fail(paszLines, "The emulator didn't make its debug channel, so its program couldn't be loaded.");
		}
		return IRL_Loading;
	}

	mcClient.Poll(0);
	if (mcClient.IsRefused())
	{
		sz.Init("The emulator refused the IDE: ");
		sz.Append(mcClient.GetError());
		sz.Append("  The emulator and the IDE must be built from the same sources.");
		Fail(paszLines, sz.Text());
		sz.Kill();
		return IRL_Failed;
	}
	if (mcClient.GetState() == DCS_Closed)
	{
		return Fail(paszLines, "The emulator closed the connection before its program was loaded.");
	}
	if (mcClient.GetState() == DCS_Connecting)
	{
		return IRL_Loading;
	}

	if (!mbReset)
	{
		return Welcomed(paszLines) ? IRL_Loading : IRL_Failed;
	}
	if (!mcClient.IsRunning())
	{
		return IRL_Loading;
	}

	//Let go only once it runs: detached while stopped, it would stay stopped.
	mcClient.Detach();
	Stop();
	return IRL_Running;
}


//////////////////////////////////////////////////////////////////////////
//
// The emulator has said what it is: if it is for the configuration's
// processor and still before its first instruction, the files go in and
// the reset that runs them is sent.  False, said in paszLines, if not.
//
//////////////////////////////////////////////////////////////////////////
bool CIDERunLoader::Welcomed(CArrayChars* paszLines)
{
	CChars	sz;
	size	i;

	if (!mszProcessor.Empty() && !mszProcessor.Equals(mcClient.GetProcessorName()))
	{
		sz.Init("The emulator is a ");
		sz.Append(mcClient.GetProcessorName());
		sz.Append(" but the configuration is built for a ");
		sz.Append(mszProcessor);
		sz.Append('.');
		Fail(paszLines, sz.Text());
		sz.Kill();
		return false;
	}
	if (!mcClient.IsStopped())
	{
		Fail(paszLines, "The emulator was running before its program could be loaded.");
		return false;
	}

	for (i = 0; i < maszFiles.NumElements(); i++)
	{
		if (!LoadFile(maszFiles.GetText(i), *mauiAddresses.Get(i), paszLines))
		{
			Stop();
			return false;
		}
	}
	if (mcClient.Reset(true) == 0)
	{
		Fail(paszLines, "Could not start the loaded program.");
		return false;
	}
	mbReset = true;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// szFile sent to the emulator to load at uiAddress, as the debugger loads
// it (CIDEDebugger::LoadFile).  False, said in paszLines, if it can't be
// read or sent.
//
//////////////////////////////////////////////////////////////////////////
bool CIDERunLoader::LoadFile(const char* szFile, uint32 uiAddress, CArrayChars* paszLines)
{
	CFileUtil	cFileUtil;
	void*		pvData;
	size		uiSize;
	bool		bResult;
	CChars*		pszLine;

	pvData = cFileUtil.ReadAll(szFile, &uiSize);
	if (!pvData)
	{
		pszLine = paszLines->Add("Could not read ");
		mpcPaths->AppendShown(pszLine, szFile);
		pszLine->Append('.');
		return false;
	}
	bResult = (uiSize > 0) && (mcClient.Load(uiAddress, pvData, uiSize) != 0);
	free(pvData);
	if (!bResult)
	{
		pszLine = paszLines->Add("Could not load ");
		mpcPaths->AppendShown(pszLine, szFile);
		pszLine->Append(" into the emulator.");
		return false;
	}

	pszLine = paszLines->Add("Loaded ");
	pszLine->Append((uint32)uiSize)->Append(" bytes at $")->AppendHex((uint32)uiAddress, 6)->Append(" from ");
	mpcPaths->AppendShown(pszLine, szFile);
	pszLine->Append('.');
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// szMessage in paszLines; the loader is done with the emulator.
//
//////////////////////////////////////////////////////////////////////////
EIDERunLoad CIDERunLoader::Fail(CArrayChars* paszLines, const char* szMessage)
{
	paszLines->Add(szMessage);
	Stop();
	return IRL_Failed;
}


//////////////////////////////////////////////////////////////////////////
//
// Done with the emulator, loaded or not: nothing more is sent.
//
//////////////////////////////////////////////////////////////////////////
void CIDERunLoader::Stop(void)
{
	End();
	mbLoading = false;
}


//////////////////////////////////////////////////////////////////////////
//
// The channel let go, if it was connected.
//
//////////////////////////////////////////////////////////////////////////
void CIDERunLoader::End(void)
{
	if (mbClient)
	{
		mcClient.Kill();
		mbClient = false;
	}
	mcChannel.Kill();
	mcChannel.Init();
}


bool CIDERunLoader::IsLoading(void) const { return mbLoading; }
