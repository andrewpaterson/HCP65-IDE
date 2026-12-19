"""What radial.py labels its lines with, read as text from a class's header and source: its own fields, the member
functions whose declarations or bodies name another class, and those overriding an ancestor's virtuals.  A
prototype's stand-in for the index (IndexLib's CClassQuery has the fields; the code model the callers), so it doesn't
expand macros (CONSTRUCTABLE's functions aren't seen) or follow includes.

    python3 headers.py <header> <class>      prints the class's fields, a type and a name a line"""
import re
import sys

KEYWORDS = ('friend ', 'typedef ', 'using ', 'enum ', 'class ', 'struct ', 'public', 'protected', 'private', 'return ',
            'static_assert', 'template')


def read(path):
    with open(path, encoding='utf-8', errors='replace') as file:
        return file.read()


def class_body(text, name):
    start = re.search(r'^(class|struct)\s+' + re.escape(name) + r'\b[^;]*?\{', text, re.M)
    if not start:
        return ''
    depth, i = 1, start.end()
    body = []
    while i < len(text) and depth:
        c = text[i]
        if c == '{':
            depth += 1
        elif c == '}':
            depth -= 1
        if depth == 1 and c not in '{}':
            body.append(c)
        elif depth == 1 and c == '}':
            body.append(';')      # an inline function's body ends its declaration
        i += 1
    return ''.join(body)


def typedefs(header):
    """{alias: what it names} of the header's typedefs."""
    text = read(header)
    return {m.group(2): ' '.join(m.group(1).split())
            for m in re.finditer(r'^\s*typedef\s+([^;]+?)\s+([A-Za-z_]\w*)\s*;', text, re.M)}


def fields(header, name):
    """[(type, name)] of name's own non-static fields."""
    text = read(header)
    text = re.sub(r'//[^\n]*', '', text)
    text = re.sub(r'/\*.*?\*/', '', text, flags=re.S)
    text = re.sub(r'^\s*#[^\n]*', '', text, flags=re.M)
    found = []
    for statement in class_body(text, name).split(';'):
        statement = ' '.join(statement.split())
        statement = re.sub(r'^(public|protected|private)\s*:\s*', '', statement)
        if not statement or '(' in statement or statement.startswith(KEYWORDS) or 'static ' in statement:
            continue
        match = re.match(r'(.+?)\s*\b([A-Za-z_]\w*)\s*(\[[^\]]*\])?\s*(=.*)?$', statement)
        if match:
            found.append((match.group(1).replace(' *', '*').strip() + (match.group(3) or ''), match.group(2)))
    return found


def strip(text):
    text = re.sub(r'//[^\n]*', '', text)
    text = re.sub(r'/\*.*?\*/', '', text, flags=re.S)
    return re.sub(r'"(\\.|[^"\\])*"', '""', text)


def callers(files, name, target, most=3):
    """name's member functions whose bodies name target, the most namings first: [(function, count)]."""
    counts = {}
    for path in files:
        try:
            text = strip(read(path))
        except OSError:
            continue
        for match in re.finditer(r'\b' + re.escape(name) + r'(?:<[^<>]*>)?::(~?[A-Za-z_]\w*)\s*\(', text):
            # The body: the first '{' after the parameters' ')', unless a ';' comes first (a declaration).
            i = match.end()
            depth = 1
            while i < len(text) and depth:
                depth += {'(': 1, ')': -1}.get(text[i], 0)
                i += 1
            brace = text.find('{', i)
            semicolon = text.find(';', i)
            if brace < 0 or (0 <= semicolon < brace):
                continue
            depth, j = 1, brace + 1
            while j < len(text) and depth:
                depth += {'{': 1, '}': -1}.get(text[j], 0)
                j += 1
            found = len(re.findall(r'\b' + re.escape(target) + r'\b', text[brace:j]))
            if found:
                function = match.group(1) + '()'
                counts[function] = counts.get(function, 0) + found
    return sorted(counts.items(), key=lambda item: (-item[1], item[0]))[:most]


def declarers(header, name, target, most=3):
    """name's member functions whose declarations (return type, parameters) name target, the most namings first:
    [(function, count)]."""
    text = strip(read(header))
    text = re.sub(r'^\s*#[^\n]*', '', text, flags=re.M)
    counts = {}
    for statement in class_body(text, name).split(';'):
        statement = ' '.join(statement.split())
        statement = re.sub(r'^(public|protected|private)\s*:\s*', '', statement)
        function = re.search(r'(~?[A-Za-z_]\w*|operator\s*\S+)\s*\(', statement)
        if not function or statement.startswith(('friend ', 'typedef ', 'using ')):
            continue
        found = len(re.findall(r'\b' + re.escape(target) + r'\b', statement))
        if found:
            key = function.group(1) + '()'
            counts[key] = counts.get(key, 0) + found
    return sorted(counts.items(), key=lambda item: (-item[1], item[0]))[:most]


def declared_functions(header, name, virtual_only=False):
    """The names of the member functions name's class body declares (only those declared virtual, with
    virtual_only); macros (names all in capitals) left out."""
    text = strip(read(header))
    text = re.sub(r'^\s*#[^\n]*', '', text, flags=re.M)
    found = []
    for statement in class_body(text, name).split(';'):
        statement = ' '.join(statement.split())
        statement = re.sub(r'^(public|protected|private)\s*:\s*', '', statement)
        if statement.startswith(('friend ', 'typedef ', 'using ')):
            continue
        function = re.search(r'(~?[A-Za-z_]\w*)\s*\(', statement)
        if not function or function.group(1).isupper() or function.group(1) in found:
            continue
        if virtual_only and not re.search(r'\bvirtual\b', statement):
            continue
        found.append(function.group(1))
    return found


def overriders(header, name, ancestor_header, ancestor, most=3):
    """name's member functions also declared by ancestor (those overriding its virtuals), in name's order."""
    theirs = set(declared_functions(ancestor_header, ancestor, True)) - {'~' + ancestor}
    return [f + '()' for f in declared_functions(header, name) if f in theirs][:most]


if __name__ == '__main__':
    for kind, field in fields(sys.argv[1], sys.argv[2]):
        print(f'{kind}\t{field}')
