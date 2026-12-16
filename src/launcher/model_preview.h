#ifndef _LAUNCHER_MODEL_PREVIEW_H_
#define _LAUNCHER_MODEL_PREVIEW_H_

#include "pc/standin.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * the model picker's preview: the picked model, read from its level in streams/, drawn turning and playing its idle.
 * nothing for crash, or a model whose level can't be read
 */
extern void DrawModelPreview(const char *repo, const player_model *model, float height);
extern void ForgetModelPreview(void);

#ifdef __cplusplus
}
#endif

#endif /* _LAUNCHER_MODEL_PREVIEW_H_ */
