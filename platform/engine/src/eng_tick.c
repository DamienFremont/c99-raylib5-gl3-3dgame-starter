#include "eng_tick.h"

#include <raylib.h>

static const int TICK_MAX_STEPS = 8;

//---------------------------------------------------------
// Module specific Functions Definition
//---------------------------------------------------------

TickState InitTick(int tickRateInHz)
{
    TickState state = {0};
    state.rateInHz = tickRateInHz;
    state.stepInSec = 1.0 / tickRateInHz;
    return state;
}

void StartTick(TickState *state)
{
    state->accumulator = 0.0;
}

int ConsumeTicks(TickState *state)
{
    state->accumulator += GetFrameTime();
    int steps = (int)(state->accumulator / state->stepInSec);
    state->accumulator -= steps * state->stepInSec;
    if (steps > TICK_MAX_STEPS)
        steps = TICK_MAX_STEPS;
    return steps;
}
