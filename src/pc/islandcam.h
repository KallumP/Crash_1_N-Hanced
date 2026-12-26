#ifndef _PC_ISLANDCAM_H_
#define _PC_ISLANDCAM_H_

#include "common.h"
#include "formats/zdat.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * the island map's camera opens snapped to the point of its path turned to
 * face crash's spot on the island. the camera's turn about the island is a
 * point's rot_x (as LevelUpdate sets the camera from it); its rot_y is the
 * camera's tilt, the same on every point of the map's path
 */
extern int16_t IslandCamPointTurn(const zone_path_point *point);

#ifdef __cplusplus
}
#endif

#endif /* _PC_ISLANDCAM_H_ */
