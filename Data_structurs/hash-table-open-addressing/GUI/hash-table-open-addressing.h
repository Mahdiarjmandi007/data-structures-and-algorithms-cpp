#pragma once

// Exact copy of the hash table globals and functions from
// hash-table-open-addressing.cpp, used by gui.cpp.
// hash-table-open-addressing.cpp is intentionally left unchanged and does not
// include this header.
//
// The originals are void and report problems with cout. gui.cpp keeps those
// signatures and learns success/failure by snapshotting the slot states before
// the call and comparing them afterwards, so the algorithm logic is identical.

#include <iostream>

using namespace std;

#define TABLESIZE 10

enum State {
    FILLED,
    EMPTY,
    DELETED
};

struct node{
    int key;
    State state = EMPTY;
};

node HashTable[TABLESIZE];
int HashFunc(int key){
    return key%TABLESIZE;
}

void Insert_num(int num) {
    for (int i=0 ; i<TABLESIZE ;i++){
        int index = HashFunc(num+i)%TABLESIZE;
        if(HashTable[index].state==EMPTY){
            HashTable[index].key=num;
            HashTable[index].state=FILLED;
            return;
        }
    }
    cout << "TABLE is Full!!! \n";
    return;
}

void Delete_num(int num){
    for (int i=0;i<10;i++){
        int index =HashFunc(num +i)%TABLESIZE;

        if (HashTable[index].key==num){
            HashTable[index].state=DELETED;
            HashTable[index].key=0;
            return;
        }
    }
    cout << "The value is not in hash table or Deleted." << endl;
    return;
}

// The switch below is copied verbatim. Its cases rely on the enum values, so
// GCC warns that FILLED has no case even though the branch is unreachable here.
// The pragma only silences that warning; it does not change the copy.
#if defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wswitch"
#endif
void display() {
    for (int i = 0; i < TABLESIZE; i++) {
        if (HashTable[i].state == FILLED) {
            cout << i << " -> " << HashTable[i].key << endl;
        } else {
            switch (HashTable[i].state)
            {
            case 1:
            cout << i << " -> " << "empty" << endl;
                break;

            case 2:
                cout << i << " -> " << "deleted" << endl;
                break;
            }
        }
    }
    return;
}
#if defined(__GNUC__)
#pragma GCC diagnostic pop
#endif
