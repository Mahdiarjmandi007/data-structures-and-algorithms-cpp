#pragma once

// Exact copy of the quick-sort operations from quick_sort.cpp, used by gui.cpp.
// quick_sort.cpp is intentionally left unchanged and does not include this header.

#include <iostream>
#include <vector>
using namespace std;

void create_primary_list(int number, vector<int>& list){
    if (number != 0){
        list.push_back(number);
    }
}

void display_list(const vector<int>& list){
    for (size_t i = 0; i < list.size(); i++){
        cout << list[i] << " ";
    }
    cout << endl;
}

int partitions(vector<int>& list,int low, int high){
    int pivot = list[high];
    int i = low -1;

    for (int j=low ; j<high; j++ ){
        if (list[j]<pivot){
        i++;
        swap(list[i],list[j]);
        }
    }

    swap(list[i+1],list[high]);
    return i+1;
}

void quick_sort(vector<int>& list,int low,int high){
    if (low < high){
        int p=partitions(list,low,high);

        quick_sort(list,low,p-1);
        quick_sort(list,p+1,high);

    }
}
