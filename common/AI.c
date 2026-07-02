#include "AI.h"
#include "LSM6DSO.h"
#include "Com_debug.h"
#include <stdio.h>

enum neai_state neai_status;
uint8_t similarity = 0;
float input_signal[NEAI_INPUT_SIGNAL_LENGTH * NEAI_INPUT_AXIS_NUMBER];

static uint16_t ai_learn_count = 0;
static bool     ai_learn_done  = false;

void AI_Init(bool is_learning)
{
  neai_status = neai_anomalydetection_init(is_learning);
  if (neai_status != NEAI_OK)
  {
      printf("NanoEdge AI Init Failed! Code: %d\r\n", neai_status);
      Error_Handler();
  }
  printf("NanoEdge AI Init Success!\r\n");
}


bool AI_Learn_Step(void)
{
    if (ai_learn_done) return true;

    if (ai_learn_count == 0)
    {
        Safe_Printf("=========================================\r\n");
        Safe_Printf("Starting On-board Learning...\r\n");
        Safe_Printf("Please ensure the motor is running NORMALLY!\r\n");
        Safe_Printf("=========================================\r\n");
    }

    uint16_t n = AccelBlock.frame_count;
        if (n >= NEAI_INPUT_SIGNAL_LENGTH)
        {
            static bool learning_min_done_printed = false;
            uint16_t start_idx = n - NEAI_INPUT_SIGNAL_LENGTH;

            for (uint16_t i = 0; i < NEAI_INPUT_SIGNAL_LENGTH; i++)
            {
                input_signal[i] = AccelBlock.ax[start_idx + i];
                input_signal[NEAI_INPUT_SIGNAL_LENGTH + i] = AccelBlock.ay[start_idx + i];
                input_signal[NEAI_INPUT_SIGNAL_LENGTH * 2 + i] = AccelBlock.az[start_idx + i];
            }

            neai_status = neai_anomalydetection_learn(input_signal);

            if (!learning_min_done_printed && neai_status == NEAI_LEARNING_DONE) {
                learning_min_done_printed = true;
                Safe_Printf("Minimum learning iterations reached! (Count: %d)\r\n", ai_learn_count);
            }

            if (neai_status == NEAI_ERROR) {
                Safe_Printf("[ERROR] Learning failed at count=%d\r\n", ai_learn_count);
                return false;
            }

            ai_learn_count++;

            if (ai_learn_count >= 512)
            {
                ai_learn_done = true;
                Safe_Printf("Learning Phase Finished! Entering detection mode...\r\n");
            }
        }
        return ai_learn_done;
}

bool AI_Is_Learning_Done(void)
{
    return ai_learn_done;
}

uint16_t AI_Get_Learn_Count(void)
{
    return ai_learn_count;
}


int AI_Detect(bool *anomaly)
{
    *anomaly = false;

    if (AccelBlock.frame_count >= NEAI_INPUT_SIGNAL_LENGTH)
    {
        uint16_t start_idx = AccelBlock.frame_count - NEAI_INPUT_SIGNAL_LENGTH;

        for (uint16_t i = 0; i < NEAI_INPUT_SIGNAL_LENGTH; i++)
        {
            input_signal[i] = AccelBlock.ax[start_idx + i];
            input_signal[NEAI_INPUT_SIGNAL_LENGTH + i] = AccelBlock.ay[start_idx + i];
            input_signal[NEAI_INPUT_SIGNAL_LENGTH * 2 + i] = AccelBlock.az[start_idx + i];
        }

        neai_status = neai_anomalydetection_detect(input_signal, &similarity);

        if (neai_status == NEAI_OK)
        {
            *anomaly = (similarity < 80) ? true : false;
             
            return similarity;
        }
    }
    return -1;
}



