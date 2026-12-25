#pragma once
// Pandory DX: frame pace, frame skip, the profile line, cabinet keys. See pandory_port.cpp.
#ifdef __cplusplus
extern "C" {
#endif
void pandory_mark(int event);      // the game's own profiler events (enum ProfilerGameEvent)
void pandory_frame_begin(void);
void pandory_frame_end(double audioWaitMs);
void pandory_audio_ms(double ms);  // CPU time of one sound update (sound thread)
void pandory_defaults(void);       // display defaults of a fresh install
int pandory_quit_held(void);       // Start held + button 4
#ifdef __cplusplus
}
#endif
