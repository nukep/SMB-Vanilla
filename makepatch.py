struct_name = 'Fireballs'

fields = '''
  Fireball_State
  Fireball_X
  Fireball_Y
  Fireball_Y_frac
  Fireball_X_Speed
  Fireball_Y_Speed
  Fireball_Y_Speed_frac
  Fireball_BoundBoxCtrl
  Fireball_X_frac
  FBall_SprDataOffset
  FireballBouncingFlag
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

