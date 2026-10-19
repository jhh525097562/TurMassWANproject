/******************************************************************************
 * @file     cm32m4xxr_def.h
 * @brief    CM32M4xxR generic types definition header file
 * @version  V1.00
 * @date     28. Jun 2020
 ******************************************************************************/

#ifndef __TK8620_DEF_H__
#define __TK8620_DEF_H__

#ifdef __cplusplus
extern "C" {
#endif

/** @addtogroup Exported_types
 * @{
 */

typedef enum {
    RESET = 0,
    SET   = !RESET
} flag_status_e,
    init_status_e;

typedef enum {
    DISABLE = 0,
    ENABLE  = !DISABLE /* !0 is '1' */
} fun_state_e;
#define IS_FUNCTIONAL_STATE(STATE) (((STATE) == DISABLE) || ((STATE) == ENABLE))

typedef enum {
    ERROR   = 0,
    SUCCESS = !ERROR
} err_status_e;

/**
 * @}
 */

/** @addtogroup Exported_macro
 * @{
 */
#define BIT(a)                              (1 << (a))

#define SET_BIT(REG, BIT)                   ((REG) |= (BIT))

#define CLEAR_BIT(REG, BIT)                 ((REG) &= ~(BIT))

#define READ_BIT(REG, BIT)                  ((REG) & (BIT))

#define CLEAR_REG(REG)                      ((REG) = (0x0))

#define WRITE_REG(REG, VAL)                 ((REG) = (VAL))

#define READ_REG(REG)                       ((REG))

#define MODIFY_REG(REG, CLEARMASK, SETMASK) WRITE_REG((REG), (((READ_REG(REG)) & (~(CLEARMASK))) | (SETMASK)))

#define POSITION_VAL(VAL)                   (__CLZ(__RBIT(VAL)))

/**
 * @}
 */

#ifdef __cplusplus
}
#endif
#endif /* __CM32M4xxR_DEF_H__ */
