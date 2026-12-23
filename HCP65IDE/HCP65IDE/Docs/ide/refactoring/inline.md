# Inline

**Ctrl+Alt+N**, or Refactor, Inline..., is one command for whatever the caret is on: a local variable, a
constant, a function or a macro.  Each is replaced by what it stands for, the inverse of Introduce and Extract.

## Inline a variable

A function's own variable that has one value is taken out, and its value written wherever it was used.  Its value
is what its declaration gives it (`int iCount = Count();`) or, as the house style declares locals at the top of a
function, what the one statement that assigns it gives it (`iCount = Count();`).  The declaration and that
statement go.  The value gets brackets where the expression it goes into would otherwise take it apart: `iSum * 2`
for an `iSum` of `iA + iB` becomes `(iA + iB) * 2`.

Refused:

- a variable that is assigned more than once, or changed some other way: `++`, `+=`, its address taken, bound to a
  reference that isn't const, or a function that isn't const called on it (the compiler says which);
- one declared with others in one declaration;
- one used before it has its value, or assigned in a block its uses are outside;
- one assigned by a statement that doesn't always run (an `if`'s, a loop's or a `case`'s).

Problems Detected first: a value that does something (a call, an assignment) and would be done more than once, or
not at all, or each time a loop it is used in runs; a variable the value reads that is changed between the value
and a use of it.

## Inline a constant

A `const` variable of a file or a class, whose value is a constant, is written where it is used (not an
enumerator; a `#define` is a [macro](#inline-a-macro)).  The dialog asks:

| Inline | What happens |
|---|---|
| All uses, and take the constant out | Every use gets the value, and the constant goes. |
| This use only | Only the use at the caret. |

## Inline a function

The function's body is written where it is called, at every call or at the one at the caret.  The dialog asks:

| Inline | What happens |
|---|---|
| All calls, and take the function out | Every call is inlined, and the function's declarations and definition go. |
| All calls, and keep the function | Every call is inlined; the function stays. |
| This call only | Only the call at the caret (offered when the caret is on a call). |

- A function whose body is `return <expression>;` can go anywhere it is called: the call becomes the expression, in
  brackets where what it goes into would take it apart.
- A function with statements is written where its call is a statement by itself, or all of what a statement
  assigns or returns: its statements go there at that statement's indent, and what it returned is assigned,
  returned or dropped.  Its own variables are declared with the declarations of the function it goes into; one whose
  name that function uses, or that would hide a variable the call names, is numbered (`i2`).
- A call of a function with statements that is part of a bigger expression is taken out of it: the statements go
  before the statement the call is in, what it returned goes in a variable (named as Introduce Variable would
  name it), and the variable is written where the call was.  Only where the statement always makes the call, and
  once: an expression statement, a `return`, an `if`'s condition, in braces and on a line of its own; not after
  `&&` or `||`, in the arms of `?:`, after a comma, or in a loop's condition.
- A parameter the body changes (passed by value) gets a variable of its own where it is inlined, given the
  argument before the statements; it is numbered if the name is taken.  One passed by reference is the argument
  itself.
- In the body, each parameter becomes the call's argument, in brackets where it is more than one thing and is an
  operand.  `->` on a parameter given as `&cOther` is `.` on `cOther`, unless its class has an `operator &` of its
  own.  A member named alone gets the call's object before it (`cTank.miLevel`, `pcTank->Fill()`), `this`
  becomes the object (its address, or what its `->` gives if it is a [`Ptr`]), and a type or constant of the class gets
  the class's name.  So does a static member, where the call is outside the class.  A class template's member inlined
  outside the template has the template's parameters replaced by the instance's arguments (`CSlot<long>::SItem`).
  The types of the variables declared where it goes, for what it returned and for a parameter it changes, are
  written the same way.

```{.cpp .no-check}
// Before: Ctrl+Alt+N on Scaled, all calls
int CPump::Scaled(int i)
{
	return miLimit * (i + 1);
}

int CPump::Total(int i)
{
	return miCount + Scaled(i);
}

// After
int CPump::Total(int i)
{
	return miCount + (miLimit * (i + 1));
}
```

### A function that returns before its end

What its returns become depends on the call:

| The call | Its returns |
|---|---|
| `return Find(i);` | Stay as they are. |
| `Report();`, the last thing a function that returns nothing does | Each is `return;`. |
| `Report();`, the last thing in a loop, if no return is in a loop of its own | Each is `continue;`. |
| `return !IsFull();` | Each returns the opposite. |
| `if (!IsFull()) { return false; }` (or a `break` or `continue`, with no `else`) | Each that would run the branch is the branch, where the function returns only `true` and `false` before its end. |
| Any other | Each sets what the call's value goes in, and the body has one way out. |

For the last, what follows an `if` that returned goes in its other branch.  A return in a loop or a `switch` is a
`break`, and what follows is run only if nothing was returned.  That is asked of the value itself where it can say
(a `bool` that is only `true` when found, a pointer that is [`NULL`] when not), or of a new variable, `bFinished`.

```{.cpp .no-check}
// Before: Ctrl+Alt+N on Find
int CList::Find(int iValue)
{
	int	i;

	for (i = 0; i < miCount; i++)
	{
		if (maiValues[i] == iValue)
		{
			return i;
		}
	}
	return NOT_FOUND;
}

int Place(CList* pcList, int iValue)
{
	int	iAt;

	iAt = pcList->Find(iValue);
	return iAt * 2;
}

// After
int Place(CList* pcList, int iValue)
{
	int	iAt;
	int	i;

	iAt = NOT_FOUND;
	for (i = 0; i < pcList->miCount; i++)
	{
		if (pcList->maiValues[i] == iValue)
		{
			iAt = i;
			break;
		}
	}
	return iAt * 2;
}
```

A return that a macro makes ([`ReturnOnFalse`]), or a body with an `#if` in it, can only be written with its returns
as they are.  Such a function is inlined at `return Find(i);`; its other calls stay calls.

A body that declares a variable after its first statements is written in braces, so that the variable ends where it
did.

### Into another file

Each file the body goes into is given an `#include` of the solution's header for each thing the body names, macros and
what they expand to included.  A header the file already has, directly or through another, isn't added.  One undo takes
back the body and the `#include`s.

For a thing of the compiler's, [`strlen`] or [`INT_MAX`], the file is given the `<>` `#include` that brings it, of those the
function's own file has.

### What isn't inlined

Refused: a virtual function; a recursive one; one with a `goto` or a label; one that takes any number of arguments
(`...`); a constructor, destructor or operator; and a function template.  In a program built with exceptions also: a
function whose body is a function-try-block (its handlers can't be written where it is called), and one with an
exception specification (`noexcept`, `throw()`, `throw(A, B)`) whose body may throw, by a call, a `new` or a
`throw`, since inlined the exception would no longer stop at it.

Problems Detected first:

- a call that is part of an expression it can't be taken out of, or whose returns can't be written there (it stays a
  call, and the function isn't taken out);
- an argument that does something and would be written more than once, or not at all, or only after a return that may
  stop it being run;
- a member, of any object, named where the call can't name it: a private one outside its class, and a protected one
  outside the classes that derive from it, or of an object that isn't of the calling function's class; and a type
  that can't be named there, of a variable that would be declared for it;
- a class template's parameters, where the call doesn't say what they are;
- a name the body uses that is another at the call: a variable of the calling function has it, or a member of its class;
- a member the body names that a class derived from its own has another of, where the call is in that class or on an
  object of it;
- a `static` variable of its own that keeps its value from one call to the next, as each copy of the body would have its
  own, unless there is one call and the function is taken out;
- one of its variables that would be numbered, but that a macro names or that is in a body with an `#if`, so not every
  place it is named can be changed;
- a thing the body names that a file it goes into can't have: one that is the function's own source file's (a `static`
  function, or a type, a variable or a `#define` that no header has), or one whose header `#include`s that file;
- a thing the body names that its file declares only after the call;
- where it is to be taken out, a place it is named without being called.

## Inline a macro

On a macro's name, at its `#define` or a use: the use at the caret, or every use, is replaced by what the
preprocessor would make of it (its arguments put in its body, `#` and `##` done).

| Inline | What happens |
|---|---|
| All uses, and take the #define out | Every use is expanded, and the `#define` goes. |
| This use only | Only the use at the caret. |

Refused for a macro an `#if`, `#ifdef` or `#undef` names, or one defined more than once; every use is refused
too for one a use of which `##` pasting makes, as its `#define` must stay.  To turn a macro into a
constant or a function instead, see [Convert Macro](convert.md#convert-macro).
