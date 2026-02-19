/**
 * @file rtos_logf.h
 * @brief RTOS Logging Infrastructure.
 * @author Philipp Schilk, 2023
 */
#ifndef RTOS_LOGF_H_
#define RTOS_LOGF_H_

// #### Available Logging Levels ###############################################

#define LOG_LEVEL_DBG 0x01
#define LOG_LEVEL_INF 0x02
#define LOG_LEVEL_WRN 0x03
#define LOG_LEVEL_ERR 0x04
#define LOG_LEVEL_OFF 0x05

// #### Function ###############################################################

/**
 * @brief Logging function.
 *
 * @param level logging level. Must be LOG_LEVEL_x where x is DBG,INF,WRN, or ERR.
 * @param fmt printf-style format string, followed by variables to insert.
 * @return 0 on success, non-zero otherwise.
 */
int rtos_logf(unsigned int level, char *fmt, ...);

// TODO Part 2: Implement the following wrapper macros that call rtos_logf()
//              with a specific log level.
#define LOGF_DBG(...) rtos_logf(LOG_LEVEL_DBG, __VA_ARGS__)
#define LOGF_INF(...) rtos_logf(LOG_LEVEL_INF, __VA_ARGS__)
#define LOGF_WRN(...) rtos_logf(LOG_LEVEL_WRN, __VA_ARGS__)
#define LOGF_ERR(...) rtos_logf(LOG_LEVEL_ERR, __VA_ARGS__)

/**
 * @brief Initialize the logging system.
 *
 * @return 0 on success, non-zero otherwise.
 */
int rtos_logf_init(void);

#endif /* RTOS_LOGF_H_ */
