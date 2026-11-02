
SoundEngine:
lda OperMode
bne SndOn
sta apu_snd_chn
rts

SndOn:
lda #$ff
sta JOYPAD_PORT2
lda #$0f
sta apu_snd_chn
lda PauseModeFlag
bne InPause
lda PauseSoundQueue
cmp #$01
bne RunSoundSubroutines

InPause:
lda PauseSoundBuffer
bne ContPau
lda PauseSoundQueue
beq SkipSoundSubroutines
sta PauseSoundBuffer
sta PauseModeFlag
lda #$00
sta apu_snd_chn
sta Square1SoundBuffer
sta Square2SoundBuffer
sta NoiseSoundBuffer
lda #$0f
sta apu_snd_chn
lda #$2a
sta Squ1_SfxLenCounter

PTone1F:
lda #$44
bne PTRegC

ContPau:
lda Squ1_SfxLenCounter
cmp #$24
beq PTone2F
cmp #$1e
beq PTone1F
cmp #$18
bne DecPauC

PTone2F:
lda #$64

PTRegC:
ldx #$84
ldy #$7f
jsr PlaySqu1Sfx

DecPauC:
dec Squ1_SfxLenCounter
bne SkipSoundSubroutines
lda #$00
sta apu_snd_chn
lda PauseSoundBuffer
cmp #$02
bne SkipPIn
lda #$00
sta PauseModeFlag

SkipPIn:
lda #$00
sta PauseSoundBuffer
beq SkipSoundSubroutines

RunSoundSubroutines:
jsr Square1SfxHandler
jsr Square2SfxHandler
jsr NoiseSfxHandler
jsr MusicHandler
lda #$00
sta AreaMusicQueue
sta EventMusicQueue

SkipSoundSubroutines:
lda #$00
sta Square1SoundQueue
sta Square2SoundQueue
sta NoiseSoundQueue
sta PauseSoundQueue
ldy DAC_Counter
lda AreaMusicBuffer
and #$03
beq NoIncDAC
inc DAC_Counter
cpy #$30
bcc StrWave

NoIncDAC:
tya
beq StrWave
dec DAC_Counter

StrWave:
sty apu_dmc_freq+1
rts
;--------------------------------

Dump_Squ1_Regs:
sty apu_sq1_vol+1
stx apu_sq1_vol
rts

PlaySqu1Sfx:
jsr Dump_Squ1_Regs

SetFreq_Squ1:
ldx #$00

Dump_Freq_Regs:
tay
lda FreqRegLookupTbl+1,y
beq NoTone
sta apu_sq1_vol+2,x
lda FreqRegLookupTbl,y
ora #$08
sta apu_sq1_vol+3,x

NoTone:
rts

Dump_Sq2_Regs:
stx apu_sq2_vol
sty apu_sq2_vol+1
rts

PlaySqu2Sfx:
jsr Dump_Sq2_Regs

SetFreq_Squ2:
ldx #$04
bne Dump_Freq_Regs

SetFreq_Tri:
ldx #$08
bne Dump_Freq_Regs

SwimStompEnvelopeData:
.db $9f, $9b, $98, $96, $95, $94, $92, $90
.db $90, $9a, $97, $95, $93, $92

PlayFlagpoleSlide:
lda #$40
sta Squ1_SfxLenCounter
lda #$62
jsr SetFreq_Squ1
ldx #$99
bne FPS2nd

PlaySmallJump:
lda #$26
bne JumpRegContents

PlayBigJump:
lda #$18

JumpRegContents:
ldx #$82
ldy #$a7
jsr PlaySqu1Sfx
lda #$28
sta Squ1_SfxLenCounter

ContinueSndJump:
lda Squ1_SfxLenCounter
cmp #$25
bne N2Prt
ldx #$5f
ldy #$f6
bne DmpJpFPS

N2Prt:
cmp #$20
bne DecJpFPS
ldx #$48

FPS2nd:
ldy #$bc

DmpJpFPS:
jsr Dump_Squ1_Regs
bne DecJpFPS

PlayFireballThrow:
lda #$05
ldy #$99
bne Fthrow

PlayBump:
lda #$0a
ldy #$93

Fthrow:
ldx #$9e
sta Squ1_SfxLenCounter
lda #$0c
jsr PlaySqu1Sfx

ContinueBumpThrow:
lda Squ1_SfxLenCounter
cmp #$06
bne DecJpFPS
lda #$bb
sta apu_sq1_vol+1

DecJpFPS:
bne BranchToDecLength1

Square1SfxHandler:
ldy Square1SoundQueue
beq CheckSfx1Buffer
sty Square1SoundBuffer
bmi PlaySmallJump
lsr Square1SoundQueue
bcs PlayBigJump
lsr Square1SoundQueue
bcs PlayBump
lsr Square1SoundQueue
bcs PlaySwimStomp
lsr Square1SoundQueue
bcs PlaySmackEnemy
lsr Square1SoundQueue
bcs PlayPipeDownInj
lsr Square1SoundQueue
bcs PlayFireballThrow
lsr Square1SoundQueue
bcs PlayFlagpoleSlide

CheckSfx1Buffer:
lda Square1SoundBuffer
beq ExS1H
bmi ContinueSndJump
lsr
bcs ContinueSndJump
lsr
bcs ContinueBumpThrow
lsr
bcs ContinueSwimStomp
lsr
bcs ContinueSmackEnemy
lsr
bcs ContinuePipeDownInj
lsr
bcs ContinueBumpThrow
lsr
bcs DecrementSfx1Length

ExS1H:
rts

PlaySwimStomp:
lda #$0e
sta Squ1_SfxLenCounter
ldy #$9c
ldx #$9e
lda #$26
jsr PlaySqu1Sfx

ContinueSwimStomp:
ldy Squ1_SfxLenCounter
lda SwimStompEnvelopeData-1,y
sta apu_sq1_vol
cpy #$06
bne BranchToDecLength1
lda #$9e
sta apu_sq1_vol+2

BranchToDecLength1:
bne DecrementSfx1Length

PlaySmackEnemy:
lda #$0e
ldy #$cb
ldx #$9f
sta Squ1_SfxLenCounter
lda #$28
jsr PlaySqu1Sfx
bne DecrementSfx1Length

ContinueSmackEnemy:
ldy Squ1_SfxLenCounter
cpy #$08
bne SmSpc
lda #$a0
sta apu_sq1_vol+2
lda #$9f
bne SmTick

SmSpc:
lda #$90

SmTick:
sta apu_sq1_vol

DecrementSfx1Length:
dec Squ1_SfxLenCounter
bne ExSfx1

StopSquare1Sfx:
ldx #$00
stx $f1
ldx #$0e
stx apu_snd_chn
ldx #$0f
stx apu_snd_chn

ExSfx1:
rts

PlayPipeDownInj:
lda #$2f
sta Squ1_SfxLenCounter

ContinuePipeDownInj:
lda Squ1_SfxLenCounter
lsr
bcs NoPDwnL
lsr
bcs NoPDwnL
and #$02
beq NoPDwnL
ldy #$91
ldx #$9a
lda #$44
jsr PlaySqu1Sfx

NoPDwnL:
jmp DecrementSfx1Length
;--------------------------------

ExtraLifeFreqData:
.db $58, $02, $54, $56, $4e, $44

PowerUpGrabFreqData:
.db $4c, $52, $4c, $48, $3e, $36, $3e, $36, $30
.db $28, $4a, $50, $4a, $64, $3c, $32, $3c, $32
.db $2c, $24, $3a, $64, $3a, $34, $2c, $22, $2c
;residual frequency data
.db $22, $1c, $14

PUp_VGrow_FreqData:
.db $14, $04, $22, $24, $16, $04, $24, $26
.db $18, $04, $26, $28, $1a, $04, $28, $2a
.db $1c, $04, $2a, $2c, $1e, $04, $2c, $2e
.db $20, $04, $2e, $30, $22, $04, $30, $32

PlayCoinGrab:
lda #$35
ldx #$8d
bne CGrab_TTickRegL

PlayTimerTick:
lda #$06
ldx #$98

CGrab_TTickRegL:
sta Squ2_SfxLenCounter
ldy #$7f
lda #$42
jsr PlaySqu2Sfx

ContinueCGrabTTick:
lda Squ2_SfxLenCounter
cmp #$30
bne N2Tone
lda #$54
sta apu_sq2_vol+2

N2Tone:
bne DecrementSfx2Length

PlayBlast:
lda #$20
sta Squ2_SfxLenCounter
ldy #$94
lda #$5e
bne SBlasJ

ContinueBlast:
lda Squ2_SfxLenCounter
cmp #$18
bne DecrementSfx2Length
ldy #$93
lda #$18

SBlasJ:
bne BlstSJp

PlayPowerUpGrab:
lda #$36
sta Squ2_SfxLenCounter

ContinuePowerUpGrab:
lda Squ2_SfxLenCounter
lsr
bcs DecrementSfx2Length
tay
lda PowerUpGrabFreqData-1,y
ldx #$5d
ldy #$7f

LoadSqu2Regs:
jsr PlaySqu2Sfx

DecrementSfx2Length:
dec Squ2_SfxLenCounter
bne ExSfx2

EmptySfx2Buffer:
ldx #$00
stx Square2SoundBuffer

StopSquare2Sfx:
ldx #$0d
stx apu_snd_chn
ldx #$0f
stx apu_snd_chn

ExSfx2:
rts

Square2SfxHandler:
lda Square2SoundBuffer
and #Sfx_ExtraLife
bne ContinueExtraLife
ldy Square2SoundQueue
beq CheckSfx2Buffer
sty Square2SoundBuffer
bmi PlayBowserFall
lsr Square2SoundQueue
bcs PlayCoinGrab
lsr Square2SoundQueue
bcs PlayGrowPowerUp
lsr Square2SoundQueue
bcs PlayGrowVine
lsr Square2SoundQueue
bcs PlayBlast
lsr Square2SoundQueue
bcs PlayTimerTick
lsr Square2SoundQueue
bcs PlayPowerUpGrab
lsr Square2SoundQueue
bcs PlayExtraLife

CheckSfx2Buffer:
lda Square2SoundBuffer
beq ExS2H
bmi ContinueBowserFall
lsr
bcs Cont_CGrab_TTick
lsr
bcs ContinueGrowItems
lsr
bcs ContinueGrowItems
lsr
bcs ContinueBlast
lsr
bcs Cont_CGrab_TTick
lsr
bcs ContinuePowerUpGrab
lsr
bcs ContinueExtraLife

ExS2H:
rts

Cont_CGrab_TTick:
jmp ContinueCGrabTTick

JumpToDecLength2:
jmp DecrementSfx2Length

PlayBowserFall:
lda #$38
sta Squ2_SfxLenCounter
ldy #$c4
lda #$18

BlstSJp:
bne PBFRegs

ContinueBowserFall:
lda Squ2_SfxLenCounter
cmp #$08
bne DecrementSfx2Length
ldy #$a4
lda #$5a

PBFRegs:
ldx #$9f

EL_LRegs:
bne LoadSqu2Regs

PlayExtraLife:
lda #$30
sta Squ2_SfxLenCounter

ContinueExtraLife:
lda Squ2_SfxLenCounter
ldx #$03

DivLLoop:
lsr
bcs JumpToDecLength2
dex
bne DivLLoop
tay
lda ExtraLifeFreqData-1,y
ldx #$82
ldy #$7f
bne EL_LRegs

PlayGrowPowerUp:
lda #$10
bne GrowItemRegs

PlayGrowVine:
lda #$20

GrowItemRegs:
sta Squ2_SfxLenCounter
lda #$7f
sta apu_sq2_vol+1
lda #$00
sta Sfx_SecondaryCounter

ContinueGrowItems:
inc Sfx_SecondaryCounter
lda Sfx_SecondaryCounter
lsr
tay
cpy Squ2_SfxLenCounter
beq StopGrowItems
lda #$9d
sta apu_sq2_vol
lda PUp_VGrow_FreqData,y
jsr SetFreq_Squ2
rts

StopGrowItems:
jmp EmptySfx2Buffer
;--------------------------------

BrickShatterFreqData:
.db $01, $0e, $0e, $0d, $0b, $06, $0c, $0f
.db $0a, $09, $03, $0d, $08, $0d, $06, $0c

PlayBrickShatter:
lda #$20
sta Noise_SfxLenCounter

ContinueBrickShatter:
lda Noise_SfxLenCounter
lsr
bcc DecrementSfx3Length
tay
ldx BrickShatterFreqData,y
lda BrickShatterEnvData,y

PlayNoiseSfx:
sta apu_noise_vol
stx apu_noise_vol+2
lda #$18
sta apu_noise_vol+3

DecrementSfx3Length:
dec Noise_SfxLenCounter
bne ExSfx3
lda #$f0
sta apu_noise_vol
lda #$00
sta NoiseSoundBuffer

ExSfx3:
rts

NoiseSfxHandler:
ldy NoiseSoundQueue
beq CheckNoiseBuffer
sty NoiseSoundBuffer
lsr NoiseSoundQueue
bcs PlayBrickShatter
lsr NoiseSoundQueue
bcs PlayBowserFlame

CheckNoiseBuffer:
lda NoiseSoundBuffer
beq ExNH
lsr
bcs ContinueBrickShatter
lsr
bcs ContinueBowserFlame

ExNH:
rts

PlayBowserFlame:
lda #$40
sta Noise_SfxLenCounter

ContinueBowserFlame:
lda Noise_SfxLenCounter
lsr
tay
ldx #$0f
lda BowserFlameEnvData-1,y
bne PlayNoiseSfx
;--------------------------------

ContinueMusic:
jmp HandleSquare2Music

MusicHandler:
lda EventMusicQueue
bne LoadEventMusic
lda AreaMusicQueue
bne LoadAreaMusic
lda EventMusicBuffer
ora AreaMusicBuffer
bne ContinueMusic
rts

LoadEventMusic:
sta EventMusicBuffer
cmp #DeathMusic
bne NoStopSfx
jsr StopSquare1Sfx
jsr StopSquare2Sfx

NoStopSfx:
ldx AreaMusicBuffer
stx AreaMusicBuffer_Alt
ldy #$00
sty NoteLengthTblAdder
sty AreaMusicBuffer
cmp #TimeRunningOutMusic
bne FindEventMusicHeader
ldx #$08
stx NoteLengthTblAdder
bne FindEventMusicHeader

LoadAreaMusic:
cmp #$04
bne NoStop1
jsr StopSquare1Sfx

NoStop1:
ldy #$10

GMLoopB:
sty GroundMusicHeaderOfs

HandleAreaMusicLoopB:
ldy #$00
sty EventMusicBuffer
sta AreaMusicBuffer
cmp #$01
bne FindAreaMusicHeader
inc GroundMusicHeaderOfs
ldy GroundMusicHeaderOfs
cpy #$32
bne LoadHeader
ldy #$11
bne GMLoopB

FindAreaMusicHeader:
ldy #$08
sty MusicOffset_Square2

FindEventMusicHeader:
iny
lsr
bcc FindEventMusicHeader

LoadHeader:
lda MusicHeaderOffsetData,y
tay
lda MusicHeaderData,y
sta NoteLenLookupTblOfs
lda MusicHeaderData+1,y
sta MusicDataLow
lda MusicHeaderData+2,y
sta MusicDataHigh
lda MusicHeaderData+3,y
sta MusicOffset_Triangle
lda MusicHeaderData+4,y
sta MusicOffset_Square1
lda MusicHeaderData+5,y
sta MusicOffset_Noise
sta NoiseDataLoopbackOfs
lda #$01
sta Squ2_NoteLenCounter
sta Squ1_NoteLenCounter
sta Tri_NoteLenCounter
sta Noise_BeatLenCounter
lda #$00
sta MusicOffset_Square2
sta AltRegContentFlag
lda #$0b
sta apu_snd_chn
lda #$0f
sta apu_snd_chn

HandleSquare2Music:
dec Squ2_NoteLenCounter
bne MiscSqu2MusicTasks
ldy MusicOffset_Square2
inc MusicOffset_Square2
lda (MusicData),y
beq EndOfMusicData
bpl Squ2NoteHandler
bne Squ2LengthHandler
EndOfMusicData:
lda EventMusicBuffer
cmp #TimeRunningOutMusic
bne NotTRO
lda AreaMusicBuffer_Alt
bne MusicLoopBack

NotTRO:
and #VictoryMusic
bne VictoryMLoopBack
lda AreaMusicBuffer
and #$5f
bne MusicLoopBack
lda #$00
sta AreaMusicBuffer
sta EventMusicBuffer
sta apu_tri_linear
lda #$90
sta apu_sq1_vol
sta apu_sq2_vol
rts

MusicLoopBack:
jmp HandleAreaMusicLoopB

VictoryMLoopBack:
jmp LoadEventMusic

Squ2LengthHandler:
jsr ProcessLengthData
sta Squ2_NoteLenBuffer
ldy MusicOffset_Square2
inc MusicOffset_Square2
lda (MusicData),y

Squ2NoteHandler:
ldx Square2SoundBuffer
bne SkipFqL1
jsr SetFreq_Squ2
beq Rest
jsr LoadControlRegs

Rest:
sta Squ2_EnvelopeDataCtrl
jsr Dump_Sq2_Regs

SkipFqL1:
lda Squ2_NoteLenBuffer
sta Squ2_NoteLenCounter

MiscSqu2MusicTasks:
lda Square2SoundBuffer
bne HandleSquare1Music
lda EventMusicBuffer
and #$91
bne HandleSquare1Music
ldy Squ2_EnvelopeDataCtrl
beq NoDecEnv1
dec Squ2_EnvelopeDataCtrl

NoDecEnv1:
jsr LoadEnvelopeData
sta apu_sq2_vol
ldx #$7f
stx apu_sq2_vol+1

HandleSquare1Music:
ldy MusicOffset_Square1
beq HandleTriangleMusic
dec Squ1_NoteLenCounter
bne MiscSqu1MusicTasks
-
ldy MusicOffset_Square1
inc MusicOffset_Square1
lda (MusicData),y
bne +
lda #$83
sta apu_sq1_vol
lda #$94
sta apu_sq1_vol+1
sta AltRegContentFlag
bne -
+
jsr AlternateLengthHandler
sta Squ1_NoteLenCounter
ldy Square1SoundBuffer
bne HandleTriangleMusic
txa
and #$3e
jsr SetFreq_Squ1
beq SkipCtrlL
jsr LoadControlRegs

SkipCtrlL:
sta Squ1_EnvelopeDataCtrl
jsr Dump_Squ1_Regs

MiscSqu1MusicTasks:
lda Square1SoundBuffer
bne HandleTriangleMusic
lda EventMusicBuffer
and #$91
bne DeathMAltReg
ldy Squ1_EnvelopeDataCtrl
beq NoDecEnv2
dec Squ1_EnvelopeDataCtrl

NoDecEnv2:
jsr LoadEnvelopeData
sta apu_sq1_vol

DeathMAltReg:
lda AltRegContentFlag
bne DoAltLoad
lda #$7f

DoAltLoad:
sta apu_sq1_vol+1

HandleTriangleMusic:
lda MusicOffset_Triangle
dec Tri_NoteLenCounter
bne HandleNoiseMusic
ldy MusicOffset_Triangle
inc MusicOffset_Triangle
lda (MusicData),y
beq LoadTriCtrlReg
bpl TriNoteHandler
jsr ProcessLengthData
sta Tri_NoteLenBuffer
lda #$1f
sta apu_tri_linear
ldy MusicOffset_Triangle
inc MusicOffset_Triangle
lda (MusicData),y
beq LoadTriCtrlReg

TriNoteHandler:
jsr SetFreq_Tri
ldx Tri_NoteLenBuffer
stx Tri_NoteLenCounter
lda EventMusicBuffer
and #$6e
bne NotDOrD4
lda AreaMusicBuffer
and #$0a
beq HandleNoiseMusic

NotDOrD4:
txa
cmp #$12
bcs LongN
lda EventMusicBuffer
and #EndOfCastleMusic
beq MediN
lda #$0f
bne LoadTriCtrlReg

MediN:
lda #$1f
bne LoadTriCtrlReg

LongN:
lda #$ff

LoadTriCtrlReg:
sta apu_tri_linear

HandleNoiseMusic:
lda AreaMusicBuffer
and #$f3
beq ExitMusicHandler
dec Noise_BeatLenCounter
bne ExitMusicHandler
.FetchNoiseBeatData:
ldy MusicOffset_Noise
inc MusicOffset_Noise
lda (MusicData),y
bne +
lda NoiseDataLoopbackOfs
sta MusicOffset_Noise
bne .FetchNoiseBeatData
+
jsr AlternateLengthHandler
sta Noise_BeatLenCounter
txa
and #$3e
beq .SilentBeat
cmp #$30
beq .LongBeat
cmp #$20
beq .StrongBeat
and #$10
beq .SilentBeat
lda #$1c
ldx #$03
ldy #$18
bne .PlayBeat
.StrongBeat:
lda #$1c
ldx #$0c
ldy #$18
bne .PlayBeat
.LongBeat:
lda #$1c
ldx #$03
ldy #$58
bne .PlayBeat
.SilentBeat:
lda #$10
.PlayBeat:
sta apu_noise_vol
stx apu_noise_vol+2
sty apu_noise_vol+3

ExitMusicHandler:
rts

AlternateLengthHandler:
tax
ror
txa
rol
rol
rol

ProcessLengthData:
and #$07
clc
adc $f0
adc NoteLengthTblAdder
tay
lda MusicLengthLookupTbl,y
rts

LoadControlRegs:
lda EventMusicBuffer
and #EndOfCastleMusic
beq NotECstlM
lda #$04
bne AllMus

NotECstlM:
lda AreaMusicBuffer
and #$7d
beq WaterMus
lda #$08
bne AllMus

WaterMus:
lda #$28

AllMus:
ldx #$82
ldy #$7f
rts

LoadEnvelopeData:
lda EventMusicBuffer
and #EndOfCastleMusic
beq LoadUsualEnvData
lda EndOfCastleMusicEnvData,y
rts

LoadUsualEnvData:
lda AreaMusicBuffer
and #$7d
beq LoadWaterEventMusEnvData
lda AreaMusicEnvData,y
rts

LoadWaterEventMusEnvData:
lda WaterEventMusEnvData,y
rts

