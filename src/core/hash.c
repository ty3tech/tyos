// #include "t3/hash.h"


// /* Hash a string for a particular hash table. */
// static int __hashtable_hash( hashtable_t *ht, char *key ) {
// 	unsigned int hv = 0;
// 	int i = 0;

// 	/* Convert our string to an integer */
// 	while (i < strlen(key)) {
// 		hv += key[i];
// 		i++;
// 	}
// 	return hv % ht->size;
// }

// /* Hash a string for a particular hash table. */
// static int __hash_key( size_t ht_size, char *key ) {
//     unsigned int hash = 0, g;
//     register char *p;   /* pointer used to scan and access string */

//     /* Convert our string to an integer using Peter Weinberger's algorithm */
//     for (p = key; *p; p++) {
//         hash = (hash << 4) + *p;
//         /* assumes a 32 bit int size */
//         if ((g = hash & 0xf0000000)) {
//             hash ^= g >> 24;
//             hash ^= g;
//         }
//     }
//     return hash % ht_size;
// }


// /* Create a new ht. */
// hashtable_t *hashtable_create(int size) {
// 	hashtable_t *ht = NULL;
// 	int i;

// 	if (size < 1) return NULL;

// 	/* Allocate the table itself. */
// 	if ((ht = malloc(sizeof(hashtable_t))) == NULL ) {
// 		return NULL;
//     }

// 	/* Allocate pointers to the head nodes. */
// 	if ((ht->table = malloc(sizeof(hashtable_entry_t) * size)) == NULL) {
//         tfree(ht, sizeof(hashtable_entry_t));
// 		return NULL;
//     }
	
//     for (i = 0; i < size; i++) {
// 		memset(&ht->table[i], 0, sizeof(hashtable_entry_t));
//     }

// 	ht->size = size;
// 	return ht;	
// }

// /* Insert a key-val pair into a hash table. */
// void hashtable_set(hashtable_t *ht, char *key, char *val) {
// 	int ind = __hash_key(ht, key), i = ind;

// 	for (; i < ht -> size; i++)
// 		if (!ht->table[i].not_empty) {
// 			ht->table[i].not_empty = 1;
// 			strcpy(ht->table[i].key, key);
// 			strcpy(ht->table[i].val, val);
// 			return;
// 		}
// 	for (i = 0; i < ind; i++)
// 		if (!ht->table[i].not_empty) {
// 			ht->table[i].not_empty = 1;
// 			strcpy(ht->table[i].key, key);
// 			strcpy(ht->table[i].val, val);
// 			return;
// 		}
// }

// /* Retrieve a key-val pair from a hash table. */
// char *hashtable_get(hashtable_t *ht, char *key) {
// 	int ind = __hash_key(ht, key), i = ind;

// 	for (; i < ht->size; i++)
// 		if ((ht->table[i].not_empty) && !strcmp(ht->table[i].key, key))
// 			return ht->table[i].val;
// 	for (i = 0; i < ind; i++)
// 		if ((ht->table[i].not_empty) && !strcmp(ht->table[i].key, key))
// 			return ht->table[i].val;
// 	return "not found";	
// }

// void hashtable_delete( hashtable_t *hashtable, char *key){
    
//     int bin = 0;
//     int flag =0;
    
//     hashtable_entry_t *temp,*pair;
    
//     bin = __hash_key(hashtable,key);
    
//     pair = &hashtable->table[bin]; // Go to index node
   
//     temp = pair;
//     while(pair != NULL) {
//         if(strcmp(key,pair->key) == 0 ){
//             flag = 1;
//             if (pair == &hashtable->table[bin]){
//                 hashtable->table[bin] = pair->next;
//             }
//             else{
//                 temp->next = pair->next;
//             }
//             free(pair);
//             break;
//         }
//         temp = pair;
//         pair = pair->next;
//     }
//     if (flag){
//         printf("Data deleted successfully from Hash Table\n");
//     }
//     else{
//         printf("Given data is not present in hash table!!!!\n");
//     }
// }