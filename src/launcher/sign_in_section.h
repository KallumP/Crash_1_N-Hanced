#ifndef _LAUNCHER_SIGN_IN_SECTION_H_
#define _LAUNCHER_SIGN_IN_SECTION_H_

/* the Online levels' sign-in to mod.io, shown when a download needs one */
extern void UpdateSignInSection(void);
extern void DrawSignInSection(const char *repo);
extern void StopSignInSection(void);

/* whether the last update signed the player in, so the download can be tried again */
extern int HasJustSignedIn(void);

#endif /* _LAUNCHER_SIGN_IN_SECTION_H_ */
