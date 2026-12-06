#ifndef _LAUNCHER_SIGN_IN_SECTION_H_
#define _LAUNCHER_SIGN_IN_SECTION_H_

/* the Online levels' sign-in to mod.io, shown when a download needs one */

/* whether the player has just signed in, so the download can be tried again */
extern int UpdateSignInSection(void);
extern void DrawSignInSection(const char *repo);
extern void StopSignInSection(void);

#endif /* _LAUNCHER_SIGN_IN_SECTION_H_ */
