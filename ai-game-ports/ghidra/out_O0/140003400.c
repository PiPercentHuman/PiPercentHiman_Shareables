
undefined8 FUN_140003400(longlong param_1,int param_2,int param_3)

{
  undefined8 uVar1;
  int local_c;
  
  if (*(int *)(param_1 + 0x1e4) < 8) {
    local_c = *(int *)(param_1 + 0x1e4);
  }
  else {
    local_c = 0xf - *(int *)(param_1 + 0x1e4);
  }
  local_c = local_c * 2;
  if ((*(int *)(param_1 + 0x1e4) % 4) * 3 + 6 < param_2) {
    uVar1 = 0;
  }
  else if ((param_3 < local_c - *(int *)(param_1 + 0x1e8)) ||
          (local_c + *(int *)(param_1 + 0x1e8) < param_3)) {
    uVar1 = 0;
  }
  else {
    uVar1 = 1;
  }
  return uVar1;
}

