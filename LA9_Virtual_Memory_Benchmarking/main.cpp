#include <iostream>
#include <vector>
using namespace std;

const int TOTAL_PAGES = 5000;
const int H = 1080;
const int W = 1920;
const int PAGE_SIZE = 4096; //4KB

#define ll long long

typedef struct {
    unsigned char R, G, B;
} pixel;

// Doubly linked list node
struct Node {
    int page;
    Node* prev;
    Node* next;

    Node(int p) {
        page = p;
        prev = next = NULL;
    }
};

vector<Node*> PT(TOTAL_PAGES, NULL);    // Page Table
Node* head = NULL;                      // MRU (front)
Node* last = NULL;                      // LRU (back)

int f;                                  // number of frames
int k;                                  // radius of blur circle
int used_frames = 0;

// Insert at front (MRU)
void insert_front(Node* node) {

    node->next = head;
    node->prev = NULL;

    if (head != NULL)
        head->prev = node;

    head = node;

    if (last == NULL) 
        last = node;
}

// Remove a node from list
void remove_node(Node* node) {
    if (node->prev != NULL)
        node->prev->next = node->next;
    else
        head = node->next;

    if (node->next != NULL)
        node->next->prev = node->prev;
    else
        last = node->prev;
}

// Move a node to front
void move_to_front(Node* node) {
    if (node == head) return;

    remove_node(node);
    insert_front(node);
}

// Access a page
bool access_page(int p) {

    // Page HIT
    if (PT[p] != NULL) {
        move_to_front(PT[p]);
        return false;
    }
    // Page FAULT
    else {

        // If free frame available, use it
        if (used_frames < f) {
            Node* node = new Node(p);
            insert_front(node);
            PT[p] = node;
            used_frames++;
        }
        // If no free frame, remove LRU page
        else {
            Node* lru = last;
            int q = lru->page;

            PT[q] = NULL;
            remove_node(lru);
            delete lru;

            Node* node = new Node(p);
            insert_front(node);
            PT[p] = node;
        }
        return true;
    }
}

//initialize data structures before each scheme
void init_ds() {
    PT.assign(TOTAL_PAGES, NULL);
    head = last = NULL;
    used_frames = 0;
}

//output helper
void output(ll mem_access, ll page_faults) {
    double fault_rate = (100.0 * page_faults) / mem_access;
    double time = page_faults * 0.01 + mem_access * 1e-7;

    cout << "    Total number of memory accesses = " << mem_access << "\n";
    cout << "    Total number of page faults     = " << page_faults << "\n";
    cout << "    Page fault rate (percentage)    = " << fault_rate << "\n";
    cout << "    Total memory access time        = " << time << " sec\n\n";
}

void scheme1() {
    cout << "+++ Scheme 1: Three static arrays\n";

    //initialize base addresses for input and output arrays
    ll baseR = 0;
    ll baseG = baseR + (ll)H * W;
    ll baseB = baseG + (ll)H * W;

    ll baser = baseB + (ll)H * W;
    ll baseg = baser + (ll)H * W;
    ll baseb = baseg + (ll)H * W;

    init_ds();

    ll mem_access = 0;
    ll page_faults = 0;

    for (int i = 0; i < H; i++) {
        for (int j = 0; j < W; j++) {

            int rowstart = i - k; if (rowstart < 0) rowstart = 0;
            int rowend = i + k; if (rowend >= 1080) rowend = 1079;
            int colstart = j - k; if (colstart < 0) colstart = 0;
            int colend = j + k; if (colend >= 1920) colend = 1919;

            for (int row = rowstart; row <= rowend; row++) {
                for (int col = colstart; col <= colend; col++) {

                    if ((row - i)*(row - i) + (col - j)*(col - j) <= k*k) {

                        // R
                        ll addrR = baseR + (row * W + col);
                        if (access_page(addrR / PAGE_SIZE)) page_faults++;
                        mem_access++;

                        // G
                        ll addrG = baseG + (row * W + col);
                        if (access_page(addrG / PAGE_SIZE)) page_faults++;
                        mem_access++;

                        // B
                        ll addrB = baseB + (row * W + col);
                        if (access_page(addrB / PAGE_SIZE)) page_faults++;
                        mem_access++;
                    }
                }
            }

            // Output

            // r
            ll addrr = baser + (i * W + j);
            if (access_page(addrr / PAGE_SIZE)) page_faults++;
            mem_access++;

            // g
            ll addrg = baseg + (i * W + j);
            if (access_page(addrg / PAGE_SIZE)) page_faults++;
            mem_access++;

            // b
            ll addrb = baseb + (i * W + j);
            if (access_page(addrb / PAGE_SIZE)) page_faults++;
            mem_access++;
        }
    }

    output(mem_access, page_faults);
}

void scheme2() {
    cout << "+++ Scheme 2: One static array of char\n";

    //here we have only one array for input and one array for output
    ll baseRGB = 0;
    ll basergb = baseRGB + (ll)H * (3 * W); // output array

    init_ds();

    ll mem_access = 0;
    ll page_faults = 0;

    for (int i = 0; i < H; i++) {
        for (int j = 0; j < W; j++) {

            int rowstart = i - k; if (rowstart < 0) rowstart = 0;
            int rowend = i + k; if (rowend >= H) rowend = H - 1;
            int colstart = j - k; if (colstart < 0) colstart = 0;
            int colend = j + k; if (colend >= W) colend = W - 1;

            for (int row = rowstart; row <= rowend; row++) {
                for (int col = colstart; col <= colend; col++) {

                    if ((row - i)*(row - i) + (col - j)*(col - j) <= k*k) {

                        ll base = baseRGB + (row * (3 * W) + 3 * col);

                        // R
                        if (access_page(base / PAGE_SIZE)) page_faults++;
                        mem_access++;

                        // G
                        if (access_page((base + 1) / PAGE_SIZE)) page_faults++;
                        mem_access++;
                        
                        // B
                        if (access_page((base + 2) / PAGE_SIZE)) page_faults++;
                        mem_access++;
                    }
                }
            }

            // Output

            ll base = basergb + (i * (3 * W) + 3 * j);

            // r
            if (access_page(base / PAGE_SIZE)) page_faults++;
            mem_access++;

            // g
            if (access_page((base + 1) / PAGE_SIZE)) page_faults++;
            mem_access++;

            // b
            if (access_page((base + 2) / PAGE_SIZE)) page_faults++;
            mem_access++;
        }
    }

    output(mem_access, page_faults);
}

void scheme3() {
    cout << "+++ Scheme 3: One static array of struct\n";

    pixel RGB[H][W];

    ll baseRGB = 0;
    ll basergb = baseRGB + (ll)H * W * 4;

    init_ds();

    ll mem_access = 0;
    ll page_faults = 0;

    for (int i = 0; i < H; i++) {
        for (int j = 0; j < W; j++) {

            int rowstart = i - k; if (rowstart < 0) rowstart = 0;
            int rowend = i + k; if (rowend >= H) rowend = H - 1;
            int colstart = j - k; if (colstart < 0) colstart = 0;
            int colend = j + k; if (colend >= W) colend = W - 1;

            for (int row = rowstart; row <= rowend; row++) {
                for (int col = colstart; col <= colend; col++) {

                    if ((row - i)*(row - i) + (col - j)*(col - j) <= k*k) {

                        //we have struct pixel here so only one access for input pixel is needed

                        ll addr = baseRGB + (ll)(row * W + col) * 4;

                        if (access_page(addr / PAGE_SIZE)) page_faults++;
                        mem_access++;
                    }
                }
            }

            // Output
            // we have struct pixel here so only one access for output pixel is needed
            ll addr = basergb + (ll)(i * W + j) * 4;

            if (access_page(addr / PAGE_SIZE)) page_faults++;
            mem_access++;
        }
    }

    output(mem_access, page_faults);
}

void scheme4() {
    cout << "+++ Scheme 4: Three dynamic arrays\n";

    unsigned char **R, **G, **B;

    // input
    ll baseR = 0;
    ll baseRdata = baseR + (ll)H * 8;

    ll baseG = baseRdata + (ll)H * W;
    ll baseGdata = baseG + (ll)H * 8;

    ll baseB = baseGdata + (ll)H * W;
    ll baseBdata = baseB + (ll)H * 8;

    // output
    ll baser = baseBdata + (ll)H * W;
    ll baserdata = baser + (ll)H * 8;

    ll baseg = baserdata + (ll)H * W;
    ll basegdata = baseg + (ll)H * 8;

    ll baseb = basegdata + (ll)H * W;
    ll basebdata = baseb + (ll)H * 8;

    init_ds();

    ll mem_access = 0;
    ll page_faults = 0;

    for (int i = 0; i < H; i++) {
        for (int j = 0; j < W; j++) {

            int rowstart = i - k; if (rowstart < 0) rowstart = 0;
            int rowend = i + k; if (rowend >= H) rowend = H - 1;
            int colstart = j - k; if (colstart < 0) colstart = 0;
            int colend = j + k; if (colend >= W) colend = W - 1;

            for (int row = rowstart; row <= rowend; row++) {
                for (int col = colstart; col <= colend; col++) {

                    if ((row - i)*(row - i) + (col - j)*(col - j) <= k*k) {

                        // for each pixel in the blur circle we have to access 3 pointers and 3 data values for R, G and B respectively
                        // R
                        ll ptrR = baseR + row * 8;
                        if (access_page(ptrR / PAGE_SIZE)) page_faults++;
                        mem_access++;

                        ll dataR = baseRdata + row * W + col;
                        if (access_page(dataR / PAGE_SIZE)) page_faults++;
                        mem_access++;

                        // G
                        ll ptrG = baseG + row * 8;
                        if (access_page(ptrG / PAGE_SIZE)) page_faults++;
                        mem_access++;
                        ll dataG = baseGdata + row * W + col;
                        if (access_page(dataG / PAGE_SIZE)) page_faults++;
                        mem_access++;

                        // B
                        ll ptrB = baseB + row * 8;
                        if (access_page(ptrB / PAGE_SIZE)) page_faults++;
                        mem_access++;

                        ll dataB = baseBdata + row * W + col;
                        if (access_page(dataB / PAGE_SIZE)) page_faults++;
                        mem_access++;
                    }
                }
            }

            // Output (Same no of accesses as input pixel)
            // r
            ll ptrr = baser + i * 8;
            if (access_page(ptrr / PAGE_SIZE)) page_faults++;
            mem_access++;

            ll datar = baserdata + i * W + j;
            if (access_page(datar / PAGE_SIZE)) page_faults++;
            mem_access++;

            // g
            ll ptrg = baseg + i * 8;
            if (access_page(ptrg / PAGE_SIZE)) page_faults++;
            mem_access++;
            ll datag = basegdata + i * W + j;
            if (access_page(datag / PAGE_SIZE)) page_faults++;
            mem_access++;

            // b
            ll ptrb = baseb + i * 8;
            if (access_page(ptrb / PAGE_SIZE)) page_faults++;
            mem_access++;

            ll datab = basebdata + i * W + j;
            if (access_page(datab / PAGE_SIZE)) page_faults++;
            mem_access++;
        }
    }

    output(mem_access, page_faults);
}

void scheme5() {
    cout << "+++ Scheme 5: One dynamic array of char\n";

    unsigned char **RGB;

    ll baseP = 0;
    ll baseData = baseP + (ll)H * 8;                 // input pointer
    ll basep = baseData + (ll)H * (3 * W);           // output pointer
    ll basedata_out = basep + (ll)H * 8;             // output data

    init_ds();

    ll mem_access = 0;
    ll page_faults = 0;

    for (int i = 0; i < H; i++) {
        for (int j = 0; j < W; j++) {

            int rowstart = i - k; if (rowstart < 0) rowstart = 0;
            int rowend = i + k; if (rowend >= H) rowend = H - 1;
            int colstart = j - k; if (colstart < 0) colstart = 0;
            int colend = j + k; if (colend >= W) colend = W - 1;

            for (int row = rowstart; row <= rowend; row++) {
                for (int col = colstart; col <= colend; col++) {

                    if ((row - i)*(row - i) + (col - j)*(col - j) <= k*k) {

                        ll addr_ptr = baseP + (ll)row * 8;
                        ll base = baseData + (ll)row * (3 * W) + 3 * col;

                        // for each pixel in the blur circle we have to access 1 pointer and 3 data values for R, G and B respectively
                        // R
                        if (access_page(addr_ptr / PAGE_SIZE)) page_faults++;
                        mem_access++;
                        if (access_page(base / PAGE_SIZE)) page_faults++;
                        mem_access++;

                        // G
                        if (access_page(addr_ptr / PAGE_SIZE)) page_faults++;
                        mem_access++;
                        if (access_page((base + 1) / PAGE_SIZE)) page_faults++;
                        mem_access++;

                        // B
                        if (access_page(addr_ptr / PAGE_SIZE)) page_faults++;
                        mem_access++;
                        if (access_page((base + 2) / PAGE_SIZE)) page_faults++;
                        mem_access++;
                    }
                }
            }

            // output (Same no of accesses as input pixel)

            ll addr_ptr = basep + (ll)i * 8;
            ll base = basedata_out + (ll)i * (3 * W) + 3 * j;

            // r
            if (access_page(addr_ptr / PAGE_SIZE)) page_faults++;
            mem_access++;
            if (access_page(base / PAGE_SIZE)) page_faults++;
            mem_access++;

            // g
            if (access_page(addr_ptr / PAGE_SIZE)) page_faults++;
            mem_access++;
            if (access_page((base + 1) / PAGE_SIZE)) page_faults++;
            mem_access++;

            // b
            if (access_page(addr_ptr / PAGE_SIZE)) page_faults++;
            mem_access++;
            if (access_page((base + 2) / PAGE_SIZE)) page_faults++;
            mem_access++;
        }
    }

    output(mem_access, page_faults);
}

void scheme6() {
    cout << "+++ Scheme 6: One dynamic array of struct\n";

    pixel **RGB;
    
    // Pointer
    ll baseP = 0;
    ll baseData = baseP + (ll)H * 8;

    // Output
    ll basep = baseData + (ll)H * W * 4;
    ll basedata_out = basep + (ll)H * 8;

    init_ds();

    ll mem_access = 0;
    ll page_faults = 0;

    for (int i = 0; i < H; i++) {
        for (int j = 0; j < W; j++) {

            int rowstart = i - k; if (rowstart < 0) rowstart = 0;
            int rowend = i + k; if (rowend >= H) rowend = H - 1;
            int colstart = j - k; if (colstart < 0) colstart = 0;
            int colend = j + k; if (colend >= W) colend = W - 1;

            for (int row = rowstart; row <= rowend; row++) {
                for (int col = colstart; col <= colend; col++) {

                    if ((row - i)*(row - i) + (col - j)*(col - j) <= k*k) {

                        // we have struct pixel here so only one access for input pixel is needed

                        // pointer access
                        ll addr_ptr = baseP + row * 8;
                        if (access_page(addr_ptr / PAGE_SIZE)) page_faults++;
                        mem_access++;

                        // struct access
                        ll addr = baseData + (ll)(row * W + col) * 4;
                        if (access_page(addr / PAGE_SIZE)) page_faults++;
                        mem_access++;
                    }
                }
            }

            // Output

            // pointer
            ll addr_ptr = basep + i * 8;
            if (access_page(addr_ptr / PAGE_SIZE)) page_faults++;
            mem_access++;

            // struct 
            ll addr = basedata_out + (ll)(i * W + j) * 4;
            if (access_page(addr / PAGE_SIZE)) page_faults++;
            mem_access++;
        }
    }

    output(mem_access, page_faults);
}

int main(int argc, char* argv[]){

    if(argc!=3){
        printf("Usage: <radius of blur circle (k)> <no of pages allowed in memory(f)>\n");
        exit(1);
    }

    k = atoi(argv[1]);
    f = atoi(argv[2]);

    printf("\n+++ k = %d and f = %d\n\n", k, f);

    scheme1();
    scheme2();
    scheme3();
    scheme4();
    scheme5();
    scheme6();

    return 0;
}