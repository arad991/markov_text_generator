#include <string.h> // For strlen(), strcmp(), strcpy()
#include "markov_chain.h"

#define MAX(X, Y) (((X) < (Y)) ? (Y) : (X))

#define EMPTY (-1)
#define BOARD_SIZE 100
#define MAX_GENERATION_LENGTH 60

#define DICE_MAX 6
#define NUM_OF_TRANSITIONS 20
#define INVALID_NUM_OF_ARGS_USAGE_MSG "Usage: Invalid number of parameters."
#define THREE_ARGS 3
#define TEN_BASE 10
#define SEED_ARG 1
#define NUM_PATHS_TO_CREATE_ARG 2
#define START_WALK "Random Walk %d: "
#define CELL_PRINT "[%d] -> "
#define CELL_PRINT_SNAKE_TO "[%d]-snake to %d -> "
#define CELL_PRINT_LADDER_TO "[%d]-ladder to %d -> "
#define CELL_PRINT_LAST "[%d]"
#define NUM_OF_TRANSITIONS 20
#define LINE_ENDING "\n"
#define FILL_DB_FAILURE 1

/**
 * represents the transitions by ladders and snakes in the game
 * each tuple (x,y) represents a ladder from x to if x<y or a snake otherwise
 */
const int transitions[][2] = {{13, 4},
                              {85, 17},
                              {95, 67},
                              {97, 58},
                              {66, 89},
                              {87, 31},
                              {57, 83},
                              {91, 25},
                              {28, 50},
                              {35, 11},
                              {8,  30},
                              {41, 62},
                              {81, 43},
                              {69, 32},
                              {20, 39},
                              {33, 70},
                              {79, 99},
                              {23, 76},
                              {15, 47},
                              {61, 14}};

/**
 * struct represents a Cell in the game board
 */
typedef struct Cell {
    int number; // Cell number 1-100
    int ladder_to;  // ladder_to represents the jump of the ladder
    // in case there is one from this square
    int snake_to;  // snake_to represents the jump of the snake
    // in case there is one from this square
    //both ladder_to and snake_to should be -1 if the Cell doesn't have them
} Cell;

/** Error handler **/
static int handle_error(char *error_msg, MarkovChain **database)
{
    printf("%s", error_msg);
    if (database != NULL)
    {
        free_markov_chain(database);
    }
    return EXIT_FAILURE;
}


static int create_board(Cell *cells[BOARD_SIZE])
{
    for (int i = 0; i < BOARD_SIZE; i++){
        cells[i] = malloc(sizeof(Cell));
        if (cells[i] == NULL){
            for (int j = 0; j < i; j++) {
                free(cells[j]);
            }
            handle_error(ALLOCATION_ERROR_MASSAGE,NULL);
            return EXIT_FAILURE;
        }
        *(cells[i]) = (Cell) {i + 1, EMPTY, EMPTY};
    }

    for (int i = 0; i < NUM_OF_TRANSITIONS; i++){
        int from = transitions[i][0];
        int to = transitions[i][1];
        if (from < to){
            cells[from - 1]->ladder_to = to;
        }
        else{
            cells[from - 1]->snake_to = to;
        }
    }
    return EXIT_SUCCESS;
}

/**
 * fills database
 * @param markov_chain
 * @return EXIT_SUCCESS or EXIT_FAILURE
 */
static int fill_database(MarkovChain *markov_chain)
{
    Cell* cells[BOARD_SIZE];
    if(create_board(cells) == EXIT_FAILURE){
        return EXIT_FAILURE;
    }
    MarkovNode *from_node = NULL, *to_node = NULL;
    size_t index_to;
    for (size_t i = 0; i < BOARD_SIZE; i++){
        add_to_database(markov_chain, cells[i]);
    }

    for (size_t i = 0; i < BOARD_SIZE; i++){
        from_node = get_node_from_database(markov_chain,cells[i])->data;

        if (cells[i]->snake_to != EMPTY || cells[i]->ladder_to != EMPTY){
            index_to = MAX(cells[i]->snake_to,cells[i]->ladder_to) - 1;
            to_node = get_node_from_database(markov_chain, cells[index_to])
                    ->data;
            add_node_to_counter_list(from_node, to_node, markov_chain);
        }
        else{
            for (int j = 1; j <= DICE_MAX; j++){
                index_to = ((Cell*) (from_node->data))->number + j - 1;
                if (index_to >= BOARD_SIZE){
                    break;
                }
                to_node = get_node_from_database(markov_chain, cells[index_to])
                        ->data;
                add_node_to_counter_list(from_node, to_node, markov_chain);
            }
        }
    }
    // free temp arr
    for (size_t i = 0; i < BOARD_SIZE; i++){
        free(cells[i]);
    }
    return EXIT_SUCCESS;
}

/**
 * check if the number of arguments is valid
 * @param argc number of arguments
 * @return 1 if valid, 0 otherwise
 */
static int is_valid_num_of_args (int argc)
{
  if (argc != THREE_ARGS){
    printf (INVALID_NUM_OF_ARGS_USAGE_MSG);
    return 0;
  }
  return 1;
}

/**
 * Prints the game board
 * @param num_of_paths number of paths to print
 * @param markov_chain the markov chain to generate the paths from
 */
static void print_board (int num_of_paths, MarkovChain *markov_chain)
{
  for (int i = 1; i <= num_of_paths; i++){
    printf (START_WALK, i);
    generate_random_sequence(markov_chain, markov_chain->database->first->data,
                    MAX_GENERATION_LENGTH);
    printf(LINE_ENDING);
  }
}

/**
 * Check if cell_num is the end of a sentence.
 * @param cell_num the cell number to check
 * @return true if cell_num is the end of a sentence, false otherwise.
 */
static bool is_end_of_sentence (void *cell_num)
{
  return *(int *) cell_num == BOARD_SIZE;
}

/**
 * Prints the cell according to the format.
 * @param cell
 */
static void print_cell (void *cell)
{
  Cell *casted_cell = (Cell *) cell;
  if (casted_cell->ladder_to != EMPTY){
    printf (CELL_PRINT_LADDER_TO, casted_cell->number,
             casted_cell->ladder_to);
  }
  else if (casted_cell->snake_to != EMPTY){
    printf (CELL_PRINT_SNAKE_TO, casted_cell->number,
             casted_cell->snake_to);
  }
  else if (casted_cell->number == BOARD_SIZE){
    printf (CELL_PRINT_LAST, casted_cell->number);
  }
  else{
    printf (CELL_PRINT, casted_cell->number);
  }
}

/**
 * Compare two cell numbers.
 * @param cell_num1 first cell number
 * @param cell_num2 second cell number
 * @return 0 if the cell numbers are equal, a positive number if the first is
 * greater, a negative number otherwise.
 */
static int cel_comp (void *cell_num1, void *cell_num2)
{
  return *(int *) cell_num1 - *(int *) cell_num2;
}

/**
 * Copy a cell number.
 * @param cell the cell to copy
 * @return a pointer to the copied cell
 */
static void *copy_cell_num (void *cell)
{
  Cell *casted_cell = (Cell *) cell;
  Cell *ret = malloc (sizeof (Cell));
  if (ret == NULL){
    return NULL;
  }
  *ret = (Cell) {casted_cell->number,
                 casted_cell->ladder_to, casted_cell->snake_to};
  return ret;
}

static MarkovChain *create_markov_chain ()
{
  MarkovChain *markov_chain = (MarkovChain *) malloc (sizeof (MarkovChain));
  if (!markov_chain){
    return NULL;
  }
  *markov_chain = (MarkovChain) {NULL, &print_cell, &cel_comp, &free,
                                 &copy_cell_num, &is_end_of_sentence};
  return markov_chain;
}

/**
 * @param argc num of arguments
 * @param argv 1) Seed
 *             2) Number of sentences to generate
 * @return EXIT_SUCCESS or EXIT_FAILURE
 */
int main(int argc, char *argv[]){
  if (!is_valid_num_of_args(argc)){
    return EXIT_FAILURE;
  }
  MarkovChain *markov_chain = create_markov_chain ();
  if (!markov_chain){
    return handle_error (ALLOCATION_ERROR_MASSAGE, NULL);
  }
  if(fill_database (markov_chain) == FILL_DB_FAILURE){
    return EXIT_FAILURE;
  }
  srand (strtol (argv[SEED_ARG], NULL, TEN_BASE));
  int num_paths = strtol (argv[NUM_PATHS_TO_CREATE_ARG], NULL, TEN_BASE);
  print_board (num_paths, markov_chain);
  free_markov_chain(&markov_chain);
  return EXIT_SUCCESS;
}
