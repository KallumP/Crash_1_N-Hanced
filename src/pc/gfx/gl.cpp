/*
 * opengl pc gfx backend
 */
#include <GL/gl.h>
#ifdef _WIN32
/* opengl32.dll only exports gl 1.1; load newer functions at runtime */
#include <GL/glext.h>
static PFNGLACTIVETEXTUREPROC pglActiveTexture;
static PFNGLBLENDEQUATIONPROC pglBlendEquation;
#define glActiveTexture pglActiveTexture
#define glBlendEquation pglBlendEquation
#endif
static PFNGLFOGCOORDPOINTERPROC pglFogCoordPointer = 0;
#include "gl.h"
#include "pcgfx.h"
#include "globals.h"
#include "level.h"
#include "pbak.h"
#include "audio.h"
#include "pc/gfx/tex.h"
#include "pc/gfx/sheet.h"
#include "pc/gfx/gldepth.h"
#include "pc/gfx/soft.h"
#include "pc/settings.h"
#include "pc/firstperson.h"
#include "pc/card_game.h"
#include "pc/savepoint.h"
#include "pc/time.h"
#include "pc/replay.h"
#include "pc/pace.h"
#include "pc/tween.h"
#include "pc/ghost.h"
#include "ghost_prims.h"
#include "glstencil.h"
#include "shadow_order.h"
#include "pc/screen_fit.h"
#include "pc/enhancedtitle.h"
#include "pc/coop.h"
#include "pc/fade.h"
#include "pc/widescreen.h"

#ifdef CFLAGS_GUI
#include "ext/gui.h"
#define CIMGUI_USE_OPENGL2
#define CIMGUI_DEFINE_ENUMS_AND_STRUCTS
#include "cimgui.h"
#include "cimgui_impl.h"
#endif

int GLCreateTexture(dim2 dim, uint8_t *buf) {
  GLuint texid;

  glGenTextures(1, &texid);
  glActiveTexture(GL_TEXTURE0);
  glBindTexture(GL_TEXTURE_2D, texid);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, dim.w, dim.h, 0,
    GL_RGBA, GL_UNSIGNED_BYTE, buf);
  glBindTexture(GL_TEXTURE_2D, 0);
  return texid;
}

static void GLDeleteTexture(int texid) {
  GLuint name = texid;

  glDeleteTextures(1, &name);
}

static void GLUpdateTexture(int texid, rect2 rect, uint8_t *buf) {
  glBindTexture(GL_TEXTURE_2D, texid);
  glTexSubImage2D(GL_TEXTURE_2D, 0, rect.x, rect.y, rect.w, rect.h,
    GL_RGBA, GL_UNSIGNED_BYTE, buf);
  glBindTexture(GL_TEXTURE_2D, 0);
}

#define GL_SHEET_WIDTH  4096
#define GL_SHEET_HEIGHT 16384      /* the most the shelves may reach; the texture is cut to the height used */
#define GL_SHEET_TEXID  0x40000000 /* texture ids at or past this are regions of the sheet */

static texture_sheet sheet;
static int sheet_texid = 0;
static int flat_texid = -1; /* 128 grey, doubled by GL_RGB_SCALE 2: an untextured tri keeps its colour, textured */

static int GLIsSheetRegion(int texid) {
  return texid >= GL_SHEET_TEXID;
}

static int GLTextureOrFlat(int texid) {
  return texid == -1 ? flat_texid : texid;
}

static int GLBoundTextureOf(int texid) {
  texid = GLTextureOrFlat(texid);
  return GLIsSheetRegion(texid) ? sheet_texid : texid;
}

/* atlases past the graphics card's largest texture get textures of their own */
static void GLForgetSheet() {
  GLint most;

  if (sheet_texid) { GLDeleteTexture(sheet_texid); }
  sheet_texid = 0;
  flat_texid = -1;
  glGetIntegerv(GL_MAX_TEXTURE_SIZE, &most);
  SheetStart(&sheet, min(GL_SHEET_WIDTH, most), min(GL_SHEET_HEIGHT, most));
}

static void GLPutInSheet(uint8_t *src, int src_w, int src_x, int src_y, int dst_x, int dst_y, int w, int h) {
  glPixelStorei(GL_UNPACK_ROW_LENGTH, src_w);
  glPixelStorei(GL_UNPACK_SKIP_PIXELS, src_x);
  glPixelStorei(GL_UNPACK_SKIP_ROWS, src_y);
  glTexSubImage2D(GL_TEXTURE_2D, 0, dst_x, dst_y, w, h, GL_RGBA, GL_UNSIGNED_BYTE, src);
}

/* the edges an update reaches are copied into the one texel border, so a uv at an edge samples it, as clamped */
static void GLUpdateSheetRegion(int texid, rect2 rect, uint8_t *buf) {
  sheet_region *region;
  int x, y, left, right, top, bottom;

  region = &sheet.regions[texid - GL_SHEET_TEXID];
  x = region->x + rect.x;
  y = region->y + rect.y;
  left = rect.x == 0;
  right = rect.x + rect.w == region->w;
  top = rect.y == 0;
  bottom = rect.y + rect.h == region->h;
  glBindTexture(GL_TEXTURE_2D, sheet_texid);
  GLPutInSheet(buf, rect.w, 0, 0, x, y, rect.w, rect.h);
  if (left) { GLPutInSheet(buf, rect.w, 0, 0, x - 1, y, 1, rect.h); }
  if (right) { GLPutInSheet(buf, rect.w, rect.w - 1, 0, x + rect.w, y, 1, rect.h); }
  if (top) { GLPutInSheet(buf, rect.w, 0, 0, x, y - 1, rect.w, 1); }
  if (bottom) { GLPutInSheet(buf, rect.w, 0, rect.h - 1, x, y + rect.h, rect.w, 1); }
  if (left && top) { GLPutInSheet(buf, rect.w, 0, 0, x - 1, y - 1, 1, 1); }
  if (right && top) { GLPutInSheet(buf, rect.w, rect.w - 1, 0, x + rect.w, y - 1, 1, 1); }
  if (left && bottom) { GLPutInSheet(buf, rect.w, 0, rect.h - 1, x - 1, y + rect.h, 1, 1); }
  if (right && bottom) { GLPutInSheet(buf, rect.w, rect.w - 1, rect.h - 1, x + rect.w, y + rect.h, 1, 1); }
  glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
  glPixelStorei(GL_UNPACK_SKIP_PIXELS, 0);
  glPixelStorei(GL_UNPACK_SKIP_ROWS, 0);
  glBindTexture(GL_TEXTURE_2D, 0);
}

/* regions can only be kept before GLMakeSheet; an atlas past that, or past a full sheet, gets a texture of its own */
static int GLCreateAtlas(dim2 dim, uint8_t *buf) {
  int idx;

  idx = sheet_texid ? -1 : SheetAdd(&sheet, dim.w, dim.h);
  return idx < 0 ? GLCreateTexture(dim, buf) : GL_SHEET_TEXID + idx;
}

static void GLMakeSheet() {
  dim2 sheet_dim;

  sheet.height = SheetUsedHeight(&sheet);
  sheet_dim.w = sheet.width;
  sheet_dim.h = sheet.height;
  sheet_texid = GLCreateTexture(sheet_dim, 0);
}

/* a region goes with the sheet (GLForgetSheet) */
static void GLDeleteAtlas(int texid) {
  if (!GLIsSheetRegion(texid)) { GLDeleteTexture(texid); }
}

static void GLUpdateAtlas(int texid, rect2 rect, uint8_t *buf) {
  if (GLIsSheetRegion(texid)) { GLUpdateSheetRegion(texid, rect, buf); }
  else { GLUpdateTexture(texid, rect, buf); }
}

static void GLStartTextures() {
  static uint32_t grey = 0xFF808080;
  dim2 texel;
  rect2 rect;
  int texid;

  GLForgetSheet();
  TexturesInit(GLCreateAtlas, GLDeleteAtlas, GLUpdateAtlas);
  texel.w = texel.h = 1;
  texid = GLCreateAtlas(texel, 0);
  GLMakeSheet();
  flat_texid = GLIsSheetRegion(texid) ? texid : -1;
  if (flat_texid == -1) { return; }
  rect.x = 0; rect.y = 0; rect.dimension = texel;
  GLUpdateSheetRegion(flat_texid, rect, reinterpret_cast<uint8_t*>(&grey));
}

/* a frame's worth of ticks before the first frame is timed, so objects that
 * scale a speed by it when they spawn (a native near the spawn) don't get 0 */
gl_context context = { .ticks_per_frame = 34 };
gl_callbacks callbacks = { 0 };
rect2 screen = { .x = -PICTURE_COLUMNS/2, .y = -PICTURE_ROWS/2, .w = PICTURE_COLUMNS, .h = PICTURE_ROWS };
prim_struct prim_links[2048];
int image_texid = 0;

extern ns_struct ns;
extern entry *cur_zone;
extern int paused;
extern int draw_count;
extern int rcnt_stopped;
extern uint32_t ticks_elapsed;
extern rgb8 vram_fill_color, next_vram_fill_color;
extern pbak_frame *cur_pbak_frame;
extern sw_transform_struct params;

#ifdef CFLAGS_GUI
void GLInitGui() {
  ImGui_ImplOpenGL2_Init();
}

void GLKillGui() {
  ImGui_ImplOpenGL2_Shutdown();
}
#endif

int textures_inited=0;
/* gl */
int GLInit(gl_callbacks *_callbacks) {
  rect2 window;
  int i;

  callbacks = *_callbacks;
  pglFogCoordPointer = (PFNGLFOGCOORDPOINTERPROC)callbacks.proc_addr("glFogCoordPointer");
#ifdef _WIN32
  pglActiveTexture = (PFNGLACTIVETEXTUREPROC)callbacks.proc_addr("glActiveTexture");
  pglBlendEquation = (PFNGLBLENDEQUATIONPROC)callbacks.proc_addr("glBlendEquation");
#endif
#ifdef CFLAGS_GUI
  GLInitGui();
#endif
  GLStartTextures();
  textures_inited=1;
  screen.x = -PICTURE_COLUMNS/2;
  screen.y = -PICTURE_ROWS/2;
  screen.w = PICTURE_COLUMNS;
  screen.h = PICTURE_ROWS;
  glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
  return SUCCESS;
}

int GLKill() {
  if (context.prims_head) {
    free(context.prims_head);
    context.prims_head = 0;
  }
  TexturesKill();
  GLForgetSheet();
  textures_inited=0;
  if (image_texid) {
    GLDeleteTexture(image_texid);
    image_texid = 0;
  }
#ifdef CFLAGS_GUI
  // GLKillGui(); /* removed for now */
#endif
  return SUCCESS;
}

int GLSetupPrims() {
  if (!textures_inited) {
    GLStartTextures();
    textures_inited=1;
  }
  if (!context.prims_head) // not in orig
    context.prims_head = calloc(1,GL_PRIMS_SIZE);
  GLResetPrims(&context);
  return SUCCESS;
}

static ghost_prims_list ghosts;

void GLGhostBegin() {
  GhostPrimsBegin(&ghosts, context.prims_tail);
}

void GLGhostEnd(int opacity) {
  GhostPrimsEnd(&ghosts, context.prims_tail, opacity);
}

static void GLMarkGhostTris(void *prim, poly3i *tris, int count) {
  int opacity, i;

  opacity = GhostPrimsOpacityOf(&ghosts, prim);
  if (opacity == GHOST_PRIMS_NONE) { return; }
  for (i=0;i<count;i++)
    GhostTri(&tris[i], opacity);
}

void GLResetPrims(gl_context *gc) {
  gc->prims_tail = gc->prims_head;
  GhostPrimsClear(&ghosts);
  GLResetOT(gc->ot, 2048);
}

void GLDrawRect(int x, int y, int w, int h, int r, int g, int b) {
  quad q;
  int i;
  q.p[0].x =   x; q.p[0].y =   y;
  q.p[1].x = x+w; q.p[1].y =   y;
  q.p[3].x =   x; q.p[2].y = y+h;
  q.p[2].x = x+w; q.p[3].y = y+h;
  for (i=0;i<4;i++) {
    q.p[i].x += screen.x;
    q.p[i].y += screen.y;
  }
  glColor4ub(r, g, b, 255);
  glBegin(GL_QUADS);
  for (i=0;i<4;i++)
    glVertex3i(q.p[i].x, -q.p[i].y, -1);
  glEnd();
  glColor4ub(255, 255, 255, 255);
}

void GLDrawOverlay(int brightness) {
  quad q;
  int i, adj[16];
  adj[0] = 12; adj[1] = 25; adj[2] = 38; adj[3] = 51;
  adj[4] = 64; adj[5] = 77; adj[6] = 91; adj[7] =105;
  adj[8] =120; adj[9] =135; adj[10]=151; adj[11]=167;
  adj[12]=185; adj[13]=203; adj[14]=225; adj[15]=255;
  if (brightness) {
    brightness = limit(brightness>>4,1,16)-1;
    brightness = adj[brightness];
    q.p[0].x = screen.x;          q.p[0].y = screen.y;
    q.p[1].x = screen.x+screen.w; q.p[1].y = screen.y;
    q.p[3].x = screen.x;          q.p[2].y = screen.y+screen.h;
    q.p[2].x = screen.x+screen.w; q.p[3].y = screen.y+screen.h;
    glEnable(GL_BLEND);
    glColor4ub(0, 0, 0, brightness);
    glBegin(GL_QUADS);
    for (i=0;i<4;i++)
      glVertex3i(q.p[i].x, -q.p[i].y, -1);
    glEnd();
    glDisable(GL_BLEND);
    glColor4ub(255, 255, 255, 255);
  }
}

/*
 * a picture's quad, with the texture's own colours (pc): drawing the game's
 * tris leaves the texture environment doubling them (GL_RGB_SCALE 2, see
 * GLSetTexture), which made a loading screen drawn after them twice as bright;
 * the game's texture environment is put back after
 */
static void GLDrawImageQuad(quad *q) {
  GLint env_mode;
  GLfloat rgb_scale;
  int i;

  glGetTexEnviv(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, &env_mode);
  glGetTexEnvfv(GL_TEXTURE_ENV, GL_RGB_SCALE, &rgb_scale);
  glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
  glTexEnvf(GL_TEXTURE_ENV, GL_RGB_SCALE, 1.0f);
  glBegin(GL_QUADS);
  glColor4ub(255, 255, 255, 255);
  for (i=0;i<4;i++) {
    glTexCoord2f((i%3)?1.0:0, (i/2)?1.0:0);
    glVertex3i(q->p[i].x, -q->p[i].y, -1);
  }
  glEnd();
  glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, env_mode);
  glTexEnvf(GL_TEXTURE_ENV, GL_RGB_SCALE, rgb_scale);
}

/* a texture for a picture drawn bigger or smaller than its pixels: smoothed */
int GLCreatePictureTexture(dim2 dim, uint8_t *buf) {
  int texid;

  texid = GLCreateTexture(dim, buf);
  glBindTexture(GL_TEXTURE_2D, texid);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glBindTexture(GL_TEXTURE_2D, 0);
  return texid;
}

/* a picture with see-through parts over what's drawn, filling at (in screen units, from the centre) */
void GLDrawPicture(int texid, rect2 *at) {
  quad q;

  q.p[0].x = at->x;         q.p[0].y = at->y;
  q.p[1].x = at->x + at->w; q.p[1].y = at->y;
  q.p[2].x = at->x + at->w; q.p[2].y = at->y + at->h;
  q.p[3].x = at->x;         q.p[3].y = at->y + at->h;
  glActiveTexture(GL_TEXTURE0);
  glBindTexture(GL_TEXTURE_2D, texid);
  glEnable(GL_TEXTURE_2D);
  glEnable(GL_BLEND);
  GLDrawImageQuad(&q);
  glDisable(GL_BLEND);
  glDisable(GL_TEXTURE_2D);
  glBindTexture(GL_TEXTURE_2D, 0);
}

void GLDrawImage(dim2 *dim, uint8_t *buf, pnt2 *loc) {
  quad q;
  rect2 rect;
  pnt2 _loc;
  int i;

  rect.x=0;rect.y=0;
  rect.dimension = *dim;
  if (image_texid)
    GLDeleteTexture(image_texid);
  image_texid = GLCreateTexture(rect.dimension, buf);
  q.p[0].x =      0; q.p[0].y =      0;
  q.p[1].x = dim->w; q.p[1].y =      0;
  q.p[3].x =      0; q.p[2].y = dim->h;
  q.p[2].x = dim->w; q.p[3].y = dim->h;
  if (!loc) {
    loc = &_loc;
    loc->x = (int32_t)-dim->w/2; /* centered */
    loc->y = (int32_t)-dim->h/2;
  }
  for (i=0;i<4;i++) {
    q.p[i].x += loc->x;
    q.p[i].y += loc->y;
  }
  glActiveTexture(GL_TEXTURE0);
  glBindTexture(GL_TEXTURE_2D, image_texid);
  glEnable(GL_TEXTURE_2D);
  GLDrawImageQuad(&q);
  glDisable(GL_TEXTURE_2D);
  glBindTexture(GL_TEXTURE_2D, 0);
}

/* a wide picture has more columns of the screen at each side, not wider ones */
static void GLSetScreenColumns(const screen_area *area) {
  int columns;

  columns = PictureColumns(area);
  screen.x = PictureLeftColumn(columns);
  screen.w = columns;
  params.picture_columns = columns;
}

/* the clear before it blacks the whole window, leaving bars around the area */
static void GLDrawPictureIn(const screen_area *area) {
  glViewport(area->x, area->y, area->w, area->h);
  GLSetScreenColumns(area);
}

/* fit: how the picture fits the window (see pc/screen_fit.h) */
static void GLFitPictureWith(void (*fit)(int, int, screen_area*)) {
  screen_area area;
  int w, h;

  if (!callbacks.drawable_size) { return; }
  (*callbacks.drawable_size)(&w, &h);
  (*fit)(w, h, &area);
  GLDrawPictureIn(&area);
}

static void GLFitPicture() {
  GLFitPictureWith(FitPicture);
}

static void GLFitLevelPicture() {
  if (WidescreenGameApplies())
    GLFitPictureWith(FitWidePicture);
  else
    GLFitPicture();
}

/*
 * clear the screen, draw an rgba image centered and show it immediately.
 * used for the level loading screen, which is drawn outside the frame loop
 * (so this doesn't use GLClear, which reads the current zone)
 */
void GLShowImage(dim2 *dim, uint8_t *buf) {
  glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
  GLFitPicture();
  glMatrixMode(GL_PROJECTION);
  glLoadIdentity();
  glFrustum(screen.x, screen.x+screen.w, screen.y, screen.y+screen.h,
            1.0, 100000.0);
  glMatrixMode(GL_MODELVIEW);
  glLoadIdentity();
  GLDrawImage(dim, buf, 0);
  if (callbacks.post_update)
    (*callbacks.post_update)();
}

/*
 * tris are drawn in runs: tris drawn with the same gl state are gathered
 * into a vertex array, drawn (GLEndTris) before the state changes (pc; a
 * glBegin per tri, a call per vertex, took most of a frame)
 */
typedef struct {
  float x, y, z;
  float u, v;
  rgba color; /* as glColor4ui: full range */
  float mist_share;
} gl_tri_vertex;

static gl_tri_vertex *run_verts = 0;
static int run_len = 0, run_size = 0;
static int draws_mist = 0;
static int only_writes_depth = 0; /* see GLWriteTriDepths */

static void GLEndTris() {
  if (!run_len) { return; }
  glVertexPointer(3, GL_FLOAT, sizeof(gl_tri_vertex), &run_verts[0].x);
  glTexCoordPointer(2, GL_FLOAT, sizeof(gl_tri_vertex), &run_verts[0].u);
  glColorPointer(4, GL_UNSIGNED_INT, sizeof(gl_tri_vertex), &run_verts[0].color);
  if (draws_mist)
    (*pglFogCoordPointer)(GL_FLOAT, sizeof(gl_tri_vertex), &run_verts[0].mist_share);
  glDrawArrays(GL_TRIANGLES, 0, run_len);
  run_len = 0;
}

/* room in the run for count more vertices */
static void GLMakeRoomForTris(int count) {
  gl_tri_vertex *verts;
  int size;

  if (run_len + count <= run_size) { return; }
  size = (run_size + count) * 2;
  verts = static_cast<gl_tri_vertex*>(realloc(run_verts, size * sizeof(gl_tri_vertex)));
  if (!verts) { return; }
  run_verts = verts;
  run_size = size;
}

static void GLFadeIntoMist(gl_tri_vertex *vert, int32_t depth, int flags) {
  vert->mist_share = 0;
  if (!draws_mist || !GLPrimIsMisted(flags)) { return; }
  vert->mist_share = MistShareAt(&params.zone_mist, depth);
  vert->color.a = MistAlpha(vert->color.a, vert->mist_share, only_writes_depth);
}

/* draw a tri; model tris (depth != 0) are placed at the gl depth of their vertex depths plus z_offs */
static void GLDrawTri(poly3i *poly, int depth, int z_offs) {
  gl_tri_vertex *vert;
  float u, v;
  int ii, texid;

  GLMakeRoomForTris(3);
  if (run_len + 3 > run_size) { return; } /* out of memory */
  texid = GLTextureOrFlat(poly->texid);
  for (ii=0;ii<3;ii++) {
    vert = &run_verts[run_len++];
    vert->color = poly->colors[ii];
    GLFadeIntoMist(vert, poly->verts[ii].z, poly->flags);
    u = poly->texid == -1 ? 0.5f : poly->uvs[ii].x;
    v = poly->texid == -1 ? 0.5f : poly->uvs[ii].y;
    vert->u = u;
    vert->v = v;
    if (GLIsSheetRegion(texid))
      SheetUv(&sheet, texid - GL_SHEET_TEXID, u, v, &vert->u, &vert->v);
    vert->x = poly->verts[ii].x;
    vert->y = poly->verts[ii].y;
    if (depth)
      vert->z = -GLDepthFromZ(poly->verts[ii].z + z_offs);
    else
      vert->z = 0; /* depth 0 passes GL_LEQUAL against anything, so the depth test can stay on */
  }
}

/* the gl state tris are drawn with, so it's only changed when a tri needs it changed */
typedef struct {
  int lines;    /* polygon mode: lines (1), filled (0), or not set yet (-1) */
  int blend;    /* GLPrimBlendMode */
  int texid;    /* bound texture, or -1 for untextured */
  int depth_write; /* tris write their depth as they're drawn */
  int skips_clear_texels;
  int ghost;    /* coloured as a ghost (1), as their texture (0), or not set yet (-1) */
  int fades_to_black; /* in mist (1), to the mist's colour (0), or not set yet (-1) */
  gl_stencil_use stencil;
} gl_tri_state;

static void GLSetPolygonMode(gl_tri_state *state, int lines) {
  if (lines == state->lines) { return; }
  GLEndTris();
  if (lines)
    glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
  else
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
  state->lines = lines;
}

static void GLSetBlendMode(gl_tri_state *state, int mode) {
  if (mode == state->blend) { return; }
  GLEndTris();
  if (mode == 2) { glBlendEquation(GL_FUNC_REVERSE_SUBTRACT); }
  else if (state->blend == 2)  { glBlendEquation(GL_FUNC_ADD); }
  switch (mode) {
  case 0:
  case 3:
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    break;
  case 1:
    glBlendFunc(GL_ONE, GL_ONE);
    break;
  case 2:
    glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_COLOR);
    break;
  }
  state->blend = mode;
}

/* added or subtracted tris fade to black, which adds and subtracts nothing */
static void GLSetMistColor(gl_tri_state *state, int fades_to_black) {
  const GLfloat black[4] = { 0 };
  GLfloat color[4] = { 0 };

  if (!draws_mist || fades_to_black == state->fades_to_black) { return; }
  GLEndTris();
  color[0] = params.zone_mist.color.r / 255.0f;
  color[1] = params.zone_mist.color.g / 255.0f;
  color[2] = params.zone_mist.color.b / 255.0f;
  glFogfv(GL_FOG_COLOR, fades_to_black ? black : color);
  state->fades_to_black = fades_to_black;
}

static void GLSetDepthWrite(gl_tri_state *state, int depth_write) {
  if (depth_write == state->depth_write) { return; }
  GLEndTris();
  glDepthMask(depth_write ? GL_TRUE : GL_FALSE);
  state->depth_write = depth_write;
}

/* leave out see through texels, which draw nothing but would write a depth or mark the stencil */
static void GLSetSkipsClearTexels(gl_tri_state *state, int skips) {
  if (skips == state->skips_clear_texels) { return; }
  GLEndTris();
  if (skips) {
    glAlphaFunc(GL_GREATER, 0.0f);
    glEnable(GL_ALPHA_TEST);
  }
  else {
    glDisable(GL_ALPHA_TEST);
    glAlphaFunc(GL_GEQUAL, 1.0f);
  }
  state->skips_clear_texels = skips;
}

static void GLSetStencil(gl_tri_state *state, gl_stencil_use use) {
  if (use == state->stencil) { return; }
  GLEndTris();
  if (use == GL_STENCIL_UNUSED) { glDisable(GL_STENCIL_TEST); }
  else { glEnable(GL_STENCIL_TEST); }
  switch (use) {
  case GL_STENCIL_UNUSED:
    break;
  case GL_STENCIL_MARKS_MODEL:
  case GL_STENCIL_MARKS_LEVEL:
    glStencilFunc(GL_ALWAYS, use == GL_STENCIL_MARKS_MODEL, 0xFF);
    glStencilOp(GL_KEEP, GL_KEEP, GL_REPLACE);
    break;
  case GL_STENCIL_OFF_MODELS:
  case GL_STENCIL_ON_MODELS:
    glStencilFunc(GL_EQUAL, use == GL_STENCIL_ON_MODELS, 0xFF);
    glStencilOp(GL_KEEP, GL_KEEP, GL_KEEP);
    break;
  }
  state->stencil = use;
}

static void GLSetTexture(gl_tri_state *state, int texid) {
  texid = GLBoundTextureOf(texid);
  if (texid == state->texid) { return; }
  GLEndTris();
  if (texid == -1) { glDisable(GL_TEXTURE_2D); }
  else {
    if (state->texid == -1) { glEnable(GL_TEXTURE_2D); }
    glBindTexture(GL_TEXTURE_2D, texid);
    glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_COMBINE);
    glTexEnvf(GL_TEXTURE_ENV, GL_COMBINE_RGB, GL_MODULATE);
    glTexEnvf(GL_TEXTURE_ENV, GL_COMBINE_ALPHA, GL_MODULATE);
    glTexEnvf(GL_TEXTURE_ENV, GL_RGB_SCALE, 2.0f);
  }
  state->texid = texid;
  state->ghost = -1; /* so the next GLSetGhostColouring sets the whole tex env again */
}

/*
 * a ghost's tri takes its colour from his ghost colours alone, but its shape
 * from its texture's alpha: a sprite keeps its outline, not its square
 */
static void GLSetGhostColouring(gl_tri_state *state, int ghost) {
  if (ghost == state->ghost) { return; }
  GLEndTris();
  if (ghost) {
    glTexEnvf(GL_TEXTURE_ENV, GL_COMBINE_RGB, GL_REPLACE);
    glTexEnvf(GL_TEXTURE_ENV, GL_SOURCE0_RGB, GL_PRIMARY_COLOR);
    glTexEnvf(GL_TEXTURE_ENV, GL_RGB_SCALE, 1.0f);
  }
  else {
    glTexEnvf(GL_TEXTURE_ENV, GL_COMBINE_RGB, GL_MODULATE);
    glTexEnvf(GL_TEXTURE_ENV, GL_SOURCE0_RGB, GL_TEXTURE);
    glTexEnvf(GL_TEXTURE_ENV, GL_RGB_SCALE, 2.0f);
  }
  state->ghost = ghost;
}

/* drawn tris whose depth is still to be written (see GLWriteTriDepths) */
static poly3i **depth_tris = 0;
static int depth_len = 0, depth_size = 0;

static void GLQueueTriDepth(poly3i *poly) {
  poly3i **tris;
  int size;

  if (depth_len == depth_size) {
    size = (depth_size + 1) * 2;
    tris = static_cast<poly3i**>(realloc(depth_tris, size * sizeof(poly3i*)));
    if (!tris) { return; }
    depth_tris = tris;
    depth_size = size;
  }
  depth_tris[depth_len++] = poly;
}

/*
 * write the queued tris' depths, for fully opaque texels only, pushed back by
 * the tolerance so that a model only just behind one (e.g. a shadow on a
 * crate top, or crash's feet on the ground) can still draw over it. they're
 * held back until the next depth tested tri (see GLWritesQueuedDepthsBefore),
 * or the end: untested tris are drawn at depth 0 and read none, so the level's
 * tris between two models are written together
 */
static void GLWriteTriDepths(gl_tri_state *state) {
  int i;

  if (!depth_len) { return; }
  GLEndTris();
  GLSetDepthWrite(state, 0);
  GLSetSkipsClearTexels(state, 0);
  GLSetStencil(state, GL_STENCIL_UNUSED);
  GLSetPolygonMode(state, 0);
  glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
  glDepthMask(GL_TRUE);
  glEnable(GL_ALPHA_TEST);
  only_writes_depth = 1;
  for (i=0;i<depth_len;i++) {
    GLSetTexture(state, depth_tris[i]->texid); /* alpha tested against its texels */
    GLDrawTri(depth_tris[i], 1, GL_DEPTH_TOLERANCE);
  }
  GLEndTris();
  only_writes_depth = 0;
  glDisable(GL_ALPHA_TEST);
  glDepthMask(GL_FALSE);
  glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
  depth_len = 0;
}

static int GLTriDepthTested(
  poly3i *poly,
  int level_has_depth,
  int models_have_depth,
  int every_polygon) {
  if (poly->type != 1) { return 0; }
  if (GLPrimModelDepthTested(poly->flags, models_have_depth, level_has_depth))
    return 1;
  return GLPrimLevelDepthTested(poly->flags, every_polygon);
}

/* whether the tri's depth is written after it is drawn */
static int GLTriWritesDepth(
  poly3i *poly,
  int depth_tested,
  int level_has_depth,
  int models_have_depth) {
  if (depth_tested && models_have_depth && GLPrimWritesDepth(poly->flags))
    return 1;
  return poly->type == 1 && GLPrimLevelWritesDepth(poly->flags, level_has_depth);
}

static int GLTriWritesDepthAsDrawn(poly3i *poly, int every_polygon) {
  return poly->type == 1 && GLPrimLevelWritesDepthAsDrawn(poly->flags, every_polygon);
}

/*
 * with every polygon drawn a level tri, one that writes its depth or not, is
 * drawn where the level's depths are
 */
static int GLTriDepthOffset(poly3i *poly, int every_polygon) {
  if (poly->type == 1 && GLPrimLevelDepthTested(poly->flags, every_polygon))
    return GL_DEPTH_TOLERANCE;
  return 0;
}

/* gl's fog covers the texture too, unlike the game's */
static void GLBeginMist() {
  draws_mist = MistExists(&params.zone_mist) && pglFogCoordPointer;
  if (!draws_mist) { return; }
  glEnable(GL_FOG);
  glFogi(GL_FOG_COORD_SRC, GL_FOG_COORD);
  glFogi(GL_FOG_MODE, GL_LINEAR);
  glFogf(GL_FOG_START, 0.0f);
  glFogf(GL_FOG_END, 1.0f);
  glEnableClientState(GL_FOG_COORD_ARRAY);
}

static void GLEndMist() {
  if (!draws_mist) { return; }
  glDisableClientState(GL_FOG_COORD_ARRAY);
  glDisable(GL_FOG);
  draws_mist = 0;
}

static void GLBeginPrims() {
  GLBeginMist();
  glEnableClientState(GL_VERTEX_ARRAY);
  glEnableClientState(GL_TEXTURE_COORD_ARRAY);
  glEnableClientState(GL_COLOR_ARRAY);
  glActiveTexture(GL_TEXTURE0);
  glDisable(GL_TEXTURE_2D);
  glEnable(GL_BLEND);
  /*
   * model tris are depth tested against each other (fix_model_draw_order)
   * and, in custom levels, against the level (see GL_PRIM_LEVEL); they
   * don't write depth while drawing, see GLWriteTriDepths. the rest are drawn
   * at depth 0, which passes, so the test stays on throughout
   */
  glEnable(GL_DEPTH_TEST);
  glDepthFunc(GL_LEQUAL);
  glDepthMask(GL_FALSE);
  glAlphaFunc(GL_GEQUAL, 1.0f);
}

static void GLEndPrims() {
  GLEndTris();
  GLEndMist();
  glDisableClientState(GL_VERTEX_ARRAY);
  glDisableClientState(GL_TEXTURE_COORD_ARRAY);
  glDisableClientState(GL_COLOR_ARRAY);
  glDisable(GL_DEPTH_TEST);
  glDepthMask(GL_TRUE); /* so glClear clears depth */
  glDisable(GL_BLEND);
  glDisable(GL_TEXTURE_2D);
  glBindTexture(GL_TEXTURE_2D, 0);
  glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
  glBlendEquation(GL_FUNC_ADD);
  glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
}

void GLDrawPrims(void *data, int count) {
  gl_tri_state state;
  gl_stencil_use stencil;
  poly3i *poly;
  int i, depth, level_has_depth, models_have_depth, every_polygon, as_drawn, custom_level;

  state.lines = -1;
  state.blend = 3;
  state.texid = -1;
  state.depth_write = 0;
  state.skips_clear_texels = 0;
  state.ghost = -1;
  state.fades_to_black = -1;
  custom_level = ns.ldat && ns.ldat->lid == LID_TEST;
  state.stencil = GL_STENCIL_UNUSED;
  every_polygon = SwDrawsEveryPolygon(&params);
  level_has_depth = GLLevelHasDepth(custom_level, every_polygon);
  models_have_depth = GLModelsHaveDepth(
    game_settings.fix_model_draw_order, every_polygon);
  poly = static_cast<poly3i*>(data);
  GLBeginPrims();
  for (i=0;i<count;i++,poly++) {
    depth = GLTriDepthTested(poly, level_has_depth, models_have_depth, every_polygon);
    if (GLWritesQueuedDepthsBefore(depth, depth_len))
      GLWriteTriDepths(&state);
    GLSetPolygonMode(&state, poly->type == 3);
    GLSetBlendMode(&state, GLPrimBlendMode(poly->flags));
    GLSetMistColor(&state, GLPrimIsAddedOrSubtracted(poly->flags));
    GLSetTexture(&state, poly->texid);
    GLSetGhostColouring(&state, (poly->flags & GL_PRIM_GHOST) != 0);
    as_drawn = GLTriWritesDepthAsDrawn(poly, every_polygon);
    GLSetDepthWrite(&state, as_drawn);
    stencil = custom_level ? GLStencilUseOf(poly->flags) : GL_STENCIL_UNUSED;
    GLSetStencil(&state, stencil);
    GLSetSkipsClearTexels(&state, as_drawn || GLStencilIsMarked(stencil));
    GLDrawTri(poly, depth, GLTriDepthOffset(poly, every_polygon));
    if (!as_drawn && GLTriWritesDepth(poly, depth, level_has_depth, models_have_depth))
      GLQueueTriDepth(poly);
  }
  GLWriteTriDepths(&state);
  GLSetDepthWrite(&state, 0);
  GLSetSkipsClearTexels(&state, 0);
  GLSetStencil(&state, GL_STENCIL_UNUSED);
  GLSetGhostColouring(&state, 0); /* for what's drawn after the prims */
  GLEndPrims();
}

void **GLGetPrimsTail() {
  return &context.prims_tail;
}

void GLResetOT(void *ot, int len) {
  prim_struct *link;
  int i;

  link = static_cast<prim_struct*>(ot);
  for (i=0;i<len;i++,link++) {
    link->type = 0;
    link->next = link+1;
  }
}

void GLAddPrim(void *prim, int idx) {
  prim_struct *ps, *it, *next;

  ps = static_cast<prim_struct*>(prim);
  if (!context.ot[idx]) { return; }
  for (it=static_cast<prim_struct*>(context.ot[idx]);(next=PRIM_NEXT(it))&&next->type;it=next);
  PRIM_SETNEXT(it,ps);
  PRIM_SETNEXT(ps,next);
}

/*
 * until another solution is found, for now it is necessary to convert all primitives
 * which are processed by glDrawArrays to triangles, in their order in the OT.
 *
 * alternatives are to
 * 1) a) iterate the OT and group contiguous primitives of the same type;
 *    b) perform a glDrawArrays call for each group
 * 2) manually generate tris instead of quads in sw gfx code
 */
void *trimem=0;
static void GLConvertToTris(void *ot, poly3i **tris, int *count) {
  prim_struct *prim;
  poly3i tri;
  size_t size;
  uint8_t *src, *dst;
  int i, j, k;
  int ot_idx, idx, tris_before;

  if (count)
    *count = 0;
  context.prims_tail = context.prims_head;
  /* iterate ot and compute total size of converted tris */
  src = static_cast<uint8_t*>(ot);
  prim = reinterpret_cast<prim_struct*>(src);
  size = 0;
  while (prim) {
    if (prim->type == 1) { size += sizeof(poly3i); }
    else if (prim->type >= 2) { size += sizeof(poly3i)*2; }
    prim = PRIM_NEXT(prim);
  }
  if (trimem==0)
    trimem=calloc(1,GL_PRIMS_SIZE);
  *tris=static_cast<poly3i*>(trimem);
  prim = reinterpret_cast<prim_struct*>(src);
  src = reinterpret_cast<uint8_t*>(prim);
  dst = reinterpret_cast<uint8_t*>(*tris);
  ot_idx = 0;
  while (src = reinterpret_cast<uint8_t*>(prim)) {
    tris_before = *count;
    if (prim->type == 1) {
      *reinterpret_cast<poly3i*>(dst) = *reinterpret_cast<poly3i*>(src);
      dst += sizeof(poly3i);
      ++(*count);
    }
    else if (prim->type >= 2) {
      int idxs[4] = {0,1,3,2};
      for (j=0;j<2;j++) {
        for (k=0;k<3;k++) {
          idx = idxs[((j*2)+k)%4];
          tri.type = prim->type == 2 ? 1: 3;
          tri.next = 0;
          tri.verts[k] = reinterpret_cast<poly4i*>(src)->verts[idx];
          tri.colors[k] = reinterpret_cast<poly4i*>(src)->colors[idx];
          tri.texid = reinterpret_cast<poly4i*>(src)->texid;
          if (prim->type == 3) {
            tri.texid = -1;
            tri.type = 3;
          }
          tri.flags = reinterpret_cast<poly4i*>(src)->flags;
          tri.uvs[k] = reinterpret_cast<poly4i*>(src)->uvs[idx];
        }
        *reinterpret_cast<poly3i*>(dst) = tri;
        dst += sizeof(poly3i);
        ++(*count);
      }
    }
    else if (prim->type == 0) { ot_idx++; }
    GLMarkGhostTris(src, *tris + tris_before, *count - tris_before);
    prim = PRIM_NEXT(prim);
  }
  dst = reinterpret_cast<uint8_t*>(*tris);
  for (i=0;i<*count;i++) {
    for (j=0;j<3;j++) {
      reinterpret_cast<poly3i*>(dst)->verts[j].y = -reinterpret_cast<poly3i*>(dst)->verts[j].y;
      if (!(reinterpret_cast<poly3i*>(dst)->flags & GL_PRIM_GHOST))
        reinterpret_cast<poly3i*>(dst)->colors[j].a = GLPrimAlpha(reinterpret_cast<poly3i*>(dst)->flags);
    }
    dst += sizeof(poly3i);
  }
}

static void GLDraw(void *ot) {
  poly3i *tris;
  int count;

  GLConvertToTris(ot, &tris, &count);
  ShadowsAfterTheirFloor(tris, count);
  GLDrawPrims(tris, count);
}

int GLRoundTicks(int ticks) {
  if (ticks < 0)
    return 34;
  if (ticks < 19)
    return 17; /* 1/2 frame */
  if (ticks < 36)
    return 34; /* 1 frame */
  if (ticks < 53)
    return 51; /* 1 1/2 frames */
  return ticks;
}

#define GL_PICTURE_TOP  12  /* the rows above and below are borders */
#define GL_PICTURE_ROWS (PICTURE_ROWS - 2*GL_PICTURE_TOP)

static void GLFillPictureRows(int first_row, int rows, rgb8 fill) {
  GLDrawRect(0, GL_PICTURE_TOP+first_row, screen.w, rows, fill.r, fill.g, fill.b);
}

/* through the eye the split moves with the camera, so each frame between fills it too */
void GLFillSky() {
  const rgb8 black = { 0 };
  zone_header *header;
  int split;

  if (cur_display_flags & GOOL_FLAG_DISPLAY_NO_BGC) { return; }
  if (!(cur_display_flags & GOOL_FLAG_DISPLAY_SOLID_BGC)) {
    GLFillPictureRows(0, GL_PICTURE_ROWS, black);
    return;
  }
  header = reinterpret_cast<zone_header*>(cur_zone->items[0]);
  split = FirstPersonGameSkySplitRow(header->vram_fill_height, GL_PICTURE_ROWS);
  GLFillPictureRows(0, split, vram_fill_color);
  GLFillPictureRows(split, GL_PICTURE_ROWS-split, header->vram_fill);
}

static void GLClearPicture() {
  glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
  glLoadIdentity();
  GLFitLevelPicture();
  glMatrixMode(GL_PROJECTION);
  glLoadIdentity();
  /*
   * x and y as the screen; a tri drawn at z=-(gl depth) keeps its depth (0 to
   * 0.5), and one at z=0, the near plane, is nearest
   */
  glOrtho(screen.x, screen.x+screen.w, screen.y, screen.y+screen.h,
          0.0, 2.0);
  glMatrixMode(GL_MODELVIEW);
  glLoadIdentity();
}

void GLClear() {
  GLClearPicture();
  GLFillSky();
}

/* how long this frame lasts (see pc/pace.h), counting frames from when the level changed */
static int32_t GLLevelFrameTicks() {
  static lid_t lid = -1;
  static uint32_t frame = 0;

  if (!ns.ldat) { return FRAME_TICKS; }
  if (ns.ldat->lid != lid) {
    lid = ns.ldat->lid;
    frame = 0;
  }
  return FrameTicks(lid, frame++);
}

/* how long this game frame lasts: the level's pace, or a demo's recorded frame */
static int32_t GLThisFrameTicks() {
  int32_t level_ticks;

  /* counted in a demo too, so the level's frames keep their numbers */
  level_ticks = GLLevelFrameTicks();
  if (pbak_state == PBAK_STATE_PLAYING)
    return DemoFrameTicks(cur_pbak_frame->ticks_elapsed, context.draw_stamp);
  return level_ticks;
}

static coop_view coop_view_now;
static int fade_hidden;

static void GLDrawFadeOverlay(int brightness) {
  if (!fade_hidden) { GLDrawOverlay(brightness); }
}

/* brightness: draw the fade overlay and move the fade on a step */
static void GLDrawFade() {
  fade_frame frame;

  frame = FadeStep(fade_counter, fade_step, !(cur_display_flags & 0x200000));
  fade_counter = frame.counter;
  if (frame.brightness != FADE_NO_OVERLAY)
    GLDrawFadeOverlay(frame.brightness);
}

/* draw the fade overlay as it is, for a frame between game frames */
static void GLDrawFadeStill() {
  if (fade_counter == 0) { return; }
  if (fade_counter < -2)
    GLDrawFadeOverlay(fade_counter + 256);
  else if (fade_counter < 0)
    GLDrawFadeOverlay(256);
  else
    GLDrawFadeOverlay(fade_counter);
}

/* simulate draw area clipping behavior in orig impl */
static void GLDrawBorders() {
  GLDrawRect(0, 0, screen.w, GL_PICTURE_TOP, 0, 0, 0);
  GLDrawRect(0, GL_PICTURE_TOP+GL_PICTURE_ROWS, screen.w, GL_PICTURE_TOP, 0, 0, 0);
}

/*
 * drawing frames between game frames (see pc/tween.h). the game sets
 * tween_draw to draw the sky, terrain and objects part way from the last game
 * frame; frames are drawn while GLUpdate waits for the next game frame
 */
static void (*tween_draw)(int32_t alpha) = 0;
static tween_pacer tween_pace = { 0 }; /* when frames between are due */
static int tween_frames_drawn = 0; /* frames drawn between since the last game frame */

void GLSetTweenDraw(void (*draw)(int32_t alpha)) {
  tween_draw = draw;
}

/* whether to draw frames between game frames, now */
static int GLIsTweening() {
  if (!tween_draw || game_settings.frame_rate <= SETTINGS_FRAME_RATE_MIN) { return 0; }
  if (TimeGetSpeed() != 1) { return 0; } /* a fast replay */
  if (!ns.ldat || ns.ldat->lid == LID_TITLE) { return 0; } /* the title screen draws more than objects */
  return ns.draw_skip_counter == 0 && pbak_state != PBAK_STATE_CHOSEN;
}

/*
 * how long the last frame between took to draw and show, in real ticks, so
 * one is only started with time to show it before the game frame is due, and
 * early enough to be shown on time. the game frame's own is timed too: how
 * far into the game frame it's shown, which the frames between are spaced from
 */
static int32_t between_draw_ticks = 0;
static int32_t draw_start = 0;

static void GLStartTimingDraw() {
  draw_start = TimeRealTicks();
}

static int32_t GLTicksSinceDrawStart() {
  return TimeRealTicks() - draw_start;
}

/*
 * draw (and show) a frame alpha of the way from the last game frame, into the
 * prims after the game frame's, then put the game frame's ot and ghosts back
 */
static void GLDrawTweenFrame(int32_t alpha) {
  static gl_context game_frame;
  static ghost_prims_list game_frame_ghosts;

  game_frame = context;
  game_frame_ghosts = ghosts;
  GLResetOT(context.ot, 2048);
  GLClearPicture();
  (*tween_draw)(alpha);
  TexturesUpdate();
  GLDraw(context.ot);
  GLDrawFadeStill();
  GLDrawBorders();
#ifdef CFLAGS_GUI
  if (igGetDrawData())
    ImGui_ImplOpenGL2_RenderDrawData(igGetDrawData()); /* the last game frame's */
#endif
  if (callbacks.post_update)
    (*callbacks.post_update)();
  context = game_frame;
  ghosts = game_frame_ghosts;
}

/* how far a frame between started now is from the game frame's own to the next, by when it'll be shown */
static int32_t GLBetweenFrameAlpha(int32_t elapsed, int32_t ticks) {
  return TweenAlpha(elapsed + between_draw_ticks - tween_pace.shown_ticks, ticks);
}

/* draw a frame between game frames if one is due, elapsed ticks into a game frame of ticks */
static void GLDrawBetweenFrames(int32_t elapsed, int32_t ticks) {
  uint32_t rate;

  rate = game_settings.frame_rate;
  if (!TweenFrameDue(&tween_pace, elapsed, ticks, rate, between_draw_ticks)) { return; }
  TweenPacerDrew(&tween_pace, elapsed, ticks, rate, between_draw_ticks);
  tween_frames_drawn++;
  GLStartTimingDraw();
  GLDrawTweenFrame(GLBetweenFrameAlpha(elapsed, ticks));
  between_draw_ticks = GLTicksSinceDrawStart();
}

/* wait until the game frame is due, frame_ticks after the last, drawing frames between if on */
static void GLWaitForFrame(int32_t frame_ticks) {
  void (*between)(int32_t, int32_t);
  int32_t elapsed;

  tween_frames_drawn = 0;
  between = 0;
  if (GLIsTweening())
    between = GLDrawBetweenFrames;
  if (TimeIsFixed()) /* recording or replaying inputs? */
    TimeWaitFrameWith(frame_ticks, between);
  else {
    while ((elapsed = GetTicksElapsed() - context.draw_stamp) < frame_ticks) {
      if (between) { (*between)(elapsed, frame_ticks); }
    }
  }
}

/* a crash dying in co-op leaves the level in view for the other, unfaded while he can respawn (coop.h) */
static void GLShowLevelWhileCoopPlayerDies() {
  int one_dies_while_another_plays;

  if (!players[0]) { return; } /* the player slots are made with the objects */
  one_dies_while_another_plays = CoopOneDiesWhileAnotherPlays();
  next_display_flags = CoopViewFlags(&coop_view_now, next_display_flags, one_dies_while_another_plays);
  fade_hidden = CoopHidesFade(fade_counter, game_settings.last_one_standing, one_dies_while_another_plays);
}

void GLUpdate() {
  zone_header *header;
  rgb8 fill;
  int fh;
  int ticks_elapsed, elapsed_since, frame_ticks, drew;
  gl_input gl_input;

  if (callbacks.pre_update)
    (*callbacks.pre_update)();
  FirstPersonGameLookAround();
  ReplayUpdate(); /* record (or replay) the buttons, and the look, for the next frame */
  if (callbacks.input) {
    (*callbacks.input)(&gl_input);
  }
#ifdef CFLAGS_GUI
  ImGui_ImplOpenGL2_NewFrame();
#endif
  GLShowLevelWhileCoopPlayerDies();
  cur_display_flags = next_display_flags;  /* copy display/animate flags */
  if (cur_display_flags & CARD_DISPLAY_FLAG) {
    CardGameUpdate(); /* memory card i/o, as the ps1 game did it each frame a card screen was up */
    SavePointClearForCardScreen(); /* a bonus round's SAVE POINT text goes with the save screen up */
  }
  vram_fill_color = next_vram_fill_color;
  if (!paused && (cur_display_flags & 0x1000))
    draw_count++;
  AudioUpdate();
  ticks_elapsed = GetTicksElapsed();
  context.sync_stamp = ticks_elapsed;
  if (pbak_state == 0 && !TimeIsFixed())
    ticks_cur_frame = ticks_elapsed - context.draw_stamp; /* time elapsed between current sync and previous draw  */
  else
    ticks_cur_frame = 17; /* default to 17 */
  frame_ticks = GLThisFrameTicks();
  GLWaitForFrame(frame_ticks);
  if (pbak_state == PBAK_STATE_PLAYING)
    SetTicksElapsed(cur_pbak_frame->ticks_elapsed);
  ticks_elapsed = GetTicksElapsed();
  elapsed_since = ticks_elapsed - context.draw_stamp; /* time elapsed between draws */
  context.draw_stamp = ticks_elapsed;
  context.ticks_per_frame = GLRoundTicks(elapsed_since); /* record rounded tick count */
  GLStartTimingDraw();
  TexturesUpdate();
  if (tween_frames_drawn)
    GLClear(); /* the frames drawn between left their own picture */
  if (ns.draw_skip_counter > 0)
    ns.draw_skip_counter--;
  drew = ns.draw_skip_counter == 0;
  if (drew)
    GLDraw(context.ot);
  EnhancedTitleDraw(); /* over the title screen's objects, under the fade */
  GLResetPrims(&context);
  GLDrawFade();
  GLDrawBorders();
#ifdef CFLAGS_GUI
  GuiDraw();
  ImGui_ImplOpenGL2_RenderDrawData(igGetDrawData());
#endif
  if (callbacks.post_update)
    (*callbacks.post_update)();
  between_draw_ticks = TweenDrawTicksAfterGameFrame(between_draw_ticks, tween_frames_drawn, drew, GLTicksSinceDrawStart());
  TweenPacerNextGameFrame(&tween_pace, GLTicksSinceDrawStart()); /* its own frame was just shown */
}
