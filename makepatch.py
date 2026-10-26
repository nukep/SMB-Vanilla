struct_name = 'Actors'

fields = '''
  Enemy_Flag
  Enemy_ID
  Enemy_State
  Enemy_MovingDir

  Enemy_X

    Enemy_X_frac

    RedPTroopaOrigXPos
    YPlatformTopYPos

  Enemy_Y

    Enemy_Y_frac

    BowserFlamePRandomOfs
    PiranhaPlantUpYPos

    Enemy_X_Speed

    BlooperMoveSpeed
    CheepCheepMoveMFlag
    ExplosionGfxCounter
    FirebarSpinState_Low
    Jumpspring_FixedYPos
    LakituMoveSpeed
    PiranhaPlant_Y_Speed
    RedPTroopaCenterYPos
    XMoveSecondaryCounter
    YPlatformCenterYPos

    Enemy_Y_Speed

    BlooperMoveCounter
    ExplosionTimerCounter
    FirebarSpinState_High
    LakituMoveDirection
    PiranhaPlant_MoveFlag
    XMovePrimaryCounter

    Enemy_Y_Speed_frac

    CheepCheepOrigYPos
    PiranhaPlantDownYPos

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

# struct SMB_boundingbox Enemy_BoundingBox;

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

