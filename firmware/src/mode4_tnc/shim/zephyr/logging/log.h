#pragma once
#define LOG_MODULE_REGISTER(name, level) static const int log_module_##name = 0
#define LOG_LEVEL_INF 3
#define LOG_LEVEL_DBG 4
#define LOG_INF(...) ((void)0)
#define LOG_DBG(...) ((void)0)
#define LOG_WRN(...) ((void)0)
#define LOG_ERR(...) ((void)0)
