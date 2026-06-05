#include <stdio.h>
#include <stdbool.h>
#include <string.h>

// Global pointer to track our current position in the input string
const char *cursor;

// Function prototypes for our non-terminals
bool S();
bool A();

// Helper function to match terminal characters
bool match(char expected) {
    if (*cursor == expected) {
        cursor++; // Consume the character and advance the pointer
        return true;
    }
    return false;
}

// Rule 1: S -> a A b
bool S() {
    const char *temp = cursor; // Save position for backtracking

    if (match('a') && A() && match('b')) {
        return true;
    }

    // Backtrack if the rule fails
    cursor = temp;
    return false;
}

// Rule 2: A -> c A | d
bool A() {
    const char *temp = cursor; // Save position for backtracking
    
    // First alternative: A -> c A
    if (match('c') && A()) {
        return true;
    }
    
    // Backtrack if the first alternative fails
    cursor = temp; 
    
    // Second alternative: A -> d
    if (match('d')) {
        return true;
    }
    
    return false;
}

int main() {
    char input[100];
    
    printf("Grammar Rules:\n");
    printf("1. S -> a A b\n");
    printf("2. A -> c A | d\n\n");
    
    printf("Enter a string to parse (e.g., adb, acdb, accdb): ");
    if (scanf("%99s", input) != 1) {
        printf("Error reading input.\n");
        return 1;
    }
    
    // Point the cursor to the beginning of the input string
    cursor = input;
    
    // The string is valid if it satisfies rule S() AND we have reached the end of the string (\0)
    if (S() && *cursor == '\0') {
        printf("\nResult: String \"%s\" is ACCEPTED by the grammar.\n", input);
    } else {
        printf("\nResult: String \"%s\" is REJECTED by the grammar.\n", input);
    }
    
    return 0;
}
