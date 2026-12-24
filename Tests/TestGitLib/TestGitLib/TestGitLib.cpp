#include <stdlib.h>
#include "BaseLib/LeakDetector.h"
#include "BaseLib/TypeNames.h"
#include "BaseLib/TypeConverter.h"
#include "BaseLib/GlobalMemory.h"
#include "TestLib/Assert.h"
#include "TestLib/AssertStatistics.h"


void TestGitStatus(void);
void TestGitLineChanges(void);
void TestGitRepository(void);
void TestGitBlame(void);
void TestGitCommit(void);
void TestGitLog(void);
void TestGitGraph(void);
void TestGitConflicts(void);
void TestGitConflictFile(void);
void TestGitBranches(void);
void TestGitRemote(void);
void TestGitRewrite(void);


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int __cdecl main(void)
{
	int iResult;

	BreakOnAllocation(0);
	InitTotalStatistics();
	TypesInit();
	TypeConverterInit();
	MemoryInit();

	//git as it comes, whatever the user's own settings are.
#ifdef _WIN32
	_putenv("GIT_CONFIG_GLOBAL=NUL");
	_putenv("GIT_CONFIG_NOSYSTEM=1");
#else
	setenv("GIT_CONFIG_GLOBAL", "/dev/null", 1);
	setenv("GIT_CONFIG_NOSYSTEM", "1", 1);
#endif // _WIN32

	TestGitStatus();
	TestGitLineChanges();
	TestGitRepository();
	TestGitBlame();
	TestGitCommit();
	TestGitLog();
	TestGitGraph();
	TestGitConflicts();
	TestGitConflictFile();
	TestGitBranches();
	TestGitRemote();
	TestGitRewrite();

	MemoryKill();
	TypeConverterKill();
	TypesKill();
	iResult = TestTotalStatistics();
	LeakDetection();
	return iResult;
}

