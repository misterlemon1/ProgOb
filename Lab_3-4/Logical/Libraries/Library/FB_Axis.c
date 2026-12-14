#include <bur/plctypes.h>
#ifdef __cplusplus
    extern "C"
    {
#endif
#include "Library.h"
#ifdef __cplusplus
    };
#endif

#define AXIS_U_MAX      24.0f
#define AXIS_UNITS_REV  2996.0f
#define AXIS_INCR_REV   24.0f
#define AXIS_T_FILTER   0.05f

void FB_Axis(struct FB_Axis* inst)
{
	INT  delta;
	REAL raw, u;

	delta = (INT)(inst->counter - inst->last_counter);
	inst->last_counter = inst->counter;

	raw = (REAL)delta * (AXIS_UNITS_REV / AXIS_INCR_REV) / inst->dt;
	inst->speed += (raw - inst->speed) * inst->dt / (AXIS_T_FILTER + inst->dt);

	u = inst->u;
	if (u >  AXIS_U_MAX) u =  AXIS_U_MAX;
	if (u < -AXIS_U_MAX) u = -AXIS_U_MAX;
	inst->pwm_value = (INT)(u / AXIS_U_MAX * 32767.0f);
}
