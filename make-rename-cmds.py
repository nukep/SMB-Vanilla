
with open('from-to.txt', 'r') as f:
    contents = f.read()

lines = contents.split('\n')

print('set -e')

for line in lines:
    line = line.strip()
    if not line: continue

    from_s, to_s = line.split('|')
    from_s = from_s.strip()
    to_s = to_s.strip()

    print(f'sd -F -f w {from_s} Player.{to_s} src/smbcore/*')
    print(f'sd -F -f w {from_s} Player.{to_s} src/platform/*')

