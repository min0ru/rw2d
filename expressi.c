/* expressi.c - Alexander Shabarshin (shaos@mail.ru)

   01 Apr 2000 - First version EXPRESSI.HPP
   19 Jan 2013 - Split to expressi.h and expressi.c
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <ctype.h>
#include "expressi.h"
#include "my_text.h"

/*
??? 0x60 // = (temporary placeholder)
 0x80 // &&  A,B -> A&&B
 0x81 // ||  A,B -> A||B
 0x90 // ==  A,B -> A==B
 0x91 // !=  A,B -> A!=B
 0x92 // >   A,B -> A>B
 0x93 // <   A,B -> A<B
 0x94 // >=  A,B -> A>=B
 0x95 // <=  A,B -> A<=B
 0xA0 // +   A,B -> A+B
 0xA1 // -   A,B -> A-B
 0xB0 // *   A,B -> A*B
 0xB1 // /   A,B -> A/B
 0xB2 // %   A,B -> A%B
 0xC0 // &   A,B -> A&B
 0xC1 // |   A,B -> A|B
 0xC2 // ^   A,B -> A^B
 0xD0 // >>  A,B -> A>>B
 0xD1 // <<  A,B -> A<<B
 0xE0 // -   A -> -A
 0xE1 // ~   A -> ~A
 0xE2 // !   A -> !A
 0xF0 // ?:         A,B,C -> A?B:C
 0xF1 // DUP        A -> A,A
 0xF2 // ROL        A,B -> B,A
 0xF3 // LOAD       A -> mem[A]
 0xF4 // SAVE       A,B -> .  (mem[A]=B)
 0xF5 W // PUSH W   . -> W
 0xF6 // []  A,B -> A[B]
*/

#if 0
#define DEBUG
#endif

#define MAXVAL  32767L
#define MINVAL -32768L

#define EXPR_ERR_STACK   -10
#define EXPR_ERR_OVERST  -11
#define EXPR_ERR_NONST   -12
#define EXPR_ERR_DIVZERO -20
#define EXPR_ERR_OVERFL  -21
#define EXPR_ERR_INDEX   -22

int _ElemSize = 1;

/*#########################################################*/

typedef struct tagElem
{
  char v[16];
  long i;
  short c;
} Elem;

typedef struct tagStackE
{
  int u;
  int n;
  Elem *p;
} StackE;

StackE* StackE_New(int n)
{
   StackE *s;
   s = (StackE*)malloc(sizeof(StackE));
   s->p = (Elem*)malloc(n*sizeof(Elem));
   s->u = 0;
   return s;
}

void StackE_Del(StackE *s)
{
   free(s->p);
   free(s);
}

int StackE_Push(StackE *s, Elem* b)
{
   s->p[s->u++] = *b;
   if(s->u==s->n) return 0;
   return 1;
}

Elem StackE_Pop(StackE *s)
{  Elem ee,o;
   ee.c = -1;
   o = s->p[--s->u];
   if(s->u<0) return ee;
   return o;
}

int StackE_Get(StackE *s)
{  return s->u;
}

Elem StackE_GetN(StackE *s, int i) /* 1,2,3 */
{  Elem ee,o;
   ee.c = -1;
   o = s->p[s->u-i];
   if(s->u-i<0) return ee;
   return o;
}

void StackE_List(StackE *s)
{
   int i;
   printf("\n\n");
   printf("STACK LIST\n");
   printf("==========\n");
   for(i=s->u-1;i>=0;i--)
       printf("%i) %i 0x%2.2X\n",s->u-i,s->p[i].c,(int)s->p[i].i);
   printf("==========\n\n");
}

/*#######################################################*/

int Oper(char *s, char **ss)
{
  int op = 0;
  int dd = 0;
  switch(s[0])
  {
     case '=': if(s[1]=='=')
               {op=0x90;dd=2;}
               else
               {op=0x60;dd=1;}
               break;
     case '&': if(s[1]=='&')
               {op=0x80;dd=2;}
               else
               {op=0xC0;dd=1;}
               break;
     case '|': if(s[1]=='|')
               {op=0x81;dd=2;}
               else
               {op=0xC1;dd=1;}
               break;
     case '!': if(s[1]=='=')
               {op=0x91;dd=2;}
               break;
     case '>': if(s[1]=='=')
               {op=0x94;dd=2;}
               else
               { if(s[1]=='>')
                 {op=0xD0;dd=2;}
                 else
                 {op=0x92;dd=1;}
               }
               break;
     case '<': if(s[1]=='=')
               {op=0x95;dd=2;}
               else
               { if(s[1]=='<')
                 {op=0xD1;dd=2;}
                 else
                 {  if(s[1]=='>')
                    {op=0x91;dd=2;}
                    else
                    {op=0x93;dd=1;}
                 }
               }
               break;
     case '+': op=0xA0;dd=1;break;
     case '-': op=0xA1;dd=1;break;
     case '*': op=0xB0;dd=1;break;
     case '/': op=0xB1;dd=1;break;
     case '%': op=0xB2;dd=1;break;
     case '^': op=0xC2;dd=1;break;
     case '?': op=0xFF;dd=1;break;
     case ':': op=0xF0;dd=1;break;
  }
  *ss = &s[dd];
  return op;
}

int OperU(char *s, char **ss)
{
  int op = 0;
  int dd = 0;
  switch(s[0])
  {
     case '+': op=0xEF;dd=1;break;
     case '-': op=0xE0;dd=1;break;
     case '~': op=0xE1;dd=1;break;
     case '!': op=0xE2;dd=1;break;
  }
  *ss = &s[dd];
  return op;
}

int Name(char *str, char **tail, char *name)
{
  int i,j,f;
  *tail = str;
  f = 1;
  i = 0;
  if(!isalpha(str[i])&&str[i]!='_'&&str[i]!='$'&&str[i]!='@') return 0;
  while(1)
  {  j = 0;
     if( (!f&&isdigit(str[i])) ||
         isalpha(str[i]) ||
         str[i]=='_' ||
         str[i]=='$' ||
         str[i]=='@'
       ) j=1;
     if(!j) break;
     name[i] = str[i];
     if(f==1) f=0;
     i++;
  }
  name[i] = 0;
  *tail = &str[i];
#ifdef DEBUG
   printf(">>> NAME '%s' (%s)\n",name,*tail);
#endif
  return 1;
}

int Numb(char *str, char **tail, int *number)
{
  int i,j,k,m,i_i,sgn=1;
  char s[10];
  *number = 0;
  *tail = str;
  if(str[0]=='\'') /* Character */
  {
     if(str[1]=='\\')
     {
        if(str[3]!='\'') return 0;
        if(str[2]=='n') *number=10;
        if(str[2]=='r') *number=13;
        if(str[2]=='t') *number=10;
        *tail = &str[4];
     }
     else
     {
        if(str[2]!='\'') return 0;
        *number = str[1];
        *tail = &str[3];
     }
     return 1;
  }
  if((str[0]=='0'&&(str[1]=='x'||str[1]=='X'))||str[0]=='#') /* Hexadecimal */
  {
     if(str[0]=='#')
          i = 1;
     else i = 2;
     i_i = i;
     while(1)
     {
        if( !(str[i]>='0'&&str[i]<='9') &&
            !(str[i]>='A'&&str[i]<='F') &&
            !(str[i]>='a'&&str[i]<='f') ) break;
        i++;
     }
     j = i;
     k = 1;
     *number = 0;
     for(i=j-1;i>=i_i;i--)
     {
       m = str[i];
       switch(m)
       {
         case 'a':
         case 'A':
              m = 10;
              break;
         case 'b':
         case 'B':
              m = 11;
              break;
         case 'c':
         case 'C':
              m = 12;
              break;
         case 'd':
         case 'D':
              m = 13;
              break;
         case 'e':
         case 'E':
              m = 14;
              break;
         case 'f':
         case 'F':
              m = 15;
              break;
      }
      if(m>=48&&m<58) m-=48;
      if(m<0||m>15) return 0;
      *number = *number + k*m;
      k *= 16;
     }
     *tail = &str[j];
#ifdef DEBUG
      printf(">>> HEX %4.4X | %s |\n",*number,*tail);
#endif
     return 1;
  }
  j = 0;
  if(str[0]=='-'){j++;sgn=-1;}
  if(str[0]=='+'){j++;sgn=1;}
  if(isdigit(str[j])) /* Integer */
  {  i = j;
     while(1)
     {
       if(!isdigit(str[i])) break;
       i++;
     }
     k = i-j;
     memcpy(s,&str[j],k);
     s[k] = 0;
     *number = sgn*atoi(s);
     *tail = &str[i];
#ifdef DEBUG
      printf(">>> INT %s=%i | %s |\n",s,*number,*tail);
#endif
     return 1;
  }
  return 0;
}

int expression(char *str,Text *t,unsigned char *mem,int without,int pass)
{
  char *po;
  char *tail = str;
  char s[100];
  int j,k,num;
  int lastth = 0;
  int posle = 0;
  Line *lin;
  Elem e;
  StackE *stack;
  int count = 10000;
  if(without) posle=1;
  stack = StackE_New(1000);
  j = 0;
  if(without)
  {
    mem[j++] = 0xF5; /* PUSH */
    mem[j++] = 0x0E; /* reg L */
    mem[j++] = 0xFF;
    e.c = 1;
    e.i = 0x60;
    StackE_Push(stack,&e);
  }
  while(1)
  {
    #ifdef DEBUG
     printf("|%s|\n",tail);
    #endif
    if(--count<0) return -3;
    po = tail;
    if(lastth)
    {
       if(*po=='['&&lastth==1) /* Array */
       {
#ifdef DEBUG
           printf("===> ARRAY\n");
#endif
          e.c = 1;
          e.i = 4;
          if(!StackE_Push(stack,&e)) return -4;
          tail++;
          lastth=0;
          continue;
       }
       if(*po==']')
       {
#ifdef DEBUG
           printf("===> ]\n");
#endif
          e = StackE_Pop(stack);
          while(e.i!=4)
          {
             mem[j++] = e.i;
             if(StackE_Get(stack)==0) return -6;
             e = StackE_Pop(stack);
          }
          mem[j++] = 0xF6; /* [] ??? */
          if(StackE_Get(stack)>0 || posle)
          {
             mem[j++] = 0xF3; /* LOAD */
          }
          lastth = 3;
          tail++;
          continue;
       }
       if(*po==')')
       {
#ifdef DEBUG
           printf("===> )\n");
#endif
          e = StackE_Pop(stack);
          while(e.i!=2)
          {
             mem[j++] = e.i;
             if(StackE_Get(stack)==0) return -6;
             e = StackE_Pop(stack);
          }
          lastth = 3;
          tail++;
          continue;
       }
       /* Binary Operator */
       if(*tail!=0)
       {
          k = Oper(po,&tail);
#ifdef DEBUG
           printf("Oper(%s,%s)=0x%2.2X\n",po,tail,k);
#endif
          if(k==0) return -1;
       }
       e = StackE_GetN(stack,1);
       if(e.c!=-1&&((e.i&0xF0)>=(k&0xF0)||*tail==0))
       {
          e = StackE_Pop(stack);
          if(e.i==0x60) mem[j++]=0xF4; /* SAVE */
          else mem[j++]=e.i;
       }
       if(*tail!=0)
       {
          e.c = 1;
          e.i = k;
          if(k==0x60) posle=1;
          if(k!=0xFF && !StackE_Push(stack,&e)) return -4;
       }
       if(*tail==0&&!StackE_Get(stack)) break;
       if(*tail!=0) lastth=0;
       continue;
    }
    /* Unary Operator */
    k = OperU(po,&tail);
    if(k>0)
    {
#ifdef DEBUG
        printf("OperU(%s,%s)=0x%2.2X\n",po,tail,k);
#endif
       e.c = 1;
       e.i = k;
       if(k<0xEF&&!StackE_Push(stack,&e)) return -4;
       continue;
    }
    if(Name(po,&tail,s))
    {
       for(lin=t->first;lin!=NULL;lin=lin->next)
       {
          if(lin->type > 0) /* !!! */
          {
             if(!strcmp(lin->str,s)) break;
          }
       }
       if(lin==NULL)
       {
          if(pass) return -2;
          lin = TextAdd(t,s);
          lin->adr = 0;
          lin->type = 11;
       }
       mem[j++] = 0xF5; /* PUSH */
       mem[j++] = (lin->adr)%256;
       mem[j++] = (lin->adr)/256;
       if((StackE_Get(stack)>0 || posle) && lin->type<10 && *tail!='[')
       {
          mem[j++] = 0xF3; /* LOAD */
       }
       lastth = 1;
       if(lin->type>=10) lastth = 2;
       continue;
    }
    if(Numb(po,&tail,&num))
    {
       mem[j++] = 0xF5; /* PUSH */
       mem[j++] = num%256;
       mem[j++] = num/256;
       lastth = 2;
       continue;
    }
    if(*po=='(')
    {
#ifdef DEBUG
        printf("===> (\n");
#endif
       e.c = 1;
       e.i = 2;
       if(!StackE_Push(stack,&e)) return -4;
       lastth = 0;
       tail++;
       continue;
    }
    return -5;
  }
  StackE_Del(stack);
  return j;
}

int EvalStep(StackE *stack, int *i,
             unsigned char *mem, int memlen,
             short *vars, int varslen, short *regs,
             short *value)
{
     int k,ok = 1;
     short *psh;
     unsigned short ush;
     Elem a,b,c,e;
     switch(mem[*i])
     {
        case 0x80: /* &&  A,B -> A&&B */
             if(StackE_Get(stack)<2) return EXPR_ERR_STACK;
             b = StackE_Pop(stack); a = StackE_Pop(stack);
             *value = e.i = (a.i && b.i);
             if(!StackE_Push(stack,&e)) return EXPR_ERR_OVERST;
             break;
        case 0x81: /* ||  A,B -> A||B */
             if(StackE_Get(stack)<2) return EXPR_ERR_STACK;
             b = StackE_Pop(stack); a = StackE_Pop(stack);
             *value = e.i = (a.i || b.i);
             if(!StackE_Push(stack,&e)) return EXPR_ERR_OVERST;
             break;
        case 0x90: /* ==  A,B -> A==B */
             if(StackE_Get(stack)<2) return EXPR_ERR_STACK;
             b = StackE_Pop(stack); a = StackE_Pop(stack);
             *value = e.i = (a.i == b.i);
             if(!StackE_Push(stack,&e)) return EXPR_ERR_OVERST;
             break;
        case 0x91: /* !=  A,B -> A!=B */
             if(StackE_Get(stack)<2) return EXPR_ERR_STACK;
             b = StackE_Pop(stack); a = StackE_Pop(stack);
             *value = e.i = (a.i != b.i);
             if(!StackE_Push(stack,&e)) return EXPR_ERR_OVERST;
             break;
        case 0x92: /* >   A,B -> A>B */
             if(StackE_Get(stack)<2) return EXPR_ERR_STACK;
             b = StackE_Pop(stack); a = StackE_Pop(stack);
             *value = e.i = (a.i > b.i);
             if(!StackE_Push(stack,&e)) return EXPR_ERR_OVERST;
             break;
        case 0x93: /* <   A,B -> A<B */
             if(StackE_Get(stack)<2) return EXPR_ERR_STACK;
             b = StackE_Pop(stack); a = StackE_Pop(stack);
             *value = e.i = (a.i < b.i);
             if(!StackE_Push(stack,&e)) return EXPR_ERR_OVERST;
             break;
        case 0x94: /* >=  A,B -> A>=B */
             if(StackE_Get(stack)<2) return EXPR_ERR_STACK;
             b = StackE_Pop(stack); a = StackE_Pop(stack);
             *value = e.i = (a.i >= b.i);
             if(!StackE_Push(stack,&e)) return EXPR_ERR_OVERST;
             break;
        case 0x95: /* <=  A,B -> A<=B */
             if(StackE_Get(stack)<2) return EXPR_ERR_STACK;
             b = StackE_Pop(stack); a = StackE_Pop(stack);
             *value = e.i = (a.i <= b.i);
             if(!StackE_Push(stack,&e)) return EXPR_ERR_OVERST;
             break;
        case 0xA0: /* +   A,B -> A+B */
             if(StackE_Get(stack)<2) return EXPR_ERR_STACK;
             b = StackE_Pop(stack); a = StackE_Pop(stack);
             *value = e.i = (a.i + b.i);
             /*if(e.i>MAXVAL||e.i<MINVAL) return EXPR_ERR_OVERFL;*/
             if(!StackE_Push(stack,&e)) return EXPR_ERR_OVERST;
             break;
        case 0xA1: /* -   A,B -> A-B */
             if(StackE_Get(stack)<2) return EXPR_ERR_STACK;
             b = StackE_Pop(stack); a = StackE_Pop(stack);
             *value = e.i = (a.i - b.i);
             /*if(e.i>MAXVAL||e.i<MINVAL) return EXPR_ERR_OVERFL;*/
             if(!StackE_Push(stack,&e)) return EXPR_ERR_OVERST;
             break;
        case 0xB0: /* *   A,B -> A*B */
             if(StackE_Get(stack)<2) return EXPR_ERR_STACK;
             b = StackE_Pop(stack); a = StackE_Pop(stack);
             *value = e.i = (a.i * b.i);
             /*if(e.i>MAXVAL||e.i<MINVAL) return EXPR_ERR_OVERFL;*/
             if(!StackE_Push(stack,&e)) return EXPR_ERR_OVERST;
             break;
        case 0xB1: /* /   A,B -> A/B */
             if(StackE_Get(stack)<2) return EXPR_ERR_STACK;
             b = StackE_Pop(stack); a = StackE_Pop(stack);
             if(b.i==0) return EXPR_ERR_DIVZERO;
             *value = e.i = (a.i / b.i);
             /*if(e.i>MAXVAL||e.i<MINVAL) return EXPR_ERR_OVERFL;*/
             if(!StackE_Push(stack,&e)) return EXPR_ERR_OVERST;
             break;
        case 0xB2: /* %   A,B -> A%B */
             if(StackE_Get(stack)<2) return EXPR_ERR_STACK;
             b = StackE_Pop(stack); a = StackE_Pop(stack);
             if(b.i==0) return EXPR_ERR_DIVZERO;
             *value = e.i = (a.i % b.i);
             /*if(e.i>MAXVAL||e.i<MINVAL) return EXPR_ERR_OVERFL;*/
             if(!StackE_Push(stack,&e)) return EXPR_ERR_OVERST;
             break;
        case 0xC0: /* &   A,B -> A&B */
             if(StackE_Get(stack)<2) return EXPR_ERR_STACK;
             b = StackE_Pop(stack); a = StackE_Pop(stack);
             *value = e.i = (a.i & b.i);
             if(!StackE_Push(stack,&e)) return EXPR_ERR_OVERST;
             break;
        case 0xC1: /* |   A,B -> A|B */
             if(StackE_Get(stack)<2) return EXPR_ERR_STACK;
             b = StackE_Pop(stack); a = StackE_Pop(stack);
             *value = e.i = (a.i | b.i);
             if(!StackE_Push(stack,&e)) return EXPR_ERR_OVERST;
             break;
        case 0xC2: /* ^   A,B -> A^B */
             if(StackE_Get(stack)<2) return EXPR_ERR_STACK;
             b = StackE_Pop(stack); a = StackE_Pop(stack);
             *value = e.i = (a.i ^ b.i);
             if(!StackE_Push(stack,&e)) return EXPR_ERR_OVERST;
             break;
        case 0xD0: /* >>  A,B -> A>>B */
             if(StackE_Get(stack)<2) return EXPR_ERR_STACK;
             b = StackE_Pop(stack); a = StackE_Pop(stack);
             ush = a.i;
             *value = e.i = (ush >> b.i);
             if(!StackE_Push(stack,&e)) return EXPR_ERR_OVERST;
             break;
        case 0xD1: /* <<  A,B -> A<<B */
             if(StackE_Get(stack)<2) return EXPR_ERR_STACK;
             b = StackE_Pop(stack); a = StackE_Pop(stack);
             ush = a.i;
             *value = e.i = (ush << b.i);
             /*if(e.i>MAXVAL||e.i<MINVAL) return EXPR_ERR_OVERFL;*/
             if(!StackE_Push(stack,&e)) return EXPR_ERR_OVERST;
             break;
        case 0xE0: /* -   A -> -A */
             if(StackE_Get(stack)<1) return EXPR_ERR_STACK;
             a = StackE_Pop(stack);
             *value = e.i = (-a.i);
             if(!StackE_Push(stack,&e)) return EXPR_ERR_OVERST;
             break;
        case 0xE1: /* ~   A -> ~A */
             if(StackE_Get(stack)<1) return EXPR_ERR_STACK;
             a = StackE_Pop(stack);
             *value = e.i = (~a.i);
             if(!StackE_Push(stack,&e)) return EXPR_ERR_OVERST;
             break;
        case 0xE2: /* !   A -> !A */
             if(StackE_Get(stack)<1) return EXPR_ERR_STACK;
             a = StackE_Pop(stack);
             *value = e.i = (!a.i);
             if(!StackE_Push(stack,&e)) return EXPR_ERR_OVERST;
             break;
        case 0xF0: /* ?:         A,B,C -> A?B:C */
             if(StackE_Get(stack)<3) return EXPR_ERR_STACK;
             c = StackE_Pop(stack); b = StackE_Pop(stack); a = StackE_Pop(stack);
             *value = e.i = a.i?b.i:c.i;
             if(!StackE_Push(stack,&e)) return EXPR_ERR_OVERST;
             break;
        case 0xF1: /* DUP        A -> A,A */
             if(StackE_Get(stack)<1) return EXPR_ERR_STACK;
             a = StackE_Pop(stack);
             if(!StackE_Push(stack,&a)) return EXPR_ERR_OVERST;
             if(!StackE_Push(stack,&a)) return EXPR_ERR_OVERST;
             *value = a.i;
             break;
        case 0xF2: /* ROL        A,B -> B,A */
             if(StackE_Get(stack)<2) return EXPR_ERR_STACK;
             b = StackE_Pop(stack); a = StackE_Pop(stack);
             if(!StackE_Push(stack,&b)) return EXPR_ERR_OVERST;
             if(!StackE_Push(stack,&a)) return EXPR_ERR_OVERST;
             *value = a.i;
             break;
        case 0xF3: /* LOAD       A -> mem[A] */
             if(StackE_Get(stack)<1) return EXPR_ERR_STACK;
             a = StackE_Pop(stack);
             ush = a.i;
             if(ush>=varslen)
             {  if(ush>=0xFF00U&&ush<0xFF10U) e.i = regs[ush-0xFF00];
                else return EXPR_ERR_INDEX;
             }
             else e.i = vars[ush];
             *value = e.i;
             if(!StackE_Push(stack,&e)) return EXPR_ERR_OVERST;
             break;
        case 0xF4: /* SAVE       A,B -> .  (mem[A]=B) */
             if(StackE_Get(stack)<2) return EXPR_ERR_STACK;
             b = StackE_Pop(stack); a = StackE_Pop(stack);
             ush = a.i;
             if(ush>=varslen)
             {  if(ush>=0xFF00U&&ush<0xFF10U) regs[ush-0xFF00] = b.i;
                else return EXPR_ERR_INDEX;
             }
             else vars[ush] = b.i;
             *value = b.i;
             break;
        case 0xF5: /* PUSH W   . -> W */
             if(*i>=memlen-2) return EXPR_ERR_STACK;
             *i=*i+1;
             psh = (short*)&mem[*i];
             *i=*i+1;
             *value = e.i = *psh;
             if(!StackE_Push(stack,&e)) return EXPR_ERR_OVERST;
             break;
        case 0xF6: /* []  A,B -> A[B] */
             if(StackE_Get(stack)<2) return EXPR_ERR_STACK;
             b = StackE_Pop(stack); a = StackE_Pop(stack);
             k = a.i;
             if(a.i>=0xFF00) k = regs[a.i-0xFF00]; // pointers
             *value = e.i = (k + b.i*_ElemSize);
             /*if(e.i>MAXVAL||e.i<MINVAL) return EXPR_ERR_OVERFL;*/
             if(!StackE_Push(stack,&e)) return EXPR_ERR_OVERST;
             break;
     }
     return ok;
}

int evaluate(unsigned char *mem,int memlen,
             short *vars,int varslen,short *regs)
{
  int i,k;
  short value = 0;
  StackE *stack;
  stack = StackE_New(256);
  for(i=0;i<memlen;i++)
  {
     k = EvalStep(stack,&i,mem,memlen,vars,varslen,regs,&value);
     if(k<1) return k;
  }
  if(StackE_Get(stack)) return EXPR_ERR_NONST;
  StackE_Del(stack);
  return 1;
}
