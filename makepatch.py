struct_name = 'Actors'

fields = '''
  Enemy_Flag
  Enemy_ID
  Enemy_State
  Enemy_MovingDir

  Enemy_X
  Enemy_X_frac

  Enemy_Y
  Enemy_Y_frac

  Enemy_X_Speed

  Enemy_Y_Speed

  Enemy_Y_Speed_frac

  Enemy_SprAttrib

  FloateyNum_Control
  FloateyNum_X_Pos
  FloateyNum_Y_Pos
  ShellChainCounter
  FloateyNum_Timer

  EnemyOffscrBitsMasked

  Enemy_CollisionBits

  Enemy_BoundBoxCtrl

  EnemyFrameTimer
  HammerBroJumpTimer

'''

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

