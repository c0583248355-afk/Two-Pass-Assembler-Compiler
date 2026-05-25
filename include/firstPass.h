/* firstPass.h: Header file for the first pass of a two-pass assembler.
 * Defines constants, data structures, and function prototypes for processing assembly code.
 */

#ifndef FIRST_PASS_H
#define FIRST_PASS_H

/* Maximum line length for input assembly code */
#define MAX_LINE_LENGTH 82
/* Maximum length for a label name */
#define MAX_LABEL_LENGTH 31
/* Maximum length for an instruction name */
#define MAX_INSTRUCTION_LENGTH 10
/* Number of supported instructions */
#define INSTRUCTIONS_COUNT 16
/* Maximum number of addressing methods per instruction */
#define MAX_ADDRESSING_METHODS 4
/* Maximum number of operands per instruction */
#define MAX_OPERANDS 2

/* AddressingMethod: Enumerates possible operand addressing methods */
typedef enum {
    IMMEDIATE_ADDRESSING = 0, /* Immediate value (e.g., #5) */
    DIRECT_ADDRESSING = 1,    /* Direct label reference */
    MATRIX_ADDRESSING = 2,    /* Matrix access (e.g., label[rX][rY]) */
    REGISTER_ADDRESSING = 3   /* Register reference (e.g., r0-r7) */
} AddressingMethod;

/* Word: Structure for a single word in code or data image, stored as a linked list */
typedef struct Word {
    unsigned short value;     /* 10-bit word value */
    struct Word *next;       /* Pointer to next word in the list */
} Word;

/* InstructionInfo: Structure defining an instruction's metadata */
typedef struct {
    const char *name;                          /* Instruction name (e.g., "mov") */
    int opcode;                                /* Instruction opcode */
    int operand_count;                         /* Number of operands required */
    int src_addressing[MAX_ADDRESSING_METHODS]; /* Allowed source addressing methods */
    int dest_addressing[MAX_ADDRESSING_METHODS]; /* Allowed destination addressing methods */
} InstructionInfo;

/* Code Image: Linked list for encoded instructions */
extern Word *code_image;
/* Data Image: Linked list for encoded data */
extern Word *data_image;
/* Instruction Counter: Current instruction memory address */
extern int IC;
/* Data Counter: Current data memory address */
extern int DC;
/* Final Instruction Counter: Final IC value after first pass */
extern int ICF;
/* Final Data Counter: Final DC value after first pass */
extern int DCF;

/* Performs the first pass of the assembler, processing the input file */
int firstPass(const char *filename);

/* Adds a word to the specified image (code or data) linked list */
void addWord(Word **image, unsigned short value);

/* Frees the memory of the specified image linked list */
void freeImage(Word **image);

/* Resets global state for processing a new file */
void resetAssemblerState(void);

#endif
