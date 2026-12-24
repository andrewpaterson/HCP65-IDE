#include "BaseLib/FileUtil.h"
#include "GitLib/GitBranches.h"
#include "GitLib/GitConflicts.h"
#include "TestLib/Assert.h"
#include "TestGitFixture.h"


//////////////////////////////////////////////////////////////////////////
//
// The repository's branches, "*main>origin/main+1-2" each: the one checked
// out, what it follows, how far ahead and behind it is.  Then the recent
// ones.
//
//////////////////////////////////////////////////////////////////////////
static void AssertGitBranches(const char* szExpected, const char* szRecent, CGitRepository* pcRepository)
{
	CGitBranches	cBranches;
	SGitBranch*		psBranch;
	CChars			sz;
	size			i;

	cBranches.Init();
	AssertTrue(cBranches.Read(pcRepository));
	sz.Init();
	for (i = 0; i < cBranches.NumBranches(); i++)
	{
		psBranch = cBranches.GetBranch(i);
		sz.Append((i > 0) ? " " : "")->Append(psBranch->bCurrent ? "*" : "")->Append(psBranch->bRemote ? "remote:" : "")->Append(psBranch->szName);
		if (!psBranch->szUpstream.Empty())
		{
			sz.Append('>')->Append(psBranch->szUpstream);
		}
		if (psBranch->bUpstreamGone)
		{
			sz.Append("(gone)");
		}
		if (psBranch->iAhead || psBranch->iBehind)
		{
			sz.Append('+')->Append(psBranch->iAhead)->Append('-')->Append(psBranch->iBehind);
		}
	}
	AssertString(szExpected, sz.Text());
	sz.Clear();
	cBranches.GetRecent()->Join(&sz, " ");
	AssertString(szRecent, sz.Text());
	sz.Kill();
	cBranches.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// One git command of up to four arguments: whether it did.
//
//////////////////////////////////////////////////////////////////////////
static bool RunTestGitCommand(CGitRepository* pcRepository, bool bUnmerged, const char* sz1, const char* sz2, const char* sz3 = NULL, const char* sz4 = NULL)
{
	const char*		aszArguments[] = { sz1, sz2, sz3, sz4 };
	CGitCommandTask	cTask;
	size			i;
	bool			bResult;

	cTask.Init(pcRepository, "Branch");
	for (i = 0; (i < 4) && aszArguments[i]; i++)
	{
		cTask.AddArgument(aszArguments[i]);
	}
	bResult = cTask.Run();
	AssertBool(bUnmerged, cTask.IsUnmerged());
	cTask.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Local and remote branches, with what they follow and how far they have
// gone from it, one whose upstream was deleted, and the recent ones.
// Then branches made, renamed and deleted.
//
//////////////////////////////////////////////////////////////////////////
void TestGitBranchesRead(void)
{
	CGitRepository	cRepository;
	CChars			szRoot;
	CChars			szOther;

	szRoot.Init();
	szOther.Init();
	MakeTestGitRemote(&szRoot, &szOther, "GitBranches");
	cRepository.Init(szRoot.Text());
	AssertGitBranches("*master>origin/master remote:origin/master", "", &cRepository);

	//The remote has two commits this hasn't, and this one that it hasn't.
	CommitTestGitFile(szOther.Text(), "Main.cpp", "a\nb\nc\nd\n", "Second");
	CommitTestGitFile(szOther.Text(), "Main.cpp", "a\nb\nc\nd\ne\n", "Third");
	AssertTrue(RunTestGit(szOther.Text(), "push", "-q", "origin", "master", "master:topic", "master:gone", NULL));
	CommitTestGitFile(szRoot.Text(), "Other.cpp", "x\n", "Mine");
	AssertTrue(RunTestGit(szRoot.Text(), "fetch", "-q", "origin", NULL));
	AssertTrue(RunTestGit(szRoot.Text(), "remote", "set-head", "origin", "master", NULL));
	AssertTrue(RunTestGit(szRoot.Text(), "switch", "-q", "gone", NULL));
	AssertTrue(RunTestGit(szRoot.Text(), "switch", "-q", "-c", "feature/a b", "master", NULL) == false);
	AssertTrue(RunTestGit(szRoot.Text(), "switch", "-q", "-c", "feature/ab", "--no-track", "master", NULL));
	AssertTrue(RunTestGit(szRoot.Text(), "switch", "-q", "--detach", "HEAD~1", NULL));
	AssertTrue(RunTestGit(szRoot.Text(), "switch", "-q", "master", NULL));
	AssertTrue(RunTestGit(szOther.Text(), "push", "-q", "origin", ":gone", NULL));
	AssertTrue(RunTestGit(szRoot.Text(), "fetch", "-q", "--prune", "origin", NULL));
	AssertGitBranches("feature/ab gone>origin/gone(gone) *master>origin/master+1-2 remote:origin/master remote:origin/topic", "feature/ab gone", &cRepository);

	//Made, renamed and deleted: one with commits no other has isn't until it is forced.
	AssertTrue(RunTestGitCommand(&cRepository, false, "branch", "--no-track", "new", "origin/topic"));
	AssertTrue(RunTestGitCommand(&cRepository, false, "branch", "--move", "feature/ab", "feature/c"));
	AssertFalse(RunTestGitCommand(&cRepository, false, "branch", "--move", "feature/c", "new"));
	AssertFalse(RunTestGitCommand(&cRepository, true, "branch", "--delete", "new"));
	AssertTrue(RunTestGitCommand(&cRepository, false, "branch", "--delete", "--force", "new"));
	AssertTrue(RunTestGitCommand(&cRepository, false, "branch", "--delete", "feature/c"));
	AssertFalse(RunTestGitCommand(&cRepository, false, "branch", "--delete", "feature/c"));
	AssertGitBranches("gone>origin/gone(gone) *master>origin/master+1-2 remote:origin/master remote:origin/topic", "gone", &cRepository);
	cRepository.Kill();
	RemoveTestGitFolder(&szOther);
	RemoveTestGitFolder(&szRoot);
}


//////////////////////////////////////////////////////////////////////////
//
// A work tree task run: "done", "stopped" with conflicts, or "refused" for
// the files in the way (or "failed" for something else).
//
//////////////////////////////////////////////////////////////////////////
static void AssertWorkTree(const char* szExpected, CGitRepository* pcRepository, bool bSmart, const char* sz1, const char* sz2, const char* sz3 = NULL)
{
	CGitWorkTreeTask	cTask;
	CChars				sz;
	bool				bResult;

	cTask.Init(pcRepository, "Checkout");
	cTask.AddArgument(sz1);
	cTask.AddArgument(sz2);
	if (sz3)
	{
		cTask.AddArgument(sz3);
	}
	if (bSmart)
	{
		cTask.SetSmart("a test");
	}
	bResult = cTask.Run();
	sz.Init(cTask.StoppedOnConflicts() ? "stopped" : "done");
	AssertBool(bResult, cTask.GetErrors()[0] == '\0');
	if (!bResult)
	{
		sz.Set((cTask.GetRefusal() == GRF_LocalChanges) ? "local: " : ((cTask.GetRefusal() == GRF_Untracked) ? "untracked: " : "failed"));
		cTask.GetInTheWay()->Join(&sz, ",");
	}
	AssertString(szExpected, sz.Text());
	sz.Kill();
	cTask.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A checkout over uncommitted changes: refused, smart (the changes come
// too, or conflict), and by force; one over an untracked file, which a
// stash doesn't help.  Then a smart merge that conflicts, whose changes
// wait for it.
//
//////////////////////////////////////////////////////////////////////////
void TestGitBranchesCheckout(void)
{
	CGitRepository		cRepository;
	CGitSavedStash		cStash;
	CGitOperationTask	cAbort;
	CGitUnstashTask		cUnstash;
	CChars				szRoot;

	szRoot.Init();
	MakeTestGitRepository(&szRoot, "GitCheckout");
	WriteTestGitFile(szRoot.Text(), "Long name.txt", "1\n2\n3\n4\n5\n6\n7\n8\n9\n");
	CommitTestGitFile(szRoot.Text(), "Main.cpp", "a\nb\nc\n", "First");
	AssertTrue(RunTestGit(szRoot.Text(), "switch", "-q", "-c", "other", NULL));
	WriteTestGitFile(szRoot.Text(), "Long name.txt", "one\n2\n3\n4\n5\n6\n7\n8\n9\n");
	WriteTestGitFile(szRoot.Text(), "New.txt", "other's\n");
	CommitTestGitFile(szRoot.Text(), "Main.cpp", "a\nother\nc\n", "Other");
	AssertTrue(RunTestGit(szRoot.Text(), "switch", "-q", "master", NULL));
	cRepository.Init(szRoot.Text());
	AssertTrue(cRepository.ReadStatus());
	cStash.Init(&cRepository);

	AssertWorkTree("failed", &cRepository, false, "switch", "none");
	AssertWorkTree("done", &cRepository, false, "switch", "other");
	AssertWorkTree("done", &cRepository, false, "switch", "master");

	//The end of a file the other changed the start of: smart brings it along.
	WriteTestGitFile(szRoot.Text(), "Long name.txt", "1\n2\n3\n4\n5\n6\n7\n8\nnine\n");
	AssertWorkTree("local: Long name.txt", &cRepository, false, "switch", "other");
	AssertWorkTree("done", &cRepository, true, "switch", "other");
	AssertTestGitFile("one\n2\n3\n4\n5\n6\n7\n8\nnine\n", szRoot.Text(), "Long name.txt");
	AssertFalse(cStash.Read());

	//Refused after the stash: the changes are put back where they were.
	AssertWorkTree("failed", &cRepository, true, "switch", "none");
	AssertTestGitFile("one\n2\n3\n4\n5\n6\n7\n8\nnine\n", szRoot.Text(), "Long name.txt");
	AssertFalse(cStash.Read());

	//By force they are lost.
	AssertWorkTree("done", &cRepository, false, "switch", "--discard-changes", "master");
	AssertTestGitFile("1\n2\n3\n4\n5\n6\n7\n8\n9\n", szRoot.Text(), "Long name.txt");

	//The same line: the checkout is made and the changes conflict.
	WriteTestGitFile(szRoot.Text(), "Main.cpp", "a\nmine\nc\n");
	AssertWorkTree("stopped", &cRepository, true, "switch", "other");
	AssertTrue(cStash.Read());
	AssertInt(GSS_Applied, cStash.GetState());
	AssertTrue(RunTestGit(szRoot.Text(), "reset", "-q", "--hard", NULL));
	AssertTrue(RunTestGit(szRoot.Text(), "stash", "drop", "-q", NULL));
	AssertTrue(RunTestGit(szRoot.Text(), "switch", "-q", "master", NULL));
	cStash.Forget();

	//An untracked file in the way, smart or not.
	WriteTestGitFile(szRoot.Text(), "New.txt", "mine\n");
	AssertWorkTree("untracked: New.txt", &cRepository, false, "switch", "other");
	AssertWorkTree("untracked: New.txt", &cRepository, true, "switch", "other");
	AssertTrue(RunTestGit(szRoot.Text(), "clean", "-q", "-f", NULL));

	//A smart merge stops with conflicts: the changes wait, and are put back once it is abandoned.
	CommitTestGitFile(szRoot.Text(), "Main.cpp", "a\nmaster\nc\n", "Master");
	WriteTestGitFile(szRoot.Text(), "Long name.txt", "1\n2\n3\n4\n5\n6\n7\n8\nnine\n");
	AssertWorkTree("local: Long name.txt", &cRepository, false, "merge", "other");
	AssertWorkTree("stopped", &cRepository, true, "merge", "other");
	AssertTrue(cStash.Read());
	AssertInt(GSS_Waiting, cStash.GetState());
	AssertTrue(cRepository.ReadStatus());
	AssertInt(GOP_Merge, cRepository.GetOperation());
	cAbort.Init(&cRepository, true);
	AssertTrue(cAbort.Run());
	cAbort.Kill();
	cUnstash.Init(&cRepository);
	AssertTrue(cUnstash.Run());
	cUnstash.Kill();
	AssertTestGitFile("1\n2\n3\n4\n5\n6\n7\n8\nnine\n", szRoot.Text(), "Long name.txt");
	AssertFalse(cStash.Read());
	cStash.Kill();
	cRepository.Kill();
	RemoveTestGitFolder(&szRoot);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestGitBranchesNames(void)
{
	CGitRepository	cRepository;
	CChars			szRoot;

	szRoot.Init();
	MakeTestGitRepository(&szRoot, "GitBranchNames");
	cRepository.Init(szRoot.Text());
	AssertTrue(IsGitBranchName(&cRepository, "feature/x"));
	AssertFalse(IsGitBranchName(&cRepository, ""));
	AssertFalse(IsGitBranchName(&cRepository, "a b"));
	AssertFalse(IsGitBranchName(&cRepository, "-x"));
	AssertFalse(IsGitBranchName(&cRepository, "a..b"));
	cRepository.Kill();
	RemoveTestGitFolder(&szRoot);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestGitBranches(void)
{
	BeginTests();

	TestGitBranchesRead();
	TestGitBranchesCheckout();
	TestGitBranchesNames();

	TestStatistics();
}

