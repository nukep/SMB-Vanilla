def parse_snd(snd):
    lines = snd.split('\n')

    sections = []

    section = []
    for line in lines:
        if not line:
            sections.append(section)
            section = []
            continue

        section.append(line)

    sections = [x for x in sections if len(x) > 0]

    sections = {
        name.replace(':', ''): rest for name,*rest in sections
    }

    return sections


with open('snd1.asm') as f:
    snd1 = f.read()

with open('snd2j.asm') as f:
    snd2j = f.read()


sections1 = parse_snd(snd1)
sections2j = parse_snd(snd2j)

labels1 = set(sections1.keys())
labels2j = set(sections2j.keys())

smb1only = labels1.difference(labels2j)
smb2jonly = labels2j.difference(labels1)
common = labels1.intersection(labels2j)

# print(f'smb1only length: {len(smb1only)}')
# print(f'smb2jonly length: {len(smb2jonly)}')
# print(f'common length: {len(common)}')

def print_changed_common():
    for label in sorted(common):
        is_same = sections1[label] == sections2j[label]
        c = '*' if is_same else ' '

        # if not is_same:
        #     print(f'*** {label} ***')
        #     print('\n'.join(sections1[label]))
        #     print('-----')
        #     print('\n'.join(sections2j[label]))
        #     print('')

        print(f'{c} {label}')

branch_insts = 'bne beq bcc bcs bpl bmi bvc bvs jsr jmp'
branch_insts = branch_insts.split()

def parse_outgoing_labels(sections):
    outgoing_labels = set()

    for label,section in sections.items():
        for line in section:
            line = line.strip()

            goto_label = None

            for inst in branch_insts:
                if line.startswith(inst + ' '):
                    goto_label = line[4:]
                    break

            if goto_label:
                # first character must be letter
                if goto_label[0].isalpha():
                    outgoing_labels.add(goto_label)

    return outgoing_labels

print_changed_common()

print('-'*40)
print('SMB2J FDS only:')

for label in smb2jonly:
    print(label)

# print(parse_outgoing_labels(sections2j) - labels2j)
