import contextlib, fcntl, json, os, re, sys
# usage: rename_syms.py old=new ...   (applies by name to us/eu/jp symbols.txt and targets.json names)
#        rename_syms.py --flags NAME@0xADDR 'scope:local data:string_table'
#            (appends missing flags to the symbols.txt line(s) of NAME at ADDR)
#        rename_syms.py --labels
#            (writes the `function` label of every targets.json row anew from its symbol)
# All read-modify-writes of config/*/symbols.txt and targets.json happen under
# one repo-wide flock so concurrent agents never clobber each other's edits.

sys.path.insert(0, os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..', '..')))
from tools.coop.json_layout import dump_like  # noqa: E402
from tools.coop.lib.mwcc_demangle import demangle  # noqa: E402

LOCK_PATH = 'build/.symbols_edit.lock'


@contextlib.contextmanager
def symbols_lock():
    os.makedirs(os.path.dirname(LOCK_PATH), exist_ok=True)
    with open(LOCK_PATH, 'w') as fh:
        fcntl.flock(fh, fcntl.LOCK_EX)
        try:
            yield
        finally:
            fcntl.flock(fh, fcntl.LOCK_UN)


def _write_atomic(path, text):
    tmp = path + '.rename_tmp'
    with open(tmp, 'w') as f:
        f.write(text)
    os.replace(tmp, path)


def function_label(symbol):
    """The readable `function` label of a symbol: "cf::A::f(int) const"; C names, thunks and
    `__sinit_` symbols are their own label."""
    d = demangle(symbol)
    if d is None:
        return symbol
    args = ', '.join(p.canonical for p in d.params)
    template = f"<{', '.join(d.func_template_args)}>" if d.func_template_args else ''
    return f"{d.qualified_name}{template}({args})" + (' const' if d.is_const else '')


def refresh_labels(data):
    """Give every row of a parsed targets document the label of its symbol; returns count."""
    n = 0
    for row in data.get('targets', []):
        if row.get('symbol') and 'function' in row:
            label = function_label(row['symbol'])
            n += row['function'] != label
            row['function'] = label
    return n


def rename_targets(data, pairs):
    """Rename exact "symbol"/"name" values in a parsed targets document; returns count.

    A row whose symbol is renamed gets the `function` label of the new symbol.
    """
    mapping = dict(pairs)
    n = 0

    def walk(node):
        nonlocal n
        if isinstance(node, dict):
            for key in ('symbol', 'name'):
                v = node.get(key)
                if isinstance(v, str) and v in mapping:
                    node[key] = mapping[v]
                    n += 1
                    if key == 'symbol' and 'function' in node:
                        node['function'] = function_label(node[key])
            for v in node.values():
                walk(v)
        elif isinstance(node, list):
            for v in node:
                walk(v)

    walk(data)
    return n


def set_flags(spec, flags):
    name, addr = spec.rsplit('@', 1)
    addr = int(addr, 16)
    want = flags.split()
    for reg in ('us', 'eu', 'jp'):
        p = f'config/{reg}/symbols.txt'
        lines = open(p).read().split('\n')
        n = 0
        for i, line in enumerate(lines):
            m = re.match(r'^(\S+) = \.\w+:0x([0-9A-Fa-f]+);(.*)$', line)
            if not m or m.group(1) != name or int(m.group(2), 16) != addr:
                continue
            have = m.group(3).split()
            extra = [w for w in want if w not in have]
            if extra:
                lines[i] = line.rstrip() + ' ' + ' '.join(extra)
            n += 1
        _write_atomic(p, '\n'.join(lines))
        print(reg, n, 'line(s)')


def edit_targets(edit):
    """Apply *edit*, which returns the number of changes, to targets.json when it exists."""
    p = 'tools/coop/targets.json'
    if not os.path.exists(p):
        return
    with open(p) as fh:
        raw = fh.read()
    data = json.loads(raw)
    n = edit(data)
    if n > 0:
        _write_atomic(p, dump_like(raw, data))
    print('targets', n)


def main(argv):
    with symbols_lock():
        if argv == ['--labels']:
            edit_targets(refresh_labels)
            return
        if argv and argv[0] == '--flags':
            set_flags(argv[1], argv[2])
            return
        pairs = []
        for a in argv:
            old, sep, new = a.partition('=')
            if not sep or not old or not new or any(c.isspace() for c in a):
                # whitespace = several pairs passed as one argument (e.g. an
                # unsplit zsh "$R"); renaming would write a garbage symbol name
                raise SystemExit(f'invalid rename pair: {a!r} (expected old=new, one pair per argument)')
            if old != new:
                pairs.append((old, new))
        for reg in ('us', 'eu', 'jp'):
            p = f'config/{reg}/symbols.txt'
            if reg == 'jp' and not os.path.exists(p):
                continue
            with open(p) as fh:
                s = fh.read()
            n = 0
            for o, nw in pairs:
                pat = re.compile(r'^' + re.escape(o) + r' = ', re.M)
                if pat.search(s):
                    s = pat.sub(lambda m: nw + ' = ', s, count=1)
                    n += 1
            if n > 0:
                _write_atomic(p, s)
            print(reg, n, 'of', len(pairs))
        edit_targets(lambda data: rename_targets(data, pairs))


if __name__ == '__main__':
    main(sys.argv[1:])
