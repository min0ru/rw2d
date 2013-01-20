#define _WITHOUT_INTERPRETER
#include "robotwar.c"

int main(int argc,char **argv)
{
   char *po;
   Robot *r;
   printf("\n");
   if(argc<2)
   {
      printf("\nRobot Warfare 1 Classic Compiler v1.99.3 (c) A.A.Shabarshin 1998-2013\n");
      printf("\nUsage:\n");
      printf("\n   RW1_COMP.EXE  FILE.RW1\n\n");
      exit(1);
   }
   po = argv[1];
   r = RobotNew(0,po);
   RobotSave(r,po);
   return 0;
}
