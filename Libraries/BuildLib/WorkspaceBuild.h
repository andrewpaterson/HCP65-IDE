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
#ifndef __WORKSPACE_BUILD_H__
#define __WORKSPACE_BUILD_H__
#include "BaseLib/ArrayInt.h"
#include "BuildWorkspace.h"
#include "SolutionBuild.h"


//Told as each solution of a workspace build has built (CWorkspaceBuild): what is done with what it built, its
//listings read, its program put on its card.  False stops the build, as failed.
class CWorkspaceBuildListener
{
public:
	virtual bool	SolutionBuilt(size uiSolution, CBuildConfiguration* pcConfiguration, CArrayChars* paszLines) = 0;
};


//A workspace's solutions built in a configuration, each in turn in the workspace's build order (the kernal before the
//programs that run on it: CBuildWorkspace::GetBuildOrder), by one CSolutionBuild, with a line naming each when there
//is more than one.  It is polled, as each build is: the IDE polls it on its window's tick and hcp65build waits on it.
//A solution that fails builds no more.
class CWorkspaceBuild
{
protected:
	CSolutionBuild				mcBuild;
	CArrayInt					maiOrder;		//The solutions built, in order.
	size						muiStep;		//The one being built, NumSteps once the last has finished.
	CBuildWorkspace*			mpcWorkspace;
	CChars						mszConfiguration;
	CChars						mszLibc65;
	CChars						mszLayouts;
	CWorkspaceBuildListener*	mpcListener;
	bool						mbStopped;		//The listener stopped it.

public:
	void				Init(void);
	void				Kill(void);

	void				SetRebuild(bool bRebuild);
	void				SetNoProfile(bool bNoProfile);
	void				SetDelay(int iMilliseconds);
	bool				Start(CBuildWorkspace* pcWorkspace, const char* szConfiguration, const char* szLibc65Directory, const char* szLayoutsFile, CWorkspaceBuildListener* pcListener, CArrayChars* paszLines);
	bool				Poll(CArrayChars* paszLines);

	bool				IsRunning(void);
	EBuildState			GetState(void) const;
	float				GetFraction(void) const;
	size				NumSteps(void) const;
	CSolutionBuild*		GetSolutionBuild(void);
	void				Cancel(void);
	void				Clear(void);

protected:
	bool				StartStep(CArrayChars* paszLines);
	void				FinishSteps(CArrayChars* paszLines);
};


#endif // __WORKSPACE_BUILD_H__

