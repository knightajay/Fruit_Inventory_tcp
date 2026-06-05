#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define MAX_MACROS 100
#define MAX_LINE_LEN 2048
#define MAX_NAME_LEN 128
#define MAX_VAL_LEN 512

// Structure to store the macro definitions
typedef struct {
    char name[MAX_NAME_LEN];
    char value[MAX_VAL_LEN];
} Macro;

Macro macros[MAX_MACROS];
int macro_count = 0;

// Helper function to determine if a character is part of a valid word (alphanumeric or underscore)
int is_word_char(char c) {
    return isalnum((unsigned char)c) || c == '_';
}

// Function to process a normal line of code and replace macros
void process_and_print_line(const char *input_line) {
    const char *cursor = input_line;
    
    while (*cursor != '\0') {
        int matched = 0;
        
        // Check if any macro matches at the current position
        for (int i = 0; i < macro_count; i++) {
            int len = strlen(macros[i].name);
            
            if (strncmp(cursor, macros[i].name, len) == 0) {
                // Ensure word boundaries so we don't replace substrings
                int boundary_before = (cursor == input_line) || !is_word_char(*(cursor - 1));
                int boundary_after = !is_word_char(*(cursor + len));
                
                if (boundary_before && boundary_after) {
                    // Match found! Print the replacement value
                    printf("%s", macros[i].value);
                    
                    // Advance the cursor past the macro name in the original line
                    cursor += len;
                    matched = 1;
                    break; // Move to the next word after processing this macro
                }
            }
        }
        
        // If no macro matched at this exact character, print the character and move forward
        if (!matched) {
            putchar(*cursor);
            cursor++;
        }
    }
}

int main() {
    char line[MAX_LINE_LEN];

    // Read standard input line by line
    while (fgets(line, sizeof(line), stdin)) {
        char *ptr = line;

        // Skip leading whitespace to check for $DEFINE
        while (isspace((unsigned char)*ptr)) ptr++;

        if (strncmp(ptr, "$DEFINE", 7) == 0) {
            ptr += 7; // Skip past "$DEFINE"
            
            // Skip spaces to get to the macro name
            while (isspace((unsigned char)*ptr)) ptr++;
            
            char name[MAX_NAME_LEN] = {0};
            int n = 0;
            // Extract macro name
            while (is_word_char(*ptr) && n < MAX_NAME_LEN - 1) {
                name[n++] = *ptr++;
            }
            
            // Skip spaces to get to the replacement pattern
            while (isspace((unsigned char)*ptr) && *ptr != '\n') ptr++;
            
            char value[MAX_VAL_LEN] = {0};
            int v = 0;
            // Extract replacement value (up to the newline)
            while (*ptr != '\0' && *ptr != '\n' && v < MAX_VAL_LEN - 1) {
                value[v++] = *ptr++;
            }
            
            // Trim trailing spaces from the value
            while (v > 0 && isspace((unsigned char)value[v-1])) {
                value[--v] = '\0';
            }

            // Save the macro to our array
            if (macro_count < MAX_MACROS) {
                strcpy(macros[macro_count].name, name);
                strcpy(macros[macro_count].value, value);
                macro_count++;
            }
        } else {
            // It's a standard line of code, process and print it
            process_and_print_line(line);
        }
    }

    return 0;
}
