#include<iostream>
#include<sys/types.h>
#include<sys/wait.h>
#include<unistd.h>
#include<fstream>
#include<sstream>
#include<vector>
#include<string>
#include<map>

using namespace std;

//please compile with g++ a1.cpp -o a1

vector<int> get_neighbours(int target) {
    ifstream fin("graph.txt");
    vector<int> neigh;
    int n;

    fin >> n;         
    fin.ignore();          

    string line;
    while (getline(fin, line)) {
        stringstream ss(line);
        int node;
        string arrow;

        //consume the node number and ->
        ss >> node >> arrow;   

        //if node is target insert all its neighbours into neigh
        if (node == target) { 
            int v;
            while (ss >> v) {
                neigh.push_back(v);
            }
            break;
        }
    }
    return neigh;
}

//function to check if two nodes are connected
bool is_connected(int from, int to) {
    vector<int> neigh = get_neighbours(from);
    for (int v : neigh) {
        if (v == to) return true;
    }
    return false;
}

//please compile with g++ a1.cpp -o a1

int main(int argc, char *argv[]){

    if(argc==1) cout << "\n";

    int PID = getpid();
    cout << "Process " << PID << " : ";

    for(int i=1; i<argc; i++){
        cout << argv[i] << " ";
    }
    cout << "\n";

    cout.flush();

    //read n from graph.txt
    int n;                      
    ifstream fin("graph.txt");
    fin >> n;

    //if theres no arguments then create a child and execute ./a1 1
    if(argc==1){                
        int pid = fork();

        if(pid==0){
            execl("./a1", "./a1", "1", NULL);
        }
        else{
            int status;
            wait(&status);
            //if a hamiltonian cycle was found, exit status of child is 0
            if (WIFEXITED(status) && WEXITSTATUS(status) == 0) {   
                exit(0);    
            }
            //else no hamiltonian cycle
            else{
                cout << "\nNo Hamiltonian Cycle Found\n\n";             
                cout.flush();
            }
        }
    }

    int last_node = atoi(argv[argc-1]);

    //if we have all the nodes in the path then check if the last node is connected to the first

    if(argc-1 == n){
        bool flag = is_connected(last_node, 1);             
        if(flag){
            cout << "\nHamiltonian Cycle Found: ";
            for(int i=1; i<argc; i++){
                cout << argv[i] << " ";
            }
            cout << "1\n\n";
            cout.flush();
            exit(0); 
        }
        else{
            exit(1); 
        }
    }
    else{
        map<int, int> vis;

        //get all the visited nodes from argv
        for(int i=1; i<argc; i++){
            vis[atoi(argv[i])] = 1;
        }

        //get neighbours of the last visited node
        vector<int> neigh = get_neighbours(last_node);

        for(int i=0; i<neigh.size(); i++){

            //if the neighbour is not visited then create a child process
            if(vis.count(neigh[i]) == 0){
                int pid = fork();
                
                if(pid==0){

                    //create new argv 
                    int new_argc = argc + 1;
                    char* new_argv[new_argc + 1];

                    for(int j=0; j<argc; j++){
                        new_argv[j] = argv[j];
                    }

                    static char arg[20];
                    sprintf(arg, "%d", neigh[i]);
                    new_argv[argc] = arg;

                    new_argv[new_argc] = NULL;

                    //execute
                    execv("./a1", new_argv);
                }
                else{
                    int status;
                    wait(&status);
                    if (WIFEXITED(status) && WEXITSTATUS(status) == 0) {
                        exit(0);
                    }
                    else continue;
                }
            }
        }

        exit(1);
    }
}
