#ifndef _PC_ISLANDCAM_H_
#define _PC_ISLANDCAM_H_

#include "common.h"
#include "formats/zdat.h"

/*
 * the island map's camera opens snapped to the point of its path turned to
 * face crash's spot on the island. the camera's turn about the island is a
 * point's rot_x (as LevelUpdate sets the camera from it); its rot_y is the
 * camera's tilt, the same on every point of the map's path
 */
#define ISLAND_CAM_FACING 0x17 /* how near a point's turn is to the spot's, to face it (of 0x1000 a turn) */

extern int IslandCamPointFaces(const zone_path_point *point, int32_t angle);
extern int16_t IslandCamPointTurn(const zone_path_point *point);

#endif /* _PC_ISLANDCAM_H_ */
