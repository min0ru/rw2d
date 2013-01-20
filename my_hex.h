/* my_hex.h - Alexander Shabarshin (shaos@mail.ru)

   Functions to work with hexadecimal numbers

   17 Nov 2000 - First version hex.hpp
   28 Nov 2005 - Divided to my_hex.h and my_hex.c files
   09 Sep 2007 - Support for up to 8 hexadecimal digits
*/

#ifndef __MY_HEX_H
#define __MY_HEX_H

#ifdef __cplusplus
extern "C" {
#endif

int hexx(char c);
int hex2i(char *s);

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif
