#include <stdio.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <sys/wait.h>
#include <unistd.h>
#include <sys/types.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>

int p[2];
int dupin;
int plpid=0, xpp=0, bpid=0, xbp=0;

//Abrupt exit by ctrl C
void sigint_handler(int sig){

    if(plpid){
        kill(plpid, SIGUSR2);
        waitpid(xpp, NULL, 0);
    }

    if(bpid){
        kill(bpid, SIGUSR2);
        waitpid(xbp, NULL, 0);
    }

    exit(0);
}

//reads ludo.txt and stores in shared memory
void read_ludo(int *mb){
    FILE *fp = fopen("ludo.txt", "r");
    if (!fp) {
        perror("fopen ludo.txt");
        exit(1);
    }

    int start, end;
    char type[2];

    while (fscanf(fp, "%1s %d %d", type, &start, &end) == 3) {
        mb[start] = end - start;  
    
    }
    fclose(fp);
}

//initiate mp
void init_mp(int *mp, int n){
    for(int i=0; i<n; i++){
        mp[i] = 0;
    }
    mp[n] = n;

}

//function to read from pipe p
int read_from_pipe(int fd) {
    char buf[32];
    if (read(fd, buf, 32) > 0) {
        return atoi(buf);
    }
    return -1;
}

int main(int argc, char *argv[]){
    
    int n = (argc < 2) ? 4 : atoi(argv[1]); //default no of players is 4

    signal(SIGINT, sigint_handler); //register ^C handler

    if (pipe(p) == -1) {
        perror("Pipe error 1\n");
        exit(1);
    }

    key_t keyb = ftok("/", 65); //generate key for mp

    int old_sid_b = shmget(keyb, 0, 0);
    if(old_sid_b != -1) shmctl(old_sid_b, IPC_RMID, NULL); //detach old memory if exists

    int boardid = shmget(keyb, 101*sizeof(int), 0600 | IPC_CREAT | IPC_EXCL);

    if (boardid < 0) {
        perror("shmget coord board failed\n");
        exit(1); 
    }

    int *mb = (int *)shmat(boardid, 0, 0);

    key_t keyp = ftok("/", 66); //generate key for mp

    int old_sid_p = shmget(keyp, 0, 0);
    if(old_sid_p != -1) shmctl(old_sid_p, IPC_RMID, NULL);  //detach old memory if exists

    int playerid = shmget(keyp, (n+1)*sizeof(int), 0600 | IPC_CREAT | IPC_EXCL);

    if (playerid < 0) {
        perror("shmget player failed\n");
        exit(1); 
    }

    int *mp = (int *)shmat(playerid, 0, 0);
    
    read_ludo(mb);
    init_mp(mp, n);

    char narg[32];
    char pfdarg[32];
    char brdarg[32];

    sprintf(narg, "%d", n);
    sprintf(pfdarg, "%d", p[1]);

    //create xpp and xbp
    xbp = fork();
    if(xbp == 0){
        execlp("xterm", "xterm", "-T", "Board", "-fa", "Monospace", "-fs", "9", "-geometry", "100x32+1000+10", "-bg",
            "#000033", "-fg", "white", "-e", "./board", narg, pfdarg, NULL);
    }

    bpid = read_from_pipe(p[0]);
    sprintf(brdarg, "%d", bpid);

    xpp = fork();
    if(xpp == 0){
        execlp("xterm", "xterm", "-T", "Players", "-fa", "Monospace", "-fs", "9", "-geometry", "100x32+150+10", "-bg",
            "#000033", "-fg", "white", "-e", "./players", narg, pfdarg, brdarg, NULL);
    }

    int ack;

    //read acknowledgement from pipe once print_board is done
    ack = read_from_pipe(p[0]);
    plpid = read_from_pipe(p[0]);

    char nxt[8];
    int autoplay = 0;
    int delay = 0;
    char input[64];

    printf("Press n for next move, a delay_ms for autoplay, q for quit: \n");
    fflush(stdout);

    while(1){

        if(!autoplay){
            
            fgets(input, sizeof(input), stdin);

            if(input[0] == 'q'){
                break;
            }
            else if(input[0] == 'a'){
                // Check if user provided a delay, otherwise keep default 0
                if(sscanf(input, "a %d", &delay) >= 1){
                    printf("Autoplaying with delay %.3f (Now press ^C to quit)\n", (float)delay/1000);
                    autoplay = 1;
                }
                else {
                    delay = 0;
                    printf("Autoplaying with delay %.3f (Now press ^C to quit)\n", (float)delay/1000);
                    autoplay = 1;
                }
            }
            else if(input[0] == 'n'){
                //move forward in the loop if n
            }
            else{
                //continue on invalid input
                continue; 
            }
        }
        else{
            if(delay > 0){
                usleep(delay*1000);
            }
        }

        kill(plpid, SIGUSR1); //communication flow starts
        ack = read_from_pipe(p[0]); //communication flow ends with recieval of acknowledgement from p

        if(mp[n] == 0){
            printf("\nAll players finished! Game Over.\n");
            printf("Press q to exit: ");

            do{
                scanf("%s", input);
            }while(strncmp(input, "q", 1));

            break;
        }
    }

    kill(plpid, SIGUSR2);
    waitpid(xpp, NULL, 0);
    kill(bpid, SIGUSR2);
    waitpid(xbp, NULL, 0);

    shmdt(mb);
    shmdt(mp);
    shmctl(playerid, IPC_RMID, 0);
    shmctl(boardid, IPC_RMID, 0);
}