/**
 * code from https://medium.com/@duthujoe/sqlite-c-a-beginners-guide-243beb3fb3de
 */
#include <stdio.h>
#include <sqlite3.h>



sqlite3* db;

//open the database
void openDB(char const *filename, sqlite3* database)
{
    int opened = sqlite3_open(filename, &database);
    if(opened){ // check if opening the database is successful
        printf("Database could not be opened %s \n", sqlite3_errmsg(database));
    } else {
        printf("opened database successfuly \n");
        db = database;
    }
}

void createTable(sqlite3* database){
    char* errMsg;
    char* sql = (char*) "CREATE TABLE IF NOT EXISTS STUDENT(" 
                "ID INT PRIMARY KEY NOT NULL,"
                "FIRST_NAME TEXT NOT NULL,"
                "LAST_NAME TEXT NOT NULL,"
                "EMAIL TEXT NOT NULL)";

    int rc = sqlite3_exec(database, sql, NULL, 0, &errMsg);
    if(rc != SQLITE_OK){
        printf("Error in executing SQL: %s \n", errMsg);
        //free the error message
        sqlite3_free(errMsg);
    } else {
        printf("table STUDENT made successfully\n");
        
    }                
}

void insertData(sqlite3* db){
    char* errMsg;
    char* sql = (char*) "INSERT INTO STUDENT (ID, FIRST_NAME, LAST_NAME, EMAIL) "
                "VALUES(1, 'John', 'Doe', 'john@doe.com'),"
                "(2, 'Peter', 'Griffin', 'peter@griffin.com'),"
                "(3, 'Homer', 'Simpson', 'homer@simpson.com')";

    
    int rc = sqlite3_exec(db, sql, NULL, 0, &errMsg);
    if(rc != SQLITE_OK) {
        printf("error occured %s\n", errMsg);
        sqlite3_free(errMsg);
    } else {
        printf("operation insert successful \n");
    }
}

void deleteData(sqlite3* db){
    char* errMsg;
    char* sql = (char*) "DELETE FROM 'STUDENT'  WHERE ID=2; ";
    
    int rc = sqlite3_exec(db, sql, NULL, 0, &errMsg);
    if(rc != SQLITE_OK) {
        printf("error occured %s\n", errMsg);
        sqlite3_free(errMsg);
    } else {
        printf("deleted record successfully \n");
    }
}

void updateData(sqlite3* db){
    char* errMsg;
    char* sql = (char*) "UPDATE 'STUDENT' SET EMAIL = 'random@gmail.com' WHERE ID=2; ";
    
    int rc = sqlite3_exec(db, sql, NULL, 0, &errMsg);
    if(rc != SQLITE_OK) {
        printf("error occured %s\n", errMsg);
        sqlite3_free(errMsg);
    } else {
        printf("updated record successfully \n");
    }
}

//reading data
//using callback functions

//callback function
//this function is called through every each row
int callback(void *data, int count, char **argv, char **columnNames){
    //1st parameter of this function is received from 4th parameter of sqlite3_exec
    //count -> is the number of columns
    //columnNames ->  array of pointers to strings where each entry represents the name of corresponding result column as obtained
    //argv -> array of pointers to strings obtained as if from [sqlite3_column_text()]

   int i;
   for(i = 0; i<count; i++) {
      printf("Col: %s = %s\n", columnNames[i], argv[i]);
   }
   printf("\n");
   return 0;
}

void readData(sqlite3* db)
{
char* errMsg = 0;
    char* sql = (char*) "SELECT * FROM 'STUDENT'";

    int rc = sqlite3_exec(db, sql, callback, 0, &errMsg);
    if(rc != SQLITE_OK){
        printf("Error in executing SQL: %s \n", errMsg);
        sqlite3_free(errMsg);
    } else {
        printf("read data successfully \n");
        
    }
}

void readDataStmt(sqlite3* db)
{
    char* sql = (char*) "SELECT * FROM 'STUDENT'; ";
                
    sqlite3_stmt* stmt;
    int rc = sqlite3_prepare_v2(db, sql, -1, &stmt, NULL);
    // db -> database connection
    // sql -> statement to be ran
    // -1 ->if negative, then sql is read up to the first zero terminator. If positive, then it is the number of bytes read from sql.  ^If zero, then no prepared statement is generated.
    // &stmt -> the sqlite3_stmt
    if(rc != SQLITE_OK){
        printf("error occurred: %s", sqlite3_errmsg(db));
    } else {
       
        int NoOfCols = sqlite3_column_count(stmt); //get the number of columns in the table
        bool done = false;
        while(!done){ //while we are still reading rows from the table
            switch(sqlite3_step(stmt)){
            case SQLITE_ROW: //case sqlite3_step has another row ready
                for(int i=0; i<NoOfCols; i++){ //iterate through the columns and get data for each column

                    const  char* colName =  sqlite3_column_name(stmt, i); //get the column name
                    const unsigned char* text = sqlite3_column_text(stmt, i); //get the value from at that column as text
                    printf("Col: %s = %s \n", colName, text);
                    
                }
                printf("\n");
                
                break;
            case SQLITE_DONE: //case sqlite3_step() has finished executing
                printf("done reading all rows \n");
                sqlite3_finalize(stmt); //destroy the prepared statement object
                done = true;
                break;

        }

        }

    }
}


int main(int, char**){
    char const *filename = "db.sqlite3";
    openDB(filename,  db);
    createTable(db); 
    insertData(db);

    printf("\n\n#####################\n readData() \n###################### \n\n");
    readData(db);
    printf("\n\n#####################\n readDataStmt() \n###################### \n\n");
    readDataStmt(db);

    sqlite3_close(db); // close the database
    printf("closed database successfuly \n");
    return 0;
      
}