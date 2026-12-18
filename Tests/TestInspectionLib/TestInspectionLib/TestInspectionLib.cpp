#include "BaseLib/LeakDetector.h"
#include "BaseLib/TypeNames.h"
#include "BaseLib/TypeConverter.h"
#include "BaseLib/GlobalMemory.h"
#include "TestLib/Assert.h"
#include "TestLib/AssertStatistics.h"


void TestAnalysis(void);
void TestUnusedStaticFunction(void);
void TestDuplicatedCode(void);
void TestRepeatedValueSet(void);
void TestEnumFactScatter(void);
void TestHelperBypassed(void);
void TestUnusedLocal(void);
void TestUnusedParameter(void);
void TestUnusedPrivateMember(void);
void TestUnusedFunction(void);
void TestDeadCluster(void);
void TestForwardingFunction(void);
void TestConstantParameter(void);
void TestConstantResult(void);
void TestVirtuals(void);
void TestTemplateOneInstantiation(void);
void TestRedundantDeclaration(void);
void TestUnreachableCode(void);
void TestSelfAssignment(void);
void TestRedundantExpression(void);
void TestIdenticalBranches(void);
void TestAssignmentInCondition(void);
void TestBitwiseLogicalMix(void);
void TestSimplifyBooleanReturn(void);
void TestNoEffectStatement(void);
void TestSuspiciousMemset(void);
void TestUnboundedFormat(void);
void TestTerminatorRoom(void);
void TestAllocationSizeArithmetic(void);
void TestSizeofPointer(void);
void TestStubBody(void);
void TestShadowedName(void);
void TestCheckAfterUse(void);
void TestIntegerDivisionToFloat(void);
void TestUnnecessaryCast(void);
void TestRedundantCondition(void);
void TestSwappedArguments(void);
void TestTautologicalAssert(void);
void TestTestWithoutAssert(void);
void TestIntegerWidth(void);
void TestFlowGraph(void);
void TestUninitialisedLocal(void);
void TestKillPaths(void);
void TestDeadStore(void);
void TestSwallowedError(void);
void TestIgnoredResult(void);
void TestNameVariantPair(void);
void TestDeadOption(void);
void TestUnusedField(void);
void TestUnusedEnumerator(void);
void TestUnusedResult(void);
void TestFieldNeverWrittenAfterInit(void);
void TestLongParameterList(void);
void TestHiddenArgumentMember(void);
void TestDataClump(void);
void TestStringDispatch(void);
void TestNearDuplicate(void);
void TestCloneInconsistency(void);
void TestRepeatedExpression(void);
void TestRepeatedPattern(void);
void TestHandLoop(void);
void TestWordInList(void);
void TestCharacterTest(void);
void TestMallocObject(void);
void TestScratchArray(void);
void TestListByHand(void);
void TestChangedLines(void);
void TestNotForNewCode(void);
void TestFacilityCopy(void);
void TestClassCohesion(void);
void TestLargeClass(void);
void TestLongFunction(void);
void TestOptionalCollaborator(void);
void TestRepeatedBranch(void);
void TestClassFieldsMissing(void);
void TestMemberPrefix(void);
void TestHouseCalls(void);
void TestSupersededCall(void);
void TestObjectRules(void);
void TestInitKillMembers(void);
void TestByValueParameter(void);
void TestNamingConvention(void);
void TestParameterPrefix(void);
void TestCoChange(void);
void TestFeatureEnvy(void);
void TestPlanReference(void);
void TestLookupDowncast(void);
void TestBaseKnowsDerived(void);
void TestInconsistentDeclarationParameterName(void);
void TestVirtualNearMiss(void);
void TestStaleCommentName(void);
void TestIncludeChecks(void);
void TestThreadRole(void);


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

	TestAnalysis();
	TestUnusedStaticFunction();
	TestDuplicatedCode();
	TestRepeatedValueSet();
	TestEnumFactScatter();
	TestHelperBypassed();
	TestUnusedLocal();
	TestUnusedParameter();
	TestUnusedPrivateMember();
	TestUnusedFunction();
	TestDeadCluster();
	TestForwardingFunction();
	TestConstantParameter();
	TestConstantResult();
	TestVirtuals();
	TestTemplateOneInstantiation();
	TestRedundantDeclaration();
	TestUnreachableCode();
	TestSelfAssignment();
	TestRedundantExpression();
	TestIdenticalBranches();
	TestAssignmentInCondition();
	TestBitwiseLogicalMix();
	TestSimplifyBooleanReturn();
	TestNoEffectStatement();
	TestSuspiciousMemset();
	TestUnboundedFormat();
	TestTerminatorRoom();
	TestAllocationSizeArithmetic();
	TestSizeofPointer();
	TestStubBody();
	TestShadowedName();
	TestCheckAfterUse();
	TestIntegerDivisionToFloat();
	TestUnnecessaryCast();
	TestRedundantCondition();
	TestSwappedArguments();
	TestTautologicalAssert();
	TestTestWithoutAssert();
	TestIntegerWidth();
	TestFlowGraph();
	TestUninitialisedLocal();
	TestKillPaths();
	TestDeadStore();
	TestSwallowedError();
	TestIgnoredResult();
	TestNameVariantPair();
	TestDeadOption();
	TestUnusedField();
	TestUnusedEnumerator();
	TestUnusedResult();
	TestFieldNeverWrittenAfterInit();
	TestLongParameterList();
	TestHiddenArgumentMember();
	TestDataClump();
	TestStringDispatch();
	TestNearDuplicate();
	TestCloneInconsistency();
	TestRepeatedExpression();
	TestRepeatedPattern();
	TestHandLoop();
	TestWordInList();
	TestCharacterTest();
	TestMallocObject();
	TestScratchArray();
	TestListByHand();
	TestChangedLines();
	TestNotForNewCode();
	TestFacilityCopy();
	TestClassCohesion();
	TestLargeClass();
	TestLongFunction();
	TestOptionalCollaborator();
	TestRepeatedBranch();
	TestClassFieldsMissing();
	TestMemberPrefix();
	TestHouseCalls();
	TestSupersededCall();
	TestObjectRules();
	TestInitKillMembers();
	TestByValueParameter();
	TestNamingConvention();
	TestParameterPrefix();
	TestCoChange();
	TestFeatureEnvy();
	TestPlanReference();
	TestLookupDowncast();
	TestBaseKnowsDerived();
	TestInconsistentDeclarationParameterName();
	TestVirtualNearMiss();
	TestStaleCommentName();
	TestIncludeChecks();
	TestThreadRole();

	MemoryKill();
	TypeConverterKill();
	TypesKill();
	iResult = TestTotalStatistics();
	LeakDetection();
	return iResult;
}

