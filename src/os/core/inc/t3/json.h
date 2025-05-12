/*
  Copyright (C) 2011 Joseph A. Adams (joeyadams3.14159@gmail.com)
  All rights reserved.

  Permission is hereby granted, free of charge, to any person obtaining a copy
  of this software and associated documentation files (the "Software"), to deal
  in the Software without restriction, including without limitation the rights
  to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
  copies of the Software, and to permit persons to whom the Software is
  furnished to do so, subject to the following conditions:

  The above copyright notice and this permission notice shall be included in
  all copies or substantial portions of the Software.

  THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
  IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
  FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
  AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
  LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
  OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
  THE SOFTWARE.
*/

#ifndef CCAN_JSON_H
#define CCAN_JSON_H

#include "t3/core.h"
#include "t3/stream.h"
#include "t3/str.h"
#include "t3/text.h"
#include "t3/serialization.h"

#ifndef JSON_MAX_STR_SIZE
#define JSON_MAX_STR_SIZE 8192
#endif

typedef enum {
	JSON_NULL,
	JSON_BOOL,
	JSON_STRING,
	JSON_NUMBER,
	JSON_ARRAY,
	JSON_OBJECT,
} json_tag_t;



typedef struct json_node_t json_node_t;
typedef struct __json json_t;

struct json_node_t {
	const json_t *json;
	/* only if parent is an object or array (NULL otherwise) */
	json_node_t *parent;
	json_node_t *prev, *next;
	
	/* only if parent is an object (NULL otherwise) */
	char *key; /* Must be valid UTF-8. */
	
	json_tag_t tag;
	union {
		/* JSON_BOOL */
		bool bool_;
		
		/* JSON_STRING */
		char *string_; /* Must be valid UTF-8. */
		
		/* JSON_NUMBER */
		double number_;
		
		/* JSON_ARRAY */
		/* JSON_OBJECT */
		struct {
			json_node_t *head, *tail;
		} children;
	};
};

typedef struct {
	const allocator_t *mem;
	json_tag_t root_node_type;
	void *root_node_value;
	text_store_t *text_store;
} json_cfg_t;

// TODO: implement some or all of these global settings?
typedef struct {
	char *indent_space;
#if OS_CAPS(CORE_EVENTS)
	event_t on_error;
#endif
	struct {
		naming_scheme_t naming_scheme;
		bool quote_keys;
		bool omit_null_fields;
		char *(*key_converter)(json_node_t *node);
		char *(*value_converter)(json_node_t *node);
	} serializer;
	struct {
		naming_scheme_t naming_scheme;
	} parser;
	bool allow_comments;
	bool allow_trailing_comma;
	bool allow_multiline_strings;
	bool allow_unquoted_keys;
	bool allow_single_quoted_strings;
	bool allow_hex_numbers;
	bool allow_hex_escapes;
	bool allow_octal_escapes;
	bool allow_control_chars;
	bool allow_invalid_unicode;
	bool allow_invalid_numbers;
	bool allow_nan_inf;
	bool allow_plus_sign;
	bool allow_leading_zero;
	bool allow_trailing_decimal;
	bool allow_exp_no_digits;
	bool allow_exp_plus_sign;
	bool allow_exp_minus_sign;
	bool allow_exp_no_exp;
} json_global_cfg_t;

#define JSON_CFG_DEF() (json_cfg_t){ .root_node_type = JSON_OBJECT, .root_node_value = NULL, .mem = NULL, .text_store = NULL }

typedef struct __json {
	debug_name();
	json_node_t root;
	str_builder_t *sb;
	const allocator_t *mem;
} json_t;

/*** Encoding, decoding, and validation ***/

json_t 		*json_decode_str	 (const char *json_str, json_cfg_t *cfg);
json_t 		*json_decode		 (json_t *json, const char *json_str);
code_t      json_encode         (const json_t *json);
code_t 		json_encode_node    (const json_node_t *node);
code_t 		json_encode_string	(const char *json_str, text_store_t *out);
code_t      json_stringify      (const json_t *json);
code_t 		json_stringify_node (const json_node_t *node);
void        json_delete          (json_node_t *node);

bool        json_validate       (const char *json);

/*** Lookup and traversal ***/

json_node_t   *json_find_element   (json_node_t *array, int index);
json_node_t   *json_find_member    (json_node_t *object, const char *name);
json_node_t   *json_first_child    (const json_node_t *node);

#define json_foreach(i, object_or_array)            \
	for ((i) = json_first_child(object_or_array);   \
		(i) != NULL;                                \
		(i) = (i)->next)

/*** Construction and manipulation ***/

json_node_t *json_mknode(json_t *json, json_tag_t tag, void *value);
json_node_t *json_mknull(json_t *self);
json_node_t *json_mkbool(json_t *self, bool b);
json_node_t *json_mkstring(json_t *self, const char *s);
json_node_t *json_mknumber(json_t *self, double n);
json_node_t *json_mkarray(json_t *self);
json_node_t *json_mkobject(json_t *self);

void json_append_element(json_node_t *array, json_node_t *element);
void json_prepend_element(json_node_t *array, json_node_t *element);
void json_append_member(json_node_t *object, const char *key, json_node_t *value);
void json_prepend_member(json_node_t *object, const char *key, json_node_t *value);

void json_remove_from_parent(json_node_t *node);

/*** Debugging ***/

/*
 * Look for structure and encoding problems in a json_node_t or its descendents.
 *
 * If a problem is detected, return false, writing a description of the problem
 * to errmsg (unless errmsg is NULL).
 */
bool json_check(const json_node_t *node, char errmsg[256]);


void json_node_init(json_node_t *self, json_t *json, json_tag_t tag, void *value);
void json_init(json_t *self, json_cfg_t *cfg);
void json_dispose(json_t *self);


__decl_initializer__(json);


#endif