#include <stdio.h>
#include <string.h>
#include "GitLib/GitConflictFile.h"
#include "TestLib/Assert.h"
#include "TestGitFixture.h"


//////////////////////////////////////////////////////////////////////////
//
// uiLength bytes written as szName, a zero byte among them or not.
//
//////////////////////////////////////////////////////////////////////////
static void WriteTestGitBytes(const char* szFolder, const char* szName, const char* szBytes, size uiLength)
{
	CChars	sz;
	FILE*	pFile;

	sz.Init();
	pFile = fopen(TestGitPath(&sz, szFolder, szName), "wb");
	AssertNotNull(pFile);
	if (pFile)
	{
		fwrite(szBytes, 1, uiLength, pFile);
		fclose(pFile);
	}
	sz.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// szName read as the repository's file in conflict, after a status.
//
//////////////////////////////////////////////////////////////////////////
static bool ReadTestGitConflict(CGitConflictFile* pcFile, CGitRepository* pcRepository, const char* szName)
{
	CChars	sz;
	bool	bResult;

	AssertTrue(pcRepository->ReadStatus());
	sz.Init();
	bResult = pcFile->Read(TestGitPath(&sz, pcRepository->GetRoot(), szName));
	AssertBool(bResult, pcFile->IsRead());
	sz.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// A side of a file in conflict: which of git's it is, whether it has the
// file and its text, and what it is.  szRevision (NULL for no commit)
// names the commit it is of.
//
//////////////////////////////////////////////////////////////////////////
static void AssertGitVersion(SGitConflictVersion* psVersion, CGitRepository* pcRepository, EGitConflictSide eSide, const char* szText, EGitConflictSource eSource, const char* szBranch, const char* szRevision, const char* szSubject)
{
	CChars	sz;

	AssertInt(eSide, psVersion->eSide);
	AssertBool(szText != NULL, psVersion->bExists);
	AssertString(szText ? szText : "", psVersion->szText.Text());
	AssertInt(eSource, psVersion->eSource);
	AssertString(szBranch, psVersion->szBranch.Text());
	AssertString(szSubject, psVersion->szSubject.Text());
	sz.Init();
	if (szRevision)
	{
		AssertTrue(ReadTestGit(&sz, pcRepository->GetRoot(), "rev-parse", szRevision, NULL));
		sz.StripWhitespace(true);
	}
	AssertString(sz.Text(), psVersion->szHash.Text());
	sz.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The file resolved: a side taken whole, or as it is on the disk.
//
//////////////////////////////////////////////////////////////////////////
static void ResolveTestGitConflict(CGitConflictFile* pcFile, CGitRepository* pcRepository, EGitConflictSide eSide)
{
	CGitResolveTask	cTask;

	cTask.Init(pcRepository, eSide);
	cTask.AddConflict(pcFile->GetConflict());
	AssertTrue(cTask.Run());
	AssertString("", cTask.GetErrors());
	cTask.Kill();
}


static void AssertGitUnmerged(const char* szExpected, const char* szRoot)
{
	CChars	sz;

	sz.Init();
	AssertTrue(ReadTestGit(&sz, szRoot, "diff", "--name-only", "--diff-filter=U", NULL));
	AssertString(szExpected, sz.Text());
	sz.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A merge: the current branch is the left and the branch merged the
// right.  A file both added has no base, and a side that deleted it is
// empty; each is still text.  One a side deleted is resolved each way:
// by the side that deleted it, by the side that kept it, and by a result
// written.
//
//////////////////////////////////////////////////////////////////////////
void TestGitConflictFileMerge(void)
{
	CGitRepository		cRepository;
	CGitConflictFile	cFile;
	CChars				szRoot;

	szRoot.Init();
	MakeTestGitSides(&szRoot, "GitFileMerge");
	CommitTestGitFile(szRoot.Text(), "Clean.txt", "in no conflict\n", "Clean");
	cRepository.Init(szRoot.Text());
	cFile.Init(&cRepository);

	//Nothing is in conflict yet.
	AssertFalse(ReadTestGitConflict(&cFile, &cRepository, "Both.txt"));
	AssertFalse(RunTestGit(szRoot.Text(), "merge", "topic", NULL));

	AssertTrue(ReadTestGitConflict(&cFile, &cRepository, "Both.txt"));
	AssertInt(GCK_Text, cFile.GetKind());
	AssertTrue(cFile.HasBase());
	AssertString("a\nb\nc\n", cFile.GetBase()->Text());
	AssertGitVersion(cFile.GetLeft(), &cRepository, GCS_Ours, "a\nours\nc\n", GCO_Current, "master", "master", "");
	AssertGitVersion(cFile.GetRight(), &cRepository, GCS_Theirs, "a\ntheirs\nc\n", GCO_Merged, "topic", "topic", "");
	AssertString("Both.txt", cFile.GetConflict()->szPath.Text());
	AssertTrue(strstr(cFile.GetFullPath(), "/GitFileMerge/Both.txt") != NULL);

	//Both added it: a name that isn't a pattern.
	AssertTrue(ReadTestGitConflict(&cFile, &cRepository, "New [1].txt"));
	AssertInt(GCK_Text, cFile.GetKind());
	AssertFalse(cFile.HasBase());
	AssertString("", cFile.GetBase()->Text());
	AssertGitVersion(cFile.GetLeft(), &cRepository, GCS_Ours, "ours\n", GCO_Current, "master", "master", "");
	AssertGitVersion(cFile.GetRight(), &cRepository, GCS_Theirs, "theirs\n", GCO_Merged, "topic", "topic", "");

	//Not in conflict, not there, and not in the repository.
	AssertFalse(ReadTestGitConflict(&cFile, &cRepository, "Clean.txt"));
	AssertFalse(cFile.HasBase());
	AssertFalse(cFile.WriteResult("x", 1));
	AssertTestGitFile("in no conflict\n", szRoot.Text(), "Clean.txt");
	AssertFalse(ReadTestGitConflict(&cFile, &cRepository, "Missing.txt"));
	AssertFalse(ReadTestGitConflict(&cFile, &cRepository, "../Outside.txt"));

	//Deleted here: taking the left deletes it.
	AssertTrue(ReadTestGitConflict(&cFile, &cRepository, "OursGone.txt"));
	AssertInt(GCK_Text, cFile.GetKind());
	AssertString("a\n", cFile.GetBase()->Text());
	AssertGitVersion(cFile.GetLeft(), &cRepository, GCS_Ours, NULL, GCO_Current, "master", "master", "");
	AssertGitVersion(cFile.GetRight(), &cRepository, GCS_Theirs, "theirs\n", GCO_Merged, "topic", "topic", "");
	AssertTestGitFile("theirs\n", szRoot.Text(), "OursGone.txt");
	ResolveTestGitConflict(&cFile, &cRepository, cFile.GetLeft()->eSide);
	AssertTestGitFile(NULL, szRoot.Text(), "OursGone.txt");

	//Deleted there: a result written, and the file as it is then marked resolved.
	AssertTrue(ReadTestGitConflict(&cFile, &cRepository, "TheirsGone.txt"));
	AssertGitVersion(cFile.GetLeft(), &cRepository, GCS_Ours, "ours\n", GCO_Current, "master", "master", "");
	AssertGitVersion(cFile.GetRight(), &cRepository, GCS_Theirs, NULL, GCO_Merged, "topic", "topic", "");
	AssertTrue(cFile.WriteResult("kept\n", 5));
	AssertGitUnmerged("Both.txt\nNew [1].txt\nTheirsGone.txt\n", szRoot.Text());
	ResolveTestGitConflict(&cFile, &cRepository, GCS_File);
	AssertTestGitFile("kept\n", szRoot.Text(), "TheirsGone.txt");
	AssertGitUnmerged("Both.txt\nNew [1].txt\n", szRoot.Text());

	//An empty result is the file, empty.
	AssertTrue(ReadTestGitConflict(&cFile, &cRepository, "Both.txt"));
	AssertTrue(cFile.WriteResult("", 0));
	ResolveTestGitConflict(&cFile, &cRepository, GCS_File);
	AssertTestGitFile("", szRoot.Text(), "Both.txt");
	AssertGitUnmerged("New [1].txt\n", szRoot.Text());

	//Again, the other way: the side that kept each.  Merged by its commit, with the branch gone, it has no name.
	AssertTrue(RunTestGit(szRoot.Text(), "merge", "--abort", NULL));
	AssertTrue(RunTestGit(szRoot.Text(), "tag", "there", "topic", NULL));
	AssertTrue(RunTestGit(szRoot.Text(), "branch", "-q", "-D", "topic", NULL));
	AssertFalse(RunTestGit(szRoot.Text(), "merge", "there", NULL));
	AssertTrue(ReadTestGitConflict(&cFile, &cRepository, "OursGone.txt"));
	AssertGitVersion(cFile.GetRight(), &cRepository, GCS_Theirs, "theirs\n", GCO_Merged, "", "there", "");
	ResolveTestGitConflict(&cFile, &cRepository, cFile.GetRight()->eSide);
	AssertTestGitFile("theirs\n", szRoot.Text(), "OursGone.txt");
	AssertTrue(ReadTestGitConflict(&cFile, &cRepository, "TheirsGone.txt"));
	ResolveTestGitConflict(&cFile, &cRepository, cFile.GetRight()->eSide);
	AssertTestGitFile(NULL, szRoot.Text(), "TheirsGone.txt");
	AssertGitUnmerged("Both.txt\nNew [1].txt\n", szRoot.Text());

	cFile.Kill();
	cRepository.Kill();
	RemoveTestGitFolder(&szRoot);
}


//////////////////////////////////////////////////////////////////////////
//
// A rebase, by each of git's two ways of rebasing: the commit being moved
// (git's theirs) is the left, and what it goes on top of the right.
//
//////////////////////////////////////////////////////////////////////////
static void TestGitConflictFileRebase(const char* szName, const char* szOption)
{
	CGitRepository		cRepository;
	CGitConflictFile	cFile;
	CChars				szRoot;

	szRoot.Init();
	MakeTestGitRepository(&szRoot, szName);
	MakeTestGitConflict(szRoot.Text());
	AssertTrue(RunTestGit(szRoot.Text(), "checkout", "-q", "other", NULL));
	AssertFalse(RunTestGit(szRoot.Text(), "rebase", szOption, "master", NULL));
	cRepository.Init(szRoot.Text());
	cFile.Init(&cRepository);

	AssertTrue(ReadTestGitConflict(&cFile, &cRepository, "Main.cpp"));
	AssertInt(GOP_Rebase, cRepository.GetOperation());
	AssertInt(GCK_Text, cFile.GetKind());
	AssertString("a\nb\nc\n", cFile.GetBase()->Text());
	AssertGitVersion(cFile.GetLeft(), &cRepository, GCS_Theirs, "a\ntheirs\nc\n", GCO_Rebased, "other", "other", "Theirs");
	AssertGitVersion(cFile.GetRight(), &cRepository, GCS_Ours, "a\nours\nc\n", GCO_RebasedOnto, "master", "master", "");

	//The left taken is the user's commit's.
	ResolveTestGitConflict(&cFile, &cRepository, cFile.GetLeft()->eSide);
	AssertTestGitFile("a\ntheirs\nc\n", szRoot.Text(), "Main.cpp");
	AssertFalse(ReadTestGitConflict(&cFile, &cRepository, "Main.cpp"));

	cFile.Kill();
	cRepository.Kill();
	RemoveTestGitFolder(&szRoot);
}


//////////////////////////////////////////////////////////////////////////
//
// A cherry-pick, whose right is the commit picked, and a revert, whose
// right is the files as they were before the commit reverted.
//
//////////////////////////////////////////////////////////////////////////
void TestGitConflictFilePick(void)
{
	CGitRepository		cRepository;
	CGitConflictFile	cFile;
	CChars				szRoot;

	szRoot.Init();
	MakeTestGitRepository(&szRoot, "GitFilePick");
	MakeTestGitConflict(szRoot.Text());
	cRepository.Init(szRoot.Text());
	cFile.Init(&cRepository);

	AssertFalse(RunTestGit(szRoot.Text(), "cherry-pick", "other", NULL));
	AssertTrue(ReadTestGitConflict(&cFile, &cRepository, "Main.cpp"));
	AssertInt(GOP_CherryPick, cRepository.GetOperation());
	AssertString("a\nb\nc\n", cFile.GetBase()->Text());
	AssertGitVersion(cFile.GetLeft(), &cRepository, GCS_Ours, "a\nours\nc\n", GCO_Current, "master", "master", "");
	AssertGitVersion(cFile.GetRight(), &cRepository, GCS_Theirs, "a\ntheirs\nc\n", GCO_Picked, "", "other", "Theirs");
	AssertTrue(cFile.WriteResult("a\nboth\nc\n", 9));
	ResolveTestGitConflict(&cFile, &cRepository, GCS_File);
	AssertTrue(RunTestGit(szRoot.Text(), "cherry-pick", "--continue", NULL));

	//Reverting Ours, which what was picked has since been joined with.
	AssertFalse(RunTestGit(szRoot.Text(), "revert", "HEAD~1", NULL));
	AssertTrue(ReadTestGitConflict(&cFile, &cRepository, "Main.cpp"));
	AssertInt(GOP_Revert, cRepository.GetOperation());
	AssertString("a\nours\nc\n", cFile.GetBase()->Text());
	AssertGitVersion(cFile.GetLeft(), &cRepository, GCS_Ours, "a\nboth\nc\n", GCO_Current, "master", "master", "");
	AssertGitVersion(cFile.GetRight(), &cRepository, GCS_Theirs, "a\nb\nc\n", GCO_Reverted, "", "HEAD~1", "Ours");

	//With no branch checked out the current side has only its commit.
	AssertTrue(RunTestGit(szRoot.Text(), "revert", "--abort", NULL));
	AssertTrue(RunTestGit(szRoot.Text(), "checkout", "-q", "--detach", "HEAD~1", NULL));
	AssertFalse(RunTestGit(szRoot.Text(), "cherry-pick", "other", NULL));
	AssertTrue(ReadTestGitConflict(&cFile, &cRepository, "Main.cpp"));
	AssertGitVersion(cFile.GetLeft(), &cRepository, GCS_Ours, "a\nours\nc\n", GCO_Current, "", "HEAD", "");

	cFile.Kill();
	cRepository.Kill();
	RemoveTestGitFolder(&szRoot);
}


//////////////////////////////////////////////////////////////////////////
//
// Changes put aside and put back over a commit that changed the same
// line: they are the left, known by their stash, which is dropped when the
// file is resolved.  The user's own unstash leaves nothing under way
// either: the left is still what was stashed, with no stash known.
//
//////////////////////////////////////////////////////////////////////////
void TestGitConflictFileUnstash(void)
{
	CGitRepository		cRepository;
	CGitConflictFile	cFile;
	CChars				szRoot;
	CChars				sz;

	szRoot.Init();
	sz.Init();
	MakeTestGitRepository(&szRoot, "GitFileUnstash");
	CommitTestGitFile(szRoot.Text(), "Main.cpp", "a\nb\nc\n", "First");
	cRepository.Init(szRoot.Text());
	cFile.Init(&cRepository);
	AssertTrue(cRepository.ReadStatus());

	WriteTestGitFile(szRoot.Text(), "Main.cpp", "a\nmine\nc\n");
	AssertTrue(StashTestGit(&cRepository));
	CommitTestGitFile(szRoot.Text(), "Main.cpp", "a\ncommitted\nc\n", "Second");
	AssertTrue(UnstashTestGit(&cRepository, true));
	AssertTrue(ReadTestGitConflict(&cFile, &cRepository, "Main.cpp"));
	AssertInt(GOP_None, cRepository.GetOperation());
	AssertInt(GCK_Text, cFile.GetKind());
	AssertString("a\nb\nc\n", cFile.GetBase()->Text());
	AssertGitVersion(cFile.GetLeft(), &cRepository, GCS_Theirs, "a\nmine\nc\n", GCO_Stashed, "", "refs/stash", "");
	AssertGitVersion(cFile.GetRight(), &cRepository, GCS_Ours, "a\ncommitted\nc\n", GCO_Current, "master", "master", "");
	AssertTrue(cFile.WriteResult("a\nmine and committed\nc\n", 23));
	ResolveTestGitConflict(&cFile, &cRepository, GCS_File);
	AssertTestGitFile("a\nmine and committed\nc\n", szRoot.Text(), "Main.cpp");
	AssertTrue(ReadTestGit(&sz, szRoot.Text(), "stash", "list", NULL));
	AssertString("", sz.Text());

	//A stash of the user's, put back in a terminal.
	AssertTrue(RunTestGit(szRoot.Text(), "reset", "-q", "--hard", NULL));
	WriteTestGitFile(szRoot.Text(), "Main.cpp", "a\ntheirs\nc\n");
	AssertTrue(RunTestGit(szRoot.Text(), "stash", "push", "-q", NULL));
	CommitTestGitFile(szRoot.Text(), "Main.cpp", "a\nthird\nc\n", "Third");
	AssertFalse(RunTestGit(szRoot.Text(), "stash", "pop", NULL));
	AssertTrue(ReadTestGitConflict(&cFile, &cRepository, "Main.cpp"));
	AssertString("a\ncommitted\nc\n", cFile.GetBase()->Text());
	AssertGitVersion(cFile.GetLeft(), &cRepository, GCS_Theirs, "a\ntheirs\nc\n", GCO_Stashed, "", NULL, "");
	AssertGitVersion(cFile.GetRight(), &cRepository, GCS_Ours, "a\nthird\nc\n", GCO_Current, "master", "master", "");

	cFile.Kill();
	cRepository.Kill();
	sz.Kill();
	RemoveTestGitFolder(&szRoot);
}


#define TEST_GIT_LONG	"one\ntwo\nthree\nfour\nfive\nsix\nseven\neight\nnine\nten\n"
#define TEST_GIT_OURS	"one\nours\nthree\nfour\nfive\nsix\nseven\neight\nnine\nten\n"
#define TEST_GIT_THEIRS	"one\ntheirs\nthree\nfour\nfive\nsix\nseven\neight\nnine\nten\n"


//////////////////////////////////////////////////////////////////////////
//
// A file one side renamed and both changed has its three versions at the
// new name.  One the two sides renamed differently is three names in
// conflict, with a version each and nothing to merge.
//
//////////////////////////////////////////////////////////////////////////
void TestGitConflictFileRenamed(void)
{
	CGitRepository		cRepository;
	CGitConflictFile	cFile;
	CChars				szRoot;

	szRoot.Init();
	MakeTestGitRepository(&szRoot, "GitFileRenamed");
	WriteTestGitFile(szRoot.Text(), "Apart.txt", TEST_GIT_LONG);
	CommitTestGitFile(szRoot.Text(), "Long.txt", TEST_GIT_LONG, "First");
	AssertTrue(RunTestGit(szRoot.Text(), "checkout", "-q", "-b", "topic", NULL));
	AssertTrue(RunTestGit(szRoot.Text(), "mv", "Apart.txt", "ApartTheirs.txt", NULL));
	CommitTestGitFile(szRoot.Text(), "Long.txt", TEST_GIT_THEIRS, "Theirs");
	AssertTrue(RunTestGit(szRoot.Text(), "checkout", "-q", "master", NULL));
	AssertTrue(RunTestGit(szRoot.Text(), "mv", "Apart.txt", "ApartOurs.txt", NULL));
	AssertTrue(RunTestGit(szRoot.Text(), "mv", "Long.txt", "Renamed.txt", NULL));
	CommitTestGitFile(szRoot.Text(), "Renamed.txt", TEST_GIT_OURS, "Ours");
	AssertFalse(RunTestGit(szRoot.Text(), "merge", "topic", NULL));
	cRepository.Init(szRoot.Text());
	cFile.Init(&cRepository);

	AssertTrue(ReadTestGitConflict(&cFile, &cRepository, "Renamed.txt"));
	AssertInt(GCK_Text, cFile.GetKind());
	AssertTrue(cFile.HasBase());
	AssertString(TEST_GIT_LONG, cFile.GetBase()->Text());
	AssertGitVersion(cFile.GetLeft(), &cRepository, GCS_Ours, TEST_GIT_OURS, GCO_Current, "master", "master", "");
	AssertGitVersion(cFile.GetRight(), &cRepository, GCS_Theirs, TEST_GIT_THEIRS, GCO_Merged, "topic", "topic", "");
	AssertFalse(ReadTestGitConflict(&cFile, &cRepository, "Long.txt"));

	//Each name has one version, which isn't read.
	AssertTrue(ReadTestGitConflict(&cFile, &cRepository, "Apart.txt"));
	AssertInt(GCK_RenamedApart, cFile.GetKind());
	AssertTrue(cFile.HasBase());
	AssertString("", cFile.GetBase()->Text());
	AssertFalse(cFile.GetLeft()->bExists);
	AssertFalse(cFile.GetRight()->bExists);
	AssertTrue(ReadTestGitConflict(&cFile, &cRepository, "ApartOurs.txt"));
	AssertInt(GCK_RenamedApart, cFile.GetKind());
	AssertFalse(cFile.HasBase());
	AssertTrue(cFile.GetLeft()->bExists);
	AssertFalse(cFile.GetRight()->bExists);
	AssertString("", cFile.GetLeft()->szText.Text());
	AssertTrue(ReadTestGitConflict(&cFile, &cRepository, "ApartTheirs.txt"));
	AssertInt(GCK_RenamedApart, cFile.GetKind());
	AssertFalse(cFile.GetLeft()->bExists);
	AssertTrue(cFile.GetRight()->bExists);

	cFile.Kill();
	cRepository.Kill();
	RemoveTestGitFolder(&szRoot);
}


//////////////////////////////////////////////////////////////////////////
//
// A version of szName that is what the index's mode szMode has, a link or
// a submodule's commit, naming the object szHash; committed.
//
//////////////////////////////////////////////////////////////////////////
static void CommitTestGitEntry(const char* szRoot, const char* szMode, const char* szHash, const char* szName, const char* szMessage)
{
	CChars	sz;

	sz.Init(szMode);
	sz.Append(',')->Append(szHash)->Append(',')->Append(szName);
	AssertTrue(RunTestGit(szRoot, "update-index", "--add", "--cacheinfo", sz.Text(), NULL));
	AssertTrue(RunTestGit(szRoot, "commit", "-q", "-m", szMessage, NULL));
	sz.Kill();
}


static void ReadTestGitHash(CChars* pszDest, const char* szRoot, const char* szCommand, const char* szArgument1, const char* szArgument2)
{
	AssertTrue(ReadTestGit(pszDest, szRoot, szCommand, szArgument1, szArgument2, NULL));
	pszDest->StripWhitespace(true);
}


//////////////////////////////////////////////////////////////////////////
//
// What isn't merged as text: a file with a zero byte in a version, a
// link, and a submodule's commit.  A byte that isn't UTF-8 is kept as it
// is, and so are a file's own carriage returns.
//
//////////////////////////////////////////////////////////////////////////
void TestGitConflictFileKinds(void)
{
	CGitRepository		cRepository;
	CGitConflictFile	cFile;
	CChars				szRoot;
	CChars				szFirst;
	CChars				szOurs;
	CChars				szTheirs;

	szRoot.Init();
	szFirst.Init();
	szOurs.Init();
	szTheirs.Init();
	MakeTestGitRepository(&szRoot, "GitFileKinds");
	WriteTestGitBytes(szRoot.Text(), "Binary.bin", "a\0b\n", 4);
	WriteTestGitFile(szRoot.Text(), "Late.bin", "a\nb\n");
	WriteTestGitFile(szRoot.Text(), "Latin.txt", "caf\xE9\nb\n");
	CommitTestGitFile(szRoot.Text(), "Windows.txt", "a\r\nb\r\nc\r\n", "First");
	ReadTestGitHash(&szFirst, szRoot.Text(), "rev-parse", "HEAD", NULL);
	ReadTestGitHash(&szOurs, szRoot.Text(), "hash-object", "-w", "Latin.txt");
	CommitTestGitEntry(szRoot.Text(), "120000", szOurs.Text(), "Link", "Link");
	CommitTestGitEntry(szRoot.Text(), "160000", szFirst.Text(), "Sub", "Submodule");

	AssertTrue(RunTestGit(szRoot.Text(), "checkout", "-q", "-b", "topic", NULL));
	WriteTestGitBytes(szRoot.Text(), "Binary.bin", "a\0theirs\n", 9);
	WriteTestGitBytes(szRoot.Text(), "Late.bin", "a\ntheirs\0\n", 10);
	WriteTestGitFile(szRoot.Text(), "Latin.txt", "caf\xE9\ntheirs\n");
	WriteTestGitFile(szRoot.Text(), "Windows.txt", "a\r\ntheirs\r\nc\r\n");
	AssertTrue(RunTestGit(szRoot.Text(), "add", "Binary.bin", "Late.bin", "Latin.txt", "Windows.txt", NULL));
	AssertTrue(RunTestGit(szRoot.Text(), "commit", "-q", "-m", "Theirs", NULL));
	ReadTestGitHash(&szTheirs, szRoot.Text(), "hash-object", "-w", "Latin.txt");
	CommitTestGitEntry(szRoot.Text(), "120000", szTheirs.Text(), "Link", "Their link");
	ReadTestGitHash(&szTheirs, szRoot.Text(), "rev-parse", "HEAD~1", NULL);
	CommitTestGitEntry(szRoot.Text(), "160000", szTheirs.Text(), "Sub", "Their submodule");

	AssertTrue(RunTestGit(szRoot.Text(), "checkout", "-q", "master", NULL));
	WriteTestGitBytes(szRoot.Text(), "Binary.bin", "a\0ours\n", 7);
	WriteTestGitFile(szRoot.Text(), "Late.bin", "a\nours\n");
	WriteTestGitFile(szRoot.Text(), "Latin.txt", "caf\xE9\nours\n");
	WriteTestGitFile(szRoot.Text(), "Windows.txt", "a\r\nours\r\nc\r\n");
	AssertTrue(RunTestGit(szRoot.Text(), "add", "Binary.bin", "Late.bin", "Latin.txt", "Windows.txt", NULL));
	AssertTrue(RunTestGit(szRoot.Text(), "commit", "-q", "-m", "Ours", NULL));
	ReadTestGitHash(&szOurs, szRoot.Text(), "hash-object", "-w", "Latin.txt");
	CommitTestGitEntry(szRoot.Text(), "120000", szOurs.Text(), "Link", "Our link");
	ReadTestGitHash(&szOurs, szRoot.Text(), "rev-parse", "HEAD~1", NULL);
	CommitTestGitEntry(szRoot.Text(), "160000", szOurs.Text(), "Sub", "Our submodule");
	AssertFalse(RunTestGit(szRoot.Text(), "merge", "topic", NULL));
	cRepository.Init(szRoot.Text());
	cFile.Init(&cRepository);

	//A zero byte in every version, and in one only.
	AssertTrue(ReadTestGitConflict(&cFile, &cRepository, "Binary.bin"));
	AssertInt(GCK_NotText, cFile.GetKind());
	AssertSize(7, cFile.GetLeft()->szText.Length());
	AssertTrue(ReadTestGitConflict(&cFile, &cRepository, "Late.bin"));
	AssertInt(GCK_NotText, cFile.GetKind());
	AssertSize(10, cFile.GetRight()->szText.Length());

	AssertTrue(ReadTestGitConflict(&cFile, &cRepository, "Latin.txt"));
	AssertInt(GCK_Text, cFile.GetKind());
	AssertString("caf\xE9\nb\n", cFile.GetBase()->Text());
	AssertString("caf\xE9\nours\n", cFile.GetLeft()->szText.Text());
	AssertString("caf\xE9\ntheirs\n", cFile.GetRight()->szText.Text());
	AssertTrue(cFile.WriteResult("caf\xE9\nboth\n", 10));
	ResolveTestGitConflict(&cFile, &cRepository, GCS_File);
	AssertTestGitFile("caf\xE9\nboth\n", szRoot.Text(), "Latin.txt");

	AssertTrue(ReadTestGitConflict(&cFile, &cRepository, "Windows.txt"));
	AssertInt(GCK_Text, cFile.GetKind());
	AssertString("a\r\nb\r\nc\r\n", cFile.GetBase()->Text());
	AssertString("a\r\nours\r\nc\r\n", cFile.GetLeft()->szText.Text());
	AssertString("a\r\ntheirs\r\nc\r\n", cFile.GetRight()->szText.Text());

	AssertTrue(ReadTestGitConflict(&cFile, &cRepository, "Link"));
	AssertInt(GCK_Link, cFile.GetKind());
	AssertTrue(cFile.GetLeft()->bExists);
	AssertString("", cFile.GetLeft()->szText.Text());
	AssertTrue(ReadTestGitConflict(&cFile, &cRepository, "Sub"));
	AssertInt(GCK_NotText, cFile.GetKind());
	AssertString("", cFile.GetRight()->szText.Text());

	cFile.Kill();
	cRepository.Kill();
	szTheirs.Kill();
	szOurs.Kill();
	szFirst.Kill();
	RemoveTestGitFolder(&szRoot);
}


//////////////////////////////////////////////////////////////////////////
//
// A file the repository keeps with line feeds and checks out with
// carriage returns too: its versions are read as they would be checked
// out, and a result written so is kept with line feeds.
//
//////////////////////////////////////////////////////////////////////////
void TestGitConflictFileLineEnds(void)
{
	CGitRepository		cRepository;
	CGitConflictFile	cFile;
	CChars				szRoot;
	CChars				sz;

	szRoot.Init();
	sz.Init();
	MakeTestGitRepository(&szRoot, "GitFileLineEnds");
	WriteTestGitFile(szRoot.Text(), ".gitattributes", "*.txt text eol=crlf\n");
	CommitTestGitFile(szRoot.Text(), "Windows.txt", "a\r\nb\r\nc\r\n", "First");
	AssertTrue(RunTestGit(szRoot.Text(), "checkout", "-q", "-b", "topic", NULL));
	CommitTestGitFile(szRoot.Text(), "Windows.txt", "a\r\ntheirs\r\nc\r\n", "Theirs");
	AssertTrue(RunTestGit(szRoot.Text(), "checkout", "-q", "master", NULL));
	CommitTestGitFile(szRoot.Text(), "Windows.txt", "a\r\nours\r\nc\r\n", "Ours");
	AssertTrue(ReadTestGit(&sz, szRoot.Text(), "cat-file", "-p", "HEAD:Windows.txt", NULL));
	AssertString("a\nours\nc\n", sz.Text());
	AssertFalse(RunTestGit(szRoot.Text(), "merge", "topic", NULL));
	cRepository.Init(szRoot.Text());
	cFile.Init(&cRepository);

	AssertTrue(ReadTestGitConflict(&cFile, &cRepository, "Windows.txt"));
	AssertInt(GCK_Text, cFile.GetKind());
	AssertString("a\r\nb\r\nc\r\n", cFile.GetBase()->Text());
	AssertString("a\r\nours\r\nc\r\n", cFile.GetLeft()->szText.Text());
	AssertString("a\r\ntheirs\r\nc\r\n", cFile.GetRight()->szText.Text());
	AssertTrue(cFile.WriteResult("a\r\nboth\r\nc\r\n", 12));
	ResolveTestGitConflict(&cFile, &cRepository, GCS_File);
	AssertTestGitFile("a\r\nboth\r\nc\r\n", szRoot.Text(), "Windows.txt");
	sz.Clear();
	AssertTrue(ReadTestGit(&sz, szRoot.Text(), "cat-file", "-p", ":Windows.txt", NULL));
	AssertString("a\nboth\nc\n", sz.Text());

	cFile.Kill();
	cRepository.Kill();
	sz.Kill();
	RemoveTestGitFolder(&szRoot);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestGitConflictFile(void)
{
	BeginTests();

	TestGitConflictFileMerge();
	TestGitConflictFileRebase("GitFileRebase", "--merge");
	TestGitConflictFileRebase("GitFileRebaseApply", "--apply");
	TestGitConflictFilePick();
	TestGitConflictFileUnstash();
	TestGitConflictFileRenamed();
	TestGitConflictFileKinds();
	TestGitConflictFileLineEnds();

	TestStatistics();
}

