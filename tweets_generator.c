#include <stdio.h>  // For printf(), sscanf()
#include <stdlib.h> // For exit(), malloc()
#include <string.h>
#include "markov_chain.h"

#define THREE_ARGS 4
#define FOUR_ARGS 5
#define INVALID_NUM_OF_ARGS_USAGE_MSG "Usage: Invalid number of parameters."
#define PATH_ERROR_MSG "Error: Invalid file path."
#define MAX_LENGTH_SENTENCE 1000
//#define MAX_LENGTH_WORD 100
#define NUM_WORDS_TO_READ 4
#define TEN_BASE 10
#define SEED_ARG 1
#define NUM_TWEETS_TO_CREATE_ARG 2
#define FILE_PATH_ARG 3
#define MAX_TWEET_LENGTH 20
#define FILL_DB_FAILURE 1
#define END_OF_SENTENCE '.'
#define LINE_ENDING '\n'
#define OPEN_MSG "Tweet %d: "


/**
 * Test if the number of arguments is valid.
 * @param argc number of arguments
 * @return 1 if invalid, 0 otherwise
 */
static int is_valid_num_of_args (int argc)
{
  // Check if the number of arguments is valid,
  // taking into account the program name (argv[0]).
  if (argc != THREE_ARGS && argc != FOUR_ARGS)
  {
    printf (INVALID_NUM_OF_ARGS_USAGE_MSG);
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}

/**
 * Check if a str is the end of a sentence.
 * @param str the string to check
 * @return true if the str is the end of a sentence, otherwise false.
 */
static bool is_end_of_sentence (void *str)
{
  char *char_str = ((char *) str);
  if (str == NULL)
  {
    return false;
  }
  int char_len = strlen (char_str);
  if (char_str[char_len - 1] == END_OF_SENTENCE || (char_str[char_len - 1] ==
  LINE_ENDING && char_str[char_len - 2] == END_OF_SENTENCE))
  {
    return true;
  }
  return false;
}

/**
 * Prints the input according to the format.
 * @param str the string to print
 */
static void print_str (void *str)
{
  printf("%s%s", (char *) str, is_end_of_sentence(str) ? "" : " ");
}

static int strcmp_own (void *str1, void *str2)
{
  return strcmp ((char *) str1, (char *) str2);
}

static void *copy_str (void *str)
{
  if (!str)
  {
    return NULL;
  }
  char *new_str = malloc (sizeof (char) * strlen (str) + 1);
  if (!new_str)
  {
    return NULL;
  }
  strcpy (new_str, (char *) str);
  return new_str;
}

//**
// * Check if a str is the end of a line.
// * @param str the string to check
// * @return true if the str is the end of a line, otherwise false.
// */
//static bool is_end_line (void *str)
//{
//  char *char_str = ((char *) str);
//  if (str == NULL)
//  {
//    return false;
//  }
//  int char_len = strlen (char_str);
//  if (char_str[char_len - 1] == LINE_ENDING)
//  {
//    return true;
//  }
//  return false;
//}

/**
 * Opens a file in read mode.
 * @param path_in path to file
 * @return a pointer to the opened file
 */
static FILE *open_file (char path_in[])
{
  FILE *file = fopen (path_in, "r");
  if (!file)
  {
    printf (PATH_ERROR_MSG);
  }
  return file;
}

/**
 * Frees a str from memory.
 * @param str the str to free from memory
 */
static void free_str (void *str)
{
  free (str);
}

/**
 * Creates a new markov chain.
 * @return a pointer to the new markov chain
 */
static MarkovChain *create_new_markov_chain ()
{
  MarkovChain *markov_chain = (MarkovChain *) malloc (sizeof (MarkovChain));
  if (!markov_chain)
  {
    return NULL;
  }
  *markov_chain = (MarkovChain) {NULL, &print_str, &strcmp_own, &free_str ,
                                 &copy_str, &is_end_of_sentence};
  return markov_chain;
}


/**
 * Generates tweets from the markov chain and prints them.
 * @param num_tweets number of tweets to generate
 * @param markov_chain the markov chain to generate tweets from
 */
static void print_tweets (int num_tweets, MarkovChain *markov_chain)
{
  for (int i = 1; i <= num_tweets; i++)
  {
    printf (OPEN_MSG, i);
    generate_random_sequence (markov_chain, NULL, MAX_TWEET_LENGTH);
    printf ("\n");
  }
}

/**
 * Checks if either the nodes are NULL, meaning they are not in the database.
 * @param markov_chain the markov chain to check in
 * @param node1 first node
 * @param node2 second node
 * @return 0 if either of the nodes are NULL, 1 otherwise
 */

static int markov_chain_valid_words (MarkovChain *markov_chain,
                             Node *node1, Node *node2)
{
  if (node1 == NULL || node2 == NULL)
  {
    free_markov_chain(&markov_chain);
    return 0;
  }
  return 1;
}

//**
// * inserts 0's to the buffers positions in the memory to clear them, so they
// * can be used again.
// * @param word1_buffer first word buffer
// * @param word2_buffer second word buffer
// */
//static void clear_buffers (char *word1_buffer, char *word2_buffer)
//{
//  memset (word1_buffer, 0, MAX_LENGTH_WORD);
//  memset (word2_buffer, 0, MAX_LENGTH_WORD);
//}



/**
 * Fills the markov chain database with the words from the file.
 * @param fp file pointer
 * @param words_to_read number of words to read
 * @param markov_chain the markov chain to fill
 * @return 0 if successful, 1 otherwise
 */
static int fill_database (FILE *fp, int words_to_read, MarkovChain
*markov_chain)
{
  if (!words_to_read)
  {
    words_to_read = -2;
  }
  char sentence_buffer[MAX_LENGTH_SENTENCE] = {0};
  int word_count = 0; // counter for words
  while (fgets (sentence_buffer, MAX_LENGTH_SENTENCE, fp) &&
  (words_to_read > 0 || words_to_read <= -2))
  {
    char *word = strtok(sentence_buffer, " ");
    Node *prev_node = NULL; // previous node
    while (word)
    {
      word_count++; // update word count
      word[strcspn(word, "\n\r")] = '\0';
      word[strcspn(word, "\n")] = '\0';
      if(strcmp_own (word, "") == 0)
      {
        word = strtok(NULL, " ");
        continue;
      }
      Node *node = add_to_database (markov_chain, word);
      if (prev_node != NULL) // if there is a previous node
      {
        if (!markov_chain_valid_words(markov_chain, prev_node, node))
        {
          return 1;
        }
        if (!add_node_to_counter_list(prev_node->data, node->data,
                                      markov_chain))
        {
          free_markov_chain(&markov_chain);
          return 1;
        }
        if (word_count == words_to_read) // check if limit is reached
        {
          break;
        }
      }
      prev_node = node; // update previous node
      word = strtok(NULL, " "); // get next word
    }
    memset (sentence_buffer, 0, MAX_LENGTH_SENTENCE);
    if(word_count == words_to_read) // check if we are at word limit
    {
      break;
    }
  }
  return 0;
}

/**
 * Main function of the program.
 * @param argc number of arguments
 * @param argv array of arguments
 * @return 0 if successful, 1 otherwise
 */
int main (int argc, char *argv[])
{
  if (!is_valid_num_of_args(argc)) //check if the number of arguments is valid
  {
    FILE *file = open_file (argv[FILE_PATH_ARG]);
    if (file != NULL)
    {
      MarkovChain *markov_chain = create_new_markov_chain();
      int num_of_words_to_read = 0;
      if (argv[NUM_WORDS_TO_READ] != NULL)
      {
        num_of_words_to_read = strtol (
            argv[NUM_WORDS_TO_READ], NULL, TEN_BASE);
      }
      if (fill_database (file, num_of_words_to_read, markov_chain)
      == FILL_DB_FAILURE)
      {
        return EXIT_FAILURE;
      }
      srand (strtol (argv[SEED_ARG], NULL, TEN_BASE));
      int num_tweets = strtol (
          argv[NUM_TWEETS_TO_CREATE_ARG], NULL, TEN_BASE);
      print_tweets (num_tweets, markov_chain);
      free_markov_chain(&markov_chain);
    }
    else
    {
      return EXIT_FAILURE;
    }
  }
  else
  {
    return EXIT_FAILURE;
  }

  return EXIT_SUCCESS;
}