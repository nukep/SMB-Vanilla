with open('from-to.txt', 'r') as f:
    contents = f.read()

lines = contents.split('\n')

sname = 'Player'

for line in lines:
    line = line.strip()
    if not line: continue

    from_s, to_s = line.split('|')
    from_s = from_s.strip()
    to_s = to_s.strip()

    print(f'''
@@
@@

- {from_s}
+ {sname}.{to_s}
''')

