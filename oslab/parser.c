#include <stdio.h>
#include <ctype.h>

// Global variables for parsing
char lookahead;
const char *cursor;
int has_error = 0;

// Function prototypes for non-terminals
void D(void);
void T(void);
void L(void);
void K(void);

// Marks that a syntax error has occurred
void error() {
    has_error = 1;
}

// Advances to the next non-whitespace character in the input
void nextToken() {
    // Skip whitespace
    while (*cursor == ' ' || *cursor == '\t' || *cursor == '\n') {
        cursor++;
    }
    lookahead = *cursor;
    if (*cursor != '\0') {
        cursor++;
    }
}

// Checks if the current token matches the expected token
void match(char expected) {
    if (has_error) return; // Stop parsing if an error already occurred
    
    if (lookahead == expected) {
        nextToken();
    } else {
        error();
    }
}

// D -> T L ;
void D() {
    if (has_error) return;
    T();
    L();
    match(';');
}

// T -> i | s
void T() {
    if (has_error) return;
    
    if (lookahead == 'i') {
        match('i');
    } else if (lookahead == 's') {
        match('s');
    } else {
        error(); // Invalid type token
    }
}

// L -> v K
void L() {
    if (has_error) return;
    match('v');
    K();
}

// K -> , v K | Ɛ
void K() {
    if (has_error) return;
    
    if (lookahead == ',') {
        match(',');
        match('v');
        K();
    }
    // Epsilon (Ɛ) transition: if it's not a comma, do nothing and return safely.
}

// Wrapper to initialize parsing for a given string
void parse(const char *input) {
    cursor = input;
    has_error = 0;
    
    nextToken(); // Fetch the first token
    
    D(); // Start parsing from the start symbol
    
    // A successful parse means no errors and the whole string was consumed
    if (!has_error && lookahead == '\0') {
        printf("[SUCCESS] \"%s\" is valid.\n", input);
    } else {
        printf("[ERROR]   \"%s\" is invalid.\n", input);
    }
}

int main() {
    printf("--- Valid Strings ---\n");
    parse("i v ;");
    parse("s v ;");
    parse("i v , v ;");
    parse("s v , v , v ;");
    
    printf("\n--- Invalid Strings ---\n");
    parse("i v , ;");      // Error: missing 'v' after comma
    parse("v ;");          // Error: missing type 'i' or 's'
    parse("i v v ;");      // Error: missing comma between 'v's
    parse("s v , v");      // Error: missing semicolon at the end
    parse("x v ;");        // Error: invalid type 'x'
    
    return 0;
}
