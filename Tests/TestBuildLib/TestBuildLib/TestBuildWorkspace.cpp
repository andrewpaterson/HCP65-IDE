#include <string.h>
#include "BaseLib/FileUtil.h"
#include "BaseLib/TextFile.h"
#include "BaseLib/Logger.h"
#include "BaseLib/DiskFile.h"
#include "BaseLib/MemoryDrive.h"
#include "BaseLib/FatFormat.h"
#include "BaseLib/FatImageFile.h"
#include "BuildLib/BuildWorkspace.h"
#include "BuildLib/BuildCard.h"
#include "VisualStudioLib/VcxSolutionRows.h"
#include "TestLib/Assert.h"


#define TEST_WORKSPACE_PROGRAM		"Input" _FS_ "Workspace" _FS_ "Program" _FS_ "Program.sln"
#define TEST_WORKSPACE_KERNEL		"Input" _FS_ "Workspace" _FS_ "Kernel" _FS_ "Kernel.sln"
#define TEST_WORKSPACE_DRIVER		"Input" _FS_ "Workspace" _FS_ "Driver" _FS_ "Driver.sln"
#define TEST_WORKSPACE_TOOLS		"Input" _FS_ "Workspace" _FS_ "Tools" _FS_ "Tools.sln"
#define TEST_WORKSPACE_OS			"Input" _FS_ "Workspace" _FS_ "OS" _FS_ "OS.sln"
#define TEST_WORKSPACE_HOST			"Input" _FS_ "Workspace" _FS_ "Host" _FS_ "Host.sln"
#define TEST_WORKSPACE_COPROC		"Input" _FS_ "Workspace" _FS_ "Coproc" _FS_ "Coproc.sln"
#define TEST_WORKSPACE_MODPLAY_RUN	".." _FS_ ".." _FS_ ".." _FS_ ".." _FS_ "HCP65" _FS_ "ModPlay" _FS_ ".run" _FS_ "ModPlay Debug.hcp65run"
#define TEST_WORKSPACE_FILE			"Output" _FS_ "Test" BUILD_WORKSPACE_EXTENSION


//////////////////////////////////////////////////////////////////////////
//
// A path relative to a directory: up out of the directory's own, then
// down; on another drive, the path itself.
//
//////////////////////////////////////////////////////////////////////////
void TestBuildWorkspaceRelativePath(void)
{
	CChars	sz;

	sz.Init();
	MakeRelativePath("D:" _FS_ "Code" _FS_ "Work", "D:" _FS_ "Code" _FS_ "Kernal" _FS_ "Kernal.sln", &sz);
	AssertString(".." _FS_ "Kernal" _FS_ "Kernal.sln", sz.Text());
	MakeRelativePath("D:" _FS_ "Code", "D:" _FS_ "code" _FS_ "Boot" _FS_ "Boot.sln", &sz);
	AssertString("Boot" _FS_ "Boot.sln", sz.Text());
	MakeRelativePath("C:" _FS_ "Code", "D:" _FS_ "Boot.sln", &sz);
	AssertString("D:" _FS_ "Boot.sln", sz.Text());
	sz.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The startup solution debugged in a build configuration as a run
// configuration says: every solution's program that is on the workspace's
// card (Input/Workspace/Card.hcp65card) is on it, and with bLoad the
// startup solution loads the kernal's ROM first.  The run configuration
// is a private one, its paths from the startup solution's folder; it is
// applied again when the startup solution or the configuration changes.
//
//////////////////////////////////////////////////////////////////////////
static void TestBuildWorkspaceDebug(CBuildWorkspace* pcWorkspace, const char* szConfiguration, bool bLoad)
{
	CRunConfiguration*	pcRun;
	CChars				szError;
	size				i;

	for (i = pcWorkspace->NumRunConfigurations(); i-- > 0;)
	{
		if (strcmp(pcWorkspace->GetRunConfiguration(i)->GetName(), "Debugged") == 0)
		{
			pcWorkspace->RemoveRunConfiguration(i);
		}
	}
	pcRun = pcWorkspace->AddRunConfiguration("Debugged", szConfiguration);
	pcRun->SetCard("..\\Card.hcp65card");
	if (bLoad)
	{
		pcRun->AddLoad("..\\Kernel\\Output\\HCP65C816\\Release\\k.rom", 0);
	}
	szError.Init();
	AssertTrue(pcWorkspace->ApplyRunConfiguration(pcRun, &szError));
	AssertString("", szError.Text());
	szError.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A program's solution and its kernal's: their projects numbered once (the
// shared one once), their configurations by name, and the kernal built
// first because the program loads what it builds.
//
//////////////////////////////////////////////////////////////////////////
void TestBuildWorkspaceSolutions(void)
{
	CBuildWorkspace			cWorkspace;
	CArrayChars				aszNames;
	CArrayInt				aiOrder;
	CVcxSolutionProject*	pcProject;
	size					uiKernel;
	size					uiShared;
	size					i;

	cWorkspace.Init();
	AssertTrue(cWorkspace.Open(TEST_WORKSPACE_PROGRAM));
	AssertSize(1, cWorkspace.NumSolutions());
	AssertSize(0, cWorkspace.GetStartup());
	AssertSize(3, cWorkspace.NumProjects());
	AssertString("", cWorkspace.GetFile());

	uiKernel = cWorkspace.AddSolution(TEST_WORKSPACE_KERNEL);
	AssertSize(1, uiKernel);
	AssertTrue(cWorkspace.GetSolution(uiKernel)->mbRead);
	AssertSize(MAX_SIZE, cWorkspace.AddSolution(TEST_WORKSPACE_KERNEL));
	AssertSize(0, cWorkspace.GetStartup());

	//Program, Shared and Libc65 (the program's), then Kernel: Shared and Libc65, the runtime both build, aren't
	//numbered again.
	AssertSize(4, cWorkspace.NumProjects());
	AssertString("Program", cWorkspace.GetSolutionProject(0)->GetName());
	AssertString("Shared", cWorkspace.GetSolutionProject(1)->GetName());
	AssertString("Libc65", cWorkspace.GetSolutionProject(2)->GetName());
	AssertString("Kernel", cWorkspace.GetSolutionProject(3)->GetName());
	AssertTrue(cWorkspace.GetProjectSolution(3) == &cWorkspace.GetSolution(uiKernel)->mcSolution);
	uiShared = MAX_SIZE;
	for (i = 0; i < cWorkspace.GetSolution(uiKernel)->mcSolution.NumProjects(); i++)
	{
		pcProject = cWorkspace.GetSolution(uiKernel)->mcSolution.GetProject(i);
		if (strcmp(pcProject->GetName(), "Shared") == 0)
		{
			uiShared = cWorkspace.FindProject(uiKernel, i);
		}
	}
	AssertSize(1, uiShared);
	AssertSize(0, cWorkspace.FindProject(0, 0));

	//The names of both's configurations, which are their solutions' (the HCP65's two and Visual Studio's), the
	//startup solution's first.
	aszNames.Init();
	cWorkspace.GetConfigurationNames(&aszNames);
	AssertSize(3, aszNames.NumElements());
	AssertString("Debug|HCP65C816", aszNames.GetText(0));
	AssertString("Release|HCP65C816", aszNames.GetText(1));
	AssertString("Release|Win32", aszNames.GetText(2));
	aszNames.Kill();
	AssertTrue(cWorkspace.FindConfiguration(uiKernel, "Release|HCP65C816")->HasImage());
	AssertTrue(cWorkspace.FindConfiguration(uiKernel, "Debug|HCP65C816") == NULL);

	//The toolbar's: the names' parts, and either solution's configuration by name, the startup solution's first.
	aszNames.Init();
	cWorkspace.GetConfigurationNames(&aszNames, false);
	AssertSize(2, aszNames.NumElements());
	AssertString("Debug", aszNames.GetText(0));
	AssertString("Release", aszNames.GetText(1));
	aszNames.ReInit();
	cWorkspace.GetConfigurationNames(&aszNames, true);
	AssertSize(2, aszNames.NumElements());
	AssertString("HCP65C816", aszNames.GetText(0));
	AssertString("Win32", aszNames.GetText(1));
	aszNames.Kill();
	AssertTrue(cWorkspace.FindAnyConfiguration("Release|HCP65C816") == cWorkspace.FindConfiguration(0, "Release|HCP65C816"));
	AssertTrue(cWorkspace.FindAnyConfiguration(NULL, "HCP65C816") == cWorkspace.FindConfiguration(0, "Debug|HCP65C816"));
	cWorkspace.SetStartup(uiKernel);
	AssertSize(uiKernel, cWorkspace.GetStartup());
	AssertTrue(cWorkspace.FindAnyConfiguration("Release|HCP65C816") == cWorkspace.FindConfiguration(uiKernel, "Release|HCP65C816"));
	AssertTrue(cWorkspace.FindAnyConfiguration(NULL, "HCP65C816") == cWorkspace.FindConfiguration(uiKernel, "Release|HCP65C816"));
	AssertTrue(cWorkspace.FindAnyConfiguration("Debug|HCP65C816") == cWorkspace.FindConfiguration(0, "Debug|HCP65C816"));
	AssertTrue(cWorkspace.FindAnyConfiguration("Debug", NULL) == cWorkspace.FindConfiguration(0, "Debug|HCP65C816"));
	AssertTrue(cWorkspace.FindAnyConfiguration("Profile|HCP65C816") == NULL);
	AssertTrue(cWorkspace.FindAnyConfiguration("Release", "x64") == NULL);
	aszNames.Init();
	cWorkspace.GetConfigurationNames(&aszNames);
	AssertString("Release|HCP65C816", aszNames.GetText(0));
	aszNames.Kill();
	cWorkspace.SetStartup(0);

	//The program loads the kernal's ROM, as its run configuration says: the kernal is built first.  Debug is only
	//the program's.
	TestBuildWorkspaceDebug(&cWorkspace, "Release|HCP65C816", true);
	AssertTrue(cWorkspace.Loads(0, uiKernel, "Release|HCP65C816"));
	AssertFalse(cWorkspace.Loads(uiKernel, 0, "Release|HCP65C816"));
	aiOrder.Init();
	cWorkspace.GetBuildOrder("Release|HCP65C816", &aiOrder);
	AssertSize(2, aiOrder.NumElements());
	AssertInt((int)uiKernel, aiOrder.GetValue(0));
	AssertInt(0, aiOrder.GetValue(1));
	aiOrder.ReInit();
	cWorkspace.GetBuildOrder("Debug|HCP65C816", &aiOrder);
	AssertSize(1, aiOrder.NumElements());
	AssertInt(0, aiOrder.GetValue(0));

	//Debugging the program, the kernal is what it loads, not a process.  Debugging the kernal, the program on its
	//card is one; without a card (Debug) it isn't.
	aiOrder.ReInit();
	cWorkspace.GetCardPrograms("Release|HCP65C816", BP_Executable, &aiOrder);
	AssertSize(0, aiOrder.NumElements());
	cWorkspace.SetStartup(uiKernel);
	TestBuildWorkspaceDebug(&cWorkspace, "Release|HCP65C816", false);
	cWorkspace.GetCardPrograms("Release|HCP65C816", BP_Executable, &aiOrder);
	AssertSize(1, aiOrder.NumElements());
	AssertInt(0, aiOrder.GetValue(0));
	AssertString("\\p.exe", cWorkspace.FindConfiguration(0, "Release|HCP65C816")->GetCardPath());
	aiOrder.ReInit();
	cWorkspace.GetCardPrograms("Debug|HCP65C816", BP_Executable, &aiOrder);
	AssertSize(0, aiOrder.NumElements());
	//Neither builds a driver, a module the kernal loads.
	cWorkspace.GetCardPrograms("Release|HCP65C816", BP_Module, &aiOrder);
	AssertSize(0, aiOrder.NumElements());
	cWorkspace.SetStartup(0);
	aiOrder.Kill();

	//Removing the startup solution makes the next one it.
	AssertTrue(cWorkspace.RemoveSolution(0));
	AssertSize(1, cWorkspace.NumSolutions());
	AssertSize(0, cWorkspace.GetStartup());
	AssertSize(3, cWorkspace.NumProjects());
	AssertString("Kernel", cWorkspace.GetSolutionProject(0)->GetName());
	AssertFalse(cWorkspace.RemoveSolution(1));

	cWorkspace.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A host program's solution and its coprocessor program's: the host's
// project references the coprocessor's (a <ProjectReference>), so the
// coprocessor's solution is built first though it was added after.
//
//////////////////////////////////////////////////////////////////////////
void TestBuildWorkspaceCoprocessor(void)
{
	CBuildWorkspace			cWorkspace;
	CArrayInt				aiOrder;
	CBuildConfiguration*	pcCoproc;
	size					uiCoproc;

	cWorkspace.Init();
	AssertTrue(cWorkspace.Open(TEST_WORKSPACE_HOST));
	uiCoproc = cWorkspace.AddSolution(TEST_WORKSPACE_COPROC);
	AssertSize(1, uiCoproc);

	TestBuildWorkspaceDebug(&cWorkspace, "Release|HCP65C816", true);
	pcCoproc = cWorkspace.FindConfiguration(uiCoproc, "Release|HCP65C816");
	AssertTrue(pcCoproc->HasCoprocessor());
	AssertInt(BP_Coprocessor, pcCoproc->GetProgram());
	AssertString("c.cop", pcCoproc->GetProgramFile());

	AssertTrue(cWorkspace.References(0, uiCoproc));
	AssertFalse(cWorkspace.References(uiCoproc, 0));
	AssertFalse(cWorkspace.References(0, 0));
	AssertFalse(cWorkspace.Loads(0, uiCoproc, "Release|HCP65C816"));
	aiOrder.Init();
	cWorkspace.GetBuildOrder("Release|HCP65C816", &aiOrder);
	AssertSize(2, aiOrder.NumElements());
	AssertInt((int)uiCoproc, aiOrder.GetValue(0));
	AssertInt(0, aiOrder.GetValue(1));
	aiOrder.Kill();

	cWorkspace.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A driver's solution beside the program's and the kernal's: debugging the
// kernal, the driver on its card is a module it loads, not a process, and
// without a card (Debug) it is neither.  It is never the startup solution's
// own module, and it is built after the kernal it loads.
//
//////////////////////////////////////////////////////////////////////////
void TestBuildWorkspaceModules(void)
{
	CBuildWorkspace			cWorkspace;
	CArrayInt				aiOrder;
	CBuildConfiguration*	pcDriver;
	size					uiKernel;
	size					uiDriver;

	cWorkspace.Init();
	AssertTrue(cWorkspace.Open(TEST_WORKSPACE_PROGRAM));
	uiKernel = cWorkspace.AddSolution(TEST_WORKSPACE_KERNEL);
	uiDriver = cWorkspace.AddSolution(TEST_WORKSPACE_DRIVER);
	AssertSize(1, uiKernel);
	AssertSize(2, uiDriver);
	AssertSize(5, cWorkspace.NumProjects());

	TestBuildWorkspaceDebug(&cWorkspace, "Release|HCP65C816", true);
	pcDriver = cWorkspace.FindConfiguration(uiDriver, "Release|HCP65C816");
	AssertTrue(pcDriver->HasModule());
	AssertInt(BP_Module, pcDriver->GetProgram());
	AssertString("d.drv", pcDriver->GetProgramFile());
	AssertInt(0x1000, pcDriver->GetProgramLimit());
	AssertString("_KernalCreateDriver", pcDriver->GetModule()->GetEntry());
	AssertString("\\d.drv", pcDriver->GetCardPath());
	AssertTrue(pcDriver->IsOnCard());
	AssertTrue(cWorkspace.FindConfiguration(uiDriver, "Debug|HCP65C816")->HasModule());
	AssertFalse(cWorkspace.FindConfiguration(uiDriver, "Debug|HCP65C816")->IsOnCard());

	//Debugged, the driver loads the kernal's ROM, as the program does: the kernal is built first.
	cWorkspace.SetStartup(uiDriver);
	TestBuildWorkspaceDebug(&cWorkspace, "Release|HCP65C816", true);
	AssertTrue(cWorkspace.Loads(uiDriver, uiKernel, "Release|HCP65C816"));
	AssertFalse(cWorkspace.Loads(uiKernel, uiDriver, "Release|HCP65C816"));
	aiOrder.Init();
	cWorkspace.GetBuildOrder("Release|HCP65C816", &aiOrder);
	AssertSize(3, aiOrder.NumElements());
	AssertTrue(aiOrder.Find((int)uiKernel) < aiOrder.Find((int)uiDriver));

	//Debugging the kernal: the driver is its module and the program its process.
	cWorkspace.SetStartup(uiKernel);
	TestBuildWorkspaceDebug(&cWorkspace, "Release|HCP65C816", false);
	aiOrder.ReInit();
	cWorkspace.GetCardPrograms("Release|HCP65C816", BP_Module, &aiOrder);
	AssertSize(1, aiOrder.NumElements());
	AssertInt((int)uiDriver, aiOrder.GetValue(0));
	aiOrder.ReInit();
	cWorkspace.GetCardPrograms("Release|HCP65C816", BP_Executable, &aiOrder);
	AssertSize(1, aiOrder.NumElements());
	AssertInt(0, aiOrder.GetValue(0));

	//Debug's driver isn't on a card, so the kernal has nothing to load.
	aiOrder.ReInit();
	cWorkspace.GetCardPrograms("Debug|HCP65C816", BP_Module, &aiOrder);
	AssertSize(0, aiOrder.NumElements());

	//Debugging the program, the driver is still a module (the program doesn't load it).
	cWorkspace.SetStartup(0);
	TestBuildWorkspaceDebug(&cWorkspace, "Release|HCP65C816", true);
	aiOrder.ReInit();
	cWorkspace.GetCardPrograms("Release|HCP65C816", BP_Module, &aiOrder);
	AssertSize(1, aiOrder.NumElements());
	AssertInt((int)uiDriver, aiOrder.GetValue(0));

	//The startup solution's own driver isn't one of the others.
	cWorkspace.SetStartup(uiDriver);
	TestBuildWorkspaceDebug(&cWorkspace, "Release|HCP65C816", true);
	aiOrder.ReInit();
	cWorkspace.GetCardPrograms("Release|HCP65C816", BP_Module, &aiOrder);
	AssertSize(0, aiOrder.NumElements());
	aiOrder.ReInit();
	cWorkspace.GetCardPrograms("Release|HCP65C816", BP_Executable, &aiOrder);
	AssertSize(1, aiOrder.NumElements());
	AssertInt(0, aiOrder.GetValue(0));
	aiOrder.Kill();

	cWorkspace.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// An image put on a card (the HCP65's kernal, OS.SYS, which the boot
// loader in the ROM loads where it is linked) beside a program and the
// ROM: debugging the program or the ROM, the image's line table is read.
// Without a card (Debug) it isn't one, nor is the startup solution's own.
//
//////////////////////////////////////////////////////////////////////////
void TestBuildWorkspaceImages(void)
{
	CBuildWorkspace			cWorkspace;
	CArrayInt				aiImages;
	CBuildConfiguration*	pcOS;
	CBuildConfiguration*	pcProgram;
	CFileUtil				cFileUtil;
	CChars					szFull;
	size					uiKernel;
	size					uiOS;

	cWorkspace.Init();
	AssertTrue(cWorkspace.Open(TEST_WORKSPACE_PROGRAM));
	uiKernel = cWorkspace.AddSolution(TEST_WORKSPACE_KERNEL);
	uiOS = cWorkspace.AddSolution(TEST_WORKSPACE_OS);
	AssertSize(2, uiOS);

	TestBuildWorkspaceDebug(&cWorkspace, "Release|HCP65C816", true);
	pcOS = cWorkspace.FindConfiguration(uiOS, "Release|HCP65C816");
	AssertTrue(pcOS->HasImage());
	AssertInt(BP_Image, pcOS->GetProgram());
	AssertString("\\OS\\OS.SYS", pcOS->GetCardPath());
	AssertTrue(pcOS->IsOnCard());
	AssertFalse(cWorkspace.FindConfiguration(uiOS, "Debug|HCP65C816")->IsOnCard());
	pcProgram = cWorkspace.FindConfiguration(0, "Release|HCP65C816");
	AssertSize(1, pcProgram->NumCardFiles());
	AssertString("\\OS\\OS.SYS", pcProgram->GetCardFilePath(0));

	//With late and seldom code, the image's files beside it go on the card beside it too (the kernal loads them from
	//there), from beside the image its solution builds.
	pcOS->GetImage()->SetLate("os2.sys", 0x70000, 0x7F000);
	pcOS->GetImage()->SetSeldom("os3.sys");
	TestBuildWorkspaceDebug(&cWorkspace, "Release|HCP65C816", true);
	pcProgram = cWorkspace.FindConfiguration(0, "Release|HCP65C816");
	AssertSize(3, pcProgram->NumCardFiles());
	AssertString("\\OS\\OS.SYS", pcProgram->GetCardFilePath(0));
	AssertString("\\OS\\os2.sys", pcProgram->GetCardFilePath(1));
	AssertString("\\OS\\os3.sys", pcProgram->GetCardFilePath(2));
	szFull.Init("Input" _FS_ "Workspace" _FS_ "OS" _FS_ "Output" _FS_ "HCP65C816" _FS_ "Release" _FS_ "os3.sys");
	cFileUtil.FullPath(&szFull);
	AssertString(szFull.Text(), pcProgram->GetCardFileSource(2));
	szFull.Kill();

	//Debugging the program: OS.SYS is an image, not a module; the ROM isn't on a card.
	aiImages.Init();
	cWorkspace.GetCardPrograms("Release|HCP65C816", BP_Image, &aiImages);
	AssertSize(1, aiImages.NumElements());
	AssertInt((int)uiOS, aiImages.GetValue(0));
	aiImages.ReInit();
	cWorkspace.GetCardPrograms("Release|HCP65C816", BP_Module, &aiImages);
	AssertSize(0, aiImages.NumElements());
	aiImages.ReInit();
	cWorkspace.GetCardPrograms("Debug|HCP65C816", BP_Image, &aiImages);
	AssertSize(0, aiImages.NumElements());

	//Debugging the ROM it is too; debugging OS.SYS itself, it isn't one of the others.
	cWorkspace.SetStartup(uiKernel);
	TestBuildWorkspaceDebug(&cWorkspace, "Release|HCP65C816", false);
	aiImages.ReInit();
	cWorkspace.GetCardPrograms("Release|HCP65C816", BP_Image, &aiImages);
	AssertSize(1, aiImages.NumElements());
	AssertInt((int)uiOS, aiImages.GetValue(0));
	cWorkspace.SetStartup(uiOS);
	TestBuildWorkspaceDebug(&cWorkspace, "Release|HCP65C816", true);
	aiImages.ReInit();
	cWorkspace.GetCardPrograms("Release|HCP65C816", BP_Image, &aiImages);
	AssertSize(0, aiImages.NumElements());
	aiImages.Kill();

	//Debugging OS.SYS itself, it is put on the card as the startup program is, the program as a file, and its late and
	//seldom files as files.
	AssertTrue(pcOS->IsOnCard());
	AssertSize(3, pcOS->NumCardFiles());
	AssertString("\\p.exe", pcOS->GetCardFilePath(0));
	AssertString("\\OS\\os2.sys", pcOS->GetCardFilePath(1));
	AssertString("\\OS\\os3.sys", pcOS->GetCardFilePath(2));

	cWorkspace.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A workspace file lists the solutions relative to it and which is the
// startup one, and reads back the same; one that names a solution not
// there isn't read.
//
//////////////////////////////////////////////////////////////////////////
void TestBuildWorkspaceFile(void)
{
	CBuildWorkspace	cWorkspace;
	CBuildWorkspace	cRead;
	CFileUtil		cFileUtil;
	CTextFile		cFile;
	CChars			szFull;
	SLogConfig		sLogConfig;

	cFileUtil.MakeDir("Output");
	cWorkspace.Init();
	AssertTrue(cWorkspace.Open(TEST_WORKSPACE_PROGRAM));
	AssertSize(1, cWorkspace.AddSolution(TEST_WORKSPACE_KERNEL));
	cWorkspace.SetStartup(1);
	AssertString("", cWorkspace.GetConfiguration());
	cWorkspace.SetConfiguration("Debug|HCP65C816");
	AssertTrue(cWorkspace.Write(TEST_WORKSPACE_FILE));
	szFull.Init(TEST_WORKSPACE_FILE);
	cFileUtil.FullPath(&szFull);
	AssertString(szFull.Text(), cWorkspace.GetFile());
	szFull.Kill();

	cFile.Init();
	AssertTrue(cFile.Read(TEST_WORKSPACE_FILE));
	AssertTrue(strstr(cFile.Text(), "<Workspace Configuration=\"Debug|HCP65C816\">") != NULL);
	AssertTrue(strstr(cFile.Text(), "File=\".." _FS_ "Input" _FS_ "Workspace" _FS_ "Program" _FS_ "Program.sln\"") != NULL);
	AssertTrue(strstr(cFile.Text(), "File=\".." _FS_ "Input" _FS_ "Workspace" _FS_ "Kernel" _FS_ "Kernel.sln\" Startup=\"true\"") != NULL);
	cFile.Kill();

	cRead.Init();
	AssertTrue(cRead.Open(TEST_WORKSPACE_FILE));
	AssertSize(2, cRead.NumSolutions());
	AssertSize(1, cRead.GetStartup());
	AssertString("Debug|HCP65C816", cRead.GetConfiguration());
	AssertTrue(cRead.GetStartupSolution()->mszFile.EndsWith("Kernel.sln"));
	AssertSize(4, cRead.NumProjects());

	cFile.Init("<Workspace>\n\t<Solution File=\"Missing.sln\"/>\n</Workspace>\n");
	AssertTrue(cFile.Write("Output" _FS_ "Bad" BUILD_WORKSPACE_EXTENSION));
	cFile.Kill();
	//The missing solution is logged as an error, which a Debug build would break on.
	sLogConfig = gcLogger.SetSilent();
	AssertFalse(cRead.Open("Output" _FS_ "Bad" BUILD_WORKSPACE_EXTENSION));
	AssertString("", cRead.GetConfiguration());
	AssertFalse(cRead.Open("Output" _FS_ "Missing" BUILD_WORKSPACE_EXTENSION));
	gcLogger.SetConfig(&sLogConfig);

	cRead.Kill();
	cWorkspace.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// One default for each build configuration name, only while there are
// none; found by name and build configuration; written, read back and
// replaced; and a workspace file without any (from before they existed)
// still reads, its configuration still chosen.
//
//////////////////////////////////////////////////////////////////////////
void TestBuildWorkspaceRunConfigurations(void)
{
	CBuildWorkspace			cWorkspace;
	CBuildWorkspace			cRead;
	CArrayRunConfigurations	asReplace;
	CArrayChars				aszNames;
	CRunConfiguration*		pcRun;
	CTextFile				cFile;
	CFileUtil				cFileUtil;
	SLogConfig				sLogConfig;
	size					i;

	cFileUtil.MakeDir("Output");
	cWorkspace.Init();
	AssertTrue(cWorkspace.Open(TEST_WORKSPACE_PROGRAM));
	AssertSize(0, cWorkspace.NumRunConfigurations());
	cWorkspace.AddDefaultRunConfigurations();
	aszNames.Init();
	cWorkspace.GetConfigurationNames(&aszNames);
	AssertTrue(aszNames.NumElements() > 0);
	AssertSize(aszNames.NumElements(), cWorkspace.NumRunConfigurations());
	for (i = 0; i < aszNames.NumElements(); i++)
	{
		pcRun = cWorkspace.GetRunConfiguration(i);
		AssertString(aszNames.GetText(i), pcRun->GetName());
		AssertString(aszNames.GetText(i), pcRun->GetConfiguration());
		AssertFalse(pcRun->HasTool());
		AssertTrue(pcRun->IsDefault());
	}

	pcRun = cWorkspace.AddRunConfiguration("On Emulator", aszNames.GetText(0));
	AssertNotNull(pcRun);
	AssertFalse(pcRun->IsDefault());
	pcRun->SetName(aszNames.GetText(0));
	AssertTrue(pcRun->IsDefault());
	pcRun->SetTool("", "Tools", "");
	AssertFalse(pcRun->IsDefault());
	pcRun->SetTool("", "", "--fill");
	AssertFalse(pcRun->IsDefault());
	pcRun->SetName("On Emulator");
	pcRun->SetTool("Tools" _FS_ "Emulator", "Tools", "--fill --other");
	AssertTrue(pcRun->HasTool());
	AssertNull(cWorkspace.AddRunConfiguration("On Emulator", aszNames.GetText(0)));
	AssertTrue(pcRun == cWorkspace.FindRunConfiguration("On Emulator"));
	AssertNull(cWorkspace.FindRunConfiguration("Nope"));
	AssertString(aszNames.GetText(0), cWorkspace.FindRunConfigurationBuilding(aszNames.GetText(0))->GetName());
	AssertNull(cWorkspace.FindRunConfigurationBuilding("No|Such"));

	cWorkspace.AddDefaultRunConfigurations();
	AssertSize(aszNames.NumElements() + 1, cWorkspace.NumRunConfigurations());

	cWorkspace.SetRunConfigurationName("On Emulator");
	cWorkspace.SetConfiguration(aszNames.GetText(0));
	AssertTrue(cWorkspace.Write(TEST_WORKSPACE_FILE));
	cRead.Init();
	AssertTrue(cRead.Open(TEST_WORKSPACE_FILE));
	AssertString("On Emulator", cRead.GetRunConfigurationName());
	AssertSize(aszNames.NumElements() + 1, cRead.NumRunConfigurations());
	pcRun = cRead.FindRunConfiguration("On Emulator");
	AssertNotNull(pcRun);
	AssertString(aszNames.GetText(0), pcRun->GetConfiguration());
	AssertString("Tools" _FS_ "Emulator", pcRun->GetTool());
	AssertString("Tools", pcRun->GetDirectory());
	AssertString("--fill --other", pcRun->GetArguments());

	AssertNotNull(cWorkspace.AddRunConfiguration("Last", aszNames.GetText(0)));
	cWorkspace.RemoveRunConfiguration(cWorkspace.NumRunConfigurations() - 2);
	AssertSize(aszNames.NumElements() + 1, cWorkspace.NumRunConfigurations());
	AssertNull(cWorkspace.FindRunConfiguration("On Emulator"));
	AssertString("Last", cWorkspace.GetRunConfiguration(cWorkspace.NumRunConfigurations() - 1)->GetName());

	asReplace.Init();
	asReplace.Add()->Init(pcRun);
	asReplace.Get(0)->SetName("Only");
	cRead.SetRunConfigurations(&asReplace);
	asReplace.Get(0)->Kill();
	asReplace.Kill();
	AssertSize(1, cRead.NumRunConfigurations());
	AssertString("Only", cRead.GetRunConfiguration(0)->GetName());
	AssertString("--fill --other", cRead.GetRunConfiguration(0)->GetArguments());

	cFile.Init("<Workspace Configuration=\"Debug|HCP65C816\">\n\t<Solution File=\".." _FS_ "Input" _FS_ "Workspace" _FS_ "Program" _FS_ "Program.sln\"/>\n</Workspace>\n");
	AssertTrue(cFile.Write("Output" _FS_ "Old" BUILD_WORKSPACE_EXTENSION));
	cFile.Kill();
	AssertTrue(cRead.Open("Output" _FS_ "Old" BUILD_WORKSPACE_EXTENSION));
	AssertString("Debug|HCP65C816", cRead.GetConfiguration());
	AssertString("", cRead.GetRunConfigurationName());
	AssertSize(0, cRead.NumRunConfigurations());

	cFile.Init("<Workspace>\n\t<Solution File=\".." _FS_ "Input" _FS_ "Workspace" _FS_ "Program" _FS_ "Program.sln\"/>\n\t<RunConfiguration Configuration=\"Debug|HCP65C816\"/>\n</Workspace>\n");
	AssertTrue(cFile.Write("Output" _FS_ "Bad" BUILD_WORKSPACE_EXTENSION));
	cFile.Kill();
	sLogConfig = gcLogger.SetSilent();
	AssertFalse(cRead.Open("Output" _FS_ "Bad" BUILD_WORKSPACE_EXTENSION));
	gcLogger.SetConfig(&sLogConfig);

	aszNames.Kill();
	cRead.Kill();
	cWorkspace.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A workspace written while its solution had build configurations it has
// no more (TestBaseLib's HCP65C64 defaults, before its platforms were its
// own): the run configurations that were only those configurations'
// defaults go when it is opened, the user's own that builds one stays,
// and the defaults are only added again when none is left.
//
//////////////////////////////////////////////////////////////////////////
void TestBuildWorkspaceStaleRunConfigurations(void)
{
	CBuildWorkspace	cRead;
	CArrayChars		aszNames;
	CFileUtil		cFileUtil;
	CTextFile		cFile;

	cFileUtil.MakeDir("Output");
	cFile.Init("<Workspace RunConfiguration=\"Release|Nowhere\">\n\t<Solution File=\".." _FS_ "Input" _FS_ "Workspace" _FS_ "Program" _FS_ "Program.sln\"/>\n"
			   "\t<RunConfiguration Name=\"Debug|Nowhere\" Configuration=\"Debug|Nowhere\"/>\n"
			   "\t<RunConfiguration Name=\"Release|Nowhere\" Configuration=\"Release|Nowhere\"/>\n"
			   "\t<RunConfiguration Name=\"Mine\" Configuration=\"Release|Nowhere\" Arguments=\"--keep\"/>\n</Workspace>\n");
	AssertTrue(cFile.Write("Output" _FS_ "Stale" BUILD_WORKSPACE_EXTENSION));
	cFile.Kill();
	cRead.Init();
	AssertTrue(cRead.Open("Output" _FS_ "Stale" BUILD_WORKSPACE_EXTENSION));
	AssertSize(3, cRead.NumRunConfigurations());
	cRead.AddDefaultRunConfigurations();
	AssertSize(1, cRead.NumRunConfigurations());
	AssertString("Mine", cRead.GetRunConfiguration(0)->GetName());
	AssertString("--keep", cRead.GetRunConfiguration(0)->GetArguments());
	cRead.Kill();

	cFile.Init("<Workspace RunConfiguration=\"Release|Nowhere\">\n\t<Solution File=\".." _FS_ "Input" _FS_ "Workspace" _FS_ "Program" _FS_ "Program.sln\"/>\n"
			   "\t<RunConfiguration Name=\"Release|Nowhere\" Configuration=\"Release|Nowhere\"/>\n</Workspace>\n");
	AssertTrue(cFile.Write("Output" _FS_ "Stale" BUILD_WORKSPACE_EXTENSION));
	cFile.Kill();
	cRead.Init();
	AssertTrue(cRead.Open("Output" _FS_ "Stale" BUILD_WORKSPACE_EXTENSION));
	cRead.AddDefaultRunConfigurations();
	aszNames.Init();
	cRead.GetConfigurationNames(&aszNames);
	AssertTrue(aszNames.NumElements() > 0);
	AssertSize(aszNames.NumElements(), cRead.NumRunConfigurations());
	AssertNull(cRead.FindRunConfiguration("Release|Nowhere"));
	AssertString(aszNames.GetText(0), cRead.GetRunConfiguration(0)->GetName());
	aszNames.Kill();
	cRead.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A solution's startup project is the application chosen, else its first:
// Tools has two (First and Second) and a library, Program one.  It is
// kept in the workspace file by name, only for a solution it was chosen
// for; one that has gone is the first again.
//
//////////////////////////////////////////////////////////////////////////
//
// The project szProject in Input/Workspace/Linked, whose HCP65Link can't
// be read, gives szError.
//
//////////////////////////////////////////////////////////////////////////
void TestBuildWorkspaceBadLink(const char* szProject, const char* szError)
{
	CVcxSolution			cSolution;
	CBuildConfiguration		cBad;
	CChars					szPath;
	CChars					szGiven;

	szPath.Init("Input" _FS_ "Workspace" _FS_ "Linked" _FS_);
	szPath.Append(szProject);
	cSolution.Init();
	AssertTrue(cSolution.ReadProject(szPath.Text()));
	szGiven.Init();
	cBad.Init("Release|HCP65C816", BT_W65C816, "Release|Win32");
	AssertFalse(cBad.ReadProject(cBad.FindProjectConfiguration(cSolution.GetProject(0)->GetProject(), "Release|Win32"), &szGiven));
	AssertString(szError, szGiven.Text());
	cBad.Kill();
	szGiven.Kill();
	cSolution.Kill();
	szPath.Kill();
}


//////////////////////////////////////////////////////////////////////////
void TestBuildWorkspaceStartupProject(void)
{
	CBuildWorkspace				cWorkspace;
	CBuildWorkspace				cRead;
	CBuildWorkspaceSolution*	pcTools;
	CBuildWorkspaceSolution*	pcProgram;
	CFileUtil					cFileUtil;
	CTextFile					cFile;

	cFileUtil.MakeDir("Output");
	cWorkspace.Init();
	AssertTrue(cWorkspace.Open(TEST_WORKSPACE_TOOLS));
	AssertSize(1, cWorkspace.AddSolution(TEST_WORKSPACE_PROGRAM));
	pcTools = cWorkspace.GetSolution(0);
	pcProgram = cWorkspace.GetSolution(1);

	//First, Second, Shared and Libc65: the library isn't an application, nor the runtime.
	AssertSize(4, pcTools->mcSolution.NumProjects());
	AssertTrue(pcTools->IsApplication(0));
	AssertTrue(pcTools->IsApplication(1));
	AssertFalse(pcTools->IsApplication(2));
	AssertFalse(pcTools->IsApplication(3));
	AssertSize(2, pcTools->NumApplications());
	AssertSize(1, pcProgram->NumApplications());

	//Not chosen: the first application.
	AssertSize(0, cWorkspace.GetStartupProject(0));
	AssertString("First", cWorkspace.GetStartupProjectName(0));
	AssertString("Program", cWorkspace.GetStartupProjectName(1));
	AssertString("", cWorkspace.GetStartupProjectName(2));
	AssertSize(MAX_SIZE, cWorkspace.GetStartupProject(2));

	//A library can't be chosen, nor a project that isn't there.
	AssertFalse(cWorkspace.SetStartupProject(0, 2));
	AssertFalse(cWorkspace.SetStartupProject(0, 3));
	AssertFalse(cWorkspace.SetStartupProject(2, 0));
	AssertString("First", cWorkspace.GetStartupProjectName(0));
	AssertTrue(cWorkspace.SetStartupProject(0, 1));
	AssertSize(1, cWorkspace.GetStartupProject(0));
	AssertString("Second", cWorkspace.GetStartupProjectName(0));

	//Written for Tools, which it was chosen for, and not for Program.
	AssertTrue(cWorkspace.Write(TEST_WORKSPACE_FILE));
	cFile.Init();
	AssertTrue(cFile.Read(TEST_WORKSPACE_FILE));
	AssertTrue(strstr(cFile.Text(), "Tools.sln\" Startup=\"true\" StartupProject=\"Second\"/>") != NULL);
	AssertTrue(strstr(cFile.Text(), "Program.sln\"/>") != NULL);
	cFile.Kill();

	cRead.Init();
	AssertTrue(cRead.Open(TEST_WORKSPACE_FILE));
	AssertString("Second", cRead.GetStartupProjectName(0));
	AssertString("Program", cRead.GetStartupProjectName(1));
	AssertTrue(cRead.GetSolution(1)->mszStartupProject.Empty());

	//A startup project that has gone (or is a library now): the first application, the name kept.
	cRead.GetSolution(0)->mszStartupProject.Set("Gone");
	AssertString("First", cRead.GetStartupProjectName(0));
	cRead.GetSolution(0)->mszStartupProject.Set("Shared");
	AssertString("First", cRead.GetStartupProjectName(0));
	cRead.GetSolution(0)->mszStartupProject.Set("second");
	AssertString("Second", cRead.GetStartupProjectName(0));

	cRead.Kill();
	cWorkspace.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A program with no configurations file: what it is linked into and the
// whole program's compile options are its project's, read from the HCP65
// groups of the configuration each build configuration builds it in.  A
// group for the platform alone is every configuration's of it; a setting
// no group has is as it was.
//
//////////////////////////////////////////////////////////////////////////
void TestBuildWorkspaceProjectLinked(void)
{
	CBuildWorkspace			cWorkspace;
	CBuildConfiguration*	pcConfiguration;
	CBuildConfiguration		cBad;
	CVcxSolution			cSolution;
	CChars					szError;

	cWorkspace.Init();
	AssertTrue(cWorkspace.Open("Input" _FS_ "Workspace" _FS_ "Linked" _FS_ "Linked.sln"));

	pcConfiguration = cWorkspace.FindConfiguration(0, "Release|HCP65C816");
	AssertNotNull(pcConfiguration);
	AssertTrue(pcConfiguration->HasExecutable());
	AssertString("l.exe", pcConfiguration->GetProgramFile());
	AssertString("UserStart", pcConfiguration->GetExecutable()->GetEntry());
	AssertInt(0x8000, pcConfiguration->GetProgramLimit());
	AssertSize(2, pcConfiguration->GetExecutable()->NumSymbols());
	AssertString("UserHeapSize", pcConfiguration->GetExecutable()->GetSymbolName(0));
	AssertLong(0x100, pcConfiguration->GetExecutable()->GetSymbolValue(0));
	AssertString("UserStack", pcConfiguration->GetExecutable()->GetSymbolName(1));
	AssertLong(64, pcConfiguration->GetExecutable()->GetSymbolValue(1));
	AssertTrue(pcConfiguration->IsNoFloats());
	AssertFalse(pcConfiguration->IsMathTables());
	AssertTrue(pcConfiguration->IsPreferSize());
	AssertFalse(pcConfiguration->IsExceptions());

	pcConfiguration = cWorkspace.FindConfiguration(0, "Release|HCP65C64");
	AssertNotNull(pcConfiguration);
	AssertTrue(pcConfiguration->HasImage());
	AssertString("l.rom", pcConfiguration->GetProgramFile());
	AssertInt(0x110, pcConfiguration->GetImage()->GetSize());
	AssertInt(0xEA, pcConfiguration->GetImage()->GetFill());
	AssertInt(0xFF00, pcConfiguration->GetImage()->GetLoad());
	AssertInt(0x40000, pcConfiguration->GetImage()->GetText());
	AssertSize(2, pcConfiguration->GetImage()->NumRegions());
	AssertInt(0x10000, pcConfiguration->GetImage()->GetRegion(1)->uiStart);
	AssertInt(0x10010, pcConfiguration->GetImage()->GetRegion(1)->uiEnd);
	AssertInt(0x100, pcConfiguration->GetImage()->GetRegion(1)->uiOffset);
	AssertTrue(pcConfiguration->GetImage()->HasLate());
	AssertString("l2.rom", pcConfiguration->GetImage()->GetLateFile());
	AssertInt(0x70000, pcConfiguration->GetImage()->GetLateStart());
	AssertInt(0x7F000, pcConfiguration->GetImage()->GetLateEnd());
	AssertSize(2, pcConfiguration->GetImage()->NumLateEntries());
	AssertString("Other", pcConfiguration->GetImage()->GetLateEntry(1));
	AssertString("l.hex", pcConfiguration->GetImage()->GetHexFile());
	AssertTrue(pcConfiguration->GetImage()->HasSeldom());
	AssertString("l3.rom", pcConfiguration->GetImage()->GetSeldomFile());
	AssertSize(2, pcConfiguration->GetImage()->NumSeldomEntries());
	AssertString("Rarer", pcConfiguration->GetImage()->GetSeldomEntry(1));
	AssertSize(1, pcConfiguration->GetImage()->NumSeldomForbidden());
	AssertString("Irq", pcConfiguration->GetImage()->GetSeldomForbidden(0));
	AssertFalse(pcConfiguration->IsNoFloats());
	AssertTrue(pcConfiguration->IsMathTables());
	AssertFalse(pcConfiguration->IsPreferSize());
	cWorkspace.Kill();

	//An HCP65Link that can't be read says which setting, and a host's configuration reads none.
	cSolution.Init();
	AssertTrue(cSolution.ReadProject("Input" _FS_ "Workspace" _FS_ "Linked" _FS_ "Bad.vcxproj"));
	szError.Init();
	cBad.Init("Release|HCP65C816", BT_W65C816, "Release|Win32");
	AssertFalse(cBad.ReadProject(cBad.FindProjectConfiguration(cSolution.GetProject(0)->GetProject(), "Release|Win32"), &szError));
	AssertString("HCP65Link's Regions are Start-End@Offset, separated by semicolons.", szError.Text());
	cBad.Kill();
	cBad.Init("Release|GCC-x64", BT_GCC, "Release|Win32");
	AssertTrue(cBad.ReadProject(cBad.FindProjectConfiguration(cSolution.GetProject(0)->GetProject(), "Release|Win32"), &szError));
	AssertFalse(cBad.IsLinked());
	cBad.Kill();
	szError.Kill();
	cSolution.Kill();

	//Entries that are all separators name none.
	TestBuildWorkspaceBadLink("BadLate.vcxproj", "HCP65Link's LateEntries names no entry.");
	TestBuildWorkspaceBadLink("BadSeldom.vcxproj", "HCP65Link's SeldomFile and SeldomEntries go together, and SeldomForbidden needs them.");
}


//////////////////////////////////////////////////////////////////////////
//
// A shared run configuration is a file of its own in the .run folder of a
// solution, read with the solution; a private one of its name is renamed.
// It says how its build configuration is debugged: the card, a card file
// listing the programs on it (a file of its own, as the user ruled), and
// what is loaded first.  Applied, each solution whose program the card
// lists is on the card at its path, and the startup solution's reads the
// line table of the card's kernal, which no solution here builds.
//
//////////////////////////////////////////////////////////////////////////
void TestBuildWorkspaceSharedRunConfigurations(void)
{
	CBuildWorkspace			cWorkspace;
	CBuildWorkspace			cRead;
	CBuildConfiguration*	pcProgram;
	CBuildConfiguration*	pcDriver;
	CRunConfiguration*		pcRun;
	CBuildCard				cCard;
	CTextFile				cFile;
	CFileUtil				cFileUtil;
	CChars					szFull;
	CChars					szError;
	size					uiDriver;

	cFileUtil.RemoveDir("Output" _FS_ "Shared");
	AssertTrue(cFileUtil.CopyDir("Input" _FS_ "Workspace", "Output" _FS_ "Shared"));
	AssertTrue(cFileUtil.TouchDir("Output" _FS_ "Shared" _FS_ "Cards"));
	cCard.Init();
	cCard.SetImage("..\\Card.img");
	cCard.AddProgram("..\\OS\\Output\\$(Platform)\\$(Configuration)\\os.sys", "\\OS\\OS.SYS", "Kernel");
	cCard.AddProgram("..\\Driver\\Output\\$(Platform)\\$(Configuration)\\d.drv", "\\OS\\D.DRV", NULL);
	cCard.AddProgram("..\\Program\\Output\\$(Platform)\\$(Configuration)\\p.exe", "\\run.exe", NULL);
	AssertTrue(cCard.Write("Output" _FS_ "Shared" _FS_ "Cards" _FS_ "Test.hcp65card"));
	cCard.Kill();
	cCard.Init();
	AssertTrue(cCard.Read("Output" _FS_ "Shared" _FS_ "Cards" _FS_ "Test.hcp65card"));
	AssertSize(3, cCard.NumPrograms());
	AssertString("Kernel", cCard.GetProgramLines(0));
	AssertString("", cCard.GetProgramLines(2));
	szFull.Init("Output" _FS_ "Shared" _FS_ "Program" _FS_ "Output" _FS_ "HCP65C816" _FS_ "Debug" _FS_ "p.exe");
	cFileUtil.FullPath(&szFull);
	AssertSize(2, cCard.FindProgram(szFull.Text(), "Debug|HCP65C816"));
	AssertSize(ARRAY_ELEMENT_NOT_FOUND, cCard.FindProgram(szFull.Text(), "Release|HCP65C816"));
	cCard.Kill();
	AssertFalse(cCard.Read("Output" _FS_ "Shared" _FS_ "Cards" _FS_ "None.hcp65card"));
	cCard.Kill();

	cWorkspace.Init();
	AssertTrue(cWorkspace.Open("Output" _FS_ "Shared" _FS_ "Program" _FS_ "Program.sln"));
	uiDriver = cWorkspace.AddSolution("Output" _FS_ "Shared" _FS_ "Driver" _FS_ "Driver.sln");
	AssertSize(1, uiDriver);
	AssertSize(0, cWorkspace.NumRunConfigurations());
	pcRun = cWorkspace.AddRunConfiguration("On Card", "Release|HCP65C816");
	AssertFalse(pcRun->HasDebugging());
	AssertFalse(pcRun->IsShared());
	pcRun->SetShared(cWorkspace.GetSolution(0)->mcSolution.GetDirectory());
	pcRun->SetCard("..\\Cards\\Test.hcp65card");
	pcRun->AddLoad("..\\Kernel\\Output\\HCP65C816\\Release\\k.rom", 0x8000);
	AssertTrue(pcRun->HasDebugging());
	AssertFalse(pcRun->IsDefault());
	cWorkspace.AddRunConfiguration("Mine", "Debug|HCP65C816")->SetTool("Emulator", "", "");
	pcRun = cWorkspace.FindRunConfiguration("On Card");
	AssertTrue(cWorkspace.Write("Output" _FS_ "Shared" _FS_ "Test" BUILD_WORKSPACE_EXTENSION));

	//The shared one is its own file, written as the run configuration is; the workspace file has the private one.
	cFile.Init();
	AssertTrue(cFile.Read("Output" _FS_ "Shared" _FS_ "Program" _FS_ ".run" _FS_ "On Card.hcp65run"));
	AssertTrue(strstr(cFile.Text(), "<RunConfiguration Name=\"On Card\" Configuration=\"Release|HCP65C816\" Card=\"..\\Cards\\Test.hcp65card\">") != NULL);
	AssertTrue(strstr(cFile.Text(), "<Load File=\"..\\Kernel\\Output\\HCP65C816\\Release\\k.rom\" Address=\"0x8000\"/>") != NULL);
	cFile.Kill();
	cFile.Init();
	AssertTrue(cFile.Read("Output" _FS_ "Shared" _FS_ "Test" BUILD_WORKSPACE_EXTENSION));
	AssertTrue(strstr(cFile.Text(), "Mine") != NULL);
	AssertTrue(strstr(cFile.Text(), "On Card") == NULL);
	cFile.Kill();

	//Applied: the program and the driver are on the card where it says; nothing said where before.
	pcProgram = cWorkspace.FindConfiguration(0, "Release|HCP65C816");
	pcDriver = cWorkspace.FindConfiguration(uiDriver, "Release|HCP65C816");
	AssertString("", pcProgram->GetCardPath());
	szError.Init();
	AssertTrue(cWorkspace.ApplyRunConfiguration(pcRun, &szError));
	AssertString("\\run.exe", pcProgram->GetCardPath());
	szFull.Set("Output" _FS_ "Shared" _FS_ "Card.img");
	cFileUtil.FullPath(&szFull);
	AssertString(szFull.Text(), pcProgram->GetCard());
	AssertTrue(pcProgram->IsOnCard());
	AssertString("User", pcProgram->GetBreakpointSpace());
	AssertSize(1, pcProgram->NumLoads());
	szFull.Set("Output" _FS_ "Shared" _FS_ "Kernel" _FS_ "Output" _FS_ "HCP65C816" _FS_ "Release" _FS_ "k.rom");
	cFileUtil.FullPath(&szFull);
	AssertString(szFull.Text(), pcProgram->GetLoadFile(0));
	AssertInt(0x8000, pcProgram->GetLoadAddress(0));
	AssertSize(1, pcProgram->NumLines());
	szFull.Set("Output" _FS_ "Shared" _FS_ "OS" _FS_ "Output" _FS_ "HCP65C816" _FS_ "Release" _FS_ "os.sys");
	cFileUtil.FullPath(&szFull);
	AssertString(szFull.Text(), pcProgram->GetLinesFile(0));
	AssertString("Kernel", pcProgram->GetLinesSpace(0));
	AssertString("\\OS\\OS.SYS", pcProgram->GetLinesCardPath(0));
	AssertString("\\OS\\D.DRV", pcDriver->GetCardPath());
	AssertTrue(pcDriver->IsOnCard());
	AssertSize(0, pcDriver->NumLoads());
	AssertString("Kernel", pcDriver->GetBreakpointSpace());
	//Debug's weren't touched, and a run configuration that says nothing of debugging changes nothing.
	AssertFalse(cWorkspace.FindConfiguration(0, "Debug|HCP65C816")->IsOnCard());
	AssertTrue(cWorkspace.ApplyRunConfiguration(cWorkspace.FindRunConfiguration("Mine"), &szError));
	AssertFalse(cWorkspace.FindConfiguration(0, "Debug|HCP65C816")->IsOnCard());

	//With the kernal's solution here its line table is the workspace's to read, as an image on the card.
	cWorkspace.AddSolution("Output" _FS_ "Shared" _FS_ "OS" _FS_ "OS.sln");
	AssertTrue(cWorkspace.ApplyRunConfiguration(pcRun, &szError));
	AssertSize(0, pcProgram->NumLines());
	AssertString("\\OS\\OS.SYS", cWorkspace.FindConfiguration(2, "Release|HCP65C816")->GetCardPath());

	//A card file that isn't there.
	pcRun->SetCard("..\\Cards\\None.hcp65card");
	AssertFalse(cWorkspace.ApplyRunConfiguration(pcRun, &szError));
	AssertTrue(szError.Contains("None.hcp65card] of the run configuration On Card can't be read."));
	szError.Kill();
	cWorkspace.Kill();

	//Read with its solution.  A private one of a shared one's name is renamed.
	cFile.Init("<RunConfiguration Name=\"Mine\" Configuration=\"Release|HCP65C816\"/>\n");
	AssertTrue(cFile.Write("Output" _FS_ "Shared" _FS_ "Program" _FS_ ".run" _FS_ "Mine.hcp65run"));
	cFile.Kill();
	cRead.Init();
	AssertTrue(cRead.Read("Output" _FS_ "Shared" _FS_ "Test" BUILD_WORKSPACE_EXTENSION));
	AssertSize(3, cRead.NumRunConfigurations());
	AssertTrue(cRead.FindRunConfiguration("On Card")->IsShared());
	AssertString("..\\Cards\\Test.hcp65card", cRead.FindRunConfiguration("On Card")->GetCard());
	AssertSize(1, cRead.FindRunConfiguration("On Card")->NumLoads());
	AssertTrue(cRead.FindRunConfiguration("Mine")->IsShared());
	AssertString("Release|HCP65C816", cRead.FindRunConfiguration("Mine")->GetConfiguration());
	AssertFalse(cRead.FindRunConfiguration("Mine (private)")->IsShared());
	AssertString("Emulator", cRead.FindRunConfiguration("Mine (private)")->GetTool());

	//A shared one is its solution's: choosing it makes that the startup solution, and making a solution the startup
	//one chooses its own for the configuration built, or failing that the configuration's name, or its first.
	AssertSize(0, cRead.FindRunConfigurationSolution(cRead.FindRunConfiguration("On Card")));
	AssertSize(MAX_SIZE, cRead.FindRunConfigurationSolution(cRead.FindRunConfiguration("Mine (private)")));
	AssertString("Mine", cRead.FindSolutionRunConfiguration(0, "Release|HCP65C816")->GetName());
	AssertString("Mine", cRead.FindSolutionRunConfiguration(0, "Release|HCP65C64")->GetName());
	AssertString("Mine", cRead.FindSolutionRunConfiguration(0, "Debug|HCP65C816")->GetName());
	AssertNull(cRead.FindSolutionRunConfiguration(1, "Release|HCP65C816"));

	//A private one that is only a build configuration's default goes when a shared one builds the configuration.
	cRead.AddRunConfiguration("Release|HCP65C816", "Release|HCP65C816");
	cRead.AddRunConfiguration("Debug|HCP65C816", "Debug|HCP65C816");
	AssertTrue(cRead.Write("Output" _FS_ "Shared" _FS_ "Defaults" BUILD_WORKSPACE_EXTENSION));
	cRead.Kill();
	cRead.Init();
	AssertTrue(cRead.Read("Output" _FS_ "Shared" _FS_ "Defaults" BUILD_WORKSPACE_EXTENSION));
	AssertNull(cRead.FindRunConfiguration("Release|HCP65C816"));
	AssertNotNull(cRead.FindRunConfiguration("Debug|HCP65C816"));
	AssertNotNull(cRead.FindRunConfiguration("Mine (private)"));

	//A file as the HCP65's solutions have them is written back as it is: saving the workspace changes no committed file.
	AssertTrue(cFileUtil.Copy(TEST_WORKSPACE_MODPLAY_RUN, "Output" _FS_ "Shared" _FS_ "Program" _FS_ ".run" _FS_ "ModPlay Debug.hcp65run"));
	cRead.Kill();
	cRead.Init();
	AssertTrue(cRead.Read("Output" _FS_ "Shared" _FS_ "Defaults" BUILD_WORKSPACE_EXTENSION));
	AssertNotNull(cRead.FindRunConfiguration("ModPlay Debug"));
	AssertTrue(cFileUtil.Delete("Output" _FS_ "Shared" _FS_ "Program" _FS_ ".run" _FS_ "ModPlay Debug.hcp65run"));
	cRead.FindRunConfiguration("Mine")->SetTool("Changed", "", "");
	AssertTrue(cRead.Write("Output" _FS_ "Shared" _FS_ "Defaults" BUILD_WORKSPACE_EXTENSION));
	AssertTrue(cFileUtil.Compare("Output" _FS_ "Shared" _FS_ "Program" _FS_ ".run" _FS_ "ModPlay Debug.hcp65run", TEST_WORKSPACE_MODPLAY_RUN));
	cFile.Init();
	AssertTrue(cFile.Read("Output" _FS_ "Shared" _FS_ "Program" _FS_ ".run" _FS_ "Mine.hcp65run"));
	AssertTrue(strstr(cFile.Text(), "Tool=\"Changed\"") != NULL);
	cFile.Kill();

	//Made private, its file goes and the workspace file has it.
	cRead.FindRunConfiguration("On Card")->SetShared(NULL);
	AssertTrue(cRead.Write("Output" _FS_ "Shared" _FS_ "Test" BUILD_WORKSPACE_EXTENSION));
	AssertFalse(cFileUtil.Exists("Output" _FS_ "Shared" _FS_ "Program" _FS_ ".run" _FS_ "On Card.hcp65run"));
	AssertTrue(cFileUtil.Exists("Output" _FS_ "Shared" _FS_ "Program" _FS_ ".run" _FS_ "Mine.hcp65run"));
	cFile.Init();
	AssertTrue(cFile.Read("Output" _FS_ "Shared" _FS_ "Test" BUILD_WORKSPACE_EXTENSION));
	AssertTrue(strstr(cFile.Text(), "On Card") != NULL);
	cFile.Kill();
	cRead.Kill();
	szFull.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The text of the file szName on the FAT image szImage, "" if it isn't
// there.
//
//////////////////////////////////////////////////////////////////////////
static void TestBuildWorkspaceCardFile(const char* szImage, const char* szName, CChars* pszDest)
{
	void*	pvData;
	size	uiSize;

	pvData = NULL;
	uiSize = 0;
	pszDest->Set("");
	if (FatGetFileFromImage(szImage, szName, &pvData, &uiSize))
	{
		pszDest->Append((char*)pvData, uiSize);
		free(pvData);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A card a test suite runs on: its card file has a base image, a host
// folder and a file, and its run configuration STARTUP.TXT's lines and a
// file to keep the card in.  Applied, the startup solution's
// configuration has them, as full paths; prepared, the card is a copy of
// the base with the program, the folder, the file and STARTUP.TXT on it,
// and the next run starts from the base again.
//
//////////////////////////////////////////////////////////////////////////
void TestBuildWorkspaceCardRun(void)
{
	CBuildWorkspace			cWorkspace;
	CBuildConfiguration*	pcProgram;
	CRunConfiguration*		pcRun;
	CBuildCard				cCard;
	CMemoryDrive			cDrive;
	CDiskFile				cImage;
	CTextFile				cFile;
	CFileUtil				cFileUtil;
	CArrayChars				aszLines;
	CChars					szFull;
	CChars					szProgram;
	CChars					szError;
	CChars					szText;

	cFileUtil.RemoveDir("Output" _FS_ "CardRun");
	AssertTrue(cFileUtil.CopyDir("Input" _FS_ "Workspace", "Output" _FS_ "CardRun"));

	//An empty FAT16 base, 8MB; the program as a build would leave it; the folder to copy.
	AssertTrue(cDrive.Init((uint64)16384 * 512, 512));
	AssertInt(FAT_SUCCESS, FatFormat(FAT_FS_TYPE_FAT16, "Base", 2, &cDrive));
	cImage.Init("Output" _FS_ "CardRun" _FS_ "Base.img");
	AssertTrue(cImage.Open(EFM_Write_Create));
	AssertTrue(cImage.Write(cDrive.GetMemory(), (lsize)16384 * 512, 1) == 1);
	AssertTrue(cImage.Close());
	cImage.Kill();
	cDrive.Kill();
	AssertTrue(cFileUtil.MakeDirs(false, "Output" _FS_ "CardRun" _FS_ "Program" _FS_ "Output" _FS_ "HCP65C816" _FS_ "Release", NULL));
	cFile.Init("Not really a program");
	AssertTrue(cFile.Write("Output" _FS_ "CardRun" _FS_ "Program" _FS_ "Output" _FS_ "HCP65C816" _FS_ "Release" _FS_ "p.exe"));
	cFile.Kill();
	AssertTrue(cFileUtil.MakeDirs(false, "Output" _FS_ "CardRun" _FS_ "Data" _FS_ "Sub", NULL));
	cFile.Init("A");
	AssertTrue(cFile.Write("Output" _FS_ "CardRun" _FS_ "Data" _FS_ "a.txt"));
	cFile.Kill();
	cFile.Init("B in Sub");
	AssertTrue(cFile.Write("Output" _FS_ "CardRun" _FS_ "Data" _FS_ "Sub" _FS_ "b.txt"));
	cFile.Kill();
	cFile.Init("<Loose/>");
	AssertTrue(cFile.Write("Output" _FS_ "CardRun" _FS_ "Loose.xml"));
	cFile.Kill();

	//The card file, written and read back.
	cCard.Init();
	cCard.SetImage("Card.img");
	cCard.SetBase("Base.img");
	cCard.AddProgram("Program\\Output\\$(Platform)\\$(Configuration)\\p.exe", "\\RUN\\RUN.EXE", NULL);
	cCard.AddFolder("Data", "\\RUN\\Data");
	cCard.AddFile("Loose.xml", "\\RUN\\Loose.xml");
	AssertTrue(cCard.Write("Output" _FS_ "CardRun" _FS_ "Run.hcp65card"));
	cCard.Kill();
	cFile.Init();
	AssertTrue(cFile.Read("Output" _FS_ "CardRun" _FS_ "Run.hcp65card"));
	AssertTrue(strstr(cFile.Text(), "<Card Image=\"Card.img\" Base=\"Base.img\">") != NULL);
	AssertTrue(strstr(cFile.Text(), "<Folder Source=\"Data\" Path=\"\\RUN\\Data\"/>") != NULL);
	AssertTrue(strstr(cFile.Text(), "<File Source=\"Loose.xml\" Path=\"\\RUN\\Loose.xml\"/>") != NULL);
	cFile.Kill();
	cCard.Init();
	AssertTrue(cCard.Read("Output" _FS_ "CardRun" _FS_ "Run.hcp65card"));
	AssertTrue(cCard.HasBase());
	AssertString("Base.img", cCard.GetBaseText());
	AssertSize(1, cCard.NumFolders());
	AssertString("Data", cCard.GetFolderSourceText(0));
	AssertString("\\RUN\\Data", cCard.GetFolderPath(0));
	AssertSize(1, cCard.NumFiles());
	AssertString("Loose.xml", cCard.GetFileSourceText(0));
	AssertString("\\RUN\\Loose.xml", cCard.GetFilePath(0));
	cCard.Kill();
	cFile.Init("<Card Image=\"Card.img\"><Folder Source=\"Data\"/></Card>\n");
	AssertTrue(cFile.Write("Output" _FS_ "CardRun" _FS_ "Bad.hcp65card"));
	cFile.Kill();
	cCard.Init();
	AssertFalse(cCard.Read("Output" _FS_ "CardRun" _FS_ "Bad.hcp65card"));
	AssertSize(0, cCard.NumFolders());
	cCard.Kill();

	//The run configuration: STARTUP.TXT's lines and the kept card, written with it.
	cWorkspace.Init();
	AssertTrue(cWorkspace.Open("Output" _FS_ "CardRun" _FS_ "Program" _FS_ "Program.sln"));
	pcRun = cWorkspace.AddRunConfiguration("Suite", "Release|HCP65C816");
	pcRun->SetShared(cWorkspace.GetSolution(0)->mcSolution.GetDirectory());
	pcRun->SetCard("..\\Run.hcp65card");
	pcRun->AddStartUpLine("\\OS\\INIT.EXE");
	pcRun->AddStartUpLine("run \\RUN\\RUN.EXE");
	pcRun->SetKeepCard("..\\Kept.img");
	AssertTrue(pcRun->HasDebugging());
	AssertTrue(cWorkspace.Write("Output" _FS_ "CardRun" _FS_ "Test" BUILD_WORKSPACE_EXTENSION));
	cFile.Init();
	AssertTrue(cFile.Read("Output" _FS_ "CardRun" _FS_ "Program" _FS_ ".run" _FS_ "Suite.hcp65run"));
	AssertTrue(strstr(cFile.Text(), "Card=\"..\\Run.hcp65card\" KeepCard=\"..\\Kept.img\">") != NULL);
	AssertTrue(strstr(cFile.Text(), "<StartUp Line=\"\\OS\\INIT.EXE\"/>") != NULL);
	AssertTrue(strstr(cFile.Text(), "<StartUp Line=\"run \\RUN\\RUN.EXE\"/>") != NULL);
	cFile.Kill();
	cWorkspace.Kill();
	cWorkspace.Init();
	AssertTrue(cWorkspace.Read("Output" _FS_ "CardRun" _FS_ "Test" BUILD_WORKSPACE_EXTENSION));
	pcRun = cWorkspace.FindRunConfiguration("Suite");
	AssertNotNull(pcRun);
	AssertSize(2, pcRun->NumStartUpLines());
	AssertString("run \\RUN\\RUN.EXE", pcRun->GetStartUpLine(1));
	AssertString("..\\Kept.img", pcRun->GetKeepCard());

	//Applied: full paths on the startup solution's configuration.
	szError.Init();
	AssertTrue(cWorkspace.ApplyRunConfiguration(pcRun, &szError));
	pcProgram = cWorkspace.FindConfiguration(0, "Release|HCP65C816");
	AssertTrue(pcProgram->IsOnCard());
	AssertString("\\RUN\\RUN.EXE", pcProgram->GetCardPath());
	szFull.Init("Output" _FS_ "CardRun" _FS_ "Base.img");
	cFileUtil.FullPath(&szFull);
	AssertString(szFull.Text(), pcProgram->GetCardBase());
	AssertSize(1, pcProgram->NumCardFolders());
	szFull.Set("Output" _FS_ "CardRun" _FS_ "Data");
	cFileUtil.FullPath(&szFull);
	AssertString(szFull.Text(), pcProgram->GetCardFolderSource(0));
	AssertSize(1, pcProgram->NumCardFiles());
	AssertString("\\RUN\\Loose.xml", pcProgram->GetCardFilePath(0));
	AssertSize(2, pcProgram->NumStartUpLines());
	szFull.Set("Output" _FS_ "CardRun" _FS_ "Kept.img");
	cFileUtil.FullPath(&szFull);
	AssertString(szFull.Text(), pcProgram->GetKeepCard());

	//Prepared: the base copied, the program, the folder and STARTUP.TXT on the card, the base left as it was.
	szProgram.Init("Output" _FS_ "CardRun" _FS_ "Program" _FS_ "Output" _FS_ "HCP65C816" _FS_ "Release" _FS_ "p.exe");
	cFileUtil.FullPath(&szProgram);
	aszLines.Init();
	AssertTrue(PrepareBuildCard(pcProgram, szProgram.Text(), &aszLines, &szError));
	AssertSize(5, aszLines.NumElements());
	AssertTrue(strstr(aszLines.GetText(0), "Copied ") == aszLines.GetText(0));
	AssertTrue(strstr(aszLines.GetText(1), " as \\RUN\\RUN.EXE.") != NULL);
	AssertTrue(strstr(aszLines.GetText(2), "Copied the folder ") == aszLines.GetText(2));
	AssertTrue(strstr(aszLines.GetText(3), " as \\RUN\\Loose.xml.") != NULL);
	AssertTrue(strstr(aszLines.GetText(4), ": \\OS\\INIT.EXE, run \\RUN\\RUN.EXE") != NULL);
	szText.Init();
	TestBuildWorkspaceCardFile(pcProgram->GetCard(), "\\RUN\\RUN.EXE", &szText);
	AssertString("Not really a program", szText.Text());
	TestBuildWorkspaceCardFile(pcProgram->GetCard(), "\\RUN\\Data\\a.txt", &szText);
	AssertString("A", szText.Text());
	TestBuildWorkspaceCardFile(pcProgram->GetCard(), "\\RUN\\Data\\Sub\\b.txt", &szText);
	AssertString("B in Sub", szText.Text());
	TestBuildWorkspaceCardFile(pcProgram->GetCard(), "\\RUN\\Loose.xml", &szText);
	AssertString("<Loose/>", szText.Text());
	TestBuildWorkspaceCardFile(pcProgram->GetCard(), "\\OS\\STARTUP.TXT", &szText);
	AssertString("\\OS\\INIT.EXE\r\nrun \\RUN\\RUN.EXE\r\n", szText.Text());
	TestBuildWorkspaceCardFile(pcProgram->GetCardBase(), "\\RUN\\RUN.EXE", &szText);
	AssertString("", szText.Text());

	//What a run wrote to the card is gone at the next: it starts from the base.
	AssertTrue(FatPutFileOnImage(pcProgram->GetCard(), "\\RUN\\Output.txt", (void*)"Run", 3));
	aszLines.ReInit();
	AssertTrue(PrepareBuildCard(pcProgram, szProgram.Text(), &aszLines, &szError));
	TestBuildWorkspaceCardFile(pcProgram->GetCard(), "\\RUN\\Output.txt", &szText);
	AssertString("", szText.Text());

	//A card in a folder that isn't there yet (a project's Output before anything is built or run) has it made.
	cFile.Init("<Card Image=\"New\\Card.img\" Base=\"Base.img\">\n<Program File=\"Program\\Output\\$(Platform)\\$(Configuration)\\p.exe\" Path=\"\\RUN\\RUN.EXE\"/>\n</Card>\n");
	AssertTrue(cFile.Write("Output" _FS_ "CardRun" _FS_ "New.hcp65card"));
	cFile.Kill();
	pcRun->SetCard("..\\New.hcp65card");
	AssertTrue(cWorkspace.ApplyRunConfiguration(pcRun, &szError));
	pcProgram = cWorkspace.FindConfiguration(0, "Release|HCP65C816");
	aszLines.ReInit();
	AssertTrue(PrepareBuildCard(pcProgram, szProgram.Text(), &aszLines, &szError));
	AssertTrue(cFileUtil.Exists("Output" _FS_ "CardRun" _FS_ "New" _FS_ "Card.img"));
	TestBuildWorkspaceCardFile(pcProgram->GetCard(), "\\OS\\STARTUP.TXT", &szText);
	AssertString("\\OS\\INIT.EXE\r\nrun \\RUN\\RUN.EXE\r\n", szText.Text());
	pcRun->SetCard("..\\Run.hcp65card");
	AssertTrue(cWorkspace.ApplyRunConfiguration(pcRun, &szError));
	pcProgram = cWorkspace.FindConfiguration(0, "Release|HCP65C816");

	//Accented letters, UTF-8 here and Latin-1 on the card: in the program's path and in the line that runs it.
	cFile.Init("<Card Image=\"Card.img\" Base=\"Base.img\">\n<Program File=\"Program\\Output\\$(Platform)\\$(Configuration)\\p.exe\" Path=\"\\R\xC3\x89" "SUM\xC3\x89\\Caf\xC3\xA9.exe\"/>\n</Card>\n");
	AssertTrue(cFile.Write("Output" _FS_ "CardRun" _FS_ "Accents.hcp65card"));
	cFile.Kill();
	pcRun->SetCard("..\\Accents.hcp65card");
	pcRun->AddStartUpLine("run \\R\xC3\x89" "SUM\xC3\x89\\Caf\xC3\xA9.exe");
	AssertTrue(cWorkspace.ApplyRunConfiguration(pcRun, &szError));
	pcProgram = cWorkspace.FindConfiguration(0, "Release|HCP65C816");
	aszLines.ReInit();
	AssertTrue(PrepareBuildCard(pcProgram, szProgram.Text(), &aszLines, &szError));
	TestBuildWorkspaceCardFile(pcProgram->GetCard(), "\\r\xC3\xA9sum\xC3\xA9\\caf\xC3\xA9.exe", &szText);
	AssertString("Not really a program", szText.Text());
	TestBuildWorkspaceCardFile(pcProgram->GetCard(), "\\OS\\STARTUP.TXT", &szText);
	AssertString("\\OS\\INIT.EXE\r\nrun \\RUN\\RUN.EXE\r\nrun \\R\xC9SUM\xC9\\Caf\xE9.exe\r\n", szText.Text());

	//A line with a character Latin-1 hasn't, the euro sign, isn't written wrong.
	pcRun->AddStartUpLine("run \\\xE2\x82\xAC.exe");
	AssertTrue(cWorkspace.ApplyRunConfiguration(pcRun, &szError));
	pcProgram = cWorkspace.FindConfiguration(0, "Release|HCP65C816");
	aszLines.ReInit();
	AssertFalse(PrepareBuildCard(pcProgram, szProgram.Text(), &aszLines, &szError));
	AssertTrue(szError.Contains("isn't in Latin-1."));
	pcRun->SetCard("..\\Run.hcp65card");
	AssertTrue(cWorkspace.ApplyRunConfiguration(pcRun, &szError));
	pcProgram = cWorkspace.FindConfiguration(0, "Release|HCP65C816");

	//A folder that isn't there.
	AssertTrue(cFileUtil.RemoveDir("Output" _FS_ "CardRun" _FS_ "Data"));
	aszLines.ReInit();
	AssertFalse(PrepareBuildCard(pcProgram, szProgram.Text(), &aszLines, &szError));
	AssertTrue(szError.Contains("Could not copy the folder "));
	szText.Kill();
	aszLines.Kill();
	szProgram.Kill();
	szFull.Kill();
	szError.Kill();
	cWorkspace.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A host and the coprocessor program it loads, two solutions, on a card
// made from a base (HCP65's Templates/Coprocessor): the coprocessor
// program's own build would write it onto a card the host's run hasn't
// made yet, so the host's configuration has it as a file to put on;
// prepared, the card has both programs.
//
//////////////////////////////////////////////////////////////////////////
void TestBuildWorkspaceCardCoprocessor(void)
{
	CBuildWorkspace			cWorkspace;
	CBuildConfiguration*	pcHost;
	CBuildConfiguration*	pcCoproc;
	CRunConfiguration*		pcRun;
	CMemoryDrive			cDrive;
	CDiskFile				cImage;
	CTextFile				cFile;
	CFileUtil				cFileUtil;
	CArrayChars				aszLines;
	CChars					szFull;
	CChars					szProgram;
	CChars					szError;
	CChars					szText;
	size					uiCoproc;

	cFileUtil.RemoveDir("Output" _FS_ "CardCoproc");
	AssertTrue(cFileUtil.CopyDir("Input" _FS_ "Workspace", "Output" _FS_ "CardCoproc"));
	AssertTrue(cDrive.Init((uint64)16384 * 512, 512));
	AssertInt(FAT_SUCCESS, FatFormat(FAT_FS_TYPE_FAT16, "Base", 2, &cDrive));
	cImage.Init("Output" _FS_ "CardCoproc" _FS_ "Base.img");
	AssertTrue(cImage.Open(EFM_Write_Create));
	AssertTrue(cImage.Write(cDrive.GetMemory(), (lsize)16384 * 512, 1) == 1);
	AssertTrue(cImage.Close());
	cImage.Kill();
	cDrive.Kill();
	AssertTrue(cFileUtil.MakeDirs(false, "Output" _FS_ "CardCoproc" _FS_ "Host" _FS_ "Output" _FS_ "HCP65C816" _FS_ "Release", NULL));
	cFile.Init("The host");
	AssertTrue(cFile.Write("Output" _FS_ "CardCoproc" _FS_ "Host" _FS_ "Output" _FS_ "HCP65C816" _FS_ "Release" _FS_ "h.exe"));
	cFile.Kill();
	AssertTrue(cFileUtil.MakeDirs(false, "Output" _FS_ "CardCoproc" _FS_ "Coproc" _FS_ "Output" _FS_ "HCP65C816" _FS_ "Release", NULL));
	cFile.Init("The coprocessor program");
	AssertTrue(cFile.Write("Output" _FS_ "CardCoproc" _FS_ "Coproc" _FS_ "Output" _FS_ "HCP65C816" _FS_ "Release" _FS_ "c.cop"));
	cFile.Kill();
	cFile.Init("<Card Image=\"Host\\Output\\Host.img\" Base=\"Base.img\">\n"
	           "<Program File=\"Host\\Output\\$(Platform)\\$(Configuration)\\h.exe\" Path=\"\\host.exe\"/>\n"
	           "<Program File=\"Coproc\\Output\\$(Platform)\\$(Configuration)\\c.cop\" Path=\"\\c.cop\"/>\n"
	           "</Card>\n");
	AssertTrue(cFile.Write("Output" _FS_ "CardCoproc" _FS_ "Coproc.hcp65card"));
	cFile.Kill();

	cWorkspace.Init();
	AssertTrue(cWorkspace.Open("Output" _FS_ "CardCoproc" _FS_ "Host" _FS_ "Host.sln"));
	uiCoproc = cWorkspace.AddSolution("Output" _FS_ "CardCoproc" _FS_ "Coproc" _FS_ "Coproc.sln");
	pcRun = cWorkspace.AddRunConfiguration("Squares", "Release|HCP65C816");
	pcRun->SetShared(cWorkspace.GetSolution(0)->mcSolution.GetDirectory());
	pcRun->SetCard("..\\Coproc.hcp65card");
	pcRun->AddStartUpLine("\\host.exe");
	szError.Init();
	AssertTrue(cWorkspace.ApplyRunConfiguration(pcRun, &szError));

	//Each is on the card; the host's configuration has the coprocessor program to put on it, but not itself.
	pcHost = cWorkspace.FindConfiguration(0, "Release|HCP65C816");
	pcCoproc = cWorkspace.FindConfiguration(uiCoproc, "Release|HCP65C816");
	AssertTrue(pcHost->IsOnCard());
	AssertString("\\host.exe", pcHost->GetCardPath());
	AssertTrue(pcCoproc->IsOnCard());
	AssertString("\\c.cop", pcCoproc->GetCardPath());
	AssertSize(1, pcHost->NumCardFiles());
	AssertString("\\c.cop", pcHost->GetCardFilePath(0));
	szFull.Init("Output" _FS_ "CardCoproc" _FS_ "Coproc" _FS_ "Output" _FS_ "HCP65C816" _FS_ "Release" _FS_ "c.cop");
	cFileUtil.FullPath(&szFull);
	AssertString(szFull.Text(), pcHost->GetCardFileSource(0));
	AssertSize(0, pcCoproc->NumCardFiles());

	//Prepared: the base copied, with the host, the coprocessor program and STARTUP.TXT on it.
	szProgram.Init("Output" _FS_ "CardCoproc" _FS_ "Host" _FS_ "Output" _FS_ "HCP65C816" _FS_ "Release" _FS_ "h.exe");
	cFileUtil.FullPath(&szProgram);
	aszLines.Init();
	AssertTrue(PrepareBuildCard(pcHost, szProgram.Text(), &aszLines, &szError));
	AssertTrue(cFileUtil.Exists("Output" _FS_ "CardCoproc" _FS_ "Host" _FS_ "Output" _FS_ "Host.img"));
	szText.Init();
	TestBuildWorkspaceCardFile(pcHost->GetCard(), "\\host.exe", &szText);
	AssertString("The host", szText.Text());
	TestBuildWorkspaceCardFile(pcHost->GetCard(), "\\c.cop", &szText);
	AssertString("The coprocessor program", szText.Text());
	TestBuildWorkspaceCardFile(pcHost->GetCard(), "\\OS\\STARTUP.TXT", &szText);
	AssertString("\\host.exe\r\n", szText.Text());

	//The coprocessor program not built: the run says so, and which solution builds it (the user's ruling).
	AssertTrue(cFileUtil.Delete(szFull.Text()));
	aszLines.ReInit();
	AssertFalse(PrepareBuildCard(pcHost, szProgram.Text(), &aszLines, &szError));
	szText.Set("Output" _FS_ "CardCoproc" _FS_ "Coproc" _FS_ "Coproc.sln");
	cFileUtil.FullPath(&szText);
	szText.Insert(0, " isn't there: build ");
	szText.Insert(0, szFull.Text());
	szText.Append(" first.");
	AssertTrue(szError.Contains(szText.Text()));
	AssertTrue(szError.StartsWith("Could not put a file on "));
	AssertTrue(FindBuildingSolution(szFull.Text(), &szText));
	AssertTrue(szText.EndsWith("Coproc.sln"));
	AssertTrue(FindBuildingSolution(szProgram.Text(), &szText));
	AssertTrue(szText.EndsWith("Host.sln"));
	szText.Set("Output" _FS_ "CardCoproc" _FS_ "Loose.txt");
	cFileUtil.FullPath(&szText);
	szFull.Set("");
	AssertFalse(FindBuildingSolution(szText.Text(), &szFull));
	AppendMissingBuildFile(&szFull, szText.Text());
	szText.Append(" isn't there.");
	AssertString(szText.Text(), szFull.Text());

	szText.Kill();
	aszLines.Kill();
	szProgram.Kill();
	szFull.Kill();
	szError.Kill();
	cWorkspace.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A workspace written while its solution's platforms were Visual Studio's
// own (Debug|x64, Release|x64), read after they were renamed MSVC-x64:
// the configuration it had chosen, the run configurations named after the
// build configurations and the one of the user's own that builds one all
// have the names the solution has now, none is repeated, and it is
// written with them.
//
//////////////////////////////////////////////////////////////////////////
void TestBuildWorkspaceRenamedPlatforms(void)
{
	CBuildWorkspace		cWorkspace;
	CBuildWorkspace		cRead;
	CFileUtil			cFileUtil;
	CTextFile			cFile;
	size				uiRuns;

#define TEST_RENAMED_DIRECTORY	"Output" _FS_ "Renamed"
#define TEST_RENAMED_SOLUTION	TEST_RENAMED_DIRECTORY _FS_ "Program.sln"
#define TEST_RENAMED_WORKSPACE	TEST_RENAMED_DIRECTORY _FS_ "Renamed" BUILD_WORKSPACE_EXTENSION
	cFileUtil.RemoveDir(TEST_RENAMED_DIRECTORY);
	AssertTrue(cFileUtil.TouchDir(TEST_RENAMED_DIRECTORY));
	AssertTrue(cFileUtil.CopyDir("Input" _FS_ "OptionsGCC", TEST_RENAMED_DIRECTORY));

	cWorkspace.Init();
	AssertTrue(cWorkspace.Open(TEST_RENAMED_SOLUTION));
	cWorkspace.AddDefaultRunConfigurations();
	uiRuns = cWorkspace.NumRunConfigurations();
	AssertNotNull(cWorkspace.FindRunConfiguration("Release|x64"));
	cWorkspace.AddRunConfiguration("Mine", "Debug|x64");
	cWorkspace.SetConfiguration("Release|x64");
	cWorkspace.SetRunConfigurationName("Release|x64");
	AssertTrue(cWorkspace.Write(TEST_RENAMED_WORKSPACE));
	cWorkspace.Kill();

	AssertTrue(RenameVcxSolutionConfiguration(TEST_RENAMED_SOLUTION, "Debug|x64", "Debug|MSVC-x64"));
	AssertTrue(RenameVcxSolutionConfiguration(TEST_RENAMED_SOLUTION, "Release|x64", "Release|MSVC-x64"));

	cRead.Init();
	AssertTrue(cRead.Open(TEST_RENAMED_WORKSPACE));
	cRead.AddDefaultRunConfigurations();
	AssertString("Release|MSVC-x64", cRead.GetConfiguration());
	AssertString("Release|MSVC-x64", cRead.GetRunConfigurationName());
	AssertSize(uiRuns + 1, cRead.NumRunConfigurations());
	AssertNull(cRead.FindRunConfiguration("Release|x64"));
	AssertNull(cRead.FindRunConfiguration("Debug|x64"));
	AssertNotNull(cRead.FindRunConfiguration("Release|MSVC-x64"));
	AssertString("Release|MSVC-x64", cRead.FindRunConfiguration("Release|MSVC-x64")->GetConfiguration());
	AssertString("Debug|MSVC-x64", cRead.FindRunConfiguration("Mine")->GetConfiguration());
	AssertString("Debug|GCC-x64", cRead.FindRunConfiguration("Debug|GCC-x64")->GetConfiguration());
	AssertTrue(cRead.Write(TEST_RENAMED_WORKSPACE));
	cRead.Kill();

	cFile.Init();
	AssertTrue(cFile.Read(TEST_RENAMED_WORKSPACE));
	AssertTrue(strstr(cFile.Text(), "Release|MSVC-x64") != NULL);
	AssertTrue(strstr(cFile.Text(), "|x64\"") == NULL);
	cFile.Kill();
	cFileUtil.RemoveDir(TEST_RENAMED_DIRECTORY);
}


//////////////////////////////////////////////////////////////////////////
//
// What a solution's build configurations' edits do to the run
// configurations (before, the IDE's Build Configurations dialog did this
// itself, where hcp65build and these tests couldn't reach it).  Program's
// two Release configurations swap names: each run configuration is
// renamed once, and Kernel still has the old names.  An added one gets a
// run configuration; a removed one no solution has takes its default run
// configuration with it and keeps the user's, named.
//
//////////////////////////////////////////////////////////////////////////
void TestBuildWorkspaceConfigurationsEdited(void)
{
	CBuildWorkspace		cWorkspace;
	CArrayChars			aszOld;
	CArrayChars			aszNew;
	CArrayChars			aszAdded;
	CArrayChars			aszRemoved;
	CArrayChars			aszKept;
	CRunConfiguration*	pcRun;

	cWorkspace.Init();
	AssertTrue(cWorkspace.Open(TEST_WORKSPACE_PROGRAM));
	AssertSize(1, cWorkspace.AddSolution(TEST_WORKSPACE_KERNEL));
	AssertNotNull(cWorkspace.AddRunConfiguration("Release|HCP65C816", "Release|HCP65C816"));
	AssertNotNull(cWorkspace.AddRunConfiguration("Release|Win32", "Release|Win32"));
	AssertNotNull(cWorkspace.AddRunConfiguration("Gone|HCP65C816", "Gone|HCP65C816"));
	pcRun = cWorkspace.AddRunConfiguration("On Emulator", "Gone|HCP65C816");
	pcRun->SetTool("Tools" _FS_ "Emulator", "", "--fill");

	aszOld.Init();
	aszNew.Init();
	aszAdded.Init();
	aszRemoved.Init();
	aszKept.Init();
	aszOld.Add("Release|HCP65C816");
	aszNew.Add("Release|Win32");
	aszOld.Add("Release|Win32");
	aszNew.Add("Release|HCP65C816");
	aszAdded.Add("Profile|HCP65C816");
	aszRemoved.Add("Gone|HCP65C816");
	AssertTrue(cWorkspace.BuildConfigurationsEdited(cWorkspace.GetSolution(0), &aszOld, &aszNew, &aszAdded, &aszRemoved, &aszKept));
	AssertString("Release|Win32", cWorkspace.FindRunConfiguration("Release|HCP65C816")->GetConfiguration());
	AssertString("Release|HCP65C816", cWorkspace.FindRunConfiguration("Release|Win32")->GetConfiguration());
	AssertString("Profile|HCP65C816", cWorkspace.FindRunConfiguration("Profile|HCP65C816")->GetConfiguration());
	AssertNull(cWorkspace.FindRunConfiguration("Gone|HCP65C816"));
	AssertNotNull(cWorkspace.FindRunConfiguration("On Emulator"));
	AssertSize(1, aszKept.NumElements());
	AssertString("On Emulator", aszKept.GetText(0));
	AssertSize(4, cWorkspace.NumRunConfigurations());
	AssertString("Release|Win32", CBuildWorkspace::FindConfigurationRename(&aszOld, &aszNew, "Release|HCP65C816"));
	AssertNull(CBuildWorkspace::FindConfigurationRename(&aszOld, &aszNew, "Debug|HCP65C816"));

	//A rename only Program has: no other solution has the old name.
	aszOld.ReInit();
	aszNew.ReInit();
	aszAdded.ReInit();
	aszRemoved.ReInit();
	aszKept.ReInit();
	aszOld.Add("Debug|HCP65C816");
	aszNew.Add("Checked|HCP65C816");
	AssertFalse(cWorkspace.BuildConfigurationsEdited(cWorkspace.GetSolution(0), &aszOld, &aszNew, &aszAdded, &aszRemoved, &aszKept));
	AssertSize(0, aszKept.NumElements());

	aszKept.Kill();
	aszRemoved.Kill();
	aszAdded.Kill();
	aszNew.Kill();
	aszOld.Kill();
	cWorkspace.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestBuildWorkspace(void)
{
	BeginTests();

	TestBuildWorkspaceRelativePath();
	TestBuildWorkspaceSolutions();
	TestBuildWorkspaceModules();
	TestBuildWorkspaceCoprocessor();
	TestBuildWorkspaceImages();
	TestBuildWorkspaceFile();
	TestBuildWorkspaceRunConfigurations();
	TestBuildWorkspaceStaleRunConfigurations();
	TestBuildWorkspaceRenamedPlatforms();
	TestBuildWorkspaceStartupProject();
	TestBuildWorkspaceProjectLinked();
	TestBuildWorkspaceSharedRunConfigurations();
	TestBuildWorkspaceCardRun();
	TestBuildWorkspaceCardCoprocessor();
	TestBuildWorkspaceConfigurationsEdited();

	TestStatistics();
}

