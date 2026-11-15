
void FUN_140003680(longlong param_1,short *param_2)

{
  char cVar1;
  uint uVar2;
  ulonglong uVar3;
  ulonglong uVar4;
  
  if ((char)param_2[3] == '\0') {
    return;
  }
  FUN_140003b00(param_1,param_2);
  uVar2 = (int)*param_2 + (int)(char)param_2[2];
  uVar3 = (ulonglong)uVar2;
  if (0x17 < (int)uVar2) {
    uVar3 = 0x17;
  }
  if ((int)uVar3 < 0) {
    uVar3 = 0;
  }
  uVar2 = (int)param_2[1] + (int)*(char *)((longlong)param_2 + 5);
  uVar4 = (ulonglong)uVar2;
  *param_2 = (short)uVar3;
  if (0xf < (int)uVar2) {
    uVar4 = 0xf;
  }
  if ((int)uVar4 < 0) {
    uVar4 = 0;
  }
  param_2[1] = (short)uVar4;
  cVar1 = *(char *)(param_1 + uVar4 * 0x18 + uVar3);
  if (cVar1 == '\x01') {
    *(undefined1 *)(param_2 + 3) = 0;
    *(int *)(param_1 + 500) = *(int *)(param_1 + 500) + 1;
    return;
  }
  if (cVar1 == '\x02') {
    param_2[3] = 0x100;
    *(int *)(param_1 + 0x1f0) = *(int *)(param_1 + 0x1f0) + 1;
    return;
  }
  return;
}

