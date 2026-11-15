
void FUN_1400039f0(longlong param_1,int param_2)

{
  int iVar1;
  int iVar2;
  uint uVar3;
  uint uVar4;
  ulonglong uVar5;
  uint uVar6;
  longlong lVar7;
  uint uVar8;
  uint uVar9;
  
  if (param_2 < 1) {
    return;
  }
  iVar1 = *(int *)(param_1 + 0x1e0);
  uVar5 = (ulonglong)iVar1;
  lVar7 = param_1 + uVar5 * 8;
  do {
    if (0xb < (int)uVar5) {
      return;
    }
    uVar6 = (int)uVar5 + 1;
    uVar5 = (ulonglong)uVar6;
    iVar2 = *(int *)(param_1 + 0x1ec);
    *(uint *)(param_1 + 0x1e0) = uVar6;
    *(undefined1 *)(lVar7 + 0x184) = 0xff;
    uVar3 = iVar2 * 0x19660d + 0x3c6ef35f;
    uVar4 = uVar3 * 0x19660d + 0x3c6ef35f;
    uVar9 = 0x17 - (uVar3 >> 8 & 3);
    *(short *)(lVar7 + 0x180) = (short)uVar9;
    uVar8 = uVar4 >> 8 & 0xf;
    uVar3 = uVar4 * 0x19660d + 0x3c6ef35f;
    *(short *)(lVar7 + 0x182) = (short)uVar8;
    *(uint *)(param_1 + 0x1ec) = uVar3;
    *(undefined2 *)(lVar7 + 0x186) = 1;
    *(char *)(lVar7 + 0x185) = (char)(uVar3 >> 8) + (char)(uVar3 / 0x300) * -3 + -1;
    *(undefined1 *)(param_1 + (ulonglong)uVar8 * 0x18 + (ulonglong)(uVar9 & 0xffff)) = 0;
    lVar7 = lVar7 + 8;
  } while (uVar6 != param_2 + iVar1);
  return;
}

