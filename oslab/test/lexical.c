#include <stdio.h>
#include <string.h>
#include <ctype.h>

// Define a structure to map mnemonics to their token and decimal values
typedef struct {
    char mnemonic[10];
    char token_value[20];
    int decimal_number;
} Instruction;

// Initialize the lookup table with 3 mnemonics
Instruction opcode_table[3] = {
    {"ADD", "TOKEN_ADD", 10},
    {"SUB", "TOKEN_SUB", 20},
    {"MOV", "TOKEN_MOV", 30}
};

// Function to perform lexical analysis on an input string
void lexical_analyze(char *input) {
    char buffer[20];
    int i = 0, j = 0;

    printf("Input Source: '%s'\n\n", input);
    printf("%-15s %-15s %-10s\n", "Lexeme", "Token Value", "Decimal");
    printf("-------------------------------------------\n");

    while (input[i] != '\0') {
        // Skip whitespaces and tabs
        if (isspace(input[i])) {
            i++;
            continue;
        }

        // If a letter is found, extract the whole word
        if (isalpha(input[i])) {
            j = 0;
            // Read until a non-alphabet character is encountered
            while (isalpha(input[i]) && input[i] != '\0') {
                // Convert to uppercase for case-insensitive matching
                buffer[j++] = toupper(input[i++]); 
            }
            buffer[j] = '\0'; // Null-terminate the string

            // Search for the extracted word in the opcode table
            int found = 0;
            for (int k = 0; k < 3; k++) {
                if (strcmp(buffer, opcode_table[k].mnemonic) == 0) {
                    printf("%-15s %-15s %-10d\n", buffer, opcode_table[k].token_value, opcode_table[k].decimal_number);
                    found = 1;
                    break;
                }
            }

            // If it's not one of our 3 mnemonics
            if (!found) {
                printf("%-15s %-15s %-10s\n", buffer, "TOKEN_UNKNOWN", "N/A");
            }
        } else {
            // Handle unexpected symbols (e.g., punctuation or numbers in this basic version)
            printf("%-15c %-15s %-10s\n", input[i], "TOKEN_INVALID", "N/A");
            i++;
        }
    }
}

int main() {
    // Test input string containing our mnemonics, varying cases, and an unknown code
    char source_code[] = "ADD sub MOV JMP add";
    
    lexical_analyze(source_code);
    
    return 0;
}
