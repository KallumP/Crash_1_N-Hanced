/*
 * software gfx transformations
 */
#include "soft.h"
#include "pcgfx.h"
#include "tex.h"
#include "gldepth.h"
#include "pc/shadow_depth.h"
#include "math.h"
#include "gte.h"
#include "gpu.h"
#include "worldcull.h"
#include "nearclip.h"
#include "halo.h"
#include "everypoly.h"
#include "picturecull.h"
#include "ns.h"
#include "pc/reach.h"
#include "pc/dark_map_light.h"
#include "pc/outfit.h"
#include "pc/widescreen.h"
#include "pc/screen_fit.h"

extern ns_struct ns;

#define gte_divide(a,b) ((a)/(b))

sw_transform_struct params = { .picture_columns = PICTURE_COLUMNS };
int32_t terrain_reach = REACH_UNKNOWN;

extern entry *cur_zone;

static rgb Rgb8To32(rgb8 c) {
  rgb res;
  res.r = c.r*16843009;
  res.g = c.g*16843009;
  res.b = c.b*16843009;
  return res;
}

static rgba Rgb8ToA32(rgb8 c) {
  rgba res;
  res.r = c.r*16843009;
  res.g = c.g*16843009;
  res.b = c.b*16843009;
  res.a = ~0;
  return res;
}

int SwRot(vec *in, vec *out, mat16 *m_rot) {
  vec r_vert;
  int res;

#define v in
#define r m_rot->m
  r_vert.x=(int64_t)((int64_t)(r[0][0]*v->x)+(r[0][1]*v->y)+(r[0][2]*v->z))>>12;
  r_vert.y=(int64_t)((int64_t)(r[1][0]*v->x)+(r[1][1]*v->y)+(r[1][2]*v->z))>>12;
  r_vert.z=(int64_t)((int64_t)(r[2][0]*v->x)+(r[2][1]*v->y)+(r[2][2]*v->z))>>12;
#undef v
#undef r
  res = 1;
  if (r_vert.x > 0x7FFF || r_vert.x < -0x8000
   || r_vert.y > 0x7FFF || r_vert.y < -0x8000
   || r_vert.z > GTE_SZ_MAX || r_vert.z < 0)
    res = 0;
  *out=r_vert;
  return res;
}

int SwRotTrans(vec *in, vec *out, vec *trans, mat16 *m_rot) {
  vec r_vert;
  int res;

#define v in
#define t trans
#define r m_rot->m
  r_vert.x=(int64_t)((int64_t)(t->x<<12)+(r[0][0]*v->x)+(r[0][1]*v->y)+(r[0][2]*v->z))>>12;
  r_vert.y=(int64_t)((int64_t)(t->y<<12)+(r[1][0]*v->x)+(r[1][1]*v->y)+(r[1][2]*v->z))>>12;
  r_vert.z=(int64_t)((int64_t)(t->z<<12)+(r[2][0]*v->x)+(r[2][1]*v->y)+(r[2][2]*v->z))>>12;
#undef v
#undef t
#undef r
  res = 1;
  if (r_vert.x > 0x7FFF || r_vert.x < -0x8000
   || r_vert.y > 0x7FFF || r_vert.y < -0x8000
   || r_vert.z > GTE_SZ_MAX || r_vert.z < 0)
    res = 0;
  *out=r_vert;
  return res;
}

/* accuracy here depends on whether GTE division is emulated or normal division is used */
int SwRotTransPers(vec *in, vec *out, vec *trans, mat16 *m_rot, vec2 *offs, uint32_t proj) {
  vec r_vert;
  vec s_vert;
  int res;

  res = SwRotTrans(in, &r_vert, trans, m_rot);
  if (r_vert.z == 0) { r_vert.z = 1; }
  s_vert.x = ((int64_t)(offs->x<<16)+(((int64_t)r_vert.x*(proj<<16))/r_vert.z))>>16;
  s_vert.y = ((int64_t)(offs->y<<16)+(((int64_t)r_vert.y*(proj<<16))/r_vert.z))>>16;
  s_vert.z = r_vert.z;
  if (s_vert.x < -0x400 || s_vert.x > 0x3FF
   || s_vert.y < -0x400 || s_vert.y > 0x3FF)
    res = 0;
  *out=s_vert;
  return res;
}

#define SwZeroMat(m) \
m[0][0]=0;m[0][1]=0;m[0][2]=0; \
m[1][0]=0;m[1][1]=0;m[1][2]=0; \
m[2][0]=0;m[2][1]=0;m[2][2]=0;
#define SwDiagMat(m,v) \
m[0][0]=(v)->x;m[0][1]=     0;m[0][2]=     0; \
m[1][0]=     0;m[1][1]=(v)->y;m[1][2]=     0; \
m[2][0]=     0;m[2][1]=     0;m[2][2]=(v)->z;
#define SwCopyMat(d,s) \
d[0][0]=s[0][0];d[0][1]=s[0][1];d[0][2]=s[0][2]; \
d[1][0]=s[1][0];d[1][1]=s[1][1];d[1][2]=s[1][2]; \
d[2][0]=s[2][0];d[2][1]=s[2][1];d[2][2]=s[2][2];
#define SwZeroMatrix(d)   SwZeroMat((d)->m)
#define SwDiagMatrix(d,v) SwDiagMat((d)->m,v)
#define SwCopyMatrix(d,s) SwCopyMat((d)->m,(s)->m)

void SwTransposeMatrix(mat16 *m) {
  mat16_t t;
  SwCopyMat(t, m->m);
  m->m[0][1]=t[1][0];
  m->m[0][2]=t[2][0];
  m->m[1][0]=t[0][1];
  m->m[1][2]=t[2][1];
  m->m[2][0]=t[0][2];
  m->m[2][1]=t[1][2];
}

void SwMulMatrix(mat16 *m_l, mat16 *m_r) {
  mat16_t a,b,t;

  SwCopyMat(a, m_l->m);
  SwCopyMat(b, m_r->m);
  t[0][0]=(a[0][0]*b[0][0]+a[0][1]*b[1][0]+a[0][2]*b[2][0])>>12;
  t[0][1]=(a[0][0]*b[0][1]+a[0][1]*b[1][1]+a[0][2]*b[2][1])>>12;
  t[0][2]=(a[0][0]*b[0][2]+a[0][1]*b[1][2]+a[0][2]*b[2][2])>>12;
  t[1][0]=(a[1][0]*b[0][0]+a[1][1]*b[1][0]+a[1][2]*b[2][0])>>12;
  t[1][1]=(a[1][0]*b[0][1]+a[1][1]*b[1][1]+a[1][2]*b[2][1])>>12;
  t[1][2]=(a[1][0]*b[0][2]+a[1][1]*b[1][2]+a[1][2]*b[2][2])>>12;
  t[2][0]=(a[2][0]*b[0][0]+a[2][1]*b[1][0]+a[2][2]*b[2][0])>>12;
  t[2][1]=(a[2][0]*b[0][1]+a[2][1]*b[1][1]+a[2][2]*b[2][1])>>12;
  t[2][2]=(a[2][0]*b[0][2]+a[2][1]*b[1][2]+a[2][2]*b[2][2])>>12;
  SwCopyMat(m_l->m, t);
}

void SwRotMatrixYXY(mat16 *m_rot, ang *rot) {
  int16_t sx, sy, sz, cx, cy, cz;
  int16_t sxsy, sxsz, sysz, cxsy, cxsz, sxcy, sxcz, sycz, cxcz, cycz;
  int16_t sxcysz, cxcysz, sxcycz, cxcycz;

  sx=sin(rot->x);sy=sin(rot->y);sz=sin(rot->z);
  cx=cos(rot->x);cy=cos(rot->y);cz=cos(rot->z);
  sxsy=(sx*sy)>>12;
  sxsz=(sx*sz)>>12;
  sysz=(sy*sz)>>12;
  cxsy=(cx*sy)>>12;
  cxsz=(cx*sz)>>12;
  sxcy=(sx*cy)>>12;
  sxcz=(sx*cz)>>12;
  sycz=(sy*cz)>>12;
  cxcz=(cx*cz)>>12;
  cycz=(cy*cz)>>12;
  sxcysz=(sxcy*sz)>>12;
  sxcycz=(sxcy*cz)>>12;
  cxcysz=(cxsz*cy)>>12;
  cxcycz=(cxcz*cy)>>12;
  m_rot->m[0][0]=cxcz-sxcysz;
  m_rot->m[0][1]=sysz;
  m_rot->m[0][2]=sxcz+cxcysz;
  m_rot->m[1][0]=sxsy;
  m_rot->m[1][1]=cy;
  m_rot->m[1][2]=-cxsy;
  m_rot->m[2][0]=-cxsz-sxcycz;
  m_rot->m[2][1]=sycz;
  m_rot->m[2][2]=-sxsz+cxcycz;
}

void SwRotMatrixZXY(mat16 *m_rot, ang *rot) {
  int16_t sx, sy, sz, cx, cy, cz;
  int16_t sxsy, sxsz, cxsz, cysz, sxcy, sxcz, cxcy, cxcz, cycz;
  int16_t sxsysz, cxsysz, sxsycz, cxsycz;

  sx=sin(rot->x);sy=sin(rot->y);sz=sin(rot->z);
  cx=cos(rot->x);cy=cos(rot->y);cz=cos(rot->z);
  sxsy=(sx*sy)>>12;
  sxsz=(sx*sz)>>12;
  cxsz=(cx*sz)>>12;
  cysz=(cy*sz)>>12;
  sxcy=(sx*cy)>>12;
  sxcz=(sx*cz)>>12;
  cxcy=(cx*cy)>>12;
  cxcz=(cx*cz)>>12;
  cycz=(cy*cz)>>12;
  sxsysz=(sxsy*sz)>>12;
  cxsysz=(cxsz*sy)>>12;
  sxsycz=(sxsy*cz)>>12;
  cxsycz=(cxcz*sy)>>12;
  m_rot->m[0][0]=cxcz-sxsysz;
  m_rot->m[0][1]=-cysz;
  m_rot->m[0][2]=sxcz+cxsysz;
  m_rot->m[1][0]=cxsz+sxsycz;
  m_rot->m[1][1]=cycz;
  m_rot->m[1][2]=sxsz-cxsycz;
  m_rot->m[2][0]=-sxcy;
  m_rot->m[2][1]=sy;
  m_rot->m[2][2]=cxcy;
}

void SwScaleMatrix(mat16 *m_scale, vec *v) {
  SwDiagMatrix(m_scale, v);
}

void SwCalcObjectMatrices(
  mat16 *m_rot,
  tgeo_header *header,
  gool_vectors *vectors,
  gool_colors *colors,
  sw_transform_struct *params) {
  mat16 m_lrot, m_light, m_color;
  ang lrot;

  SwCalcObjectRotMatrix(m_rot, header, vectors, params);
  if (vectors->scale.x >= 0)
    lrot.x = vectors->rot.x - vectors->rot.z;
  else
    lrot.x = -vectors->rot.x - vectors->rot.z;
  lrot.y = vectors->rot.y;
  lrot.z = vectors->rot.z;
  lrot.x = angle12(-lrot.x);
  lrot.y = angle12(-lrot.y);
  lrot.z = angle12(-lrot.z);
  SwRotMatrixYXY(&m_lrot, &lrot);
  SwCopyMatrix(&m_light, &colors->light_mat);
  if (vectors->scale.x < 0) {
    m_light.m[0][0] = -m_light.m[0][0];
    m_light.m[1][0] = -m_light.m[1][0];
    m_light.m[2][0] = -m_light.m[2][0];
  }
  SwTransposeMatrix(&m_lrot);
  SwMulMatrix(&m_light, &m_lrot);
  SwCopyMatrix(&params->m_light, &m_light);
  SwCopyMatrix(&m_color, &colors->color_mat);
  SwTransposeMatrix(&m_color);
  SwCopyMatrix(&params->m_color, &m_color);
  params->back_color.r = (colors->color.r*colors->intensity.r)>>8;
  params->back_color.g = (colors->color.g*colors->intensity.g)>>8;
  params->back_color.b = (colors->color.b*colors->intensity.b)>>8;
}

void SwCalcObjectRotMatrix(
  mat16 *m_rot,
  tgeo_header *header,
  gool_vectors *vectors,
  sw_transform_struct *params) {
  mat16 m_rot2, m_scale;
  ang rot;
  vec scale;

  rot.x = angle12(vectors->rot.x - vectors->rot.z);
  rot.y = angle12(vectors->rot.y);
  rot.z = angle12(vectors->rot.z);
  scale.x = (int16_t)((vectors->scale.x*header->scale_x)>>12);
  scale.y = (int16_t)((vectors->scale.y*header->scale_y)>>12);
  scale.z = (int16_t)((vectors->scale.z*header->scale_z)>>12);
  SwCopyMatrix(&m_rot2, m_rot);
  SwRotMatrixYXY(&params->m_rot, &rot);
  SwMulMatrix(&m_rot2, &params->m_rot);
  SwCopyMatrix(&params->m_rot, &m_rot2);
  SwDiagMatrix(&m_scale, &scale);
  SwMulMatrix(&params->m_rot, &m_scale);
  params->m_rot.m[1][0] /= 8; params->m_rot.m[1][0] *= -5;
  params->m_rot.m[1][1] /= 8; params->m_rot.m[1][1] *= -5;
  params->m_rot.m[1][2] /= 8; params->m_rot.m[1][2] *= -5;
  params->m_rot.m[2][0] = -params->m_rot.m[2][0];
  params->m_rot.m[2][1] = -params->m_rot.m[2][1];
  params->m_rot.m[2][2] = -params->m_rot.m[2][2];
}

int SwCalcSpriteRotMatrix(
  gool_vectors *obj_vectors,
  gool_vectors *cam_vectors,
  int flag,
  int shrink,
  mat16 *m_rot,
  int32_t depth,
  int32_t max_depth,
  sw_transform_struct *params) {
  mat16 m_rot2, m_scale;
  vec trans, scale;
  ang rot;

  if (flag==0) {
    trans.x = (obj_vectors->trans.x - cam_vectors->trans.x) >> 8;
    trans.y = (obj_vectors->trans.y - cam_vectors->trans.y) >> 8;
    trans.z = (obj_vectors->trans.z - cam_vectors->trans.z) >> 8;
    SwRot(&trans, &params->trans, m_rot);
    //if (trans.z <= depth
    // || min(12000,max_depth?max_depth:12000) < trans.z)
    //  return 0;
    rot.y = ((int32_t)(cam_vectors->rot.y << 21)) >> 21;
    rot.x = ((int32_t)(cam_vectors->rot.x << 21)) >> 21;
    rot.z = ((int32_t)(cam_vectors->rot.z << 20)) >> 20;
    rot.x = obj_vectors->rot.x - limit(rot.x,-170,170);
    rot.y = obj_vectors->rot.y - limit(rot.y,-170,170);
    rot.z = obj_vectors->rot.z - rot.z;
  }
  else {
    trans.x = obj_vectors->trans.x >> 8;
    trans.y = -obj_vectors->trans.y >> 8;
    trans.z = depth;
    params->trans = trans;
    rot = obj_vectors->rot;
  }
  scale.x = obj_vectors->scale.x >> shrink;
  scale.y = obj_vectors->scale.y >> shrink;
  scale.z = obj_vectors->scale.z >> shrink;
  SwRotMatrixZXY(&params->m_rot, &rot);
  SwDiagMatrix(&m_scale, &scale);
  SwMulMatrix(&params->m_rot, &m_scale);
  params->m_rot.m[1][0] /= 8; params->m_rot.m[1][0] *= -5;
  params->m_rot.m[1][1] /= 8; params->m_rot.m[1][1] *= -5;
  params->m_rot.m[1][2] /= 8; params->m_rot.m[1][2] *= -5;
  params->m_rot.m[2][0] = 0; /* limit rotation to xy plane */
  params->m_rot.m[2][1] = 0;
  params->m_rot.m[2][2] = 0;
  return 1;
}

static void SwOutfitColor(tgeo_texinfo *info, const crash_outfit *outfit) {
  if (!outfit || info->type == 1) { return; }
  info->rgb = OutfitRecolor(info->rgb, outfit);
}

static int SwTexture(tgeo_texinfo *info, fvec (*uvs)[4], const crash_outfit *outfit) {
  if (info->type != 1) { return -1; } /* not a textured poly? */
  if (outfit) { return TextureLoadForOutfit(info, uvs, outfit); }
  return TextureLoad(info, uvs);
}

/* the prim is the one at the tail */
static void SwAddModelPrim(poly3i *prim, void *ot, uint32_t far, void **prims_tail, int flag) {
  const vec *verts = prim->verts;
  int32_t z_min, z_max, z_sum;
  int z_idx;

  if (flag) {
    z_min=min(min(verts[0].z,verts[1].z),verts[2].z);
    z_max=max(max(verts[0].z,verts[1].z),verts[2].z);
    z_sum=(3*(z_min+z_max))/2;
  }
  else
    z_sum = verts[0].z+verts[1].z+verts[2].z;
  z_idx = far - (z_sum/32);
  z_idx = limit(z_idx, 0, 0x7FF);
  prim->next = static_cast<poly3i**>(ot)[z_idx];
  prim->type = 1;
  static_cast<poly3i**>(ot)[z_idx] = prim;
  *prims_tail+=sizeof(poly3i);
}

/* draw a sunk shadow's triangle in its two parts (glprim.h) */
static void SwAddSunkShadowPrim(
  poly3i *prim, void *ot, uint32_t far, void **prims_tail, int flag, int32_t camera_height) {
  poly3i *on_floor;
  int i;

  on_floor = prim + 1;
  *on_floor = *prim;
  on_floor->flags |= GL_PRIM_SHADOW_ON_FLOOR;
  for (i=0;i<3;i++)
    on_floor->verts[i].z = ShadowDepth(prim->verts[i].z, camera_height);
  prim->flags |= GL_PRIM_SHADOW_ON_MODELS;
  SwAddModelPrim(prim, ot, far, prims_tail, flag);
  SwAddModelPrim(on_floor, ot, far, prims_tail, flag);
}

void SwTransformSvtx(
  svtx_frame *frame,
  void *ot,
  tgeo_polygon *polys,
  tgeo_header *header,
  int32_t cull_face,
  uint32_t far,
  void **prims_tail,
  const rect28 *regions,
  int flag,
  sw_transform_struct *params) {
  svtx_vertex *verts, *vert, *poly_verts[3];
  tgeo_polygon *poly;
  tgeo_texinfo *texinfos, info;
  vec u_vert, r_verts[3], n, ldir;
  fvec uvs[4]; /* only first 3 are used */
  mat16_t lm, cm;
  rgb8 color, bc;
  srgb color16;
  poly3i *prim;
  int32_t ndot;
  int i,ii,texid,res;

  SwCopyMat(lm, params->m_light.m);
  SwCopyMat(cm, params->m_color.m);
  bc=params->back_color;
  verts = frame->vertices;
  texinfos = header->texinfos;
  for (i=0;i<header->poly_count;i++) {
    poly=&polys[i];
    if (params->draws_polygon && !params->draws_polygon(frame, poly)) { continue; }
    info=*reinterpret_cast<tgeo_texinfo*>(&reinterpret_cast<uint32_t*>(texinfos)[poly->texinfo_idx]);
    SwOutfitColor(&info, params->outfit);
    poly_verts[0]=reinterpret_cast<svtx_vertex*>(reinterpret_cast<uint8_t*>(verts)+poly->a_idx);
    poly_verts[1]=reinterpret_cast<svtx_vertex*>(reinterpret_cast<uint8_t*>(verts)+poly->b_idx);
    poly_verts[2]=reinterpret_cast<svtx_vertex*>(reinterpret_cast<uint8_t*>(verts)+poly->c_idx);
    for (ii=0;ii<3;ii++) {
      vert=poly_verts[ii];
      u_vert.x=((frame->x-128)+vert->x)*4;
      u_vert.y=((frame->y-128)+vert->y)*4;
      u_vert.z=((frame->z-128)+vert->z)*4;
#ifdef CFLAGS_GFX_SW_PERSP
      res = SwRotTransPers(&u_vert, &r_verts[ii], &params->trans, &params->m_rot,
        &params->screen, params->screen_proj);
#else
      res = SwRotTrans(&u_vert, &r_verts[ii], &params->trans, &params->m_rot);
#endif
      if (!res) { break; }
    }
    if (!res) { continue; }
    if (!info.no_cull) {
      ndot = (r_verts[0].x*r_verts[1].y) + (r_verts[1].x*r_verts[2].y)
           + (r_verts[2].x*r_verts[0].y) - (r_verts[0].x*r_verts[2].y)
           - (r_verts[1].x*r_verts[0].y) - (r_verts[2].x*r_verts[1].y);
      if (ndot == 0 || (ndot ^ cull_face) < 0) { continue; }
    }
    prim=static_cast<poly3i*>(*prims_tail);
    if (poly->is_flat_shaded) {
      color.r=info.r;
      color.g=info.g;
      color.b=info.b;
      prim->colors[0]=Rgb8ToA32(color);
      prim->colors[1]=Rgb8ToA32(color);
      prim->colors[2]=Rgb8ToA32(color);
    }
    else {
      for (ii=0;ii<3;ii++) {
        vert=poly_verts[ii];
        n.x=(int32_t)vert->normal_x*256;
        n.y=(int32_t)vert->normal_y*256;
        n.z=(int32_t)vert->normal_z*256;
        ldir.x=(((int64_t)lm[0][0]*n.x)+((int64_t)lm[0][1]*n.y)+((int64_t)lm[0][2]*n.z))>>12;
        ldir.y=(((int64_t)lm[1][0]*n.x)+((int64_t)lm[1][1]*n.y)+((int64_t)lm[1][2]*n.z))>>12;
        ldir.z=(((int64_t)lm[2][0]*n.x)+((int64_t)lm[2][1]*n.y)+((int64_t)lm[2][2]*n.z))>>12;
        ldir.x=limit(ldir.x,0,0x7FFF);
        ldir.y=limit(ldir.y,0,0x7FFF);
        ldir.z=limit(ldir.z,0,0x7FFF);
        color16.r=((int64_t)((int64_t)(bc.r<<12))
               +(cm[0][0]*ldir.x)+(cm[0][1]*ldir.y)+(cm[0][2]*ldir.z))>>12;
        color16.g=((int64_t)((int64_t)(bc.g<<12))
               +(cm[1][0]*ldir.x)+(cm[1][1]*ldir.y)+(cm[1][2]*ldir.z))>>12;
        color16.b=((int64_t)((int64_t)(bc.b<<12))
               +(cm[2][0]*ldir.x)+(cm[2][1]*ldir.y)+(cm[2][2]*ldir.z))>>12;
        color16.r=limit(color16.r,-0x8000,0x7FFF);
        color16.g=limit(color16.g,-0x8000,0x7FFF);
        color16.b=limit(color16.b,-0x8000,0x7FFF);
        color16.r=((int16_t)(info.r<<4)*color16.r)>>12;
        color16.g=((int16_t)(info.g<<4)*color16.g)>>12;
        color16.b=((int16_t)(info.b<<4)*color16.b)>>12;
        color16.r=limit(color16.r,-0x8000,0x7FFF);
        color16.g=limit(color16.g,-0x8000,0x7FFF);
        color16.b=limit(color16.b,-0x8000,0x7FFF);
        color.r=limit(color16.r>>4,0,0xFF);
        color.g=limit(color16.g>>4,0,0xFF);
        color.b=limit(color16.b>>4,0,0xFF);
        prim->colors[ii]=Rgb8ToA32(color);
      }
    }
    texid = SwTexture(&info, &uvs, params->outfit);
    for (ii=0;ii<3;ii++) {
      prim->verts[ii]=r_verts[ii];
      prim->uvs[ii]=uvs[ii];
    }
    prim->texid = texid;
    prim->flags = GLModelPrimFlags(info.semi_trans, 0, 0);
    if (params->is_sunk_shadow)
      SwAddSunkShadowPrim(prim, ot, far, prims_tail, flag, params->camera_height);
    else
      SwAddModelPrim(prim, ot, far, prims_tail, flag);
  }
}

static rgb8 SwCvtxColor(const cvtx_vertex *vert, const crash_outfit *outfit) {
  rgb8 color = { vert->r, vert->g, vert->b };

  if (!outfit) { return color; }
  return OutfitRecolorCrash2(color, outfit);
}

void SwTransformCvtx(
  cvtx_frame *frame,
  void *ot,
  tgeo_polygon *polys,
  tgeo_header *header,
  int32_t cull_face,
  uint32_t far,
  void **prims_tail,
  const rect28 *regions,
  int shamt,
  sw_transform_struct *params) {
  cvtx_vertex *verts, *vert, *poly_verts[3];
  tgeo_polygon *poly;
  tgeo_texinfo *texinfos, info;
  vec u_vert, r_verts[3], n, ldir;
  fvec uvs[4]; /* only first 3 are used */
  mat16_t lm, cm;
  rgb8 color, bc, own;
  rgb16 color16;
  poly3i *prim, *next;
  int32_t ndot;
  int32_t z_min, z_max, z_sum;
  int32_t t1, t2, t3;
  int i, ii, texid, z_idx, res;
  int idx_adj;

  SwCopyMat(lm, params->m_light.m);
  SwCopyMat(cm, params->m_color.m);
  bc=params->back_color;
  verts = frame->vertices;
  texinfos = header->texinfos;
  for (i=0;i<header->poly_count;i++) {
    poly=&polys[i];
    info=*reinterpret_cast<tgeo_texinfo*>(&reinterpret_cast<uint32_t*>(texinfos)[poly->texinfo_idx]);
    poly_verts[0]=reinterpret_cast<cvtx_vertex*>(reinterpret_cast<uint8_t*>(verts)+poly->a_idx);
    poly_verts[1]=reinterpret_cast<cvtx_vertex*>(reinterpret_cast<uint8_t*>(verts)+poly->b_idx);
    poly_verts[2]=reinterpret_cast<cvtx_vertex*>(reinterpret_cast<uint8_t*>(verts)+poly->c_idx);
    for (ii=0;ii<3;ii++) {
      vert=poly_verts[ii];
      u_vert.x=((frame->x-128)+vert->x)*4;
      u_vert.y=((frame->y-128)+vert->y)*4;
      u_vert.z=((frame->z-128)+vert->z)*4;
#ifdef CFLAGS_GFX_SW_PERSP
      res = SwRotTransPers(&u_vert, &r_verts[ii], &params->trans, &params->m_rot,
        &params->screen, params->screen_proj);
#else
      res = SwRotTrans(&u_vert, &r_verts[ii], &params->trans, &params->m_rot);
#endif
      if (!res) { break; }
    }
    if (!res) { continue; }
    idx_adj = 0;
    ndot = (r_verts[0].x*r_verts[1].y) + (r_verts[1].x*r_verts[2].y)
         + (r_verts[2].x*r_verts[0].y) - (r_verts[0].x*r_verts[2].y)
         - (r_verts[1].x*r_verts[0].y) - (r_verts[2].x*r_verts[1].y);
    if (ndot == 0 || (ndot ^ cull_face) < 0) {
      if (!info.no_cull) { continue; }
      idx_adj = 12;
    }
    prim=static_cast<poly3i*>(*prims_tail);
    t1=info.t1;t2=info.t2;t3=info.t3;
    for (ii=0;ii<3;ii++) {
      own=SwCvtxColor(poly_verts[ii], params->outfit);
      color.r = ((t1>=0 ?
          (127-abs(t1))*0   +     (abs(t1)*(int32_t)own.r)
        : (128-abs(t1))*255 + ((abs(t1)-1)*(int32_t)own.r))*32)>>(shamt+12);
      color.g = ((t2>=0 ?
          (127-abs(t2))*0   +     (abs(t2)*(int32_t)own.g)
        : (128-abs(t2))*255 + ((abs(t2)-1)*(int32_t)own.g))*32)>>(shamt+12);
      color.b = ((t3>=0 ?
          (127-abs(t3))*0   +     (abs(t3)*(int32_t)own.b)
        : (128-abs(t3))*255 + ((abs(t3)-1)*(int32_t)own.b))*32)>>(shamt+12);
      prim->colors[ii]=Rgb8ToA32(color);
    }
    texid = SwTexture(&info, &uvs, params->outfit);
    for (ii=0;ii<3;ii++) {
      prim->verts[ii]=r_verts[ii];
      prim->uvs[ii]=uvs[ii];
    }
    prim->texid = texid;
    prim->flags = GLModelPrimFlags(info.semi_trans, params->cvtx_is_gem, MistExists(&params->zone_mist));
    z_sum = r_verts[0].z+r_verts[1].z+r_verts[2].z;
    z_idx = far - ((z_sum/32)+idx_adj);
    z_idx = limit(z_idx, 0, 0x7FF);
    next = static_cast<poly3i**>(ot)[z_idx];
    prim->next = next;
    prim->type = 1;
    static_cast<poly3i**>(ot)[z_idx] = prim;
    *prims_tail+=sizeof(poly3i);
  }
}

/* 0 if it's off the screen */
static int SwSpritePoint(vec *point, vec *r_point, sw_transform_struct *params) {
#ifdef CFLAGS_GFX_SW_PERSP
  return SwRotTransPers(point, r_point, &params->trans, &params->m_rot,
    &params->screen, params->screen_proj);
#else
  return SwRotTrans(point, r_point, &params->trans, &params->m_rot);
#endif
}

void SwTransformSprite(
  void *ot,
  texinfo2 *info2,
  eid_t tpag,
  int size,
  uint32_t far,
  void **prims_tail,
  const rect28 *regions,
  sw_transform_struct *params) {
  poly4i *prim, *next;
  texinfo info;
  vec verts[4], r_verts[4]; /* corners */
  fvec uvs[4];
  int32_t z_sum;
  int i, texid, z_idx, res;

  verts[0].x=-size;verts[0].y= size;verts[0].z=0;
  verts[1].x= size;verts[1].y= size;verts[1].z=0;
  verts[2].x=-size;verts[2].y=-size;verts[2].z=0;
  verts[3].x= size;verts[3].y=-size;verts[3].z=0;
  for (i=0;i<4;i++)
    res = SwSpritePoint(&verts[i], &r_verts[i], params);
  if (!res) { return; } /* return on fail */
  prim=static_cast<poly4i*>(*prims_tail);
  TexinfoSetColinfo(&info, info2);
  TexinfoSetRgninfo(&info, &info2->rgninfos[0]);
  info.tpage = tpag;
  texid=TextureLoad(&info, &uvs);
  for (i=0;i<4;i++) {
    prim->verts[i]=r_verts[i];
    prim->colors[i]=Rgb8ToA32(info.rgb);
    prim->uvs[i]=uvs[i];
  }
  prim->texid=texid;
  prim->flags=info.semi_trans;
  z_sum=prim->verts[0].z+prim->verts[1].z+prim->verts[2].z;
  z_idx=far-(z_sum/32);
  z_idx=limit(z_idx, 0, 0x7FF);
  next=static_cast<poly4i**>(ot)[z_idx];
  prim->next=next;
  prim->type=2;
  static_cast<poly4i**>(ot)[z_idx] = prim;
  *prims_tail+=sizeof(poly4i);
}

static void SwAddTriPrim(
  void *ot,
  void **prims_tail,
  int z_idx,
  vec *verts,
  rgb8 *colors,
  fvec *uvs,
  int texid,
  int flags) {
  poly3i *prim;
  int i;

  prim = static_cast<poly3i*>(*prims_tail);
  for (i=0;i<3;i++) {
    prim->verts[i] = verts[i];
    prim->colors[i] = Rgb8ToA32(colors[i]);
    prim->uvs[i] = uvs[i];
  }
  prim->texid = texid;
  prim->flags = flags;
  prim->next = static_cast<poly3i**>(ot)[z_idx];
  prim->type = 1; /* kept in next's low bits, so set after it */
  static_cast<poly3i**>(ot)[z_idx] = prim;
  *prims_tail += sizeof(poly3i);
}

#define SW_HALO_BLEND 1 /* added over what's behind it */
#define SW_UNTEXTURED -1

static void SwAddHaloPrim(
  void *ot,
  int z_idx,
  halo_triangle *triangle,
  void **prims_tail) {
  fvec no_uvs[3] = { 0 };

  SwAddTriPrim(ot, prims_tail, z_idx, triangle->verts, triangle->colors, no_uvs,
    SW_UNTEXTURED, SW_HALO_BLEND);
}

/*
 * a halo (halo.h) about a sprite's middle, reaching size to each side of it
 * as a sprite's corners do, at the sprite's own place in the ot
 */
void SwTransformHalo(
  void *ot,
  int size,
  rgb8 color,
  uint32_t far,
  void **prims_tail,
  sw_transform_struct *params) {
  vec middle = { 0 }, side = { 0 };
  vec r_middle, r_side;
  halo_triangle triangles[HALO_TRIANGLES];
  int32_t radius;
  int i, z_idx;

  side.x = size;
  if (!SwSpritePoint(&middle, &r_middle, params)) { return; }
  SwSpritePoint(&side, &r_side, params); /* its rim may run off screen while its middle is on it */
  radius = abs(r_side.x - r_middle.x) + abs(r_side.y - r_middle.y);
  HaloTriangles(&r_middle, radius, color, triangles);
  z_idx = limit(far - ((r_middle.z*3)/32), 0, 0x7FF);
  for (i=0;i<HALO_TRIANGLES;i++)
    SwAddHaloPrim(ot, z_idx, &triangles[i], prims_tail);
}

extern mat16 ms_rot;
void SwProjectBound(bound *lbound, vec *col, vec *trans, vec *_cam_trans, bound2 *extents) {
  vec vert;
  vec2 *screen;
  vec s_vert;
  mat16 *m_rot;
  bound bound;
  int i, j, k;
  extents->p1.x = 0x7FFFFFFF; /* INT_MAX */
  extents->p1.y = 0x7FFFFFFF; /* INT_MAX */
  extents->p2.x = -0x80000000; /* INT_MIN */
  extents->p2.y = -0x80000000; /* INT_MIN */
  bound.p1.x=lbound->p1.x+trans->x+(col->x-_cam_trans->x)>>8;
  bound.p1.y=lbound->p1.y+trans->y+(col->y-_cam_trans->y)>>8;
  bound.p1.z=lbound->p1.z+trans->z+(col->z-_cam_trans->z)>>8;
  bound.p2.x=lbound->p2.x+trans->x+(col->x-_cam_trans->x)>>8;
  bound.p2.y=lbound->p2.y+trans->y+(col->y-_cam_trans->y)>>8;
  bound.p2.z=lbound->p2.z+trans->z+(col->z-_cam_trans->z)>>8;
  trans=&params.trans;
  //m_rot=&params.m_rot;
  screen=&params.screen;
  for (i=0;i<2;i++) {
    for (j=0;j<2;j++) {
      for (k=0;k<2;k++) {
        vert.x=i?bound.p1.x:bound.p2.x;
        vert.y=j?bound.p1.y:bound.p2.y;
        vert.z=k?bound.p1.z:bound.p2.z;
        SwRotTransPers(&vert, &s_vert, trans, &ms_rot, screen, params.screen_proj);
        extents->p1.x=min(extents->p1.x, s_vert.x);
        extents->p1.y=min(extents->p1.y, s_vert.y);
        extents->p2.x=max(extents->p2.x, s_vert.x);
        extents->p2.y=max(extents->p2.y, s_vert.y);
      }
    }
  }
}

/* shaders use this to identify the input vertex */
typedef struct {
  uint32_t vert_idx:2;
  uint32_t poly_idx:12;
  uint32_t world_idx:3;
  uint32_t flag:1;
} vert_id;

typedef void (*sw_shader_t)(vert_id, vec*, rgb8*, sw_transform_struct*);

static inline wgeo_vertex *SwWorldVertex(vert_id vert_id) {
  zone_header *header;
  zone_world *world;
  wgeo_polygon *poly;
  wgeo_vertex *vert;
  int world_idx, poly_idx, vert_idx;

  world_idx=vert_id.world_idx;
  poly_idx=vert_id.poly_idx;
  vert_idx=vert_id.vert_idx;
  header=reinterpret_cast<zone_header*>(cur_zone->items[0]);
  world=&header->worlds[world_idx];
  poly=&world->polygons[poly_idx];
  switch (vert_idx) {
  case 0: vert_idx=poly->a_idx; break;
  case 1: vert_idx=poly->b_idx; break;
  case 2: vert_idx=poly->c_idx; break;
  }
  vert=&world->vertices[vert_idx];
  return vert;
}

/*
 * a world polygon's corner (vert) on screen and its colour, through the
 * shaders, and in camera space (v_vert), before it's projected
 */
static void SwTransformWorldCorner(
  vert_id vert_id,
  wgeo_vertex *vert,
  zone_world *world,
  sw_transform_struct *params,
  sw_shader_t pre_shader,
  sw_shader_t post_shader,
  vec *r_vert,
  vec *v_vert,
  rgb8 *color) {
  vec u_vert;

  u_vert = WorldVertexPosition(vert);
  color->r = vert->r;
  color->g = vert->g;
  color->b = vert->b;
  if (pre_shader) { pre_shader(vert_id, &u_vert, color, params); }
  SwRotTrans(&u_vert, r_vert, &world->trans, &params->m_rot);
  if (world->header->is_backdrop)
    r_vert->x = WidescreenStretchX(r_vert->x, params->picture_columns);
  *v_vert = *r_vert;
#ifdef CFLAGS_GFX_SW_PERSP
  if (SwDrawsEveryPolygon(params)) {
    /* only the fog reads this, for its depth: it's projected after it's cut off (nearclip.h) */
    r_vert->z = GteLimit(r_vert->z, 0, GTE_SZ_MAX);
  }
  else {
    /* as the gte, so a corner beside or behind the camera goes to the
       edge of its range instead of being mirrored across the screen */
    GtePerspectiveAt(r_vert->x, r_vert->y, r_vert->z,
      params->screen_proj, params->screen.x, params->screen.y,
      &r_vert->x, &r_vert->y, &r_vert->z);
  }
#endif
  if (post_shader) { post_shader(vert_id, r_vert, color, params); }
}

/* a world polygon's 3 corners' colours, and where they are in camera space (v_verts) and on screen (r_verts, which
   with every polygon drawn have only their depths: SwTransformWorldCorner) */
static void SwTransformWorldPolygon(
  poly_id poly_id,
  zone_world *world,
  sw_transform_struct *params,
  sw_shader_t pre_shader,
  sw_shader_t post_shader,
  vec *r_verts,
  vec *v_verts,
  rgb8 *colors) {
  wgeo_polygon *poly;
  wgeo_vertex *verts[3];
  vert_id vert_id;
  int i;

  poly = &world->polygons[poly_id.poly_idx];
  verts[0] = &world->vertices[poly->a_idx];
  verts[1] = &world->vertices[poly->b_idx];
  verts[2] = &world->vertices[poly->c_idx];
  vert_id.world_idx = poly_id.world_idx;
  vert_id.poly_idx = poly_id.poly_idx;
  for (i=0;i<3;i++) {
    vert_id.vert_idx = i;
    SwTransformWorldCorner(vert_id, verts[i], world, params,
      pre_shader, post_shader, &r_verts[i], &v_verts[i], &colors[i]);
  }
}

/*
 * the texture a world polygon is drawn with at anim_counter (-1 if it has
 * none), with its uvs, and its texinfo as a generic one
 */
static int SwWorldPolygonTexture(
  zone_world *world,
  wgeo_polygon *poly,
  int anim_counter,
  texinfo *info,
  fvec (*uvs)[4]) {
  wgeo_texinfo *wgeo_info;
  int frame;

  wgeo_info = reinterpret_cast<wgeo_texinfo*>(&reinterpret_cast<uint32_t*>(world->texinfos)[poly->tinf_idx]);
  TexinfoSetColinfo(info, wgeo_info);
  if (info->type != 1) { return -1; }
  if (poly->anim_mask) {
    frame = anim_counter >> poly->anim_period;
    frame = (poly->anim_phase+frame) & ((poly->anim_mask<<1)|1);
    TexinfoSetRgninfo(info, &wgeo_info->rgninfos[frame]);
  }
  else { TexinfoSetRgninfo(info, &wgeo_info->rgninfos[0]); }
  info->tpage = world->header->tpags[poly->tpag_idx];
  return TextureLoad(info, uvs);
}

/* where the worlds' triangles go as they're transformed */
typedef struct {
  void *ot;
  void **prims_tail;
  int32_t far;
  int min_z_idx;    /* the ot index of the last one added */
  int custom_level;
} sw_world_prims;

static int SwWorldOtIndex(sw_world_prims *prims, vec *verts) {
  return OtIndexAtDepth(prims->far, verts[0].z+verts[1].z+verts[2].z, OT_BACK);
}

/* no nearer the ot's front than the triangle before: the sort list's order holds */
static int SwWorldOtIndexInListOrder(sw_world_prims *prims, vec *verts) {
  prims->min_z_idx = min(prims->min_z_idx, SwWorldOtIndex(prims, verts));
  return prims->min_z_idx;
}

static int SwWhollyNearer(vec *verts, int32_t near) {
  return verts[0].z < near && verts[1].z < near && verts[2].z < near;
}

/* the triangle of a fan's first corner and its ones at i and after */
static void SwAddWorldFanPrim(
  sw_world_prims *prims,
  near_clip_vertex *fan,
  vec *seen,
  int i,
  int texid,
  int flags,
  int z_idx) {
  const int corners[3] = { 0, i, i+1 };
  vec verts[3];
  rgb8 colors[3];
  fvec uvs[3];
  int ii;

  for (ii=0;ii<3;ii++) {
    verts[ii] = seen[corners[ii]];
    colors[ii] = fan[corners[ii]].color;
    uvs[ii] = fan[corners[ii]].uv;
  }
  SwAddTriPrim(prims->ot, prims->prims_tail, z_idx, verts, colors, uvs, texid, flags);
}

/*
 * the part of a world polygon past the near plane (nearclip.h): its corners
 * as they're kept, and where each is seen on screen; returns how many
 */
static int SwClipWorldPolygon(
  vec *v_verts,
  rgb8 *colors,
  fvec *uvs,
  sw_transform_struct *params,
  near_clip_vertex *kept,
  vec *seen) {
  near_clip_vertex corners[3];
  int i, count;

  for (i=0;i<3;i++) {
    corners[i].pos = v_verts[i];
    corners[i].color = colors[i];
    corners[i].uv = uvs[i];
  }
  count = NearClipTriangle(corners, params->near_clip, kept);
  for (i=0;i<count;i++)
    seen[i] = NearClipProject(&kept[i].pos, params->screen_proj, &params->screen);
  return count;
}

/* seen from a player's eyes a polygon is drawn from behind too (worldcull.h) */
static int SwWorldPolygonCulledByDepth(
  sw_world_prims *prims, wgeo_polygon *poly, vec *seen, sw_transform_struct *params) {
  if (params->seen_from_a_players_eyes) { return 0; }
  return WorldPolygonCulled(seen, prims->custom_level, poly->two_sided);
}

static picture_view SwPictureView(const sw_transform_struct *params) {
  picture_view view;

  view.half = PictureHalf(params->picture_columns);
  view.near_clip = params->near_clip;
  view.depth_max = params->depth_max;
  view.proj = params->screen_proj;
  view.screen = params->screen;
  return view;
}

/*
 * a world polygon with every one drawn: the part of it past the near plane,
 * with its depth and at its own place in the ot, as there's no sort list to
 * order it. a backdrop has no depth, so it goes behind everything
 */
static void SwAddWorldPolygonByDepth(
  sw_world_prims *prims,
  zone_world *world,
  wgeo_polygon *poly,
  vec *v_verts,
  rgb8 *colors,
  int anim_counter,
  sw_transform_struct *params) {
  picture_view view;
  near_clip_vertex kept[NEAR_CLIP_VERTICES_MAX];
  vec seen[NEAR_CLIP_VERTICES_MAX];
  texinfo info;
  fvec uvs[4] = { 0 };
  int i, count, texid, flags, z_idx;

  if (SwWhollyNearer(v_verts, params->near_clip)) { return; }
  view = SwPictureView(params);
  if (params->seen_from_a_players_eyes && PictureHidesTriangle(v_verts, &view)) { return; }
  texid = SwWorldPolygonTexture(world, poly, anim_counter, &info, &uvs);
  count = SwClipWorldPolygon(v_verts, colors, uvs, params, kept, seen);
  flags = info.semi_trans;
  z_idx = OT_BACK;
  if (world->header->is_backdrop) { flags |= GL_PRIM_BACKDROP; }
  else {
    if (SwWorldPolygonCulledByDepth(prims, poly, seen, params)) { return; }
    terrain_reach = ReachWithPolygon(terrain_reach, seen);
    flags |= GL_PRIM_LEVEL;
    z_idx = EveryPolygonOtIndex(prims->far, v_verts[0].z+v_verts[1].z+v_verts[2].z);
  }
  for (i=1;i+1<count;i++)
    SwAddWorldFanPrim(prims, kept, seen, i, texid, flags, z_idx);
}

static poly_id every_polygon_ids[EVERY_POLYGON_IDS_MAX];

static int SwEveryWorldPolygonIds(zone_world *worlds, poly_id *ids) {
  zone_header *header;
  uint32_t poly_counts[EVERY_POLYGON_WORLDS_MAX];
  uint32_t i;

  header = reinterpret_cast<zone_header*>(cur_zone->items[0]);
  for (i=0;i<header->world_count;i++)
    poly_counts[i] = worlds[i].header->poly_count;
  return EveryPolygonIds(poly_counts, header->world_count, ids);
}

/* the polygons to draw, at *ids: a sort list's or every one there is; returns how many */
static int SwWorldPolygonsToDraw(
  poly_id_list *sort_list, sw_transform_struct *params, poly_id **ids) {
  if (SwDrawsEveryPolygon(params)) {
    *ids = every_polygon_ids;
    return SwEveryWorldPolygonIds(params->worlds, every_polygon_ids);
  }
  *ids = sort_list->ids;
  return sort_list->len;
}

/* a world polygon as the game's own camera sees it, at its place in the sort list's order */
static void SwAddWorldPolygonInListOrder(
  sw_world_prims *prims,
  zone_world *world,
  wgeo_polygon *poly,
  vec *r_verts,
  rgb8 *colors,
  int anim_counter,
  sw_transform_struct *params) {
  texinfo info;
  fvec uvs[4]; /* only first 3 are used */
  int texid, flags, is_backdrop, z_idx;

#ifdef CFLAGS_GFX_SW_PERSP
  if (!GpuPolygonFits(r_verts)) { return; } /* as the gpu */
#endif
  is_backdrop = world->header->is_backdrop;
  if (!is_backdrop) {
    if (WorldPolygonCulled(r_verts, prims->custom_level, poly->two_sided)) { return; }
    terrain_reach = ReachWithPolygon(terrain_reach, r_verts);
  }
  texid = SwWorldPolygonTexture(world, poly, anim_counter, &info, &uvs);
  flags = info.semi_trans;
  if (is_backdrop) { flags |= GL_PRIM_BACKDROP; }
  else if (GLLevelTriHasDepth(r_verts[0].z, r_verts[1].z, r_verts[2].z, params->screen_proj))
    flags |= GL_PRIM_LEVEL; /* can write depth (custom levels) */
  z_idx = SwWorldOtIndexInListOrder(prims, r_verts);
  SwAddTriPrim(prims->ot, prims->prims_tail, z_idx, r_verts, colors, uvs, texid, flags);
}

static void SwTransformAndShadeWorlds(
  poly_id_list *poly_id_list,
  void *ot,
  int32_t far,
  int anim_counter,
  void **prims_tail,
  sw_transform_struct *params,
  sw_shader_t pre_shader,
  sw_shader_t post_shader) {
  zone_world *world;
  poly_id *poly_ids, id;
  wgeo_polygon *poly;
  vec r_verts[3], v_verts[3];
  rgb8 colors[3];
  sw_world_prims prims;
  int i, poly_count;

  poly_count = SwWorldPolygonsToDraw(poly_id_list, params, &poly_ids);
  prims.ot = ot;
  prims.prims_tail = prims_tail;
  prims.far = far;
  prims.min_z_idx = OT_FRONT;
  prims.custom_level = ns.ldat && ns.ldat->lid == LID_TEST;
  for (i=poly_count-1;i>=0;i--) {
    id = poly_ids[i];
    world = &params->worlds[id.world_idx];
    poly = &world->polygons[id.poly_idx];
    SwTransformWorldPolygon(id, world, params,
      pre_shader, post_shader, r_verts, v_verts, colors);
    if (SwDrawsEveryPolygon(params)) {
      SwAddWorldPolygonByDepth(
        &prims, world, poly, v_verts, colors, anim_counter, params);
    }
    else {
      SwAddWorldPolygonInListOrder(
        &prims, world, poly, r_verts, colors, anim_counter, params);
    }
  }
}

static void SwFogShader(vert_id vert_id, vec *vert, rgb8 *color, sw_transform_struct *params) {
  zone_header *header;
  zone_world *world;
  srgb c1, c2, cd;
  int32_t t, far;
  int world_idx, shamt;

  world_idx=vert_id.world_idx;
  world=&params->worlds[world_idx];
  far=world->tag & 0xFFFF;
  shamt=(world->tag >> 16) & 0xFFFF;
  if (vert->z > far) { /* transformed z is greater than far value in world tag? */
    /* compute t value for interpolation as distance from far, shifted left by shamt */
    t = (vert->z - far) << shamt; /* 12 bit fractional fixed point */
    /* convert integer-valued color components
       to normalized 12 bit fractional fixed point */
    c1.r = ((int32_t)color->r)<<4;
    c1.g = ((int32_t)color->g)<<4;
    c1.b = ((int32_t)color->b)<<4;
    c2.r = ((int32_t)params->far_color1.r)<<4;
    c2.g = ((int32_t)params->far_color1.g)<<4;
    c2.b = ((int32_t)params->far_color1.b)<<4;
    cd.r = limit((c2.r-c1.r), -0x800, 0x7FF);
    cd.g = limit((c2.g-c1.g), -0x800, 0x7FF);
    cd.b = limit((c2.b-c1.b), -0x800, 0x7FF);
    /* interpolate between vert color and far color using t value
       (multiplication of 2 12 bit fractional fixed point values
       produces a 24 bit fixed point value, so shift right by 16
       to convert back to the 0 to 255 range) */
    color->r = limit(((c1.r<<12)+(t*cd.r))>>16,0,255);
    color->g = limit(((c1.g<<12)+(t*cd.g))>>16,0,255);
    color->b = limit(((c1.b<<12)+(t*cd.b))>>16,0,255);
  }
}

static void SwRippleShader(vert_id vert_id, vec *vert, rgb8 *color, sw_transform_struct *params) {
  wgeo_vertex *world_vert;
  int idx;

  world_vert = SwWorldVertex(vert_id);
  if (world_vert->fx) {
    idx = ((vert->x+vert->y)/8) & 0xF;
    vert->y += params->tri_wave[idx];
  }
}

static void SwLightningShader(vert_id vert_id, vec *vert, rgb8 *color, sw_transform_struct *params) {
  wgeo_vertex *world_vert;
  rgb8 *far_color;
  srgb c1, c2, cd;
  int32_t t;

  world_vert = SwWorldVertex(vert_id);
  if (!world_vert->fx) {
    t = params->far_t1/16;
    far_color = &params->far_color1;
  }
  else {
    t = params->far_t2/16;
    far_color = &params->far_color2;
  }
  /* convert integer-valued color components
  to normalized 12 bit fractional fixed point */
  c1.r = ((int32_t)color->r)<<4;
  c1.g = ((int32_t)color->g)<<4;
  c1.b = ((int32_t)color->b)<<4;
  c2.r = ((int32_t)far_color->r)<<4;
  c2.g = ((int32_t)far_color->g)<<4;
  c2.b = ((int32_t)far_color->b)<<4;
  cd.r = limit((c2.r-c1.r), -0x800, 0x7FF);
  cd.g = limit((c2.g-c1.g), -0x800, 0x7FF);
  cd.b = limit((c2.b-c1.b), -0x800, 0x7FF);
  /* interpolate between vert color and far color using t value
     (multiplication of 2 12 bit fractional fixed point values
     produces a 24 bit fixed point value, so shift right by 16
     to convert back to the 0 to 255 range) */
  color->r = limit(((c1.r<<12)+(t*cd.r))>>16,0,255);
  color->g = limit(((c1.g<<12)+(t*cd.g))>>16,0,255);
  color->b = limit(((c1.b<<12)+(t*cd.b))>>16,0,255);
}

static void SwDarkShader(vert_id vert_id, vec *vert, rgb8 *color, sw_transform_struct *params) {
  SwLightningShader(vert_id, vert, color, params);
  SwFogShader(vert_id, vert, color, params);
}

static int32_t SwDarkAmbient(wgeo_vertex *world_vert, sw_transform_struct *params) {
  if (world_vert->fx) { return params->amb_fx1; }
  return params->amb_fx0;
}

static void SwDark2Shader(vert_id vert_id, vec *vert, rgb8 *color, sw_transform_struct *params) {
  zone_header *header;
  zone_world *world;
  wgeo_vertex *world_vert;
  vec corner;
  srgb c1, c2, cd;
  int32_t t;
  int world_idx;

  world_idx=vert_id.world_idx;
  header=reinterpret_cast<zone_header*>(cur_zone->items[0]);
  world=&header->worlds[world_idx];
  world_vert = SwWorldVertex(vert_id);
  corner.x = vert->x + world->header->trans_x;
  corner.y = vert->y + world->header->trans_y;
  corner.z = vert->z + world->header->trans_z;
  t = DarkMapCornerShade(corner, params->illum, SwDarkAmbient(world_vert, params),
    params->shamt_add, params->shamt_sub);
  /* convert integer-valued color components
  to normalized 12 bit fractional fixed point */
  c1.r = ((int32_t)color->r)<<4;
  c1.g = ((int32_t)color->g)<<4;
  c1.b = ((int32_t)color->b)<<4;
  c2.r = ((int32_t)params->far_color1.r)<<4;
  c2.g = ((int32_t)params->far_color1.g)<<4;
  c2.b = ((int32_t)params->far_color1.b)<<4;
  cd.r = limit((c2.r-c1.r), -0x800, 0x7FF);
  cd.g = limit((c2.g-c1.g), -0x800, 0x7FF);
  cd.b = limit((c2.b-c1.b), -0x800, 0x7FF);
  /* interpolate between vert color and far color using t value
     (multiplication of 2 12 bit fractional fixed point values
     produces a 24 bit fixed point value, so shift right by 16
     to convert back to the 0 to 255 range) */
  color->r = limit(((c1.r<<12)+(t*cd.r))>>16,0,255);
  color->g = limit(((c1.g<<12)+(t*cd.g))>>16,0,255);
  color->b = limit(((c1.b<<12)+(t*cd.b))>>16,0,255);
}

void SwTransformWorlds(
  poly_id_list *poly_id_list,
  void *ot,
  int32_t proj,
  int anim_phase,
  void **prims_tail,
  sw_transform_struct *params) {
  SwTransformAndShadeWorlds(poly_id_list,ot,proj,anim_phase,prims_tail,params,0,0);
}

void SwTransformWorldsFog(
  poly_id_list *poly_id_list,
  void *ot,
  int32_t proj,
  int anim_phase,
  void **prims_tail,
  sw_transform_struct *params) {
  SwTransformAndShadeWorlds(poly_id_list,ot,proj,anim_phase,prims_tail,params,0,SwFogShader);
}

void SwTransformWorldsRipple(
  poly_id_list *poly_id_list,
  void *ot,
  int32_t proj,
  int anim_phase,
  void **prims_tail,
  sw_transform_struct *params) {
  SwTransformAndShadeWorlds(poly_id_list,ot,proj,anim_phase,prims_tail,params,SwRippleShader,0);
}

void SwTransformWorldsLightning(
  poly_id_list *poly_id_list,
  void *ot,
  int32_t proj,
  int anim_phase,
  void **prims_tail,
  sw_transform_struct *params) {
  SwTransformAndShadeWorlds(poly_id_list,ot,proj,anim_phase,prims_tail,params,0,SwLightningShader);
}

void SwTransformWorldsDark(
  poly_id_list *poly_id_list,
  void *ot,
  int32_t proj,
  int anim_phase,
  void **prims_tail,
  sw_transform_struct *params) {
  SwTransformAndShadeWorlds(poly_id_list,ot,proj,anim_phase,prims_tail,params,0,SwDarkShader);
}

void SwTransformWorldsDark2(
  poly_id_list *poly_id_list,
  void *ot,
  int32_t proj,
  int anim_phase,
  void **prims_tail,
  sw_transform_struct *params) {
  /* before the corners are turned to the camera: the light fades by their place in the level */
  SwTransformAndShadeWorlds(poly_id_list,ot,proj,anim_phase,prims_tail,params,SwDark2Shader,0);
}
