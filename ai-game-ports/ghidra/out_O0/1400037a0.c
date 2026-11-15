
void FUN_1400037a0(longlong param_1,short *param_2)

{
  char cVar1;
  int iVar2;
  int iVar3;
  
  if ((char)param_2[3] != '\0') {
    FUN_140003ae0(param_1,param_2);
    iVar2 = FUN_140003590((int)(char)param_2[2] + (int)*param_2,0,0x17);
    iVar3 = FUN_140003590((int)*(char *)((longlong)param_2 + 5) + (int)param_2[1],0,0xf);
    *param_2 = (short)iVar2;
    param_2[1] = (short)iVar3;
    cVar1 = *(char *)((longlong)iVar3 * 0x18 + param_1 + (longlong)iVar2);
    if (cVar1 == '\x01') {
      *(undefined1 *)(param_2 + 3) = 0;
      *(int *)(param_1 + 500) = *(int *)(param_1 + 500) + 1;
    }
    else if (cVar1 == '\x02') {
      *(undefined1 *)(param_2 + 3) = 0;
      *(undefined1 *)((longlong)param_2 + 7) = 1;
      *(int *)(param_1 + 0x1f0) = *(int *)(param_1 + 0x1f0) + 1;
    }
  }
  return;
}

