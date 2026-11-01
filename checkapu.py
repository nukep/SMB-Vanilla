import sys

with open('/dev/stdin', 'r') as f:
    contents = f.read()

lines = contents.split('\n')

while len(lines) > 2:
    a,b = lines[:2]

    aa = a.split()[0]
    bb = b.split()[0]

    if aa != bb:
        print('FAILURE:')
        print(a)
        print(b)
        sys.exit(1)
    lines = lines[3:]

print('Success!')
