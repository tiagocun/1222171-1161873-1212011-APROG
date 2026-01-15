/*
Realizador por:

Rui Monteiro (1222171)
Tiago Cunha (1161873)
Vasco Barbosa (1212011)
*/

#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <sqlite3ext.h> 
SQLITE_EXTENSION_INIT1

// Function to calculate Haversine distance in meters

double haversine(double lat1, double lon1, double lat2, double lon2)
{
    const double R = 6371000.0; // Earth radius in meters

    // Convert latitude and longitude from degrees to radians
    lat1 = lat1 * M_PI / 180.0;
    lon1 = lon1 * M_PI / 180.0;
    lat2 = lat2 * M_PI / 180.0;
    lon2 = lon2 * M_PI / 180.0;

    // Calculate differences
    double dlat = lat2 - lat1;
    double dlon = lon2 - lon1;

    // Haversine formula
    double a = sin(dlat / 2) * sin(dlat / 2) + cos(lat1) * cos(lat2) * sin(dlon / 2) * sin(dlon / 2);
    double c = 2 * atan2(sqrt(a), sqrt(1 - a));

    // Calculate Haversine distance
    double distance = R * c;

    return distance;
}

// Haversine Distance Function for SQLite
static void haversine_distance(
    sqlite3_context *context,
    int argc,
    sqlite3_value **argv
)
{
    // Check the number of arguments
    if (argc != 4) {
        sqlite3_result_error(context, "Invalid number of arguments. Expected 4.", -1);
        return;
    }

    // Extract latitude and longitude values from arguments
    double lat1 = sqlite3_value_double(argv[0]);
    double lon1 = sqlite3_value_double(argv[1]);
    double lat2 = sqlite3_value_double(argv[2]);
    double lon2 = sqlite3_value_double(argv[3]);

    // Calculate Haversine distance
    double result = haversine(lat1, lon1, lat2, lon2);

    // Set the result of the function
    sqlite3_result_double(context, result);
}

// SQLite extension initialization function
int sqlite3_extension_init(
    sqlite3 *db,
    char **pzErrMsg,
    const sqlite3_api_routines *pApi
)
{
    int rc = SQLITE_OK;
    SQLITE_EXTENSION_INIT2(pApi);

    // Register the haversine_distance function
    rc = sqlite3_create_function(
        db,                 // SQLite database handle
        "haversine_distance",   // Function name in SQL
        4,                  // Number of arguments
        SQLITE_UTF8 | SQLITE_DETERMINISTIC, // Flags
        NULL,               // User data (not used in this example)
        haversine_distance,    // Function implementation
        NULL,               // xStep function (not used)
        NULL                // xFinal function (not used)
    );

    if (rc != SQLITE_OK) {
        *pzErrMsg = sqlite3_mprintf("Failed to register haversine_distance function: %s", sqlite3_errmsg(db));
    }

    return rc;
}