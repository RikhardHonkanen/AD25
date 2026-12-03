/*
 * Copyright 2016-2026 NXP
 * All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

/**
 * @file    main.c
 * @brief   Application entry point.
 */
#include "board.h"
#include "clock_config.h"
#include "fsl_debug_console.h"
#include "peripherals.h"
#include "pin_mux.h"
#include <stdio.h>

#include "FreeRTOS.h"
#include "task.h"

#define INTERVAL 1000U
#define TASK_STACK_SIZE configMINIMAL_STACK_SIZE + 256 // Leave room for printf.

TaskHandle_t xTask1 = NULL;
TaskHandle_t xTask2 = NULL;
TaskHandle_t xTask3 = NULL;

static void print_one(void *param);
static void print_two(void *param);
static void print_three(void *param);
static void print_error(const char *msg);

int main(void)
{
    /* Init board hardware. */
    BOARD_InitBootPins();
    BOARD_InitBootClocks();
    BOARD_InitDebugConsole();
    BOARD_InitBootPeripherals();
    if (pdPASS !=
        xTaskCreate(print_three, "print_3", TASK_STACK_SIZE, NULL, tskIDLE_PRIORITY, &xTask3))
    {
        print_error("Failed to create task 3.");
    }

    if (pdPASS !=
        xTaskCreate(print_two, "print_2", TASK_STACK_SIZE, NULL, tskIDLE_PRIORITY, &xTask2))
    {
        print_error("Failed to create task 2.");
    }

    if (pdPASS != xTaskCreate(print_one, "print_1", TASK_STACK_SIZE, NULL, tskIDLE_PRIORITY, &xTask1))
    {
        print_error("Failed to create task 1.");
    }

    xTaskNotifyGive(xTask1);
    vTaskStartScheduler();

    // If scheduler fails to start, this will be reached.
    print_error("Failed to start scheduler.");

    return 0;
}

static void print_one(void *param)
{
    (void)param;

    while (1)
    {
        // Wait 1 second before starting a 1-2-3 cycle.
        vTaskDelay(pdMS_TO_TICKS(INTERVAL));

        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
        printf("1-");
        xTaskNotifyGive(xTask2);
    }
}

static void print_two(void *param)
{
    (void)param;

    while (1)
    {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
        printf("2-");
        xTaskNotifyGive(xTask3);
    }
}

static void print_three(void *param)
{
    (void)param;

    while (1)
    {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
        printf("3\r\n");
        xTaskNotifyGive(xTask1);
    }
}

static void print_error(const char *msg)
{
    while (1)
    {
        printf("%s\r\n", msg);
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
