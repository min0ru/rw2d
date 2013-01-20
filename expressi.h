/* expressi.h - Alexander Shabarshin (shaos@mail.ru)

   01 Apr 2000 - First version EXPRESSI.HPP
   19 Jan 2013 - Split to expressi.h and expressi.c
*/

#ifndef __EXPRESSI_H
#define __EXPRESSI_H

#include "my_text.h"

#ifdef __cplusplus
extern "C" {
#endif

int expression(char *str, Text *t, unsigned char *mem, int without, int pass);
int evaluate(unsigned char *mem, int memlen, short *vars, int varslen, short *regs);

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif
