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
#ifndef __IDE_PROFILE_RUN_H__
#define __IDE_PROFILE_RUN_H__
#include "BaseLib/Chars.h"
#include "Assembler65Lib/Asm65DebugInfo.h"
#include "Assembler65Lib/Asm65Profile.h"
#include "Assembler65Lib/Asm65ProfileRecorder.h"
#include "Assembler65Lib/Asm65ProfiledCore.h"
#include "BuildLib/HCP65Build.h"


//A profiled run's profile (Run.Profile): the configuration's profile file read if it is there, and the program's
//functions and lines from its map and line table beside it (<program>.map and <program>.debug), as the emulator is
//told them (GetProgram).  When the run's counts come they are added and the file written (Save): a function whose
//code changed since forgets what the file had of it (its fingerprint).
//
//A module's (a driver's) line table is from its start but its map at its link's addresses (from __text_start,
//GetModuleBase): the line table is moved to the map's, and the debugger moves the program to where the kernal loads
//it (CAsm65ProfileProgram::Move).
//Design page: Docs/ide/design/debugger.md
class CIDEProfileRun
{
protected:
	CAsm65Profile			mcProfile;
	CAsm65ProfileRecorder	mcRecorder;
	CAsm65DebugInfo			mcDebug;
	CChars					mszFile;
	bool					mbReady;
	uint32					muiModuleBase;		//A module's link address (its map's __text_start), 0 for a program.

public:
	void					Init(void);
	void					Kill(void);

	bool					Prepare(const char* szProgram, bool bModule, const char* szProfile, const char* szRegisterLetters, CChars* pszMessage);
	uint32					GetModuleBase(void) const;
	CAsm65ProfileProgram*	GetProgram(void);
	bool					Save(CAsm65ProfileCounts* pcCounts, CChars* pszMessage);
	void					Clear(void);
	bool					IsReady(void) const;
	CAsm65Profile*			GetProfile(void);
	const char*				GetFile(void) const;
};


#endif // __IDE_PROFILE_RUN_H__

