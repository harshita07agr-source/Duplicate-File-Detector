
#include "DuplicateHashMap.h"

#include <iostream>

using namespace std;

// Constructor
DuplicateHashMap::DuplicateHashMap()
{

    capacity = 101;

    totalEntries = 0;

    buckets.resize(capacity);
}

// Custom hash function
unsigned long long DuplicateHashMap::hashFunction(
    const string &key) const
{

    unsigned long long hash = 0;

    for (char ch : key)
    {

        hash = hash * 31 + ch;
    }

    return hash;
}

// Insert a file
void DuplicateHashMap::addFile(const File &file)
{

    if (file.signature.empty())
    {
        return;
    }

    unsigned long long hash =
        hashFunction(file.signature);

    int index = hash % capacity;

    // Search existing entries
    for (Entry &entry : buckets[index])
    {

        if (entry.key == file.signature)
        {

            entry.files.push_back(file);

            return;
        }
    }

    // Create new entry
    Entry newEntry;

    newEntry.key = file.signature;

    newEntry.files.push_back(file);

    buckets[index].push_back(newEntry);

    totalEntries++;

    // Check load factor
    if ((double)totalEntries / capacity > 0.75)
    {

        rehash();
    }
}

// Rehash
void DuplicateHashMap::rehash()
{

    vector<vector<Entry>> oldBuckets = buckets;

    capacity = capacity * 2 + 1;

    buckets.clear();

    buckets.resize(capacity);

    totalEntries = 0;

    for (const auto &bucket : oldBuckets)
    {

        for (const Entry &entry : bucket)
        {

            unsigned long long hash =
                hashFunction(entry.key);

            int index = hash % capacity;

            buckets[index].push_back(entry);

            totalEntries++;
        }
    }
}

// Build Hash Table
void DuplicateHashMap::buildMap(
    const vector<File> &files)
{

    buckets.clear();

    buckets.resize(capacity);

    totalEntries = 0;

    for (const File &file : files)
    {

        addFile(file);
    }
}

// Get duplicate groups
vector<vector<File>>
DuplicateHashMap::getDuplicateGroups() const
{

    vector<vector<File>> groups;

    for (const auto &bucket : buckets)
    {

        for (const Entry &entry : bucket)
        {

            if (entry.files.size() > 1)
            {

                groups.push_back(entry.files);
            }
        }
    }

    return groups;
}

// Display duplicate groups
void DuplicateHashMap::displayDuplicateGroups() const
{

    auto groups = getDuplicateGroups();

    if (groups.empty())
    {

        cout << "\nNo duplicate files found.\n";

        return;
    }

    cout << "\n========== DUPLICATE GROUPS ==========\n";

    int groupNumber = 1;

    for (const auto &group : groups)
    {

        cout << "\nDuplicate Group " << groupNumber++ << ":\n";

        for (const File &file : group)
        {

            cout << "File: " << file.name << "\n";

            cout << "Path: " << file.path << "\n";

            cout << "Size: " << file.size << " bytes\n";

            cout << "Signature: " << file.signature << "\n\n";
        }
    }
}

// Count duplicate groups
int DuplicateHashMap::getDuplicateGroupCount() const
{

    return getDuplicateGroups().size();
}

// Count files belonging to duplicate groups
int DuplicateHashMap::getDuplicateFileCount() const
{

    int count = 0;

    auto groups = getDuplicateGroups();

    for (const auto &group : groups)
    {

        count += group.size();
    }

    return count;
}
