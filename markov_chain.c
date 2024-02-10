#include "markov_chain.h"

#define SUCCESS 1
#define FAILURE 0
#define END_OF_SENTENCE '.'

/**
 * Create a new Linked list.
 * @return LinkedList
 */
LinkedList *create_new_linked_list ()
{
  LinkedList *new_linked_list = malloc (sizeof (LinkedList));
  if (new_linked_list == NULL)
  {
    return NULL;
  }
  *new_linked_list = (LinkedList) {NULL, NULL, 0};
  return new_linked_list;

}
/**
 * Create new markov node.
 * @param markov_chain the chain to create the node in
 * @param data data to add to the node
 * @return MarkovNode pointer to the new node, NULL in case of memory
 * allocation failure.
 */
MarkovNode *create_markov_node (MarkovChain *markov_chain, void *data_ptr)
{
  void *data = markov_chain->copy_func (data_ptr);
  MarkovNode *new_markov_node = malloc (sizeof (MarkovNode));
  if (new_markov_node == NULL)
  {
    return NULL;
  }
  *new_markov_node = (MarkovNode) {data, NULL, 0, 0};
  return new_markov_node;
}
/**
* Check if data_ptr is in database. If so, return the markov_node wrapping
 * it in the markov_chain, otherwise return NULL.
 * @param markov_chain the chain to look in its database
 * @param data_ptr the state to look for
 * @return Pointer to the Node wrapping given state, NULL if state not in
 * database.
 */
Node* get_node_from_database(MarkovChain *markov_chain, void *data_ptr) {
  if (markov_chain->database == NULL)
  {
    return NULL;
  }
  // the next if checks is last node in markovchain,
  // the MarkovNode and its data inside are not NULL.
  // Then it compares the data and the data_ptr input and returns its node
  // if they are equal.
  if (markov_chain->database->last && markov_chain->database->last->data &&
      markov_chain->database->last->data->data &&
      markov_chain->comp_func (markov_chain->database->last->data->data,
                               data_ptr)
      == 0)
  {
    return markov_chain->database->last;
  }
  Node *curr = markov_chain->database->first;
  // While loop going through all the nodes on the linked list
  while (curr != markov_chain->database->last)
  {
    if (curr->data && curr->data->data &&
        markov_chain->comp_func (curr->data->data, data_ptr) == 0)
    {
      return curr;
    }
    curr = curr->next;
  }
  return NULL;
}
/**
* If data_ptr in markov_chain, return it's node. Otherwise, create new
 * node, add to end of markov_chain's database and return it.
 * @param markov_chain the chain to look in its database
 * @param data_ptr the state to look for
 * @return markov_node wrapping given data_ptr in given chain's database,
 * returns NULL in case of memory allocation failure.
 */
Node* add_to_database(MarkovChain *markov_chain, void *data_ptr) {
  Node *is_node_in_db = get_node_from_database (markov_chain, data_ptr);
  if (is_node_in_db != NULL)
  {
    return is_node_in_db;
  }
  if (markov_chain->database == NULL)
  {
    markov_chain->database = create_new_linked_list();
  }
  MarkovNode *new_markov_node = create_markov_node (markov_chain, data_ptr);
  int success = add (markov_chain->database, new_markov_node);
  if (!success)
  {
    return markov_chain->database->last;
  }
  return NULL;
}

/**
 * Get the NextNodeCounter that points to the second_node from the first
 * node's frequencies list if exists, otherwise return NULL.
 * @param first_node first markov_node
 * @param second_node second markov_node
 * @return MarkovNodeFrequency if exists, NULL otherwise.
 */
NextNodeCounter *get_frequencies_list (MarkovNode *first_node, MarkovNode
*second_node)
{
  for (int i = 0; i < first_node->frequencies_list_size; i++)
  {
    if (first_node->frequencies_list[i].markov_node == second_node)
    {
      return &first_node->frequencies_list[i];
    }
  }
  return NULL;
}

/**
 * Add the second markov_node to the counter list of the first markov_node.
 * If already in list, update it's counter value.
 * @param first_node first markov_node
 * @param second_node second markov_node
 * @param markov_chain markov_chain to add to
 * @return success/failure: true if the process was successful, false if in
 * case of allocation error.
 */
bool add_node_to_counter_list(MarkovNode *first_node, MarkovNode
*second_node, MarkovChain *markov_chain) {
  if (markov_chain->is_last (first_node->data))
  {
    return SUCCESS;
  }
  NextNodeCounter *frequency_list = get_frequencies_list (first_node,
                                                              second_node);
  first_node->frequencies_list_full_size++;
  if (frequency_list != NULL)
  {
    frequency_list->frequency++;
    return SUCCESS;
  }
  frequency_list = first_node->frequencies_list;
  first_node->frequencies_list_size++;
  if (first_node->frequencies_list_size > 0)
  {
    NextNodeCounter *tmp = (NextNodeCounter *) realloc
        (frequency_list,
         first_node->frequencies_list_size * sizeof
         (NextNodeCounter));
    if (tmp == NULL)
    {
      return FAILURE;
    }
    first_node->frequencies_list = tmp;
  }
  frequency_list = &first_node->frequencies_list[
      first_node->frequencies_list_size- 1];
  frequency_list->frequency = 1;
  frequency_list->markov_node = second_node;
  return SUCCESS;
}

/**
 * Free a MarkovNode from memory.
 * @param markov_node markov_node to free
 * @param markovChain markov_chain to free from
 */
void free_markov_node (MarkovNode **markov_node, MarkovChain* markovChain)
{
  if (*markov_node == NULL)
  {
    return;
  }
  MarkovNode* ptr = *markov_node;
  if (ptr->data != NULL)
  {
    markovChain->free_data (ptr->data);
    ptr->data = NULL;
  }
  if (ptr->frequencies_list != NULL)
  {
    free (ptr->frequencies_list);
    ptr->frequencies_list = NULL;
  }
  free (ptr);
  *markov_node = NULL;
}

/**
 * Free a linked list's memory.
 * @param linked_list linked list to free
 * @param markovChain markov_chain to free from
 */
void free_linked_list (LinkedList **linked_list, MarkovChain* markovChain)
{
  if (linked_list == NULL)
  {
    return;
  }
  Node *curr = (*linked_list)->first;
  while (curr != NULL)
  {
    Node *tmp = curr;
    curr = curr->next;
    free_markov_node (&tmp->data, markovChain);
    free (tmp);
  }
  free (*linked_list);
  *linked_list = NULL;
}
/**
 * Free markov_chain and all of it's content from memory
 * @param markov_chain markov_chain to free
 */
void free_markov_chain(MarkovChain ** ptr_chain) {
  // check if the pointer to database is NULL or the markov_chain is NULL
  if (ptr_chain == NULL || *ptr_chain == NULL)
  {
    return;
  }
  LinkedList **linked_list = &(*ptr_chain)->database;
  free_linked_list (linked_list, *ptr_chain);
  free (*ptr_chain);
  *ptr_chain = NULL;
}


/**
* Gets a random number between 0 and max number [0, max_number).
* @param max_number maximal number to return (not including)
* @return Random number
*/
int get_random_number (int max_number)
{
  return rand() % max_number;
}
MarkovNode *get_i_node_in_markov_chain (MarkovChain *markov_chain, int i)
{
  if (markov_chain->database == NULL)
  {
    return NULL;
  }
  if (markov_chain->database->last && markov_chain->database->last->data
      && markov_chain->database->last->data->data &&
      i == markov_chain->database->size - 1)
  {
    return markov_chain->database->last->data;
  }
  Node *curr = markov_chain->database->first;
  int j = 0;
  while (curr != markov_chain->database->last)
  {
    if (j == i)
    {
      return curr->data;
    }
    curr = curr->next;
    j++;
  }
  return NULL;
}
MarkovNode *get_node_i_from_freq_lst (int random_num, MarkovNode *main_node)
{
  NextNodeCounter *freq_lst = main_node->frequencies_list;
  if (random_num == 0)
  {
    return freq_lst->markov_node;
  }
  int j = freq_lst->frequency;
  while (j <= random_num)
  {
    freq_lst++;
    j += freq_lst->frequency;
  }
  return freq_lst->markov_node;
}
MarkovNode *get_first_random_node (MarkovChain *markov_chain)
{
  if (markov_chain->database == NULL)
  {
    return NULL;
  }
  int lst_size = markov_chain->database->size;
  while (true)
  {
    int random_number = get_random_number (lst_size);
    MarkovNode *markov_node = get_i_node_in_markov_chain (markov_chain,
                                                          random_number);
    if (markov_node != NULL && !markov_chain->is_last (markov_node->data))
    {
      return markov_node;
    }
  }
}
//**
// * Get one random state from the given markov_chain's database.
// * @param markov_chain markov_chain to get the random state from
// * @return MarkovNode pointer to the random state from the database
// */
//MarkovNode* get_first_random_node(MarkovChain *markov_chain) {
//    if (markov_chain->database == NULL)
//    {
//        return NULL;
//    }
//    while(true)
//    {
//      int random_index = get_random_number (markov_chain->database->size);
//      Node *curr = markov_chain->database->first;
//      for (int i = 0; i < random_index; i++)
//      {
//        curr = curr->next;
//      }
//      if (curr != NULL && !markov_chain->is_last (curr->data))
//      {
//        return curr->data;
//      }
//    }
//}
MarkovNode *get_next_random_node (MarkovNode *state_struct_ptr)
{
  int i = get_random_number (state_struct_ptr->frequencies_list_full_size);
  MarkovNode *chosen = get_node_i_from_freq_lst (i, state_struct_ptr);
  return chosen;
}
//**
// * Choose randomly the next state, depend on it's occurrence frequency.
// * @param state_struct_ptr MarkovNode to choose from
// * @return MarkovNode of the chosen state
// */
//MarkovNode* get_next_random_node(MarkovNode *state_struct_ptr){
//  int random_number = get_random_number (
//      state_struct_ptr->frequencies_list_full_size);
//  NextNodeCounter *freq_lst = state_struct_ptr->frequencies_list;
//  if(random_number == 0){
//    return freq_lst->markov_node;
//  }
//  int current_index = freq_lst->frequency;
//  while(current_index <= random_number){
//    freq_lst++;
//    current_index+= freq_lst->frequency;
//  }
//  MarkovNode *randomized_markov_node = freq_lst->markov_node;
//  return randomized_markov_node;
//}

/**
 * Receive markov_chain, generate and print random sentence out of it. The
 * sentence most have at least 2 words in it.
 * @param markov_chain
 * @param first_node markov_node to start with,
 *                   if NULL- choose a random markov_node
 * @param  max_length maximum length of chain to generate
 */
void generate_random_sequence(MarkovChain *markov_chain, MarkovNode *
first_node, int max_length)
  {
    if (first_node == NULL)
    {
      first_node = get_first_random_node (markov_chain);
    }
    MarkovNode *cur = first_node;
    int i = 0;
    while (i < max_length-1 && (!markov_chain->is_last (cur->data) || i < 1))
    {
      markov_chain->print_func (cur->data);
      i++;
      cur = get_next_random_node (cur);
    }
    if (markov_chain->is_last (cur->data) || i == (max_length - 1))
    {
      markov_chain->print_func (cur->data);
    }
  }