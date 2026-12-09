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

#include <cstdlib>
#include <cstring>
#include <iostream>
#include <mqueue.h>
#include <random>
#include <semaphore.h>
#include <stdio.h>
#include <string>
#include <sys/mman.h>
#include <sys/wait.h>
#include <unistd.h>

constexpr int STORE_CAPACITY{8};
constexpr int PRODUCTS{4};

constexpr int MIN_DELAY{500000U};
constexpr int MAX_DELAY{2000000U};

constexpr int CONSUMERS{4};
constexpr int MAX_NAME_LENGTH{256};
const char *const QUEUE_NAME{"/mymq"};

struct ProductMessage
{
    uint32_t price;
    uint64_t id;
    char name[MAX_NAME_LENGTH];
};

class Product
{
    uint32_t price;
    std::string name;
    uint64_t id;

  public:
    Product(uint32_t _price = 0, const char *_name = "", uint64_t _id = 0)
        : price{_price}, name{_name}, id{_id}
    {
    }

    uint32_t get_price(void) { return price; }
    const char *get_name(void) { return name.c_str(); }
    uint64_t get_id(void) { return id; }

    ~Product() = default;
};

class Store
{
    mqd_t mq;

  public:
    Store()
    {
        mq_attr attr{0}; // Set up message queue attributes
        attr.mq_maxmsg = STORE_CAPACITY;
        attr.mq_msgsize = sizeof(ProductMessage);
        mq = mq_open(QUEUE_NAME, O_RDWR | O_CREAT, 0666, &attr); // Open the message queue
        if (mq == -1)
        {
            perror("Failed to open the queue");
            std::exit(EXIT_FAILURE);
        }
    }

    Store(const Store &) = delete;            // Uncopyable
    Store &operator=(const Store &) = delete; // Unassignable

    bool push(Product &product)
    {
        bool success{true};
        ProductMessage message{};

        message.price = product.get_price();
        message.id = product.get_id();

        std::strncpy(message.name, product.get_name(), MAX_NAME_LENGTH - 1);

        if (mq_send(mq, reinterpret_cast<const char *>(&message), sizeof(message), 0) == -1)
        {
            perror("Failed to produce a product");
            success = false;
        }

        return success;
    }

    Product pop(void)
    {
        ProductMessage message{};

        ssize_t bytes_received =
            mq_receive(mq, reinterpret_cast<char *>(&message), sizeof(message), nullptr);

        if (bytes_received == -1)
        {
            perror("Failed to retrieve a product");
            return Product{};
        }

        return Product{message.price, message.name, message.id};
    }

    void clean_up(void)
    {
        mq_close(mq);          // Close the message queue
        mq_unlink(QUEUE_NAME); // Remove the message queue
    }

    ~Store() = default;
};

class Semaphore
{
    sem_t *sem;

  public:
    Semaphore()
    {
        sem = static_cast<sem_t *>(mmap(nullptr, sizeof(sem_t), PROT_READ | PROT_WRITE,
                                        MAP_SHARED | MAP_ANONYMOUS, -1, 0));

        if (sem == MAP_FAILED)
        {
            perror("Semaphore mmap failed");
            std::exit(EXIT_FAILURE);
        }

        if (sem_init(sem, 1, 1) == -1)
        {
            perror("Semaphore initialization failed");
            munmap(sem, sizeof(sem_t));
            std::exit(EXIT_FAILURE);
        }
    }

    Semaphore(const Semaphore &) = delete;            // Uncopyable
    Semaphore &operator=(const Semaphore &) = delete; // Unassignable

    void wait(void)
    {
        if (sem_wait(sem) == -1)
        {
            perror("Semaphore wait failed");
        }
    }

    void post(void)
    {
        if (sem_post(sem) == -1)
        {
            perror("Semaphore post failed");
        }
    }

    void clean_up(void)
    {
        sem_destroy(sem);
        munmap(sem, sizeof(sem_t));
    }

    ~Semaphore() = default;
};

static void producer(void *param)
{
    static uint64_t current_id{0};
    Store *store = static_cast<Store *>(param);

    while (1)
    {
        int product_number = rand() % PRODUCTS + 1;

        if (product_number == 1)
        {
            Product product{14000U, "iPhone 14 Pro Max", ++current_id};
            store->push(product);
        }
        else if (product_number == 2)
        {
            Product product{12000U, "Samsung Galaxy S23 5G", ++current_id};
            store->push(product);
        }
        else if (product_number == 3)
        {
            Product product{7000U, "Apple Watch S9 45mm GPS+CEL", ++current_id};
            store->push(product);
        }
        else if (product_number == 4)
        {
            Product product{6000U, "Samsung Galaxy Watch5 Pro 45mm LTE", ++current_id};
            store->push(product);
        }
        else
        {
            printf("Invalid product!\r\n");
        }

        int delay = rand() % (MAX_DELAY - MIN_DELAY) + MIN_DELAY;
        usleep(delay);
    }
}

struct ConsumerParams
{
    int consumer_id;
    Store *store;
    Semaphore *consumer_sem;
};

static void consumer(ConsumerParams *params)
{
    int consumer_id = params->consumer_id;
    Store *store_ptr = params->store;
    Semaphore *consumer_sem_ptr = params->consumer_sem;

    while (1)
    {
        Product product = store_ptr->pop();

        consumer_sem_ptr->wait();
        printf("========================= Consumer %u ========================\r\nId: %lu "
               "\r\nPrice: %u SEK\r\nName: %s \r\n\r\n",
               consumer_id, product.get_id(), product.get_price(), product.get_name());
        consumer_sem_ptr->post();

        int delay = rand() % (MAX_DELAY - MIN_DELAY) + MIN_DELAY;
        usleep(delay);
    }
}

int main(void)
{
    // Create the semaphore
    Semaphore consumer_sem;

    // Create the queue
    mq_unlink(QUEUE_NAME);
    Store store;

    // Create the producer task
    pid_t producer_pid = fork();
    if (producer_pid == -1)
    {
        printf("Failed to create the producer task\n");
        return EXIT_FAILURE;
    }
    if (producer_pid == 0)
    {
        producer(&store);
    }

    // Create the consumer tasks
    ConsumerParams params[CONSUMERS];

    for (int i = 0; i < CONSUMERS; i++)
    {
        pid_t consumer_pid = fork();
        if (consumer_pid == -1)
        {
            printf("Failed to create consumer task %d\n", i + 1);
            return EXIT_FAILURE;
        }
        if (consumer_pid == 0)
        {
            params[i] = {i + 1, &store, &consumer_sem};
            consumer(&params[i]);
        }
    }

    // Clean up
    for (int i = 0; i < CONSUMERS + 1; i++)
    {
        int status;
        pid_t pid = wait(&status); // Wait for all processes (including producer) to finish
        printf("PID: %d, Exit Code: %d\n", pid, WEXITSTATUS(status));
    }

    consumer_sem.clean_up();
    store.clean_up();
    mq_unlink(QUEUE_NAME);

    return 0;
}
