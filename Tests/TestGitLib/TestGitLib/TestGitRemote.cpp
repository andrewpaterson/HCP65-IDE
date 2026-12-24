#include <string.h>
#include "GitLib/GitConflicts.h"
#include "GitLib/GitLog.h"
#include "GitLib/GitRemote.h"
#include "TestLib/Assert.h"
#include "TestGitFixture.h"


//////////////////////////////////////////////////////////////////////////
//
// The branch's state, "master +1 -2": how far ahead and behind it is.
//
//////////////////////////////////////////////////////////////////////////
static void AssertGitAhead(const char* szExpected, CGitRepository* pcRepository)
{
	CChars	sz;

	AssertTrue(pcRepository->ReadStatus());
	sz.Init(pcRepository->GetStatus()->GetBranch());
	sz.Append(" +")->Append(pcRepository->GetStatus()->GetAhead())->Append(" -")->Append(pcRepository->GetStatus()->GetBehind());
	AssertString(szExpected, sz.Text());
	sz.Kill();
}


static void AssertGitLogSubjects(const char* szExpected, const char* szRoot, const char* szRevision)
{
	CChars	sz;

	sz.Init();
	AssertTrue(ReadTestGit(&sz, szRoot, "log", "--format=%s", szRevision, NULL));
	AssertString(szExpected, sz.Text());
	sz.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The remotes, an upstream's name taken apart, and a fetch: what the
// remote has is known, and a branch it hasn't any more is forgotten.
// Fetching from a remote that isn't there fails.
//
//////////////////////////////////////////////////////////////////////////
void TestGitRemoteFetch(void)
{
	CGitRepository	cRepository;
	CGitFetchTask	cFetch;
	CArrayChars		aszRemotes;
	CChars			szRoot;
	CChars			szOther;
	CChars			szRemote;
	CChars			szBranch;
	CChars			sz;

	szRoot.Init();
	szOther.Init();
	MakeTestGitRemote(&szRoot, &szOther, "GitFetch");
	cRepository.Init(szRoot.Text());
	AssertGitAhead("master +0 -0", &cRepository);
	aszRemotes.Init();
	AssertTrue(ReadGitRemotes(&cRepository, &aszRemotes));
	AssertSize(1, aszRemotes.NumElements());

	CommitTestGitFile(szOther.Text(), "Main.cpp", "a\nb\nc\nd\n", "Second");
	AssertTrue(RunTestGit(szOther.Text(), "push", "-q", "origin", "master", "master:gone", NULL));
	cFetch.Init(&cRepository);
	AssertTrue(cFetch.CanCancel());
	AssertTrue(cFetch.Run());
	cFetch.Kill();
	AssertGitAhead("master +0 -1", &cRepository);
	AssertTrue(RunTestGit(szRoot.Text(), "rev-parse", "-q", "--verify", "origin/gone", NULL));
	AssertTrue(RunTestGit(szOther.Text(), "push", "-q", "origin", ":gone", NULL));
	cFetch.Init(&cRepository);
	AssertTrue(cFetch.Run());
	cFetch.Kill();
	AssertFalse(RunTestGit(szRoot.Text(), "rev-parse", "-q", "--verify", "origin/gone", NULL));

	//Remotes by name, one whose name has another's at its start and a '/'.
	AssertTrue(RunTestGit(szRoot.Text(), "remote", "add", "alice/work", "/none", NULL));
	aszRemotes.ReInit();
	AssertTrue(ReadGitRemotes(&cRepository, &aszRemotes));
	sz.Init();
	aszRemotes.Join(&sz, " ");
	AssertString("origin alice/work", sz.Text());
	szRemote.Init();
	szBranch.Init();
	AssertTrue(SplitGitUpstream(&cRepository, "alice/work/feature/x", &szRemote, &szBranch));
	AssertString("alice/work", szRemote.Text());
	AssertString("feature/x", szBranch.Text());
	AssertTrue(SplitGitUpstream(&cRepository, "origin/master", &szRemote, &szBranch));
	AssertString("origin", szRemote.Text());
	AssertFalse(SplitGitUpstream(&cRepository, "master", &szRemote, &szBranch));
	szBranch.Kill();
	szRemote.Kill();

	cFetch.Init(&cRepository);
	AssertFalse(cFetch.Run());
	AssertTrue(strlen(cFetch.GetErrors()) > 0);
	cFetch.Kill();
	sz.Kill();
	aszRemotes.Kill();
	cRepository.Kill();
	RemoveTestGitFolder(&szOther);
	RemoveTestGitFolder(&szRoot);
}


static bool PushTestGit(CGitRepository* pcRepository, const char* szBranch, const char* szTo, bool bUpstream, bool bForce, EGitRejection eRejection)
{
	CGitPushTask	cTask;
	bool			bResult;

	cTask.Init(pcRepository, "origin", szBranch, szTo);
	if (bUpstream)
	{
		cTask.SetUpstream();
	}
	if (bForce)
	{
		cTask.SetForce();
	}
	bResult = cTask.Run();
	AssertInt(eRejection, cTask.GetRejection());
	cTask.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Commits not pushed yet are listed, then pushed; a new branch is given an
// upstream; one the remote is ahead of is rejected, and by force isn't
// unless there is something there that hasn't been seen.
//
//////////////////////////////////////////////////////////////////////////
void TestGitRemotePush(void)
{
	CGitRepository	cRepository;
	CGitLog			cLog;
	SGitLogFilter	sFilter;
	CChars			szRoot;
	CChars			szOther;

	szRoot.Init();
	szOther.Init();
	MakeTestGitRemote(&szRoot, &szOther, "GitPush");
	cRepository.Init(szRoot.Text());
	CommitTestGitFile(szRoot.Text(), "New.cpp", "x\n", "Mine");
	CommitTestGitFile(szRoot.Text(), "New.cpp", "y\n", "Mine too");
	AssertGitAhead("master +2 -0", &cRepository);
	cLog.Init();
	sFilter.Init();
	sFilter.szBranch.Set("master");
	sFilter.szNotIn.Set("origin/master");
	AssertTrue(cLog.Run(szRoot.Text(), &sFilter));
	AssertSize(2, cLog.NumCommits());
	AssertString("Mine too", cLog.GetCommit(0)->szSubject.Text());
	sFilter.szNotIn.Set("--remotes");
	AssertTrue(cLog.Run(szRoot.Text(), &sFilter));
	AssertSize(2, cLog.NumCommits());
	sFilter.Kill();
	cLog.Kill();
	AssertTrue(PushTestGit(&cRepository, "master", "master", false, false, GRJ_None));
	AssertGitAhead("master +0 -0", &cRepository);

	//A branch of its own, under another name, which it then follows.
	AssertTrue(RunTestGit(szRoot.Text(), "switch", "-q", "-c", "topic", NULL));
	AssertTrue(PushTestGit(&cRepository, "topic", "shared/topic", true, false, GRJ_None));
	AssertTrue(cRepository.ReadStatus());
	AssertString("origin/shared/topic", cRepository.GetStatus()->GetUpstream());
	AssertTrue(RunTestGit(szRoot.Text(), "switch", "-q", "master", NULL));

	//The remote is ahead: rejected, whether or not that has been fetched.
	AssertTrue(RunTestGit(szOther.Text(), "pull", "-q", "origin", "master", NULL));
	CommitTestGitFile(szOther.Text(), "Main.cpp", "other\n", "Theirs");
	AssertTrue(RunTestGit(szOther.Text(), "push", "-q", "origin", "master", NULL));
	CommitTestGitFile(szRoot.Text(), "New.cpp", "z\n", "Mine again");
	AssertFalse(PushTestGit(&cRepository, "master", "master", false, false, GRJ_Behind));
	AssertFalse(PushTestGit(&cRepository, "master", "master", false, true, GRJ_Other));
	AssertTrue(RunTestGit(szRoot.Text(), "fetch", "-q", NULL));
	AssertFalse(PushTestGit(&cRepository, "master", "master", false, false, GRJ_Behind));
	AssertTrue(PushTestGit(&cRepository, "master", "master", false, true, GRJ_None));
	AssertGitAhead("master +0 -0", &cRepository);
	AssertFalse(PushTestGit(&cRepository, "none", "none", false, false, GRJ_None));
	cRepository.Kill();
	RemoveTestGitFolder(&szOther);
	RemoveTestGitFolder(&szRoot);
}


//////////////////////////////////////////////////////////////////////////
//
// An update: "2 commits, 1 files", then " stopped" or " failed".
//
//////////////////////////////////////////////////////////////////////////
static void AssertGitUpdate(const char* szExpected, CGitRepository* pcRepository, EGitUpdate eUpdate, const char* szFrom = "origin/master")
{
	CGitUpdateTask	cTask;
	CChars			sz;
	bool			bResult;

	cTask.Init(pcRepository, "Update", "origin", szFrom, eUpdate);
	AssertTrue(cTask.CanCancel());
	bResult = cTask.Run();
	sz.Init();
	sz.Append((uint64)cTask.NumCommits())->Append(" commits, ")->Append((uint64)cTask.NumFiles())->Append(" files");
	sz.Append(cTask.StoppedOnConflicts() ? " stopped" : (bResult ? "" : " failed"));
	AssertString(szExpected, sz.Text());
	sz.Kill();
	cTask.Kill();
	AssertTrue(pcRepository->ReadStatus());
}


//////////////////////////////////////////////////////////////////////////
//
// The remote's commits merged and rebased onto, over uncommitted changes
// that are brought along; only fast forward; and a merge that conflicts,
// whose changes wait.
//
//////////////////////////////////////////////////////////////////////////
void TestGitRemoteUpdate(void)
{
	CGitRepository	cRepository;
	CGitSavedStash	cStash;
	CChars			szRoot;
	CChars			szOther;

	szRoot.Init();
	szOther.Init();
	MakeTestGitRemote(&szRoot, &szOther, "GitUpdate");
	cRepository.Init(szRoot.Text());
	cStash.Init(&cRepository);
	AssertTrue(cRepository.ReadStatus());
	WriteTestGitFile(szRoot.Text(), "Main.cpp", "a\nb\nc\nmine\n");
	AssertGitUpdate("0 commits, 0 files", &cRepository, GUP_Merge);

	//Fast forward, the uncommitted change kept.
	CommitTestGitFile(szOther.Text(), "Main.cpp", "A\nb\nc\n", "Second");
	CommitTestGitFile(szOther.Text(), "Two.cpp", "2\n", "Third");
	AssertTrue(RunTestGit(szOther.Text(), "push", "-q", "origin", "master", NULL));
	AssertGitUpdate("2 commits, 2 files", &cRepository, GUP_FastForward);
	AssertTestGitFile("A\nb\nc\nmine\n", szRoot.Text(), "Main.cpp");
	AssertFalse(cStash.Read());
	AssertGitAhead("master +0 -0", &cRepository);

	//Each has a commit: not by fast forward; rebased, its own is on top.
	AssertTrue(RunTestGit(szRoot.Text(), "commit", "-q", "-a", "-m", "Mine", NULL));
	CommitTestGitFile(szOther.Text(), "Two.cpp", "3\n", "Fourth");
	AssertTrue(RunTestGit(szOther.Text(), "push", "-q", "origin", "master", NULL));
	AssertGitUpdate("1 commits, 1 files failed", &cRepository, GUP_FastForward);
	AssertGitUpdate("1 commits, 1 files", &cRepository, GUP_Rebase);
	AssertGitLogSubjects("Mine\nFourth\nThird\nSecond\nFirst\n", szRoot.Text(), "HEAD");

	//Merged, with a commit that says so.
	CommitTestGitFile(szOther.Text(), "Two.cpp", "4\n", "Fifth");
	AssertTrue(RunTestGit(szOther.Text(), "push", "-q", "origin", "master", NULL));
	AssertGitUpdate("1 commits, 1 files", &cRepository, GUP_Merge);
	AssertGitAhead("master +2 -0", &cRepository);

	//In conflict: the uncommitted change waits.
	CommitTestGitFile(szOther.Text(), "Main.cpp", "A\nb\nc\ntheirs\n", "Sixth");
	AssertTrue(RunTestGit(szOther.Text(), "push", "-q", "origin", "master", NULL));
	WriteTestGitFile(szRoot.Text(), "Two.cpp", "4\nmine\n");
	AssertGitUpdate("1 commits, 1 files stopped", &cRepository, GUP_Merge);
	AssertInt(GOP_Merge, cRepository.GetOperation());
	AssertTrue(cStash.Read());
	AssertInt(GSS_Waiting, cStash.GetState());

	//From a branch, and a remote, that aren't there.
	AssertTrue(RunTestGit(szRoot.Text(), "merge", "--abort", NULL));
	cStash.Forget();
	AssertGitUpdate("0 commits, 0 files failed", &cRepository, GUP_Merge, "origin/none");
	cStash.Kill();
	cRepository.Kill();
	RemoveTestGitFolder(&szOther);
	RemoveTestGitFolder(&szRoot);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestGitRemote(void)
{
	BeginTests();

	TestGitRemoteFetch();
	TestGitRemotePush();
	TestGitRemoteUpdate();

	TestStatistics();
}

