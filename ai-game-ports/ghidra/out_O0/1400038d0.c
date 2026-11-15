
void FUN_1400038d0(int param_1,char *param_2)

{
  char *local_res10;
  undefined1 local_208 [512];
  
  FUN_140003650((longlong)local_208,param_1);
  FUN_1400039a0((longlong)local_208,4);
  local_res10 = param_2;
  while (*local_res10 != '\0') {
    FUN_140003bc0((longlong)local_208,*local_res10);
    local_res10 = local_res10 + 1;
  }
  FUN_1400034c0((longlong)local_208);
  return;
}

