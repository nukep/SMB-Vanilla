#include "timer.h"
#include "smbcore/base_public.h"

#ifdef USE_SDL2
#include <SDL2/SDL.h>
#else
#include <SDL3/SDL.h>
#endif
#include <math.h>

// Run the callback at the specified frequency (events per second, such as the fps).
int timer_run_at_frequency(double hz, void *userdata, int (*cb)(void *userdata)) {
#ifdef USE_SDL2
  SDL_Init(SDL_INIT_TIMER);
#endif

  u64 perffreq = SDL_GetPerformanceFrequency();
  u64 begin = SDL_GetPerformanceCounter();
  u64 period = (u64)floor((double)perffreq / (double)hz);

  while (1) {
    int result = cb(userdata);
    if (result != 0) {
      return result;
    }

    u64 end = SDL_GetPerformanceCounter();
    u64 next_time = begin + period;

    u64 sleep_for = next_time - end;
    if (sleep_for >= (u64)INT64_MIN) {
      // this is "sleep_for < 0", but the unsigned modulo version of it
      begin = end;
    } else {
      begin = next_time;

      u32 ms = (u32)(sleep_for * 1000 / perffreq);

      SDL_Delay(ms);
    }
  }
}
