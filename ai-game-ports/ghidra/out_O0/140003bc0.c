
void FUN_140003bc0(longlong param_1,char param_2)

{
  int iVar1;
  int local_c;
  
  if (param_2 == 'b') {
    FUN_1400039a0(param_1,2);
  }
  else if (param_2 < 'c') {
    if (param_2 == '+') {
      iVar1 = FUN_140003590(*(int *)(param_1 + 0x1e8) + 1,1,4);
      *(int *)(param_1 + 0x1e8) = iVar1;
    }
    else if (param_2 == '-') {
      iVar1 = FUN_140003590(*(int *)(param_1 + 0x1e8) + -1,1,4);
      *(int *)(param_1 + 0x1e8) = iVar1;
    }
  }
  *(uint *)(param_1 + 0x1e4) = *(int *)(param_1 + 0x1e4) + 1U & 0xf;
  for (local_c = 0; local_c < *(int *)(param_1 + 0x1e0); local_c = local_c + 1) {
    FUN_1400037a0(param_1,(short *)(((longlong)local_c + 0x30) * 8 + param_1));
  }
  *(int *)(param_1 + 0x1f8) = *(int *)(param_1 + 0x1f8) + 1;
  return;
}

