/*
 * Simple multithreading test: thread products some numbers
 * See Silberschatz et al., p. 161
 *
 * Note: to compile this, add the flag -pthread to your gcc call.
 */

#include <stdio.h>
#include <pthread.h>
#include <stdlib.h>
#include <unistd.h>

int product = 1; // data which the threads will share
void *threadFunction(void *param); // the thread function

#define CNT_UPPER 100000
#define NUM_THREADS 6

#define DO_LOCK

pthread_mutex_t mutex;

int main(int argc, char**argv)
{
    product = 1;

    int id[NUM_THREADS] = {0};
    pthread_t tid[NUM_THREADS]; //thread ID

    pthread_mutex_init (&mutex, NULL);

    unsigned int t = 0;

    for(t = 0; t < NUM_THREADS; t++)
    {
    	//create the thread, which will cause threadFunction() to run. 
        id[t] = t;
    	pthread_create(&(tid[t]), 0, threadFunction, &(id[t])); 
        printf("Thread %d created\n", id[t]);
    }

    for(t = 0; t < NUM_THREADS; t++)
    {
    	pthread_join(tid[t], NULL);
        printf("Thread %d terminated\n", id[t]);
    }

    printf("Final result is %d\n", product);

    return 0;
}

void *threadFunction(void *param)
{
    const int id = *((int*)param);
    
    while(1)
    {
	 #ifdef DO_LOCK
         pthread_mutex_lock(&mutex);
         #endif

	 if(product > CNT_UPPER)
         {
             #ifdef DO_LOCK
             pthread_mutex_unlock(&mutex);
             #endif

             break;
         }
	 
	 printf("Thread %d: before: %d, ", id, product);
	 product = product*2;
         printf("after = %d\n", product);
	
         #ifdef DO_LOCK
	 pthread_mutex_unlock(&mutex);

         // Sleep a bit to yield for next thread
         usleep(10e3);
         #endif
    } 

    
    pthread_exit(0);
    
}


