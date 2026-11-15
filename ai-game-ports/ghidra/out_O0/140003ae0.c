
void FUN_140003ae0(longlong param_1,short *param_2)

{
  int iVar1;
  uint uVar2;
  undefined8 uVar3;
  
  uVar3 = FUN_140003400(param_1,(int)*param_2,(int)param_2[1]);
  if ((int)uVar3 == 0) {
    uVar2 = FUN_140003950((uint *)(param_1 + 0x1ec));
    if (uVar2 % 5 == 0) {
      uVar2 = FUN_140003950((uint *)(param_1 + 0x1ec));
      *(char *)((longlong)param_2 + 5) = (char)uVar2 + (char)(uVar2 / 3) * -3 + -1;
    }
  }
  else {
    *(undefined1 *)(param_2 + 2) = 0xff;
    iVar1 = FUN_140003980(8 - param_2[1]);
    *(char *)((longlong)param_2 + 5) = (char)iVar1;
  }
  return;
}

