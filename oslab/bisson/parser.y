%{
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void yyerror(const char *s);
int yylex(void);

/* --- Symbol Table Setup --- */
#define MAX_SYMBOLS 100

struct Symbol {
    char name[50];
    char type[10];
} sym_table[MAX_SYMBOLS];

int sym_count = 0;
char current_type[10]; // Holds the current type (int or short) during parsing

/* Function to add an identifier to the table */
void add_symbol(const char* name, const char* type) {
    if (sym_count < MAX_SYMBOLS) {
        strcpy(sym_table[sym_count].name, name);
        strcpy(sym_table[sym_count].type, type);
        sym_count++;
    } else {
        printf("Symbol table is full!\n");
    }
}

/* Function to print the table */
void print_table() {
    printf("\n--- Symbol Table ---\n");
    printf("%-15s | %s\n", "Identifier", "Type");
    printf("--------------------------\n");
    for(int i = 0; i < sym_count; i++) {
        printf("%-15s | %s\n", sym_table[i].name, sym_table[i].type);
    }
    printf("\n");
}
%}

/* Define the union to hold token values (like the string for 'id') */
%union {
    char str[50];
}

/* Define tokens */
%token <str> ID
%token INT SHORT

%%

/* Allow multiple declaration lines until EOF */
Program : Program D 
        | D
        ;

/* D -> T L ; */
D : T L ';' 
  ;

/* T -> i | s */
T : INT   { strcpy(current_type, "int"); }
  | SHORT { strcpy(current_type, "short"); }
  ;

/* L -> id | id , L */
L : ID        { add_symbol($1, current_type); }
  | ID ',' L  { add_symbol($1, current_type); }
  ;

%%

void yyerror(const char *s) {
    fprintf(stderr, "Parse error: %s\n", s);
}

int main(void) {
    printf("Enter declarations (e.g., int x, y2;). Press Ctrl+D when finished:\n");
    yyparse();
    
    // Print the collected symbol table after parsing is complete
    print_table();
    return 0;
}
