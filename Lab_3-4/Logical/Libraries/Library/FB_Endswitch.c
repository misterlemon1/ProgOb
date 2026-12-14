#include <bur/plctypes.h>
#ifdef __cplusplus
    extern "C"
    {
#endif
#include "Library.h"
#ifdef __cplusplus
    };
#endif

void FB_Endswitch(struct FB_Endswitch* inst)
{
	inst->neg_reached = (inst->in <= inst->neg_value);
	inst->pos_reached = (inst->in >= inst->pos_value);
}
