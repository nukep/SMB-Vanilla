struct_name = 'Bubbles'

fields = '''
  Bubble_X
  Bubble_Y
  Bubble_Y_frac
  Bubble_SprDataOffset
'''

# struct SMB_boundingbox Enemy_BoundingBox;
# struct SMB_boundingbox Fireball_BoundingBox;
# struct SMB_boundingbox Misc_BoundingBox;

fields = fields.split('\n')
fields = [x for x in fields if x]

for field in fields:
    field = field.strip()
    print(f'''
@@
expression i;
@@
- {field}[i]
+ {struct_name}[i].{field}
''')

