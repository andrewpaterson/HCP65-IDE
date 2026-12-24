#include <string.h>
#include "BaseLib/FileUtil.h"
#include "GitLib/GitConflicts.h"
#include "TestLib/Assert.h"
#include "TestGitFixture.h"


//////////////////////////////////////////////////////////////////////////
//
// The repository's files in conflict, "Both.txt M M|Gone.txt D M|": each
// with what ours and theirs did, modified, added or deleted.
//
//////////////////////////////////////////////////////////////////////////
static void AssertGitConflicts(const char* szExpected, CGitRepository* pcRepository)
{
	CGitConflicts	cConflicts;
	SGitConflict*	psConflict;
	CChars			sz;
	size			i;

	cConflicts.Init(pcRepository);
	AssertTrue(cConflicts.Read());
	sz.Init();
	for (i = 0; i < cConflicts.NumConflicts(); i++)
	{
		psConflict = cConflicts.GetConflict(i);
		sz.Append(psConflict->szPath)->Append(' ')->Append("MAD"[psConflict->eOurs])->Append(' ')->Append("MAD"[psConflict->eTheirs])->Append('|');
	}
	AssertString(szExpected, sz.Text());
	AssertBool(cConflicts.NumConflicts() > 0, HasGitConflicts(pcRepository->GetRoot()));
	sz.Kill();
	cConflicts.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The conflicts in the files named (up to a NULL, all of them if there
// are none) resolved with that side.
//
//////////////////////////////////////////////////////////////////////////
static bool ResolveTestGit(CGitRepository* pcRepository, EGitConflictSide eSide, const char* szPath1 = NULL, const char* szPath2 = NULL)
{
	CGitConflicts	cConflicts;
	CGitResolveTask	cTask;
	SGitConflict*	psConflict;
	size			i;
	bool			bResult;

	AssertTrue(pcRepository->ReadStatus());
	cConflicts.Init(pcRepository);
	AssertTrue(cConflicts.Read());
	cTask.Init(pcRepository, eSide);
	for (i = 0; i < cConflicts.NumConflicts(); i++)
	{
		psConflict = cConflicts.GetConflict(i);
		if ((szPath1 == NULL) || psConflict->szPath.Equals(szPath1) || (szPath2 && psConflict->szPath.Equals(szPath2)))
		{
			cTask.AddConflict(psConflict);
		}
	}
	bResult = cTask.Run();
	AssertString("", cTask.GetErrors());
	cTask.Kill();
	cConflicts.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// What is under way gone on with or abandoned: whether it did, and whether
// it stopped at more conflicts.
//
//////////////////////////////////////////////////////////////////////////
static bool RunTestGitOperation(CGitRepository* pcRepository, bool bAbort, bool bConflicts, const char* szTitle)
{
	CGitOperationTask	cTask;
	bool				bResult;

	AssertTrue(pcRepository->ReadStatus());
	cTask.Init(pcRepository, bAbort);
	AssertString(szTitle, cTask.GetTitle());
	bResult = cTask.Run();
	AssertBool(bConflicts, cTask.StoppedOnConflicts());
	cTask.Kill();
	AssertTrue(pcRepository->ReadStatus());
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Two branches that did different things to the same files: both changed
// one, one changed what the other deleted, both added one.
//
//////////////////////////////////////////////////////////////////////////
static void MakeTestGitSides(CChars* pszRoot, const char* szName)
{
	CChars		sz;
	CFileUtil	cFileUtil;

	sz.Init();
	MakeTestGitRepository(pszRoot, szName);
	WriteTestGitFile(pszRoot->Text(), "Both.txt", "a\nb\nc\n");
	WriteTestGitFile(pszRoot->Text(), "OursGone.txt", "a\n");
	CommitTestGitFile(pszRoot->Text(), "TheirsGone.txt", "a\n", "First");
	AssertTrue(RunTestGit(pszRoot->Text(), "checkout", "-q", "-b", "topic", NULL));
	WriteTestGitFile(pszRoot->Text(), "Both.txt", "a\ntheirs\nc\n");
	WriteTestGitFile(pszRoot->Text(), "OursGone.txt", "theirs\n");
	cFileUtil.Delete(TestGitPath(&sz, pszRoot->Text(), "TheirsGone.txt"));
	CommitTestGitFile(pszRoot->Text(), "New [1].txt", "theirs\n", "Theirs");
	AssertTrue(RunTestGit(pszRoot->Text(), "checkout", "-q", "master", NULL));
	WriteTestGitFile(pszRoot->Text(), "Both.txt", "a\nours\nc\n");
	WriteTestGitFile(pszRoot->Text(), "TheirsGone.txt", "ours\n");
	cFileUtil.Delete(TestGitPath(&sz, pszRoot->Text(), "OursGone.txt"));
	CommitTestGitFile(pszRoot->Text(), "New [1].txt", "ours\n", "Ours");
	sz.Kill();
}


static bool TestGitExists(const char* szRoot, const char* szName)
{
	CFileUtil	cFileUtil;
	CChars		sz;
	bool		bResult;

	sz.Init();
	bResult = cFileUtil.Exists(TestGitPath(&sz, szRoot, szName));
	sz.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// A merge's conflicts: each side taken where it changed the file and where
// it deleted it, one resolved by hand, and the merge gone on with, or
// abandoned.
//
//////////////////////////////////////////////////////////////////////////
void TestGitConflictsMerge(void)
{
	CGitRepository	cRepository;
	CGitConflicts	cConflicts;
	CChars			szRoot;

	szRoot.Init();
	MakeTestGitSides(&szRoot, "GitMerge");
	cRepository.Init(szRoot.Text());
	AssertTrue(cRepository.ReadStatus());
	AssertGitConflicts("", &cRepository);
	AssertFalse(RunTestGitOperation(&cRepository, false, false, "Continue "));

	AssertFalse(RunTestGit(szRoot.Text(), "merge", "topic", NULL));
	AssertTrue(cRepository.ReadStatus());
	AssertGitConflicts("Both.txt M M|New [1].txt A A|OursGone.txt D M|TheirsGone.txt M D|", &cRepository);
	cConflicts.Init(&cRepository);
	AssertFalse(cConflicts.IsTheirsYours());
	cConflicts.Kill();

	//Not while files are in conflict.
	AssertTrue(RunTestGitOperation(&cRepository, false, true, "Continue merge"));

	//Ours: changed here, and deleted here.
	AssertTrue(ResolveTestGit(&cRepository, GCS_Ours, "New [1].txt", "OursGone.txt"));
	AssertGitConflicts("Both.txt M M|TheirsGone.txt M D|", &cRepository);
	AssertTestGitFile("ours\n", szRoot.Text(), "New [1].txt");
	AssertFalse(TestGitExists(szRoot.Text(), "OursGone.txt"));

	//Theirs: deleted there.
	AssertTrue(ResolveTestGit(&cRepository, GCS_Theirs, "TheirsGone.txt"));
	AssertFalse(TestGitExists(szRoot.Text(), "TheirsGone.txt"));

	//By hand.
	WriteTestGitFile(szRoot.Text(), "Both.txt", "a\nours and theirs\nc\n");
	AssertTrue(ResolveTestGit(&cRepository, GCS_File));
	AssertGitConflicts("", &cRepository);
	AssertInt(GOP_Merge, cRepository.GetOperation());
	AssertTrue(RunTestGitOperation(&cRepository, false, false, "Continue merge"));
	AssertInt(GOP_None, cRepository.GetOperation());
	AssertTestGitFile("a\nours and theirs\nc\n", szRoot.Text(), "Both.txt");
	AssertSize(0, cRepository.GetStatus()->NumFiles());

	//Again, abandoned: all as it was.
	AssertTrue(RunTestGit(szRoot.Text(), "reset", "-q", "--hard", "HEAD^", NULL));
	AssertFalse(RunTestGit(szRoot.Text(), "merge", "topic", NULL));
	AssertTrue(ResolveTestGit(&cRepository, GCS_Theirs));
	AssertTrue(TestGitExists(szRoot.Text(), "OursGone.txt"));
	AssertTestGitFile("a\ntheirs\nc\n", szRoot.Text(), "Both.txt");
	AssertTrue(RunTestGitOperation(&cRepository, true, false, "Abort merge"));
	AssertInt(GOP_None, cRepository.GetOperation());
	AssertTestGitFile("a\nours\nc\n", szRoot.Text(), "Both.txt");
	AssertFalse(TestGitExists(szRoot.Text(), "OursGone.txt"));
	cRepository.Kill();
	RemoveTestGitFolder(&szRoot);
}


//////////////////////////////////////////////////////////////////////////
//
// A rebase of two commits stops at each; theirs is the user's own.  Then
// one abandoned.
//
//////////////////////////////////////////////////////////////////////////
void TestGitConflictsRebase(void)
{
	CGitRepository	cRepository;
	CGitConflicts	cConflicts;
	CChars			szRoot;
	CChars			sz;

	szRoot.Init();
	sz.Init();
	MakeTestGitRepository(&szRoot, "GitRebase");
	MakeTestGitConflict(szRoot.Text());
	AssertTrue(RunTestGit(szRoot.Text(), "checkout", "-q", "other", NULL));
	CommitTestGitFile(szRoot.Text(), "Main.cpp", "a\ntheirs again\nc\n", "Again");
	AssertFalse(RunTestGit(szRoot.Text(), "rebase", "master", NULL));
	cRepository.Init(szRoot.Text());
	AssertTrue(cRepository.ReadStatus());
	AssertInt(GOP_Rebase, cRepository.GetOperation());
	AssertGitConflicts("Main.cpp M M|", &cRepository);
	cConflicts.Init(&cRepository);
	AssertTrue(cConflicts.IsTheirsYours());
	cConflicts.Kill();

	//Stopping again isn't failing.
	WriteTestGitFile(szRoot.Text(), "Main.cpp", "a\nboth\nc\n");
	AssertTrue(ResolveTestGit(&cRepository, GCS_File));
	AssertTrue(RunTestGitOperation(&cRepository, false, true, "Continue rebase"));
	AssertGitConflicts("Main.cpp M M|", &cRepository);

	//Resolved to what is there already: its commit isn't made.
	AssertTrue(ResolveTestGit(&cRepository, GCS_Ours));
	AssertTrue(RunTestGitOperation(&cRepository, false, false, "Continue rebase"));
	AssertInt(GOP_None, cRepository.GetOperation());
	AssertString("other", cRepository.GetStatus()->GetBranch());
	AssertTestGitFile("a\nboth\nc\n", szRoot.Text(), "Main.cpp");
	AssertTrue(ReadTestGit(&sz, szRoot.Text(), "log", "--format=%s", NULL));
	AssertString("Theirs\nOurs\nFirst\n", sz.Text());

	CommitTestGitFile(szRoot.Text(), "Main.cpp", "a\nx\nc\n", "X");
	AssertTrue(RunTestGit(szRoot.Text(), "checkout", "-q", "master", NULL));
	CommitTestGitFile(szRoot.Text(), "Main.cpp", "a\ny\nc\n", "Y");
	AssertFalse(RunTestGit(szRoot.Text(), "rebase", "other", NULL));
	AssertTrue(RunTestGitOperation(&cRepository, true, false, "Abort rebase"));
	AssertString("master", cRepository.GetStatus()->GetBranch());
	AssertTestGitFile("a\ny\nc\n", szRoot.Text(), "Main.cpp");
	cRepository.Kill();
	sz.Kill();
	RemoveTestGitFolder(&szRoot);
}


//////////////////////////////////////////////////////////////////////////
//
// A cherry-pick and a revert gone on with; and a cherry-pick resolved to
// what was there, which has nothing to commit and is skipped.
//
//////////////////////////////////////////////////////////////////////////
void TestGitConflictsPick(void)
{
	CGitRepository	cRepository;
	CChars			szRoot;
	CChars			sz;

	szRoot.Init();
	sz.Init();
	MakeTestGitRepository(&szRoot, "GitPick");
	MakeTestGitConflict(szRoot.Text());
	cRepository.Init(szRoot.Text());

	AssertFalse(RunTestGit(szRoot.Text(), "cherry-pick", "other", NULL));
	WriteTestGitFile(szRoot.Text(), "Main.cpp", "a\nboth\nc\n");
	AssertTrue(ResolveTestGit(&cRepository, GCS_File));
	AssertTrue(RunTestGitOperation(&cRepository, false, false, "Continue cherry-pick"));
	AssertTrue(ReadTestGit(&sz, szRoot.Text(), "log", "--format=%s", NULL));
	AssertString("Theirs\nOurs\nFirst\n", sz.Text());

	AssertFalse(RunTestGit(szRoot.Text(), "revert", "HEAD~1", NULL));
	AssertTrue(cRepository.ReadStatus());
	AssertInt(GOP_Revert, cRepository.GetOperation());
	AssertTrue(ResolveTestGit(&cRepository, GCS_Theirs));
	AssertTrue(RunTestGitOperation(&cRepository, false, false, "Continue revert"));
	AssertTestGitFile("a\nb\nc\n", szRoot.Text(), "Main.cpp");

	CommitTestGitFile(szRoot.Text(), "Main.cpp", "a\nlater\nc\n", "Later");
	AssertFalse(RunTestGit(szRoot.Text(), "cherry-pick", "other", NULL));
	AssertTrue(ResolveTestGit(&cRepository, GCS_Ours));
	AssertTrue(RunTestGitOperation(&cRepository, false, false, "Continue cherry-pick"));
	AssertInt(GOP_None, cRepository.GetOperation());
	sz.Clear();
	AssertTrue(ReadTestGit(&sz, szRoot.Text(), "log", "-1", "--format=%s", NULL));
	AssertString("Later\n", sz.Text());

	AssertFalse(RunTestGit(szRoot.Text(), "cherry-pick", "other", NULL));
	AssertTrue(RunTestGitOperation(&cRepository, true, false, "Abort cherry-pick"));
	AssertTestGitFile("a\nlater\nc\n", szRoot.Text(), "Main.cpp");
	cRepository.Kill();
	sz.Kill();
	RemoveTestGitFolder(&szRoot);
}


//////////////////////////////////////////////////////////////////////////
//
// Puts changes aside, as a task does for what they are in the way of.
//
//////////////////////////////////////////////////////////////////////////
class CTestGitStashTask : public CGitStoppingTask
{
public:
	bool	mbStashed;

	bool Next(CArrayChars* paszArguments) override
	{
		if (miStep == 0)
		{
			AddStash(paszArguments, "a test");
			return true;
		}
		mbStashed = Stashed();
		return false;
	}
};


static bool StashTestGit(CGitRepository* pcRepository)
{
	CTestGitStashTask	cTask;
	bool				bResult;

	cTask.Init(pcRepository, "Stash");
	cTask.mbStashed = false;
	AssertTrue(cTask.Run());
	bResult = cTask.mbStashed;
	cTask.Kill();
	return bResult;
}


static bool UnstashTestGit(CGitRepository* pcRepository, bool bConflicts)
{
	CGitUnstashTask	cTask;
	bool			bResult;

	cTask.Init(pcRepository);
	bResult = cTask.Run();
	AssertBool(bConflicts, cTask.StoppedOnConflicts());
	cTask.Kill();
	AssertTrue(pcRepository->ReadStatus());
	return bResult;
}


static void AssertGitStashes(const char* szExpected, const char* szRoot)
{
	CChars	sz;

	sz.Init();
	AssertTrue(ReadTestGit(&sz, szRoot, "stash", "list", "--format=%gs", NULL));
	AssertString(szExpected, sz.Text());
	sz.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Changes put aside and back by the stash's own hash, whatever was stashed
// after it; none made when only an untracked file has changed; and with
// conflicts, where theirs is the user's, dropped once they are resolved
// but not one the user made.
//
//////////////////////////////////////////////////////////////////////////
void TestGitConflictsStash(void)
{
	CGitRepository	cRepository;
	CGitSavedStash	cStash;
	CGitConflicts	cConflicts;
	CChars			szRoot;

	szRoot.Init();
	MakeTestGitRepository(&szRoot, "GitStash");
	CommitTestGitFile(szRoot.Text(), "Main.cpp", "a\nb\nc\n", "First");
	cRepository.Init(szRoot.Text());
	AssertTrue(cRepository.ReadStatus());
	cStash.Init(&cRepository);
	AssertFalse(cStash.Read());

	//Nothing to put aside but an untracked file, with a stash of the user's there: theirs isn't touched.
	WriteTestGitFile(szRoot.Text(), "Main.cpp", "a\nb\nc\nuser's\n");
	AssertTrue(RunTestGit(szRoot.Text(), "stash", "push", "-q", "-m", "Mine", NULL));
	WriteTestGitFile(szRoot.Text(), "New.txt", "new\n");
	AssertFalse(StashTestGit(&cRepository));
	AssertFalse(cStash.Read());
	AssertTrue(UnstashTestGit(&cRepository, false));
	AssertGitStashes("On master: Mine\n", szRoot.Text());

	//Put aside, another stashed over it, and put back.
	WriteTestGitFile(szRoot.Text(), "Main.cpp", "a\nchanged\nc\n");
	AssertTrue(StashTestGit(&cRepository));
	AssertTrue(cStash.Read());
	AssertInt(GSS_Waiting, cStash.GetState());
	AssertTestGitFile("a\nb\nc\n", szRoot.Text(), "Main.cpp");
	WriteTestGitFile(szRoot.Text(), "Main.cpp", "over\n");
	AssertTrue(RunTestGit(szRoot.Text(), "stash", "push", "-q", "-m", "Over", NULL));
	AssertGitStashes("On master: Over\nOn master: HCP65 IDE: a test\nOn master: Mine\n", szRoot.Text());
	AssertTrue(UnstashTestGit(&cRepository, false));
	AssertFalse(cStash.Read());
	AssertTestGitFile("a\nchanged\nc\n", szRoot.Text(), "Main.cpp");
	AssertGitStashes("On master: Over\nOn master: Mine\n", szRoot.Text());

	//Put back over a commit that changed the same line: in conflict, git keeping it until that is resolved.
	AssertTrue(StashTestGit(&cRepository));
	CommitTestGitFile(szRoot.Text(), "Main.cpp", "a\ncommitted\nc\n", "Second");
	AssertTrue(UnstashTestGit(&cRepository, true));
	AssertTrue(cStash.Read());
	AssertInt(GSS_Applied, cStash.GetState());
	AssertTrue(cStash.IsAppliedHere());
	AssertGitConflicts("Main.cpp M M|", &cRepository);
	cConflicts.Init(&cRepository);
	AssertTrue(cConflicts.IsTheirsYours());
	cConflicts.Kill();
	AssertTrue(ResolveTestGit(&cRepository, GCS_Theirs));
	AssertTestGitFile("a\nchanged\nc\n", szRoot.Text(), "Main.cpp");
	AssertFalse(cStash.Read());
	AssertGitStashes("On master: Over\nOn master: Mine\n", szRoot.Text());

	//The user's own unstash in conflict: resolved, their stash stays.
	AssertTrue(RunTestGit(szRoot.Text(), "reset", "-q", "--hard", NULL));
	AssertFalse(RunTestGit(szRoot.Text(), "stash", "pop", NULL));
	AssertTrue(ResolveTestGit(&cRepository, GCS_Ours));
	AssertGitStashes("On master: Over\nOn master: Mine\n", szRoot.Text());

	//Gone, by hand, before it is put back: forgotten.
	WriteTestGitFile(szRoot.Text(), "Main.cpp", "a\nchanged\nc\n");
	AssertTrue(StashTestGit(&cRepository));
	AssertTrue(RunTestGit(szRoot.Text(), "stash", "drop", "-q", NULL));
	AssertTrue(UnstashTestGit(&cRepository, false));
	AssertFalse(cStash.Read());
	cStash.Kill();
	cRepository.Kill();
	RemoveTestGitFolder(&szRoot);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestGitConflicts(void)
{
	BeginTests();

	TestGitConflictsMerge();
	TestGitConflictsRebase();
	TestGitConflictsPick();
	TestGitConflictsStash();

	TestStatistics();
}

