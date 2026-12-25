#include <bits/stdc++.h>
#include <vector>

#include "file.h"
#include "filescanner.h"
#include "sizefilter.h"
#include "hasher.h"
#include "duplicatehashmap.h"
#include "storageoptimizer.h"

using namespace std;

int main()
{

    cout << "========================================\n";
    cout << "       DUPLICATE FILE DETECTOR\n";
    cout << "========================================\n";

    // ---------------------------------------
    // 1. Get directory from user
    // ---------------------------------------

    string directoryPath;

    cout << "\nEnter directory path to scan: ";

    getline(cin, directoryPath);

    // ---------------------------------------
    // 2. AKANSHA
    // File Scanning
    // ---------------------------------------

    FileScanner scanner;

    vector<File> files =
        scanner.scanDirectory(directoryPath);

    cout << "\nFiles scanned: " << files.size() << "\n";

    if (files.empty())
    {

        cout << "\nNo files found.\n";

        return 0;
    }

    // ---------------------------------------
    // 3. GARGI
    // Size Filtering
    // ---------------------------------------

    SizeFilter sizeFilter;

    auto sizeGroups =
        sizeFilter.groupBySize(files);

    vector<File> candidates =
        sizeFilter.getCandidateFiles(sizeGroups);

    cout << "Candidate files after size filtering: " << candidates.size() << "\n";

    if (candidates.empty())
    {

        cout << "\nNo possible duplicates found.\n";

        return 0;
    }

    // ---------------------------------------
    // 4. GAURI
    // First 1 KB Filtering + Full SHA-256
    // ---------------------------------------

    Hasher hasher;

    // Store preliminary signatures with their files
    vector<pair<string, File>> preliminaryGroups;

    for (const File &file : candidates)
    {
        string firstHash = hasher.firstKBHash(file);

        if (!firstHash.empty())
        {
            preliminaryGroups.push_back(
                {firstHash, file});
        }
    }

    // Sort by preliminary signature
    sort(
        preliminaryGroups.begin(),
        preliminaryGroups.end(),
        [](const pair<string, File> &a, const pair<string, File> &b)
        {
            return a.first < b.first;
        });

    // Only calculate full SHA-256 for groups
    // having matching first-1-KB signatures

    vector<File> verifiedCandidates;

    size_t i = 0;

    while (i < preliminaryGroups.size())
    {
        size_t j = i + 1;

        while (j < preliminaryGroups.size() &&
               preliminaryGroups[j].first ==
                   preliminaryGroups[i].first)
        {
            j++;
        }

        // A group needs at least two files
        if (j - i > 1)
        {
            for (size_t k = i; k < j; k++)
            {
                File file = preliminaryGroups[k].second;

                file.signature =
                    hasher.sha256Hash(file);

                if (!file.signature.empty())
                {
                    verifiedCandidates.push_back(file);
                }
            }
        }

        i = j;
    }

    cout << "Files after first-1-KB filtering: " << verifiedCandidates.size() << "\n";

    // ---------------------------------------
    // 5. HARSHITA
    // HashMap + Duplicate Groups
    // ---------------------------------------

    DuplicateHashMap duplicateHashMap;

    duplicateHashMap.buildMap(verifiedCandidates);

    duplicateHashMap.displayDuplicateGroups();

    // ---------------------------------------
    // 6. ANGEL
    // Storage Optimization
    // ---------------------------------------

    StorageOptimizer optimizer;

    vector<vector<File>> duplicateGroups =
        duplicateHashMap.getDuplicateGroups();

    optimizer.displayStorageSavings(
        duplicateGroups);

    // ---------------------------------------
    // Final statistics
    // ---------------------------------------

    cout << "\n========================================\n";

    cout << "Duplicate groups found: " << duplicateHashMap.getDuplicateGroupCount() << "\n";

    cout << "Duplicate files found: " << duplicateHashMap.getDuplicateFileCount() << "\n";

    cout << "========================================\n";

    return 0;
}