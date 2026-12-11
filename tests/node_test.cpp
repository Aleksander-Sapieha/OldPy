#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../src/PROTO.hpp"
#include "../src/node.hpp"

int main(void)
{
	node *root = newtree(256);
	node *child;
	int i;

	assert(root != NULL);
	assert(root->n_type == 256);
	assert(root->n_nchildren == 0);

	for (i = 0; i < 10; i++) {
		char *text = static_cast<char*>(malloc(5));
		assert(text != NULL);
		strcpy(text, "leaf");
		assert(addchild(root, i, text, i + 1) != NULL);
	}

	assert(NCH(root) == 10);
	for (i = 0; i < 10; i++) {
		child = CHILD(root, i);
		assert(TYPE(child) == i);
		assert(child->n_lineno == i + 1);
		assert(strcmp(STR(child), "leaf") == 0);
	}

	child = CHILD(root, 0);
	assert(addchild(child, 42, NULL, 11) != NULL);
	assert(TYPE(CHILD(child, 0)) == 42);
	freetree(root);
	freetree(NULL);
	return 0;
}
