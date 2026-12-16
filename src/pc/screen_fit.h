#ifndef _PC_SCREEN_FIT_H_
#define _PC_SCREEN_FIT_H_

#ifdef __cplusplus
extern "C" {
#endif

/* where in the window the game's picture is drawn, in pixels from the bottom left */
typedef struct {
  int x, y, w, h;
} screen_area;

#define WINDOW_HEIGHT 768

/* the window's, when it doesn't fill the screen */
extern int WindowWidth(int widescreen);
extern void FitPicture(int window_w, int window_h, screen_area *area);
extern void FitWidePicture(int window_w, int window_h, screen_area *area);
/* how many of the game's columns wide an area's picture is: its rows stay as tall */
extern int PictureColumns(const screen_area *area);

#ifdef __cplusplus
}
#endif

#endif /* _PC_SCREEN_FIT_H_ */
