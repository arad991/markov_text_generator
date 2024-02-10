tweets: linked_list.o markov_chain.o tweets_generator.o
	gcc -std=c99 -Wextra -Wvla -Werror -g linked_list.o markov_chain.o tweets_generator.o -o tweets_generator

snake: linked_list.o markov_chain.o snakes_and_ladders.o
	gcc -std=c99 -Wextra -Wvla -Werror -g linked_list.o markov_chain.o snakes_and_ladders.o -o snakes_and_ladders