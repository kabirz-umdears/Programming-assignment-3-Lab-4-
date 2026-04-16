#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>

/*
 * Structure to represent each car
 * cid = car ID
 * arrival = arrival time
 * from = original direction
 * to = target direction
 */
typedef struct {
    int cid;
    float arrival;
    char from;
    char to;
} Car;

/*
 * We divide the intersection into 4 zones.
 * Each zone is protected by a mutex lock.
 * This prevents collisions.
 */
pthread_mutex_t zone[4];

/*
 * This function simulates time passing
 * (used for crossing the intersection)
 */
void spin(int seconds) {
    usleep(seconds * 1000000);
}

/*
 * This function determines which zones a car needs
 * depending on its movement (left, right, straight)
 */
void get_zones(Car *c, int *z, int *count) {
    *count = 0;

    // North (^)
    if (c->from == '^' && c->to == '^') { z[0]=0; z[1]=1; *count=2; } // straight
    else if (c->from == '^' && c->to == '<') { z[0]=0; z[1]=1; z[2]=2; *count=3; } // left
    else if (c->from == '^' && c->to == '>') { z[0]=0; *count=1; } // right

    // South (v)
    else if (c->from == 'v' && c->to == 'v') { z[0]=2; z[1]=3; *count=2; }
    else if (c->from == 'v' && c->to == '>') { z[0]=2; z[1]=3; z[2]=0; *count=3; }
    else if (c->from == 'v' && c->to == '<') { z[0]=2; *count=1; }

    // West (<)
    else if (c->from == '<' && c->to == '<') { z[0]=3; z[1]=0; *count=2; }
    else if (c->from == '<' && c->to == 'v') { z[0]=3; z[1]=0; z[2]=1; *count=3; }
    else if (c->from == '<' && c->to == '^') { z[0]=3; *count=1; }

    // East (>)
    else if (c->from == '>' && c->to == '>') { z[0]=1; z[1]=2; *count=2; }
    else if (c->from == '>' && c->to == '^') { z[0]=1; z[1]=2; z[2]=3; *count=3; }
    else if (c->from == '>' && c->to == 'v') { z[0]=1; *count=1; }
}

/*
 * This is the function executed by each thread (car)
 */
void* car_thread(void* arg) {
    Car* car = (Car*)arg;

    // Simulate arrival time
    usleep((useconds_t)(car->arrival * 1000000));

    // Print arrival message
    printf("Time %.1f: Car %d (%c %c) arriving\n",
           car->arrival, car->cid, car->from, car->to);
    fflush(stdout);

    // Stop at stop sign for 2 seconds
    usleep(2000000);

    int zones[3], count;

    // Determine which zones this car needs
    get_zones(car, zones, &count);

    /*
     * Sort zones before locking
     * This prevents deadlock by ensuring consistent lock order
     */
    for(int i=0;i<count-1;i++){
        for(int j=i+1;j<count;j++){
            if(zones[i] > zones[j]){
                int t = zones[i];
                zones[i] = zones[j];
                zones[j] = t;
            }
        }
    }

    // Lock required zones before entering intersection
    for(int i=0;i<count;i++){
        pthread_mutex_lock(&zone[zones[i]]);
    }

    // Print crossing message
    printf("Time %.1f: Car %d (%c %c) crossing\n",
           car->arrival + 2, car->cid, car->from, car->to);
    fflush(stdout);

    // Determine crossing time
    int time = 4;
    if (car->from == car->to) time = 4; // straight
    else if ((car->from=='^'&&car->to=='<')||(car->from=='v'&&car->to=='>')||
             (car->from=='<'&&car->to=='v')||(car->from=='>'&&car->to=='^'))
        time = 5; // left turn
    else time = 3; // right turn

    // Simulate crossing
    spin(time);

    // Print exit message
    printf("Time %.1f: Car %d (%c %c) exiting\n",
           car->arrival + 2 + time, car->cid, car->from, car->to);
    fflush(stdout);

    // Release locks after crossing
    for(int i=0;i<count;i++){
        pthread_mutex_unlock(&zone[zones[i]]);
    }

    return NULL;
}

/*
 * Main function
 * Creates threads for each car
 */
int main() {

    // Initialize mutex locks
    for(int i=0;i<4;i++)
        pthread_mutex_init(&zone[i], NULL);

    // Define cars (given input)
    Car cars[] = {
        {1,1.1,'^','^'},
        {2,2.2,'^','^'},
        {3,3.3,'^','<'},
        {4,4.4,'v','v'},
        {5,5.5,'v','>'},
        {6,6.6,'^','^'},
        {7,7.7,'>','^'},
        {8,8.8,'<','^'}
    };

    pthread_t threads[8];

    // Create threads
    for(int i=0;i<8;i++)
        pthread_create(&threads[i], NULL, car_thread, &cars[i]);

    // Wait for all threads to finish
    for(int i=0;i<8;i++)
        pthread_join(threads[i], NULL);

    return 0;
}