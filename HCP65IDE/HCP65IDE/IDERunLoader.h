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
#ifndef __IDE_RUN_LOADER_H__
#define __IDE_RUN_LOADER_H__
#include "BaseLib/ArrayChars.h"
#include "BaseLib/ArrayUint32.h"
#include "BaseLib/Chars.h"
#include "ThreadLib/SharedMemoryChannel.h"
#include "EmulatorDebugLib/DebugClient.h"


class CIDEPaths;


enum EIDERunLoad
{
	IRL_Loading,	//Waiting for the emulator's channel, its welcome or the reset to run.
	IRL_Running,	//Loaded and let go: the emulator runs the program.
	IRL_Failed,		//Said why: the emulator is to be ended.
};


//Loads what an emulator Start Without Debugging runs (CIDERunning) as Start Debugging does: the run configuration's Load
//first files, then an image built for no card.  The emulator is started on a debug channel, holding before its first
//instruction; the loader connects, checks the emulator is for the configuration's processor, loads the files, resets it
//running and lets it go.  It doesn't end with the detach, so the Run tab keeps it, its output and its exit code.
//Design page: Docs/ide/design/debugger.md
class CIDERunLoader
{
protected:
	CSharedMemoryChannel	mcChannel;
	CDebugClient			mcClient;
	bool					mbClient;
	CChars					mszChannel;
	CChars					mszProcessor;		//The configuration's, which the emulator must be.
	CArrayChars				maszFiles;			//What is loaded, in order.
	CArrayUint32			mauiAddresses;		//Where each is loaded.
	CIDEPaths*				mpcPaths;			//How a path is shown.
	int64					miStartTime;
	bool					mbLoading;
	bool					mbReset;			//The files are in and the reset sent: let go once it runs.

public:
	void			Init(CIDEPaths* pcPaths);
	void			Kill(void);

	void			Start(const char* szProcessor, CArrayChars* paszFiles, CArrayUint32* pauiAddresses, CArrayChars* paszArguments);
	EIDERunLoad		Poll(CArrayChars* paszLines);
	bool			IsLoading(void) const;
	void			Stop(void);

protected:
	bool			Welcomed(CArrayChars* paszLines);
	bool			LoadFile(const char* szFile, uint32 uiAddress, CArrayChars* paszLines);
	EIDERunLoad		Fail(CArrayChars* paszLines, const char* szMessage);
	void			End(void);
};


#endif // __IDE_RUN_LOADER_H__
