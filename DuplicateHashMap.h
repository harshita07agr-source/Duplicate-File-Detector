
#ifndef DUPLICATE_HASH_MAP_H
#define DUPLICATE_HASH_MAP_H

#include "file.h"
#include <vector>
#include <string>

using namespace std;

class DuplicateHashMap
{

private:
    struct Entry
    {
        string key;
        vector<File> files;
    };

    vector<vector<Entry>> buckets;

    int capacity;
    int totalEntries;

    // Custom hash function
    unsigned long long hashFunction(const string &key) const;

    // Rehash when load factor becomes high
    void rehash();

public:
    DuplicateHashMap();

    void addFile(const File &file);

    void buildMap(const vector<File> &files);

    vector<vector<File>> getDuplicateGroups() const;

    void displayDuplicateGroups() const;

    int getDuplicateGroupCount() const;

    int getDuplicateFileCount() const;
};

#endif
