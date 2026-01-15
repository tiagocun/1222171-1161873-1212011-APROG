/*
Realizado por:

Rui Monteiro (1222171)
Tiago Cunha (1161873)
Vasco Barbosa (1212011)
*/

#include <stdio.h>
#include <string.h>
#include <sqlite3.h>
#include <math.h>

int main(int argc, char const *argv[])
{

    sqlite3 *db;
    char *err_msg = 0;

    int rc = sqlite3_open("map.db", &db);

    if (rc != SQLITE_OK)
    {

        fprintf(stderr, "Cannot open database: %s\n", sqlite3_errmsg(db));
        sqlite3_close(db);

        return 1;
    }

    // *****************Create database and tables*****************

    char *sql = "DROP TABLE IF EXISTS nodes;"
                "DROP TABLE IF EXISTS nodes_tags;"
                "DROP TABLE IF EXISTS ways;"
                "DROP TABLE IF EXISTS ways_tags;"
                "DROP TABLE IF EXISTS ways_nodes;"
                "CREATE TABLE nodes(id text PRIMARY KEY not null, lat numeric, lon numeric);"
                "CREATE TABLE nodes_tags(node_id text, k text, v text);"
                "CREATE TABLE ways(id text PRIMARY KEY not null);"
                "CREATE TABLE ways_tags(way_id text, k text, v text);"
                "CREATE TABLE ways_nodes(way_id text, node_id text);";

    rc = sqlite3_exec(db, sql, 0, 0, &err_msg);

    if (rc != SQLITE_OK)
    {

        fprintf(stderr, "SQL error: %s\n", err_msg);

        sqlite3_free(err_msg);
        sqlite3_close(db);

        return 1;
    }

    enum e_mode
    {
        unknown,
        node,
        way
    };
    enum e_mode mode = unknown;

    // *****************List of all used variables*****************

    char line[1024];
    char insert_node_sql[256];
    char insert_way_sql[256];
    char insert_tag_sql[256];
    char insert_way_tag_sql[256];
    char insert_way_node_sql[256];
    int line_no = 0;
    unsigned long long int way_id;
    unsigned long long int node_id;
    char *k, *v;
    double lat = 0.0, lon = 0.0;

    FILE *fp;
    fp = fopen("map.osm", "r");

    while (!feof(fp))
    {
        fgets(line, sizeof(line), fp);
        line_no++;

        // *****************Reads and inserts data into database*****************

        if (strstr(line, "<node "))
        {
            char *pchar;
            printf("Inserting node data...\n");
            mode = node;

            // Read node id.
            pchar = strstr(line, "node id=");
            while (*pchar != '"')
                pchar++;

            sscanf(pchar + 1, "%llu", &node_id);

            // Read latitude.
            pchar = strstr(line, "lat=");
            while (*pchar != '"')
                pchar++;

            sscanf(pchar + 1, "%lf", &lat);

            // Read longitude.
            pchar = strstr(line, "lon=");
            while (*pchar != '"')
                pchar++;

            sscanf(pchar + 1, "%lf", &lon);

            sprintf(insert_node_sql, "INSERT INTO nodes (id, lat, lon) VALUES (%llu, %lf, %lf);", node_id, lat, lon);

            rc = sqlite3_exec(db, insert_node_sql, 0, 0, &err_msg);

            if (rc != SQLITE_OK)
            {
                fprintf(stderr, "SQL error in nodes table: %s\n", err_msg);
                sqlite3_free(err_msg);
            }

            printf("Inserting data into nodes table...\n");
        }
        else if (strstr(line, "<way "))
        {
            char *pchar;
            printf("Inserting way data...\n");
            mode = way;

            pchar = strstr(line, "way id=");
            while (*pchar != '"')
                pchar++;

            sscanf(pchar + 1, "%llu", &way_id);

            sprintf(insert_way_sql, "INSERT INTO ways (id) VALUES (%llu);", way_id);

            rc = sqlite3_exec(db, insert_way_sql, 0, 0, &err_msg);

            if (rc != SQLITE_OK)
            {
                fprintf(stderr, "SQL error in ways table: %s\n", err_msg);
                sqlite3_free(err_msg);
            }

            printf("Inserting data into ways table...\n");
        }
        else if (strstr(line, "<tag") && mode == node)
        {
            char *k, *v;

            char *k_pos = strstr(line, "k=");
            char *v_pos = strstr(line, "v=");

            if (k_pos && v_pos)
            {
                k_pos += 3;
                v_pos += 3;

                char *k_end = strchr(k_pos, '\"');
                char *v_end = strchr(v_pos, '\"');

                if (k_end && v_end)
                {
                    *k_end = '\0';
                    *v_end = '\0';

                    k = k_pos;
                    v = v_pos;

                    sqlite3_stmt *stmt;
                    const char *sql = "INSERT INTO nodes_tags (node_id, k, v) VALUES (?, ?, ?);";
                    rc = sqlite3_prepare_v2(db, sql, -1, &stmt, 0);

                    if (rc == SQLITE_OK)
                    {
                        sqlite3_bind_int64(stmt, 1, node_id);
                        sqlite3_bind_text(stmt, 2, k, -1, SQLITE_STATIC);
                        sqlite3_bind_text(stmt, 3, v, -1, SQLITE_STATIC);
                        rc = sqlite3_step(stmt);

                        if (rc != SQLITE_DONE)
                        {
                            fprintf(stderr, "SQL error in nodes_tags table: %s\n", sqlite3_errmsg(db));
                        }
                        sqlite3_finalize(stmt);
                    }
                    else
                    {
                        fprintf(stderr, "SQL error in preparing statement: %s\n", sqlite3_errmsg(db));
                    }
                }
            }

            printf("Inserting data into nodes_tags table...\n");
        }
        else if (strstr(line, "<tag") && mode == way)
        {
            char *k_way, *v_way;

            char *k_way_pos = strstr(line, "k=");
            char *v_way_pos = strstr(line, "v=");

            if (k_way_pos && v_way_pos)
            {
                k_way_pos += 3;
                v_way_pos += 3;

                char *k_way_end = strchr(k_way_pos, '\"');
                char *v_way_end = strchr(v_way_pos, '\"');

                if (k_way_end && v_way_end)
                {
                    *k_way_end = '\0';
                    *v_way_end = '\0';

                    k = k_way_pos;
                    v = v_way_pos;

                    sqlite3_stmt *stmt;
                    const char *sql = "INSERT INTO ways_tags (way_id, k, v) VALUES (?, ?, ?);";
                    rc = sqlite3_prepare_v2(db, sql, -1, &stmt, 0);

                    if (rc == SQLITE_OK)
                    {
                        sqlite3_bind_int64(stmt, 1, way_id);
                        sqlite3_bind_text(stmt, 2, k, -1, SQLITE_STATIC);
                        sqlite3_bind_text(stmt, 3, v, -1, SQLITE_STATIC);
                        rc = sqlite3_step(stmt);

                        if (rc != SQLITE_DONE)
                        {
                            fprintf(stderr, "SQL error in nodes_tags table: %s\n", sqlite3_errmsg(db));
                        }
                        sqlite3_finalize(stmt);
                    }
                    else
                    {
                        fprintf(stderr, "SQL error in preparing statement: %s\n", sqlite3_errmsg(db));
                    }
                }
            }

            printf("Inserting data into ways_tags table...\n");
        }
        else if (strstr(line, "<nd") && mode == way)
        {
            unsigned long long int ref;
            char *pchar_ref = strstr(line, "ref=");
            if (pchar_ref)
            {
                pchar_ref += 5;
                sscanf(pchar_ref, "%llu", &ref);
                sprintf(insert_way_node_sql, "INSERT INTO ways_nodes (way_id, node_id) VALUES (%llu, %llu);", way_id, ref);

                rc = sqlite3_exec(db, insert_way_node_sql, 0, 0, &err_msg);

                if (rc != SQLITE_OK)
                {
                    fprintf(stderr, "SQL error in way_nodes: %s\n", err_msg);
                    sqlite3_free(err_msg);
                }

                printf("Inserting data into ways_nodes table...\n");
            }
        }
    }

    fclose(fp);
    sqlite3_close(db);
    printf("Database created successfully!\n");

    return 0;
}