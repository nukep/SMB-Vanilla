cc = meson.get_compiler('c')

smbcore_args = []

if get_option('optimize_aggressively')
  smbcore_args += ['-DASSUME_EXPECTS']
else
  smbcore_args += ['-DPRINT_WARNINGS_AND_ERRORS']
endif

if get_option('thread_local_smbstate')
  smbcore_args += ['-DTHREAD_LOCAL_SMBSTATE']
endif

if get_option('check_array_bounds')
  smbcore_args += ['-DCHECK_ARRAY_BOUNDS']
endif

if get_option('use_poison_debug')
  smbcore_args += ['-DUSE_POISON_DEBUG']
endif

# Define signed integer wraparound
# Require it for now, until other compilers are supported
if cc.get_id() == 'msvc'
  # Note: I only tested this on Visual Studio 2022 (msvc 19.38)
  smbcore_args += cc.get_supported_arguments('/UndefIntOverflow-', checked: 'require')
else
  # GCC-like and Clang
  smbcore_args += cc.get_supported_arguments('-fwrapv', checked: 'require')

  # These seem to be Clang-only. Helps enforce proper enum usage.
  smbcore_args += cc.get_supported_arguments('-Wimplicit-int-enum-cast')
  smbcore_args += cc.get_supported_arguments('-Wswitch')
endif

# Turn on warnings for implicit sign conversions
smbcore_args += cc.get_supported_arguments('-Wsign-conversion')

smbcore = library('smbcore',
  ['smbcore.c', 'detectrom.c', 'deserialize.c', 'ram_6502_serialization.c', 'areadata.c',
   'common.c',
   'common_sound.c',
   'smb2j_altsound.c',
   'area.c',
   'smb2jonly.c',
  ],
  include_directories: ['../../include/smbcore'],
  c_args: smbcore_args,
  link_with: [],
)
