#pragma once  // This prevents the multiple inclusion of the header file
// All header files should have this line at the top to avoid issues with multiple inclusions

// Header files are used to declare the structure of the data and the functions that will be used in the program
#include<vector>
#include <string>

using namespace std;

struct Record{
    string db_id; // Unique identifier for the record in the database (could be a UUID or any unique string)
    string custom_id; // User-defined identifier for the record (could be a movie title, username, etc.) optional
    string metadata; // Storing the data as the JSON string-Flexible JSON string (can hold movies, user profiles, etc.)
    vector<double>embedding; // Storing the embedding as a vector of doubles
};