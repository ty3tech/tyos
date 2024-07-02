



/*======== SYS CONFIGS ========*/



#ifndef CFG_SYS_UPDATE_INTERVAL_MS
/* [CFG_SYS_UPDATE_INTERVAL_MS] */
# define CFG_SYS_UPDATE_INTERVAL_MS 10
#endif

#ifndef CFG_SYS_SYSTICK_ENABLED
/* [CFG_SYS_SYSTICK_ENABLED] */
# define CFG_SYS_SYSTICK_ENABLED 0
#endif

#ifndef CFG_SYS_SYSCOMM_ENABLED
/* [CFG_SYS_SYSCOMM_ENABLED] */
# define CFG_SYS_SYSCOMM_ENABLED 1
#endif



/*======== USR CONFIGS ========*/

#ifndef CFG_USR_IMPL_HASHTABLE
/* [CFG_USR_IMPL_HASHTABLE] */
/* hashtable implementation */
/* default: ht */
# define CFG_USR_IMPL_HASHTABLE ht
#endif

#ifndef CFG_USR_IMPL_HASHTABLE_INC
/* [CFG_USR_IMPL_HASHTABLE_INC] */
/* hashtable implementation header */
/* default: t3/lib/ht/ht.h */
# define CFG_USR_IMPL_HASHTABLE_INC "t3/lib/ht/ht.h"
#endif

#ifndef CFG_USR_IMPL_HASHTABLE_KEY_STRATEGY
/* [CFG_USR_IMPL_HASHTABLE_KEY_STRATEGY] */
# define CFG_USR_IMPL_HASHTABLE_KEY_STRATEGY
#endif

#ifndef CFG_USR_THREADING_ENABLED
/* [CFG_USR_THREADING_ENABLED] */
# define CFG_USR_THREADING_ENABLED 0
#endif

#ifndef CFG_USR_ACTORS_ENABLED
/* [CFG_USR_ACTORS_ENABLED] */
# define CFG_USR_ACTORS_ENABLED 1
#endif

#ifndef CFG_USR_PRINT_FRAME_ALLOCS
/* [CFG_USR_PRINT_FRAME_ALLOCS] */
# define CFG_USR_PRINT_FRAME_ALLOCS 1
#endif

