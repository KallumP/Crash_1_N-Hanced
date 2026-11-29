/*
 * every texture atlas in one sheet. see sheet.h
 */
#include <string.h>
#include "sheet.h"

void SheetStart(texture_sheet *sheet, int width, int height) {
  memset(sheet, 0, sizeof(*sheet));
  sheet->width = width;
  sheet->height = height;
}

/* an atlas w by h put in the sheet: on the shelf if it fits, else on a new one below; its index, or -1 if there's
   no room */
int SheetAdd(texture_sheet *sheet, int w, int h) {
  sheet_region *region;
  int bordered_w, bordered_h;

  bordered_w = w + 2*SHEET_BORDER;
  bordered_h = h + 2*SHEET_BORDER;
  if (sheet->count == SHEET_REGIONS_MAX || bordered_w > sheet->width) { return -1; }
  if (sheet->shelf_x + bordered_w > sheet->width) {
    sheet->shelf_y += sheet->shelf_h;
    sheet->shelf_x = 0;
    sheet->shelf_h = 0;
  }
  if (sheet->shelf_y + bordered_h > sheet->height) { return -1; }
  region = &sheet->regions[sheet->count];
  region->x = sheet->shelf_x + SHEET_BORDER;
  region->y = sheet->shelf_y + SHEET_BORDER;
  region->w = w;
  region->h = h;
  sheet->shelf_x += bordered_w;
  if (bordered_h > sheet->shelf_h) { sheet->shelf_h = bordered_h; }
  return sheet->count++;
}

/* an atlas's uv (0 to 1 across it) as the sheet's */
void SheetUv(const texture_sheet *sheet, int idx, float u, float v, float *sheet_u, float *sheet_v) {
  const sheet_region *region;

  region = &sheet->regions[idx];
  *sheet_u = (region->x + u*region->w) / sheet->width;
  *sheet_v = (region->y + v*region->h) / sheet->height;
}

/* how far down the shelves reach, borders and all */
int SheetUsedHeight(const texture_sheet *sheet) {
  return sheet->shelf_y + sheet->shelf_h;
}
