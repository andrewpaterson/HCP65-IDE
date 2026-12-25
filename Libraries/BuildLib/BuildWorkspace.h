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
#ifndef __BUILD_WORKSPACE_H__
#define __BUILD_WORKSPACE_H__
#include "BaseLib/Chars.h"
#include "BaseLib/ArrayChars.h"
#include "BaseLib/ArrayInt.h"
#include "BaseLib/ArrayTemplate.h"
#include "VisualStudioLib/VcxSolution.h"
#include "BuildConfigurations.h"
#include "RunConfiguration.h"
#include "BuildCard.h"


#define BUILD_WORKSPACE_EXTENSION	".hcp65workspace"


//One solution of a workspace: the solution (or a project read as one), its build configurations and its startup
//project.
//
//The startup project is the one of the solution's applications (its projects that aren't static libraries) that is
//built into the solution's program and run, as Visual Studio's: an HCP65 build links it with the libraries and leaves
//the other applications out, and a run configuration without a tool runs what a GCC build made of it.  It is the
//project chosen (SetStartupProject, kept by name in the workspace file) or, with none chosen or the one chosen gone,
//the solution's first application.
class CBuildWorkspaceSolution
{
public:
	CChars					mszFile;
	CVcxSolution			mcSolution;
	bool					mbRead;
	CBuildConfigurations	mcConfigurations;
	CChars					mszStartupProject;	//The name of the project chosen, empty if none was.

	void		Init(void);
	void		Kill(void);
	bool		Open(const char* szFile);
	bool		Reopen(void);

	bool		IsApplication(size uiProject);
	size		NumApplications(void);
	size		GetStartupProject(void);
	const char*	GetStartupProjectName(void);
	bool		SetStartupProject(size uiProject);
	void		ReadStartupProject(void);
};


//One of the workspace's projects, once: a project two solutions both have (BaseLib) is the first's.
struct SBuildWorkspaceProject
{
	//noinspection LockConsistency: the projects are numbered again only with the indexing stopped (CIDECodeModel's Reset or Kill comes first).
	size	uiSolution;
	size	uiProject;		//Its index in that solution.
};


typedef CArrayTemplate<CBuildWorkspaceSolution*>	CArrayBuildWorkspaceSolutions;
typedef CArrayTemplate<SBuildWorkspaceProject>		CArrayBuildWorkspaceProjects;


//The solutions open together (a program's and the kernal it runs on), one of them the startup solution: the one
//debugged.  The workspace file (.hcp65workspace) lists them and which is the startup one, their paths relative to
//it, its run configurations, and the run configuration and build configuration chosen last:
//
//	<Workspace RunConfiguration="ModPlay" Configuration="Release|HCP65C816">
//		<Solution File="ModPlay\HCP65ModPlay.sln" Startup="true" StartupProject="HCP65ModPlay"/>
//		<Solution File="..\HCP65Lib\Kernal\HCP65Kernal.sln"/>
//		<RunConfiguration Name="ModPlay" Configuration="Release|HCP65C816" Tool="..\Emulator.exe" Arguments="--fill"/>
//	</Workspace>
//
//A solution's StartupProject is the application of its that was chosen as its startup project (see
//CBuildWorkspaceSolution); it is only written for a solution one was chosen for.
//
//Each solution has its own configurations (its solution configurations); one is chosen by name for all of them.
//Its projects are numbered once across the solutions (NumProjects), so a shared project is one project.  Built by a
//configuration name, a solution whose program another loads (a <Load> of the program's file) is built before it.
class CBuildWorkspace
{
protected:
	CChars							mszFile;		//The workspace file, empty if none has been read or written.
	CArrayBuildWorkspaceSolutions	mapcSolutions;
	size							muiStartup;		//MAX_SIZE with no solutions.
	CChars							mszConfiguration;	//The configuration chosen last, empty if none.
	CChars							mszRunConfiguration;	//The run configuration chosen last, empty if none.
	CArrayRunConfigurations			masRunConfigurations;
	bool							mbRunConfigurationApplied;	//One that says how to debug has been applied: the next is too, though it says nothing.
	CArrayChars						maszSharedFiles;	//The shared run configurations' files read or written: one whose run configuration has gone is deleted (Write).
	CArrayBuildWorkspaceProjects	masProjects;

public:
	void					Init(void);
	void					Kill(void);
	void					Clear(void);

	bool					Open(const char* szFile);
	bool					Read(const char* szFile);
	bool					Write(const char* szFile);
	const char*				GetFile(void) const;

	size					AddSolution(const char* szFile);
	bool					RemoveSolution(size uiSolution);
	bool					ReopenSolution(size uiSolution);
	size					FindSolution(const char* szFile);
	void					SetStartup(size uiSolution);
	size					GetStartup(void) const;
	bool					SetStartupProject(size uiSolution, size uiProject);
	size					GetStartupProject(size uiSolution);
	const char*				GetStartupProjectName(size uiSolution);
	void					SetConfiguration(const char* szConfiguration);
	const char*				GetConfiguration(void) const;
	void					SetRunConfigurationName(const char* szName);
	const char*				GetRunConfigurationName(void) const;

	size					NumRunConfigurations(void) const;
	CRunConfiguration*		GetRunConfiguration(size uiIndex);
	CRunConfiguration*		FindRunConfiguration(const char* szName);
	CRunConfiguration*		FindRunConfigurationBuilding(const char* szConfiguration);
	CRunConfiguration*		AddRunConfiguration(const char* szName, const char* szConfiguration);
	void					RemoveRunConfiguration(size uiIndex);
	void					SetRunConfigurations(CArrayRunConfigurations* pasConfigurations);
	void					AddDefaultRunConfigurations(void);
	bool					ApplyRunConfiguration(CRunConfiguration* pcRun, CChars* pszError);
	size					FindRunConfigurationSolution(CRunConfiguration* pcRun);
	void					GetRunConfigurationDirectory(CRunConfiguration* pcRun, CChars* pszDest);
	CRunConfiguration*		FindSolutionRunConfiguration(size uiSolution, const char* szConfiguration);
	bool					BuildConfigurationsEdited(CBuildWorkspaceSolution* pcSolution, CArrayChars* paszOld, CArrayChars* paszNew, CArrayChars* paszAdded, CArrayChars* paszRemoved, CArrayChars* paszKept);
	static char*			FindConfigurationRename(CArrayChars* paszOld, CArrayChars* paszNew, const char* szName);

	size					NumSolutions(void) const;
	CBuildWorkspaceSolution*	GetSolution(size uiSolution);
	CBuildWorkspaceSolution*	GetStartupSolution(void);

	size					NumProjects(void) const;
	SBuildWorkspaceProject*	GetProject(size uiIndex);
	CVcxSolutionProject*	GetSolutionProject(size uiIndex);
	CVcxSolution*			GetProjectSolution(size uiIndex);
	size					FindProject(size uiSolution, size uiProject);

	void					GetConfigurationNames(CArrayChars* paszDest);
	void					GetConfigurationNames(CArrayChars* paszDest, bool bPlatforms);
	CBuildConfiguration*	FindConfiguration(size uiSolution, const char* szName);
	CBuildConfiguration*	FindAnyConfiguration(const char* szName);
	void					UseCurrentConfigurationNames(void);
	CBuildConfiguration*	FindAnyConfiguration(const char* szConfiguration, const char* szPlatform);
	void					GetBuildOrder(const char* szConfiguration, CArrayInt* paiDest);
	bool					Loads(size uiSolution, size uiOther, const char* szConfiguration);
	bool					References(size uiSolution, size uiOther);
	void					GetCardPrograms(const char* szConfiguration, EBuildProgram eProgram, CArrayInt* paiDest);

protected:
	void					IndexProjects(void);
	size					GetSolutionInOrder(size uiIndex);
	void					ClearRunConfigurations(void);
	void					ReadSharedRunConfigurations(const char* szDirectory);
	bool					WriteSharedRunConfigurations(void);
	void					RemoveSupersededRunConfigurations(void);
	void					RemoveStaleRunConfigurations(void);
	void					AddImageCardFiles(CBuildConfiguration* pcDest, CBuildConfiguration* pcImage, const char* szProgram, const char* szCardPath);
};


void MakeRelativePath(const char* szDirectory, const char* szPath, CChars* pszDest);
void FullPathFrom(const char* szDirectory, const char* szPath, CChars* pszDest);


#endif // __BUILD_WORKSPACE_H__

