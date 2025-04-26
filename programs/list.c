#include <stdlib.h>
#include <assert.h>

#include "../include/list.h"

struct list {
	ListNode dummy;
	ListNode last;
	int size;					
	DestroyFunc destroy_value;		
};

struct list_node {
	ListNode next;
	Pointer value;
};


List list_create(DestroyFunc destroy_value) {
	List list = malloc(sizeof(*list));
	list->size = 0;
	list->destroy_value = destroy_value;
	list->dummy = malloc(sizeof(*list->dummy));
	list->dummy->next = NULL;
	list->last = list->dummy;

	return list;
}

int list_size(List list) {
	return list->size;
}

void list_insert_next(List list, ListNode node, Pointer value) {
	if (node == NULL)
		node = list->dummy;

	ListNode new = malloc(sizeof(*new));
	new->value = value;

	new->next = node->next;
	node->next = new;

	list->size++;
	if (list->last == node)
		list->last = new;
}

void list_remove_next(List list, ListNode node) {
	if (node == NULL)
		node = list->dummy;

	ListNode removed = node->next;
	assert(removed != NULL);
	if (list->destroy_value != NULL)
		list->destroy_value(removed->value);
	node->next = removed->next;

	free(removed);

	list->size--;
	if (list->last == removed)
		list->last = node;
}

Pointer list_find(List list, Pointer value, CompareFunc compare) {
	ListNode node = list_find_node(list, value, compare);
	return node == NULL ? NULL : node->value;
}

DestroyFunc list_set_destroy_value(List list, DestroyFunc destroy_value) {
	DestroyFunc old = list->destroy_value;
	list->destroy_value = destroy_value;
	return old;
}

void list_destroy(List list) {
	ListNode node = list->dummy;
	while (node != NULL) {
		ListNode next = node->next;

		if (node != list->dummy && list->destroy_value != NULL)
			list->destroy_value(node->value);

		free(node);
		node = next;
	}

	free(list);
}


ListNode list_first(List list) {
	return list->dummy->next;
}

ListNode list_last(List list) {
	if (list->last == list->dummy)
		return LIST_EOF;
	else
		return list->last;
}

ListNode list_next(List list, ListNode node) {
	assert(node != NULL);
	return node->next;
}

Pointer list_node_value(List list, ListNode node) {
	assert(node != NULL);
	return node->value;
}

ListNode list_find_node(List list, Pointer value, CompareFunc compare) {//
	for (ListNode node = list->dummy->next; node != NULL; node = node->next)
		if (compare(value, node->value) == 0)
			return node;

	return NULL;
}