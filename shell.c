/*
 SHELL.CPP for RW1    Shabarshin A.A.  9.09.1999
 SHELL.C   for CREDO  Shabarshin A.A.  1.12.1997
*/

#include <windows.h>
#include <stdio.h>
#include "shell.h"

HANDLE hStdIn;
HANDLE hStdOut;
HANDLE hStdErr;

DWORD dwBuf;

BOOL WriteShell(LPSTR str)
{
   if(fHidden) return 0;
   return WriteConsole(hStdOut,str,lstrlen(str),&dwBuf,NULL);
}

BOOL ReadShell(LPSTR str,int len)
{
   if(fHidden) return 0;
   return ReadConsole(hStdIn,str,len,&dwBuf,NULL);
}

BOOL CursorShell(int x,int y)
{
   COORD coord;
   if(fHidden) return 0;
   coord.X = x;
   coord.Y = y;
   return SetConsoleCursorPosition(hStdOut,coord);
}

BOOL ColorShell(WORD color)
{
   if(fHidden) return 0;
   return SetConsoleTextAttribute(hStdOut,color);
}

HWND CreateShell (LPCSTR szTitle)
{
   if(fHidden) return 0;
   FreeConsole();
   AllocConsole();
   SetConsoleTitle(szTitle);
   hStdIn  = GetStdHandle(STD_INPUT_HANDLE);
   hStdOut = GetStdHandle(STD_OUTPUT_HANDLE);
   hStdErr = GetStdHandle(STD_ERROR_HANDLE);
   return NULL;
}


BOOL WriteShellInt(int i)
{
   char str[32];
   if(fHidden) return 0;
   sprintf(str,"%i (%4.4X) %c\n",i,i,(i>0x20&&i<0xFF)?i:' ');
   return WriteShell(str);
}

