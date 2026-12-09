#pragma once

//---------------------------------------------------------
// Types and Structures Definition
//---------------------------------------------------------

static int TIME_1_SECOND = 1 * 1000;

typedef struct TickState
{
    int rateInHz;
    double stepInSec;
    double accumulator;
} TickState;

//---------------------------------------------------------
// Module Functions Declaration
//---------------------------------------------------------

TickState InitTick(int tickRateInHz);
void StartTick(TickState *state);
int ConsumeTicks(TickState *state);
