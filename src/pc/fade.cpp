#include "fade.h"

static fade_frame Frame(int counter, int brightness) {
  fade_frame frame;

  frame.counter = counter;
  frame.brightness = brightness;
  return frame;
}

/* holds_black: a fade to black that ends stays black (-2) until the screen changes */
static fade_frame FadeToBlackStep(int counter, int step, int holds_black) {
  counter += step;
  if (counter == 0 && holds_black) { return Frame(-2, 256); }
  return Frame(counter, counter + 256);
}

fade_frame FadeStep(int counter, int step, int holds_black) {
  if (counter == 0) { return Frame(0, FADE_NO_OVERLAY); }
  if (counter < -2) { return FadeToBlackStep(counter, step, holds_black); }
  if (counter < 0) { return Frame(-1, 256); }
  return Frame(counter - step, counter - step);
}
