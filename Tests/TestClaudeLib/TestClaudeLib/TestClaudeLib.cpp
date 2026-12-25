#include "BaseLib/LeakDetector.h"
#include "BaseLib/TypeNames.h"
#include "BaseLib/TypeConverter.h"
#include "BaseLib/GlobalMemory.h"
#include "TestLib/Assert.h"
#include "TestLib/AssertStatistics.h"


void TestJSONDocument(void);
void TestJSONWriter(void);
void TestClaudeStream(void);
void TestClaudeCommand(void);
void TestMCPServer(void);
void TestIndexServer(void);
void TestIndexAnswer(void);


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

	TestJSONDocument();
	TestJSONWriter();
	TestClaudeStream();
	TestClaudeCommand();
	TestMCPServer();
	TestIndexServer();
	TestIndexAnswer();

	MemoryKill();
	TypeConverterKill();
	TypesKill();
	iResult = TestTotalStatistics();
	LeakDetection();
	return iResult;
}

