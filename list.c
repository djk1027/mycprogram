#include <stdio.h>
#include <stdlib.h>

typedef struct Node {
	int data;
	struct Node *prev;
	struct Node *next;
} Node;

typedef struct List {
	Node *start;
	Node *end;
	void (*add)(struct List *, int);
	void (*del)(struct List *, int);
} List;

void add_node(List *l, int val) {
	Node *n = (Node*)malloc(sizeof(*n));

	n->prev = l->end;
	n->next = NULL;
	n->data = val;
	
	if (l->start == NULL)
		l->start = n;
	if (l->end != NULL)
		l->end->next = n;
	l->end = n;

	return;	
}

void del_node(List *l, int idx) {
	Node *curr = l->start;
	int tmp = idx;

	while (tmp--) {
		curr = curr->next;		
	}		
	
	if (curr->prev != NULL)
		curr->prev->next = curr->next;
	else 
		l->start = curr->next;

	if (curr->next != NULL)
		curr->next->prev = curr->prev;
	else
		l->end = curr->prev;

	printf("Delete idx[%d], value=%d\n", idx, curr->data);
	free(curr);
}

void print_list(List *l) {
	Node *s = l->start;

	while (1) {
		printf("%d", s->data);

		if (s->next == NULL)
			break;
		else { 
			s = s->next;
			printf(" - ");
		}
	}

	printf("\n");
}

void init_list(List *l) {
	l->start = NULL;
	l->end = NULL;

	l->add=add_node;
	l->del=del_node;
}

int main(void) {
	List l;
	init_list(&l);

	l.add(&l, 1);
	l.add(&l, 2);
	l.add(&l, 3);
	l.add(&l, 7);
	l.add(&l, 999);
	l.add(&l, 123);
	print_list(&l);

	l.del(&l, 2);
	print_list(&l);

	l.del(&l, 0);
	print_list(&l);

	return 0;
}
