
void FUN_1400039a0(longlong param_1,int param_2)

{
  int iVar1;
  uint uVar2;
  short *psVar3;
  int local_c;
  
  local_c = 0;
  while ((local_c < param_2 && (*(int *)(param_1 + 0x1e0) < 0xc))) {
    iVar1 = *(int *)(param_1 + 0x1e0);
    *(int *)(param_1 + 0x1e0) = iVar1 + 1;
    psVar3 = (short *)(param_1 + ((longlong)iVar1 + 0x30) * 8);
    uVar2 = FUN_140003950((uint *)(param_1 + 0x1ec));
    *psVar3 = 0x17 - ((ushort)uVar2 & 3);
    uVar2 = FUN_140003950((uint *)(param_1 + 0x1ec));
    psVar3[1] = (ushort)uVar2 & 0xf;
    *(undefined1 *)(psVar3 + 2) = 0xff;
    uVar2 = FUN_140003950((uint *)(param_1 + 0x1ec));
    *(char *)((longlong)psVar3 + 5) = (char)uVar2 + (char)(uVar2 / 3) * -3 + -1;
    *(undefined1 *)(psVar3 + 3) = 1;
    *(undefined1 *)((longlong)psVar3 + 7) = 0;
    *(undefined1 *)((longlong)(int)psVar3[1] * 0x18 + param_1 + (longlong)(int)*psVar3) = 0;
    local_c = local_c + 1;
  }
  return;
}

