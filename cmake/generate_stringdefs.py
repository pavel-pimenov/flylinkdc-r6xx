#!/usr/bin/env python3
"""Generate StringDefs.cpp from client/StringDefs.h on POSIX.

Port of MakeDefs/MakeDefs.cpp (MSVC custom build step in client_2022.vcxproj).
"""

import sys


def to_resource_name(ident):
    out = []
    cap = True
    for ch in ident:
        if ch == '_':
            cap = True
        elif cap:
            out.append(ch)
            cap = False
        else:
            out.append(ch.lower())
    return ''.join(out)


def main():
    if len(sys.argv) != 3:
        sys.stderr.write('Usage: generate_stringdefs.py <StringDefs.h> <out StringDefs.cpp>\n')
        return 1

    src_path, out_path = sys.argv[1], sys.argv[2]
    with open(src_path, 'r', encoding='utf-8-sig') as f:
        lines = f.read().replace('\r', '').split('\n')

    var_str = ''
    var_name = ''
    prolog = ''
    entries = []
    names = []

    for line in lines:
        k = line.find('// @Strings: ')
        if k != -1:
            var_str = line[k + 13:]
            continue
        k = line.find('// @Names: ')
        if k != -1:
            var_name = line[k + 11:]
            continue
        if '// @DontAdd' in line:
            continue
        k = line.find('// @Prolog: ')
        if k != -1:
            prolog += line[k + 12:] + '\n'
            continue
        if len(line) < 5:
            continue

        comma = line.find(',')
        cstart = line.find('// ')
        if comma == -1 or cstart == -1:
            continue
        ident = line.lstrip(' \t')[:comma].strip()
        def_literal = line[cstart + 3:].strip()
        entries.append(def_literal)
        names.append(to_resource_name(ident))

    if not var_str or not var_name:
        sys.stderr.write('No @Strings or @Names found\n')
        return 2

    if not prolog:
        prolog = '#include "stdinc.h"\n#include "ResourceManager.h"\n'

    with open(out_path, 'w', encoding='utf-8', newline='\n') as f:
        f.write(prolog)
        f.write('\n' + var_str + ' = {\n')
        f.write(',\n'.join('    ' + e for e in entries))
        f.write('\n};\n\n' + var_name + ' = {\n')
        f.write(',\n'.join('    "' + n + '"' for n in names))
        f.write('\n};\n')

    return 0


if __name__ == '__main__':
    sys.exit(main())
