/* wild_cmp.h - Alexander Shabarshin (shaos@mail.ru)

   15 Dec 1999 - First version WILDCMP.HPP
   19 Jan 2013 - Split to wildcmp.h and wildcmp.c
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "wild_cmp.h"

#if 0
#define MAIN
#endif

int WildCmp(char *str, char *wld);

int wild_cmp(char *str, char *wld)
{
  int i,j,k;
  k =0;
  for(i=0;i<(int)strlen(wld);i++)
  {
    if(wld[i]=='*') k++;
  }
  if((int)strlen(str)<i-k) return 0;
  return WildCmp(str,wld);
}

int WildN = 0;

int WildCmp(char *str, char *wld)
{
  int i,j,k;
  char *ps,*pw;
#if 0
  printf("\n%u)\t'%s'\n\t'%s'\n",++WildN,str,wld);
#endif
  if(*str==0&&*wld==0) return 1;
  ps = &str[1];
  pw = &wld[1];
  if(*str==*wld) return WildCmp(ps,pw);
  if(*wld=='?') return WildCmp(ps,pw);
  if(*wld=='*')
  {
     if(*pw==0) return 1;
     while(*pw!=*ps)
     {
        laba:
        if(*ps++==0) return 0;
     }
     if(WildCmp(ps,pw)) return 1;
     else goto laba;
  }
  return 0;
}

#ifdef MAIN

int main(int argc,char **argv)
{
  int i;
  char str[100],wld[100];
  if(argc<3) return 0;
  strcpy(str,argv[1]);
  strcpy(wld,argv[2]);
  if(WildCmp(str,wld))
     printf("\n\n<%s> and <%s> are equal\n",str,wld);
  else
     printf("\n\n<%s> and <%s> are NOT equal\n",str,wld);
  return 1;
}

#endif
