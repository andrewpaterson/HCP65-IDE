#include <string.h>
#ifndef _WIN32
#include <sys/stat.h>
#endif
#include "BaseLib/FileUtil.h"
#include "GitLib/GitCommit.h"
#include "TestLib/Assert.h"
#include "TestGitFixture.h"


//////////////////////////////////////////////////////////////////////////
//
// The changes of a status, as the Commit window lists them: by name, the
// unversioned last, a renamed file with where it was, ignored ones out.
//
//////////////////////////////////////////////////////////////////////////
void TestGitChangesRead(void)
{
	CGitStatus	cStatus;
	CGitChanges	cChanges;
	CGitChanges	cOther;
	const char	szOutput[] =
		"1 .M N... 100644 100644 100644 aaaa aaaa Sub/Zebra.cpp\0"
		"2 R. N... 100644 100644 100644 aaaa aaaa R100 New.cpp\0Old.cpp\0"
		"1 A. N... 000000 100644 100644 0000 aaaa Zoo/apple.cpp\0"
		"? Aardvark.txt\0"
		"! Output/\0";

	cStatus.Init();
	AssertTrue(cStatus.Parse(szOutput, sizeof(szOutput) - 1));
	cChanges.Init();
	cChanges.Read(&cStatus);
	AssertSize(4, cChanges.NumChanges());
	AssertSize(3, cChanges.NumVersioned());
	AssertString("Zoo/apple.cpp", cChanges.GetChange(0)->szPath.Text());
	AssertInt(GFS_Added, cChanges.GetChange(0)->eState);
	AssertString("New.cpp", cChanges.GetChange(1)->szPath.Text());
	AssertString("Old.cpp", cChanges.GetChange(1)->szOriginalPath.Text());
	AssertString("Sub/Zebra.cpp", cChanges.GetChange(2)->szPath.Text());
	AssertString("", cChanges.GetChange(2)->szOriginalPath.Text());
	AssertString("Aardvark.txt", cChanges.GetChange(3)->szPath.Text());
	AssertTrue(cChanges.GetChange(3)->IsUnversioned());
	AssertNull(cChanges.GetChange(4));
	AssertSize(2, cChanges.FindChange("Sub/Zebra.cpp"));
	AssertSize(MAX_SIZE, cChanges.FindChange("Old.cpp"));
	AssertFalse(cChanges.HasConflicts());

	//Told apart from another list, and made the same as it.
	cOther.Init();
	AssertFalse(cOther.Equals(&cChanges));
	cOther.Copy(&cChanges);
	AssertTrue(cOther.Equals(&cChanges));
	AssertSize(3, cOther.NumVersioned());
	cOther.GetChange(2)->eState = GFS_Conflicted;
	AssertFalse(cOther.Equals(&cChanges));
	AssertTrue(cOther.HasConflicts());
	cOther.Kill();
	cChanges.Kill();
	cStatus.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The changes named (up to a NULL) in the repository as it is now are
// committed; whether it did.
//
//////////////////////////////////////////////////////////////////////////
static bool CommitTestGitChanges(CGitRepository* pcRepository, const char* szMessage, bool bAmend, CChars* pszErrors, const char** aszPaths)
{
	CGitCommitTask	cTask;
	CGitChanges		cChanges;
	size			uiChange;
	bool			bResult;

	AssertTrue(pcRepository->ReadStatus());
	cChanges.Init();
	cChanges.Read(pcRepository->GetStatus());
	cTask.Init(pcRepository, szMessage, bAmend);
	for (; aszPaths && *aszPaths; aszPaths++)
	{
		uiChange = cChanges.FindChange(*aszPaths);
		AssertTrue(uiChange != MAX_SIZE);
		cTask.AddChange(cChanges.GetChange(uiChange));
	}
	bResult = cTask.Run();
	AssertBool(bResult, cTask.GetErrors()[0] == '\0');
	if (pszErrors)
	{
		pszErrors->Set(cTask.GetErrors());
	}
	cTask.Kill();
	cChanges.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// What a repository's last commit is, its subject and its files, and what
// is changed after it.
//
//////////////////////////////////////////////////////////////////////////
static void AssertTestGitLast(const char* szExpectedCommit, const char* szExpectedStatus, const char* szRoot)
{
	CChars	sz;

	sz.Init();
	AssertTrue(ReadTestGit(&sz, szRoot, "show", "--format=%s", "--name-status", "--no-renames", NULL));
	AssertString(szExpectedCommit, sz.Text());
	AssertTrue(ReadTestGit(&sz, szRoot, "status", "--porcelain", NULL));
	AssertString(szExpectedStatus, sz.Text());
	sz.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The files chosen are committed as they are on the disk, whatever else is
// staged: a first commit, a changed file, a deleted one, a renamed one
// (its old path goes with it), a new one, one staged then changed again,
// and names git would take as patterns.  What wasn't chosen is as it was.
//
//////////////////////////////////////////////////////////////////////////
void TestGitCommitFiles(void)
{
	CGitRepository	cRepository;
	CChars			szRoot;
	CChars			sz;
	CFileUtil		cFileUtil;
	const char*		aszFirst[] = { "A.cpp", "B.cpp", "C.cpp", "D.cpp", "Sub/E.cpp", NULL };
	const char*		aszSecond[] = { "A.cpp", "B.cpp", "Moved.cpp", "New.cpp", "Sub/E.cpp", NULL };
	const char*		aszPattern[] = { "[D].cpp", NULL };

	szRoot.Init();
	sz.Init();
	MakeTestGitRepository(&szRoot, "GitCommit");
	cFileUtil.MakeDir(TestGitPath(&sz, szRoot.Text(), "Sub"));
	WriteTestGitFile(szRoot.Text(), "A.cpp", "a\n");
	WriteTestGitFile(szRoot.Text(), "B.cpp", "b\n");
	WriteTestGitFile(szRoot.Text(), "C.cpp", "c1\nc2\nc3\n");
	WriteTestGitFile(szRoot.Text(), "D.cpp", "d\n");
	WriteTestGitFile(szRoot.Text(), "Sub/E.cpp", "e\n");
	cRepository.Init(szRoot.Text());
	AssertTrue(CommitTestGitChanges(&cRepository, "First\n\nMore of it, \"quoted\".\n# not a comment", false, NULL, aszFirst));
	AssertTestGitLast("First\n\nA\tA.cpp\nA\tB.cpp\nA\tC.cpp\nA\tD.cpp\nA\tSub/E.cpp\n", "", szRoot.Text());
	AssertTrue(cRepository.ReadLastMessage(&sz));
	AssertString("First\n\nMore of it, \"quoted\".\n# not a comment", sz.Text());

	//Changed, deleted, renamed, new, and staged then changed; D is staged and not chosen, Other not chosen.
	WriteTestGitFile(szRoot.Text(), "A.cpp", "a2\n");
	cFileUtil.Delete(TestGitPath(&sz, szRoot.Text(), "B.cpp"));
	AssertTrue(RunTestGit(szRoot.Text(), "mv", "C.cpp", "Moved.cpp", NULL));
	WriteTestGitFile(szRoot.Text(), "New.cpp", "n\n");
	WriteTestGitFile(szRoot.Text(), "Sub/E.cpp", "staged\n");
	WriteTestGitFile(szRoot.Text(), "D.cpp", "d2\n");
	AssertTrue(RunTestGit(szRoot.Text(), "add", "Sub/E.cpp", "D.cpp", NULL));
	WriteTestGitFile(szRoot.Text(), "Sub/E.cpp", "e2\n");
	WriteTestGitFile(szRoot.Text(), "Other.cpp", "o\n");
	AssertTrue(CommitTestGitChanges(&cRepository, "Second", false, NULL, aszSecond));
	AssertTestGitLast("Second\n\nM\tA.cpp\nD\tB.cpp\nD\tC.cpp\nA\tMoved.cpp\nA\tNew.cpp\nM\tSub/E.cpp\n", "M  D.cpp\n?? Other.cpp\n", szRoot.Text());
	AssertTrue(ReadTestGit(&sz, szRoot.Text(), "show", "HEAD:Sub/E.cpp", NULL));
	AssertString("e2\n", sz.Text());

#ifndef _WIN32
	//"[D].cpp" as a pattern is D.cpp.
	WriteTestGitFile(szRoot.Text(), "[D].cpp", "p\n");
	AssertTrue(CommitTestGitChanges(&cRepository, "Pattern", false, NULL, aszPattern));
	AssertTestGitLast("Pattern\n\nA\t[D].cpp\n", "M  D.cpp\n?? Other.cpp\n", szRoot.Text());
#endif // _WIN32

	//Nothing left behind for git's folder's files.
	AssertFalse(cFileUtil.Exists(TestGitPath(&sz, szRoot.Text(), ".git/HCP65IDE_COMMIT_MESSAGE")));
	AssertFalse(cFileUtil.Exists(TestGitPath(&sz, szRoot.Text(), ".git/HCP65IDE_COMMIT_PATHS")));
	cRepository.Kill();
	sz.Kill();
	RemoveTestGitFolder(&szRoot);
}


//////////////////////////////////////////////////////////////////////////
//
// Amending: the last commit's message alone, with something staged left
// staged; then files too.  Nothing to amend fails and says why.
//
//////////////////////////////////////////////////////////////////////////
void TestGitCommitAmend(void)
{
	CGitRepository	cRepository;
	CChars			szRoot;
	CChars			sz;
	const char*		aszNew[] = { "New.cpp", NULL };

	szRoot.Init();
	sz.Init();
	MakeTestGitRepository(&szRoot, "GitAmend");
	cRepository.Init(szRoot.Text());
	AssertFalse(cRepository.ReadLastMessage(&sz));
	AssertFalse(CommitTestGitChanges(&cRepository, "Nothing", true, &sz, NULL));
	AssertTrue(sz.Contains("nothing to amend"));

	CommitTestGitFile(szRoot.Text(), "A.cpp", "a\n", "Frist");
	WriteTestGitFile(szRoot.Text(), "A.cpp", "a2\n");
	AssertTrue(RunTestGit(szRoot.Text(), "add", "A.cpp", NULL));
	WriteTestGitFile(szRoot.Text(), "New.cpp", "n\n");
	AssertTrue(CommitTestGitChanges(&cRepository, "First", true, NULL, NULL));
	AssertTestGitLast("First\n\nA\tA.cpp\n", "M  A.cpp\n?? New.cpp\n", szRoot.Text());
	AssertTrue(CommitTestGitChanges(&cRepository, "First, and new", true, NULL, aszNew));
	AssertTestGitLast("First, and new\n\nA\tA.cpp\nA\tNew.cpp\n", "M  A.cpp\n", szRoot.Text());
	AssertTrue(ReadTestGit(&sz, szRoot.Text(), "rev-list", "--count", "HEAD", NULL));
	AssertString("1\n", sz.Text());
	cRepository.Kill();
	sz.Kill();
	RemoveTestGitFolder(&szRoot);
}


//////////////////////////////////////////////////////////////////////////
//
// A hook that refuses the commit: it fails with what the hook said, in
// the console too, and the new file isn't tracked any more than it was.
//
//////////////////////////////////////////////////////////////////////////
void TestGitCommitRefused(void)
{
#ifndef _WIN32
	CGitRepository	cRepository;
	CGitCommitTask	cTask;
	SGitChange		sChange;
	CChars			szRoot;
	CChars			sz;

	szRoot.Init();
	sz.Init();
	MakeTestGitRepository(&szRoot, "GitRefused");
	CommitTestGitFile(szRoot.Text(), "A.cpp", "a\n", "First");
	WriteTestGitFile(szRoot.Text(), ".git/hooks/pre-commit", "#!/bin/sh\necho 'Tabs, please.' >&2\nexit 1\n");
	chmod(TestGitPath(&sz, szRoot.Text(), ".git/hooks/pre-commit"), 0755);
	WriteTestGitFile(szRoot.Text(), "New.cpp", "n\n");

	cRepository.Init(szRoot.Text());
	AssertTrue(cRepository.ReadStatus());
	cTask.Init(&cRepository, "Second", false);
	sChange.Init(GFS_Untracked, "New.cpp", NULL);
	cTask.AddChange(&sChange);
	AssertSize(1, cTask.NumPaths());
	AssertString("Commit", cTask.GetTitle());
	AssertFalse(cTask.Run());
	AssertString("Tabs, please.", cTask.GetErrors());
	AssertTrue(strstr(cTask.GetConsole(), "> git commit --file=") != NULL);
	AssertTrue(strstr(cTask.GetConsole(), "Tabs, please.\n> git rm --cached") != NULL);
	AssertFalse(cTask.CanCancel());
	cTask.Kill();
	sChange.Kill();
	AssertTestGitLast("First\n\nA\tA.cpp\n", "?? New.cpp\n", szRoot.Text());

	//A refactoring's own git add, while a commit runs, waits for it: its hook takes a while.
	WriteTestGitFile(szRoot.Text(), ".git/hooks/pre-commit", "#!/bin/sh\nsleep 0.3\n");
	sChange.Init(GFS_Untracked, "New.cpp", NULL);
	cTask.Init(&cRepository, "Second", false);
	cTask.AddChange(&sChange);
	AssertTrue(cTask.Start());
	WriteTestGitFile(szRoot.Text(), "Made.cpp", "m\n");
	AssertTrue(cRepository.Add(TestGitPath(&sz, szRoot.Text(), "Made.cpp")));
	AssertFalse(cTask.IsRunning());
	AssertTrue(cTask.Succeeded());
	cTask.Kill();
	sChange.Kill();
	AssertTestGitLast("Second\n\nA\tNew.cpp\n", "A  Made.cpp\n", szRoot.Text());
	cRepository.Kill();
	sz.Kill();
	RemoveTestGitFolder(&szRoot);
#endif // _WIN32
}


//////////////////////////////////////////////////////////////////////////
//
// A merge that stopped is concluded by a commit of everything: its merge
// has two parents.  A cherry-pick keeps its commit's author.
//
//////////////////////////////////////////////////////////////////////////
void TestGitCommitConcludes(void)
{
	CGitRepository	cRepository;
	CChars			szRoot;
	CChars			sz;
	const char*		aszMain[] = { "Main.cpp", NULL };

	szRoot.Init();
	sz.Init();
	MakeTestGitRepository(&szRoot, "GitConcludes");
	MakeTestGitConflict(szRoot.Text());
	AssertFalse(RunTestGit(szRoot.Text(), "merge", "-q", "other", NULL));
	WriteTestGitFile(szRoot.Text(), "Main.cpp", "a\nboth\nc\n");
	cRepository.Init(szRoot.Text());
	AssertTrue(CommitTestGitChanges(&cRepository, "Joined", false, NULL, aszMain));
	AssertTrue(ReadTestGit(&sz, szRoot.Text(), "log", "-1", "--format=%s|%p", NULL));
	AssertTrue(sz.StartsWith("Joined|"));
	AssertTrue(sz.Contains(' '));
	AssertTrue(cRepository.ReadStatus());
	AssertInt(GOP_None, cRepository.GetOperation());
	AssertSize(0, cRepository.GetStatus()->NumFiles());
	cRepository.Kill();

	MakeTestGitRepository(&szRoot, "GitConcludes");
	MakeTestGitConflict(szRoot.Text());
	AssertTrue(RunTestGit(szRoot.Text(), "checkout", "-q", "other", NULL));
	AssertTrue(RunTestGit(szRoot.Text(), "commit", "-q", "--amend", "--author=Ann <ann@example.com>", "-m", "Theirs", NULL));
	AssertTrue(RunTestGit(szRoot.Text(), "checkout", "-q", "master", NULL));
	AssertFalse(RunTestGit(szRoot.Text(), "cherry-pick", "other", NULL));
	WriteTestGitFile(szRoot.Text(), "Main.cpp", "a\ntheirs\nc\n");
	cRepository.Init(szRoot.Text());
	AssertTrue(CommitTestGitChanges(&cRepository, "Picked", false, NULL, aszMain));
	AssertTrue(ReadTestGit(&sz, szRoot.Text(), "log", "-1", "--format=%s|%an", NULL));
	AssertString("Picked|Ann\n", sz.Text());
	cRepository.Kill();
	sz.Kill();
	RemoveTestGitFolder(&szRoot);
}


//////////////////////////////////////////////////////////////////////////
//
// Every change of a repository rolled back.
//
//////////////////////////////////////////////////////////////////////////
static void RollbackTestGitChanges(CGitRepository* pcRepository)
{
	CGitRollbackTask	cTask;
	CGitChanges			cChanges;
	size				i;

	AssertTrue(pcRepository->ReadStatus());
	cChanges.Init();
	cChanges.Read(pcRepository->GetStatus());
	cTask.Init(pcRepository);
	for (i = 0; i < cChanges.NumChanges(); i++)
	{
		cTask.AddChange(cChanges.GetChange(i));
	}
	AssertTrue(cTask.Run());
	AssertString("", cTask.GetErrors());
	cTask.Kill();
	cChanges.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Rolled back: a changed file, staged or not, a deleted one and a renamed
// one are as they were; an added one is on the disk and unversioned, one
// staged and then changed too; an unversioned one is left.  Before the
// first commit there is nothing to put back.
//
//////////////////////////////////////////////////////////////////////////
void TestGitRollback(void)
{
	CGitRepository	cRepository;
	CChars			szRoot;
	CChars			sz;
	CFileUtil		cFileUtil;

	szRoot.Init();
	sz.Init();
	MakeTestGitRepository(&szRoot, "GitRollback");
	WriteTestGitFile(szRoot.Text(), "A.cpp", "a\n");
	AssertTrue(RunTestGit(szRoot.Text(), "add", "-A", NULL));
	cRepository.Init(szRoot.Text());
	RollbackTestGitChanges(&cRepository);
	AssertTestGitFile("a\n", szRoot.Text(), "A.cpp");
	AssertTrue(ReadTestGit(&sz, szRoot.Text(), "status", "--porcelain", NULL));
	AssertString("?? A.cpp\n", sz.Text());

	WriteTestGitFile(szRoot.Text(), "B.cpp", "b\n");
	WriteTestGitFile(szRoot.Text(), "C.cpp", "c1\nc2\nc3\n");
	CommitTestGitFile(szRoot.Text(), "D.cpp", "d\n", "First");
	WriteTestGitFile(szRoot.Text(), "A.cpp", "a2\n");
	WriteTestGitFile(szRoot.Text(), "D.cpp", "d2\n");
	AssertTrue(RunTestGit(szRoot.Text(), "add", "D.cpp", NULL));
	cFileUtil.Delete(TestGitPath(&sz, szRoot.Text(), "B.cpp"));
	AssertTrue(RunTestGit(szRoot.Text(), "mv", "C.cpp", "Moved.cpp", NULL));
	WriteTestGitFile(szRoot.Text(), "Added.cpp", "n\n");
	AssertTrue(RunTestGit(szRoot.Text(), "add", "Added.cpp", NULL));
	WriteTestGitFile(szRoot.Text(), "Added.cpp", "n2\n");
	WriteTestGitFile(szRoot.Text(), "Other.cpp", "o\n");
	RollbackTestGitChanges(&cRepository);
	AssertTestGitFile("a\n", szRoot.Text(), "A.cpp");
	AssertTestGitFile("b\n", szRoot.Text(), "B.cpp");
	AssertTestGitFile("c1\nc2\nc3\n", szRoot.Text(), "C.cpp");
	AssertTestGitFile("d\n", szRoot.Text(), "D.cpp");
	AssertTestGitFile(NULL, szRoot.Text(), "Moved.cpp");
	AssertTestGitFile("n2\n", szRoot.Text(), "Added.cpp");
	AssertTrue(ReadTestGit(&sz, szRoot.Text(), "status", "--porcelain", NULL));
	AssertString("?? Added.cpp\n?? Other.cpp\n", sz.Text());
	cRepository.Kill();
	sz.Kill();
	RemoveTestGitFolder(&szRoot);
}


//////////////////////////////////////////////////////////////////////////
//
// A console shows what a line was last written over with.
//
//////////////////////////////////////////////////////////////////////////
void TestGitConsoleText(void)
{
	CChars	sz;

	sz.Init();
	AppendGitConsoleText(&sz, "one\r\nObjects:  50%\rObjects: 100%\nlast");
	AssertString("one\nObjects: 100%\nlast\n", sz.Text());
	AppendGitConsoleText(&sz, "");
	AssertString("one\nObjects: 100%\nlast\n", sz.Text());
	sz.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestGitCommit(void)
{
	BeginTests();

	TestGitChangesRead();
	TestGitConsoleText();
	TestGitCommitFiles();
	TestGitCommitAmend();
	TestGitCommitRefused();
	TestGitCommitConcludes();
	TestGitRollback();

	TestStatistics();
}

