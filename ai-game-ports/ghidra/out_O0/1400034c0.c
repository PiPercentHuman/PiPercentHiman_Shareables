
uint FUN_1400034c0(longlong param_1)

{
  int local_10;
  uint local_c;
  
  local_c = 0x811c9dc5;
  for (local_10 = 0; local_10 < *(int *)(param_1 + 0x1e0); local_10 = local_10 + 1) {
    local_c = ((uint)*(byte *)(param_1 + 6 + ((longlong)local_10 + 0x30) * 8) ^
              ((uint)*(ushort *)(param_1 + 2 + ((longlong)local_10 + 0x30) * 8) ^
              (*(ushort *)(param_1 + ((longlong)local_10 + 0x30) * 8) ^ local_c) * 0x1000193) *
              0x1000193) * 0x1000193;
  }
  return *(uint *)(param_1 + 0x1f8) ^
         (*(uint *)(param_1 + 500) ^ (*(uint *)(param_1 + 0x1f0) ^ local_c) * 0x1000193) * 0x1000193
  ;
}

