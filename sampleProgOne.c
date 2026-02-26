#include <stdio.h> 
#include <stdlib.h> 
#include <unistd.h> 
#include <sys/types.h> 
#include <sys/wait.h> 
#include <sys/ipc.h> 
#include <sys/shm.h> 
#include <sys/stat.h> 
#include <sys/sem.h>

#define SIZE 16 
 
int main(int argc, char *argv[]) { 
   int status; 
   long int i, loop, temp, *sharedMemoryPointer; 
   int sharedMemoryID; 
   pid_t pid; 
   int semId;
   struct sembuf acquire_op = {0, -1, SEM_UNDO}; 
   struct sembuf release_op = {0, 1, SEM_UNDO};  
   loop = 100000; 
 
   sharedMemoryID = shmget(IPC_PRIVATE, SIZE, IPC_CREAT|S_IRUSR|S_IWUSR); // creates shared mem
   if(sharedMemoryID < 0) { 
      perror ("Unable to obtain shared memory\n"); 
      exit (1); 
   } 
   semId = semget(IPC_PRIVATE, 1, IPC_CREAT|00600);
   if (semId == -1) {
      perror("Unable to get semaphore\n");
      exit(1);
   }
   sharedMemoryPointer = shmat(sharedMemoryID, 0, 0); 
   if(sharedMemoryPointer == (void*) -1) { 
      perror ("Unable to attach\n"); 
      exit (1); 
   } 
   if (semctl(semId, 0, SETVAL, 1) == -1) {
      perror("Unable to initilize semaphore\n");
      exit(1);
   } 

   sharedMemoryPointer[0] = 0; 
   sharedMemoryPointer[1] = 1; 
 
 
   pid = fork(); 
   if(pid < 0){ 
     printf("Fork failed\n"); 
   } 
    
   if(pid == 0) { // Child:  
      for(i=0; i<loop; i++) { 
          // swap the contents of sharedMemoryPointer[0] and sharedMemoryPointer[1] 
          if (semop(semId, &acquire_op, 1) == -1) {
            perror("semop acquier failed\n");
            exit(1);
         }
          temp = sharedMemoryPointer[0];
          sharedMemoryPointer[0] = sharedMemoryPointer[1];
          sharedMemoryPointer[1] = temp;
          if (semop(semId, &release_op, 1) == -1) {
            perror("semop release failed\n");
            exit(1);
         }
      } 
      if(shmdt(sharedMemoryPointer) < 0) { 
         perror ("Unable to detach\n"); 
         exit (1); 
      }
      // printf("%li\t%li\n", sharedMemoryPointer[0], sharedMemoryPointer[1]);
      exit(0); 
   } 
   else {
      wait(&status); 
     for(i=0; i<loop; i++) { 
       // swap the contents of sharedMemoryPointer[1] and sharedMemoryPointer[0] 
       if (semop(semId, &acquire_op, 1) == -1) {
            perror("semop acquier failed\n");
            exit(1);
         } 
         temp = sharedMemoryPointer[1];
         sharedMemoryPointer[1] = sharedMemoryPointer[0];
         sharedMemoryPointer[0] = temp;
         if (semop(semId, &release_op, 1) == -1) {
            perror("semop failed\n");
            exit(1);
         }
     } 
 
      printf("Values: %li\t%li\n", sharedMemoryPointer[0], sharedMemoryPointer[1]); 
   
      if(shmdt(sharedMemoryPointer) < 0) { 
         perror ("Unable to detach\n"); 
         exit (1); 
      } 
      if(shmctl(sharedMemoryID, IPC_RMID, 0) < 0) { 
         perror ("Unable to deallocate\n"); 
         exit(1); 
      } 
      if (semctl(semId, 0, IPC_RMID) == -1) {
         perror("Unable to deallocate semophore\n");
         exit(1);
      }
   }
    return 0; 
}
