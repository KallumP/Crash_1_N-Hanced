#ifndef _PC_SCREEN_FIT_H_
#define _PC_SCREEN_FIT_H_

#ifdef __cplusplus
extern "C" {
#endif

/* where in the window the game's picture is drawn, in pixels from the bottom left */
typedef struct {
  int x, y, w, h;
} screen_area;

#define PICTURE_COLUMNS 512 /* the game's, across a 4:3 picture */
#define PICTURE_ROWS    240 /* however wide the picture is */

/* the window, when it doesn't fill the screen: 4:3, or 16:9 to the nearest pixel */
#define WINDOW_HEIGHT     768
#define WINDOW_WIDTH      ((WINDOW_HEIGHT * 4) / 3)
#define WINDOW_WIDTH_WIDE ((WINDOW_HEIGHT * 16 + 8) / 9)

extern int WindowWidth(int widescreen);
extern void FitPicture(int window_w, int window_h, screen_area *area);
extern void FitWidePicture(int window_w, int window_h, screen_area *area);
/* how many of the game's columns wide an area's picture is: its rows stay as tall */
extern int PictureColumns(const screen_area *area);
/* the screen's columns count from its middle */
extern int PictureLeftColumn(int columns);

#ifdef __cplusplus
}
#endif

#endif /* _PC_SCREEN_FIT_H_ */
