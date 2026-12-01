/**
 * @file exercise-2.cpp
 * @author Faroch Mehri (faroch.mehri@yh.se)
 * @brief Using 3 processes (A parent and 2 children) every second print “1-2-3” ten times to the terminal.
 *        The parent prints “1-” and a child prints “2-” and the other child prints “3\n”.
 *        Ensure that the printed numbers are in order and the shared resources are protected.
 *
 *        To build and run: g++ exercise-3.cpp -lpthread -lrt -o exercise-3 && ./exercise-3
 *
 * @version 0.1
 * @date 2023-11-04
 *
 * @copyright Copyright (c) 2023
 *
 */

#include <unistd.h>
#include <iostream>
#include <pthread.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <sys/types.h>

constexpr int ONE{1};
constexpr int TWO{2};
constexpr int THREE{3};
constexpr int ITERATIONS{10};
constexpr int CHILDREN_NUM{2};

struct number_t
{
    int value;
    pthread_cond_t cv;
    pthread_mutex_t mtx;
};

static number_t *number{nullptr};

static void print_number(int num)
{
    for (int i{0}; i < ITERATIONS; i++)
    {
        pthread_mutex_lock(&number->mtx);
        while (number->value != num)
        {
            pthread_cond_wait(&number->cv, &number->mtx);
        }

        if (number->value == TWO)
        {
            std::cout << "2-" << std::flush;
            number->value = THREE;
        }
        else
        {
            std::cout << "3" << std::endl;
            number->value = ONE;
        }

        pthread_cond_broadcast(&number->cv);
        pthread_mutex_unlock(&number->mtx);
    }
}

int main(void)
{
    number = (number_t *)mmap(nullptr, sizeof(number_t), PROT_READ | PROT_WRITE, MAP_ANONYMOUS | MAP_SHARED, 0, 0);

    if (number == MAP_FAILED)
    {
        std::cout << "Failed to map the shared memory segment." << std::endl;
        std::exit(EXIT_FAILURE);
    }

    number->value = ONE;

    pthread_condattr_t cvattr;
    pthread_mutexattr_t mtxattr;

    pthread_mutexattr_init(&mtxattr);
    pthread_mutexattr_setpshared(&mtxattr, PTHREAD_PROCESS_SHARED);
    pthread_mutex_init(&number->mtx, &mtxattr);
    pthread_mutexattr_destroy(&mtxattr);

    pthread_condattr_init(&cvattr);
    pthread_condattr_setpshared(&cvattr, PTHREAD_PROCESS_SHARED);
    pthread_cond_init(&number->cv, &cvattr);
    pthread_condattr_destroy(&cvattr);

    int count{0};

    // Fork the child processes
    for (int i{0}; i < CHILDREN_NUM; i++)
    {
        count++;

        pid_t pid = fork();

        if (pid == -1)
        {
            count--;
            std::cout << "Failed to fork a child process." << std::endl;
        }
        else if (pid == 0) /* Child process */
        {
            print_number(count + ONE);
            std::exit(EXIT_SUCCESS);
        }
    }

    for (int i{0}; i < ITERATIONS; i++)
    {
        sleep(1);

        pthread_mutex_lock(&number->mtx);
        while (number->value != ONE)
        {
            pthread_cond_wait(&number->cv, &number->mtx);
        }

        std::cout << "1-" << std::flush;
        number->value = TWO;

        pthread_cond_broadcast(&number->cv);
        pthread_mutex_unlock(&number->mtx);
    }

    // Wait for child processes to finish
    for (int i{0}; i < count; i++)
    {
        int status;
        pid_t pid = wait(&status); // Wait for the child processes to finish
        std::cout << "Child PID: " << pid << ", Exit Code: " << WEXITSTATUS(status) << std::endl;
    }

    pthread_cond_destroy(&number->cv);
    pthread_mutex_destroy(&number->mtx);

    (void)munmap(number, sizeof(number_t));

    return 0;
}
