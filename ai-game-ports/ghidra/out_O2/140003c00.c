
void FUN_140003c00(longlong param_1,char param_2)

{
  char cVar1;
  ulonglong uVar2;
  uint uVar3;
  ulonglong uVar4;
  short *psVar5;
  int iVar6;
  
  if (param_2 == '-') {
    *(int *)(param_1 + 0x1e8) = *(int *)(param_1 + 0x1e8) + -1;
  }
  else {
    if (param_2 == 'b') {
      FUN_1400039f0(param_1,2);
      goto LAB_140003c27;
    }
    if (param_2 != '+') goto LAB_140003c27;
    *(int *)(param_1 + 0x1e8) = *(int *)(param_1 + 0x1e8) + 1;
  }
  iVar6 = *(int *)(param_1 + 0x1e8);
  if (4 < iVar6) {
    iVar6 = 4;
  }
  if (iVar6 < 1) {
    iVar6 = 1;
  }
  *(int *)(param_1 + 0x1e8) = iVar6;
LAB_140003c27:
  *(uint *)(param_1 + 0x1e4) = *(int *)(param_1 + 0x1e4) + 1U & 0xf;
  if (0 < *(int *)(param_1 + 0x1e0)) {
    psVar5 = (short *)(param_1 + 0x180);
    iVar6 = 0;
    do {
      while ((char)psVar5[3] == '\0') {
LAB_140003c80:
        iVar6 = iVar6 + 1;
        psVar5 = psVar5 + 4;
        if (*(int *)(param_1 + 0x1e0) <= iVar6) goto LAB_140003d2f;
      }
      FUN_140003b00(param_1,psVar5);
      uVar3 = (int)*psVar5 + (int)(char)psVar5[2];
      uVar4 = (ulonglong)uVar3;
      if (0x17 < (int)uVar3) {
        uVar4 = 0x17;
      }
      if ((int)uVar4 < 0) {
        uVar4 = 0;
      }
      uVar3 = (int)psVar5[1] + (int)*(char *)((longlong)psVar5 + 5);
      uVar2 = (ulonglong)uVar3;
      *psVar5 = (short)uVar4;
      if (0xf < (int)uVar3) {
        uVar2 = 0xf;
      }
      if ((int)uVar2 < 0) {
        uVar2 = 0;
      }
      psVar5[1] = (short)uVar2;
      cVar1 = *(char *)(param_1 + uVar2 * 0x18 + uVar4);
      if (cVar1 != '\x01') {
        if (cVar1 == '\x02') {
          psVar5[3] = 0x100;
          *(int *)(param_1 + 0x1f0) = *(int *)(param_1 + 0x1f0) + 1;
        }
        goto LAB_140003c80;
      }
      *(undefined1 *)(psVar5 + 3) = 0;
      iVar6 = iVar6 + 1;
      psVar5 = psVar5 + 4;
      *(int *)(param_1 + 500) = *(int *)(param_1 + 500) + 1;
    } while (iVar6 < *(int *)(param_1 + 0x1e0));
  }
LAB_140003d2f:
  *(int *)(param_1 + 0x1f8) = *(int *)(param_1 + 0x1f8) + 1;
  return;
}

