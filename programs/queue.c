#include <stdlib.h>
#include <assert.h>

#include "../include/list.h"
#include "../include/queue.h"

struct queue {
	List list;
};


Queue queue_create(DestroyFunc destroy_value) {
	Queue queue = malloc(sizeof(*queue));
	queue->list = list_create(destroy_value);
	return queue;
}

int queue_size(Queue queue) {
	return list_size(queue->list);
}

Pointer queue_front(Queue queue) {
	return list_node_value(queue->list, list_first(queue->list));
}

Pointer queue_back(Queue queue) {
	return list_node_value(queue->list, list_last(queue->list));
}

void queue_insert_back(Queue queue, Pointer value) {
	list_insert_next(queue->list, list_last(queue->list), value);
}

void queue_remove_front(Queue queue) {
	list_remove_next(queue->list, NULL);
}

DestroyFunc queue_set_destroy_value(Queue queue, DestroyFunc destroy_value) {
	return list_set_destroy_value(queue->list, destroy_value);
}

void queue_destroy(Queue queue) {
	list_destroy(queue->list);
	free(queue);
}