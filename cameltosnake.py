# Camel -> Snake

with open('/dev/stdin', 'r') as f:
  contents = f.read()

contents = contents.strip()

if contents:
    # parses after the |, because i can't figure out how to get neovim to only replace a visual selection
    from_s,to_s = contents.split('|')
    to_s = to_s.strip()

    new_s = ''

    for c in to_s:
        if c.isupper():
            new_s += '_'
            new_s += c.lower()
        else:
            new_s += c

    if new_s[0] == '_':
        new_s = new_s[1:]

    new_s = new_s.replace('__', '_')

    print(f'{from_s}| {new_s}')
