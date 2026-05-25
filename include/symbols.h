/* symbols.h: Header file for symbol table management in the assembler.
 * Defines structures, enumerations, and function prototypes for handling symbols,
 * external references, and backpatches to support assembler operations.
 * Ensures proper declaration of data structures and interfaces for symbol management.
 */

#ifndef SYMBOLS_H
#define SYMBOLS_H

/* Maximum length for a symbol name, including null terminator */
#define MAX_LABEL_LENGTH 31

/* SymbolType: Enumerates the types of symbols used in the assembler.
 * Defines categories for symbols based on their definition context.
 */
typedef enum {
	CODE,     /* Symbol defined in the code section (instructions) */
	DATA,     /* Symbol defined in the data section (.data, .string, .mat) */
	EXTERNAL  /* Symbol defined externally via .extern directive */
} SymbolType;

/* Symbol: Structure representing a symbol in the symbol table.
 * Stores the symbol's name, address, type, and entry status for use in assembly processing.
 */
typedef struct {
	char *name;         /* Name of the symbol */
	int address;        /* Memory address assigned to the symbol */
	SymbolType type;    /* Type of symbol (CODE, DATA, or EXTERNAL) */
	int is_entry;       /* Flag indicating if the symbol is an entry point (1 for true, 0 for false) */
} Symbol;

/* Backpatch: Structure for unresolved symbol references to be resolved in the second pass.
 * Stores the address and symbol name for references that require later resolution.
 */
typedef struct Backpatch {
	int address;          /* Memory address in code image needing resolution */
	char *symbol_name;    /* Name of the unresolved symbol */
	struct Backpatch *next; /* Pointer to the next backpatch entry in the linked list */
} Backpatch;

/* ExternalRef: Structure for external symbol references.
 * Tracks references to external symbols and their corresponding addresses.
 */
typedef struct ExternalRef {
	char *symbol_name;    /* Name of the external symbol */
	int address;          /* Memory address where the external symbol is referenced */
	struct ExternalRef *next; /* Pointer to the next external reference in the linked list */
} ExternalRef;

/* backpatch_list: Global linked list of unresolved symbol references.
 * Used to store backpatch entries for resolution during the second pass.
 */
extern Backpatch *backpatch_list;

/* Duplicates a string, allocating memory for a new copy.
 * Parameters:
 *   str - The input string to duplicate (const char *).
 * Returns:
 *   Pointer to the newly allocated string (char *), or NULL on memory allocation failure.
 */
char *my_strdup(const char *str);

/* Adds a new symbol to the symbol table.
 * Validates the symbol name and checks for duplicates before adding.
 * Parameters:
 *   name - The name of the symbol to add (const char *).
 *   address - The memory address of the symbol (int).
 *   type - The type of the symbol (CODE, DATA, or EXTERNAL) (SymbolType).
 * Returns:
 *   1 on success, 0 on failure (int).
 */
int addSymbol(const char *name, int address, SymbolType type);

/* Looks up a symbol by name or iterates through the symbol table.
 * Supports searching for a specific symbol or sequential iteration.
 * Parameters:
 *   name - The name of the symbol to find (const char *), or NULL to iterate.
 * Returns:
 *   Pointer to the found symbol (Symbol *), or NULL if not found or at end of iteration.
 */
Symbol *lookupSymbol(const char *name);

/* Resets the symbol table iterator for traversal.
 * Prepares the iterator to start from the beginning of the symbol table.
 * Parameters:
 *   None.
 * Returns:
 *   None (void).
 */
void resetSymbolIterator(void);

/* Marks a symbol as an entry point.
 * Validates the symbol name and ensures it exists before marking.
 * Parameters:
 *   name - The name of the symbol to mark as entry (const char *).
 *   line_number - Current line number for error reporting (int).
 * Returns:
 *   None (void). Prints error messages if the symbol is invalid or not found.
 */
void setEntrySymbol(const char *name, int line_number);

/* Adds an external reference to the external references list.
 * Validates the symbol name and allocates memory for the reference.
 * Parameters:
 *   symbol_name - The name of the external symbol (const char *).
 *   address - The memory address where the symbol is referenced (int).
 * Returns:
 *   None (void). Exits on memory allocation failure or prints errors for invalid names.
 */
void addExternalRef(const char *symbol_name, int address);

/* Iterates through external references.
 * Supports sequential access to external references for processing.
 * Parameters:
 *   current - The current external reference node (ExternalRef *), or NULL to start iteration.
 * Returns:
 *   Pointer to the next external reference (ExternalRef *), or NULL if at the end.
 */
ExternalRef *lookupExternalRef(ExternalRef *current);

/* Resets the external reference iterator for traversal.
 * Prepares the iterator to start from the beginning of the external references list.
 * Parameters:
 *   None.
 * Returns:
 *   None (void).
 */
void resetExternalRefIterator(void);

/* Adds a backpatch entry for an unresolved symbol reference.
 * Validates the symbol name and allocates memory for the backpatch.
 * Parameters:
 *   address - The memory address requiring backpatching (int).
 *   symbol_name - The name of the unresolved symbol (const char *).
 * Returns:
 *   None (void). Exits on memory allocation failure or prints errors for invalid names.
 */
void addBackpatch(int address, const char *symbol_name);

/* Frees all backpatch entries.
 * Deallocates memory for the backpatch list, including symbol names.
 * Parameters:
 *   None.
 * Returns:
 *   None (void). Sets the backpatch list to NULL after freeing.
 */
void freeBackpatches(void);

/* Frees all symbols in the symbol table.
 * Deallocates memory for the symbol table, including symbol names, and resets the symbol count.
 * Parameters:
 *   None.
 * Returns:
 *   None (void). Sets the symbol table to NULL after freeing.
 */
void freeSymbols(void);

/* Frees all external references.
 * Deallocates memory for the external references list, including symbol names.
 * Parameters:
 *   None.
 * Returns:
 *   None (void). Sets the external references list to NULL after freeing.
 */
void freeExternalRefs(void);

/* Prints debug messages with variable arguments.
 * Outputs formatted debug messages if DEBUG is defined.
 * Parameters:
 *   format - Format string for the debug message (const char *).
 *   ... - Variable arguments for the format string.
 * Returns:
 *   None (void).
 */
void debugPrint(const char *format, ...);

#endif /* SYMBOLS_H */
