#ifndef _PC_FOLLOW_H_
#define _PC_FOLLOW_H_

#include "common.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * the follow camera (cam_mode 9, for custom levels): it moves along its
 * path as the follow crash camera (cam_mode 5) does, slides sideways from
 * the path's x towards crash's (between both players, in two players), so he
 * stays in view off the path (along a side view's path, which runs along x,
 * it's level with him at once), and
 * keeps a height above the floor he's on, so he stays in view on floors
 * higher or lower than the path's: the height the level's path keeps in its
 * first spare field (a custom level's camera settings), else FOLLOW_CAM_HEIGHT
 */
#define FOLLOW_CAM_MODE     9      /* a path's cam_mode for it (the game's levels use 0 to 8) */
#define FOLLOW_CAM_EASE     8      /* moves this fraction of the way each frame */
#define FOLLOW_CAM_STEP_MAX 64000  /* and at most this far (game units, 250 zone units) */
#define FOLLOW_CAM_NO_GROUND INT32_MAX /* follow_cam_ground_y before crash has been seen */
#define FOLLOW_CAM_NO_HEIGHT INT32_MAX /* follow_cam_y before the camera has followed crash */
#define FOLLOW_CAM_HEIGHT   (1316 << 8) /* above the floor (game units; CAM_OFFSET's height in tools/level_editor/builder/route.ts) */

extern int32_t follow_cam_offset;
extern int32_t follow_cam_y;
extern int32_t follow_cam_ground_y;

extern int32_t FollowCamOffset(int32_t offset, int32_t target);
extern int32_t FollowCamSlide(int32_t offset, int32_t target, int16_t path_direction_x);
extern int32_t FollowCamGroundY(int32_t ground, int32_t crash_y, int on_floor);
extern int32_t FollowCamAbove(uint16_t path_height);
extern int32_t FollowCamHeight(int32_t height, int32_t ground_y, int32_t path_y, int32_t above);

#ifdef __cplusplus
}
#endif

#endif /* _PC_FOLLOW_H_ */
