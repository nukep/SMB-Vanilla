if get_option('sdl2')
  sdl = dependency('sdl2')
  use_sdl3 = false
else
  sdl3 = dependency('sdl3', required: false)
  if sdl3.found()
    sdl = sdl3
    use_sdl3 = true
  else
    sdl = dependency('sdl2')
    use_sdl3 = false
  endif
endif

use_opengl = get_option('opengl')

opengl_sources = use_opengl ? ['render_opengl.c', 'thirdparty/glad/src/gl.c'] : ['render_opengl_noop.c']
opengl_args = use_opengl ? ['-DOPENGL_ENABLED'] : []
opengl_include_dirs = use_opengl ? ['thirdparty/glad/include/'] : []

use_sdl_args = []
if not use_sdl3
  use_sdl_args += ['-DUSE_SDL2']
endif

use_fds_audio = get_option('fds_audio')

fds_args = []
if use_fds_audio
  fds_args += ['-DUSE_FDS_AUDIO']
endif

executable('smbvanilla',
           ['main_sdl.c',
            'audio_sdl.cpp',
            'timer_sdl.c',
            'movie.c',
            'render_raster.c',
            'thirdparty/ini.c'] + opengl_sources,

           install: true,
           include_directories: ['../../Nes_Snd_Emu', '../../include'] + opengl_include_dirs,
           link_with: [smbcore, nessndemu],
           dependencies: [sdl],
           c_args:   use_sdl_args + opengl_args + fds_args,
           cpp_args: use_sdl_args + opengl_args + fds_args)


executable('smbvanilla_testrunner',
           ['main_testrunner.c', 'movie.c'],
           include_directories: ['../../include'],
           link_with: smbcore)
