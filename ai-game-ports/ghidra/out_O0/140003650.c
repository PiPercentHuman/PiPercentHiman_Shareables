
void FUN_140003650(longlong param_1,int param_2)

{
  uint uVar1;
  int local_10;
  int local_c;
  
  if (param_2 == 0) {
    param_2 = 1;
  }
  *(int *)(param_1 + 0x1ec) = param_2;
  *(undefined4 *)(param_1 + 0x1e0) = 0;
  *(undefined4 *)(param_1 + 0x1e4) = 0;
  *(undefined4 *)(param_1 + 0x1e8) = 2;
  *(undefined4 *)(param_1 + 0x1f8) = 0;
  *(undefined4 *)(param_1 + 500) = *(undefined4 *)(param_1 + 0x1f8);
  *(undefined4 *)(param_1 + 0x1f0) = *(undefined4 *)(param_1 + 500);
  for (local_10 = 0; local_10 < 0x10; local_10 = local_10 + 1) {
    for (local_c = 0; local_c < 0x18; local_c = local_c + 1) {
      uVar1 = FUN_140003950((uint *)(param_1 + 0x1ec));
      *(bool *)((longlong)local_10 * 0x18 + param_1 + (longlong)local_c) = uVar1 % 0xb == 0;
    }
  }
  for (local_10 = 7; local_10 < 10; local_10 = local_10 + 1) {
    *(undefined1 *)((longlong)local_10 * 0x18 + param_1) = 2;
  }
  return;
}

