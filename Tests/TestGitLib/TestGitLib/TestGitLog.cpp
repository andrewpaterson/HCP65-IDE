#include <string.h>
#include "BaseLib/FileUtil.h"
#include "GitLib/GitBlame.h"
#include "GitLib/GitLog.h"
#include "TestLib/Assert.h"
#include "TestGitFixture.h"


//////////////////////////////////////////////////////////////////////////
//
// A file written and committed by szAuthor at szDate, given to git as
// both of its times.
//
//////////////////////////////////////////////////////////////////////////
static void CommitTestGitAt(const char* szRepository, const char* szName, const char* szText, const char* szMessage, const char* szAuthor, const char* szDate)
{
	CGitCommand	cCommand;
	CArrayChars	aszArguments;

	WriteTestGitFile(szRepository, szName, szText);
	AssertTrue(RunTestGit(szRepository, "add", "-A", NULL));
	aszArguments.Init();
	aszArguments.Add("commit");
	aszArguments.Add("-q");
	aszArguments.Add("-m");
	aszArguments.Add(szMessage);
	cCommand.Init();
	cCommand.SetEnvironment("GIT_AUTHOR_NAME", szAuthor);
	cCommand.SetEnvironment("GIT_AUTHOR_DATE", szDate);
	cCommand.SetEnvironment("GIT_COMMITTER_DATE", szDate);
	AssertTrue(cCommand.Run(szRepository, &aszArguments));
	cCommand.Kill();
	aszArguments.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The subjects of the commits a filter passes, "Third|Second|".
//
//////////////////////////////////////////////////////////////////////////
static void AssertTestGitLog(const char* szExpected, const char* szRepository, SGitLogFilter* psFilter)
{
	CGitLog	cLog;
	CChars	sz;
	size	i;

	cLog.Init();
	AssertTrue(cLog.Run(szRepository, psFilter));
	sz.Init();
	for (i = 0; i < cLog.NumCommits(); i++)
	{
		sz.Append(cLog.GetCommit(i)->szSubject)->Append('|');
	}
	AssertString(szExpected, sz.Text());
	sz.Kill();
	cLog.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A history with a merge and a tag, the merged branch's commit dated
// before the one it was made from (its clock was wrong): newest first, but
// none before one made from it.  Each commit's parents, author, time and
// names are read, and each filter passes what it should.
//
//////////////////////////////////////////////////////////////////////////
void TestGitLogFilters(void)
{
	CGitLog			cLog;
	SGitLogFilter	sFilter;
	SGitLogFilter	sOther;
	SGitLogCommit*	psCommit;
	CFileUtil		cFileUtil;
	CChars			szRoot;
	CChars			sz;

	szRoot.Init();
	sz.Init();
	MakeTestGitRepository(&szRoot, "GitLog");

	//No commits: none, and no failure.
	sFilter.Init();
	AssertTrue(sFilter.IsWholeHistory());
	AssertTestGitLog("", szRoot.Text(), &sFilter);

	CommitTestGitAt(szRoot.Text(), "A.cpp", "a\n", "First", "Ann", "2026-01-02T10:00:00+0200");
	AssertTrue(RunTestGit(szRoot.Text(), "checkout", "-q", "-b", "topic", NULL));
	CommitTestGitAt(szRoot.Text(), "B.cpp", "b\n", "Early [clock]\n\nBody text.", "Bo", "2025-06-01T10:00:00-0330");
	AssertTrue(RunTestGit(szRoot.Text(), "checkout", "-q", "master", NULL));
	cFileUtil.MakeDir(TestGitPath(&sz, szRoot.Text(), "Sub"));
	CommitTestGitAt(szRoot.Text(), "Sub/C.cpp", "c\n", "Third", "Ann", "2026-02-02T10:00:00+0200");
	AssertTrue(RunTestGit(szRoot.Text(), "tag", "v1", NULL));
	AssertTrue(RunTestGit(szRoot.Text(), "merge", "-q", "-m", "Merged", "topic", NULL));
	WriteTestGitFile(szRoot.Text(), "A.cpp", "stashed\n");
	AssertTrue(RunTestGit(szRoot.Text(), "stash", "-q", NULL));

	cLog.Init();
	AssertTrue(cLog.Run(szRoot.Text(), &sFilter));
	AssertFalse(cLog.IsRunning());
	AssertFalse(cLog.IsLimited());
	AssertSize(4, cLog.NumCommits());
	psCommit = cLog.GetCommit(0);
	AssertString("Merged", psCommit->szSubject.Text());
	AssertSize(81, psCommit->szParents.Length());
	AssertString("HEAD -> refs/heads/master", psCommit->szRefs.Text());
	psCommit = cLog.GetCommit(1);
	AssertString("Third", psCommit->szSubject.Text());
	AssertString("tag: refs/tags/v1", psCommit->szRefs.Text());
	AssertString("Ann", psCommit->szAuthor.Text());
	AssertString("test@example.com", psCommit->szAuthorMail.Text());
	AssertInt(120, psCommit->iZone);
	FormatGitDate(psCommit->iTime, psCommit->iZone, true, &sz);
	AssertTrue(sz.EndsWith("2026-02-02 10:00"));
	psCommit = cLog.GetCommit(2);
	AssertString("Early [clock]", psCommit->szSubject.Text());
	AssertInt(-210, psCommit->iZone);
	AssertString("First", cLog.GetCommit(3)->szSubject.Text());
	AssertString("", cLog.GetCommit(3)->szParents.Text());
	AssertString(cLog.GetCommit(3)->szHash.Text(), psCommit->szParents.Text());
	AssertNull(cLog.GetCommit(4));
	sz.Clear();
	sz.Append(psCommit->szHash.Text(), 9);
	AssertSize(2, cLog.FindCommit(sz.Text()));
	AssertSize(MAX_SIZE, cLog.FindCommit("no"));

	//By its hash, whatever its message is.
	sFilter.szText.Set(sz.Text());
	AssertTestGitLog("Early [clock]|", szRoot.Text(), &sFilter);
	sFilter.szText.Set("0123456789");
	AssertTestGitLog("", szRoot.Text(), &sFilter);
	cLog.Kill();

	//By text: as it is, its case not counted; in the body too; as a regular expression; its case counted.
	sFilter.szText.Set("[CLOCK]");
	AssertFalse(sFilter.IsWholeHistory());
	AssertTestGitLog("Early [clock]|", szRoot.Text(), &sFilter);
	sFilter.bMatchCase = true;
	AssertTestGitLog("", szRoot.Text(), &sFilter);
	sFilter.szText.Set("^(First|Body)");
	sFilter.bRegex = true;
	AssertTestGitLog("Early [clock]|First|", szRoot.Text(), &sFilter);
	sFilter.Kill();

	//By author, date, branch and path.
	sFilter.Init();
	sFilter.szAuthor.Set("ann");
	AssertTestGitLog("Third|First|", szRoot.Text(), &sFilter);
	sFilter.szSince.Set("2026-02-01");
	AssertTestGitLog("Third|", szRoot.Text(), &sFilter);
	sFilter.szSince.Set("");
	sFilter.szUntil.Set("2026-02-01");
	AssertTestGitLog("First|", szRoot.Text(), &sFilter);
	sFilter.Kill();
	sFilter.Init();
	sFilter.szBranch.Set("topic");
	AssertTrue(sFilter.IsWholeHistory());
	AssertTestGitLog("Early [clock]|First|", szRoot.Text(), &sFilter);
	sFilter.szBranch.Set("");
	sFilter.aszPaths.Add("Sub");
	AssertTestGitLog("Third|", szRoot.Text(), &sFilter);

	//A filter copied is the same until it is changed.
	sOther.Init();
	AssertFalse(sOther.Equals(&sFilter));
	sOther.Copy(&sFilter);
	AssertTrue(sOther.Equals(&sFilter));
	sOther.aszPaths.Get(0)->Set("Sub/C.cpp");
	AssertFalse(sOther.Equals(&sFilter));
	sOther.Kill();
	sFilter.Kill();

	//A branch that isn't there fails and says so.
	sFilter.Init();
	sFilter.szBranch.Set("nowhere");
	cLog.Init();
	AssertFalse(cLog.Run(szRoot.Text(), &sFilter));
	AssertTrue(strstr(cLog.GetErrors(), "nowhere") != NULL);
	cLog.Kill();
	sFilter.Kill();
	sz.Kill();
	RemoveTestGitFolder(&szRoot);
}


//////////////////////////////////////////////////////////////////////////
//
// A file followed through its rename: each commit that changed it with its
// path there and in the commit before.
//
//////////////////////////////////////////////////////////////////////////
void TestGitLogFollow(void)
{
	CGitLog			cLog;
	SGitLogFilter	sFilter;
	CChars			szRoot;

	szRoot.Init();
	MakeTestGitRepository(&szRoot, "GitLogFollow");
	CommitTestGitFile(szRoot.Text(), "Old name.cpp", "a\nb\nc\nd\ne\n", "Made");
	CommitTestGitFile(szRoot.Text(), "Other.cpp", "x\n", "Other");
	AssertTrue(RunTestGit(szRoot.Text(), "mv", "Old name.cpp", "New.cpp", NULL));
	CommitTestGitFile(szRoot.Text(), "New.cpp", "a\nb\nc\nd\nE\n", "Renamed");
	CommitTestGitFile(szRoot.Text(), "New.cpp", "a\nb\nC\nd\nE\n", "Changed");

	sFilter.Init();
	sFilter.aszPaths.Add("New.cpp");
	sFilter.bFollow = true;
	cLog.Init();
	AssertTrue(cLog.Run(szRoot.Text(), &sFilter));
	AssertSize(3, cLog.NumCommits());
	AssertString("Changed", cLog.GetCommit(0)->szSubject.Text());
	AssertString("New.cpp", cLog.GetCommit(0)->szPath.Text());
	AssertString("New.cpp", cLog.GetCommit(0)->szPreviousPath.Text());
	AssertString("Renamed", cLog.GetCommit(1)->szSubject.Text());
	AssertString("New.cpp", cLog.GetCommit(1)->szPath.Text());
	AssertString("Old name.cpp", cLog.GetCommit(1)->szPreviousPath.Text());
	AssertString("Made", cLog.GetCommit(2)->szSubject.Text());
	AssertString("Old name.cpp", cLog.GetCommit(2)->szPath.Text());
	AssertString("", cLog.GetCommit(2)->szPreviousPath.Text());
	cLog.Kill();
	sFilter.Kill();
	RemoveTestGitFolder(&szRoot);
}


//////////////////////////////////////////////////////////////////////////
//
// A commit's details: its whole message, its files with what was done to
// each, and its branches.  A merge's files are what it brought in, and a
// first commit's all it has.
//
//////////////////////////////////////////////////////////////////////////
void TestGitLogDetails(void)
{
	CGitCommitDetails	cDetails;
	CFileUtil			cFileUtil;
	CChars				szRoot;
	CChars				sz;

	szRoot.Init();
	sz.Init();
	MakeTestGitRepository(&szRoot, "GitDetails");
	WriteTestGitFile(szRoot.Text(), "A.cpp", "a\nb\nc\nd\n");
	CommitTestGitFile(szRoot.Text(), "B.cpp", "b\n", "First");
	AssertTrue(RunTestGit(szRoot.Text(), "checkout", "-q", "-b", "topic", NULL));
	AssertTrue(RunTestGit(szRoot.Text(), "mv", "A.cpp", "Moved.cpp", NULL));
	cFileUtil.Delete(TestGitPath(&sz, szRoot.Text(), "B.cpp"));
	CommitTestGitFile(szRoot.Text(), "New.cpp", "n\n", "Second\n\nMore of it,\non two lines.\n");
	AssertTrue(RunTestGit(szRoot.Text(), "checkout", "-q", "master", NULL));
	CommitTestGitFile(szRoot.Text(), "Mine.cpp", "m\n", "Mine");
	AssertTrue(RunTestGit(szRoot.Text(), "merge", "-q", "-m", "Merged", "topic", NULL));

	cDetails.Init();
	AssertTrue(cDetails.Read(szRoot.Text(), "topic"));
	AssertString("Second\n\nMore of it,\non two lines.", cDetails.mszMessage.Text());
	AssertString("Test", cDetails.mszAuthor.Text());
	AssertString("test@example.com", cDetails.mszCommitterMail.Text());
	AssertString("refs/heads/topic", cDetails.mszRefs.Text());
	AssertSize(3, cDetails.mcChanges.NumChanges());
	AssertString("B.cpp", cDetails.mcChanges.GetChange(0)->szPath.Text());
	AssertInt(GFS_Deleted, cDetails.mcChanges.GetChange(0)->eState);
	AssertString("Moved.cpp", cDetails.mcChanges.GetChange(1)->szPath.Text());
	AssertInt(GFS_Renamed, cDetails.mcChanges.GetChange(1)->eState);
	AssertString("A.cpp", cDetails.mcChanges.GetChange(1)->szOriginalPath.Text());
	AssertInt(GFS_Added, cDetails.mcChanges.GetChange(2)->eState);
	AssertSize(2, cDetails.maszBranches.NumElements());
	AssertString("master", cDetails.maszBranches.GetText(0));
	AssertString("topic", cDetails.maszBranches.GetText(1));
	cDetails.GetFirstParent(&sz);
	AssertString(cDetails.mszParents.Text(), sz.Text());

	AssertTrue(cDetails.Read(szRoot.Text(), "HEAD"));
	AssertString("Merged", cDetails.mszMessage.Text());
	AssertSize(3, cDetails.mcChanges.NumChanges());
	AssertSize(MAX_SIZE, cDetails.mcChanges.FindChange("Mine.cpp"));
	cDetails.GetFirstParent(&sz);
	AssertSize(40, sz.Length());
	AssertSize(1, cDetails.maszBranches.NumElements());

	AssertTrue(cDetails.Read(szRoot.Text(), "HEAD^^"));
	AssertString("First", cDetails.mszMessage.Text());
	AssertSize(2, cDetails.mcChanges.NumChanges());
	AssertInt(GFS_Added, cDetails.mcChanges.GetChange(0)->eState);
	cDetails.GetFirstParent(&sz);
	AssertString("", sz.Text());

	AssertFalse(cDetails.Read(szRoot.Text(), "nowhere"));
	AssertString("", cDetails.mszMessage.Text());
	cDetails.Kill();
	sz.Kill();
	RemoveTestGitFolder(&szRoot);
}


//////////////////////////////////////////////////////////////////////////
//
// The names at a commit, each with what it is of.
//
//////////////////////////////////////////////////////////////////////////
void TestGitLogRefs(void)
{
	CArrayGitRefs	asRefs;

	asRefs.Init();
	ReadGitRefs("", &asRefs);
	AssertSize(0, asRefs.NumElements());
	ReadGitRefs("HEAD -> refs/heads/main, tag: refs/tags/v1.0, refs/remotes/origin/main, refs/remotes/origin/HEAD, refs/heads/topic/one", &asRefs);
	AssertSize(4, asRefs.NumElements());
	AssertString("main", asRefs.Get(0)->szName.Text());
	AssertInt(GRK_Branch, asRefs.Get(0)->eKind);
	AssertTrue(asRefs.Get(0)->bCurrent);
	AssertString("v1.0", asRefs.Get(1)->szName.Text());
	AssertInt(GRK_Tag, asRefs.Get(1)->eKind);
	AssertString("origin/main", asRefs.Get(2)->szName.Text());
	AssertInt(GRK_Remote, asRefs.Get(2)->eKind);
	AssertFalse(asRefs.Get(2)->bCurrent);
	AssertString("topic/one", asRefs.Get(3)->szName.Text());
	ClearRecords(&asRefs);
	ReadGitRefs("HEAD", &asRefs);
	AssertSize(1, asRefs.NumElements());
	AssertInt(GRK_Head, asRefs.Get(0)->eKind);
	AssertTrue(asRefs.Get(0)->bCurrent);
	KillRecords(&asRefs);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestGitLog(void)
{
	BeginTests();

	AssertInt(120, ReadGitZone("2026-01-02 10:00:00 +0200"));
	AssertInt(-210, ReadGitZone("2026-01-02 10:00:00 -0330"));
	TestGitLogRefs();
	TestGitLogFilters();
	TestGitLogFollow();
	TestGitLogDetails();

	TestStatistics();
}

