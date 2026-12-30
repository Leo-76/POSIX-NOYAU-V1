/* fils : un producteur et trois consommateurs, un verrou et deux conditions (pthread) */
#include <pthread.h>
#include <stdio.h>

enum { PLACES = 4, OBJETS = 100, CONSOMMATEURS = 3 };

static int file[PLACES], tete, nombre;
static pthread_mutex_t verrou = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t pas_vide = PTHREAD_COND_INITIALIZER, pas_pleine = PTHREAD_COND_INITIALIZER;

static void depose(int v)
{
    pthread_mutex_lock(&verrou);
    while (nombre == PLACES) pthread_cond_wait(&pas_pleine, &verrou);
    file[(tete + nombre++) % PLACES] = v;
    pthread_cond_signal(&pas_vide);
    pthread_mutex_unlock(&verrou);
}

static int retire(void)
{
    pthread_mutex_lock(&verrou);
    while (!nombre) pthread_cond_wait(&pas_vide, &verrou);
    int v = file[tete];
    tete = (tete + 1) % PLACES;
    nombre--;
    pthread_cond_signal(&pas_pleine);
    pthread_mutex_unlock(&verrou);
    return v;
}

static void *consomme(void *arg)
{
    long *somme = arg;
    int v;
    while ((v = retire())) *somme += v;         /* 0 : fin */
    return NULL;
}

int main(void)
{
    pthread_t f[CONSOMMATEURS];
    long somme[CONSOMMATEURS] = { 0 }, total = 0;
    for (int i = 0; i < CONSOMMATEURS; i++)
        if (pthread_create(&f[i], NULL, consomme, &somme[i])) { fprintf(stderr, "pthread_create\n"); return 1; }
    for (int i = 1; i <= OBJETS; i++) depose(i);
    for (int i = 0; i < CONSOMMATEURS; i++) depose(0);
    for (int i = 0; i < CONSOMMATEURS; i++) {
        pthread_join(f[i], NULL);
        total += somme[i];
    }
    printf("somme = %ld\n", total);
    return total != OBJETS * (OBJETS + 1L) / 2;
}
