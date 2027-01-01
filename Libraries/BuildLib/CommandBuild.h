/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela BuildLib

Codaphela BuildLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela BuildLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela BuildLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __COMMAND_BUILD_H__
#define __COMMAND_BUILD_H__
#include "ThreadLib/Process.h"
#include "Build.h"


//A program a build runs, with what to call it while it runs.
struct SBuildCommand
{
	int			iBeside;		//Runs beside the commands next to it of the same number; 0 runs alone.
	CChars		szExecutable;
	CArrayChars	aszArguments;
	CChars		szDirectory;
	CChars		szDescription;
};


typedef CArrayTemplate<SBuildCommand>	CArrayBuildCommands;


//A command running.
struct SBuildRunning
{
	size		uiCommand;
	CProcess	cProcess;
	CArrayChars	aszLines;	//What one run beside others has written, kept until it exits.
};


typedef CArrayTemplate<SBuildRunning>	CArrayBuildRunning;


//A build that runs programs (compilers, linkers), each in its own process, until one fails (exits with other than 0).
//They are started in the order they were added, one after another but for those that say they can run beside each other
//(SBuildCommand::iBeside), as a solution's compiles can: as many of them run at once as SetAtOnce says.  After one fails
//no more are started, and those running finish.
//
//What they write is the build's output: a program running alone has its description added as it starts and its lines as
//it writes them; one run beside others has both added together once it exits, so its lines aren't mixed with theirs.  A
//subclass says what to run (AddCommands).
class CCommandBuild : public CBuild
{
protected:
	CArrayBuildCommands	masCommands;
	size				muiNext;		//The next to start.
	CArrayBuildRunning	masRunning;
	int					miAtOnce;		//How many run at once at most (SetAtOnce).
	bool				mbFailed;		//One failed: the build has once those running have exited.
	bool				mbCancel;		//Cancel stopped the programs running: Poll says so once they have gone.

public:
			void			Init(CVcxSolution* pcSolution, CBuildConfiguration* pcConfiguration, const char* szRoot) override;
			void			Kill(void) override;

			bool			Start(CArrayChars* paszLines) override;
			bool			Poll(CArrayChars* paszLines) override;
			void			Cancel(void) override;

			void			SetAtOnce(int iAtOnce);
			SBuildCommand*	AddCommand(const char* szExecutable, const char* szDirectory, const char* szDescription);
			SBuildCommand*	AddMakefileCommand(SBuildProject* psProject);
			void			RemoveLastCommand(void);
			size			NumCommands(void) const;
			SBuildCommand*	GetCommand(size uiIndex);

protected:
	virtual	bool			AddCommands(CArrayChars* paszLines) =0;
			bool			Continue(CArrayChars* paszLines);
			bool			CanStartNext(void);
			bool			StartCommand(CArrayChars* paszLines);
			bool			PollCommand(SBuildRunning* psRunning, CArrayChars* paszLines);
			void			ClearRunning(void);
			void			ClearCommands(void);
};


#endif // __COMMAND_BUILD_H__

