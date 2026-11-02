
AlternateSoundEngine:
lda GamePauseStatus
beq RunAltSoundRoutines
lda #$80
sta fdssnd_volumectrl
lsr
sta apu_snd_chn
rts

RunAltSoundRoutines:
lda #$ff
sta apu_framecounter_ctrl
lda #$0f
sta apu_snd_chn
jsr Square2SfxHandler
jsr AltMusicHandler
lda #$00
sta AreaMusicQueue
sta Square2SoundQueue
rts

ContinueMusic:
jmp HandleSquare2Music

AltMusicHandler:
lda AreaMusicQueue
bne PlayMusic
lda AltMusicBuffer
bne ContinueMusic
rts

PlayMusic:
ldy #$00
sty PatternNumber
sta AltMusicBuffer

NextPattern:
inc PatternNumber
ldy PatternNumber
cpy #$0c
bne LoadPatternHeader
jmp StopMusic

LoadPatternHeader:
lda MusicHeaderOffsetData-1,y
tay
lda MusicHeaderData-$b,y
sta NoteLengthTblAdder
lda MusicHeaderData-$a,y
sta MusicDataLow
lda MusicHeaderData-9,y
sta MusicDataHigh
lda MusicHeaderData-8,y
sta MusicOffset_Triangle
lda MusicHeaderData-7,y
sta MusicOffset_Square1
lda MusicHeaderData-6,y
sta MusicOffset_Noise
sta NoiseDataLoopbackOfs
lda MusicHeaderData-5,y
sta MusicOffset_FDSSND
lda MusicHeaderData-4,y
sta WaveformID
sta $01
jsr ProcessWaveformData
lda #$01
sta Squ2_NoteLenCounter
sta Squ1_NoteLenCounter
sta Tri_NoteLenCounter
sta Noise_BeatLenCounter
sta FDSSND_LenCounter
lda #$00
sta MusicOffset_Square2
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
beq EndPattern
bpl Squ2NoteHandler
bne Squ2LengthHandler
EndPattern:
lda AltMusicBuffer
bne NextPatternJump

StopMusic:
lda #$00
sta AltMusicBuffer
sta apu_tri_linear
sta MusicDataHigh
sta MusicDataLow
sta MusicOffset_Square2
sta MusicOffset_Square1
sta MusicOffset_Triangle
sta MusicOffset_Noise
lda #$90
sta apu_sq1_vol
sta apu_sq2_vol
lda #$80
sta fdssnd_volumectrl
rts

NextPatternJump:
jmp NextPattern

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
lda #$10
ldx #$82
ldy #$7f

Rest:
sta Squ2_EnvelopeDataCtrl
jsr Dump_Sq2_Regs

SkipFqL1:
lda Squ2_NoteLenBuffer
sta Squ2_NoteLenCounter

MiscSqu2MusicTasks:
lda Square2SoundBuffer
bne HandleSquare1Music
ldy Squ2_EnvelopeDataCtrl
beq NoDecEnv1
dec Squ2_EnvelopeDataCtrl

NoDecEnv1:
lda VictoryMusEnvData,y
sta apu_sq2_vol

HandleSquare1Music:
ldy MusicOffset_Square1
beq HandleTriangleMusic
dec Squ1_NoteLenCounter
bne MiscSqu1MusicTasks
-
ldy MusicOffset_Square1
inc MusicOffset_Square1
lda (MusicData),y
jsr LengthDecoder
sta Squ1_NoteLenCounter
txa
and #$3e
jsr SetFreq_Squ1
beq SkipCtrlL
lda #$10
ldx #$82
ldy #$7f

SkipCtrlL:
sta Squ1_EnvelopeDataCtrl
jsr Dump_Squ1_Regs

MiscSqu1MusicTasks:
ldy Squ1_EnvelopeDataCtrl
beq NoDecEnv2
dec Squ1_EnvelopeDataCtrl

NoDecEnv2:
lda VictoryMusEnvData,y
sta apu_sq1_vol
lda #$7f
sta apu_sq1_vol+1

HandleTriangleMusic:
lda MusicOffset_Triangle
beq HandleFDSMusic
dec Tri_NoteLenCounter
bne HandleFDSMusic
ldy MusicOffset_Triangle
inc MusicOffset_Triangle
lda (MusicData),y
beq LoadTriCtrlReg
bpl TriNoteHandler
jsr ProcessLengthData
sta Tri_NoteLenBuffer
ldy MusicOffset_Triangle
inc MusicOffset_Triangle
lda (MusicData),y
beq LoadTriCtrlReg

TriNoteHandler:
jsr SetFreq_Tri
ldx Tri_NoteLenBuffer
stx Tri_NoteLenCounter
txa
cmp #$12
bcs LongN
lda #$18
bne LoadTriCtrlReg

LongN:
lda #$ff

LoadTriCtrlReg:
sta apu_tri_linear

HandleFDSMusic:
lda MusicOffset_FDSSND
bne CheckForCutoff
jmp HandleNoiseMusic

CheckForCutoff:
lda FDSSND_LenCounter
cmp #$02
bne RunFDSChannel
lda #$00
sta fdssnd_volumectrl

RunFDSChannel:
dec FDSSND_LenCounter
bne FDSSND_EnvModRun
ldy MusicOffset_FDSSND
inc MusicOffset_FDSSND
lda (MusicData),y
bpl FDSSND_NoteHandler
jsr ProcessLengthData
sta FDSSND_LenBuffer
ldy MusicOffset_FDSSND
inc MusicOffset_FDSSND
lda (MusicData),y

FDSSND_NoteHandler:
jsr SetFreq_FDS
tay
bne FDSSND_EnvModStart
ldx #$80
stx fdssnd_volumectrl
bne InitialEnvData

FDSSND_EnvModStart:
jsr GetModulationTable
ldy FDSSND_MasterEnvSet

InitialEnvData:
sty FDSSND_MasterEnvTimer
ldy #$00
sty FDSSND_VolumeEnvOffset
sty FDSSND_SweepModOffset
lda (FDSSND_VolumeEnvData),y
sta fdssnd_volumectrl
lda (FDSSND_SweepModData),y
sta fdssnd_sweepctrl
lda #$00
sta fdssnd_sweepbias
iny
lda (FDSSND_VolumeEnvData),y
sta FDSSND_VolumeEnvTimer
lda (FDSSND_SweepModData),y
sta FDSSND_SweepModTimer
sty FDSSND_VolumeEnvOffset
sty FDSSND_SweepModOffset
lda FDSSND_LenBuffer
sta FDSSND_LenCounter

FDSSND_EnvModRun:
lda FDSSND_MasterEnvTimer
beq HandleNoiseMusic
dec FDSSND_MasterEnvTimer
dec FDSSND_VolumeEnvTimer
bne SweepModCtrl

VolumeEnvCtrl:
inc FDSSND_VolumeEnvOffset
ldy FDSSND_VolumeEnvOffset
lda (FDSSND_VolumeEnvData),y
bpl VolumeEnvTiming
sta fdssnd_volumectrl
bne VolumeEnvCtrl

VolumeEnvTiming:
sta fdssnd_volumectrl
iny
lda (FDSSND_VolumeEnvData),y
sta FDSSND_VolumeEnvTimer
sty FDSSND_VolumeEnvOffset

SweepModCtrl:
dec FDSSND_SweepModTimer
bne HandleNoiseMusic
inc FDSSND_SweepModOffset
ldy FDSSND_SweepModOffset
lda (FDSSND_SweepModData),y
sta fdssnd_sweepctrl
iny
lda (FDSSND_SweepModData),y
sta fdssnd_modfreqlow
iny
lda (FDSSND_SweepModData),y
sta fdssnd_modfreqhigh
iny
lda (FDSSND_SweepModData),y
sta FDSSND_SweepModTimer
sty FDSSND_SweepModOffset

HandleNoiseMusic:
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
jsr LengthDecoder
sta Noise_BeatLenCounter
txa
and #$3e
beq .PlayBeat
lda #$1c
ldx #$03
ldy #$18
.PlayBeat:
sta apu_noise_vol
stx apu_noise_vol+2
sty apu_noise_vol+3

ExitMusicHandler:
rts

ProcessWaveformData:
lda $01
bne GetWaveformHeader
rts

GetWaveformHeader:
ldy #$00

FindHeader:
iny
lsr
bcc FindHeader
lda WaveformHeaderOffsets-1,y
tay
lda WaveformHeaderData-2,y
sta WaveformData
lda WaveformHeaderData-1,y
sta WaveformData+1
lda WaveformHeaderData,y
sta FDSSND_MasterEnvSet
lda WaveformHeaderData+1,y
sta FDSSND_VolumeEnvData
lda WaveformHeaderData+2,y
sta FDSSND_VolumeEnvData+1
lda WaveformHeaderData+3,y
sta FDSSND_SweepModData
lda WaveformHeaderData+4,y
sta FDSSND_SweepModData+1
lda WaveformHeaderData+5,y
sta FDSSND_ModTableNumber
jsr GetWaveformData
lda #$02
sta fdssnd_waveenablewr
rts

GetWaveformData:
lda #$80
sta fdssnd_waveenablewr
lda #$00
sta fdssnd_waveram
ldy #$00
ldx #$3f
.GWDLoop:
lda (WaveformData),y
sta fdssnd_waveram+1,y
iny
cpy #$20
beq .SetWMVol
sta fdssnd_waveram,x
dex
bne .GWDLoop
.SetWMVol:
lda AltMusicBuffer
and #$40
beq .LowV
lda #$00
beq .FullV
.LowV:
lda #$03
.FullV:
sta fdssnd_waveenablewr

GetModulationTable:
lda #$80
sta fdssnd_modfreqhigh
lda #$00
sta fdssnd_sweepbias
ldx #$20
ldy FDSSND_ModTableNumber
sty $02
.MTableL:
lda $02
lsr
tay
lda ModTableData,y
bcs .OddT
lsr
lsr
lsr
lsr
.OddT:
and #$0f
sta fdssnd_modtblappend
inc $02
dex
bne .MTableL
rts

ModTableData:
ModTable1: .byte $07, $07, $07, $07, $01, $01, $01, $01, $01, $01, $01, $01, $07, $07, $07, $07
ModTable2: .byte $77, $77, $77, $77, $11, $11, $11, $11, $11, $11, $11, $11, $77, $77, $77, $77

LengthDecoder:
tax
ror
txa
rol
rol
rol

ProcessLengthData:
and #$07
clc
; note: adc $f0 is no longer here. Corresponds to NoteLenLookupTblOfs
adc NoteLengthTblAdder
tay
lda MusicLengthLookupTbl,y
rts

Dump_Squ1_Regs:
sty apu_sq1_vol+1
stx apu_sq1_vol
rts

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

SetFreq_Squ2:
ldx #$04
bne Dump_Freq_Regs

SetFreq_Tri:
ldx #$08
bne Dump_Freq_Regs

SetFreq_FDS:
ldx #$80
stx fdssnd_freqhigh
tay
lda FDSFreqLookupTbl,y
sta fdssnd_freqhigh
lda FDSFreqLookupTbl+1,y
sta fdssnd_freqlow
rts

