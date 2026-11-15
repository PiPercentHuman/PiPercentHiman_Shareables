
void FUN_140003b00(longlong param_1,short *param_2)

{
  short sVar1;
  int iVar2;
  int iVar3;
  uint uVar4;
  
  iVar2 = *(int *)(param_1 + 0x1e4);
  iVar3 = 0xf - iVar2;
  if (iVar2 < 8) {
    iVar3 = iVar2;
  }
  if ((int)*param_2 <= (iVar2 % 4) * 3 + 6) {
    sVar1 = param_2[1];
    if ((iVar3 * 2 - *(int *)(param_1 + 0x1e8) <= (int)sVar1) &&
       ((int)sVar1 <= *(int *)(param_1 + 0x1e8) + iVar3 * 2)) {
      *(undefined1 *)(param_2 + 2) = 0xff;
      *(char *)((longlong)param_2 + 5) = (sVar1 < 8) - (8 < sVar1);
      return;
    }
  }
  uVar4 = *(int *)(param_1 + 0x1ec) * 0x19660d + 0x3c6ef35f;
  if ((uVar4 >> 8) * -0x33333333 < 0x33333334) {
    uVar4 = uVar4 * 0x19660d + 0x3c6ef35f;
    *(uint *)(param_1 + 0x1ec) = uVar4;
    *(char *)((longlong)param_2 + 5) = (char)(uVar4 >> 8) + (char)(uVar4 / 0x300) * -3 + -1;
    return;
  }
  *(uint *)(param_1 + 0x1ec) = uVar4;
  return;
}

