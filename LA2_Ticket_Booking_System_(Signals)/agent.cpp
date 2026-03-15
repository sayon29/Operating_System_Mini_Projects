#include<iostream>
#include<signal.h>
#include<unistd.h>
#include<time.h>
#include<stdlib.h>
#include<random>
#include<queue>
#include<sys/wait.h>

volatile sig_atomic_t last_signal = 0;

void print_queue_info(std::queue<int> q, int tickets){

    std::cout << "Agent: Queue = ( ";
    std::queue<int> temp_queue = q;
    while(!temp_queue.empty()){
        std::cout << temp_queue.front() << " ";
        temp_queue.pop();
    }
    std::cout << "), Available tickets = " << tickets << "\n";

}

void agent_signal_handler(int sig){
    last_signal = sig;
}

int main(int argc, char* argv[]){

    if(argc != 3){
        std::cerr << "Incorrect number of arguments in agent\n";
        return 1;
    }

    srand(time(NULL)^getpid());

    int tickets = atoi(argv[1]);
    int n = atoi(argv[2]);

    //Signal Handling (Prevention of race condition)
    sigset_t mask, oldmask;
    sigemptyset(&mask);
    sigaddset(&mask, SIGUSR1);
    sigaddset(&mask, SIGUSR2);
    sigprocmask(SIG_BLOCK, &mask, &oldmask); 

    //Initializing user made signal handler
    signal(SIGUSR1, agent_signal_handler);
    signal(SIGUSR2, agent_signal_handler);

    //first make a array with values from 1 to n
    int q[n];
    std::cout << "\n";
    for(int i=0; i<n; i++){
        q[i] = i+1;
        std::cout << "      Customer " << q[i] << " joins the booking system\n";
    }
    std::cout << "\n";

    //Shuffle the queue
    for(int i=n-1; i>0; i--){
        int j = rand()%(i+1);
        std::swap(q[i], q[j]);
    }

    //make a stl queue
    std::queue<int> customer_queue;
    for(int i=0; i<n; i++){
        customer_queue.push(q[i]);
    }

    pid_t customer_pid[n]; //array for storing customer_pid

    //Create n child processes
    for(int i=0; i<n; i++){
        pid_t pid = fork();
        if(pid == 0){
            std::string id = std::to_string(i+1);
            execl("./customer", "customer", id.c_str(), nullptr);
            exit(1);
        }
        customer_pid[i] = pid;
    }

    //Main loop
    while(!customer_queue.empty() && tickets > 0){

        print_queue_info(customer_queue, tickets);
        int customer_no = customer_queue.front();
        customer_queue.pop();

        last_signal = 0;
        kill(customer_pid[customer_no-1], SIGUSR1); //Send customer signal to wake them up

        // sigsuspend temporarily unblocks the signals using 'oldmask' and sleeps.
        while(last_signal == 0){
            sigsuspend(&oldmask); // Wait for signal from the customer
        }

        if(last_signal == SIGUSR1){
            
            int required_tickets = 0;

            FILE* f = fopen("request.txt", "r");
            if(f){
                fscanf(f, "%d", &required_tickets);
                fclose(f);
            }

            // Clear the file after reading
            f = fopen("request.txt", "w");
            if(f){
                fclose(f);
            }

            last_signal = 0;

            if(required_tickets <= tickets){
                tickets -= required_tickets;
                kill(customer_pid[customer_no-1], SIGUSR1);
            }
            else{
                kill(customer_pid[customer_no-1], SIGUSR2);
            }

            //wait to customer to send a signal which indicates that customer has completed printing booking status
            while(last_signal == 0){
                sigsuspend(&oldmask); 
            }

            customer_queue.push(customer_no); //Push the current customer to the back of the queue
        }
        else if(last_signal == SIGUSR2){
            kill(customer_pid[customer_no-1], SIGKILL); //Customer wants to exit
            waitpid(customer_pid[customer_no-1], nullptr, 0);
        }
        std::cout<<"\n";
    }

    if(customer_queue.empty()){
        std::cout << "\nAgent: Booking session over - No more customer available\n\n";
    }
    else{
        std::cout << "\nAgent terminates customers: ";
        while(!customer_queue.empty()){
            int remaining_customer = customer_queue.front();
            std::cout << remaining_customer << " ";

            kill(customer_pid[remaining_customer-1], SIGKILL);
            waitpid(customer_pid[remaining_customer-1], nullptr, 0);
            customer_queue.pop();
        }
        std::cout<<"\n";
        std::cout << "\nAgent: Booking session over - No more tickets available\n\n";
    }

}