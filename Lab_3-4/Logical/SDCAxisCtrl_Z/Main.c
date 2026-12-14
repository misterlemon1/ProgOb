#include <bur/plctypes.h>
#include <string.h>

#ifdef _DEFAULT_INCLUDES
#include <AsDefault.h>
#endif

void increase_counters(void);

#define MOTOR_SIGN     -1.0f
#define ENC_SIGN       1

#define CYCLE_T        0.002f
#define U_MAX          24.0f
#define V_MAX          6500.0f
#define UNITS_REV      2996.0f
#define INCR_REV       24.0f
#define T_M            0.05f
#define T_ZH           0.1f
#define PWM_PERIOD_US  50
#define SIM_END        20000.0f
#define SPEED_TF       0.03f

static REAL speed_f;

#define ST_OFF         0
#define ST_AUTO        1
#define ST_MANUAL      2

void _INIT ProgramInit(void)
{
	AxisZ_HW.EncIf1_Typ = ncSDC_ENC16;
	AxisZ_HW.DiDoIf_Typ = ncSDC_DIDO;
	AxisZ_HW.DrvIf_Typ  = ncSDC_DRVSERVO16;

	strcpy((char*)AxisZ_HW.EncIf1_Name, "AxisZ_EncIf");
	strcpy((char*)AxisZ_HW.DrvIf_Name,  "AxisZ_DrvIf");
	strcpy((char*)AxisZ_HW.DiDoIf_Name, "AxisZ_DiDoIf");

	AxisZ_EncIf.iEncOK         = 1;
	AxisZ_DrvIf.iDrvOK         = 1;
	AxisZ_DrvIf.iStatusEnable  = 1;
	AxisZ_DiDoIf.iDriveReady   = 1;

	axis_Z.dt            = CYCLE_T;
	axis_Z.u             = 0.0f;
	axis_Z.speed         = 0.0f;
	axis_Z.last_counter  = axis_Z.counter;
	axis_Z.reset_counter = 0;

	fb_controller.dt             = CYCLE_T;
	fb_controller.integrator.dt  = CYCLE_T;
	fb_controller.integrator.out = 0.0f;
	fb_controller.integrator.state = 0.0f;
	fb_controller.last_sum       = 0.0f;
	fb_controller.sum            = 0.0f;
	fb_controller.max_abs_value  = U_MAX;
	fb_controller.k_p            = (U_MAX / V_MAX) * T_M / T_ZH;
	fb_controller.k_i            = (U_MAX / V_MAX) / T_ZH;

	fb_endswitch.neg_value = -SIM_END;
	fb_endswitch.pos_value =  SIM_END;

	pwm_period   = PWM_PERIOD_US;
	speed_f      = 0.0f;

	state        = ST_OFF;
	sim_speed    = 0.0f;
	sim_counts   = 0.0f;
}

void _CYCLIC ProgramCyclic(void)
{
	increase_counters();

	AxisZ_EncIf.iActPos     = (INT)(ENC_SIGN * axis_Z.counter);
	AxisZ_DiDoIf.iNegHwEnd  = axis_Z.endswitch_a_reached;
	AxisZ_DiDoIf.iPosHwEnd  = axis_Z.endswitch_b_reached;

	speed_f += (axis_Z.speed - speed_f) * CYCLE_T / (SPEED_TF + CYCLE_T);

	if (!coil_powered)
		state = ST_OFF;
	else if (manual_mode)
		state = ST_MANUAL;
	else
		state = ST_AUTO;

	switch (state)
	{
		case ST_AUTO:
			v_set = (REAL)AxisZ_DrvIf.oSetPos;
			if (v_set < min_task && v_set > -min_task)
				v_set = 0.0f;
			else
				v_set = v_set * V_MAX / 32767.0f;
			break;

		case ST_MANUAL:
			v_set = 0.0f;
			if (btn_forward && !btn_backward && !axis_Z.endswitch_b_reached)
				v_set = manual_speed;
			else if (btn_backward && !btn_forward && !axis_Z.endswitch_a_reached)
				v_set = -manual_speed;
			break;

		default:
			v_set = 0.0f;
			break;
	}

	if (v_set >  V_MAX) v_set =  V_MAX;
	if (v_set < -V_MAX) v_set = -V_MAX;

	if (state == ST_OFF || v_set == 0.0f)
	{
		fb_controller.integrator.out = 0.0f;
		fb_controller.integrator.state = 0.0f;
		fb_controller.last_sum       = 0.0f;
		fb_controller.sum            = 0.0f;
		fb_controller.out              = 0.0f;
	}
	else
	{
		fb_controller.in = v_set - ENC_SIGN * speed_f;
		FB_Controller(&fb_controller);
	}

	axis_Z.u = MOTOR_SIGN * fb_controller.out;
	FB_Axis(&axis_Z);

	coil_pwm_value = coil_powered ? 32767 : 0;
}

void increase_counters(void)
{
	AxisZ_EncIf.iLifeCnt++;
	AxisZ_DiDoIf.iLifeCntDriveEnable++;
	AxisZ_DiDoIf.iLifeCntDriveReady++;
	AxisZ_DiDoIf.iLifeCntNegHwEnd++;
	AxisZ_DiDoIf.iLifeCntPosHwEnd++;
	AxisZ_DiDoIf.iLifeCntReference++;
	AxisZ_DrvIf.iLifeCnt++;
	AxisZ_EncIf.iActTime = (INT)AsIOTimeCyclicStart();
}

void _EXIT ProgramExit(void)
{
	axis_Z.pwm_value = 0;
	coil_pwm_value   = 0;
}
