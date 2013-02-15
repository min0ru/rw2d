/* my_hex.c - Alexander A. Shabarshin <ashabarshin@gmail.com>

   RELEASED AS PUBLIC DOMAIN, USE ON YOUR OWN RISK!!!

   17 Nov 2000 - First version hex.hpp
   28 Nov 2005 - Divided to my_hex.h and my_hex.c files
   09 Sep 2007 - Support for up to 8 hexadecmal digits
*/
 
#include <string.h>
#include "my_hex.h"

int hexx(char c)
{  int i = 0;
   switch(c)
   {  case '0': i=0;break;
      case '1': i=1;break;
      case '2': i=2;break;
      case '3': i=3;break;
      case '4': i=4;break;
      case '5': i=5;break;
      case '6': i=6;break;
      case '7': i=7;break;
      case '8': i=8;break;
      case '9': i=9;break;
      case 'a': i=10;break;
      case 'b': i=11;break;
      case 'c': i=12;break;
      case 'd': i=13;break;
      case 'e': i=14;break;
      case 'f': i=15;break;
      case 'A': i=10;break;
      case 'B': i=11;break;
      case 'C': i=12;break;
      case 'D': i=13;break;
      case 'E': i=14;break;
      case 'F': i=15;break;
   }
   return i;
}

int hex2i(char *s)
{  int len,n;
   len = strlen(s);
   if(len<1||len>8) return -1;
   if(len==1) n=hexx(s[0]);
   if(len==2) n=(hexx(s[0])<<4)|hexx(s[1]);
   if(len==3) n=(hexx(s[0])<<8)|(hexx(s[1])<<4)|hexx(s[2]);
   if(len==4) n=(hexx(s[0])<<12)|(hexx(s[1])<<8)|(hexx(s[2])<<4)|hexx(s[3]);
   if(len==5) n=(hexx(s[0])<<16)|(hexx(s[1])<<12)|(hexx(s[2])<<8)|(hexx(s[3])<<4)|hexx(s[4]);
   if(len==6) n=(hexx(s[0])<<20)|(hexx(s[1])<<16)|(hexx(s[2])<<12)|(hexx(s[3])<<8)|(hexx(s[4])<<4)|hexx(s[5]);
   if(len==7) n=(hexx(s[0])<<24)|(hexx(s[1])<<20)|(hexx(s[2])<<16)|(hexx(s[3])<<12)|(hexx(s[4])<<8)|(hexx(s[5])<<4)|hexx(s[6]);
   if(len==8) n=(hexx(s[0])<<28)|(hexx(s[1])<<24)|(hexx(s[2])<<20)|(hexx(s[3])<<16)|(hexx(s[4])<<12)|(hexx(s[5])<<8)|(hexx(s[6])<<4)|hexx(s[7]);
   return n;
}

