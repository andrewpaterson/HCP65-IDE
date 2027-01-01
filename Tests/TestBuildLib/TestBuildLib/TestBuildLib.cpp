#include <string.h>
#include "BaseLib/LeakDetector.h"
#include "BaseLib/TypeNames.h"
#include "BaseLib/TypeConverter.h"
#include "BaseLib/GlobalMemory.h"
#include "TestLib/Assert.h"
#include "TestLib/AssertStatistics.h"


void TestBuildConfigurations(void);
void TestBuildWorkspace(void);
void TestBuildOptionEdits(void);
void TestBuild(void);
void TestBuildCommandLine(void);
void TestProjectTemplate(void);
int TestBuildLateMain(int argc, char* argv[]);
int TestBuildStepMain(int argc, char* argv[]);


//////////////////////////////////////////////////////////////////////////
//
// With --test-build-late it is the program a cancelled build's command
// runs (TestBuildMakefileCancel), and with --test-build-step a command of
// TestBuildBeside's builds, not the tests.
//
//////////////////////////////////////////////////////////////////////////
int __cdecl main(int argc, char* argv[])
{
	int iResult;

	if ((argc >= 2) && (strcmp(argv[1], "--test-build-late") == 0))
	{
		return TestBuildLateMain(argc - 2, argv + 2);
	}
	if ((argc >= 2) && (strcmp(argv[1], "--test-build-step") == 0))
	{
		return TestBuildStepMain(argc - 2, argv + 2);
	}

	BreakOnAllocation(0);
	InitTotalStatistics();
	TypesInit();
	TypeConverterInit();
	MemoryInit();

	TestBuildConfigurations();
	TestBuildWorkspace();
	TestBuildOptionEdits();
	TestBuild();
	TestBuildCommandLine();
	TestProjectTemplate();

	MemoryKill();
	TypeConverterKill();
	TypesKill();
	iResult = TestTotalStatistics();
	LeakDetection();
	return iResult;
}
