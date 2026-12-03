/**
 * @file main.c
 * @author Rikhard Honkanen
 * @brief Adv ESD Exam
 *
 * @version 0.1
 * @date 2026-12-01
 *
 * @copyright Copyright (c) 2026
 *
 */

#include <stdio.h>
#include <iostream>
#include <cstdlib>
#include <random>
#include "board.h"
#include "pin_mux.h"
#include "peripherals.h"
#include "clock_config.h"
#include "fsl_debug_console.h"

// FreeRTOS kernel includes
#include "FreeRTOS.h"
#include "queue.h"
#include "task.h"
#include "semphr.h"

constexpr int STORE_CAPACITY{8};
constexpr int PRODUCTS{4};

constexpr int MIN_DELAY{300};
constexpr int MAX_DELAY{1000};
constexpr int TASK_STACK_SIZE{256};
constexpr int CONSUMER_PRIORITY{tskIDLE_PRIORITY + 1};
constexpr int PRODUCER_PRIORITY{tskIDLE_PRIORITY + 2};

constexpr int CONSUMERS{4};

static SemaphoreHandle_t consumer_sem;
static uint32_t current_id{1};

class Product {
	uint32_t price;
	const char *name;
    uint32_t id;
public:
    Product(uint32_t _price = 0, const char * _name = "") : price{_price}, name{_name}, id{current_id++} {}

    uint32_t get_price(void)
	{
		return price;
	}

    const char *get_name(void)
	{
		return name;
	}

    uint32_t get_id(void)
	{
		return id;
	}

    ~Product() = default;
};

class Store {
	QueueHandle_t store = xQueueCreate(STORE_CAPACITY, sizeof(Product));
public:
	Store() = default;

    bool push(Product product)
	{
    	bool success = true;

		if (pdPASS != xQueueSend(store, &product, portMAX_DELAY))
		{
			success = false;
			printf("Failed to produce a product\r\n");
		}

		return success;
	}

    Product pop(void)
	{
		Product product;

		if (pdPASS != xQueueReceive(store, &product, portMAX_DELAY))
		{
			printf("Failed to retrieve a product\r\n");
		}

		return product;
	}

    ~Store() = default;
};

// Create the queue
static Store store = Store();

static void producer(void *param)
{
    (void)param;

    while (1)
    {
    	int product_number = rand() % PRODUCTS + 1;

    	if (product_number == 1)
		{
			Product product{14000U, "iPhone 14 Pro Max"};
			store.push(product);
		}
		else if (product_number == 2)
		{
			Product product{12000U, "Samsung Galaxy S23 5G"};
			store.push(product);
		}
		else if (product_number == 3)
		{
			Product product{7000U, "Apple Watch S9 45mm GPS+CEL"};
			store.push(product);
		}
		else if (product_number == 4)
		{
			Product product{6000U, "Samsung Galaxy Watch5 Pro 45mm LTE"};
			store.push(product);
		}
		else
		{
			printf("Invalid product!\r\n");
		}

        int delay = rand() % (MAX_DELAY - MIN_DELAY) + MIN_DELAY;
        vTaskDelay(pdMS_TO_TICKS(delay));
    }
}

static void consumer(void *param)
{
//	(void)param;
	int consumer_number = (int)param;

    while (1)
    {
    	int delay = rand() % (MAX_DELAY - MIN_DELAY) + MIN_DELAY;
    	assert(pdTRUE == xSemaphoreTake(consumer_sem, portMAX_DELAY));
    	Product product = store.pop();

    	printf("========================= Consumer %u ========================\r\nId: %lu \r\nPrice: %lu SEK\r\nName: %s \r\n\r\n", consumer_number, product.get_id(), product.get_price(), product.get_name());
		assert(pdTRUE == xSemaphoreGive(consumer_sem));

        vTaskDelay(pdMS_TO_TICKS(delay));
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

int main(void)
{
    BOARD_InitBootPins();
    BOARD_InitBootClocks();
    BOARD_InitDebugConsole();
    BOARD_InitBootPeripherals();

    consumer_sem = xSemaphoreCreateMutex();

    // Create the producer task
    if (pdPASS != xTaskCreate(producer, "Producer", TASK_STACK_SIZE, nullptr, PRODUCER_PRIORITY, nullptr))
    {
        print_error("Failed to create the producer task");
    }

    // Create the consumer task
    for (int i = 1; i <= CONSUMERS; i++)
    {
		if (pdPASS != xTaskCreate(consumer, "Consumer", TASK_STACK_SIZE, (void *)i, CONSUMER_PRIORITY, nullptr))
		{
			print_error("Failed to create the consumer task");
		}
    }

    vTaskStartScheduler();

    // If all is well, the scheduler is now running, and the following line will never be reached.
    print_error("Failed to start the scheduler.\r\n");

    return 0;
}
