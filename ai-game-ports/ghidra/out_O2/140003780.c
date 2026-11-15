
uint FUN_140003780(uint param_1,char *param_2)

{
  bool bVar1;
  uint uVar2;
  uint uVar3;
  undefined1 *puVar4;
  char cVar5;
  uint uVar6;
  ulonglong uVar7;
  undefined1 *puVar8;
  uint uVar9;
  uint uVar10;
  uint uVar11;
  undefined1 local_238 [480];
  uint local_58;
  uint local_4c;
  uint local_48;
  uint local_44;
  uint local_40;
  
  puVar4 = local_238;
  FUN_140003580((longlong)puVar4,param_1);
  uVar7 = (ulonglong)(int)local_58;
  uVar10 = local_58 + 4;
  bVar1 = false;
  puVar8 = local_238 + uVar7 * 8;
  uVar2 = local_4c;
  do {
    uVar11 = (uint)uVar7;
    if (0xb < (int)uVar11) {
      if (!bVar1) goto LAB_1400038a6;
      cVar5 = *param_2;
      local_58 = uVar11;
      local_4c = uVar2;
      if (cVar5 != '\0') goto LAB_140003898;
      goto LAB_1400038be;
    }
    uVar11 = uVar11 + 1;
    uVar7 = (ulonglong)uVar11;
    puVar8[0x184] = 0xff;
    *(undefined2 *)(puVar8 + 0x186) = 1;
    uVar2 = uVar2 * 0x19660d + 0x3c6ef35f;
    uVar3 = uVar2 * 0x19660d + 0x3c6ef35f;
    uVar9 = 0x17 - (uVar2 >> 8 & 3);
    *(short *)(puVar8 + 0x180) = (short)uVar9;
    uVar6 = uVar3 >> 8 & 0xf;
    uVar2 = uVar3 * 0x19660d + 0x3c6ef35f;
    *(short *)(puVar8 + 0x182) = (short)uVar6;
    puVar8[0x185] = (char)(uVar2 >> 8) + (char)(uVar2 / 0x300) * -3 + -1;
    local_238[(ulonglong)(uVar9 & 0xffff) + (ulonglong)uVar6 * 0x18] = 0;
    bVar1 = true;
    puVar8 = puVar8 + 8;
  } while (uVar11 != uVar10);
  local_58 = uVar11;
  local_4c = uVar2;
LAB_1400038a6:
  for (; cVar5 = *param_2, cVar5 != '\0'; param_2 = param_2 + 1) {
LAB_140003898:
    FUN_140003c00((longlong)local_238,cVar5);
  }
  uVar11 = local_58;
  if ((int)local_58 < 1) {
    uVar2 = 0x811c9dc5;
  }
  else {
LAB_1400038be:
    uVar2 = 0x811c9dc5;
    do {
      puVar8 = puVar4 + 8;
      uVar2 = (((*(ushort *)(puVar4 + 0x180) ^ uVar2) * 0x1000193 ^
               (uint)*(ushort *)(puVar4 + 0x182)) * 0x1000193 ^ (uint)(byte)puVar4[0x186]) *
              0x1000193;
      puVar4 = puVar8;
    } while (puVar8 != local_238 + (longlong)(int)uVar11 * 8);
  }
  return ((uVar2 ^ local_48) * 0x1000193 ^ local_44) * 0x1000193 ^ local_40;
}

