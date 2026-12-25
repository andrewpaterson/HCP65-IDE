/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela InspectionLib

Codaphela InspectionLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela InspectionLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela InspectionLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __THREAD_MODEL_H__
#define __THREAD_MODEL_H__
#include "BaseLib/Chars.h"
#include "BaseLib/ArrayChars.h"
#include "BaseLib/ArrayInt.h"
#include "BaseLib/ArrayInt64.h"
#include "BaseLib/ArrayTemplate.h"
#include "CppCompilerLib/CPPIndex.h"


#define THREAD_MODEL_WINDOW			0		//The program's main thread, which no mark names.
#define THREAD_MODEL_TEST_CALLER	1		//FindOffWindow: a function a test calls,
#define THREAD_MODEL_OTHER_CALLER	2		//one something else calls,
#define THREAD_MODEL_DEAD_CALLER	4		//and one a library's function that nothing calls does.
#define THREAD_MODEL_MAX_THREADS	64		//A set of threads is a bit each in an int64.
#define THREAD_MODEL_MAX_OVERRIDES	4		//A virtual with more overrides calls only itself: CBaseObject::Free's hundreds
											//would make every function reach every other.
#define THREAD_MODEL_MAX_PASSES		64		//Order's passes over the calls before it takes what it has.


//What a symbol is to the model (CThreadModel::maiFlags).
#define THREAD_MODEL_POOL_CLASS		0x01	//CJobs, a class derived from it, or CNativeThread.
#define THREAD_MODEL_SLOT			0x02	//A field or variable of a pool class or a pointer to one.
#define THREAD_MODEL_PARAMETER		0x04	//A function with a parameter of a pool class or a pointer to one.


//A name a function's body refers to, from the index: its symbol, its usage (ECPPUsageType) and its place.
struct SThreadModelReference
{
	int32	iContainer;
	uint32	uiFile;
	int32	iLine;
	int32	iColumn;
	int32	iLength;
	int32	iSymbol;
	uint8	uiUsage;
};


//A call: the function calling, the one called (an override of a virtual called is called too) and the call's place.
struct SThreadModelCall
{
	int32	iCaller;
	int32	iCalled;
	uint32	uiFile;
	int32	iLine;
	int32	iColumn;
};


//Where the threads a pool operation acts on come from: a slot (a thread object or a pool pointer), the pool
//parameter of the function it is in, or a thread a mark names.
enum EThreadModelSource
{
	TMS_None,
	TMS_Slot,
	TMS_Parameter,
	TMS_Thread,
};


//A start (a function given to a thread object's Run or Start, or to a THREAD_RUNS function) or a wait (a thread
//object's Wait or Join, or a call of a THREAD_WAITS function) in a function, before its threads are known.
struct SThreadModelOperation
{
	bool				bStart;
	int32				iContainer;		//The function it is in.
	int32				iCalled;		//Run, Start, Wait, Join, or the marked function.
	int32				iFunction;		//A start's function, -1 for a wait.
	EThreadModelSource	eSource;
	int32				iSource;		//The slot's symbol, the function, or the thread.
	uint32				uiFile;
	int32				iLine;
	int32				iColumn;
};


//The threads a pool slot or parameter takes from another (SetJobs, an assignment).
struct SThreadModelFlow
{
	EThreadModelSource	eFrom;
	int32				iFrom;
	EThreadModelSource	eTo;
	int32				iTo;
};


//A start or a wait with its threads worked out.
struct SThreadModelPlace
{
	int32	iContainer;
	int32	iCalled;
	int32	iFunction;		//A start's function, -1 for a wait.
	int32	iThread;
	uint32	uiFile;
	int32	iLine;
	int32	iColumn;
};


//Something in a function that changes which threads are quiet: a call (its function's
//effect) or a start or a wait of the function's own, at its place.
struct SThreadModelEvent
{
	int32	iContainer;
	uint32	uiFile;
	int32	iLine;
	int32	iColumn;
	int32	iCalled;		//The function called, -1 for a start or a wait.
	int64	iQuiet;			//A wait's threads.
	int64	iRunning;		//A start's.
};


typedef CArrayTemplate<SThreadModelReference>	CArrayThreadModelReferences;
typedef CArrayTemplate<SThreadModelCall>		CArrayThreadModelCalls;
typedef CArrayTemplate<SThreadModelOperation>	CArrayThreadModelOperations;
typedef CArrayTemplate<SThreadModelFlow>		CArrayThreadModelFlows;
typedef CArrayTemplate<SThreadModelPlace>		CArrayThreadModelPlaces;
typedef CArrayTemplate<SThreadModelEvent>		CArrayThreadModelEvents;


class CAnalysis;
//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//Which threads each function of an index runs on, for the ThreadRole checks.  The threads are the ones
//BaseLib/ThreadRole.h's THREAD_ROLE marks name, and Window.  A function given to a marked object's Run or Start (or
//to a THREAD_RUNS function) starts on its thread, and every function it calls runs there too; a function no start
//reaches runs on Window, but a test's, or a library's that nothing in the index can call: that is for a program or a
//test the index hasn't read (FindOffWindow).  A pool handed on through a CJobs* (SetJobs, a field assigned) takes the threads of what it
//was given.  The calls are the index's: a virtual's call calls its overrides, if it has no more than
//THREAD_MODEL_MAX_OVERRIDES.
//A call's object and arguments are found by their places on the line: the object right before the call's . or ->, a
//pool or function argument right after its ( or (&.  An object allocator (OPMalloc<Class>(...), OTNMalloc and the rest
//but the NoI ones, IsObjectMalloc) calls Class's Init in its template, a call the index joins for every class and so
//isn't read: the model calls it from the allocator's place, the Init of the class named in its <> or of the nearest
//base that has one (step 27, question 5).
//Order (step 27): at each place in a function, the threads that are quiet there, for each thread the function runs on:
//not started yet, or waited for and not given work since.  A start (or a THREAD_RUNS or THREAD_RESUMES call) makes its
//thread running, a wait (or a THREAD_WAITS call) quiet, and a call does what its function's last start or wait does,
//worked out over the calls.  A thread is quiet at a function's entry if it is quiet at every call of it on the same
//thread; at a function nothing on that thread calls, or one started, every thread is running, except at the
//program's entry (main, WinMain), where none is started.  Window is never quiet: a THREAD_WAITS(Window) function waits
//for a signal from it, not for it to stop.  Places are in order of line: a loop isn't seen.
class CThreadModel
{
protected:
	CCPPIndex*					mpcIndex;
	CAnalysis*					mpcAnalysis;		//Which files are programs', or NULL: every function may be called.
	CArrayChars					maszThreads;		//Each thread's name, Window first.
	CArrayInt					maiFlags;			//Each symbol's THREAD_MODEL_ flags.
	CArrayInt64					maiHeld;			//Each slot's threads, and each function's pool parameter's.
	CArrayInt					maiRuns;			//Each THREAD_RUNS function's thread, else -1.
	CArrayInt64					maiWaits;			//Each THREAD_WAITS function's threads.
	CArrayInt64					maiResumes;			//Each THREAD_RESUMES function's threads.
	CArrayInt64					maiOn;				//Each function's THREAD_ON threads.
	CArrayInt64					maiThreads;			//Each function's threads, worked out.
	CArrayInt64					maiStarts;			//The threads each function is started on.
	CArrayInt64					maiWaitedFor;		//The threads each function waits for itself.
	CArrayInt					maiOverrideStart;	//Each function called: its overrides' count in maiOverrides, -1 before.
	CArrayInt					maiOverrides;		//A count, then the overrides in the called's class's derived classes.
	CArrayInt					maiInits;			//Each class's Init functions, then -1, from maiFirstInits (IsObjectMalloc).
	CArrayInt					maiFirstInits;		//Each class's first in maiInits, -1 for none.
	CArrayThreadModelReferences	masReferences;		//In order of function, file, line and column.
	CArrayThreadModelCalls		masCalls;			//In order of caller.
	CArrayInt					maiFirstCalls;		//Each function's first call in masCalls, and one past the last's.
	CArrayThreadModelOperations	masOperations;
	CArrayThreadModelFlows		masFlows;
	CArrayThreadModelPlaces		masStartPlaces;		//In order of function started.
	CArrayThreadModelPlaces		masWaitPlaces;		//In order of function waiting.
	CArrayThreadModelEvents		masEvents;			//In order of function and place.
	CArrayInt					maiFirstEvents;		//Each function's first event in masEvents, and one past the last's.
	CArrayInt64					maiQuietAfter;		//The threads each function leaves quiet: its last event for them waits.
	CArrayInt64					maiRunningAfter;	//And running: its last event for them starts.
	CArrayInt64					maiQuietEntry;		//The threads quiet at each function's entry, on each thread it runs on:
													//thread * functions + function.

public:
	void					Init(CCPPIndex* pcIndex, CAnalysis* pcAnalysis = NULL);
	void					Kill(void);

	void					Build(void);

	size					NumThreads(void);
	const char*				GetThreadName(int32 iThread);
	int32					FindThread(const char* szName);
	int64					GetThreads(int32 iFunction);
	int64					GetStartThreads(int32 iFunction);
	int64					GetOnThreads(int32 iFunction);
	bool					IsOwned(int32 iFunction, int32 iThread);

	size					NumReferences(void);
	SThreadModelReference*	GetReference(size uiIndex);
	int32					FindObjectBefore(size uiReference);
	bool					IsSlot(int32 iSymbol);
	int32					FindClassOf(CCPPIndexSymbol* pcFunction);
	bool					IsDescendant(int32 iClass, int32 iAncestor);

	size					NumCalls(void);
	SThreadModelCall*		GetCall(size uiIndex);
	size					FirstCall(int32 iFunction);
	size					EndCall(int32 iFunction);

	size					NumStarts(void);
	SThreadModelPlace*		GetStart(size uiIndex);
	size					NumWaits(void);
	SThreadModelPlace*		GetWait(size uiIndex);
	int64					GetWaitThreads(int32 iFunction);
	SThreadModelPlace*		FindWait(int32 iFunction, int64 iThreads);
	int32					FindPath(CArrayInt* paiFrom, int32 iTarget, int64 iWaitsFor, CArrayInt* paiDest);
	void					FindStarts(int32 iThread, CArrayInt* paiDest);
	void					AppendPath(int32 iFrom, CArrayInt* paiCalls, int64 iWaitsFor, CChars* pszDest);
	void					AppendFunction(int32 iFunction, CChars* pszDest);

	void					Print(CChars* pszDest);
	void					AppendThreads(int64 iThreads, CChars* pszDest);

	int64					GetQuietAt(int32 iFunction, int32 iThread, uint32 uiFile, int32 iLine, int32 iColumn);
	void					PrintOrder(CChars* pszDest);

	static	int64			ThreadBit(int32 iThread);

protected:
			int32			AddThread(const char* szName);
			void			ReadMarks(void);
			void			FindPoolClasses(void);
			void			AddPoolClass(int32 iClass);
			void			FindPoolDeclarations(void);
			void			GatherReferences(void);
			void			ReadCalls(void);
			bool			IsDependentCall(size uiReference);
			void			FindInits(void);
			bool			IsObjectMalloc(CCPPIndexSymbol* pcFunction);
			int32			FindTemplateArgument(size uiReference);
			void			AddInitCalls(int32 iCaller, int32 iClass, SThreadModelReference* psPlace);
			void			ReadCall(size uiReference, SThreadModelReference* psCall);
			void			ReadWrite(size uiReference, SThreadModelReference* psWrite);
			void			AddCall(int32 iCaller, int32 iCalled, SThreadModelReference* psPlace);
			void			AddOperation(bool bStart, SThreadModelReference* psCall, int32 iFunction, EThreadModelSource eSource, int32 iSource);
			void			AddFlow(EThreadModelSource eFrom, int32 iFrom, EThreadModelSource eTo, int32 iTo);
			bool			IsPoolOperation(CCPPIndexSymbol* pcFunction, bool* pbStart);
			int32			FindObject(size uiReference);
			int32			FindArgument(size uiReference, bool bFunction);
			void			Flow(void);
			int64			GetSourceThreads(EThreadModelSource eSource, int32 iSource);
			void			PlaceOperations(void);
			void			IndexCalls(void);
			void			Infer(void);
			void			FindOffWindow(CArrayInt* paiDest);
			void			FindCallable(CArrayInt* paiDest);
			bool			IsCallable(int32 iFunction);
			void			FindUnreadCalls(CArrayInt* paiCallable);
			bool			IsTestFunction(CCPPIndexSymbol* pcFunction);
			void			Spread(int32 iFrom, int64 iThreads);
			void			Order(void);
			void			GatherEvents(void);
			void			AddEvent(int32 iContainer, uint32 uiFile, int32 iLine, int32 iColumn, int32 iCalled, int64 iQuiet, int64 iRunning);
			void			FindEffects(void);
			void			FindEntries(int32 iThread);
			size			ApplyEvents(size uiFirst, size uiEnd, int64* piQuiet, int64* piRunning);
			bool			IsProgramEntry(CCPPIndexSymbol* pcFunction);
			int64			AllThreads(void);
	static	int64			GetLineKey(uint32 uiFile, int32 iLine);
};


#endif // __THREAD_MODEL_H__

