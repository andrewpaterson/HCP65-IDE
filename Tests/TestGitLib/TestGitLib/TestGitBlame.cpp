#include <string.h>
#include "BaseLib/FileUtil.h"
#include "GitLib/GitBlame.h"
#include "GitLib/GitRepository.h"
#include "TestLib/Assert.h"


#define TEST_GIT_BLAME_REPOSITORY	"Output" _FS_ "GitBlame"


bool RunTestGit(const char* szRepository, ...);
void WriteTestGitFile(const char* szFolder, const char* szName, const char* szText);


//////////////////////////////////////////////////////////////////////////
//
// A commit's date as FormatGitDate writes it.
//
//////////////////////////////////////////////////////////////////////////
void AssertGitDate(const char* szExpected, int64 iTime, int32 iZone, bool bTime)
{
	CChars	szDate;

	szDate.Init();
	FormatGitDate(iTime, iZone, bTime, &szDate);
	AssertString(szExpected, szDate.Text());
	szDate.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Porcelain blame read: a commit's details come the first time it is
// seen, its later lines only its header; git's commit of '0's is the
// uncommitted lines'.  What isn't porcelain is refused.
//
//////////////////////////////////////////////////////////////////////////
void TestGitBlameParse(void)
{
	CGitBlame			cBlame;
	SGitBlameCommit*	psCommit;
	const char*			szOutput;

	szOutput =
		"1111111111111111111111111111111111111111 1 1 2\n"
		"author Ann Example\n"
		"author-mail <ann@example.com>\n"
		"author-time 1767225600\n"
		"author-tz +0200\n"
		"committer Ann Example\n"
		"committer-mail <ann@example.com>\n"
		"committer-time 1767225600\n"
		"committer-tz +0200\n"
		"summary First commit\n"
		"boundary\n"
		"filename Main.cpp\n"
		"\tint a;\n"
		"1111111111111111111111111111111111111111 2 2\n"
		"\tint b;\n"
		"0000000000000000000000000000000000000000 3 3 1\n"
		"author Not Committed Yet\n"
		"author-mail <not.committed.yet>\n"
		"author-time 1767312000\n"
		"author-tz -0130\n"
		"summary Version of Main.cpp from Main.cpp\n"
		"previous 1111111111111111111111111111111111111111 Old Main.cpp\n"
		"filename Main.cpp\n"
		"\tint c;\n"
		"1111111111111111111111111111111111111111 3 4 1\n"
		"filename Main.cpp\n"
		"\t\n";

	cBlame.Init();
	AssertTrue(cBlame.Parse(szOutput));
	AssertTrue(cBlame.IsBlamed());
	AssertSize(4, cBlame.NumLines());
	AssertSize(2, cBlame.NumCommits());
	AssertString("int a;\nint b;\nint c;\n\n", cBlame.GetText());

	psCommit = cBlame.GetLineCommit(0);
	AssertString("1111111111111111111111111111111111111111", psCommit->szHash.Text());
	AssertString("Ann Example", psCommit->szAuthor.Text());
	AssertString("<ann@example.com>", psCommit->szAuthorMail.Text());
	AssertLong(1767225600LL, psCommit->iAuthorTime);
	AssertInt(120, psCommit->iAuthorZone);
	AssertString("First commit", psCommit->szSummary.Text());
	AssertFalse(psCommit->bUncommitted);
	AssertString("Main.cpp", psCommit->szPath.Text());
	AssertString("", psCommit->szPrevious.Text());
	AssertString("", psCommit->szPreviousPath.Text());
	AssertTrue(cBlame.GetLineCommit(1) == psCommit);
	AssertTrue(cBlame.GetLineCommit(3) == psCommit);

	psCommit = cBlame.GetLineCommit(2);
	AssertTrue(psCommit->bUncommitted);
	AssertInt(-90, psCommit->iAuthorZone);
	AssertString("1111111111111111111111111111111111111111", psCommit->szPrevious.Text());
	AssertString("Old Main.cpp", psCommit->szPreviousPath.Text());
	AssertTrue(cBlame.GetLineCommit(4) == NULL);
	AssertSize(0, cBlame.GetLineCommitIndex(3));
	AssertSize(1, cBlame.GetLineCommitIndex(2));
	AssertSize(MAX_SIZE, cBlame.GetLineCommitIndex(4));

	//Not porcelain, or a header without its line: nothing is kept.
	AssertFalse(cBlame.Parse("fatal: no such path\n"));
	AssertFalse(cBlame.IsBlamed());
	AssertSize(0, cBlame.NumLines());
	AssertFalse(cBlame.Parse("1111111111111111111111111111111111111111 1 1 1\nauthor A\n"));
	AssertSize(0, cBlame.NumCommits());
	AssertTrue(cBlame.Parse(""));
	AssertSize(0, cBlame.NumLines());
	cBlame.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// An editor's text matched with the blamed text: unchanged lines are the
// blamed lines in step, added and changed lines have none.
//
//////////////////////////////////////////////////////////////////////////
void TestGitBlameMapLines(void)
{
	CGitBlame	cBlame;
	CArraySize	auiLines;
	const char*	szText;

	cBlame.Init();
	auiLines.Init();
	AssertTrue(cBlame.Parse(
		"1111111111111111111111111111111111111111 1 1 3\n"
		"author A\n"
		"summary S\n"
		"filename F\n"
		"\ta\n"
		"1111111111111111111111111111111111111111 2 2\n"
		"\tb\n"
		"1111111111111111111111111111111111111111 3 3\n"
		"\tc\n"));

	//As blamed: the empty line after the last line feed has none.
	szText = "a\nb\nc\n";
	cBlame.MapLines(szText, strlen(szText), &auiLines);
	AssertSize(4, auiLines.NumElements());
	AssertSize(0, auiLines.GetValue(0));
	AssertSize(1, auiLines.GetValue(1));
	AssertSize(2, auiLines.GetValue(2));
	AssertSize(MAX_SIZE, auiLines.GetValue(3));

	//A line added above b, and c changed.
	szText = "a\nnew\nb\nC\n";
	cBlame.MapLines(szText, strlen(szText), &auiLines);
	AssertSize(5, auiLines.NumElements());
	AssertSize(0, auiLines.GetValue(0));
	AssertSize(MAX_SIZE, auiLines.GetValue(1));
	AssertSize(1, auiLines.GetValue(2));
	AssertSize(MAX_SIZE, auiLines.GetValue(3));

	//a removed: b and c move up.
	szText = "b\nc";
	cBlame.MapLines(szText, strlen(szText), &auiLines);
	AssertSize(2, auiLines.NumElements());
	AssertSize(1, auiLines.GetValue(0));
	AssertSize(2, auiLines.GetValue(1));

	auiLines.Kill();
	cBlame.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Dates in the author's time zone, across a day's end, a leap day and
// before 1970.
//
//////////////////////////////////////////////////////////////////////////
void TestGitBlameDates(void)
{
	AssertGitDate("1970-01-01", 0, 0, false);
	AssertGitDate("1970-01-01 00:00", 0, 0, true);
	AssertGitDate("2026-01-01 02:00", 1767225600LL, 120, true);
	AssertGitDate("2025-12-31 22:30", 1767225600LL, -90, true);
	AssertGitDate("2024-02-29", 1709208000LL, 0, false);
	AssertGitDate("1969-12-31 23:59", -60, 0, true);
}


//////////////////////////////////////////////////////////////////////////
//
// A file blamed in a repository: its first commit's lines, a second
// author's line, and a line changed in the work tree since, which is
// uncommitted.  Each commit's parent is kept.  An untracked file can't be
// blamed; a renamed one's lines are blamed in its old name.
//
//////////////////////////////////////////////////////////////////////////
void TestGitBlameRepository(void)
{
	CFileUtil			cFileUtil;
	CChars				szRoot;
	CGitBlame			cBlame;
	SGitBlameCommit*	psFirst;
	SGitBlameCommit*	psSecond;

	szRoot.Init(TEST_GIT_BLAME_REPOSITORY);
	cFileUtil.FullPath(&szRoot);
	NormaliseGitPath(&szRoot);
	cFileUtil.RemoveDir(szRoot.Text());
	AssertTrue(cFileUtil.MakeDirs(false, szRoot.Text(), NULL));

	AssertTrue(RunTestGit(szRoot.Text(), "init", "-q", "--initial-branch=master", NULL));
	AssertTrue(RunTestGit(szRoot.Text(), "config", "core.autocrlf", "false", NULL));
	WriteTestGitFile(szRoot.Text(), "Main.cpp", "a\nb\nc\n");
	AssertTrue(RunTestGit(szRoot.Text(), "add", "-A", NULL));
	AssertTrue(RunTestGit(szRoot.Text(), "commit", "-q", "-m", "First", "--date=2026-01-02T03:04:05+0200", NULL));
	WriteTestGitFile(szRoot.Text(), "Main.cpp", "a\nB\nc\n");
	AssertTrue(RunTestGit(szRoot.Text(), "commit", "-q", "-a", "-m", "Second\n\nMore of it.", "--author=Other <other@example.com>", "--date=2026-03-04T05:06:07+0000", NULL));
	WriteTestGitFile(szRoot.Text(), "Main.cpp", "a\nB\nC\n");
	WriteTestGitFile(szRoot.Text(), "New.cpp", "x\n");

	cBlame.Init();
	AssertTrue(cBlame.Start(szRoot.Text(), "Main.cpp"));
	AssertTrue(cBlame.IsRunning());
	AssertFalse(cBlame.Start(szRoot.Text(), "Main.cpp"));
	while (cBlame.Poll())
	{
	}
	AssertFalse(cBlame.IsRunning());
	AssertTrue(cBlame.IsBlamed());
	AssertSize(3, cBlame.NumLines());
	AssertSize(3, cBlame.NumCommits());
	AssertString("a\nB\nC\n", cBlame.GetText());

	psFirst = cBlame.GetLineCommit(0);
	AssertString("Test", psFirst->szAuthor.Text());
	AssertString("<test@example.com>", psFirst->szAuthorMail.Text());
	AssertString("First", psFirst->szSummary.Text());
	AssertInt(120, psFirst->iAuthorZone);
	AssertGitDate("2026-01-02 03:04", psFirst->iAuthorTime, psFirst->iAuthorZone, true);
	AssertSize(40, psFirst->szHash.Length());

	AssertString("", psFirst->szPrevious.Text());

	psSecond = cBlame.GetLineCommit(1);
	AssertString("Other", psSecond->szAuthor.Text());
	AssertString("Second", psSecond->szSummary.Text());
	AssertFalse(psSecond->bUncommitted);
	AssertString(psFirst->szHash.Text(), psSecond->szPrevious.Text());
	AssertString("Main.cpp", psSecond->szPreviousPath.Text());
	AssertString("Main.cpp", psSecond->szPath.Text());
	AssertTrue(cBlame.GetLineCommit(2)->bUncommitted);

	//Waited for, and an untracked file.
	AssertTrue(cBlame.Run(szRoot.Text(), "Main.cpp"));
	AssertSize(3, cBlame.NumLines());
	AssertFalse(cBlame.Run(szRoot.Text(), "New.cpp"));
	AssertFalse(cBlame.IsBlamed());
	AssertSize(0, cBlame.NumLines());

	//Renamed since: the lines are blamed in the file as it was named then.
	AssertTrue(RunTestGit(szRoot.Text(), "mv", "Main.cpp", "Moved.cpp", NULL));
	AssertTrue(RunTestGit(szRoot.Text(), "commit", "-q", "-m", "Third", NULL));
	AssertTrue(cBlame.Run(szRoot.Text(), "Moved.cpp"));
	AssertSize(3, cBlame.NumLines());
	AssertString("First", cBlame.GetLineCommit(0)->szSummary.Text());
	AssertString("Main.cpp", cBlame.GetLineCommit(0)->szPath.Text());
	AssertString("Second", cBlame.GetLineCommit(1)->szSummary.Text());
	AssertTrue(cBlame.GetLineCommit(2)->bUncommitted);
	cBlame.Kill();

	cFileUtil.RemoveDir(szRoot.Text());
	szRoot.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestGitBlame(void)
{
	BeginTests();

	TestGitBlameParse();
	TestGitBlameMapLines();
	TestGitBlameDates();
	TestGitBlameRepository();

	TestStatistics();
}
