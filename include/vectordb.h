#pragma once

#include <iostream>
#include <vector>
#include <fstream>
#include <cmath>
#include <sstream>
#include <map>
#include <unordered_map>

using namespace std;

// Including the record structure to be used in vectordb class
#include "record.h"
#include "sqlite3.h"

// ---------------------------------------- HELPER FUNCTION FOR STRING FORMAT ------------------------------------------------------

// Helper function to convert back the string format of embedding vector stored in the SQL database to the vector of doubles and load it in the ram storage of the program. This function will be used as a callback function in the sqlite3_exec function to fetch the data from the SQL database and load it in the ram storage of the program.
// static int loadCallback(void *data, int argc, char **argv, char **azColName){
//     // data is the pointer to our main storage vector where we want to store the records fetched from the database.
//     // We will cast it to the appropriate type before using it.
//     auto *storagePtr = static_cast<vector<Record> *>(data); // Cast the void pointer to a pointer to vector of Records
//     Record r;
//     r.id = stoi(argv[0]);             // Col 0 is for id
//     string embeddingString = argv[1]; // Col 1 is for embedding which is stored as a comma separated string in the database. We will need to parse this string to get back the vector of doubles.

//     stringstream ss(embeddingString);
//     string value; // Temporary variable to hold each value while parsing the comma separated string

//     // Parsing the comma seperated string to get back the vector of doubles for the embedding of the record.
//     while (getline(ss, value, ','))
//     {
//         r.embedding.push_back(stod(value)); // Convert the string value to double and add it to the embedding vector of the record
//     }
//     storagePtr->push_back(r); // Add the record to the main storage vector
//     return 0;
// };

// -------------------------------------------HELPER FUNCTION FOR STRING FORMAT ENDS HERE------------------------------------------------------

class VectorDB
{
private:
    sqlite3 *DB;

    map<string, Record> idTreeIndex; // This map will be used to store the records in the ram storage of the program with the id as the key and the record as the value for faster retrieval of records based on id.
    vector<pair<string, vector<double>>> storageForCoordinateSearch; // This vector will be used to store the records in the ram storage of the program in the form of pairs of id and embedding vector for faster retrieval of records based on the embedding vector for similarity search.

public:
    VectorDB(){
        // Code to initialize the SQL database connection will be implemented here in the future. For now, we are just initializing the storage vector.
        DB = nullptr; // Placeholder for database connection
    }

    // Function to open the SQL database connection and create table if it doesn't exist. This function will be called in the main function before performing any operations on the database.
    bool openDatabase(const string &db_name)
    {
        int rc = sqlite3_open(db_name.c_str(), &DB);
        if (rc != SQLITE_OK)
        {
            cerr << "Error opening database: " << sqlite3_errmsg(DB) << endl;
            DB = nullptr;
            return false;
        }
        else
        {
            cout << "Database opened successfully!" << endl;
            // Create the table.
            // string sql = "CREATE TABLE IF NOT EXISTS records ("
            //          "id INTEGER PRIMARY KEY, "
            //          "embedding TEXT NOT NULL);";

            // Optimising the database by storing the data in BLOBs format that is binary format rather than that in the string format to reduce the latency and increase the performance of the database.
            string sqlQuery = "CREATE TABLE IF NOT EXISTS records ("
                              "db_id TEXT PRIMARY KEY, "
                              "custom_id TEXT, "
                              "metadata TEXT NOT NULL," // Universally accepts any JSON object string
                              "embedding BLOB NOT NULL);";

            char *errorMessage;
            rc = sqlite3_exec(DB, sqlQuery.c_str(), NULL, 0, &errorMessage);
            if (rc != SQLITE_OK){
                cerr << "Error creating table: " << errorMessage << endl;
                sqlite3_free(errorMessage);
                return false;
            }
            cout << "Table 'records' created successfully" << endl;
            return true;
        }
    }

    void generateMasterUUID(std::string *db_id = nullptr){
        static int counter = 1000;
        if (db_id) {
            *db_id = "db-master-uuid-" + to_string(++counter);
        } else {
            cerr << "Warning: No pointer provided for db_id. Master UUID generated but not assigned to any record." << endl;
        }
    }
    
    // Adding record locally to the ram storage of the program. This is just for testing purposes and will be removed in the future when we will implement the SQL database functionality.
    void addRecord(Record r)
    {
        // storage.push_back(r);
        idTreeIndex[r.db_id] = r; // Add the record to the tree index for O(log N) retrieval by ID
    }

    // Fetching records by id from the ram storage of the program using the tree index for faster retrieval.
    bool getRecordById(const string id, Record &result)
    {
        auto it = idTreeIndex.find(id);
        if (it != idTreeIndex.end())
        {
            result = it->second; // If found, set the result to the record and return true
            return true;
        }
        return false; // If not found, return false
    }

    // Printing all the records in the ram storage of the program to console
    void showRecords(){
        cout << "\n--- Displaying Red-Black Tree RAM Index Cache ---" << endl;
        for (const auto &pair : idTreeIndex) {
            cout << "🤖 DB Master Key: " << pair.first << endl;
            cout << "🔑 User Custom Key: " << pair.second.custom_id << endl;
            cout << "📦 Metadata JSON: " << pair.second.metadata << endl;
            cout << "🧬 Vector Elements Count: " << pair.second.embedding.size() << endl;
            cout << "-------------------------------------------------" << endl;
        }
    }

    // Calculating the dot product of two vectors using the formula : dot_product = v1[0]*v2[0] + v1[1]*v2[1] + ... + v1[n]*v2[n]
    double calculateDotProduct(const vector<double> &v1, const vector<double> &v2)
    {
        if (v1.size() != v2.size())
        {
            cerr << "Error: Vectors must be of the same size to calculate dot product." << endl;
            return 0.0;
        }

        double result = 0.0;
        for (int i = 0; i < v1.size(); i++)
        {
            result += v1[i] * v2[i];
        }
        return result;
    }

    // Calculating the cosine similarity between two vectors using the formula : cosine_similarity = dot_product(v1,v2) / (magnitude(v1) * magnitude(v2))
    double calculateCosineSimilarity(const vector<double> &v1, const vector<double> &v2)
    {
        if (v1.size() != v1.size())
        {
            cerr << "Error: The vectors must be of same size to calculate the cosine similarity." << endl;
            return 0.0;
        }
        double result = 0.0;
        double magnitude1 = 0.0, magnitude2 = 0.0;
        for (int i = 0; i < v1.size(); i++)
        {
            magnitude1 += v1[i] * v1[i];
            magnitude2 += v2[i] * v2[i];
        }
        magnitude1 = sqrt(magnitude1);
        magnitude2 = sqrt(magnitude2);
        if (magnitude1 == 0 || magnitude2 == 0)
        {
            cerr << "Error: One of the vectors has zero magnitude." << endl;
            return 0.0;
        }
        result = calculateDotProduct(v1, v2);
        return result / (magnitude1 * magnitude2);
    }

    // Searching the most similar record to the given vector intially based upon dot product later based upon the cosine similarityand returning the record with the highest similarity score.
    Record search(const vector<double> &query)
    {
        double bestSimilarity = INT_MIN;
        Record bestMatchRecord;
        for (auto it : storageForCoordinateSearch)
        {
            string id=it.first;

            double similarity = calculateCosineSimilarity(query, it.second);
            if (similarity > bestSimilarity)
            {
                bestSimilarity = similarity;
                bestMatchRecord = idTreeIndex[id];
            }
        }
        return bestMatchRecord;
    }

    // Saving the file data into the text file in the form of space seperate value first will be id then embedding array size and after that elements of embedding vector
    void saveToFile(const string &FileName)
    {
        // ----------------------------------------- Saving into text file -----------------------------
        // std::ofstream outFile(FileName);
        // if (!outFile)
        // {
        //     cerr << "Error: Could not open file for writing." << endl;
        //     return;
        // }
        // for (const auto &record : storage)
        // {
        //     outFile << record.id << " ";
        //     outFile << record.embedding.size() << " ";
        //     for (const auto &it : record.embedding)
        //     {
        //         outFile << it << " ";
        //     }
        //     outFile << "\n";
        // }
        // outFile.close();
        // cout << "Records saved to file: " << FileName << endl;
    }

    // Getting back the data from the text file and loading it in the ram storage.
    void loadFromFile(const string &FileName)
    {
        // ------------------------------------- Handling text file -----------------------------------
        // std::ifstream inFile(FileName);

        // if (!inFile)
        // {
        //     cerr << "Error: Could not open file for reading." << endl;
        //     return;
        // }
        // storage.clear();
        // while (inFile)
        // {
        //     Record r;
        //     int embeddingSize;
        //     inFile >> r.id >> embeddingSize;
        //     r.embedding.resize(embeddingSize);
        //     for (int i = 0; i < embeddingSize; i++)
        //     {
        //         inFile >> r.embedding[i];
        //     }
        //     if (inFile)
        //     {
        //         storage.push_back(r);
        //     }
        // }
        // inFile.close();
        // cout << "Records loaded from file: " << FileName << endl;
    }

    // Saving the data to the SQL in the form of string first column will be id and the second column will be embedding vector in the string format.
    void saveRecordToSQL(Record &r){

        // --------------------------------------------------------- FOR THE STRING FORMAT ---------------------------------------------------
        // Saving the record to SQL database in the string format rather than in binary format and chosen sqlite oveer normal text file for better performance and reliability.
        // std::stringstream ss;
        // for (int i = 0; i < r.embedding.size(); i++)
        // {
        //     ss << r.embedding[i];
        //     if (i < r.embedding.size() - 1)
        //     {
        //         ss << ",";
        //     }
        // }
        // string embeddingString = ss.str();

        // Code to save the record to SQL database using sqlite3 library will be implemented here in the future. For now, we are just printing the record to the console.
        // string sqlQuery = "INSERT OR REPLACE INTO records (id,embedding) VALUES (" + to_string(r.id) + ",'" + embeddingString + "');";
        // char *errorMessage;
        // int rc = sqlite3_exec(DB, sqlQuery.c_str(), NULL, 0, &errorMessage);
        // if (rc != SQLITE_OK)
        // {
        //     std::cerr << "SQL Insert Error: " << errorMessage << std::endl;
        //     sqlite3_free(errorMessage);
        // }
        // else
        // {
        //     std::cout << "Record " << r.id << " successfully secured in SQL storage!" << std::endl;
        // }

        // ---------------------------------------- END OF STRING FORMAT AND START OF BLOB FORMAT ---------------------------------------------------

        // Optimising the database by storing the data in BLOBs format that is binary format rather than that in the string format to reduce the latency and increase the performance of the database.
        if(r.db_id.empty()){
            generateMasterUUID(&(r.db_id)); // Generate a unique master UUID if db_id is not provided
        }
        
        string sqlQuery = "INSERT OR REPLACE INTO records (db_id, custom_id, metadata, embedding) VALUES(?,?,?,?);"; // Here we are sending ? ? as placeholder as the SQL will prepare the query in an database and we will directly insert BLOB in the database without specifying the datatype as string and then we will bind the values to the placeholders using sqlite3_bind functions.
        sqlite3_stmt *stmt;

        int rc = sqlite3_prepare_v2(DB, sqlQuery.c_str(), -1, &stmt, NULL);
        if (rc != SQLITE_OK)
        {
            cerr << "SQL Prepare Error: " << sqlite3_errmsg(DB) << endl;
            return;
        }
        // 2. Bind your variables to the placeholders based on index (starting from 1)
        // Bind ID to the 1st '?'
        sqlite3_bind_text(stmt, 1, r.db_id.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_text(stmt, 2, r.custom_id.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_text(stmt, 3, r.metadata.c_str(), -1, SQLITE_TRANSIENT);

        int totalBytes = r.embedding.size() * sizeof(double);
        // Bind the embedding vector as a BLOB to the 4th '?'
        sqlite3_bind_blob(stmt, 4, r.embedding.data(), totalBytes, SQLITE_TRANSIENT); // SQLITE_TRANSIENT tells SQLite to make its own copy of the data, so we can safely free or modify our original data after the call.

        // 3. Execute the stateme3nt
        rc = sqlite3_step(stmt);
        if (rc != SQLITE_DONE)
        {
            cerr << "Execution failed: " << sqlite3_errmsg(DB) << endl;
        }
        else
        {
            cout << "Record " << r.db_id << " successfully stored" << endl;
        }
        // 4. Always finalize your statement to prevent memory leaks
        sqlite3_finalize(stmt);
    }

    // Getting the data back from the SQL database and loading it in the ram storage of the program.
    void loadFromSQL(){
        // ------------------------------- WORKING WITH THE STRING FORMAT ------------------------------------------------------

        // Code to get the data back from the SQL database and load it in the ram
        // To get back the data from the SQL database and load it in the ram storage of the program.
        // string sqlQuery = "SELECT * FROM records;";
        // char *errorMessage;

        // It extracts the data from databases in the from of the string and then we will need to parse the string to get back the vector of doubles for the embedding of the record and then we will store the record in the ram storage of the program. The loadCallback function will be used as a callback function in the sqlite3_exec function to fetch the data from the SQL database and load it in the ram storage of the program.
        // int rc = sqlite3_exec(DB, sqlQuery.c_str(), loadCallback, &storage, &errorMessage);

        // if (rc != SQLITE_OK)
        // {
        //     cerr << "SQL Select Error: " << errorMessage << endl;
        //     sqlite3_free(errorMessage);
        // }
        // else
        // {
        //     cout << "Successfully synchronized " << storage.size() << " records from SQL to RAM!" << endl;
        // }

        // -------------------------------- WORKING WITH STRING FORMAT ENDS HERE AND STARTING WITH BLOB FORMAT ------------------------------------------------------

        idTreeIndex.clear();
        storageForCoordinateSearch.clear();

        string sqlQuery = "SELECT db_id,custom_id,metadata,embedding FROM records;";
        sqlite3_stmt *stmt;

        // Compiling our selected query
        int rc = sqlite3_prepare_v2(DB, sqlQuery.c_str(), -1, &stmt, NULL);
        if (rc != SQLITE_OK)
        {
            cerr << "SQL Prepare Error: " << sqlite3_errmsg(DB) << endl;
            return;
        }

        // Step through each row inside the SQLite file
        while (sqlite3_step(stmt) == SQLITE_ROW)
        {
            Record r;

            // 1. Extract String Fields from raw unsigned char pointers
            r.db_id = reinterpret_cast<const char *>(sqlite3_column_text(stmt, 0));       // Assuming the ID is stored as text in the database
            const char* customIdPtr= reinterpret_cast<const char *>(sqlite3_column_text(stmt, 1)); // Assuming the custom ID is stored as text in the database
            r.custom_id = customIdPtr ? customIdPtr : "";

            r.metadata = reinterpret_cast<const char *>(sqlite3_column_text(stmt, 2)); // Assuming the metadata is stored as text in the database

            // 2. Fetch the memory pointer of the raw BLOB data (Column 3)
            const void *rawBlob = sqlite3_column_blob(stmt, 3); // Assuming the embedding is stored as a BLOB in the database

            // Find out exactly how many bytes are stored in this BLOB cell
            int blobBytes = sqlite3_column_bytes(stmt, 2);

            // Calculate the total number of double elements inside those bytes
            int elementCount = blobBytes / sizeof(double);

            // 3. Zero-Copy RAM Mapping: Allocate room in our C++ vector
            r.embedding.resize(elementCount);

            // Copy the raw bytes directly from the SQLite internal cache into our vector memory space
            memcpy(r.embedding.data(), rawBlob, blobBytes);

            // Push our fully hydrated binary record into our primary RAM cache
            // 🚀 Hydrate the Tree Index (O(log N) insertion speed)
            idTreeIndex[r.db_id] = r;

            // 🚀 Hydrate the Dense Vector Space Array for scanning vector math speeds
            storageForCoordinateSearch.push_back({r.db_id, r.embedding});
        }

        // Close the statement bridge cleanly
        sqlite3_finalize(stmt);
        cout << "Successfully synchronized " << storageForCoordinateSearch.size() << " records from SQL Binary BLOBs to RAM!" << endl;
    }

    // Destructor to close the database connection when the object goes out of scope
    ~VectorDB()
    {
        if (DB)
        {
            sqlite3_close(DB);
            cout << "Database connection closed successfully!" << endl;
        }
    }
};
