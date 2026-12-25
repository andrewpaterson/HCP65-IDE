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
#include "BaseLib/ArrayRecords.h"
#include "BaseLib/NativeThread.h"
#include "BaseLib/TextFile.h"
#include "IndexLib/MarkdownHighlighter.h"
#include "IndexLib/MarkdownParser.h"
#include "BaseLib/ConstructorCall.h"
#include "BaseLib/PointerFunctions.h"
#include "CppCompilerLib/CPPSemanticPass.h"
#include "IDECodeModel.h"


//////////////////////////////////////////////////////////////////////////
//
// szText NULL: the file is read.
//
//////////////////////////////////////////////////////////////////////////
void SIDEEditedFile::Init(size uiProject, const char* szFileName, const char* szText, size uiChanges, bool bHighlight, bool bIndex)
{
	this->uiProject = uiProject;
	this->szFileName.Init(szFileName);
	bText = szText != NULL;
	this->szText.Init(bText ? szText : "");
	this->uiChanges = uiChanges;
	this->bHighlight = bHighlight;
	this->bIndex = bIndex;
	bIndexed = false;

	bUnit = false;
	uiUnitProject = 0;
	szUnit.Init();
	szUnitText.Init();
	bUnitText = false;

	acHighlights.Init();
	bHighlighted = false;
	asSyntaxRanges.Init();
	cOutline.Init();
	pcMarkdown = NULL;
	bCheck = false;
	cProblems.Init();
	bChecked = false;
}


//////////////////////////////////////////////////////////////////////////
//
// The file (a header) is parsed in the unit szUnit, from szText (NULL:
// the unit is read).
//
//////////////////////////////////////////////////////////////////////////
void SIDEEditedFile::SetUnit(size uiProject, const char* szUnit, const char* szText)
{
	bUnit = true;
	uiUnitProject = uiProject;
	this->szUnit.Set(szUnit);
	bUnitText = szText != NULL;
	szUnitText.Set(bUnitText ? szText : "");
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SIDEEditedFile::Kill(void)
{
	cProblems.Kill();
	SafeKill(pcMarkdown);
	cOutline.Kill();
	asSyntaxRanges.Kill();
	acHighlights.Kill();
	szUnitText.Kill();
	szUnit.Kill();
	szText.Kill();
	szFileName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The files are freed and the array emptied; it can be used again.
//
//////////////////////////////////////////////////////////////////////////
void KillIDEEditedFiles(CArrayIDEEditedFiles* papsFiles)
{
	size			i;
	SIDEEditedFile*	psFile;

	for (i = 0; i < papsFiles->NumElements(); i++)
	{
		psFile = papsFiles->GetPtr(i);
		psFile->Kill();
		free(psFile);
	}
	papsFiles->ReInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void IDEEditsJob(void* pvData)
{
	((CIDECodeModel*)pvData)->RunEditsThread();
}


//////////////////////////////////////////////////////////////////////////
//
// The edited files in papsFiles (which is emptied; the model has them
// now) worked out, in order: with bNow on this thread, otherwise on the
// edits thread, so the UI isn't held up while the user types.  Take them
// back with TakeEditedFiles, for their highlights; files given before and
// not taken are forgotten.  The index can be asked meanwhile: it has a
// file's old places until the file is merged.  Call it once the indexing
// has finished (IsIndexing) if any file is to be indexed, with each
// changed header's text already set (SetHeaderText).
//
//////////////////////////////////////////////////////////////////////////
void CIDECodeModel::ProcessEditedFiles(CArrayIDEEditedFiles* papsFiles, bool bNow)
{
	size	i;

	WaitForEditedFiles();
	KillIDEEditedFiles(&mapsEdited);
	for (i = 0; i < papsFiles->NumElements(); i++)
	{
		mapsEdited.Add(papsFiles->GetPtr(i));
	}
	papsFiles->ReInit();
	if (mapsEdited.NumElements() == 0)
	{
		return;
	}

	//The projects' files are found here, on the caller's thread, as StartAnalysis finds them: the map is filled when
	//first asked for, with no lock, and the edits thread and the workers ask for it (FindProjectOfFile).
	FindProjectFiles();
	if (bNow)
	{
		if (mapsEdited.NumElements() > muiEditsOnWorkers)
		{
			ProcessEditedFilesOnWorkers();
			return;
		}
		for (i = 0; i < mapsEdited.NumElements(); i++)
		{
			ProcessEditedFile(mapsEdited.GetPtr(i));
		}
		return;
	}

	if (!mbEdits)
	{
		mcEdits.Init(1);
		mbEdits = true;
	}
	mcEditsMutex.Lock();
	mbEditsBusy = true;
	mcEditsMutex.Unlock();
	mcEdits.Run(&IDEEditsJob, this);
}


//////////////////////////////////////////////////////////////////////////
//
// On the edits thread: each file given to ProcessEditedFiles; more than
// muiEditsOnWorkers side by side (ProcessEditedFilesOnWorkers).
//
//////////////////////////////////////////////////////////////////////////
void CIDECodeModel::RunEditsThread(void)
{
	size	i;

	if (miEditsDelay > 0)
	{
		ThreadSleep(miEditsDelay);
	}
	if (mapsEdited.NumElements() > muiEditsOnWorkers)
	{
		ProcessEditedFilesOnWorkers();
	}
	else
	{
		for (i = 0; i < mapsEdited.NumElements(); i++)
		{
			ProcessEditedFile(mapsEdited.GetPtr(i));
		}
	}
	mcEditsMutex.Lock();
	mbEditsBusy = false;
	mcEditsMutex.Unlock();
}


static void IDEEditsOtherJob(void* pvData)
{
	((CIDECodeModel*)pvData)->RunEditsThreadJob();
}


//////////////////////////////////////////////////////////////////////////
//
// Something else for the edits thread, which parses one thing at a time:
// fJob is called on it with pvData, and no edited files are worked out
// meanwhile (they wait, as they do for each other).  It is only taken
// while the thread is idle and nothing is being indexed.  The job's
// number, which IsEditsJobDone is asked with; 0 if it wasn't taken.
//
//////////////////////////////////////////////////////////////////////////
size CIDECodeModel::RunEditsJob(JobFunction fJob, void* pvData)
{
	size	uiJob;

	if (IsIndexing() || IsProcessingEditedFiles())
	{
		return 0;
	}
	WaitForEditedFiles();
	FindProjectFiles();  //Before the edits thread asks for them: see ProcessEditedFiles.
	if (!mbEdits)
	{
		mcEdits.Init(1);
		mbEdits = true;
	}
	mfEditsJob = fJob;
	mpvEditsJobData = pvData;
	mcEditsMutex.Lock();
	mbEditsBusy = true;
	muiEditsJobs++;
	uiJob = muiEditsJobs;
	mcEditsMutex.Unlock();
	mcEdits.Run(&IDEEditsOtherJob, this);
	return uiJob;
}


//////////////////////////////////////////////////////////////////////////
//
// On the edits thread: the job RunEditsJob was given.
//
//////////////////////////////////////////////////////////////////////////
void CIDECodeModel::RunEditsThreadJob(void)
{
	if (miEditsDelay > 0)
	{
		ThreadSleep(miEditsDelay);
	}
	mfEditsJob(mpvEditsJobData);
	mcEditsMutex.Lock();
	mbEditsBusy = false;
	muiEditsJobsDone++;
	mcEditsMutex.Unlock();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the edits thread has finished the job RunEditsJob numbered
// uiJob: one at a time, so every job up to it.
//
//////////////////////////////////////////////////////////////////////////
bool CIDECodeModel::IsEditsJobDone(size uiJob)
{
	bool	bDone;

	mcEditsMutex.Lock();
	bDone = muiEditsJobsDone >= uiJob;
	mcEditsMutex.Unlock();
	return bDone;
}


void CIDECodeModel::WaitForEditsThread(void) { WaitForEditedFiles(); }


//////////////////////////////////////////////////////////////////////////
//
// The files given to ProcessEditedFiles, worked out, added to papsDest
// (the caller frees them, KillIDEEditedFiles).  Without bWait, false if
// the edits thread hasn't finished them yet.
//
//////////////////////////////////////////////////////////////////////////
bool CIDECodeModel::TakeEditedFiles(CArrayIDEEditedFiles* papsDest, bool bWait)
{
	size	i;

	if (!bWait && IsProcessingEditedFiles())
	{
		return false;
	}
	WaitForEditedFiles();
	for (i = 0; i < mapsEdited.NumElements(); i++)
	{
		papsDest->Add(mapsEdited.GetPtr(i));
	}
	mapsEdited.ReInit();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the edits thread is working out the files given it.
//
//////////////////////////////////////////////////////////////////////////
bool CIDECodeModel::IsProcessingEditedFiles(void)
{
	bool	bBusy;

	mcEditsMutex.Lock();
	bBusy = mbEditsBusy;
	mcEditsMutex.Unlock();
	return bBusy;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether what the edits thread made is waiting to be taken
// (TakeEditedFiles).
//
//////////////////////////////////////////////////////////////////////////
bool CIDECodeModel::HasEditedFiles(void)
{
	bool	bWaiting;

	mcEditsMutex.Lock();
	bWaiting = mapsEdited.NumElements() > 0;
	mcEditsMutex.Unlock();
	return bWaiting;
}


//////////////////////////////////////////////////////////////////////////
//
// Returns once the edits thread has finished; what it made is kept.
//
//////////////////////////////////////////////////////////////////////////
void CIDECodeModel::WaitForEditedFiles(void)
{
	if (mbEdits)
	{
		mcEdits.Wait();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// An edited documentation page: its references to code resolved again
// from its editor's text (CWorkspaceIndex::IndexPage), so its places in
// the index are where they are now; its colours (CMarkdownHighlighter: a
// reference as what it names) with the page parsed for its preview
// (ParsePage); and its problems, what the website's build would say of
// it: a reference that names nothing is an error, a plain code span
// naming a symbol a warning.  It isn't C++: nothing is compiled.
//
//////////////////////////////////////////////////////////////////////////
void CIDECodeModel::ProcessEditedPage(SIDEEditedFile* psFile)
{
	CTextFile				cFile;
	const char*				szText;
	CArrayPageReferences	asReferences;
	SPageReference*			psReference;
	size					i;

	cFile.Init();
	szText = psFile->bText ? psFile->szText.Text() : (cFile.Read(psFile->szFileName.Text()) ? cFile.Text() : NULL);
	if (psFile->bIndex && szText)
	{
		WaitForAnalysisEnd();
		IndexPage(psFile->szFileName.Text(), szText);
	}
	psFile->bIndexed = psFile->bIndex;
	asReferences.Init();
	GetPageReferences(psFile->szFileName.Text(), &asReferences);

	if (psFile->bHighlight && szText)
	{
		CMarkdownHighlighter::Highlight(szText, &asReferences, &psFile->acHighlights);
		psFile->pcMarkdown = ParsePage(psFile->szFileName.Text(), szText, &asReferences);
		psFile->bHighlighted = true;
	}
	if (psFile->bCheck)
	{
		psFile->cProblems.Clear();
		for (i = 0; i < asReferences.NumElements(); i++)
		{
			psReference = asReferences.Get(i);
			if (psReference->eKind != PRK_Link)
			{
				psFile->cProblems.Add(psReference->iLine, psReference->iColumn, psReference->eKind == PRK_Warning, psReference->szMessage.Text());
			}
		}
		psFile->cProblems.Sort();
		psFile->bChecked = true;
	}
	CReferenceResolver::KillPageReferences(&asReferences);
	cFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A page parsed for its preview (CMarkdownParser, with the website's map
// of pages for its links and snippets).  Its references are those the
// page's references were resolved to (pasReferences, by the index and
// the website's table, as its colours are), each found by its line and
// text in the order they are written.
//
//////////////////////////////////////////////////////////////////////////
CMarkdownDocument* CIDECodeModel::ParsePage(const char* szFileName, const char* szText, CArrayPageReferences* pasReferences)
{
	CMarkdownParser			cParser;
	CMarkdownDocument*		pcDocument;
	SMarkdownLinkTarget*	psLink;
	SPageReference*			psReference;
	CArrayInt				aiUsed;
	size					i;
	size					j;

	pcDocument = NewMalloc<CMarkdownDocument>();
	pcDocument->Init();
	cParser.Init(GetDocsSiteMap(), NULL);
	cParser.Parse(szText, szFileName, pcDocument);
	cParser.Kill();

	aiUsed.Init();
	for (j = 0; j < pasReferences->NumElements(); j++)
	{
		aiUsed.Add(0);
	}
	for (i = 0; i < pcDocument->NumLinks(); i++)
	{
		psLink = pcDocument->GetLink(i);
		if (psLink->eKind != MLK_Reference)
		{
			continue;
		}
		for (j = 0; j < pasReferences->NumElements(); j++)
		{
			psReference = pasReferences->Get(j);
			if ((aiUsed.GetValue(j) == 0) && (psReference->eKind != PRK_Warning) && (psReference->iLine == psLink->iLine) && psReference->szText.Equals(psLink->szTarget))
			{
				aiUsed.SetValue(j, 1);
				psLink->eReference = (psReference->eKind == PRK_Link) ? MR_Link : MR_Error;
				psLink->bFound = psReference->eKind == PRK_Link;
				psLink->iSymbolKind = psReference->iSymbolKind;
				psLink->iTargetLine = psReference->iTargetLine;
				psLink->szFile.Set(psReference->szFile);
				psLink->szMessage.Set(psReference->szMessage);
				break;
			}
		}
	}
	aiUsed.Kill();
	return pcDocument;
}


//////////////////////////////////////////////////////////////////////////
//
// The problems a build of psFile would give, from pcUnit (its unit,
// parsed as its project builds it): the preprocessor's (szErrors), the
// parser's and a check's, errors and warnings, those in the file only.
// The check is the refactorings' (CIDERefactorUnit): for what the file's
// build configuration compiles it for.
//
//////////////////////////////////////////////////////////////////////////
void CIDECodeModel::CheckEditedFile(CParsedUnit* pcUnit, const char* szErrors, SIDEEditedFile* psFile)
{
	CArrayUnitProblems	asProblems;

	psFile->cProblems.Clear();
	asProblems.Init();
	pcUnit->FindProblems(szErrors, psFile->szFileName.Text(), true, &asProblems);
	psFile->cProblems.AddUnitProblems(&asProblems);
	KillRecords(&asProblems);
	psFile->cProblems.Sort();
	psFile->bChecked = true;
}


//////////////////////////////////////////////////////////////////////////
//
// One edited file parsed once, then highlighted, checked and indexed
// again from that parse (ParseEditedFile, MergeEditedFile).
//
//////////////////////////////////////////////////////////////////////////
void CIDECodeModel::ProcessEditedFile(SIDEEditedFile* psFile)
{
	CCPPIndexUnit	cGathered;

	if (IsPageFile(psFile->szFileName.Text()))
	{
		ProcessEditedPage(psFile);
		return;
	}

	cGathered.Init();
	if (ParseEditedFile(psFile, &cGathered, NULL, NULL) && psFile->bIndex)
	{
		MergeEditedFile(psFile, &cGathered);
	}
	cGathered.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void IDEEditsWorkerJob(void* pvData)
{
	SIDEEditsWork*	psWork;

	psWork = (SIDEEditsWork*)pvData;
	psWork->pcModel->ParseEditedWork(psWork);
}


//////////////////////////////////////////////////////////////////////////
//
// The many files given to ProcessEditedFiles (a refactoring's edit) are
// parsed side by side on worker threads, as the workspace is when it is
// opened: one at a time on the edits thread took 45 s after Move to
// Namespace of CChars, where opening indexes the whole workspace in 8 s
// (ExistingFacilitiesPlan question 20).  They are merged into the index
// here, each once the files before it are, in the order given, so the
// index ends as it would one at a time; a page is worked out here in its
// place.  Called on the edits thread, or on the UI thread with it idle
// (ProcessEditedFiles' bNow).
//
// In a project whose headers' records were dropped (a header was edited)
// the first file to be indexed records them again, and the project's files
// after it wait for that (RunWaitingWork): what each parses then depends on
// the order they were given in and not on the workers.
//
//////////////////////////////////////////////////////////////////////////
void CIDECodeModel::ProcessEditedFilesOnWorkers(void)
{
	CArrayIDEEditsWork	asWork;
	CArrayTemplatePtr<SIDEEditsWork>	apsRun;		//The work given to the workers now: the rest waits.
	SIDEEditsWork*		psWork;
	SIDEEditsWork*		psRecorder;
	SIDEEditedFile*		psFile;
	size				uiFiles;
	size				i;
	size				j;

	if (!mbEditsWorkers)
	{
		mcEditsWorkers.Init(miThreads);
		mbEditsWorkers = true;
	}

	//Each file's work is made before any is started: the workers have pointers into the array.
	uiFiles = mapsEdited.NumElements();
	asWork.Init();
	asWork.Resize(uiFiles);
	for (i = 0; i < uiFiles; i++)
	{
		psWork = asWork.Get(i);
		psWork->pcModel = this;
		psWork->psFile = mapsEdited.GetPtr(i);
		psWork->cGathered.Init();
		psWork->bParsed = false;
		psWork->bDone = IsPageFile(psWork->psFile->szFileName.Text());
		psWork->psWaiting = NULL;
	}
	apsRun.Init();
	for (i = 0; i < uiFiles; i++)
	{
		psWork = asWork.Get(i);
		if (psWork->bDone)
		{
			continue;
		}
		psRecorder = NULL;
		for (j = 0; !HasHeaderRecords(GetEditedProject(psWork->psFile)) && (j < apsRun.NumElements()) && !psRecorder; j++)
		{
			if (apsRun.GetPtr(j)->psFile->bIndex && (GetEditedProject(apsRun.GetPtr(j)->psFile) == GetEditedProject(psWork->psFile)))
			{
				psRecorder = apsRun.GetPtr(j);
			}
		}
		if (psRecorder)
		{
			psWork->psWaiting = psRecorder->psWaiting;
			psRecorder->psWaiting = psWork;
		}
		else
		{
			apsRun.Add(psWork);
		}
	}
	for (i = 0; i < apsRun.NumElements(); i++)
	{
		mcEditsWorkers.Run(&IDEEditsWorkerJob, apsRun.GetPtr(i));
	}
	apsRun.Kill();

	for (i = 0; i < uiFiles; i++)
	{
		psWork = asWork.Get(i);
		psFile = psWork->psFile;
		WaitForEditedWork(psWork);
		if (IsPageFile(psFile->szFileName.Text()))
		{
			ProcessEditedPage(psFile);
		}
		else if (psWork->bParsed && psFile->bIndex)
		{
			MergeEditedFile(psFile, &psWork->cGathered);
		}
		psWork->cGathered.Kill();
	}
	mcEditsWorkers.Wait();
	asWork.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// On a worker thread: one of many edited files parsed, highlighted,
// checked and gathered for the index, with a unit workspace of its own
// (the heap's lock held the indexing threads up more than they parsed).
//
//////////////////////////////////////////////////////////////////////////
void CIDECodeModel::ParseEditedWork(SIDEEditsWork* psWork)
{
	CCPP65UnitWorkspace*	pcWorkspace;
	bool					bParsed;

	pcWorkspace = TakeUnitWorkspace();
	bParsed = ParseEditedFile(psWork->psFile, &psWork->cGathered, pcWorkspace, psWork);
	GiveBackUnitWorkspace(pcWorkspace);

	mcEditsWorkMutex.Lock();
	psWork->bParsed = bParsed;
	psWork->bDone = true;
	mcEditsWorkMutex.Unlock();
	mcEditsWorkDone.WakeAll();
}


//////////////////////////////////////////////////////////////////////////
//
// The project whose unit an edited file is parsed in.
//
//////////////////////////////////////////////////////////////////////////
size CIDECodeModel::GetEditedProject(SIDEEditedFile* psFile)
{
	return psFile->bUnit ? psFile->uiUnitProject : psFile->uiProject;
}


//////////////////////////////////////////////////////////////////////////
//
// psWork's unit has been parsed, and recorded its project's headers'
// declarations if they had been dropped: the project's files that waited
// for that (ProcessEditedFilesOnWorkers) are given to the workers.
//
//////////////////////////////////////////////////////////////////////////
void CIDECodeModel::RunWaitingWork(SIDEEditsWork* psWork)
{
	SIDEEditsWork*	psWaiting;
	SIDEEditsWork*	psNext;

	psWaiting = psWork->psWaiting;
	while (psWaiting)
	{
		//Its own is taken first: once it is run it can be done, and look for work that waits for it.
		psNext = psWaiting->psWaiting;
		psWaiting->psWaiting = NULL;
		mcEditsWorkers.Run(&IDEEditsWorkerJob, psWaiting);
		psWaiting = psNext;
	}
	psWork->psWaiting = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Returns once a worker has parsed psWork's file (ParseEditedWork).
//
//////////////////////////////////////////////////////////////////////////
void CIDECodeModel::WaitForEditedWork(SIDEEditsWork* psWork)
{
	mcEditsWorkMutex.Lock();
	while (!psWork->bDone)
	{
		mcEditsWorkDone.Wait(&mcEditsWorkMutex);
	}
	mcEditsWorkMutex.Unlock();
}


//////////////////////////////////////////////////////////////////////////
//
// One edited file parsed once, then highlighted, checked and gathered
// for the index (into pcGathered, if it is to be indexed) from that
// parse.  A header is parsed in its unit, with what comes before it
// there; one its unit no longer includes is highlighted on its own.  The
// other headers' declarations are left unparsed until they are used
// (UseHeaderRecords): the index has their names already.
// pcWorkspace is what the unit's tokens and tree are made in, or NULL
// for the heap.  It reads nothing of the index: many are parsed side by
// side.  psWork is the work it is one of, or NULL if it is worked out by
// itself.  False if the file wasn't parsed (its project isn't loaded).
//
//////////////////////////////////////////////////////////////////////////
bool CIDECodeModel::ParseEditedFile(SIDEEditedFile* psFile, CCPPIndexUnit* pcGathered, CCPP65UnitWorkspace* pcWorkspace, SIDEEditsWork* psWork)
{
	CParsedUnit		cUnit;
	CChars			szErrors;
	CSourceFile*	pcFile;
	const char*		szText;
	bool			bParsed;

	szText = psFile->bText ? psFile->szText.Text() : NULL;
	szErrors.Init();
	cUnit.Init(pcWorkspace);
	UseHeaderRecords(&cUnit, GetEditedProject(psFile), psFile->bIndex);
	if (psFile->bUnit)
	{
		cUnit.AddWholeHeader(psFile->szFileName.Text());
		bParsed = ParseUnit(psFile->uiUnitProject, psFile->szUnit.Text(), psFile->bUnitText ? psFile->szUnitText.Text() : NULL, &cUnit, &szErrors);
	}
	else
	{
		bParsed = ParseUnit(psFile->uiProject, psFile->szFileName.Text(), szText, &cUnit, &szErrors);
	}
	if (psWork)
	{
		RunWaitingWork(psWork);
	}

	if (bParsed && psFile->bHighlight)
	{
		pcFile = psFile->bUnit ? FindFileInUnit(&cUnit, psFile->szFileName.Text()) : cUnit.mpcUnit;
		if (pcFile)
		{
			HighlightFile(&cUnit, pcFile, &psFile->acHighlights, &psFile->asSyntaxRanges);
			psFile->cOutline.Gather(pcFile, &cUnit.mcTokeniser, &cUnit.mcTree);
			psFile->bHighlighted = true;
		}
	}
	if (bParsed && psFile->bIndex)
	{
		GatherUnit(&cUnit, pcGathered, NULL);
	}
	if (bParsed && psFile->bCheck)
	{
		CheckEditedFile(&cUnit, szErrors.Text(), psFile);
	}
	cUnit.Kill();

	if (psFile->bHighlight && !psFile->bHighlighted && psFile->bUnit)
	{
		cUnit.Init(pcWorkspace);
		UseHeaderRecords(&cUnit, psFile->uiProject, false);
		if (ParseUnit(psFile->uiProject, psFile->szFileName.Text(), szText, &cUnit, &szErrors))
		{
			HighlightFile(&cUnit, cUnit.mpcUnit, &psFile->acHighlights, &psFile->asSyntaxRanges);
			psFile->cOutline.Gather(cUnit.mpcUnit, &cUnit.mcTokeniser, &cUnit.mcTree);
			psFile->bHighlighted = true;
		}
		cUnit.Kill();
	}
	szErrors.Kill();
	return bParsed;
}


//////////////////////////////////////////////////////////////////////////
//
// The files are no longer the workspace's (items taken out of a project
// outside the IDE): what the index has from them is forgotten, once the
// edits thread and any analysis have let the index go.
//
//////////////////////////////////////////////////////////////////////////
void CIDECodeModel::ForgetFiles(CArrayChars* paszFiles)
{
	size	i;

	if (paszFiles->NumElements() == 0)
	{
		return;
	}
	WaitForEditedFiles();
	WaitForAnalysisEnd();
	mcIndexMutex.Lock();
	for (i = 0; i < paszFiles->NumElements(); i++)
	{
		mcIndex.RemoveFile(paszFiles->GetText(i));
		ForgetIncluder(paszFiles->GetText(i));
	}
	muiIndexChanges++;
	mcIndexMutex.Unlock();
}


//////////////////////////////////////////////////////////////////////////
//
// What an edited file gathered (ParseEditedFile) put in the index in
// place of its old places: a header's unit's and the header's are
// forgotten.
//
//////////////////////////////////////////////////////////////////////////
void CIDECodeModel::MergeEditedFile(SIDEEditedFile* psFile, CCPPIndexUnit* pcGathered)
{
	WaitForAnalysisEnd();
	mcIndexMutex.Lock();
	mcIndex.RemoveFile(psFile->bUnit ? psFile->szUnit.Text() : psFile->szFileName.Text());
	if (psFile->bUnit)
	{
		mcIndex.RemoveFile(psFile->szFileName.Text());
	}
	mcIndex.Merge(pcGathered);
	muiIndexChanges++;
	mcIndexMutex.Unlock();
	psFile->bIndexed = true;
}
