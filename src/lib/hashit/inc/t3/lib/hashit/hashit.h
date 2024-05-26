#ifndef __HASHIT__
#define __HASHIT__

#define CHAIN_H 0U
#define OADDRESS_H 1U
#define OVERFLOW_H 2U


#include <stdlib.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

struct shash_t;

typedef struct shash_t *hash_t;

hash_t hashit_create(uint32_t sizehint, size_t keysize, uint32_t(*hfunc)(), int(*cfunc)(void *, void *), unsigned int flags);
bool hashit_is_initialized(hash_t self);
int hashit_init(hash_t htable, uint32_t sizehint, size_t keysize, uint32_t(*hfunc)(), int(*cfunc)(void *, void *), unsigned int flags);
int hashit_insert(hash_t, void *key, void *data);
int hashit_delete(hash_t, void *key);
int hashit_replace(hash_t, void *key, void *newvalue);
void *hashit_lookup(hash_t, void *key);
int hashit_destroy(hash_t);
/* Accesors */
void **hashit_getkeys(hash_t);
void **hashit_getvalues(hash_t);
size_t hashit_tablesize(hash_t);
size_t hashit_size(hash_t);
bool hashit_contains_key(hash_t htable, void *key);

#ifdef __cplusplus
}
#endif
#endif 
