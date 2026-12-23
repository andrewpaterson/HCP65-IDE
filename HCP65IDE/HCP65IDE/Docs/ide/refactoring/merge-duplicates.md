# Merge Duplicates

Refactor, Merge Duplicates..., with the caret on a function: every function whose body is the same as its is made one
with it.  One is kept.  The others are deleted and what called them calls it, or, where one can't be deleted, its body
becomes a call of the one kept.  It is also the fix of a [DuplicatedCode](../analysis.md) finding about whole bodies:
**Alt+Enter** on the finding in the Inspection Results tab.

```cpp
int Sum(int* aiValues, int iCount)
{
	int	iSum;
	int	i;

	iSum = 0;
	for (i = 0; i < iCount; i++)
	{
		iSum += aiValues[i] * 2;
	}
	return iSum;
}


int Total(int iNumber, int* aiData)
{
	int	iTotal;
	int	j;

	iTotal = 0;
	for (j = 0; j < iNumber; j++)
	{
		iTotal += aiData[j] * 2;
	}
	return iTotal;
}
```

`Total` is `Sum` with other names.  It goes, with its declaration and the comment above it, and `Total(3, aiValues)`
becomes `Sum(aiValues, 3)`: the parameters may be in another order, and each call's arguments are put in the kept
one's.  An argument a call left to its default is written where the kept function has no such default.

## The dialog

![The Merge Duplicates dialog: Keep: Sum (Tally.cpp:5), and a table of Sum, kept, AddUp, made a call since it is named without being called, Total, deleted with 2 calls changed, and SumShorts, left since asValues is short* and int* in Sum](../images/refactor-merge-duplicates-dialog.png)

**Keep** has the function to keep.  The one suggested is the one that most of the others can be made one with; of
those, the one that most can be deleted for, and then the one with the most calls.  The table says what becomes of each
of the others, and changes with Keep.  Take a function's tick out to leave it as it is.

### Literals that differ

![The Merge Duplicates dialog: Keep: Share, a table of ShareTwice and ShareThrice, deleted and given their values, and FarShare, left, then a table of the new parameters iValue, in place of 2 and 4, and iValue2, in place of 3 and 5](../images/refactor-merge-literals-dialog.png)

Copies whose literals differ are made one by giving the function kept a parameter in place of each:

```{.cpp .no-check}
int Share(int iWhole) { return iWhole / 2 + iWhole * 3 - 1; }
int ShareTwice(int iWhole) { return iWhole / 4 + iWhole * 3 - 1; }

// Merged: Share(9) is Share(9, 2), and ShareTwice(9) is Share(9, 4)
int Share(int iWhole, int iValue) { return iWhole / iValue + iWhole * 3 - 1; }
```

The new parameters are after the others, and every call of the function kept gives them what it had there.  The second
table has them, and their names can be changed in it: **Enter** or a double click on one.  Literals that are the same
as each other in every copy are one parameter.

There are at most two new parameters.  A copy that would take more is left, and so is one whose literal can't be a
variable where it is written: a `case`'s value, an array's size, or a string an array is given.

A function can't be given parameters if its address is taken, if it is virtual, or if it has a default value, so
another of the copies is kept then.

### What is checked

The change is one undo.  Before it is made, each file is compiled as it would be: if the changed calls wouldn't compile,
every copy is made a call instead and none is deleted.

## What is the same

Two bodies are the same when they are token for token the same but for the names of their parameters and local
variables, and for at most two literals ([above](#literals-that-differ)), and each other name in them is the same thing
in both.  A copy is left, and the dialog says why, when:

- its literals differ, and can't be parameters;
- a name means something else in it: `miCount` in another class is another field;
- a parameter or what it returns is of another type;
- it can't call the function kept: that is another class's member, private, `static` in another file, or in a library
  its project doesn't use;
- it is a constructor, a destructor, an operator or a template's, takes any number of arguments, or has a `static`
  variable or an `#if` in its body.

## What is only made a call

A function stays, its body a call of the one kept, when:

- it is virtual;
- its address is taken, or a documentation page, assembly or a file that doesn't parse names it;
- the function kept is virtual.  The call then names its class (`CTally::Spread(iTimes)`), so that it is that body
  that runs and not what overrides it;
- something that calls it couldn't call the function kept, or could get another function of that name instead.

A file that now calls the function kept is given an `#include` of its header if it has none.
