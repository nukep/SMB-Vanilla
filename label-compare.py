def parse_labels(contents):
    lines = contents.split('\n')

    result = []

    for line in lines:
        if not line: continue

        a, b = line.split(' = ')
        a = a.strip()
        b = b.strip()
        result.append((a, b))

    return result

with open('smb1-labels.txt', 'r') as f:
  smb1res = parse_labels(f.read())

with open('smb2j-labels.txt', 'r') as f:
  smb2jres = parse_labels(f.read())

smb1labels = {l for l,v in smb1res}
smb2jlabels = {l for l,v in smb2jres}

smb1dict = {l:v for l,v in smb1res}
smb2jdict = {l:v for l,v in smb2jres}

for label in sorted(smb1labels.intersection(smb2jlabels)):
    a = smb1dict[label]
    b = smb2jdict[label]
    if a != b:
        print(f'not equal: {label:24} {a} vs {b}')
    # if a == b:
    #     print(f'equal: {label:24} {a} vs {b}')
