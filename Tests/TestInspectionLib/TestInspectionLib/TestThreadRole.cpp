#include "BaseLib/Chars.h"
#include "TestLib/Assert.h"
#include "InspectionLib/ThreadModel.h"
#include "IndexText.h"


//BaseLib/ThreadRole.h's macros, and the pools' classes as BaseLib and ThreadLib declare them: 11 lines: a test's code starts at line 12.
#define THREAD_ROLE_PRELUDE "\
#define THREAD_NAME(Name) struct SThreadName_##Name\n\
#define THREAD_ROLE(Name) static_assert(sizeof(SThreadName_##Name*) != 0, \"Thread role\")\n\
#define THREAD_RUNS(Name) static_assert(sizeof(SThreadName_##Name*) != 0, \"Thread runs\")\n\
#define THREAD_WAITS(Name) static_assert(sizeof(SThreadName_##Name*) != 0, \"Thread waits\")\n\
#define THREAD_ON(Name) static_assert(sizeof(SThreadName_##Name*) != 0, \"Thread on\")\n\
THREAD_NAME(Window);\n\
typedef void (*JobFunction)(void* pvData);\n\
class CJobs { public: virtual void Run(JobFunction fJob, void* pvData) = 0; virtual void Wait(void) = 0; };\n\
class CWorkerThreadJobs : public CJobs { public: void Run(JobFunction fJob, void* pvData) override; void Wait(void) override; };\n\
class CSerialJobs : public CJobs { public: void Run(JobFunction fJob, void* pvData) override; void Wait(void) override; };\n\
class CNativeThread { public: bool Start(JobFunction fFunction, void* pvData); void Join(void); };\n"


//////////////////////////////////////////////////////////////////////////
//
// The starts of a thread object's Run and Start (a function's name
// qualified too) and of a THREAD_RUNS function, its waits and
// THREAD_WAITS', and each function's threads: a job's callees take its
// thread, a virtual's override too, and a function no start reaches is
// Window's.
//
//////////////////////////////////////////////////////////////////////////
void TestThreadModelStarts(void)
{
	CIndexedText	cText;
	CThreadModel	cModel;
	CChars			sz;

	cText.Init(NULL, "ThreadRole");
	cText.Add("Model.cpp", THREAD_ROLE_PRELUDE "\
THREAD_NAME(Edits);\n\
THREAD_NAME(Indexing);\n\
THREAD_NAME(Runner);\n\
class CModel\n\
{\n\
public:\n\
	THREAD_ROLE(Edits);\n\
	CWorkerThreadJobs	mcEdits;\n\
	THREAD_ROLE(Indexing);\n\
	CWorkerThreadJobs	mcIndex;\n\
\n\
			void	StartJobs(void);\n\
			void	WaitForEdits(void);\n\
	THREAD_RUNS(Edits);\n\
			void	RunEditsJob(JobFunction fJob, void* pvData);\n\
	virtual	void	WaitForUsers(void);\n\
			void	Shared(void);\n\
};\n\
class CCodeModel : public CModel\n\
{\n\
public:\n\
	void	WaitForUsers(void) override;\n\
};\n\
void EditsJob(void* pvData) { ((CModel*)pvData)->Shared(); }\n\
void OtherJob(void* pvData) { }\n\
void IndexJob(void* pvData) { }\n\
void TyperJob(void* pvData) { }\n\
void CModel::StartJobs(void) { mcEdits.Run(&EditsJob, this); mcIndex.Run(IndexJob, this); }\n\
void CModel::WaitForEdits(void) { mcEdits.Wait(); }\n\
void CModel::RunEditsJob(JobFunction fJob, void* pvData) { mcEdits.Run(&OtherJob, this); }\n\
void CModel::WaitForUsers(void) { }\n\
void CModel::Shared(void) { WaitForUsers(); }\n\
void CCodeModel::WaitForUsers(void) { WaitForEdits(); }\n\
void Typer(CModel* pcModel) { pcModel->RunEditsJob(&TyperJob, pcModel); }\n\
void Save(CModel* pcModel) { pcModel->WaitForEdits(); }\n\
class CRunner\n\
{\n\
public:\n\
	THREAD_ROLE(Runner);\n\
	CNativeThread	mcThread;\n\
\n\
	void	Begin(void);\n\
	void	Stop(void);\n\
	THREAD_WAITS(Runner);\n\
	void	Pause(void);\n\
};\n\
void RunnerThread(void* pvData) { }\n\
void CRunner::Begin(void) { mcThread.Start(RunnerThread, this); }\n\
void CRunner::Stop(void) { mcThread.Join(); }\n\
void CRunner::Pause(void) { }\n\
void Menu(CRunner* pcRunner) { pcRunner->Pause(); }\n\
class CTyper\n\
{\n\
public:\n\
	static void	Job(void* pvData);\n\
};\n\
void CTyper::Job(void* pvData) { }\n\
void Complete(CModel* pcModel) { pcModel->mcEdits.Run(&CTyper::Job, pcModel); }\n");

	cModel.Init(&cText.mcIndex);
	cModel.Build();
	sz.Init();
	cModel.Print(&sz);
	AssertString("\
Threads: Window, Edits, Indexing, Runner\n\
Start Edits: EditsJob(void*) in CModel::StartJobs() (Model.cpp:39)\n\
Start Edits: OtherJob(void*) in CModel::RunEditsJob(JobFunction, void*) (Model.cpp:41)\n\
Start Indexing: IndexJob(void*) in CModel::StartJobs() (Model.cpp:39)\n\
Start Edits: TyperJob(void*) in Typer(CModel*) (Model.cpp:45)\n\
Start Runner: RunnerThread(void*) in CRunner::Begin() (Model.cpp:59)\n\
Start Edits: CTyper::Job(void*) in Complete(CModel*) (Model.cpp:69)\n\
Wait Edits: in CModel::WaitForEdits() (Model.cpp:40)\n\
Wait Runner: in CRunner::Stop() (Model.cpp:60)\n\
Wait Runner: in Menu(CRunner*) (Model.cpp:62)\n\
CCodeModel::WaitForUsers(): Edits\n\
CModel::RunEditsJob(JobFunction, void*): Window\n\
CModel::Shared(): Edits\n\
CModel::StartJobs(): Window\n\
CModel::WaitForEdits(): Window, Edits\n\
CModel::WaitForUsers(): Edits\n\
CRunner::Begin(): Window\n\
CRunner::Pause(): Window\n\
CRunner::Stop(): Window\n\
CTyper::Job(void*): Edits\n\
Complete(CModel*): Window\n\
EditsJob(void*): Edits\n\
IndexJob(void*): Indexing\n\
Menu(CRunner*): Window\n\
OtherJob(void*): Edits\n\
RunnerThread(void*): Runner\n\
Save(CModel*): Window\n\
Typer(CModel*): Window\n\
TyperJob(void*): Edits\n", sz.Text());
	sz.Kill();
	cModel.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A pool handed to a library through a CJobs* (SetJobs, passed on by a
// parameter, kept in a field) starts the library's jobs on its threads,
// and the library's waits are for them.
//
//////////////////////////////////////////////////////////////////////////
void TestThreadModelHandedOn(void)
{
	CIndexedText	cText;
	CThreadModel	cModel;
	CChars			sz;

	cText.Init(NULL, "ThreadRole");
	cText.Add("Bake.cpp", THREAD_ROLE_PRELUDE "\
THREAD_NAME(Pool);\n\
struct SRow\n\
{\n\
	CJobs*	pcJobs;\n\
};\n\
class CBake\n\
{\n\
public:\n\
	CJobs*	mpcJobs;\n\
	SRow	msRow;\n\
\n\
	void	SetJobs(CJobs* pcJobs);\n\
	void	Bake(void);\n\
	void	Finish(void);\n\
};\n\
void BakeRow(void* pvData) { }\n\
void CBake::SetJobs(CJobs* pcJobs) { mpcJobs = pcJobs; }\n\
void CBake::Bake(void) { msRow.pcJobs = mpcJobs; mpcJobs->Run(&BakeRow, this); }\n\
void CBake::Finish(void) { msRow.pcJobs->Wait(); }\n\
class CPage\n\
{\n\
public:\n\
	CBake	mcBake;\n\
\n\
	void	SetJobs(CJobs* pcJobs);\n\
};\n\
void CPage::SetJobs(CJobs* pcJobs) { mcBake.SetJobs(pcJobs); }\n\
THREAD_ROLE(Pool);\n\
CWorkerThreadJobs	gcPool;\n\
void SetUp(CPage* pcPage) { pcPage->SetJobs(&gcPool); }\n");

	cModel.Init(&cText.mcIndex);
	cModel.Build();
	sz.Init();
	cModel.Print(&sz);
	AssertString("\
Threads: Window, Pool\n\
Start Pool: BakeRow(void*) in CBake::Bake() (Bake.cpp:29)\n\
Wait Pool: in CBake::Finish() (Bake.cpp:30)\n\
BakeRow(void*): Pool\n\
CBake::Bake(): Window\n\
CBake::Finish(): Window\n\
CBake::SetJobs(CJobs*): Window\n\
CPage::SetJobs(CJobs*): Window\n\
SetUp(CPage*): Window\n", sz.Text());
	sz.Kill();
	cModel.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A virtual with more than THREAD_MODEL_MAX_OVERRIDES overrides calls only
// itself: a job calling it doesn't reach them.
//
//////////////////////////////////////////////////////////////////////////
void TestThreadModelManyOverrides(void)
{
	CIndexedText	cText;
	CThreadModel	cModel;
	CChars			sz;

	cText.Init(NULL, "ThreadRole");
	cText.Add("Free.cpp", THREAD_ROLE_PRELUDE "\
THREAD_NAME(Edits);\n\
class CObject { public: virtual void Free(void); };\n\
class CA : public CObject { public: void Free(void) override; };\n\
class CB : public CObject { public: void Free(void) override; };\n\
class CC : public CObject { public: void Free(void) override; };\n\
class CD : public CObject { public: void Free(void) override; };\n\
class CE : public CObject { public: void Free(void) override; };\n\
class CShape { public: virtual void Draw(void); };\n\
class CBox : public CShape { public: void Draw(void) override; };\n\
void CObject::Free(void) { }\n\
void CA::Free(void) { }\n\
void CB::Free(void) { }\n\
void CC::Free(void) { }\n\
void CD::Free(void) { }\n\
void CE::Free(void) { }\n\
void CShape::Draw(void) { }\n\
void CBox::Draw(void) { }\n\
void Job(void* pvData) { ((CObject*)pvData)->Free(); ((CShape*)pvData)->Draw(); }\n\
THREAD_ROLE(Edits);\n\
CWorkerThreadJobs	gcEdits;\n\
void Begin(void) { gcEdits.Run(&Job, 0); }\n");

	cModel.Init(&cText.mcIndex);
	cModel.Build();
	sz.Init();
	cModel.Print(&sz);
	AssertString("\
Threads: Window, Edits\n\
Start Edits: Job(void*) in Begin() (Free.cpp:32)\n\
Begin(): Window\n\
CA::Free(): Window\n\
CB::Free(): Window\n\
CBox::Draw(): Edits\n\
CC::Free(): Window\n\
CD::Free(): Window\n\
CE::Free(): Window\n\
CObject::Free(): Edits\n\
CShape::Draw(): Edits\n\
Job(void*): Edits\n", sz.Text());
	sz.Kill();
	cModel.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestThreadRole(void)
{
	BeginTests();

	TestThreadModelStarts();
	TestThreadModelHandedOn();
	TestThreadModelManyOverrides();

	TestStatistics();
}

