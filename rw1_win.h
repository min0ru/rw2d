#include <windows.h>

#define TIMER_ID   111
#define TIMER_MS   36
#define SCROLLSTEP 16

#define WM_MYREG (WM_USER+100)
#define WM_MYCOM (WM_USER+101)

extern int globTick,nReg;
extern HWND hMainWnd;
extern HDC memDC;
extern HDC hdPile[5],hdEmpty,hdStone[5],hdReactor,hdHole,hdFire,hdBall;

#ifdef __cplusplus
extern "C" {
#endif
BOOL WriteShell(LPSTR str);
BOOL WriteShellInt(int i);
#ifdef __cplusplus
}
#endif
