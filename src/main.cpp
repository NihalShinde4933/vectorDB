#include <iostream>
using namespace std;

// Including header files
#include "../include/record.h"
#include "../include/vectordb.h"
#include "../include/sqlite3.h"

int main()
{
    VectorDB db;

    if (!db.openDatabase("data/my_vector_db.db"))
    {
        return 1;
    }

    // Creating structures. We let the database automatically compute the Master UUID,
    // while we optionally assign tracking values inside custom_id.
    Record r1;
    r1.custom_id = "user- Nihal";
    r1.metadata = "{\"role\": \"admin\", \"project\": \"vector-db-core\"}";
    r1.embedding = {1.0, 0.0, 0.0};

    Record r2;
    r2.custom_id = "movie- Matrix";
    r2.metadata = "{\"title\": \"The Matrix\", \"release\": 1999}";
    r2.embedding = {0.0, 1.0, 0.0};

    db.saveRecordToSQL(r1);
    db.saveRecordToSQL(r2);

    // Synchronize your storage indexes from raw file disk right back to memory
    db.loadFromSQL();
    db.showRecords();

    // Test 1: Testing O(log N) Direct System Key Lookup
    cout << "\nTesting O(log N) Direct ID Tree Index Lookup..." << endl;
    string targetID = "db-master-uuid-1001"; // Look at your console output to verify the numbers!
    Record searchedResult;

    if (db.getRecordById(targetID, searchedResult))
    {
        cout << "Tree Lookup Success! Found User Custom Key: " << searchedResult.custom_id << endl;
        cout << "Stored Content Payload: " << searchedResult.metadata << endl;
    }
    else
    {
        cout << "Tree Lookup Failed. ID not present inside the structural index." << endl;
    }

    // 🧬 Test 2: High Speed Vector Cache Search Matching
    cout << "\nRunning dense array similarity query search loop..." << endl;
    // Added two extra dimensions so the query vector size is exactly 5!
    Record vectorMatch = db.search({0.05, 0.95, 0.0, 0.0, 0.0});
    cout << "Vector Search Winner: " << vectorMatch.custom_id << " | Payload: " << vectorMatch.metadata << endl;

    return 0;
};