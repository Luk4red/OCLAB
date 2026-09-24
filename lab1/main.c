#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#define count_event 10

typedef struct{
    int id;
    char *text;
} Event;

pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t cond = PTHREAD_COND_INITIALIZER;
int flag = 0;
int stop = 0;
Event *data = NULL; 

void *provider(void *arg){
    (void)arg;
    for(int i = 1; i<=count_event; i++){
        sleep(1);
        Event *e = malloc(sizeof(Event));
        e->id = i;
        e->text = malloc(32);
        snprintf(e->text, 32, "event %d", i);

        pthread_mutex_lock(&mutex);
        while(flag){
            pthread_cond_wait(&cond, &mutex);
        }
        data = e;
        flag = 1;
        printf("provider: event %d send\n", e->id);
        fflush(stdout);
        pthread_cond_signal(&cond);
        pthread_mutex_unlock(&mutex);
    }
    pthread_mutex_lock(&mutex);
    stop = 1;
    pthread_cond_broadcast(&cond);
    pthread_mutex_unlock(&mutex);

    return NULL;
}

void *consumer(void *arg){
    (void)arg;
    while(1){
        pthread_mutex_lock(&mutex);
        while(!flag && !stop)
            pthread_cond_wait(&cond, &mutex);
        if(!flag){
            pthread_mutex_unlock(&mutex);
            break;
        }
        Event *e = data;
        data = NULL;
        flag = 0;
        printf("consumer: event %d received %s\n", e->id, e->text);
        fflush(stdout);

        pthread_cond_signal(&cond);
        pthread_mutex_unlock(&mutex);
        free(e->text);
        free(e);
    }
    return NULL;
}

int main(){
    pthread_t a,b;
    
    pthread_create(&a, NULL, provider, NULL);
    pthread_create(&b, NULL, consumer, NULL);

    pthread_join(a, NULL);
    pthread_join(b, NULL);

    pthread_mutex_destroy(&mutex);
    pthread_cond_destroy(&cond);

    return 0;
}
