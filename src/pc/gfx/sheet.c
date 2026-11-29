/*
 * every texture atlas in one sheet. see sheet.h
 */
#include <string.h>
#include "sheet.h"

void SheetStart(texture_sheet *sheet, int width, int height) {
}

int SheetAdd(texture_sheet *sheet, int w, int h) {
  return -2;
}

void SheetUv(const texture_sheet *sheet, int idx, float u, float v, float *sheet_u, float *sheet_v) {
  *sheet_u = *sheet_v = 0;
}
