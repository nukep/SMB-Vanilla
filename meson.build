project('smbvanilla', ['c', 'cpp'],
        default_options: ['default_library=static', 'c_std=c11', 'cpp_std=c++17'])

cdata = configuration_data()
configure_file(output: 'smbvanilla_config.h', configuration: cdata)

use_fds_audio = get_option('fds_audio')

nessndemu_fds = []

if use_fds_audio
  nessndemu_fds += files('Nes_Snd_Emu/nes_apu/Nes_Fds_Apu.cpp')
endif

nessndemu = library('nessndemu',
  'Nes_Snd_Emu/nes_apu/Blip_Buffer.cpp',
  'Nes_Snd_Emu/nes_apu/Nes_Apu.cpp',
  'Nes_Snd_Emu/nes_apu/Nes_Oscs.cpp',
  nessndemu_fds
)

subdir('src/smbcore')
subdir('src/platform')
