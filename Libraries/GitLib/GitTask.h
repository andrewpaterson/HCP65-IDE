/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela GitLib

Codaphela GitLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela GitLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela GitLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __GIT_TASK_H__
#define __GIT_TASK_H__
#include "BaseLib/ArrayChars.h"
#include "BaseLib/Chars.h"
#include "GitCommand.h"
#include "GitRepository.h"


//Something done to a repository that is one thing to the user and one or more git commands: a commit (which first adds
//the new files), a checkout over local changes (stash, checkout, unstash).  It runs without waiting (Start and Poll),
//so a window's tick can carry on, or is waited for (Run).  What was run, and what git said, is kept for a console.
//
//A task is written as its Next: called to start with and after each command, it gives the arguments of the next
//command, looking at how the last one went, or says there are no more.  A command that fails fails the task, with what
//git said of why, unless Next said it might (Allow); Next is still called, so it can undo what was done.
//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/git.md
class CGitTask
{
protected:
	CGitRepository*	mpcRepository;	//Not killed with the task.
	CChars			mszTitle;		//"Commit", as the status bar and the console name it.
	CGitCommand		mcCommand;
	CChars			mszConsole;
	CChars			mszErrors;		//Why it failed.
	CArrayChars		maszFiles;		//Files made for its commands to read, deleted with it.
	int				miStep;			//The commands started so far.
	bool			mbRunning;
	bool			mbFailed;
	bool			mbCancelled;
	bool			mbAllowed;		//The command running may fail without failing the task.

public:
	void			Init(CGitRepository* pcRepository, const char* szTitle);
	virtual void	Kill(void);

	bool			Start(void);
	bool			Poll(void);
	bool			Run(void);
	void			Cancel(void);
	virtual bool	CanCancel(void);

	CGitRepository*	GetRepository(void);
	bool			IsRunning(void) const;
	bool			Succeeded(void) const;
	bool			WasCancelled(void) const;
	const char*		GetTitle(void) const;
	const char*		GetConsole(void) const;
	const char*		GetErrors(void) const;
	void			GetProgress(CChars* pszDest);

protected:
	virtual bool	Next(CArrayChars* paszArguments) =0;

	void			Allow(void);
	void			Fail(const char* szError);
	void			FailAsSaid(void);
	bool			LastSucceeded(void);
	const char*		GetLastOutput(void);
	const char*		GetLastErrors(void);
	const char*		WriteFile(const char* szName, const char* szText, size uiLength);
	void			AddPathsFile(CArrayChars* paszArguments, const char* szName, CArrayChars* paszPaths);

private:
	bool			StartNext(void);
	void			Finished(void);
	void			AppendCommand(CArrayChars* paszArguments);
};


void AppendGitConsoleText(CChars* pszDest, const char* szText);


#endif // __GIT_TASK_H__

