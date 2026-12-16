#ifdef _WIN32
__declspec(dllexport)
#endif
int fcstm_check_pointer_width(void) { return (int)sizeof(void *); }
