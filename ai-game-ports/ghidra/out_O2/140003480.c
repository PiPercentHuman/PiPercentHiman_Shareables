
uint FUN_140003480(longlong param_1)

{
  uint uVar1;
  longlong lVar2;
  longlong lVar3;
  
  if ((int)*(uint *)(param_1 + 0x1e0) < 1) {
    uVar1 = 0x811c9dc5;
  }
  else {
    uVar1 = 0x811c9dc5;
    lVar2 = param_1;
    do {
      lVar3 = lVar2 + 8;
      uVar1 = ((uint)*(byte *)(lVar2 + 0x186) ^
              ((uint)*(ushort *)(lVar2 + 0x182) ^ (uVar1 ^ *(ushort *)(lVar2 + 0x180)) * 0x1000193)
              * 0x1000193) * 0x1000193;
      lVar2 = lVar3;
    } while (param_1 + (ulonglong)*(uint *)(param_1 + 0x1e0) * 8 != lVar3);
  }
  return ((uVar1 ^ *(uint *)(param_1 + 0x1f0)) * 0x1000193 ^ *(uint *)(param_1 + 500)) * 0x1000193 ^
         *(uint *)(param_1 + 0x1f8);
}

