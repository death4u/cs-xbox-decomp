/* vgui_dar_c2.c - vgui::Dar<T>, a growing array (hlsdk VGUI_Dar.h; decompiled from default.xbe) */
#include "vgui_c2.h"
void exit(int status);
static inline int Dar_newCapacity(int capacity, int wanted)
{
    if (!capacity) capacity = 1;
    while (capacity < wanted) capacity *= 2;
    return capacity;
}

/* 0B5130: DarChar_ensureCapacity */
void DarChar_ensureCapacity(DarChar *self, int wantedCapacity)
{
    int capacity;
    char *data;
    if (wantedCapacity <= self->_capacity) return;
    capacity = Dar_newCapacity(self->_capacity, wantedCapacity);
    data = malloc(capacity);
    if (!data) exit(0);
    memset(data, 0, capacity);
    self->_capacity = capacity;
    for (int i = 0; i < self->_count; i++) data[i] = self->_data[i];
    if (self->_data) free(self->_data);
    self->_data = data;
}

/* 0B51B0: Dar_removeElement */
void Dar_removeElement(void *dar, void *elem)
{
    Dar *self = dar;
    int i;
    for (i = 0; i < self->_count; i++)
        if (self->_data[i] == elem) break;
    if (i >= self->_count) return;
    for (; i < self->_count - 1; i++) self->_data[i] = self->_data[i + 1];
    self->_count--;
}

/* 0B5200: Dar_appendElement - addElement where the compiler did not inline it */
void Dar_appendElement(Dar *self, void *elem) { Dar_addElement(self, elem); }

/* 0B5220: Dar_putElement - adds it unless it is there */
void Dar_putElement(void *self, void *elem) { Dar_putElement_(self, elem); }

/* 0B5260: Dar_insertElementAt */
void Dar_insertElementAt(void *dar, void *elem, int index)
{
    Dar *self = dar;
    if (index < 0 || index > self->_count) return;
    if (index == self->_count || !self->_count) {
        Dar_addElement(self, elem);
        return;
    }
    Dar_appendElement(self, elem);
    for (int i = self->_count - 1; i > index; i--) self->_data[i] = self->_data[i - 1];
    self->_data[index] = elem;
}

/* 0B52B0: Dar_ensureCapacity */
void Dar_ensureCapacity(void *dar, int wantedCapacity)
{
    Dar *self = dar;
    int capacity;
    void **data;
    if (wantedCapacity <= self->_capacity) return;
    capacity = Dar_newCapacity(self->_capacity, wantedCapacity);
    data = malloc(capacity * sizeof(void *));
    if (!data) exit(0);
    memset(data, 0, capacity * sizeof(void *));
    self->_capacity = capacity;
    for (int i = 0; i < self->_count; i++) data[i] = self->_data[i];
    if (self->_data) free(self->_data);
    self->_data = data;
}
