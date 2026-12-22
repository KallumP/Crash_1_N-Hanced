#include "gool.h"

/* the tests link the original sound code, but not the object code it places voices with */
int GoolTransform2(vec *in, vec *out, int flag) {
  *out = *in;
  return 0;
}