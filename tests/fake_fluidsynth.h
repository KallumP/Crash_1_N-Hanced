#ifndef _TESTS_FAKE_FLUIDSYNTH_H_
#define _TESTS_FAKE_FLUIDSYNTH_H_

/* fluidsynth's calls for the tests, which watch the audio thread while music is unloaded */
extern void FakeFluidReset();
extern int FakeFluidUnloads();
extern int FakeFluidMixedWhileUnloading();
extern int FakeFluidSynthsMade();
extern int FakeFluidCallsWithoutAPlayer();

#endif /* _TESTS_FAKE_FLUIDSYNTH_H_ */
