// Copyright 2017 OpenSWE1R Maintainers
// Licensed under GPLv2 or any later version
// Refer to the included LICENSE.txt file.
//
// Bare-VT/KMS-DRM detection adapted from OpenJKDF2.

#ifndef __OPENSWE1R_LINUX_DISPLAY_H__
#define __OPENSWE1R_LINUX_DISPLAY_H__

void openswe1r_InitLinuxDisplayEnv(void);
int  openswe1r_IsLinuxKmsDisplay(void);
void openswe1r_RestoreLinuxConsole(void);

#endif