#include <ctype.h>
#include <limits.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include <signal.h>
#include <errno.h>

#include <sys/time.h>
#include <sys/types.h>
#include <sys/wait.h>

#include <getopt.h>

#include "find_min_max.h"
#include "utils.h"

volatile sig_atomic_t timeout_expired = 0;

void alarm_handler(int sig){
  (void) sig;
  timeout_expired = 1; // сообщение о том что время вышло 
}

int main(int argc, char **argv) {
  int seed = -1;
  int array_size = -1;
  int pnum = -1;
  bool with_files = false;

  int timeout = 0;
  
  // получение параметров из консоли 
  while (true) {

    static struct option options[] = {{"seed", required_argument, 0, 0},
                                      {"array_size", required_argument, 0, 0},
                                      {"pnum", required_argument, 0, 0},
                                      {"by_files", no_argument, 0, 'f'},
                                      {"timeout",required_argument,0,0},
                                      {0, 0, 0, 0}};

    int option_index = 0;
    int c = getopt_long(argc, argv, "f", options, &option_index);

    if (c == -1) break;

    switch (c) {
      case 0:
        switch (option_index) {
          case 0:
            seed = atoi(optarg);
            // your code here
            // error handling
            break;
          case 1:
            array_size = atoi(optarg);
            // your code here
            // error handling
            break;
          case 2:
            pnum = atoi(optarg);
            // your code here
            // error handling
            break;
          case 3:
            with_files = true;
            break;
          
          case 4:
            timeout =atoi(optarg);
            break;

          default:
            printf("Index %d is out of options\n", option_index);
        }
        break;
      case 'f':
        with_files = true;
        break;

      case '?':
        break;

      default:
        printf("getopt returned character code 0%o?\n", c);
    }
  }

  if (optind < argc) {
    printf("Has at least one no option argument\n");
    return 1;
  }

  if (seed == -1 || array_size == -1 || pnum == -1) {
    printf("Usage: %s --seed \"num\" --array_size \"num\" --pnum \"num\" \n",argv[0]);
    return 1;
  }

  int *array = malloc(sizeof(int) * array_size);
  GenerateArray(array, array_size, seed);

  int active_child_processes = 0;
  
  pid_t child_pids[pnum]; // нужно знать pid чтобы отправить сигнал 

  int pipes[pnum][2];
  
  // Процесс	  Чтение	    Запись
  //   0	    pipes[0][0]	pipes[0][1]
  //   1	    pipes[1][0]	pipes[1][1]
  //   2	    pipes[2][0]	pipes[2][1]

  for (int i = 0; i < pnum; i++) { // инициализируем трубы дочерних процессов
    pipe(pipes[i]);
  }

  struct timeval start_time;
  gettimeofday(&start_time, NULL);
  
  if (timeout > 0){ //  через какое то время мы отправим родителю сигнал о том что время вышло 
    signal(SIGALRM, alarm_handler); 
    alarm(timeout);
  }

  for (int i = 0; i < pnum; i++) { // перебор дочерних процессов для записи
    pid_t child_pid = fork();

    if (child_pid >= 0) { // дочерняя ветка 
      // successful fork
  
      active_child_processes += 1; // добавляем родительский процесс

      if (child_pid == 0) {
        // child process

        // parallel somehow
        unsigned int begin = (unsigned int)((long long)i * array_size/pnum); // разделяем массив на pnum частей для каждого ребёнка
        unsigned int end = (unsigned int)((long long)(i+1) * array_size/pnum);

        struct MinMax result = GetMinMax(array, begin, end); // результат для конкретнго процесса
        if (with_files) {
          // use files here
          char filename[100];
          sprintf(filename, "result_%d.txt",i); // создаем файл
          FILE *file = fopen(filename,"w"); // это файл для записи 
          fprintf(file,"%d %d\n",result.min,result.max); // записали результат 
          fclose(file);


        } else {
          // use pipe here
          for (int j = 0; j < pnum; j++) { // мы работаем с i-ым ребёнком и остальные трубы нам не нужны , нужна только запись 
            close(pipes[j][0]);            
            if (j != i) close(pipes[j][1]); 
          }
          write(pipes[i][1],&result,sizeof(result)); // записываем MinMax в канал pipes[i][1] (канал записи) 
        }
        return 0;
      }
    
      
    } else { // родительская ветка
      printf("Fork failed!\n");
      return 1;
    }
    child_pids[i]=child_pid;
  }

  while (active_child_processes > 0 && !timeout_expired) {
    int status; // информация о завершеении 
    pid_t finished = waitpid(
      -1, // любой дочерний процесс
      &status,
      timeout > 0 ? WNOHANG : 0
    );

    if (finished>0){ //  какой то дочерний процесс завершился 
      active_child_processes-=1;
      for(int i=0;i<pnum;i++ ){
        if(child_pids[i] == finished){
          child_pids[i] = 0;
          break;
        }
      }
    } else if( finished==0){
      usleep(10000); // пока дети работают родитель отдыхает

    } else if(errno != EINTR){ // получили sigalrm цикл завершился 
      perror("waitpid"); 
      break;
    }

    // // your code here
    // wait(NULL); // блокируем родителя пока ребёнок не пришел 
    // active_child_processes -= 1;
  }

  // проверка тайм аута
  if (timeout_expired && active_child_processes > 0){
    printf("timeout");
    for(int i=0;i<pnum;i++){
      if(child_pids[i]>0){
        kill(child_pids[i],SIGKILL);
      }
    }
    for(int i =0;i<pnum;i++){
      if(child_pids[i]>0)
        while (waitpid(child_pids[i],NULL,0) == -1 && errno == EINTR) {}
    }
    // закрытие каналов
    if(!with_files){
      for(int i=0;i<pnum;i++){
        close(pipes[i][0]);
        close(pipes[i][1]);

      }
    };
    // удаление временных файлов 
    if(with_files){
      for(int i = 0;i<pnum;i++){
        char filename[100];
        sprintf(filename,"result_%d.txt",i);
        remove(filename);
      }
    }
    free(array);
    return 124;
  }

  struct MinMax min_max;
  min_max.min = INT_MAX;
  min_max.max = INT_MIN;

  for (int i = 0; i < pnum; i++) { // перебор дочерних процессов для чтения
    int min = INT_MAX;
    int max = INT_MIN;

    if (with_files) {
      // read from files
      char filename[100];
      sprintf(filename, "result_%d.txt",i);
      FILE *file = fopen(filename, "r");
      fscanf(file, "%d %d",&min,&max);
      fclose(file);
      remove(filename);

    } else {
      // read from pipes
      struct MinMax result;
      close(pipes[i][1]); // закрываем каналы записи
      read(pipes[i][0],&result,sizeof(result)); // читамаем каналы чтения
      close(pipes[i][0]); // закрываем каналы чтения
      min = result.min;
      max = result.max;
       
    }

    if (min < min_max.min) min_max.min = min;
    if (max > min_max.max) min_max.max = max;
  }


  struct timeval finish_time;
  // фиксируем время 
  gettimeofday(&finish_time, NULL);

  double elapsed_time = (finish_time.tv_sec - start_time.tv_sec) * 1000.0;
  elapsed_time += (finish_time.tv_usec - start_time.tv_usec) / 1000.0;

  free(array);

  printf("Min: %d\n", min_max.min);
  printf("Max: %d\n", min_max.max);
  printf("Elapsed time: %fms\n", elapsed_time);
  fflush(NULL);
  return 0;
}
