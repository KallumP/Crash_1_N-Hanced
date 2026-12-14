#ifndef _TESTS_COUNTING_AUDIO_H_
#define _TESTS_COUNTING_AUDIO_H_

/* a real audio thread, on the driver that plays to nowhere, with a voice counting its mixes */
extern void OpenCountingAudio();
extern void CloseCountingAudio();
extern int CountedMixes();

#endif /* _TESTS_COUNTING_AUDIO_H_ */
