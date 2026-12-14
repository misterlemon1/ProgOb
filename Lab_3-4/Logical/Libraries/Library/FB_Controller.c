#include <bur/plctypes.h>
#ifdef __cplusplus
    extern "C"
    {
#endif
#include "Library.h"
#ifdef __cplusplus
    };
#endif

static REAL limit(REAL x, REAL m)
{
	if (x >  m) return  m;
	if (x < -m) return -m;
	return x;
}

void FB_Controller(struct FB_Controller* inst)
{
	REAL p, sum;

	p   = limit(inst->k_p * inst->in, inst->max_abs_value);
	sum = p + inst->integrator.out;
	inst->out = limit(sum, inst->max_abs_value);

	inst->integrator.in = inst->k_i * inst->in + inst->last_sum / inst->dt;
	inst->last_sum = inst->out - sum;
	FB_Integrator(&inst->integrator);
}
