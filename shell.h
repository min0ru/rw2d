#ifndef __SHELL_H
#define __SHELL_H

extern int fHidden;
extern DWORD dwBuf;

#ifdef __cplusplus
extern "C" {
#endif

extern HWND CreateShell(LPCSTR);
extern BOOL WriteShell(LPSTR);
extern BOOL ReadShell(LPSTR,int);
extern BOOL CursorShell(int,int);
extern BOOL ColorShell(WORD);

extern BOOL WriteShellInt(int);

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif
