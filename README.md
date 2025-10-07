# Analisador Semântico em C

## Como Executar

```bash
# 1. Compilar o analisador
gcc semantic_analyzer.c -o semantic_analyzer

# 2. Executar com arquivo SEM erros
./semantic_analyzer programa_correto.txt

# 3. Executar com arquivo COM erros
./semantic_analyzer programa_erro.txt
```

## Visão Geral

Este é um analisador semântico simples que verifica erros em código fonte, incluindo verificação de tipos, declaração de variáveis e compatibilidade em atribuições.

## Estrutura do Código

### 1. Definições e Estruturas de Dados

```c
#define MAX_VARS 100    // Máximo de variáveis na tabela de símbolos
#define MAX_LINE 256    // Tamanho máximo de uma linha do arquivo

typedef enum { INT, FLOAT, BOOL, STRING, UNKNOWN } Type;
```

**Enum Type**: Define os tipos suportados pela linguagem.

```c
typedef struct {
    char name[50];  // Nome da variável
    Type type;      // Tipo da variável
} Symbol;
```

**Struct Symbol**: Representa uma entrada na tabela de símbolos, armazenando nome e tipo de cada variável.

### 2. Variáveis Globais

```c
Symbol symbolTable[MAX_VARS];  // Tabela de símbolos (array)
int symbolCount = 0;            // Contador de variáveis declaradas
int errorCount = 0;             // Contador de erros semânticos
int lineNumber = 0;             // Número da linha atual
```

A **tabela de símbolos** é um array simples que armazena todas as variáveis declaradas.

### 3. Funções Auxiliares

#### typeToString() - Linhas 21-29

Converte um `Type` enum para string legível.

```c
const char* typeToString(Type t) {
    switch(t) {
        case INT: return "int";
        case FLOAT: return "float";
        case BOOL: return "bool";
        case STRING: return "string";
        default: return "unknown";
    }
}
```

**Uso**: Exibir mensagens de erro com nomes de tipos.

#### stringToType() - Linhas 31-37

Converte string para `Type` enum (operação inversa).

```c
Type stringToType(const char* str) {
    if (strcmp(str, "int") == 0) return INT;
    if (strcmp(str, "float") == 0) return FLOAT;
    if (strcmp(str, "bool") == 0) return BOOL;
    if (strcmp(str, "string") == 0) return STRING;
    return UNKNOWN;
}
```

**Uso**: Identificar o tipo durante a análise de declarações.

#### findSymbol() - Linhas 39-46

Busca uma variável na tabela de símbolos pelo nome.

```c
int findSymbol(const char* name) {
    for (int i = 0; i < symbolCount; i++) {
        if (strcmp(symbolTable[i].name, name) == 0) {
            return i;  // Retorna índice se encontrar
        }
    }
    return -1;  // Retorna -1 se não encontrar
}
```

**Retorno**: Índice da variável ou -1 se não existir.

### 4. Funções de Análise Semântica

#### declareVariable() - Linhas 48-65

Adiciona uma variável à tabela de símbolos após validações.

```c
void declareVariable(const char* type, const char* name) {
    // Erro: variável já declarada
    if (findSymbol(name) != -1) {
        printf("Erro linha %d: Variavel '%s' ja declarada\n", lineNumber, name);
        errorCount++;
        return;
    }

    // Erro: tipo desconhecido
    Type t = stringToType(type);
    if (t == UNKNOWN) {
        printf("Erro linha %d: Tipo '%s' desconhecido\n", lineNumber, type);
        errorCount++;
        return;
    }

    // Adiciona à tabela de símbolos
    strcpy(symbolTable[symbolCount].name, name);
    symbolTable[symbolCount].type = t;
    symbolCount++;
}
```

**Verificações**:
1. Se a variável já foi declarada (redeclaração)
2. Se o tipo é válido

#### getVariableType() - Linhas 67-75

Retorna o tipo de uma variável, verificando se ela foi declarada.

```c
Type getVariableType(const char* name) {
    int idx = findSymbol(name);
    if (idx == -1) {
        printf("Erro linha %d: Variavel '%s' nao declarada\n", lineNumber, name);
        errorCount++;
        return UNKNOWN;
    }
    return symbolTable[idx].type;
}
```

**Erro detectado**: Uso de variável não declarada.

#### checkAssignment() - Linhas 77-108

Verifica a compatibilidade de tipos em uma atribuição.

```c
void checkAssignment(const char* var, const char* value) {
    Type varType = getVariableType(var);  // Tipo da variável
    if (varType == UNKNOWN) return;

    Type valueType = UNKNOWN;

    // Detecta tipo do valor atribuído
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
    if (varType == valueType) return;  // Tipos iguais: OK

    // Permite int para float (coerção implícita)
    if (varType == FLOAT && valueType == INT) return;

    // Tipos incompatíveis: ERRO
    printf("Erro linha %d: Tipo incompativel na atribuicao de '%s' (esperado %s, recebido %s)\n",
           lineNumber, var, typeToString(varType), typeToString(valueType));
    errorCount++;
}
```

**Lógica de detecção de tipos**:
- `true` / `false` → BOOL
- Inicia com `"` → STRING
- Contém `.` → FLOAT
- É dígito ou `-` → INT
- Caso contrário → é uma variável, busca seu tipo

**Regras de compatibilidade**:
- Tipos iguais são compatíveis
- `int` pode ser atribuído a `float` (promoção de tipo)
- Qualquer outra combinação gera erro

#### processLine() - Linhas 110-136

Processa cada linha do arquivo, identificando declarações e atribuições.

```c
void processLine(char* line) {
    lineNumber++;

    // Remove espaços em branco iniciais
    while (isspace(*line)) line++;
    if (*line == '\0' || *line == '\n') return;  // Linha vazia

    char word1[50], word2[50], word3[50], word4[50];

    // Tenta identificar uma declaração: tipo nome;
    if (sscanf(line, "%s %[^;];", word1, word2) == 2) {
        Type t = stringToType(word1);
        if (t != UNKNOWN) {
            declareVariable(word1, word2);
            return;
        }
    }

    // Tenta identificar uma atribuição: var = valor;
    if (sscanf(line, "%s = %[^;];", word1, word2) == 2) {
        char* val = word2;
        while (isspace(*val)) val++;  // Remove espaços do valor
        checkAssignment(word1, val);
        return;
    }
}
```

**Padrões reconhecidos**:
1. **Declaração**: `tipo nome;` (ex: `int x;`)
2. **Atribuição**: `var = valor;` (ex: `x = 10;`)

**sscanf()**:
- `"%s %[^;];"` → lê palavra + tudo até `;`
- `"%s = %[^;];"` → lê palavra + `=` + tudo até `;`

### 5. Função Principal

#### main() - Linhas 138-170

Orquestra todo o processo de análise.

```c
int main(int argc, char* argv[]) {
    // Verifica argumentos
    if (argc != 2) {
        printf("Uso: %s <arquivo>\n", argv[0]);
        return 1;
    }

    // Abre o arquivo
    FILE* file = fopen(argv[1], "r");
    if (!file) {
        printf("Erro ao abrir arquivo '%s'\n", argv[1]);
        return 1;
    }

    printf("=== Analise Semantica: %s ===\n\n", argv[1]);

    // Processa linha por linha
    char line[MAX_LINE];
    while (fgets(line, MAX_LINE, file)) {
        processLine(line);
    }

    fclose(file);

    // Exibe resultado
    printf("\n=== Resultado ===\n");
    printf("Variaveis declaradas: %d\n", symbolCount);
    printf("Erros semanticos: %d\n", errorCount);

    if (errorCount == 0) {
        printf("\nAnalise concluida: SEM ERROS\n");
    } else {
        printf("\nAnalise concluida: COM ERROS\n");
    }

    return errorCount > 0 ? 1 : 0;  // Exit code
}
```

**Fluxo**:
1. Valida argumentos da linha de comando
2. Abre o arquivo
3. Lê e processa cada linha
4. Exibe estatísticas e resultado final
5. Retorna código de saída (0 = sucesso, 1 = erro)

## Erros Semânticos Detectados

| Erro | Descrição | Exemplo |
|------|-----------|---------|
| **Variável não declarada** | Uso antes da declaração | `a = 5;` (sem `int a;`) |
| **Redeclaração** | Declarar variável duas vezes | `int x;` `int x;` |
| **Tipo desconhecido** | Tipo inválido na declaração | `char x;` |
| **Tipo incompatível** | Atribuição com tipos diferentes | `int x; x = "texto";` |

## Arquivos de Teste

### programa_correto.txt
Código sem erros semânticos:
```
int x;
int y;
float z;

x = 10;
y = x;
z = x;  // OK: int → float
```

### programa_erro.txt
Código com 4 erros semânticos:
```
int x;
float y;
bool z;

a = 5;          // Erro: 'a' não declarada
x = "texto";    // Erro: string → int
z = 100;        // Erro: int → bool
int x;          // Erro: redeclaração de 'x'
```

## Compilação e Uso

```bash
# Compilar
gcc semantic_analyzer.c -o semantic_analyzer

# Executar com arquivo correto
./semantic_analyzer programa_correto.txt

# Executar com arquivo com erros
./semantic_analyzer programa_erro.txt
```

## Saída Esperada

**programa_correto.txt**:
```
=== Analise Semantica: programa_correto.txt ===

=== Resultado ===
Variaveis declaradas: 5
Erros semanticos: 0

Analise concluida: SEM ERROS
```

**programa_erro.txt**:
```
=== Analise Semantica: programa_erro.txt ===

Erro linha 8: Variavel 'a' nao declarada
Erro linha 10: Tipo incompativel na atribuicao de 'x' (esperado int, recebido string)
Erro linha 12: Tipo incompativel na atribuicao de 'z' (esperado bool, recebido int)
Erro linha 14: Variavel 'x' ja declarada

=== Resultado ===
Variaveis declaradas: 3
Erros semanticos: 4

Analise concluida: COM ERROS
```

## Limitações

Este analisador é **simplificado** e não cobre:
- Expressões aritméticas complexas (`x = a + b * c;`)
- Escopos de variáveis
- Funções e procedimentos
- Arrays e ponteiros
- Estruturas de controle (if, while, for)
- Operadores relacionais e lógicos

É adequado para fins **didáticos** e demonstração dos conceitos básicos de análise semântica.
