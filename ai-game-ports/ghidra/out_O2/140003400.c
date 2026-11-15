
bool FUN_140003400(longlong param_1,int param_2,int param_3)

{
  int iVar1;
  int iVar2;
  
  iVar1 = *(int *)(param_1 + 0x1e4);
  iVar2 = 0xf - iVar1;
  if (iVar1 < 8) {
    iVar2 = iVar1;
  }
  if (((iVar1 % 4) * 3 + 6 < param_2) || (param_3 < iVar2 * 2 - *(int *)(param_1 + 0x1e8))) {
    return false;
  }
  return param_3 <= *(int *)(param_1 + 0x1e8) + iVar2 * 2;
}

