#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <signal.h>

#define MAX_S 26
#define MAX_N 101

#define TRANSITION 1
#define QUIT 2
#define EOI 3
#define ERROR 4

int n, s;
int p[MAX_N][2];
int dupin, dupout;

int final[MAX_N];          //is_final array

//You have to press enter twice for empty input

void sigint_handler(int sig){

    dup2(dupout, 1);

    printf("\n +++ Coordinator going to terminate all state processes\n");
    fflush(stdout);

    int cmd = QUIT;
    for(int i=0; i<n; i++){

        dup2(p[i][1], 1);

        printf("%d\n", cmd); //Terminate all child processes
        fflush(stdout);

        wait(NULL);
    }

    dup2(dupout, 1);

    printf(" +++ Coordinator: Terminating Itself\n\n"); 
    fflush(stdout);

    exit(0);
}

void state_loop(int state, int is_final, int transitions[]){

    int cmd; // TRANSITION / QUIT / EOI

    while(1){

        dup2(p[state][0], 0); 
        if(scanf("%d", &cmd) <= 0) break; //listen TRANSITION/ QUIT/ EOI command from its own pipe

        if(cmd == QUIT){
            dup2(dupout, 1);

            printf(" +++ State %d going to quit\n", state); //Print message and exit
            fflush(stdout);

            exit(0);
        }
        else if(cmd == ERROR){
            continue; 
        }
        else if(cmd == TRANSITION){

            dup2(p[n][1], 1);       //change the pipe to Pc

            printf("%d\n", state);  //ask PC to send next character
            fflush(stdout);

            dup2(p[state][0], 0);   //listen into its own pipe again

            char sym_buf[10];
            scanf("%s", sym_buf); //Get the symbol in symbol buffer

            if(strcmp(sym_buf, "EOI") == 0){

                dup2(dupout, 1);
                printf("%d", state); 

                if(is_final) printf(" ACCEPT\n\n"); //if EOI and final_state then ACCEPT
                else printf(" REJECT\n\n");         //else REJECT
                fflush(stdout);

                dup2(p[n][1], 1);

                printf("1\n");          //print state
                fflush(stdout);

            }
            else{
                char symbol = sym_buf[0];
                int char_idx = symbol - 'a';

                if(char_idx < 0 || char_idx >= s){  //Invalid Symbol

                    dup2(dupout, 1);

                    printf(" INVALID INPUT SYMBOL: %c\n\n", symbol);
                    fflush(stdout);

                    dup2(p[n][1], 1); //pipe = Pc

                    printf("-1\n"); //write error signal to coordinator 
                    fflush(stdout);

                }
                else{
                    int next_state = transitions[char_idx];

                    dup2(dupout, 1);

                    printf("%d -- %c --> ", state, symbol);
                    fflush(stdout);

                    dup2(p[next_state][1], 1);  //pipe Pnext_state

                    printf("%d\n", TRANSITION); //write transition signal to the next state
                    fflush(stdout);
                }
            }
        }
    }
}

void user_loop() {
    char input[1024];

    while(1){
        dup2(dupout, 1);
        dup2(dupin, 0);

        printf("Enter next string: "); //Get new string from user
        fflush(stdout);

        //use fgets for empty string
        int c;
        while ((c = getchar()) != '\n' && c != EOF);
        if (!fgets(input, sizeof(input), stdin))
            break;

        input[strcspn(input, "\n")] = 0;

        //case for empty string
        if(strlen(input)==0){
            if(final[0]){
                printf("0 ACCEPT\n\n");
            }
            else{
                printf("0 REJECT\n\n");
            }
            continue;
        }

        //when invalid input length is 1
        if(strlen(input) == 1){
            if(input[0] - 'a' < 0 || input[0] - 'a' >= s){
                printf(" INVALID INPUT SYMBOL: %c\n\n", input[0]);
                continue;
            }
        }

        dup2(p[0][1], 1); //change pipe to first state S0

        printf("%d\n", TRANSITION); //send it transition command
        fflush(stdout);

        int i = 0, error = 0;

        //loop for handling the next symbol
        while(input[i] != '\0'){

            int current_state; 
            dup2(p[n][0], 0);

            if (scanf("%d", &current_state) <= 0) break; //listen to Pc to get which state is currently active

            //if the symbol is invalid we recieve -1 and break
            if(current_state == -1){ 
                error = 1;
                break;
            }

            dup2(p[current_state][1], 1);

            printf("%c\n", input[i++]); //else send the next input symbol
            fflush(stdout);
        }

        if(!error){

            
            int final_state;
            dup2(p[n][0], 0);

            scanf("%d", &final_state);//final state sends its id through Pc

            dup2(p[final_state][1], 1);

            //if theres no error we send EOI to the final state
            printf("EOI\n");
            fflush(stdout);

            int sync;
            dup2(p[n][0], 0); //Wait for it to print 
            scanf("%d", &sync);
        }
    }
}

int main(int argc, char* argv[]){

    printf("\n");

    const char* filename = (argc > 1) ? argv[1] : "dfa.txt";
    FILE* fp = fopen(filename, "r");

    if(!fp){
        printf("Given filename not present\n\n");
        return 1;
    }

    fscanf(fp, "%d %d", &s, &n); //scan s, n from file

    int delta[MAX_N][MAX_S];   //delta table

    for(int i=0; i < n; i++){

        int id;
        char f_status;

        fscanf(fp, "%d %c", &id, &f_status);

        final[id] = (f_status == 'F'); //set 1 if Final state

        for(int j = 0; j < s; j++) fscanf(fp, "%d", &delta[id][j]);
    }

    fclose(fp);

    for(int i = 0; i <= n; i++) pipe(p[i]); //initialize pipes

    //create stdin and stdout fd duplicates for later use
    dupin = dup(0); 
    dupout = dup(1);

    for(int i=0; i < n; i++){

        if(fork() == 0){

            int is_final;
            int transitions[MAX_S];

            dup2(p[i][0], 0);
        
            //read is_final and transition/delta array from its own pipe

            scanf("%d", &is_final); 
            for (int j = 0; j < s; j++) scanf("%d", &transitions[j]);

            dup2(dupout, 1);
            printf(" +++ %s state %d created\n", is_final ? "Final" : "Non-final", i);
            fflush(stdout);

            dup2(p[n][1], 1);   
            printf("1\n");      //Send a message to indicate you have recieved the transition tables
            fflush(stdout);

            state_loop(i, is_final, transitions); //Call state loop
            exit(0);
        }

        else{
            //Parent process (Coordinator)

            dup2(p[i][1], 1);
            printf("%d ", final[i]);

            for(int j=0; j < s; j++) printf("%d ", delta[i][j]);
            fflush(stdout);

            int sync;
            dup2(p[n][0], 0);
            scanf("%d", &sync); //Double check if message is recieved
        }
    }

    dup2(dupout, 1);

    printf(" +++ Coordinator: %d state processes are created\n", n);
    printf(" +++ Coordinator: Going to user loop\n\n");

    fflush(stdout);

    signal(SIGINT, sigint_handler); //Register ^C handler

    user_loop();   //Call User loop

    return 0;
}
