struct_name = 'Blocks'

fields = '''
  Block_State
  Block_X
  Block_Y
  Block_Y_frac
  Block_X_Speed
  Block_Y_Speed
  Block_Y_Speed_frac
  Block_X_frac
'''

# struct SMB_boundingbox Enemy_BoundingBox;
# struct SMB_boundingbox Fireball_BoundingBox;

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

