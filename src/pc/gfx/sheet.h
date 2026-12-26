#ifndef _PC_GFX_SHEET_H_
#define _PC_GFX_SHEET_H_

#ifdef __cplusplus
extern "C" {
#endif

/*
 * every texture atlas packed into one sheet (one gl texture), so drawing doesn't switch textures between them: in
 * shelves left to right, each atlas inside a border a texel wide (its edge copied out, as clamping an atlas of its
 * own would), its uvs mapped into the sheet
 */
#define SHEET_REGIONS_MAX 256
#define SHEET_BORDER      1

typedef struct {
  int x, y, w, h; /* inside its border */
} sheet_region;

typedef struct {
  int width, height;
  int shelf_x, shelf_y, shelf_h; /* where the next goes, and the shelf's height so far */
  int count;
  sheet_region regions[SHEET_REGIONS_MAX];
} texture_sheet;

extern void SheetStart(texture_sheet *sheet, int width, int height);
extern int SheetAdd(texture_sheet *sheet, int w, int h);
extern void SheetUv(const texture_sheet *sheet, int idx, float u, float v, float *sheet_u, float *sheet_v);
extern int SheetUsedHeight(const texture_sheet *sheet);

#ifdef __cplusplus
}
#endif

#endif /* _PC_GFX_SHEET_H_ */
