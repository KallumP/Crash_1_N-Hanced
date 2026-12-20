#ifndef _PC_FADE_H_
#define _PC_FADE_H_

#ifdef __cplusplus
extern "C" {
#endif

/*
 * the screen's fade (pc), split from its drawing: fade_counter below 0 fades to black
 * (-2 and -1 hold it black), above 0 fades in from black, 0 is no fade
 */
#define FADE_NO_OVERLAY -1 /* brightness when nothing is drawn */

typedef struct {
  int counter;    /* fade_counter after this frame */
  int brightness; /* the overlay to draw this frame, or FADE_NO_OVERLAY */
} fade_frame;

extern fade_frame FadeStep(int counter, int step, int holds_black);

#ifdef __cplusplus
}
#endif

#endif /* _PC_FADE_H_ */
