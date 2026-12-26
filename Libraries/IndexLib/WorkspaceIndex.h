/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela IndexLib

Codaphela IndexLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela IndexLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela IndexLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __WORKSPACE_INDEX_H__
#define __WORKSPACE_INDEX_H__
#include "BaseLib/Chars.h"
#include "BaseLib/HashMapString.h"
#include "BaseLib/HashSetString.h"
#include "BaseLib/ArrayChars.h"
#include "BaseLib/ArrayTemplatePtr.h"
#include "BaseLib/Mutex.h"
#include "BaseLib/SharedMutex.h"
#include "ThreadLib/WorkerThreadJobs.h"
#include "CppCompilerLib/Config.h"
#include "CppCompilerLib/Project.h"
#include "CppCompilerLib/PPHeaderCache.h"
#include "CppCompilerLib/CppTokeniser.h"
#include "CppCompilerLib/CPPSyntaxTree.h"
#include "CppCompilerLib/CPPHeaderIndex.h"
#include "CppCompilerLib/CppParser.h"
#include "CppCompilerLib/CPP65UnitWorkspace.h"
#include "CppCompilerLib/CPPIndex.h"
#include "VisualStudioLib/VcxSolution.h"
#include "BuildLib/BuildWorkspace.h"
#include "SymbolTable.h"
#include "ReferenceResolver.h"
#include "WorkspaceIncludes.h"
#include "DocsSite.h"
#include "IndexTimes.h"
#include "BaseLib/ThreadRole.h"
#include "CppCompilerLib/CPPSemanticPass.h"


THREAD_NAME(Indexing);		//The workspace's indexing threads, CWorkspaceIndex::mcJobs.


//A problem a build would give in one file of a unit: a preprocessor's message, the parser's or a check's error, or a
//check's warning, at its line and column in the file (from 0).
struct SUnitProblem
{
	int32	iLine;
	int32	iColumn;
	bool	bWarning;
	CChars	szMessage;

	void	Kill(void) { szMessage.Kill(); }
};


typedef CArrayTemplate<SUnitProblem>	CArrayUnitProblems;


class CCPPSemanticPass;
//A file preprocessed and parsed as its project builds it.
class CParsedUnit
{
public:
	CTranslationUnit*	mpcUnit;
	CCPPTokeniser		mcTokeniser;
	CCPPSyntaxTree		mcTree;
	bool				mbTree;		//The tree is made once the unit is tokenised.
	CCPPParser			mcParser;	//Kept as long as the tree (mbTree): a header declaration it left unparsed is parsed when it is first looked up.
	CCPPHeaderIndex*	mpcHeaderIndex;	//Set before it is parsed: its project's header declarations, which it adds to (mbAddsHeaders) or leaves unparsed until
	bool				mbAddsHeaders;	//they are used; NULL to parse them all.
	bool				mbReadsHeaders;
	//noinspection LockConsistency: each parse has a unit of its own.
	CArrayChars			maszWholeHeaders;	//The headers no declaration of which is left unparsed (AddWholeHeader, and those with texts of their own).
	bool				mbContents;	//Its contents were given, not read from its file.
	CCPPCompileOptions	mcOptions;	//How its project's build configuration compiles it: a check of it is made with them,
	//noinspection LockConsistency: each parse has a unit of its own.
	CCPPTarget*			mpcTarget;	//and for what it compiles it for (the host unless it is an HCP65 configuration).
	CCPP65UnitWorkspace*	mpcWorkspace;	//What its tokens and its tree are allocated from, kept from unit to unit by its thread (Init); NULL for memory of their own.
	CArrayHeaderOverrides	masHeaderTexts;	//The headers it was preprocessed with from texts of their own (ParseUnit's szHeaderText and paszHeaderTexts): each pcOverride is its own.

	void	Init(CCPP65UnitWorkspace* pcWorkspace = NULL);
	void	Kill(void);
	void	KillHeaderTexts(void);
	void	AddHeaderText(CHeaderFile* pcHeader, const char* szText);
	void	AddWholeHeader(const char* szFileName);

	bool	Check(CCPPSemanticPass* pcPass, bool bKeep, CCPPTarget* pcTarget = NULL);
	void	FindProblems(const char* szMessages, const char* szFileName, bool bWarnings, CArrayUnitProblems* pasDest);

protected:
	void	AddMessageProblems(const char* szMessages, const char* szFileName, CArrayUnitProblems* pasDest);
	void	AddErrorProblems(CCPPErrors* pcErrors, const char* szFileName, bool bWarning, CArrayUnitProblems* pasDest);
};


//With lazy headers, how many of a project's units record their headers' declarations, one after another, before its
//others are started (CWorkspaceIndex::RunProjectJobs).  The second and later ones add the headers the first doesn't include.
#define WORKSPACE_INDEX_RECORDING_UNITS	4


class CWorkspaceIndex;
//A file to index on a worker thread.
struct SWorkspaceIndexJob
{
	CWorkspaceIndex*	pcIndex;
	size				uiIndex;		//In the index's jobs.
	//noinspection LockConsistency: set before the job is in mapsJobs and not changed after; the jobs are freed once the threads are waited for.
	size				uiProject;		//The workspace's.
	CChars				szFileName;
	bool				bHeader;		//A header no unit included, indexed as a unit of its own (AddHeaderJobs).
	size				uiUnit;			//Its place among its project's units (not a bHeader).
	bool				bRecords;		//With lazy headers, one of its project's first: it records its headers' declarations, and the units after it are run once it is parsed (RunProjectJobs).
	bool				bReady;			//Given to the threads and taken by none yet (RunJob, TakeJob), with mcCountsMutex.
	CCPPIndexUnit*		pcGathered;		//Its names, gathered and waiting for the jobs before it to be merged (MergeJobs).
};


typedef CArrayTemplatePtr<SWorkspaceIndexJob>	CArrayWorkspaceIndexJobs;
typedef CArrayTemplatePtr<CProject>				CArrayWorkspaceProjects;


//A documentation page of the workspace (a Markdown item of a project) and what its spans name.
struct SWorkspacePage
{
	CChars					szFile;			//Its full path.
	size					uiProject;		//The workspace's.
	CArrayPageReferences	asReferences;	//Its references and the plain spans that could be (CReferenceResolver::
											//ResolvePage), a link's file a full path and its psSymbol NULL.
};


typedef CArrayTemplatePtr<SWorkspacePage>		CArrayWorkspacePages;


//A file that is no project's item: what CWorkspaceIndex::FindProjectOfFile says, and what a workspace project index
//holds for one (before, it was SOLUTION_EXPLORER_NO_PROJECT, or MAX_SIZE written bare).
#define WORKSPACE_NO_PROJECT	MAX_SIZE


//Full paths, whatever their case, to a workspace project's index.
typedef CHashMapString<int32, SArrayNaturalSize, SHashOfTextIgnoreCase>	CWorkspaceProjectFiles;


//What a page's references are resolved by, while pages are resolved: the index as it is (cLive, its files aszFiles)
//and the website's table if there is one (bSite): see CWorkspaceIndex::StartResolving.
struct SWorkspaceResolvers
{
	//noinspection LockConsistency: each caller's own, on its stack.
	CSymbolTable		cLive;
	CArrayChars			aszFiles;
	CReferenceResolver	cLiveResolver;
	CReferenceResolver	cSiteResolver;
	bool				bSite;
};


//The C++ of a workspace's solutions as their build configuration compiles it: each file preprocessed and parsed with
//its project's include directories and defines, as MSVC would see them, and an index (CCPPIndex) of every name the
//projects' .cpp and .c files declare and use, built on worker threads (StartIndexing), and then of each header a project
//lists that none of them included, read as a unit of its own (a class nothing uses yet is still in the index, and on the
//website a reference can name it).  Projects are the workspace's,
//each once however many solutions have it.  The HCP65 IDE's code model is one (CIDECodeModel); a program without a
//window can index a workspace with one too, the same way.
//The projects' Markdown items are its documentation pages: once the C++ is indexed each page's references to code
//([`CShape::Init`]) are resolved (CReferenceResolver) and become places of what they name, of usage type
//CPPUT_Documentation, so Find Usages and Rename see them.  What the workspace doesn't have can be resolved from the
//website's symbol table (SetSiteSymbols, found beside the mkdocs.yml FindDocsSite finds): such a reference links, but
//is no place in the index.
class CWorkspaceIndex
{
protected:
	CBuildWorkspace*			mpcWorkspace;
	//noinspection LockConsistency: SetConfiguration calls Reset first, which stops the jobs and waits for the projects' users.
	CChars						mszConfiguration;		//The build configuration, "Release|HCP65C816"; each solution builds its own solution configuration for it.
	CChars						mszHostConfiguration;	//What a solution without it is read in, unless its first is a 65's; empty for its first.
	CArrayChars					maszSystemDirectories;	//Where the compiler's own headers are ($(IncludePath)).
	bool						mbSystemDirectoriesMissing;	//Some that are needed aren't on this machine.
	CArrayChars					maszGCCDirectories;		//GCC's own headers for Linux, a GCC configuration's (a WSL distribution's on Windows),
	bool						mbGCCDirectoriesFound;	//looked for when a GCC configuration's project is first read (FindGCCDirectories).
	CChars						mszLibc65;				//The HCP65 compiler's own headers (SetLibc65Directory), empty if it wasn't said: for a solution that builds no Libc65.

	CArrayWorkspaceProjects		mapcProjects;			//A CppCompilerLib project for each of the workspace's, NULL until used.
	CPPHeaderCache				mcHeaderCache;			//Headers' preprocessed output, kept for all the units.
	CMutex						mcProjectsMutex;		//The projects, their libraries and units are made one thread at a time.

	//noinspection LockConsistency: changed holding mcIndexMutex, and every query holds it shared; GetIndex only gives its address.
	CCPPIndex					mcIndex;
	CSharedMutex				mcIndexMutex;			//The index, the includers and the pages: shared by readers, alone by the merges.
	THREAD_ROLE(Indexing);
	//noinspection SharedPool: whoever waits wants all the indexing done, and none starts while the IDE's edits thread is busy (WaitForProjectUsers).
	CWorkerThreadJobs			mcJobs;
	bool						mbJobs;
	int							miThreads;				//The worker threads StartIndexing runs (SetThreads).
	int							miIndexingDelay;		//Milliseconds each unit waits, parsed, before it is merged, for checking.  With mcCountsMutex.
	CArrayTemplatePtr<CCPP65UnitWorkspace>	mapcUnitWorkspaces;	//Those no index thread is parsing a unit with (TakeUnitWorkspace), with mcUnitWorkspacesMutex.
	CMutex						mcUnitWorkspacesMutex;
	//noinspection LockConsistency: the header jobs are added holding mcIndexMutex, and the readers on other threads hold it shared.
	CArrayWorkspaceIndexJobs	mapsJobs;				//Made and freed on the thread that starts and stops the indexing, but the headers' jobs added
	bool						mbHeadersQueued;		//by the last unit's thread (AddUnincludedHeaders, with mcIndexMutex held alone; mbHeadersQueued).
														//Kept as long as the index they made (KillJobRecords): mcIncluders names them.
	size						muiIndexings;			//How many times the index has been started (StartIndexing).
	CHashMapString<int32>		mcIncluders;			//A file to the first indexed unit that included it (the job's index).
	size						muiMerged;				//The jobs merged into the index, in their order (MergeJobs, with mcIndexMutex).
	size						muiGathered;			//The jobs gathered, merged or waiting for the ones before them (with mcIndexMutex).
	size						muiIndexChanges;		//Counts each change to the index (with mcIndexMutex held alone): what is
														//worked out from it can tell it is out of date (GetIndexChanges).
	CArrayChars					maszUnparsed;			//The units whose last parse had errors, by full path (with mcUnparsedMutex): no
	CMutex						mcUnparsedMutex;		//check sees what the parser skipped (GetUnparsedUnits).

	//The indexing's progress, asked on every tick of the IDE's UI thread, so with a mutex of their own: never waiting
	//for the index's, which a merge or an analysis holds.  Taken after mcIndexMutex when both are, never before it.
	CMutex						mcCountsMutex;
	size						muiIndexed;				//The units indexed,
	size						muiToIndex;				//of these (mapsJobs' count once they are all made).
	bool						mbCancelled;			//The jobs not started yet do nothing (KillJobs).
	size						muiFirstReady;			//No job before this one is ready (TakeJob).
	CArrayInt					maiProjectJobs;			//Each workspace project's jobs not done yet, for mbForgetFinishedProjects.
	bool						mbForgetFinishedProjects;	//A project's headers are forgotten once its jobs are done (SetForgetFinishedProjects).
	CArrayChars					maszProblems;			//What the units indexed couldn't include, each once, until taken (TakeIndexingProblems).
	CHashSetString<>			mcProblems;				//Every one found since the index was started.
	size						muiProblemUnits;		//How many units had any.
	int64						miIndexStart;			//When the index was started (GetDebugTickCount),
	int64						miIndexEnd;				//and when its last unit was done, -1 until then.
	bool						mbPagesIndexed;			//The pages' references are resolved; false from StartIndexing until then.

	CArrayWorkspacePages		mapsPages;				//The workspace's documentation pages (with mcIndexMutex).
	CSymbolTable				mcSiteTable;			//The website's symbol table, for what the workspace doesn't have,
	CArrayChars					maszSiteFiles;			//the files its references can name,
	CChars						mszSiteRoot;			//the folder they are relative to (ending in a separator),
	bool						mbSiteSymbols;			//and whether it was read (SetSiteSymbols).
	CChars						mszDocsSite;			//The website's mkdocs.yml (SetDocsSite), empty if there is none.
	CDocsSite					mcDocsSite;				//Its map of the pages (links between them, snippets), read by SetDocsSite.

	//noinspection LockConsistency: set once, in Init (the code model's, hcp65index's), before the indexing thread is started.
	CCPPIndexUnitChecks*		mpcUnitChecks;			//Checks of each unit as it is gathered (SetUnitChecks: the Analyse command's), NULL for none.

	//noinspection LockConsistency: set before the indexing is started (hcp65index -times), as mpcUnitChecks.
	bool						mbTimes;				//The indexing's phases are timed and its units' tokens counted (SetTimes),
	CIndexTimes					mcTimes;				//into this.
	//noinspection LockConsistency: set before the indexing is started, as mbTimes.
	bool						mbLazyHeaders;			//A project's units but its first leave the header declarations they don't use unparsed (SetLazyHeaders).
	//noinspection LockConsistency: made before the jobs are run; each does its own locking.
	CArrayTemplatePtr<CCPPHeaderIndex>	mapcHeaderIndices;	//Each workspace project's header declarations, as its first units parsed them (WORKSPACE_INDEX_RECORDING_UNITS).
	CArrayInt					maiHeadersRecorded;		//Whether each project's have been recorded since they were last dropped (DropHeaderRecords), with mcCountsMutex.

	//noinspection LockConsistency: found on the window's thread before the edits thread is given work, and forgotten once it is waited for (ForgetProjectFiles).
	CWorkspaceProjectFiles		mcProjectFiles;			//Each project item's full path, in any case, to its project's index (FindProjectOfFile), in the projects' order.
	//noinspection LockConsistency: as mcProjectFiles.
	bool						mbProjectFiles;			//They have been found since the workspace last changed (FindProjectFiles).

public:
	void			Init(CBuildWorkspace* pcWorkspace);
	void			Kill(void);

	void			SetConfiguration(const char* szConfiguration);
	void			SetHostConfiguration(const char* szConfiguration);
	void			SetThreads(int iThreads);
	void			SetIndexingDelay(int iMilliseconds);
	int				GetThreads(void) const;
	static int		ThreadsForMemory(uint64 uiAvailable);
	void			SetForgetFinishedProjects(bool bForget);
	void			SetUnitChecks(CCPPIndexUnitChecks* pcChecks);
	void			SetTimes(bool bTimes);
	void			SetLazyHeaders(bool bLazyHeaders);
	void			PrintTimes(CChars* pszDest);
	virtual void	Reset(void);
	void			DescribeProjectSettings(size uiProject, CChars* pszDest);
	const char*		GetConfiguration(void) const;
	const char*		GetSolutionConfiguration(size uiSolution);
	void			AddDefaultSystemDirectories(void);
	bool			IsMissingGCCDirectories(void);
	void			SetLibc65Directory(const char* szDirectory);
	CArrayChars*	GetSystemDirectories(void);
	bool			IsMissingSystemDirectories(void) const;

	virtual void	StartIndexing(void);
	void			WaitForIndexing(void);
	void			GetIndexingProgress(size* puiIndexed, size* puiToIndex);
	void			TakeIndexingProblems(CArrayChars* paszDest);
	size			NumIndexingProblemUnits(void);
	void			GetUnparsedUnits(CArrayChars* paszDest);
	void			GetProgramFiles(CArrayChars* paszDest);
	int64			GetIndexingMilliseconds(void);
	bool			IsIndexing(void);
	size			NumIndexings(void) const;
	size			NumCachedHeaders(void) const;
	void			SetHeaderText(const char* szFileName, const char* szText);
	void			UseHeaderRecords(CParsedUnit* pcUnit, size uiProject, bool bRecord);
	bool			HasHeaderRecords(size uiProject);
	size			NumHeaderRecords(void);
	bool			GetIncluder(const char* szFileName, size* puiProject, CChars* pszUnit);
	void			ReindexAll(void);
	CCPPIndex*		GetIndex(void);
	size			GetIndexChanges(void);

	SWorkspaceIndexJob*	TakeJob(void);
	void			IndexUnit(SWorkspaceIndexJob* psJob);
	void			WaitIndexingDelay(void);
	CCPP65UnitWorkspace*	TakeUnitWorkspace(void);
	void					GiveBackUnitWorkspace(CCPP65UnitWorkspace* pcWorkspace);
	void					KillUnitWorkspaces(void);
	size					NumUnitWorkspaces(void);
	bool			IsIndexedByAnother(const char* szFileName, size uiJob);

	bool			SetSiteSymbols(const char* szTable, const char* szFiles, const char* szRoot);
	bool			SetDocsSite(const char* szMkdocsFile);
	const char*		GetDocsSite(void) const;
	CDocsSite*		GetDocsSiteMap(void);
	virtual bool	FindDocsSite(CChars* pszMkdocsFile);
	bool			HasSiteSymbols(void) const;
	void			IndexPages(void);
	void			ReindexPages(void);
	bool			IndexPage(const char* szFileName, const char* szText);
	size			NumPages(void);
	size			FindProjectOfFile(const char* szFileName);
	CBuildWorkspaceSolution*	FindSolutionOfFile(const char* szFileName, bool* pbHas);
	bool			IsTestData(const char* szFileName);
	bool			IsExported(const char* szFileName);
	bool			IsNeededInclude(const char* szFileName, const char* szInclude);
	bool			SetNeededIncludes(const char* szFileName, CArrayChars* paszIncludes);
	bool			IsSolutionFile(const char* szFileName, bool bExported);
	size			NumProjects(void);
	const char*		GetProjectName(size uiProject);
	size			NumProjectFiles(void);
	const char*		GetProjectFile(size uiIndex);
	size			FindProjectFileIndex(const char* szFileName);
	virtual void	ForgetProjectFiles(void);
	bool			ParseUnit(size uiProject, const char* szFileName, const char* szContents, CParsedUnit* pcDest, CChars* pszErrors, const char* szHeaderFile = NULL, const char* szHeaderText = NULL, CArrayChars* paszHeaderFiles = NULL, CArrayChars* paszHeaderTexts = NULL);
	void			GetPageFiles(CArrayChars* paszDest);
	bool			IsPage(const char* szFileName);
	size			GetPageReferences(const char* szFileName, CArrayPageReferences* pasDest);
	bool			FindPageReference(const char* szFileName, int iLine, int iColumn, CChars* pszFile, int* piLine);
	static bool		IsPageFile(const char* szFileName);

	bool			FindIncludeFile(size uiProject, const char* szIncluder, const char* szName, bool bSystem, CChars* pszDest, bool bNext = false);
	size			FindIncludesIn(const char* szFileName, const char* szText, CArrayWorkspaceIncludes* pasDest);
	size			FindIncludesInHeld(const char* szFileName, const char* szText, CArrayWorkspaceIncludes* pasDest);
	bool			MakeIncludeName(const char* szIncluder, const char* szTarget, CChars* pszDest);
	size			FindNeeds(const char* szUser, CArrayChars* paszDeclared, CArrayWorkspaceNeeds* pasDest);
	size			FindNeedsHeld(const char* szUser, CArrayChars* paszDeclared, CArrayWorkspaceNeeds* pasDest);
	static bool		IsTypedefOf(CHashSetString<>* pcTypedefs, int iFile, const char* szKey, CChars* pszScratch);
	void			FindWrittenNames(CWrittenNames* pcDest);
	size			FindMacroNeeds(CArrayChars* paszDeclared, CArrayWorkspaceNeeds* pasDest);
	size			FindFileMacroNeeds(const char* szFile, CArrayWorkspaceNeeds* pasDest);
	void			FindWrittenNamesHeld(CWrittenNames* pcDest);

protected:
	virtual void			WaitForProjectUsers(bool bForget);
	void					KillHeaderIndices(void);
	void					DropHeaderRecords(void);
	void					SetHeadersRecorded(size uiProject);
	void					RunJobs(size uiJobs);
	void					RunJob(SWorkspaceIndexJob* psJob);
	void					RunProjectJobs(SWorkspaceIndexJob* psRecorded);
	void					CountProjectJob(size uiProject);
	void					ForgetProjectHeaders(size uiProject);
	virtual void			UnitIndexed(const char* szFileName, size uiIndexed, size uiToIndex);
	virtual void			UnitParsed(const char* szFileName, CParsedUnit* pcUnit);
	void					GatherUnit(CParsedUnit* pcUnit, CCPPIndexUnit* pcDest, CCPPIndexedFiles* pcIndexed);
	SWorkspaceIndexJob*		FindIncluder(const char* szFileName);
	SWorkspaceIndexJob*		FindIncluderHeld(const char* szFileName);
	void					ForgetIncluder(const char* szUnit);
	CTranslationUnit*		AddUnit(size uiProject, const char* szFileName);
	CProject*				GetProject(size uiProject);
	CArrayChars*			FindGCCDirectories(void);
	CVcxConfiguration*		GetProjectConfiguration(size uiProject);
	CBuildConfiguration*	FindBuildConfiguration(size uiSolution);
	void					AddCompilerDefines(CVcxConfiguration* pcConfiguration, CConfig* pcConfig);
	void					AddGCCDefines(CConfig* pcConfig);
	void					AddTargetDefines(size uiProject, CVcxConfiguration* pcConfiguration, CConfig* pcConfig);
	CBuildConfiguration*	FindProjectBuildConfiguration(size uiProject);
	size					FindIncludeProject(const char* szIncluder);
	size					FindIncludeProjectHeld(const char* szIncluder);
	size					FindIncludesInProject(size uiProject, const char* szFileName, const char* szText, CArrayWorkspaceIncludes* pasDest);
	void					GetIncludeDirectories(size uiProject, const char* szIncluder, bool bSystem, CArrayChars* paszDest);
	int						FindDeclaringFile(CCPPIndexSymbol* pcSymbol);
	bool					FindSystemDirectories(size uiProject, CArrayChars* paszDest);
	bool					FindLibc65(size uiProject, CBuildConfiguration* pcBuild, CArrayChars* paszDest);
	void					SetOwnOptions(size uiProject, CCPPCompileOptions* pcOptions);
	void					NoteParse(const char* szFileName, bool bErrors);
	int64					StartTime(void);
	void					AddTime(EIndexPhase ePhase, int64 iStart);
	void					KillProjects(void);
	void					KillJobs(void);
	void					StopJobs(void);
	void					KillJobRecords(void);
	void					AddPages(void);
	void					KillPages(void);
	SWorkspacePage*			FindPage(const char* szFileName);
	void					GetResolvableFiles(CArrayChars* paszDest);
	void					ResolvePage(SWorkspacePage* psPage, const char* szText, CReferenceResolver* pcLive, CReferenceResolver* pcSite);
	void					FindProjectFiles(void);
	void					StartResolving(SWorkspaceResolvers* psResolvers);
	void					StopResolving(SWorkspaceResolvers* psResolvers);
	void					AddPagePlaces(CCPPIndexUnit* pcUnit, const char* szPage, SPageReference* psReference, CReferenceResolver* pcLive);
	void					AddPagePlace(CCPPIndexUnit* pcUnit, SSymbolTableEntry* psEntry, const char* szPage, int iLine, int iColumn, int iLength);
	size					AddHeaderJobs(void);
	bool					AddUnincludedHeaders(void);
	void					MergeJobs(void);
	void					MergeJob(SWorkspaceIndexJob* psJob);
};


bool IsIndexedSourceFile(const char* szFileName);
bool IsIndexedHeaderFile(const char* szFileName);
bool IsSameWorkspaceFile(const char* szFileName, const char* szOther);
bool EndsWithWorkspaceFile(const char* szFileName, const char* szEnd);


#endif // __WORKSPACE_INDEX_H__

