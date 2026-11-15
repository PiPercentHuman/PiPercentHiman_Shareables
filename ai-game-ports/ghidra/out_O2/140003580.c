
void FUN_140003580(longlong param_1,uint param_2)

{
  uint uVar1;
  longlong lVar2;
  longlong lVar3;
  
  *(undefined8 *)(param_1 + 0x1e0) = 0;
  lVar3 = param_1 + 0x18;
  *(undefined4 *)(param_1 + 0x1e8) = 2;
  uVar1 = 1;
  if (param_2 != 0) {
    uVar1 = param_2;
  }
  *(undefined4 *)(param_1 + 0x1f8) = 0;
  *(undefined8 *)(param_1 + 0x1f0) = 0;
  do {
    lVar2 = lVar3 + -0x18;
    do {
      uVar1 = uVar1 * 0x19660d + 0x3c6ef35f;
      *(bool *)lVar2 = (uVar1 >> 8) * -0x45d1745d < 0x1745d175;
      lVar2 = lVar2 + 1;
    } while (lVar3 != lVar2);
    lVar3 = lVar3 + 0x18;
  } while (param_1 + 0x198 != lVar3);
  *(uint *)(param_1 + 0x1ec) = uVar1;
  *(undefined1 *)(param_1 + 0xa8) = 2;
  *(undefined1 *)(param_1 + 0xc0) = 2;
  *(undefined1 *)(param_1 + 0xd8) = 2;
  return;
}

