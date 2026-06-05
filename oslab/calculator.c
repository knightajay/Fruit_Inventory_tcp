#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define MAX_STACK 100

// --- Stack Implementations ---
typedef struct {
    double data[MAX_STACK];
    int top;
} DoubleStack;

void pushD(DoubleStack* s, double val) {
    if (s->top < MAX_STACK - 1) {
        s->data[++(s->top)] = val;
    }
}

double popD(DoubleStack* s) {
    return s->data[(s->top)--];
}

double topD(DoubleStack* s) {
    return s->data[s->top];
}

int sizeD(DoubleStack* s) {
    return s->top + 1;
}

typedef struct {
    char data[MAX_STACK];
    int top;
} CharStack;

void pushC(CharStack* s, char val) {
    if (s->top < MAX_STACK - 1) {
        s->data[++(s->top)] = val;
    }
}

char popC(CharStack* s) {
    return s->data[(s->top)--];
}

char topC(CharStack* s) {
    return s->data[s->top];
}


// --- Operator Precedence Logic ---

// The Operator Precedence Table
// Indices: 0:+, 1:-, 2:*, 3:/, 4:(, 5:), 6:$
const char precedenceTable[7][7] = {
    { '>', '>', '<', '<', '<', '>', '>' }, // +
    { '>', '>', '<', '<', '<', '>', '>' }, // -
    { '>', '>', '>', '>', '<', '>', '>' }, // *
    { '>', '>', '>', '>', '<', '>', '>' }, // /
    { '<', '<', '<', '<', '<', '=', 'E' }, // (
    { '>', '>', '>', '>', 'E', '>', '>' }, // )
    { '<', '<', '<', '<', '<', 'E', 'A' }  // $
};

int getIndex(char op) {
    switch(op) {
        case '+': return 0;
        case '-': return 1;
        case '*': return 2;
        case '/': return 3;
        case '(': return 4;
        case ')': return 5;
        case '$': return 6;
        default: return -1;
    }
}

double applyOp(double a, double b, char op, int* errorFlag) {
    switch(op) {
        case '+': return a + b;
        case '-': return a - b;
        case '*': return a * b;
        case '/': 
            if(b == 0.0) {
                printf("Error: Division by zero\n");
                *errorFlag = 1;
                return 0;
            }
            return a / b;
        default: return 0;
    }
}

// Main evaluation function
double evaluateExpression(const char* expr, int* errorFlag) {
    DoubleStack values; values.top = -1;
    CharStack ops; ops.top = -1;
    
    // Create a local copy to append the '$' end marker
    char buffer[256];
    strncpy(buffer, expr, sizeof(buffer) - 2);
    buffer[sizeof(buffer) - 2] = '\0'; // ensure null termination
    strcat(buffer, "$");

    pushC(&ops, '$');

    int i = 0;
    while (buffer[i] != '\0' && !(*errorFlag)) {
        if (isspace(buffer[i])) {
            i++;
            continue;
        }

        if (isdigit(buffer[i])) {
            double val = 0;
            while (isdigit(buffer[i])) {
                val = (val * 10) + (buffer[i] - '0');
                i++;
            }
            pushD(&values, val);
        } else {
            char currentOp = buffer[i];
            char stackTop = topC(&ops);

            int r = getIndex(stackTop);
            int c = getIndex(currentOp);

            if (r == -1 || c == -1) {
                printf("Error: Invalid character '%c' in expression\n", currentOp);
                *errorFlag = 1;
                break;
            }

            char relation = precedenceTable[r][c];

            if (relation == '<') {
                pushC(&ops, currentOp);
                i++;
            } else if (relation == '>') {
                char op = popC(&ops);
                
                if (sizeD(&values) < 2) {
                    printf("Error: Invalid syntax\n");
                    *errorFlag = 1;
                    break;
                }
                
                double val2 = popD(&values);
                double val1 = popD(&values);
                
                double result = applyOp(val1, val2, op, errorFlag);
                pushD(&values, result);
            } else if (relation == '=') {
                popC(&ops); // Discard '('
                i++;
            } else if (relation == 'A') {
                break; // Parsing complete
            } else { // 'E'
                printf("Error: Mismatched parentheses or invalid syntax\n");
                *errorFlag = 1;
                break;
            }
        }
    }
    
    if (*errorFlag) return 0.0;
    return topD(&values);
}

int main() {
    const char* expressions[] = {
        "3 + 5 * 2",         // Expected: 13
        "( 3 + 5 ) * 2",     // Expected: 16
        "100 / ( 2 + 3 )",   // Expected: 20
        "10 - 2 * 3 + 4",    // Expected: 8
        "5 / 0"              // Expected: Division by zero error
    };
    
    int numExpressions = sizeof(expressions) / sizeof(expressions[0]);

    printf("--- Operator Precedence Desk Calculator (C) ---\n");
    for (int i = 0; i < numExpressions; i++) {
        int errorFlag = 0;
        double result = evaluateExpression(expressions[i], &errorFlag);
        
        if (!errorFlag) {
            printf("Expression: %s = %.2f\n", expressions[i], result);
        } else {
            printf("Expression: %s -> Failed to evaluate.\n", expressions[i]);
        }
    }

    return 0;
}
