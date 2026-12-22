# Change Signature

**Ctrl+F6**, or Refactor, Change Signature...: a function's parameters added, removed, put in another order,
renamed, and given other types and default values; what it returns changed; and its name changed.  All of it
in every declaration and definition of the function, in the functions that override it and that it overrides,
in the members a template's body calls with it by one name, and in every call.

The caret can be on the function's name where it is declared, defined or called, or anywhere inside its
parentheses: on a parameter, or on an argument of a call.  From there the dialog opens with that parameter's row
selected.

## The dialog

```text
Name         [ Fill                         ]
Return type  [ int                          ]

  Type        | Name     | Default value | Value in calls
  ------------+----------+---------------+---------------
  int         | iAmount  |               |
  bool        | bForce   | false         |
  CGauge*     | pcGauge  |               | NULL          <- new
                                        [Add] [Remove] [Up] [Down]

  int Fill(int iAmount, bool bForce = false, CGauge* pcGauge)
```

The parameters are a table whose cells are edited where they are.  **Add** makes a new parameter's row;
**Remove** takes the selected one out, and **Up** and **Down** move it.  For a new parameter, **Value in calls** is
what the calls already there pass for it.  Under the table is the signature as it would be declared, changing as you
type.  **Refactor** isn't allowed while what is written can't be a signature, and the reason is shown.  Cancel
changes nothing.

Adding `int iTimes` to `Geometry::Detail::Twice`, passed 2 in its calls: before, the dialog, and after.

![CPoint::Init with the caret on Twice in miY = Detail::Twice(iY);](../images/refactor-change-signature-before.png)

![The Change Signature dialog for Twice: return type int, the parameters int i and the new int iTimes with 2 in calls, and int Geometry::Detail::Twice(int i, int iTimes) under them](../images/refactor-change-signature-dialog.png)

![After: the call is Detail::Twice(iY, 2)](../images/refactor-change-signature-after.png)

## What it changes

- **Each declaration and definition keeps what it wrote.**  A parameter that is kept stays as that file wrote
  it: its type as that file names it, its own name (unless it is renamed), its default value where it has one.
  A new parameter is its type and name, with its default value in the first declaration only.
- **What it returns** is changed where each declaration writes it.
- **To return nothing** (`void`), each definition's body is written to match: a `return` of a name, a literal or
  anything else that does nothing becomes `return;`, or goes if it is the body's last statement; what is
  returned that does something (a call, an assignment) stays as a statement, with `return;` after it; and
  `return a && F();` becomes an `if`.  Where the `return` was all an `if` or a loop ran, the statements that
  replace it are put in braces.  A `return` inside a lambda is the lambda's and is left.

  Afterwards what is left for you is listed in the [Build tab](../building.md#the-build-tab), after whatever it
  already shows, and counted on the status line ("2 things left to look at, in the Build tab."): a variable of
  the body that only the returns read (it is now assigned and never read), and a comment above a declaration or
  definition that says what it returned.  Each is a line with its place as the change left it, and a double
  click goes there, as it does to a build's message:

  ```text
  Paint.cpp:96:7: note: [ChangeSignature] bResult is now only assigned in Settle.
  Paint.cpp:88:1: note: [ChangeSignature] This comment says what Settle returned.
  ```
- **The name** is changed by [Rename](rename.md), after the rest.
- **A renamed parameter** is renamed in the body of each definition too, and a parameter ends up with one name
  everywhere.
- **Each call's arguments** are put in the new order; a removed one is taken out; a new one is the value given
  for it, or nothing if it has a default value and nothing comes after it.  An argument a call left to its
  default value stays left out where it still can be, and is written out where an argument now follows it.
  A call keeps its layout: an argument that is kept keeps what was written before it (its comma, and a new line
  where it started one), and a call none of whose arguments change isn't touched.
- **A constructor's calls** include every place an object of its class is made with arguments: a variable's
  `(` and `{`, `new`, a temporary, a base class's and a member's initialiser.  These are found by how many
  arguments they have.  An object made with no brackets (`CLid cLid;`, `new CLid`) is given them when it gets
  an argument.
- **A documentation page's reference** that writes the parameters (`CShape::Init(int)` in the page's square
  brackets) is written with the new ones' types when they change.  One that names only the function, [`CShape::Init`], still names it and is
  left; neither stands in the way.
- **Hand written assembly**: a function's label has its parameters' types in it where it is overloaded or isn't a
  member.  The compiler is asked for each changed function's label before and after, for each processor (an
  `int` is 2 bytes on one and 4 on the other), and the labels are changed from one to the other.

```{.cpp .no-check}
// Before                                    // After: iAmount and bForce swapped, pcGauge added (NULL in calls)
int CTank::Fill(int iAmount, bool bForce)    int CTank::Fill(bool bForce, int iAmount, CGauge* pcGauge)

cTank.Fill(3, true);                         cTank.Fill(true, 3, NULL);
pcTank->Fill(iLevel);                        pcTank->Fill(false, iLevel, NULL);
```

```{.cpp .no-check}
// Before                                    // After: it returns nothing
bool CTank::Drain(int iLevel)                void CTank::Drain(int iLevel)
{                                            {
	if (iLevel < 0)                              	if (iLevel < 0)
	{                                            	{
		return false;                            		return;
	}                                            	}
	if (iLevel == 0)                             	if (iLevel == 0)
		return Flush();                          	{
	return mbOpen && Flush();                    		Flush();
}                                            		return;
                                             	}
                                             	if (mbOpen)
                                             	{
                                             		Flush();
                                             	}
                                             }
```

## Problems Detected

What would go wrong is listed first, and **Continue** goes ahead anyway:

- a removed parameter that a body still uses;
- the function named without being called (its address taken: what it is used as there isn't changed);
- the function's name in the code of a file that didn't parse: a call or a definition there isn't changed;
- an argument taken out of a call that does something (a call, an assignment), which goes with it;
- a parameter with a default value before one without;
- a new parameter with no value for the calls there are;
- another function of the same name that already has the new parameters;
- a call whose value is used, when the function is to return nothing;
- a `return` of its body that a macro makes, when the function is to return nothing: it isn't rewritten.

## Unify Parameter Names

Refactor, Unify Parameter Names: the function's parameters are named in every declaration and definition as they
are named where the caret is.  On the declaration, the definition takes the declaration's names; on the
definition, the declaration takes the definition's; on a call, the first declaration's are used.  A definition's
body uses the new names too.  It is Change Signature with nothing changed but the names, and the status line says what
was done, or that they are the same already.

## Not done

- An explicit specialisation of a function template is another symbol to the index, and isn't changed with the
  template.
- A function type the function is assigned to elsewhere (a pointer to it) is left, and said.
