#include <stdint.h>

/* Configuration constants for sensor processing */
#define NUM_SAMPLES         8
#define SENSOR_THRESHOLD    50
#define GAIN_FACTOR         2
#define OFFSET_VALUE        10

/* Global sensor arrays and result counters
 * volatile prevents -O2 optimization */
volatile int32_t sensorData[NUM_SAMPLES] = {25, 60, 45, 80, 15, 95, 50, 70};
volatile int32_t processedData[NUM_SAMPLES] = {0};
volatile int32_t exceedCount = 0;
volatile int32_t totalProcessedSum = 0;

/* Process each sensor sample: apply arithmetic scaling and threshold check */
__attribute__((noinline))
static void ProcessSensorSamples(volatile const int32_t *inputArr,
                                 volatile int32_t *outputArr,
                                 int32_t count,
                                 int32_t threshold)
{
    /* Initialize local accumulators */
    int32_t localExceed = 0;
    int32_t localSum = 0;

    /* Iterate through all sensor samples */
    for (int32_t i = 0; i < count; i++)
    {
        /* Read sample and apply linear scaling */
        int32_t rawVal = inputArr[i];
        int32_t scaledVal = (rawVal * GAIN_FACTOR) + OFFSET_VALUE; // Arithmetic operations

        /* Check threshold and store processed output */
        if (rawVal > threshold)
        {
            localExceed++;
            outputArr[i] = scaledVal - threshold; // Store adjusted excess value
        }
        else
        {
            outputArr[i] = scaledVal;
        }

        /* Accumulate processed output sum */
        localSum += outputArr[i];
    }

    /* Commit final counts to global variables */
    exceedCount = localExceed;
    totalProcessedSum = localSum;
}

int main(void)
{
    ProcessSensorSamples(sensorData, processedData, NUM_SAMPLES, SENSOR_THRESHOLD);

    return 0;
}
