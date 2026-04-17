/*
 * Write your names in a comment here, and in 1 or 2 sentences describe the
 * purpose of this file.
 */

/* you may want/need to include other things here, e.g., for IO. */
#include "vector.h"
#include "talloc.h"

#include <stdio.h>

/*
 * Given a pointer to an existent (but uninitialized) Vector, allocates the
 * internal values of the Vector to initialize it to be empty.  The initial
 * size of the internally stored array is the given capacity.
 *
 * Returns 0 for success and 1 for failure.
 */
int init(Vector *list, int initialCapacity) {
	/* your code for init goes here ... */

	list->data = (char *)talloc(initialCapacity * sizeof(char));

	if (list->data == NULL) {
		return 1;
	}

	for (int i = 0; i < initialCapacity; i++) {
		list->data[i] = 0;
	}

	list->capacity = initialCapacity;
	list->size = 0;

	return 0;
}

/*
 * Given a pointer to an initialized Vector, frees the internal data array of
 * the Vector.
 */
void destroy(Vector *list) {
	tfreeptr(list->data);
	list->size = 0;
	list->capacity = 0;
}

/*
 * Prints the contents of the Vector.
 */
void print(Vector *list) {
	for (int i = 0; i < list->size; i++) {
		printf("%i ", list->data[i]);
	}
	printf("\n");
}

/*
 * Gets the value stored at the given index inside the given Vector.
 *
 * The value itself is returned through the parameter value.
 *
 * Returns 0 for success and 1 for failure (index too small or too large).
 */
int get(Vector *list, int index, char *value) {
	if (index >= list->size || index < 0) {
		return 1;
	}
	*value = list->data[index];
	return 0;
}

/*
 * Sets the value stored at the given index inside the given Vector.
 *
 * Returns 0 for success and 1 for failure (index too small or too large).
 */
int set(Vector *list, int index, char value) {
	if (index >= list->size || index < 0) {
		return 1;
	}
	list->data[index] = value;

	return 0;
}

/*
 * Inserts the given value at the given index inside the given Vector.
 *
 * If the list has items in positions 0 through n-1, a new value is permitted
 * to be added at locations 0 through n.  (This is identical to Java's
 * ArrayList behaviour.)  This shifts the current value at the index (if any)
 * and all subsequent values (if any) to the right to make room for the new
 * value.  Inserting at the very end (position equal to size) is fine.  All
 * inserts should increase size by 1.
 *
 * If the internal array is too small to fit a new value, a new array of twice
 * the size is created with malloc.  The values are copied, the Vector is
 * appropriately updated, and the old array is freed.  (Do not use realloc.)
 *
 * Returns 0 for success and 1 for failure (index too small or too large or
 * insufficient memory).
 */
int add(Vector *list, int index, char value) {
	if (index > list->size || index < 0) {
		return 1;
	}

	list->size++;
	if (list->size > list->capacity - 1) { // if we are too big double size
		char *newdata = (char *)talloc(list->capacity * 2 * sizeof(char));
		for (int i = 0; i < list->capacity; i++) {
			newdata[i] = list->data[i];
		}
		tfreeptr(list->data);
		list->data = newdata;
		list->capacity *= 2;
	}

	for (int i = list->size; i > index; i--) {
		list->data[i] = list->data[i - 1];
	}

	list->data[index] = value;
	return 0;
}

int push(Vector *list, char value) {
    return add(list, list->size, value);
}

/*
 * Removes the element at the given index inside the given Vector.
 *
 * Shifts any subsequent values to the left to fill the gap.
 *
 * OPTIONAL.  If the internally allocated array becomes less than a quarter
 * full by this removal, allocates a new array of size half the size of the
 * previous internal array, copies the stored values into the new array, and
 * updates the internal values appropriately.  (Why should the auto-shrink
 * *NOT* be triggered the moment the array is *HALF* full?)
 *
 * Returns 0 for success and 1 for failure.
 */
int delete(Vector *list, int index) {
	if (index >= list->capacity || index < 0) {
		return 1;
	}

	if (list->size < list->capacity / 4) {
		char *newdata = (char *)talloc(list->capacity / 2 * sizeof(char));
		for (int i = 0; i < list->size; i++) {
			newdata[i] = list->data[i];
		}
		tfreeptr(list->data);
		list->data = newdata;
		list->capacity /= 2;
	}

	for (int i = index; i < list->size; i++) {
		list->data[i] = list->data[i + 1];
	}

	list->size--;
	return 0;
}

