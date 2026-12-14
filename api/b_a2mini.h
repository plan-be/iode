#pragma once

#include "api/iode_scr4.h"
#include "api/legacy/a2m/s_a2m.h"

#include "api/pch.h"
#include "api/write/write.h"

#define W_GDI       A2M_DESTGDIPRT
#define W_A2M       A2M_DESTA2M
#define W_MIF       A2M_DESTFRM
#define W_HTML      A2M_DESTHTML
#define W_RTF       A2M_DESTRTF
#define W_CSV       A2M_DESTCSV
#define W_DUMMY     A2M_DESTDUMMY
#define W_DISP      A2M_DESTTCHRT

void B_A2mSetRtfTitle(U_ch* title);
void B_A2mSetRtfCopy(U_ch* title);
