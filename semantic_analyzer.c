#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define MAX_VARS 100
#define MAX_LINE 256

typedef enum { INT, FLOAT, BOOL, STRING, UNKNOWN } Type;

typedef struct {
    char name[50];
    Type type;
} Symbol;

Symbol symbolTable[MAX_VARS];
int symbolCount = 0;
int errorCount = 0;
int lineNumber = 0;

const char* typeToString(Type t) {
    switch(t) {
        case INT: return "int";
        case FLOAT: return "float";
        case BOOL: return "bool";
        case STRING: return "string";
        default: return "unknown";
    }
}

Type stringToType(const char* str) {
    if (strcmp(str, "int") == 0) return INT;
    if (strcmp(str, "float") == 0) return FLOAT;
    if (strcmp(str, "bool") == 0) return BOOL;
    if (strcmp(str, "string") == 0) return STRING;
    return UNKNOWN;
}

int findSymbol(const char* name) {
    for (int i = 0; i < symbolCount; i++) {
        if (strcmp(symbolTable[i].name, name) == 0) {
            return i;
        }
    }
    return -1;
}

void declareVariable(const char* type, const char* name) {
    if (findSymbol(name) != -1) {
        printf("Erro linha %d: Variavel '%s' ja declarada\n", lineNumber, name);
        errorCount++;
        return;
    }

    Type t = stringToType(type);
    if (t == UNKNOWN) {
        printf("Erro linha %d: Tipo '%s' desconhecido\n", lineNumber, type);
        errorCount++;
        return;
    }

    strcpy(symbolTable[symbolCount].name, name);
    symbolTable[symbolCount].type = t;
    symbolCount++;
}

Type getVariableType(const char* name) {
    int idx = findSymbol(name);
    if (idx == -1) {
        printf("Erro linha %d: Variavel '%s' nao declarada\n", lineNumber, name);
        errorCount++;
        return UNKNOWN;
    }
    return symbolTable[idx].type;
}

void checkAssignment(const char* var, const char* value) {
    Type varType = getVariableType(var);
    if (varType == UNKNOWN) return;

    Type valueType = UNKNOWN;

    // Detecta tipo do valor
    if (strcmp(value, "true") == 0 || strcmp(value, "false") == 0) {
        valueType = BOOL;
    } else if (value[0] == '"') {
        valueType = STRING;
    } else if (strchr(value, '.') != NULL) {
        valueType = FLOAT;
    } else if (isdigit(value[0]) || value[0] == '-') {
        valueType = INT;
    } else {
        // É uma variável
        valueType = getVariableType(value);
    }

    if (valueType == UNKNOWN) return;

    // Verifica compatibilidade
    if (varType == valueType) return;

    // Permite int para float
    if (varType == FLOAT && valueType == INT) return;

    printf("Erro linha %d: Tipo incompativel na atribuicao de '%s' (esperado %s, recebido %s)\n",
           lineNumber, var, typeToString(varType), typeToString(valueType));
    errorCount++;
}

void processLine(char* line) {
    lineNumber++;

    // Remove espaços em branco
    while (isspace(*line)) line++;
    if (*line == '\0' || *line == '\n') return;

    char word1[50], word2[50], word3[50], word4[50];

    // Declaração: tipo nome;
    if (sscanf(line, "%s %[^;];", word1, word2) == 2) {
        Type t = stringToType(word1);
        if (t != UNKNOWN) {
            declareVariable(word1, word2);
            return;
        }
    }

    // Atribuição: var = valor;
    if (sscanf(line, "%s = %[^;];", word1, word2) == 2) {
        // Remove espaços
        char* val = word2;
        while (isspace(*val)) val++;
        checkAssignment(word1, val);
        return;
    }
}

int main(int argc, char* argv[]) {
    if (argc != 2) {
        printf("Uso: %s <arquivo>\n", argv[0]);
        return 1;
    }

    FILE* file = fopen(argv[1], "r");
    if (!file) {
        printf("Erro ao abrir arquivo '%s'\n", argv[1]);
        return 1;
    }

    printf("=== Analise Semantica: %s ===\n\n", argv[1]);

    char line[MAX_LINE];
    while (fgets(line, MAX_LINE, file)) {
        processLine(line);
    }

    fclose(file);

    printf("\n=== Resultado ===\n");
    printf("Variaveis declaradas: %d\n", symbolCount);
    printf("Erros semanticos: %d\n", errorCount);

    if (errorCount == 0) {
        printf("\nAnalise concluida: SEM ERROS\n");
    } else {
        printf("\nAnalise concluida: COM ERROS\n");
    }

    return errorCount > 0 ? 1 : 0;
}
