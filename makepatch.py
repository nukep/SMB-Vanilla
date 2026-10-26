struct_name = 'Miscs'

fields = '''
  Misc_State
  Misc_X
  Misc_Y
  Misc_Y_frac
  Misc_X_Speed
  Misc_Y_Speed
  Misc_Y_Speed_frac
  Misc_BoundBoxCtrl
  Misc_X_frac
  HammerEnemyOffset
  Misc_Collision_Flag
  Misc_SprDataOffset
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

