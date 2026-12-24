#include <string.h>
#include "GitLib/GitRewrite.h"
#include "TestLib/Assert.h"
#include "TestGitFixture.h"


static void AssertGitOutput(const char* szExpected, const char* szRoot, const char* szCommand, const char* szArgument, const char* szRevision)
{
	CChars	sz;

	sz.Init();
	AssertTrue(ReadTestGit(&sz, szRoot, szCommand, szArgument, szRevision, NULL));
	AssertString(szExpected, sz.Text());
	sz.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Cherry-picked or reverted: "picked", "empty", "stopped", "local
// changes" or "failed".
//
//////////////////////////////////////////////////////////////////////////
static void AssertGitPick(const char* szExpected, CGitRepository* pcRepository, const char* szRevision, bool bRevert, bool bSmart = false)
{
	CGitPickTask	cTask;
	const char*		szActual;

	cTask.Init(pcRepository, szRevision, bRevert);
	if (bSmart)
	{
		cTask.SetSmart("changes before a test");
	}
	szActual = cTask.Run() ? "picked" : ((cTask.GetRefusal() == GRF_LocalChanges) ? "local changes" : "failed");
	szActual = cTask.IsEmpty() ? "empty" : szActual;
	szActual = cTask.StoppedOnConflicts() ? "stopped" : szActual;
	AssertString(szExpected, szActual);
	cTask.Kill();
	AssertTrue(pcRepository->ReadStatus());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestGitRewritePick(void)
{
	CGitRepository	cRepository;
	CChars			szRoot;

	szRoot.Init();
	MakeTestGitRepository(&szRoot, "GitPick");
	cRepository.Init(szRoot.Text());
	CommitTestGitFile(szRoot.Text(), "Main.cpp", "a\nb\nc\n", "First");
	AssertTrue(RunTestGit(szRoot.Text(), "switch", "-q", "-c", "topic", NULL));
	CommitTestGitFile(szRoot.Text(), "Topic.cpp", "topic\n", "Topic");
	CommitTestGitFile(szRoot.Text(), "Main.cpp", "A\nb\nc\n", "Change A");
	AssertTrue(RunTestGit(szRoot.Text(), "switch", "-q", "master", NULL));

	AssertGitPick("picked", &cRepository, "topic~1", false);
	AssertTestGitFile("topic\n", szRoot.Text(), "Topic.cpp");
	AssertGitOutput("Topic\nFirst\n", szRoot.Text(), "log", "--format=%s", "HEAD");

	//Again there is nothing to do, and nothing is left under way.
	AssertGitPick("empty", &cRepository, "topic~1", false);
	AssertInt(GOP_None, cRepository.GetOperation());
	AssertGitOutput("Topic\nFirst\n", szRoot.Text(), "log", "--format=%s", "HEAD");

	//Over an uncommitted change to the file: refused, on the disk or staged, then smart.
	WriteTestGitFile(szRoot.Text(), "Main.cpp", "a\nb\nmine\n");
	AssertGitPick("local changes", &cRepository, "topic", false);
	AssertTrue(RunTestGit(szRoot.Text(), "add", "Main.cpp", NULL));
	AssertGitPick("local changes", &cRepository, "topic", false);
	AssertGitPick("picked", &cRepository, "topic", false, true);
	AssertTestGitFile("A\nb\nmine\n", szRoot.Text(), "Main.cpp");
	AssertTrue(RunTestGit(szRoot.Text(), "reset", "-q", "--hard", NULL));

	//Reverted, and reverted again.
	AssertGitPick("picked", &cRepository, "HEAD", true);
	AssertTestGitFile("a\nb\nc\n", szRoot.Text(), "Main.cpp");
	AssertGitOutput("Revert \"Change A\"\nChange A\nTopic\nFirst\n", szRoot.Text(), "log", "--format=%s", "HEAD");
	AssertGitPick("empty", &cRepository, "HEAD~1", true);
	AssertInt(GOP_None, cRepository.GetOperation());

	CommitTestGitFile(szRoot.Text(), "Main.cpp", "other\n", "Other");
	AssertGitPick("stopped", &cRepository, "topic", false);
	AssertInt(GOP_CherryPick, cRepository.GetOperation());
	AssertTrue(RunTestGit(szRoot.Text(), "cherry-pick", "--abort", NULL));
	AssertGitPick("failed", &cRepository, "nothing", false);
	cRepository.Kill();
	RemoveTestGitFolder(&szRoot);
}


static void AssertGitReword(bool bExpected, CGitRepository* pcRepository, const char* szRevision, const char* szMessage)
{
	CGitRewordTask	cTask;
	CChars			szHash;

	szHash.Init();
	AssertTrue(ReadGitRevision(pcRepository->GetRoot(), szRevision, &szHash));
	cTask.Init(pcRepository, szHash.Text(), szMessage);
	AssertBool(bExpected, cTask.Run());
	AssertFalse(cTask.StoppedOnConflicts());
	cTask.Kill();
	szHash.Kill();
	AssertTrue(pcRepository->ReadStatus());
	AssertInt(GOP_None, pcRepository->GetOperation());
}


//////////////////////////////////////////////////////////////////////////
//
// An earlier commit's message, the first's too, with uncommitted changes
// that stay; those after it keep theirs, their authors and their files.
//
//////////////////////////////////////////////////////////////////////////
void TestGitRewriteReword(void)
{
	CGitRepository	cRepository;
	CChars			szRoot;
	CChars			sz;

	szRoot.Init();
	MakeTestGitRepository(&szRoot, "Git'Reword");
	cRepository.Init(szRoot.Text());
	CommitTestGitFile(szRoot.Text(), "Main.cpp", "a\n", "First");
	CommitTestGitFile(szRoot.Text(), "Main.cpp", "b\n", "Second");
	AssertTrue(RunTestGit(szRoot.Text(), "commit", "-q", "--allow-empty", "--author=Bob <bob@example.com>", "-m", "Empty", NULL));
	CommitTestGitFile(szRoot.Text(), "Main.cpp", "c\n", "Fourth");
	WriteTestGitFile(szRoot.Text(), "Main.cpp", "c\nmine\n");
	AssertTrue(cRepository.ReadStatus());

	AssertGitReword(true, &cRepository, "HEAD~2", "It's \"second\"\n\n# Not a comment\nMore.");
	AssertGitOutput("Test: Fourth\nBob: Empty\nTest: It's \"second\"\nTest: First\n", szRoot.Text(), "log", "--format=%an: %s", "HEAD");
	sz.Init();
	AssertTrue(ReadGitMessage(&cRepository, "HEAD~2", &sz));
	AssertString("It's \"second\"\n\n# Not a comment\nMore.", sz.Text());
	AssertTestGitFile("c\nmine\n", szRoot.Text(), "Main.cpp");
	AssertGitOutput("b\n", szRoot.Text(), "show", "HEAD~2:Main.cpp", "--");
	AssertString("master", cRepository.GetStatus()->GetBranch());

	AssertGitReword(true, &cRepository, "HEAD~3", "The first");
	AssertGitReword(true, &cRepository, "HEAD~1", "Still empty");
	AssertGitOutput("Fourth\nStill empty\nIt's \"second\"\nThe first\n", szRoot.Text(), "log", "--format=%s", "HEAD");
	AssertGitOutput("", szRoot.Text(), "stash", "list", "--");

	//What is on the branch, and what has a merge after it.
	AssertTrue(IsGitAncestor(&cRepository, "HEAD~2", "HEAD"));
	AssertTrue(IsGitAncestor(&cRepository, "HEAD", "HEAD"));
	AssertFalse(IsGitAncestor(&cRepository, "HEAD", "HEAD~2"));
	AssertFalse(HasGitMergesAfter(&cRepository, "HEAD~3"));
	AssertTrue(RunTestGit(szRoot.Text(), "reset", "-q", "--hard", NULL));
	AssertTrue(RunTestGit(szRoot.Text(), "switch", "-q", "-c", "topic", "HEAD~1", NULL));
	CommitTestGitFile(szRoot.Text(), "Topic.cpp", "t\n", "Topic");
	AssertTrue(RunTestGit(szRoot.Text(), "switch", "-q", "master", NULL));
	AssertTrue(RunTestGit(szRoot.Text(), "merge", "-q", "-m", "Merge", "topic", NULL));
	AssertTrue(HasGitMergesAfter(&cRepository, "HEAD"));
	AssertTrue(HasGitMergesAfter(&cRepository, "HEAD~1"));
	CommitTestGitFile(szRoot.Text(), "Main.cpp", "d\n", "Last");
	AssertFalse(HasGitMergesAfter(&cRepository, "HEAD"));
	AssertTrue(HasGitMergesAfter(&cRepository, "HEAD~3"));
	sz.Kill();
	cRepository.Kill();
	RemoveTestGitFolder(&szRoot);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestGitRewrite(void)
{
	BeginTests();

	TestGitRewritePick();
	TestGitRewriteReword();

	TestStatistics();
}

