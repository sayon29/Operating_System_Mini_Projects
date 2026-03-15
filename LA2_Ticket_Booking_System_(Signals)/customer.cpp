#include<iostream>
#include<signal.h>
#include<unistd.h>
#include<time.h>
#include<stdlib.h>
#include<random>
#include<queue>
#include<sys/wait.h>

volatile sig_atomic_t last_signal = 0;
int state = 0;  // 0 -> bought 0 times, 1 -> bought once, 2 -> bought twice

void customer_signal_handler(int sig) {
    last_signal = sig;
}

int main(int argc, char* argv[]) {

    if(argc != 2){
        std::cerr << "Incorrect number of arguments in customer\n";
        return 1;
    }

    srand(time(NULL)^getpid()); //get random seed through time, customer pid

    int customer_id = atoi(argv[1]);

    //Signal Handling (Prevention of race condition)
    sigset_t mask, wait_mask; 
    sigemptyset(&mask);
    sigaddset(&mask, SIGUSR1);
    sigaddset(&mask, SIGUSR2);
    sigprocmask(SIG_BLOCK, &mask, nullptr); 
    sigemptyset(&wait_mask);     

    //Initializing user made signal handler
    signal(SIGUSR1, customer_signal_handler);
    signal(SIGUSR2, customer_signal_handler);

    while (true) {

        last_signal = 0;

        while(last_signal == 0) sigsuspend(&wait_mask);

        if (last_signal == SIGUSR1) {
            // Agent asks for request

            int done = 0; 

            if(state == 1 ) done = rand() % 2; //if customer already bought a ticket get a random variable to decide whether customer wants to exit

            if (state == 2 || done == 1) {
                // Done buying, ask agent to kill us
                std::cout << "      Customer " << customer_id << " has completed booking and is leaving the system\n";
                kill(getppid(), SIGUSR2); //send SIGUSR2 to agent
                break;
            }

            int tickets_required = rand() % 4 + 1;
            std::cout << "      Customer " << customer_id << ": Requesting for " << tickets_required << " ticket(s)\n"; 

            // Write request to file
            FILE* f = fopen("request.txt", "w");
            if (f) {
                fprintf(f, "%d\n", tickets_required);
                fclose(f);
            }

            // Notify agent that request is ready
            kill(getppid(), SIGUSR1);

            // Wait for agent response
            last_signal = 0;
            // Using sigsuspend here ensures we don't miss the Agent's success/fail signal
            while(last_signal == 0) sigsuspend(&wait_mask);

            if (last_signal == SIGUSR1) {
                // Booking successful
                state++;
                std::cout << "      Customer " << customer_id << ": Booking " << state << " successful"<< "\n";
            }
            else if (last_signal == SIGUSR2) {
                std::cout << "      Customer " << customer_id << ": Booking " << state+1 << " failed"<< "\n";
                // Booking failed
            }
            kill(getppid(), SIGUSR1); //This signal is sent to the agent so that agent doesnt proceed before customer has printed booking status
        }
    }

    exit(0);
}