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
// A template's calls: one that depends on its parameter calls each
// instantiation's function at one place, so it isn't read (Make's Init);
// one that doesn't (Count), and one of a template used once (Use's
// Draw), are.
//
//////////////////////////////////////////////////////////////////////////
void TestThreadModelTemplateCalls(void)
{
	CIndexedText	cText;
	CThreadModel	cModel;
	CChars			sz;

	cText.Init(NULL, "ThreadRole");
	cText.Add("Make.cpp", THREAD_ROLE_PRELUDE "\
THREAD_NAME(Edits);\n\
class CDialog { public: void Init(void); };\n\
class CLoader { public: void Init(void); };\n\
class CShape { public: void Draw(void); };\n\
void Count(void) { }\n\
template <class T> T* Make(void) { T* p = new T; Count(); p->Init(); return p; }\n\
template <class T> void Use(T* p) { p->Draw(); }\n\
void CDialog::Init(void) { }\n\
void CLoader::Init(void) { }\n\
void CShape::Draw(void) { }\n\
void Job(void* pvData) { Make<CLoader>(); Use<CShape>((CShape*)pvData); }\n\
THREAD_ROLE(Edits);\n\
CWorkerThreadJobs	gcEdits;\n\
void Begin(void) { Make<CDialog>(); gcEdits.Run(&Job, 0); }\n");

	cModel.Init(&cText.mcIndex);
	cModel.Build();
	sz.Init();
	cModel.Print(&sz);
	AssertString("\
Threads: Window, Edits\n\
Start Edits: Job(void*) in Begin() (Make.cpp:25)\n\
Begin(): Window\n\
CDialog::Init(): Window\n\
CLoader::Init(): Window\n\
CShape::Draw(): Edits\n\
Count(): Window, Edits\n\
Job(void*): Edits\n\
Make(): Window, Edits\n\
Use(T*): Edits\n", sz.Text());
	sz.Kill();
	cModel.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A test is its own program: its functions, and those only tests call
// (Check, and Expect, which only Check calls), aren't the window's; Draw,
// called by a test and by the runner's job, is the runner's alone.
//
//////////////////////////////////////////////////////////////////////////
void TestThreadModelTests(void)
{
	CIndexedText	cText;
	CThreadModel	cModel;
	CChars			sz;

	cText.Init(NULL, "ThreadRole");
	cText.Add("Board.cpp", THREAD_ROLE_PRELUDE "\
THREAD_NAME(Runner);\n\
void Draw(void) { }\n\
void Expect(void) { }\n\
void Check(void) { Expect(); }\n\
void Job(void* pvData) { Draw(); }\n\
THREAD_ROLE(Runner);\n\
CWorkerThreadJobs	gcRunner;\n\
void Begin(void) { gcRunner.Run(&Job, 0); }\n");
	cText.Add("TestBoard/TestBoard.cpp", "\
void Draw(void);\n\
void Check(void);\n\
void TestBoard(void) { Draw(); Check(); }\n");

	cModel.Init(&cText.mcIndex);
	cModel.Build();
	sz.Init();
	cModel.Print(&sz);
	AssertString("\
Threads: Window, Runner\n\
Start Runner: Job(void*) in Begin() (Board.cpp:19)\n\
Begin(): Window\n\
Check(): none\n\
Draw(): Runner\n\
Expect(): none\n\
Job(void*): Runner\n\
TestBoard(): none\n", sz.Text());
	sz.Kill();
	cModel.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Order: a wait makes its thread quiet and a start, a THREAD_RUNS or a
// THREAD_RESUMES call running; a call does what its function does last.
// A function called only where a thread is quiet has it quiet at its
// entry (Write, after the wait; Set, in a pause); one also called where
// it runs (Show, from a menu) hasn't, nor has a job.  At the program's
// entry nothing is started (Setup).
//
//////////////////////////////////////////////////////////////////////////
void TestThreadModelOrder(void)
{
	CIndexedText	cText;
	CThreadModel	cModel;
	CChars			sz;

	cText.Init(NULL, "ThreadRole");
	cText.Add("Order.cpp", THREAD_ROLE_PRELUDE "\
#define THREAD_RESUMES(Name) static_assert(sizeof(SThreadName_##Name*) != 0, \"Thread resumes\")\n\
THREAD_NAME(Edits);\n\
THREAD_NAME(Runner);\n\
class CRunner\n\
{\n\
public:\n\
	THREAD_ROLE(Runner);\n\
	CNativeThread	mcThread;\n\
\n\
	void	Begin(void);\n\
	THREAD_WAITS(Runner);\n\
	void	Pause(void);\n\
	THREAD_RESUMES(Runner);\n\
	void	Resume(void);\n\
	void	Set(void);\n\
	void	Show(void);\n\
};\n\
void RunnerThread(void* pvData) { ((CRunner*)pvData)->Show(); }\n\
void CRunner::Begin(void) { mcThread.Start(RunnerThread, this); }\n\
void CRunner::Pause(void) { }\n\
void CRunner::Resume(void) { }\n\
void CRunner::Set(void) { Show(); }\n\
void CRunner::Show(void) { }\n\
class CModel\n\
{\n\
public:\n\
	THREAD_ROLE(Edits);\n\
	CWorkerThreadJobs	mcEdits;\n\
\n\
	void	WaitForEdits(void);\n\
	void	Process(void);\n\
	void	Write(void);\n\
};\n\
void EditsJob(void* pvData) { }\n\
void CModel::WaitForEdits(void) { mcEdits.Wait(); }\n\
void CModel::Process(void) { WaitForEdits(); Write(); mcEdits.Run(&EditsJob, this); }\n\
void CModel::Write(void) { }\n\
void Reset(CRunner* pcRunner) { pcRunner->Pause(); pcRunner->Set(); pcRunner->Resume(); }\n\
void Menu(CRunner* pcRunner) { pcRunner->Show(); }\n\
void Setup(CRunner* pcRunner) { }\n\
int main(void) { CRunner cRunner; Setup(&cRunner); cRunner.Begin(); return 0; }\n");

	cModel.Init(&cText.mcIndex);
	cModel.Build();
	sz.Init();
	cModel.PrintOrder(&sz);
	AssertString("\
CModel::Process(): leaves running Edits\n\
CModel::WaitForEdits(): leaves quiet Edits\n\
CModel::Write(): on Window, quiet at entry Edits\n\
CRunner::Begin(): leaves running Runner; on Window, quiet at entry Runner, Edits\n\
CRunner::Pause(): leaves quiet Runner\n\
CRunner::Resume(): leaves running Runner; on Window, quiet at entry Runner\n\
CRunner::Set(): on Window, quiet at entry Runner\n\
Reset(CRunner*): leaves running Runner\n\
Setup(CRunner*): on Window, quiet at entry Runner, Edits\n\
main(): leaves running Runner; on Window, quiet at entry Runner, Edits\n", sz.Text());
	sz.Kill();
	cModel.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Each object allocator (OPMalloc<Class>(...), OTNMalloc, OLMallocHeldIn
// and the rest) calls the class's Init, or its nearest base's (step 27,
// question 5), as the model knows them by name: an object made from main
// before the runner starts has its Init run with the runner quiet (one
// class for each allocator, CDerived through CBase); one made from a menu
// hasn't (CLate), and OPMallocNoI calls no Init (CNever).  Each allocator
// makes two classes, so the index joins its Init calls and only the name
// says which runs.
//
//////////////////////////////////////////////////////////////////////////
void TestThreadModelObjectMalloc(void)
{
	CIndexedText	cText;
	CThreadModel	cModel;
	CChars			sz;

	cText.Init(NULL, "ThreadRole");
	cText.Add("Malloc.cpp", THREAD_ROLE_PRELUDE "\
enum ELifetime { LT_Persistent, LT_Transient };\n\
template <class SpecificClass, typename ... Args> SpecificClass* OPMalloc(Args&& ... args) { SpecificClass* p = new SpecificClass(); p->Init(args...); return p; }\n\
template <class SpecificClass, typename ... Args> SpecificClass* OPMallocHeld(void* pvHolder, Args&& ... args) { SpecificClass* p = new SpecificClass(); p->Init(args...); return p; }\n\
template <class SpecificClass, typename ... Args> SpecificClass* OPMallocHeldIn(void* pvHolder, Args&& ... args) { SpecificClass* p = new SpecificClass(); p->Init(args...); return p; }\n\
template <class SpecificClass, typename ... Args> SpecificClass* OPMallocHeldByRoot(Args&& ... args) { SpecificClass* p = new SpecificClass(); p->Init(args...); return p; }\n\
template <class SpecificClass, typename ... Args> SpecificClass* OPNMalloc(const char* szName, Args&& ... args) { SpecificClass* p = new SpecificClass(); p->Init(args...); return p; }\n\
template <class SpecificClass, typename ... Args> SpecificClass* OTMalloc(Args&& ... args) { SpecificClass* p = new SpecificClass(); p->Init(args...); return p; }\n\
template <class SpecificClass, typename ... Args> SpecificClass* OTMallocHeld(void* pvHolder, Args&& ... args) { SpecificClass* p = new SpecificClass(); p->Init(args...); return p; }\n\
template <class SpecificClass, typename ... Args> SpecificClass* OTMallocHeldIn(void* pvHolder, Args&& ... args) { SpecificClass* p = new SpecificClass(); p->Init(args...); return p; }\n\
template <class SpecificClass, typename ... Args> SpecificClass* OTMallocHeldByRoot(Args&& ... args) { SpecificClass* p = new SpecificClass(); p->Init(args...); return p; }\n\
template <class SpecificClass, typename ... Args> SpecificClass* OTNMalloc(const char* szName, Args&& ... args) { SpecificClass* p = new SpecificClass(); p->Init(args...); return p; }\n\
template <class SpecificClass, typename ... Args> SpecificClass* OLMalloc(ELifetime eLifetime, Args&& ... args) { SpecificClass* p = new SpecificClass(); p->Init(args...); return p; }\n\
template <class SpecificClass, typename ... Args> SpecificClass* OLMallocHeld(ELifetime eLifetime, void* pvHolder, Args&& ... args) { SpecificClass* p = new SpecificClass(); p->Init(args...); return p; }\n\
template <class SpecificClass, typename ... Args> SpecificClass* OLMallocHeldIn(ELifetime eLifetime, void* pvHolder, Args&& ... args) { SpecificClass* p = new SpecificClass(); p->Init(args...); return p; }\n\
template <class SpecificClass, typename ... Args> SpecificClass* OLMallocHeldByRoot(ELifetime eLifetime, Args&& ... args) { SpecificClass* p = new SpecificClass(); p->Init(args...); return p; }\n\
template <class SpecificClass, typename ... Args> SpecificClass* OLNMalloc(ELifetime eLifetime, const char* szName, Args&& ... args) { SpecificClass* p = new SpecificClass(); p->Init(args...); return p; }\n\
template <class SpecificClass> SpecificClass* OPMallocNoI(void) { return new SpecificClass(); }\n\
THREAD_NAME(Runner);\n\
class CRunner\n\
{\n\
public:\n\
	THREAD_ROLE(Runner);\n\
	CNativeThread	mcThread;\n\
\n\
	void	Begin(void);\n\
};\n\
void RunnerThread(void* pvData) { }\n\
void CRunner::Begin(void) { mcThread.Start(RunnerThread, this); }\n\
class CBase { public: void Init(int i); };\n\
class CDerived : public CBase { };\n\
class CLate { public: void Init(void); };\n\
class CNever { public: void Init(void); };\n\
void CBase::Init(int i) { }\n\
void CLate::Init(void) { }\n\
void CNever::Init(void) { }\n\
class CPMalloc { public: void Init(void); };\n\
void CPMalloc::Init(void) { }\n\
class CPMallocHeld { public: void Init(void); };\n\
void CPMallocHeld::Init(void) { }\n\
class CPMallocHeldIn { public: void Init(void); };\n\
void CPMallocHeldIn::Init(void) { }\n\
class CPMallocHeldByRoot { public: void Init(void); };\n\
void CPMallocHeldByRoot::Init(void) { }\n\
class CPNMalloc { public: void Init(void); };\n\
void CPNMalloc::Init(void) { }\n\
class CTMalloc { public: void Init(void); };\n\
void CTMalloc::Init(void) { }\n\
class CTMallocHeld { public: void Init(void); };\n\
void CTMallocHeld::Init(void) { }\n\
class CTMallocHeldIn { public: void Init(void); };\n\
void CTMallocHeldIn::Init(void) { }\n\
class CTMallocHeldByRoot { public: void Init(void); };\n\
void CTMallocHeldByRoot::Init(void) { }\n\
class CTNMalloc { public: void Init(void); };\n\
void CTNMalloc::Init(void) { }\n\
class CLMalloc { public: void Init(void); };\n\
void CLMalloc::Init(void) { }\n\
class CLMallocHeld { public: void Init(void); };\n\
void CLMallocHeld::Init(void) { }\n\
class CLMallocHeldIn { public: void Init(void); };\n\
void CLMallocHeldIn::Init(void) { }\n\
class CLMallocHeldByRoot { public: void Init(void); };\n\
void CLMallocHeldByRoot::Init(void) { }\n\
class CLNMalloc { public: void Init(void); };\n\
void CLNMalloc::Init(void) { }\n\
void Menu(void)\n\
{\n\
	OPMalloc<CLate>();\n\
	OPMallocHeld<CLate>(0);\n\
	OPMallocHeldIn<CLate>(0);\n\
	OPMallocHeldByRoot<CLate>();\n\
	OPNMalloc<CLate>(\"Named\");\n\
	OTMalloc<CLate>();\n\
	OTMallocHeld<CLate>(0);\n\
	OTMallocHeldIn<CLate>(0);\n\
	OTMallocHeldByRoot<CLate>();\n\
	OTNMalloc<CLate>(\"Named\");\n\
	OLMalloc<CLate>(LT_Transient);\n\
	OLMallocHeld<CLate>(LT_Transient, 0);\n\
	OLMallocHeldIn<CLate>(LT_Transient, 0);\n\
	OLMallocHeldByRoot<CLate>(LT_Transient);\n\
	OLNMalloc<CLate>(LT_Transient, \"Named\");\n\
}\n\
int main(void)\n\
{\n\
	CRunner cRunner;\n\
	OPMalloc<CPMalloc>();\n\
	OPMallocHeld<CPMallocHeld>(0);\n\
	OPMallocHeldIn<CPMallocHeldIn>(0);\n\
	OPMallocHeldByRoot<CPMallocHeldByRoot>();\n\
	OPNMalloc<CPNMalloc>(\"Named\");\n\
	OTMalloc<CTMalloc>();\n\
	OTMallocHeld<CTMallocHeld>(0);\n\
	OTMallocHeldIn<CTMallocHeldIn>(0);\n\
	OTMallocHeldByRoot<CTMallocHeldByRoot>();\n\
	OTNMalloc<CTNMalloc>(\"Named\");\n\
	OLMalloc<CLMalloc>(LT_Transient);\n\
	OLMallocHeld<CLMallocHeld>(LT_Transient, 0);\n\
	OLMallocHeldIn<CLMallocHeldIn>(LT_Transient, 0);\n\
	OLMallocHeldByRoot<CLMallocHeldByRoot>(LT_Transient);\n\
	OLNMalloc<CLNMalloc>(LT_Transient, \"Named\");\n\
	OPMalloc<CDerived>(2);\n\
	OPMallocNoI<CNever>();\n\
	cRunner.Begin();\n\
	return 0;\n\
}\n");

	cModel.Init(&cText.mcIndex);
	cModel.Build();
	sz.Init();
	cModel.PrintOrder(&sz);
	AssertString("\
CBase::Init(int): on Window, quiet at entry Runner\n\
CLMalloc::Init(): on Window, quiet at entry Runner\n\
CLMallocHeld::Init(): on Window, quiet at entry Runner\n\
CLMallocHeldByRoot::Init(): on Window, quiet at entry Runner\n\
CLMallocHeldIn::Init(): on Window, quiet at entry Runner\n\
CLNMalloc::Init(): on Window, quiet at entry Runner\n\
CPMalloc::Init(): on Window, quiet at entry Runner\n\
CPMallocHeld::Init(): on Window, quiet at entry Runner\n\
CPMallocHeldByRoot::Init(): on Window, quiet at entry Runner\n\
CPMallocHeldIn::Init(): on Window, quiet at entry Runner\n\
CPNMalloc::Init(): on Window, quiet at entry Runner\n\
CRunner::Begin(): leaves running Runner; on Window, quiet at entry Runner\n\
CTMalloc::Init(): on Window, quiet at entry Runner\n\
CTMallocHeld::Init(): on Window, quiet at entry Runner\n\
CTMallocHeldByRoot::Init(): on Window, quiet at entry Runner\n\
CTMallocHeldIn::Init(): on Window, quiet at entry Runner\n\
CTNMalloc::Init(): on Window, quiet at entry Runner\n\
OPMallocNoI(): on Window, quiet at entry Runner\n\
main(): leaves running Runner; on Window, quiet at entry Runner\n", sz.Text());
	sz.Kill();
	cModel.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A job waiting for its own thread: directly, through a wrapper, through
// a virtual's override, as a job handed on (THREAD_RUNS) and through a
// pool given to a library.  Not a job waiting for another pool, nor the
// window waiting for one.
//
//////////////////////////////////////////////////////////////////////////
void TestThreadRoleWaits(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "ThreadRole");
	cText.Add("Jobs.cpp", THREAD_ROLE_PRELUDE "\
THREAD_NAME(Edits);\n\
THREAD_NAME(Indexing);\n\
THREAD_NAME(Pool);\n\
class CBake\n\
{\n\
public:\n\
	CJobs*	mpcJobs;\n\
\n\
	void	SetJobs(CJobs* pcJobs);\n\
	void	Bake(void);\n\
};\n\
void BakeRow(void* pvData) { }\n\
void CBake::SetJobs(CJobs* pcJobs) { mpcJobs = pcJobs; }\n\
void CBake::Bake(void) { mpcJobs->Run(&BakeRow, this); mpcJobs->Wait(); }\n\
class CModel\n\
{\n\
public:\n\
	THREAD_ROLE(Edits);\n\
	CWorkerThreadJobs	mcEdits;\n\
	THREAD_ROLE(Indexing);\n\
	CWorkerThreadJobs	mcIndex;\n\
	THREAD_ROLE(Pool);\n\
	CWorkerThreadJobs	mcPool;\n\
	CBake				mcBake;\n\
\n\
			void	StartJobs(void);\n\
			void	WaitForEdits(void);\n\
	THREAD_RUNS(Edits);\n\
			void	RunEditsJob(JobFunction fJob, void* pvData);\n\
	virtual	void	WaitForUsers(void);\n\
};\n\
class CCodeModel : public CModel\n\
{\n\
public:\n\
	void	WaitForUsers(void) override;\n\
};\n\
void DirectJob(void* pvData) { ((CModel*)pvData)->mcEdits.Wait(); }\n\
void WrapperJob(void* pvData) { ((CModel*)pvData)->WaitForEdits(); }\n\
void VirtualJob(void* pvData) { ((CModel*)pvData)->WaitForUsers(); }\n\
void TyperJob(void* pvData) { ((CModel*)pvData)->WaitForEdits(); }\n\
void PoolJob(void* pvData) { ((CModel*)pvData)->mcBake.Bake(); }\n\
void IndexJob(void* pvData) { ((CModel*)pvData)->WaitForEdits(); }\n\
void CModel::StartJobs(void)\n\
{\n\
	mcBake.SetJobs(&mcPool);\n\
	mcEdits.Run(&DirectJob, this);\n\
	mcEdits.Run(&WrapperJob, this);\n\
	mcEdits.Run(&VirtualJob, this);\n\
	mcIndex.Run(&IndexJob, this);\n\
	mcPool.Run(&PoolJob, this);\n\
}\n\
void CModel::WaitForEdits(void) { mcEdits.Wait(); }\n\
void CModel::RunEditsJob(JobFunction fJob, void* pvData) { mcEdits.Run(fJob, pvData); }\n\
void CModel::WaitForUsers(void) { }\n\
void CCodeModel::WaitForUsers(void) { WaitForEdits(); }\n\
void Typer(CModel* pcModel) { pcModel->RunEditsJob(&TyperJob, pcModel); }\n\
void Save(CModel* pcModel) { pcModel->WaitForEdits(); }\n");

	AssertString("\
Jobs.cpp:25:65: note: [ThreadRole] PoolJob(void*) runs on Pool and waits for every job on Pool, itself among them, so it never finishes: PoolJob(void*) (Jobs.cpp:52) -> CBake::Bake() (Jobs.cpp:25), which waits for Pool (Jobs.cpp:25).  Wait for Pool only from other threads: give the job what it waits for.\n\
Jobs.cpp:48:59: note: [ThreadRole] DirectJob(void*) runs on Edits and waits for every job on Edits, itself among them, so it never finishes: DirectJob(void*) (Jobs.cpp:48), which waits for Edits (Jobs.cpp:48).  Wait for Edits only from other threads: give the job what it waits for.\n\
Jobs.cpp:49:52: note: [ThreadRole] WrapperJob(void*) runs on Edits and waits for every job on Edits, itself among them, so it never finishes: WrapperJob(void*) (Jobs.cpp:49) -> CModel::WaitForEdits() (Jobs.cpp:63), which waits for Edits (Jobs.cpp:63).  Wait for Edits only from other threads: give the job what it waits for.\n\
Jobs.cpp:51:50: note: [ThreadRole] TyperJob(void*) runs on Edits and waits for every job on Edits, itself among them, so it never finishes: TyperJob(void*) (Jobs.cpp:51) -> CModel::WaitForEdits() (Jobs.cpp:63), which waits for Edits (Jobs.cpp:63).  Wait for Edits only from other threads: give the job what it waits for.\n\
Jobs.cpp:66:39: note: [ThreadRole] VirtualJob(void*) runs on Edits and waits for every job on Edits, itself among them, so it never finishes: VirtualJob(void*) (Jobs.cpp:50) -> CCodeModel::WaitForUsers() (Jobs.cpp:66) -> CModel::WaitForEdits() (Jobs.cpp:63), which waits for Edits (Jobs.cpp:63).  Wait for Edits only from other threads: give the job what it waits for.\n\
Analysed 1 files: 0 warnings, 5 for review, 0 suppressed.\n\
  ThreadRole (review): 5\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A mark in a function's body, or before no declaration, and a function
// running on a thread its THREAD_ON marks don't name.
//
//////////////////////////////////////////////////////////////////////////
void TestThreadRoleMarks(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "ThreadRole");
	cText.Add("Marks.cpp", THREAD_ROLE_PRELUDE "\
THREAD_NAME(Edits);\n\
class CView\n\
{\n\
public:\n\
	THREAD_ROLE(Edits);\n\
	CWorkerThreadJobs	mcEdits;\n\
\n\
	void	Begin(void);\n\
	THREAD_ON(Window);\n\
	void	Draw(void);\n\
	THREAD_ON(Edits);\n\
	void	Parse(void);\n\
	THREAD_ON(Window);\n\
};\n\
void EditsJob(void* pvData) { ((CView*)pvData)->Draw(); ((CView*)pvData)->Parse(); }\n\
void CView::Begin(void) { THREAD_ON(Window); mcEdits.Run(&EditsJob, this); Parse(); }\n\
void CView::Draw(void) { }\n\
void CView::Parse(void) { }\n");

	AssertString("\
Marks.cpp:21:7: note: [ThreadRole] CView::Draw() is marked THREAD_ON for Window but runs on Edits: EditsJob(void*) (Marks.cpp:26) -> CView::Draw() (Marks.cpp:28).  Mark the thread too, or call it only from the threads it is marked for.\n\
Marks.cpp:23:7: note: [ThreadRole] CView::Parse() is marked THREAD_ON for Edits but runs on Window, called by a function no thread is started in.  Mark the thread too, or call it only from the threads it is marked for.\n\
Marks.cpp:24:2: note: [ThreadRole] THREAD_ON(Window) marks nothing: no declaration follows it.  Move it to the line above the declaration it is about.\n\
Marks.cpp:27:27: note: [ThreadRole] THREAD_ON(Window) is in a function's body, where it marks nothing.  Move it to the line above the declaration it is about.\n\
Analysed 1 files: 0 warnings, 4 for review, 0 suppressed.\n\
  ThreadRole (review): 4\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A pool given to the page (baking on the window's thread) and to the
// baker's thread is waited for from both: reported.  One only the window
// waits for isn't.
//
//////////////////////////////////////////////////////////////////////////
void TestSharedPool(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "SharedPool");
	cText.Add("Bake.cpp", THREAD_ROLE_PRELUDE "\
THREAD_NAME(Pool);\n\
THREAD_NAME(Solo);\n\
THREAD_NAME(Baker);\n\
class CBake\n\
{\n\
public:\n\
	CJobs*	mpcJobs;\n\
\n\
	void	SetJobs(CJobs* pcJobs);\n\
	void	Bake(void);\n\
};\n\
void BakeRow(void* pvData) { }\n\
void CBake::SetJobs(CJobs* pcJobs) { mpcJobs = pcJobs; }\n\
void CBake::Bake(void)\n\
{\n\
	mpcJobs->Run(&BakeRow, this);\n\
	mpcJobs->Wait();\n\
}\n\
class CBaker\n\
{\n\
public:\n\
	THREAD_ROLE(Baker);\n\
	CNativeThread	mcThread;\n\
	CBake			mcBake;\n\
\n\
	void	Begin(CJobs* pcJobs);\n\
};\n\
void BakerThread(void* pvData) { ((CBaker*)pvData)->mcBake.Bake(); }\n\
void CBaker::Begin(CJobs* pcJobs)\n\
{\n\
	mcBake.SetJobs(pcJobs);\n\
	mcThread.Start(BakerThread, this);\n\
}\n\
class CPage\n\
{\n\
public:\n\
	CBake	mcBake;\n\
\n\
	void	SetJobs(CJobs* pcJobs);\n\
	void	Draw(void);\n\
};\n\
void CPage::SetJobs(CJobs* pcJobs) { mcBake.SetJobs(pcJobs); }\n\
void CPage::Draw(void) { mcBake.Bake(); }\n\
THREAD_ROLE(Pool);\n\
CWorkerThreadJobs	gcPool;\n\
THREAD_ROLE(Solo);\n\
CWorkerThreadJobs	gcSolo;\n\
void SetUp(CPage* pcPage, CBaker* pcBaker)\n\
{\n\
	pcPage->SetJobs(&gcPool);\n\
	pcBaker->Begin(&gcPool);\n\
}\n\
void Flush(void) { gcSolo.Wait(); }\n");

	AssertString("\
Bake.cpp:56:1: note: [SharedPool] Pool is waited for from Window and Baker, and a Wait waits for every job on it, the other threads' too: Window: CBake::Bake() (Bake.cpp:25), which waits for Pool (Bake.cpp:28); Baker: BakerThread(void*) (Bake.cpp:39) -> CBake::Bake() (Bake.cpp:25), which waits for Pool (Bake.cpp:28).  Give each thread a pool of its own, or, if their waits never overlap, suppress this saying why.\n\
Analysed 1 files: 0 warnings, 1 for review, 0 suppressed.\n\
  SharedPool (review): 1\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A field written on the window's thread and read on a job's with no
// lock held at both is reported (the IDE's F6), at its declaration, where
// one kept safe by order is suppressed; not one under a lock at both, nor
// one written only in Init, nor one of a class with no lock (CQuestion: a
// thread-safe class has one, RacerD's rule).
//
//////////////////////////////////////////////////////////////////////////
void TestLockConsistencyThreads(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "LockConsistency");
	cText.Add("Files.cpp", THREAD_ROLE_PRELUDE "\
class CMutex { public: void Lock(void); void Unlock(void); };\n\
class CFiles { public: void Put(int i); int Get(int i); };  class CQuestion { public: int miLine; };\n\
THREAD_NAME(Edits);\n\
class CModel\n\
{\n\
public:\n\
	THREAD_ROLE(Edits);\n\
	CWorkerThreadJobs	mcEdits;\n\
	CFiles				mcProjectFiles;\n\
	CFiles				mcLocked;\n\
	//noinspection LockConsistency: ForgetFiles waits for the edits thread first.\n\
	CFiles				mcOrdered;\n\
	CMutex				mcMutex;\n\
	int					miCount;  CQuestion  mcQuestion;\n\
\n\
	void	Init(void);\n\
	void	FindProjectFiles(void);\n\
	int		FindProjectOfFile(void);\n\
	void	StartJobs(void);\n\
};\n\
void ParseJob(void* pvData) { ((CModel*)pvData)->FindProjectOfFile(); }\n\
void CModel::Init(void) { mcProjectFiles.Put(0); miCount = 0; }\n\
void CModel::FindProjectFiles(void)\n\
{\n\
	mcProjectFiles.Put(1);\n\
	mcMutex.Lock();\n\
	mcLocked.Put(1);\n\
	mcMutex.Unlock();\n\
	mcOrdered.Put(1);  mcQuestion.miLine = 1;\n\
}\n\
int CModel::FindProjectOfFile(void)\n\
{\n\
	int	i;\n\
\n\
	mcMutex.Lock();\n\
	i = mcLocked.Get(1);\n\
	mcMutex.Unlock();\n\
	return mcProjectFiles.Get(1) + mcOrdered.Get(1) + i + miCount + mcQuestion.miLine;\n\
}\n\
void CModel::StartJobs(void) { mcEdits.Run(&ParseJob, this); }\n");

	AssertString("\
Files.cpp:20:12: note: [LockConsistency] CModel::mcProjectFiles is written on Window, in CModel::FindProjectFiles() (Files.cpp:36), and read on Edits, in CModel::FindProjectOfFile() (Files.cpp:49), with no lock held at both.  Hold one lock over both, or, if an order the check doesn't see keeps them apart, suppress this saying why.\n\
Analysed 1 files: 0 warnings, 1 for review, 1 suppressed.\n\
  LockConsistency (review): 1, 1 suppressed\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A CSharedMutex is a lock: a field written under its Lock on the
// window's thread and read under its LockShared on a job's isn't reported
// (miShared), one written with no lock is (miUnlocked).
//
//////////////////////////////////////////////////////////////////////////
void TestLockConsistencySharedMutex(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "LockConsistency");
	cText.Add("Index.cpp", THREAD_ROLE_PRELUDE "\
class CSharedMutex { public: void Lock(void); void Unlock(void); void LockShared(void); void UnlockShared(void); };\n\
THREAD_NAME(Analysis);\n\
class CIndex\n\
{\n\
public:\n\
	THREAD_ROLE(Analysis);\n\
	CWorkerThreadJobs	mcAnalysis;\n\
	CSharedMutex		mcMutex;\n\
	int					miShared;\n\
	int					miUnlocked;\n\
\n\
	void	Merge(void);\n\
	int		Analyse(void);\n\
	void	StartAnalysis(void);\n\
};\n\
void AnalysisJob(void* pvData) { ((CIndex*)pvData)->Analyse(); }\n\
void CIndex::Merge(void)\n\
{\n\
	mcMutex.Lock();\n\
	miShared = 1;\n\
	mcMutex.Unlock();\n\
	miUnlocked = 1;\n\
}\n\
int CIndex::Analyse(void)\n\
{\n\
	int	i;\n\
\n\
	mcMutex.LockShared();\n\
	i = miShared + miUnlocked;\n\
	mcMutex.UnlockShared();\n\
	return i;\n\
}\n\
void CIndex::StartAnalysis(void) { mcAnalysis.Run(&AnalysisJob, this); }\n");

	AssertString("\
Index.cpp:21:10: note: [LockConsistency] CIndex::miUnlocked is written on Window, in CIndex::Merge() (Index.cpp:33), and read on Analysis, in CIndex::Analyse() (Index.cpp:40), with no lock held at both.  Hold one lock over both, or, if an order the check doesn't see keeps them apart, suppress this saying why.\n\
Analysed 1 files: 0 warnings, 1 for review, 0 suppressed.\n\
  LockConsistency (review): 1\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A field written where the other thread is quiet isn't reported: after
// a wait for the edits thread and before its next job (miWaited), from
// the program's entry before the runner starts (miBefore), in a pause
// (miPaused).  One written after the job is given (miAfterRun), or from
// a menu while the runner runs (miMenu), is (step 27), even read after
// the runner waits for the window (THREAD_WAITS(Window): the window's
// thread is never quiet).
//
//////////////////////////////////////////////////////////////////////////
void TestLockConsistencyOrder(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "LockConsistency");
	cText.Add("Order.cpp", THREAD_ROLE_PRELUDE "\
#define THREAD_RESUMES(Name) static_assert(sizeof(SThreadName_##Name*) != 0, \"Thread resumes\")\n\
class CMutex { public: void Lock(void); void Unlock(void); };\n\
THREAD_NAME(Edits);\n\
THREAD_NAME(Runner);\n\
class CRunner\n\
{\n\
public:\n\
	THREAD_ROLE(Runner);\n\
	CNativeThread	mcThread;\n\
	CMutex			mcMutex;\n\
	int				miBefore;\n\
	int				miPaused;\n\
	int				miMenu;\n\
\n\
	void	Begin(void);\n\
	THREAD_WAITS(Runner);\n\
	void	Pause(void);\n\
	THREAD_RESUMES(Runner);\n\
	void	Resume(void);\n\
	void	SetBefore(void);\n\
	void	SetPaused(void);\n\
	void	SetMenu(void);\n\
	void	Step(void);\n\
	THREAD_WAITS(Window);\n\
	void	WaitWhilePaused(void);\n\
};\n\
void RunnerThread(void* pvData) { ((CRunner*)pvData)->Step(); }\n\
void CRunner::Begin(void) { mcThread.Start(RunnerThread, this); }\n\
void CRunner::Pause(void) { }\n\
void CRunner::Resume(void) { }\n\
void CRunner::SetBefore(void) { miBefore = 1; }\n\
void CRunner::SetPaused(void) { miPaused = 1; }\n\
void CRunner::SetMenu(void) { miMenu = 1; }\n\
void CRunner::WaitWhilePaused(void) { }\n\
void CRunner::Step(void) { WaitWhilePaused();  miBefore++;  miPaused++;  miMenu++; }\n\
class CModel\n\
{\n\
public:\n\
	THREAD_ROLE(Edits);\n\
	CWorkerThreadJobs	mcEdits;\n\
	CMutex				mcMutex;\n\
	int					miWaited;\n\
	int					miAfterRun;\n\
\n\
	void	Process(void);\n\
	void	Parse(void);\n\
};\n\
void EditsJob(void* pvData) { ((CModel*)pvData)->Parse(); }\n\
void CModel::Process(void)\n\
{\n\
	mcEdits.Wait();\n\
	miWaited = 1;\n\
	mcEdits.Run(&EditsJob, this);\n\
	miAfterRun = 1;\n\
}\n\
void CModel::Parse(void) { miWaited++;  miAfterRun++; }\n\
void Reset(CRunner* pcRunner) { pcRunner->Pause(); pcRunner->SetPaused(); pcRunner->Resume(); }\n\
void Menu(CRunner* pcRunner) { pcRunner->SetMenu(); }\n\
int main(void) { CRunner cRunner; cRunner.SetBefore(); cRunner.Begin(); return 0; }\n");

	AssertString("\
Order.cpp:24:9: note: [LockConsistency] CRunner::miMenu is written on Window, in CRunner::SetMenu() (Order.cpp:44), and written on Runner, in CRunner::Step() (Order.cpp:46), with no lock held at both.  Hold one lock over both, or, if an order the check doesn't see keeps them apart, suppress this saying why.\n\
Order.cpp:54:10: note: [LockConsistency] CModel::miAfterRun is written on Window, in CModel::Process() (Order.cpp:65), and written on Edits, in CModel::Parse() (Order.cpp:67), with no lock held at both.  Hold one lock over both, or, if an order the check doesn't see keeps them apart, suppress this saying why.\n\
Analysed 1 files: 0 warnings, 2 for review, 0 suppressed.\n\
  LockConsistency (review): 2\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// An Unlock leaving early in a branch, another after it, doesn't end the
// lock: miShown, read after the branch, is under it; miLast, read after
// the last Unlock, isn't.  A call through a pointer field (mpcScreen->)
// doesn't write it.
//
//////////////////////////////////////////////////////////////////////////
void TestLockConsistencyEarlyUnlock(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "LockConsistency");
	cText.Add("Board.cpp", THREAD_ROLE_PRELUDE "\
class CMutex { public: void Lock(void); void Unlock(void); };  class CScreen { public: void Draw(void); };\n\
THREAD_NAME(Runner);\n\
class CBoard\n\
{\n\
public:\n\
	THREAD_ROLE(Runner);\n\
	CWorkerThreadJobs	mcRunner;\n\
	CMutex				mcMutex;\n\
	int					miShown;\n\
	int					miLast;  CScreen*  mpcScreen;\n\
\n\
	void	EndFrame(void);\n\
	int		GetFrame(void);\n\
	void	StartRunner(void);\n\
};\n\
void RunJob(void* pvData) { ((CBoard*)pvData)->EndFrame(); }\n\
void CBoard::EndFrame(void)\n\
{\n\
	mcMutex.Lock();\n\
	miShown++;\n\
	miLast = 1;  mpcScreen->Draw();\n\
	mcMutex.Unlock();\n\
}\n\
int CBoard::GetFrame(void)\n\
{\n\
	int	i;\n\
\n\
	mcMutex.Lock();\n\
	if (miShown == 0)\n\
	{\n\
		mcMutex.Unlock();\n\
		return 0;\n\
	}\n\
	i = miShown;\n\
	mcMutex.Unlock();\n\
	mpcScreen->Draw();  return i + miLast;\n\
}\n\
void CBoard::StartRunner(void) { mcRunner.Run(&RunJob, this); }\n");

	AssertString("\
Board.cpp:21:10: note: [LockConsistency] CBoard::miLast is written on Runner, in CBoard::EndFrame() (Board.cpp:32), and read on Window, in CBoard::GetFrame() (Board.cpp:47), with no lock held at both.  Hold one lock over both, or, if an order the check doesn't see keeps them apart, suppress this saying why.\n\
Analysed 1 files: 0 warnings, 1 for review, 0 suppressed.\n\
  LockConsistency (review): 1\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A lock held by the class's own Lock (miOwnLock), by every caller
// (miCallers) and by a guard whose destructor lets it go (miGuarded), and
// a field written only by what Init calls (miMade): none is reported, nor
// a use in Class.  One a caller of which doesn't hold it (miOneCaller) is.
//
//////////////////////////////////////////////////////////////////////////
void TestLockConsistencyCallers(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "LockConsistency");
	cText.Add("Mixer.cpp", THREAD_ROLE_PRELUDE "\
class CMutex { public: void Lock(void); void Unlock(void); };\n\
THREAD_NAME(Mixing);\n\
CMutex gcGate;\n\
void GateLeave(void) { gcGate.Unlock(); }\n\
class CGate { public: CGate(); ~CGate(); };\n\
CGate::CGate() { gcGate.Lock(); }\n\
CGate::~CGate() { GateLeave(); }\n\
class CMixer\n\
{\n\
public:\n\
	THREAD_ROLE(Mixing);\n\
	CWorkerThreadJobs	mcMixing;\n\
	CMutex				mcMutex;\n\
	int					miOwnLock;\n\
	int					miCallers;\n\
	int					miGuarded;\n\
	int					miMade;\n\
	int					miOneCaller;\n\
\n\
	void	Init(void);\n\
	void	Class(void);\n\
	void	Lock(void);\n\
	void	Unlock(void);\n\
	void	Set(void);\n\
	void	Mix(void);\n\
	void	Step(void);\n\
	void	Make(void);\n\
	void	Loose(void);\n\
	void	StartMixing(void);\n\
};\n\
void MixJob(void* pvData) { ((CMixer*)pvData)->Mix(); ((CMixer*)pvData)->Loose(); }\n\
void CMixer::Init(void) { Make(); }\n\
void CMixer::Class(void) { miOwnLock++; miCallers++; }\n\
void CMixer::Lock(void) { mcMutex.Lock(); }\n\
void CMixer::Unlock(void) { mcMutex.Unlock(); }\n\
void CMixer::Make(void) { miMade = 1; }\n\
void CMixer::Step(void) { miCallers++; }\n\
void CMixer::Loose(void) { miOneCaller++; }\n\
void CMixer::Set(void)\n\
{\n\
	CGate	cGate;\n\
\n\
	miGuarded = 1;\n\
	Lock();\n\
	miOwnLock = 1;\n\
	Step();\n\
	Loose();\n\
	Unlock();\n\
}\n\
void CMixer::Mix(void)\n\
{\n\
	CGate	cGate;\n\
\n\
	miGuarded++;\n\
	Lock();\n\
	miOwnLock += miMade;\n\
	Step();\n\
	Unlock();\n\
}\n\
void CMixer::StartMixing(void) { mcMixing.Run(&MixJob, this); }\n");

	AssertString("\
Mixer.cpp:29:10: note: [LockConsistency] CMixer::miOneCaller is written on Window, in CMixer::Loose() (Mixer.cpp:49), and written on Mixing, in CMixer::Loose() (Mixer.cpp:49), with no lock held at both.  Hold one lock over both, or, if an order the check doesn't see keeps them apart, suppress this saying why.\n\
Analysed 1 files: 0 warnings, 1 for review, 0 suppressed.\n\
  LockConsistency (review): 1\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The fields of CMixer that szFindings reports, in order, are szExpected.
//
//////////////////////////////////////////////////////////////////////////
static void TestLockConsistencyUncalledFields(CChars* pszFindings, const char* szExpected)
{
	static const char*	aszFields[] = {"miHeld", "miStepped", "miSet", "miPainted", "miClicked", "miReset", "miLoose", "miMost"};
	CChars				szFields;
	CChars				szFinding;
	size				i;

	szFields.Init();
	for (i = 0; i < sizeof(aszFields) / sizeof(aszFields[0]); i++)
	{
		szFinding.Init("[LockConsistency] CMixer::");
		szFinding.Append(aszFields[i]);
		szFinding.Append(" is ");
		if (pszFindings->Contains(szFinding.Text()))
		{
			if (!szFields.Empty())
			{
				szFields.Append(" ");
			}
			szFields.Append(aszFields[i]);
		}
		szFinding.Kill();
	}
	AssertString(szExpected, szFields.Text());
	szFields.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A library's function that nothing calls is for a program or a test not
// read here, so it isn't the window's: Hold's field isn't reported, nor
// the one Step writes, which only Hold calls, nor N of M's for Peek.
// Still the window's: one a program calls (Set), a virtual (Paint), one
// whose address is taken (Click), one whose call the index can't read
// (Reset: another body has its name), and a program's own (Main.cpp's
// Loose).  With no program known, Hold is the window's too.
//
//////////////////////////////////////////////////////////////////////////
static void TestLockConsistencyUncalledRun(const char* szProgram, const char* szExpected)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "LockConsistency");
	cText.Add("Mixer.cpp", THREAD_ROLE_PRELUDE "\
class CMutex { public: void Lock(void); void Unlock(void); };\n\
THREAD_NAME(Mixing);\n\
class CMixer\n\
{\n\
public:\n\
	THREAD_ROLE(Mixing);\n\
	CWorkerThreadJobs	mcMixing;\n\
	CMutex				mcMutex;\n\
	int					miHeld;\n\
	int					miStepped;\n\
	int					miSet;\n\
	int					miPainted;\n\
	int					miClicked;\n\
	int					miReset;\n\
	int					miLoose;\n\
	int					miMost;\n\
\n\
	void			Hold(void);\n\
	void			Step(void);\n\
	void			Set(void);\n\
	virtual void	Paint(void);\n\
	void			Reset(void);\n\
	int				Peek(void);\n\
	void			Mix(void);\n\
	void			StartMixing(void);\n\
};\n\
CMixer gcMixer;\n\
void MixJob(void* pvData) { ((CMixer*)pvData)->Mix(); }\n\
void CMixer::Hold(void) { miHeld = 1; Step(); }\n\
void CMixer::Step(void) { miStepped = 1; }\n\
void CMixer::Set(void) { miSet = 1; }\n\
void CMixer::Paint(void) { miPainted = 1; }\n\
void Click(void* pvData) { gcMixer.miClicked = 1; }\n\
JobFunction gfClick = &Click;\n\
void CMixer::Reset(void) { miReset = 1; }\n\
template<class T> void ResetAll(T* pt) { pt->Reset(); }\n\
int CMixer::Peek(void) { return miMost; }\n\
void CMixer::Mix(void)\n\
{\n\
	miHeld++;\n\
	miStepped++;\n\
	miSet++;\n\
	miPainted++;\n\
	miClicked++;\n\
	miReset++;\n\
	miLoose++;\n\
	mcMutex.Lock();\n\
	miMost++;\n\
	miMost++;\n\
	miMost++;\n\
	mcMutex.Unlock();\n\
}\n\
void CMixer::StartMixing(void) { mcMixing.Run(&MixJob, this); }\n");
	cText.Add("Main.cpp", "\
class CMixer { public: int miLoose; void Set(void); void StartMixing(void); };\n\
extern CMixer gcMixer;\n\
void Loose(void) { gcMixer.miLoose = 1; }\n\
int main(void) { gcMixer.StartMixing(); gcMixer.Set(); return 0; }\n");
	if (szProgram)
	{
		cText.AddProgramFile(szProgram);
	}
	cText.Run(&sz);
	TestLockConsistencyUncalledFields(&sz, szExpected);
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestLockConsistencyUncalled(void)
{
	TestLockConsistencyUncalledRun("Main.cpp", "miSet miPainted miClicked miReset miLoose");
	TestLockConsistencyUncalledRun(NULL, "miHeld miStepped miSet miPainted miClicked miReset miLoose miMost");
}


//////////////////////////////////////////////////////////////////////////
//
// Guards read from the functions as they are expanded: one a macro writes
// (miMacro), one handed its lock (miHanded), and a macro named as a lock
// that comes to nothing (miNothing) hold theirs, so none is reported; nor
// is one under a lock that is a typedef (miTypedef), as gcObjectsLock is,
// or in a function that says it is called with it (miStated).  A
// guard holds to the end of its block (miInner is after it), and one
// handed another lock doesn't share it (miHandedOther).  A macro that is a
// value isn't a lock.
//
//////////////////////////////////////////////////////////////////////////
void TestLockConsistencyGuards(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "LockConsistency");
	cText.Add("Mixer.cpp", THREAD_ROLE_PRELUDE "\
class CMutex { public: void Lock(void); void Unlock(void); };\n\
THREAD_NAME(Mixing);\n\
CMutex gcGate;\n\
class CGate { public: CGate(); ~CGate(); };\n\
CGate::CGate() { gcGate.Lock(); }\n\
CGate::~CGate() { gcGate.Unlock(); }\n\
class CHolds { protected: CMutex* mpcLock; public: CHolds(CMutex* pcLock); ~CHolds(); };\n\
CHolds::CHolds(CMutex* pcLock) { mpcLock = pcLock; mpcLock->Lock(); }\n\
CHolds::~CHolds() { if (mpcLock) { mpcLock->Unlock(); } }\n\
#define GATE_WRITE() CGate cGate\n\
#define NO_THREADS_LOCK(Name)\n\
template<class LOCK> class CRecursiveLock { protected: LOCK mcLock; public: void Lock(void); void Unlock(void); bool IsLockedByThisThread(void); };\n\
typedef CRecursiveLock<CMutex> CRecursiveMutex;\n\
typedef CRecursiveMutex CGateMutex;\n\
CGateMutex gcTypedef;\n\
void TypedefLock(void) { gcTypedef.Lock(); }\n\
void TypedefUnlock(void) { gcTypedef.Unlock(); }\n\
void TypedefLeave(void) { TypedefUnlock(); }\n\
class CTypedefGate { protected: int miHeld; public: CTypedefGate(const void* pv); ~CTypedefGate(); };\n\
inline CTypedefGate::CTypedefGate(const void* pv) { miHeld = 1; TypedefLock(); }\n\
inline CTypedefGate::~CTypedefGate() { if (miHeld != 0) { TypedefLeave(); } }\n\
#define TYPEDEF_WRITE() CTypedefGate cTypedefGate(this)\n\
bool TypedefIsInside(void) { return gcTypedef.IsLockedByThisThread(); }\n\
void NotInside(void);\n\
#define TYPEDEF_INSIDE() do { if (!TypedefIsInside()) { NotInside(); } } while (false)\n\
#define KEYS_LOCK 5\n\
class CMixer\n\
{\n\
public:\n\
	THREAD_ROLE(Mixing);\n\
	CWorkerThreadJobs	mcMixing;\n\
	CMutex				mcMutex;\n\
	CMutex				mcOther;\n\
	int					miMacro;\n\
	int					miInner;\n\
	int					miHanded;\n\
	int					miHandedOther;\n\
	int					miNothing;\n\
	int					miTypedef;\n\
	int					miStated;\n\
	int					miKeys;\n\
\n\
	void	Set(void);\n\
	void	Stated(void);\n\
	void	Mix(void);\n\
	void	StartMixing(void);\n\
};\n\
void MixJob(void* pvData) { ((CMixer*)pvData)->Mix(); }\n\
void CMixer::Set(void)\n\
{\n\
	GATE_WRITE();\n\
	miMacro = 1;\n\
	{\n\
		CHolds	cHolds(&mcMutex);\n\
\n\
		miHanded = 1;\n\
		miInner = 1;\n\
	}\n\
	CHolds	cAgain(&mcOther);\n\
	miHandedOther = 1;\n\
	Stated();\n\
	NO_THREADS_LOCK(gcGate);\n\
	miNothing = 1;\n\
	TYPEDEF_WRITE();\n\
	miTypedef = 1;\n\
}\n\
void CMixer::Stated(void)\n\
{\n\
	TYPEDEF_INSIDE();\n\
	miStated++;\n\
}\n\
void CMixer::Mix(void)\n\
{\n\
	{\n\
		GATE_WRITE();\n\
		miMacro++;\n\
	}\n\
	miInner++;\n\
	Stated();\n\
	{\n\
		CHolds	cHolds(&mcMutex);\n\
		miHanded++;\n\
		miHandedOther++;\n\
	}\n\
	miKeys = KEYS_LOCK;\n\
	NO_THREADS_LOCK(gcGate);\n\
	miNothing++;\n\
	TYPEDEF_WRITE();\n\
	miTypedef++;\n\
}\n\
void CMixer::StartMixing(void) { mcMixing.Run(&MixJob, this); }\n");

	AssertString("\
Mixer.cpp:46:10: note: [LockConsistency] CMixer::miInner is written on Window, in CMixer::Set() (Mixer.cpp:68), and written on Mixing, in CMixer::Mix() (Mixer.cpp:89), with no lock held at both.  Hold one lock over both, or, if an order the check doesn't see keeps them apart, suppress this saying why.\n\
Mixer.cpp:48:10: note: [LockConsistency] CMixer::miHandedOther is written on Window, in CMixer::Set() (Mixer.cpp:71), and written on Mixing, in CMixer::Mix() (Mixer.cpp:94), with no lock held at both.  Hold one lock over both, or, if an order the check doesn't see keeps them apart, suppress this saying why.\n\
Analysed 1 files: 0 warnings, 2 for review, 0 suppressed.\n\
  LockConsistency (review): 2\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Calls of a class with a lock of its own (mcQueue) and of a condition
// variable (mcWake) aren't writes of the field.  Its Init is
// (mcMadeAgain), and so is a call of a class without one (mcList).
//
//////////////////////////////////////////////////////////////////////////
void TestLockConsistencyLocksItself(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "LockConsistency");
	cText.Add("Mixer.cpp", THREAD_ROLE_PRELUDE "\
class CMutex { public: void Lock(void); void Unlock(void); };\n\
class CConditionVariable { public: void WakeAll(void); };\n\
class CList { public: void Add(int i); };\n\
THREAD_NAME(Mixing);\n\
class CQueue\n\
{\n\
protected:\n\
	CMutex	mcMutex;\n\
	int		miCount;\n\
public:\n\
	void	Init(void);\n\
	void	Push(void);\n\
};\n\
void CQueue::Init(void) { miCount = 0; }\n\
void CQueue::Push(void) { mcMutex.Lock(); miCount++; mcMutex.Unlock(); }\n\
class CMixer\n\
{\n\
public:\n\
	THREAD_ROLE(Mixing);\n\
	CWorkerThreadJobs	mcMixing;\n\
	CMutex				mcMutex;\n\
	CQueue				mcQueue;\n\
	CQueue				mcMadeAgain;\n\
	CConditionVariable	mcWake;\n\
	CList				mcList;\n\
\n\
	void	Set(void);\n\
	void	Mix(void);\n\
	void	StartMixing(void);\n\
};\n\
void MixJob(void* pvData) { ((CMixer*)pvData)->Mix(); }\n\
void CMixer::Set(void)\n\
{\n\
	mcQueue.Push();\n\
	mcMadeAgain.Init();\n\
	mcWake.WakeAll();\n\
	mcList.Add(1);\n\
}\n\
void CMixer::Mix(void)\n\
{\n\
	mcQueue.Push();\n\
	mcMadeAgain.Push();\n\
	mcWake.WakeAll();\n\
	mcList.Add(2);\n\
}\n\
void CMixer::StartMixing(void) { mcMixing.Run(&MixJob, this); }\n");

	AssertString("\
Mixer.cpp:34:12: note: [LockConsistency] CMixer::mcMadeAgain is written on Window, in CMixer::Set() (Mixer.cpp:46), and read on Mixing, in CMixer::Mix() (Mixer.cpp:53), with no lock held at both.  Hold one lock over both, or, if an order the check doesn't see keeps them apart, suppress this saying why.\n\
Mixer.cpp:36:11: note: [LockConsistency] CMixer::mcList is written on Window, in CMixer::Set() (Mixer.cpp:48), and written on Mixing, in CMixer::Mix() (Mixer.cpp:55), with no lock held at both.  Hold one lock over both, or, if an order the check doesn't see keeps them apart, suppress this saying why.\n\
Analysed 1 files: 0 warnings, 2 for review, 0 suppressed.\n\
  LockConsistency (review): 2\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A field whose uses are all on one thread, under a lock in 3 places and
// without it in 1, is reported (N of M); one under it in 2 isn't.
//
//////////////////////////////////////////////////////////////////////////
void TestLockConsistencyNofM(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "LockConsistency");
	cText.Add("Device.cpp", THREAD_ROLE_PRELUDE "\
class CMutex { public: void Lock(void); void Unlock(void); };\n\
class CDevice\n\
{\n\
public:\n\
	CMutex	mcMutex;\n\
	int		miFrame;\n\
	int		miLine;\n\
\n\
	void	A(void);\n\
	void	B(void);\n\
	void	C(void);\n\
	void	D(void);\n\
};\n\
void CDevice::A(void)\n\
{\n\
	mcMutex.Lock();\n\
	miFrame = 1;\n\
	miLine = 1;\n\
	mcMutex.Unlock();\n\
}\n\
void CDevice::B(void)\n\
{\n\
	mcMutex.Lock();\n\
	miFrame++;\n\
	miLine++;\n\
	mcMutex.Unlock();\n\
}\n\
void CDevice::C(void)\n\
{\n\
	mcMutex.Lock();\n\
	miFrame--;\n\
	mcMutex.Unlock();\n\
}\n\
void CDevice::D(void)\n\
{\n\
	miFrame = 4;\n\
	miLine = 4;\n\
}\n");

	AssertString("\
Device.cpp:17:7: note: [LockConsistency] CDevice::miFrame is used under CDevice::mcMutex in 3 places and without a lock in 1: CDevice::D() (Device.cpp:47).  Take the lock there too, or suppress this saying why it needn't be.\n\
Analysed 1 files: 0 warnings, 1 for review, 0 suppressed.\n\
  LockConsistency (review): 1\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A wait for the edits thread made holding a lock a job on it takes
// (step 28): through a call (Save) and directly (Direct).  Not one made
// after the lock is released (Released), nor holding a lock the thread
// never takes (Other), nor a condition variable's Wait (Notify).
//
//////////////////////////////////////////////////////////////////////////
void TestLockConsistencyHeldWait(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "LockConsistency");
	cText.Add("Held.cpp", THREAD_ROLE_PRELUDE "\
class CMutex { public: void Lock(void); void Unlock(void); };\n\
class CConditionVariable { public: void Wait(CMutex* pcMutex); };\n\
THREAD_NAME(Edits);\n\
class CModel\n\
{\n\
public:\n\
	THREAD_ROLE(Edits);\n\
	CWorkerThreadJobs	mcEdits;\n\
	CMutex				mcMutex;\n\
	CMutex				mcOther;\n\
	CConditionVariable	mcChanged;\n\
\n\
	void	StartJobs(void);\n\
	void	WaitForEdits(void);\n\
	void	Parse(void);\n\
	void	Save(void);\n\
	void	Direct(void);\n\
	void	Released(void);\n\
	void	Other(void);\n\
	void	Notify(void);\n\
};\n\
void EditsJob(void* pvData) { ((CModel*)pvData)->Parse(); }\n\
void CModel::StartJobs(void) { mcEdits.Run(&EditsJob, this); }\n\
void CModel::WaitForEdits(void) { mcEdits.Wait(); }\n\
void CModel::Parse(void)\n\
{\n\
	mcMutex.Lock();\n\
	mcMutex.Unlock();\n\
}\n\
void CModel::Save(void)\n\
{\n\
	mcMutex.Lock();\n\
	WaitForEdits();\n\
	mcMutex.Unlock();\n\
}\n\
void CModel::Direct(void)\n\
{\n\
	mcMutex.Lock();\n\
	mcEdits.Wait();\n\
	mcMutex.Unlock();\n\
}\n\
void CModel::Released(void)\n\
{\n\
	mcMutex.Lock();\n\
	mcMutex.Unlock();\n\
	WaitForEdits();\n\
}\n\
void CModel::Other(void)\n\
{\n\
	mcOther.Lock();\n\
	WaitForEdits();\n\
	mcOther.Unlock();\n\
}\n\
void CModel::Notify(void)\n\
{\n\
	mcMutex.Lock();\n\
	mcChanged.Wait(&mcMutex);\n\
	mcMutex.Unlock();\n\
}\n");

	AssertString("\
Held.cpp:44:2: note: [LockConsistency] CModel::Save() holds CModel::mcMutex while it waits for Edits: CModel::Save() (Held.cpp:44) -> CModel::WaitForEdits() (Held.cpp:35), which waits for Edits (Held.cpp:35).  Edits takes CModel::mcMutex in CModel::Parse() (Held.cpp:38), so if a job there is waiting for the lock, neither it nor the wait ever ends.  Release the lock before the wait, or, if no job on Edits can be waiting for it then, suppress this saying why.\n\
Held.cpp:50:10: note: [LockConsistency] CModel::Direct() holds CModel::mcMutex while it waits for Edits: CModel::Direct() (Held.cpp:50), which waits for Edits.  Edits takes CModel::mcMutex in CModel::Parse() (Held.cpp:38), so if a job there is waiting for the lock, neither it nor the wait ever ends.  Release the lock before the wait, or, if no job on Edits can be waiting for it then, suppress this saying why.\n\
Analysed 1 files: 0 warnings, 2 for review, 0 suppressed.\n\
  LockConsistency (review): 2\n", cText.Run(&sz));
	sz.Kill();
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
	TestThreadModelTemplateCalls();
	TestThreadModelTests();
	TestThreadModelOrder();
	TestThreadModelObjectMalloc();
	TestThreadRoleWaits();
	TestThreadRoleMarks();
	TestSharedPool();
	TestLockConsistencyThreads();
	TestLockConsistencySharedMutex();
	TestLockConsistencyCallers();
	TestLockConsistencyUncalled();
	TestLockConsistencyGuards();
	TestLockConsistencyLocksItself();
	TestLockConsistencyNofM();
	TestLockConsistencyEarlyUnlock();
	TestLockConsistencyOrder();
	TestLockConsistencyHeldWait();

	TestStatistics();
}

